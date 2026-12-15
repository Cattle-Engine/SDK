
#include "ce_bspc/bsp/portal.hpp"

#include "ce_bspc/bsp/bsp_tree.hpp"

#include <algorithm>
#include <cmath>

namespace CE::BSPC {
    namespace {
        bool HasArea(const Winding& winding, float epsilon) {
            if (winding.points.size() < 3) {
                return false;
            }

            glm::vec3 doubled_area(0.0f);

            for (size_t i = 0; i < winding.points.size(); ++i) {
                doubled_area += glm::cross(
                    winding.points[i],
                    winding.points[(i + 1) % winding.points.size()]
                );
            }

            return glm::length(doubled_area) > epsilon * epsilon;
        }

        // Slot 0 is the front side of the splitter that created the portal.
        // Slot 1 is the back side, or -1 for the outside of the world.
        struct WorkPortal {
            Winding winding;
            int32_t nodes[2] = {-1, -1};
            bool alive = true;
            Plane plane{};
        };

        struct PortalBuilder {
            const BspTree& tree;
            float epsilon;
            float base_extent;
            Common::Progress* progress = nullptr;

            std::vector<WorkPortal> portals{};

            // Portal indices touching each node.
            std::vector<std::vector<uint32_t>> node_portals{};

            // Half-spaces bounding the current node.
            std::vector<Plane> constraints{};

            std::vector<uint8_t> visited{};
            Error error{};

            void AddPortal(
                Winding winding,
                int32_t a,
                int32_t b,
                const Plane& plane
            ) {
                const uint32_t index = static_cast<uint32_t>(portals.size());
                portals.push_back(
                    WorkPortal{std::move(winding), {a, b}, true, plane}
                );

                if (a != -1) {
                    node_portals[a].push_back(index);
                }

                if (b != -1) {
                    node_portals[b].push_back(index);
                }
            }

            bool Fail(const char* message) {
                error = Error{message, "portal graph", {}};
                return false;
            }

            // The portal separating this node's two children.
            void MakeNodePortal(
                const Plane& plane,
                int32_t front,
                int32_t back
            ) {
                Winding winding = BaseWindingForPlane(plane, base_extent);

                for (const Plane& constraint : constraints) {
                    winding = ChopWinding(winding, constraint, epsilon);

                    if (winding.Empty()) {
                        return;
                    }
                }

                if (HasArea(winding, epsilon)) {
                    AddPortal(std::move(winding), front, back, plane);
                }
            }

            // Hands every portal on this node down to its children.
            void SplitNodePortals(
                int32_t node_index,
                const Plane& plane,
                int32_t front,
                int32_t back
            ) {
                const std::vector<uint32_t> current =
                    std::move(node_portals[node_index]);

                node_portals[node_index].clear();

                for (const uint32_t index : current) {
                    if (!portals[index].alive) {
                        continue;
                    }

                    const int slot =
                        portals[index].nodes[0] == node_index ? 0 : 1;

                    const int32_t other = portals[index].nodes[1 - slot];

                    WindingSplit split =
                        SplitWinding(portals[index].winding, plane, epsilon);

                    const bool in_front = HasArea(split.front, epsilon);
                    const bool in_back = HasArea(split.back, epsilon);

                    // Entirely on one side: move it down without copying.
                    if (in_front != in_back) {
                        const int32_t child = in_front ? front : back;

                        portals[index].winding = std::move(
                            in_front ? split.front : split.back
                        );

                        portals[index].nodes[slot] = child;
                        node_portals[child].push_back(index);
                        continue;
                    }

                    portals[index].alive = false;

                    // Copy before AddPortal can reallocate the portal array.
                    const Plane own = portals[index].plane;

                    if (!in_front) {
                        continue;
                    }

                    if (slot == 0) {
                        AddPortal(std::move(split.front), front, other, own);
                        AddPortal(std::move(split.back), back, other, own);
                    } else {
                        AddPortal(std::move(split.front), other, front, own);
                        AddPortal(std::move(split.back), other, back, own);
                    }
                }
            }

            bool Visit(int32_t node_index) {
                if (node_index < 0 ||
                    node_index >= static_cast<int32_t>(tree.nodes.size())) {
                    return Fail("BSP node child index is out of range.");
                }

                if (visited[node_index] != 0) {
                    return Fail(
                        "BSP nodes must form a tree rooted at node zero."
                    );
                }

                visited[node_index] = 1;

                if (progress) {
                    progress->Advance();
                }

                const BspNode& node = tree.nodes[node_index];

                if (node.plane_index == -1) {
                    return true;
                }

                const int32_t front = node.children[0];
                const int32_t back = node.children[1];
                const int32_t count = static_cast<int32_t>(tree.nodes.size());

                if (node.plane_index < 0 ||
                    node.plane_index / 2 >=
                        static_cast<int32_t>(tree.planes.size()) ||
                    front < 0 || front >= count ||
                    back < 0 || back >= count ||
                    front == back ||
                    front == node_index ||
                    back == node_index ||
                    visited[front] != 0 ||
                    visited[back] != 0) {
                    return Fail("BSP node has invalid plane or children.");
                }

                const Plane plane = GetNodePlane(tree, node);

                SplitNodePortals(node_index, plane, front, back);
                MakeNodePortal(plane, front, back);

                constraints.push_back(Plane{-plane.normal, -plane.distance});
                const bool front_ok = Visit(front);
                constraints.pop_back();

                if (!front_ok) {
                    return false;
                }

                constraints.push_back(plane);
                const bool back_ok = Visit(back);
                constraints.pop_back();

                return back_ok;
            }
        };
    }

    std::vector<Winding> GenerateWorldBoundaryWindings(
        const glm::vec3& bounds
    ) {
        const float x = bounds.x;
        const float y = bounds.y;
        const float z = bounds.z;

        return {
            // Positive X
            Winding{.points = {
                { x, -y, -z},
                { x,  y, -z},
                { x,  y,  z},
                { x, -y,  z},
            },},

            // Negative X
            Winding{.points = {
                {-x, -y, -z},
                {-x, -y,  z},
                {-x,  y,  z},
                {-x,  y, -z},
            },},

            // Positive Y
            Winding{.points = {
                {-x,  y, -z},
                {-x,  y,  z},
                { x,  y,  z},
                { x,  y, -z},
            },},

            // Negative Y
            Winding{.points = {
                {-x, -y, -z},
                { x, -y, -z},
                { x, -y,  z},
                {-x, -y,  z},
            },},

            // Positive Z
            Winding{.points = {
                {-x, -y, z},
                { x, -y, z},
                { x,  y, z},
                {-x,  y, z},
            },},

            // Negative Z
            Winding{.points = {
                {-x, -y, -z},
                {-x,  y, -z},
                { x,  y, -z},
                { x, -y, -z},
            },},
        };
    }

    Result<LeafConnectivity> BuildLeafConnectivity(
        const BspTree& tree,
        const PortalGraph& graph,
        Common::Progress* progress
    ) {
        const size_t count = tree.nodes.size();

        LeafConnectivity result;
        result.solid.assign(count, 0);
        result.adjacency.resize(count);
        result.outside_reachable.assign(count, 0);

        if (progress) {
            progress->Set(0, (count * 2) + graph.portals.size());
        }

        const auto is_leaf = [&](int32_t index) {
            return index >= 0 &&
                static_cast<size_t>(index) < count &&
                tree.nodes[index].plane_index == -1;
        };

        for (size_t i = 0; i < count; ++i) {
            if (tree.nodes[i].plane_index == -1) {
                for (const Brush& brush : tree.nodes[i].brushes) {
                    if (!brush.detail && brush.contents != 0) {
                        result.solid[i] = 1;
                        break;
                    }
                }
            }

            if (progress) {
                progress->Advance();
            }
        }

        std::vector<int32_t> pending;

        const auto reach = [&](int32_t leaf) {
            if (!result.solid[leaf] && !result.outside_reachable[leaf]) {
                result.outside_reachable[leaf] = 1;
                pending.push_back(leaf);
            }
        };

        for (const Portal& portal : graph.portals) {
            const int32_t a = portal.leaves[0];
            const int32_t b = portal.leaves[1];

            if (!is_leaf(a) || (b != -1 && !is_leaf(b))) {
                return Error{
                    "Portal does not reference a leaf.",
                    "leaf connectivity",
                    {},
                };
            }

            if (b == -1) {
                reach(a);
            } else if (!result.solid[a] && !result.solid[b]) {
                result.adjacency[a].push_back(b);
                result.adjacency[b].push_back(a);
            }

            if (progress) {
                progress->Advance();
            }
        }

        for (std::vector<int32_t>& neighbours : result.adjacency) {
            std::sort(neighbours.begin(), neighbours.end());

            neighbours.erase(
                std::unique(neighbours.begin(), neighbours.end()),
                neighbours.end()
            );
        }

        while (!pending.empty()) {
            const int32_t leaf = pending.back();
            pending.pop_back();

            for (const int32_t neighbour : result.adjacency[leaf]) {
                reach(neighbour);
            }

            if (progress) {
                progress->Advance();
            }
        }

        if (progress) {
            progress->Set(progress->GetTotal(), progress->GetTotal());
        }

        return result;
    }

    Result<PortalGraph> BuildPortalGraph(
        const BspTree& tree,
        const glm::vec3& world_bounds,
        float epsilon,
        Common::Progress* progress
    ) {
        if (tree.nodes.empty()) {
            if (progress) {
                progress->Set(0, 0);
            }

            return PortalGraph{};
        }

        if (epsilon <= 0.0f || !std::isfinite(epsilon) ||
            world_bounds.x <= 0.0f ||
            world_bounds.y <= 0.0f ||
            world_bounds.z <= 0.0f ||
            !std::isfinite(world_bounds.x) ||
            !std::isfinite(world_bounds.y) ||
            !std::isfinite(world_bounds.z)) {
            return Error{
                "World bounds and epsilon must be finite, positive values.",
                "portal graph",
                {},
            };
        }

        if (progress) {
            progress->Set(0, tree.nodes.size());
        }

        PortalBuilder builder{
            .tree = tree,
            .epsilon = epsilon,
            .base_extent = glm::length(world_bounds) * 2.0f,
            .progress = progress,
        };
        builder.node_portals.resize(tree.nodes.size());
        builder.visited.assign(tree.nodes.size(), 0);
        builder.constraints = {
            {{ 1.0f,  0.0f,  0.0f}, world_bounds.x},
            {{-1.0f,  0.0f,  0.0f}, world_bounds.x},
            {{ 0.0f,  1.0f,  0.0f}, world_bounds.y},
            {{ 0.0f, -1.0f,  0.0f}, world_bounds.y},
            {{ 0.0f,  0.0f,  1.0f}, world_bounds.z},
            {{ 0.0f,  0.0f, -1.0f}, world_bounds.z},
        };

        // The root starts with the six faces of the world box.
        for (Winding& boundary : GenerateWorldBoundaryWindings(world_bounds)) {
            builder.AddPortal(std::move(boundary), 0, -1, Plane{});
        }

        if (!builder.Visit(0)) {
            return builder.error;
        }

        for (const uint8_t state : builder.visited) {
            if (state == 0) {
                return Error{
                    "BSP contains unreachable nodes.",
                    "portal graph",
                    {},
                };
            }
        }

        PortalGraph graph;

        for (WorkPortal& portal : builder.portals) {
            if (portal.alive) {
                graph.portals.push_back(Portal{
                    std::move(portal.winding),
                    {portal.nodes[0], portal.nodes[1]},
                    portal.plane,
                });
            }
        }

        Result<LeafConnectivity> connectivity = BuildLeafConnectivity(
            tree,
            graph,
            progress
        );

        if (connectivity.HasError()) {
            return connectivity.GetErrors();
        }

        graph.connectivity = std::move(connectivity.Value());

        return graph;
    }
}

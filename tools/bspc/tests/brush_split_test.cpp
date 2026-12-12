#include "ce_bspc/bsp/vis.hpp"
#include "ce_bspc/geometry/brush.hpp"
#include "ce_bspc/bsp/bsp_tree.hpp"
#include "ce_bspc/bsp/portal.hpp"
#include "ce_bspc/geometry/winding.hpp"

#include <glm/gtc/constants.hpp>

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

namespace {
    using namespace CE;
    using namespace CE::BSPC;

    float WindingArea(const Winding& winding) {
        if (winding.points.size() < 3) {
            return 0.0f;
        }

        glm::vec3 area(0.0f);

        for (uint32_t i = 0; i < winding.Size(); ++i) {
            area += glm::cross(
                winding.points[i],
                winding.points[(i + 1) % winding.Size()]
            );
        }

        return glm::length(area) * 0.5f;
    }

    bool HasDuplicatePoints(const Winding& winding, float epsilon) {
        const float epsilon_squared = epsilon * epsilon;

        for (uint32_t i = 0; i < winding.Size(); ++i) {
            const glm::vec3& a = winding.points[i];
            const glm::vec3& b = winding.points[(i + 1) % winding.Size()];

            if (glm::dot(a - b, a - b) <= epsilon_squared) {
                return true;
            }
        }

        return false;
    }

    void Require(bool condition, const char* message) {
        if (!condition) {
            std::cerr << "FAIL: " << message << '\n';
            std::exit(1);
        }
    }

    Brush CreateWall(const glm::vec3& mins, const glm::vec3& maxs) {
        Brush box{.sides = {
            {{{ 1.0f, 0.0f, 0.0f},  maxs.x}, ""},
            {{{-1.0f, 0.0f, 0.0f}, -mins.x}, ""},
            {{{ 0.0f, 1.0f, 0.0f},  maxs.y}, ""},
            {{{ 0.0f,-1.0f, 0.0f}, -mins.y}, ""},
            {{{ 0.0f, 0.0f, 1.0f},  maxs.z}, ""},
            {{{ 0.0f, 0.0f,-1.0f}, -mins.z}, ""},
        }};
        box.contents = 1;
        return box;
    }

    // Six overlapping walls around the space from -64 to +64.
    std::vector<Brush> CreateRoom() {
        std::vector<Brush> walls;

        for (int axis = 0; axis < 3; ++axis) {
            for (const float side : {-1.0f, 1.0f}) {
                glm::vec3 mins(-80.0f);
                glm::vec3 maxs(80.0f);
                mins[axis] = side < 0.0f ? -80.0f : 64.0f;
                maxs[axis] = side < 0.0f ? -64.0f : 80.0f;
                walls.push_back(CreateWall(mins, maxs));
            }
        }

        return walls;
    }

    // True if the empty leaf containing the origin connects to the outside.
    bool OriginReachesOutside(const std::vector<Brush>& brushes) {
        const Result<BspTree> built = BuildBspTree(brushes, 0.01f);
        Require(built.HasValue(), "room BSP build should succeed");
        const BspTree& tree = built.Value();

        const Result<PortalGraph> graph =
            BuildPortalGraph(tree, glm::vec3(256.0f), 0.01f);
        Require(graph.HasValue(), "room portal graph should succeed");

        int32_t index = 0;

        while (tree.nodes[index].plane_index != -1) {
            const BspNode& node = tree.nodes[index];
            const float distance =
                GetNodePlane(tree, node).SignedDistance(glm::vec3(0.0f));
            index = node.children[distance >= 0.0f ? 0 : 1];
        }

        const LeafConnectivity& links = graph.Value().connectivity;
        Require(!links.solid[index], "room centre should be empty");
        return links.outside_reachable[index] != 0;
    }

    Brush CreateCube() {
        return Brush{.sides = {
            {{{ 1.0f, 0.0f, 0.0f}, 5.0f}, "right"},
            {{{-1.0f, 0.0f, 0.0f}, 5.0f}, "left"},
            {{{ 0.0f, 1.0f, 0.0f}, 5.0f}, "top"},
            {{{ 0.0f,-1.0f, 0.0f}, 5.0f}, "bottom"},
            {{{ 0.0f, 0.0f, 1.0f}, 5.0f}, "front"},
            {{{ 0.0f, 0.0f,-1.0f}, 5.0f}, "back"},
        }};
    }

    float BrushVolume(const Brush& brush) {
        float signed_volume = 0.0f;

        for (uint32_t i = 0; i < brush.sides.size(); ++i) {
            const Winding winding = GenerateBrushSideWinding(brush, i, 0.0001f);
            if (winding.points.size() < 3) {
                continue;
            }

            const glm::vec3& origin = winding.points[0];

            for (uint32_t j = 1; j + 1 < winding.points.size(); ++j) {
                signed_volume += glm::dot(
                    origin,
                    glm::cross(winding.points[j], winding.points[j + 1])
                ) / 6.0f;
            }
        }

        return std::abs(signed_volume);
    }

    bool BrushExtents(
        const Brush& brush,
        glm::vec3& minimum,
        glm::vec3& maximum
    ) {
        bool found = false;
        minimum = glm::vec3(std::numeric_limits<float>::max());
        maximum = glm::vec3(std::numeric_limits<float>::lowest());

        for (uint32_t i = 0; i < brush.sides.size(); ++i) {
            const Winding winding = GenerateBrushSideWinding(brush, i, 0.0001f);

            for (const glm::vec3& point : winding.points) {
                minimum = glm::min(minimum, point);
                maximum = glm::max(maximum, point);
                found = true;
            }
        }

        return found;
    }

    glm::vec3 FindCapNormal(const Brush& brush, float plane_distance) {
        for (const BrushSide& side : brush.sides) {
            if (std::abs(side.plane.distance - plane_distance) <= 0.0001f &&
                std::abs(side.plane.normal.x) > 0.9f) {
                return side.plane.normal;
            }
        }

        return glm::vec3(0.0f);
    }

    Brush CreateBox(
        const glm::vec3& minimum,
        const glm::vec3& maximum,
        uint32_t contents = 1
    ) {
        Brush brush;
        brush.contents = contents;
        brush.sides = {
            {{{ 1.0f, 0.0f, 0.0f}, maximum.x}, "", false, true},
            {{{-1.0f, 0.0f, 0.0f}, -minimum.x}, "", false, true},
            {{{ 0.0f, 1.0f, 0.0f}, maximum.y}, "", false, true},
            {{{ 0.0f,-1.0f, 0.0f}, -minimum.y}, "", false, true},
            {{{ 0.0f, 0.0f, 1.0f}, maximum.z}, "", false, true},
            {{{ 0.0f, 0.0f,-1.0f}, -minimum.z}, "", false, true},
        };
        return brush;
    }

    uint32_t WalkLeafContents(
        const BspTree& tree,
        const glm::vec3& point,
        float epsilon
    ) {
        int32_t node_index = 0;

        while (node_index != -1) {
            const BspNode& node = tree.nodes[node_index];

            if (node.plane_index == -1) {
                return GetLeafContents(node);
            }

            Plane plane = tree.planes[node.plane_index / 2];

            if ((node.plane_index & 1) != 0) {
                plane.normal = -plane.normal;
                plane.distance = -plane.distance;
            }

            node_index = plane.SignedDistance(point) > epsilon
                ? node.children[0]
                : node.children[1];
        }

        return 0;
    }

    uint32_t MaxTreeDepth(
        const BspTree& tree,
        int32_t node_index,
        uint32_t depth
    ) {
        if (node_index == -1) {
            return depth;
        }

        const BspNode& node = tree.nodes[node_index];

        if (node.plane_index == -1) {
            return depth;
        }

        return std::max(
            MaxTreeDepth(tree, node.children[0], depth + 1),
            MaxTreeDepth(tree, node.children[1], depth + 1)
        );
    }
}

int main() {
    const Brush cube = CreateCube();

    {
        const auto result = SplitBrush(
            cube,
            Plane{{1.0f, 0.0f, 0.0f}, 0.0f}
        );

        Require(result.HasValue(), "center split should succeed");
        const BrushSplit& split = result.Value();
        Require(split.front.has_value() && split.back.has_value(), "center split needs both halves");
        Require(split.front->sides.size() == 6 && split.back->sides.size() == 6, "center split halves need six sides");

        const float front_volume = BrushVolume(*split.front);
        const float back_volume = BrushVolume(*split.back);
        Require(std::abs(front_volume - 500.0f) <= 0.01f, "front volume should be 500");
        Require(std::abs(back_volume - 500.0f) <= 0.01f, "back volume should be 500");

        const glm::vec3 front_normal = FindCapNormal(*split.front, 0.0f);
        const glm::vec3 back_normal = FindCapNormal(*split.back, 0.0f);
        Require(glm::dot(front_normal, back_normal) < -0.999f, "cap normals should oppose");

        glm::vec3 minimum;
        glm::vec3 maximum;
        Require(BrushExtents(*split.front, minimum, maximum), "front brush needs vertices");
        Require(BrushExtents(*split.back, minimum, maximum), "back brush needs vertices");
    }

    {
        const auto result = SplitBrush(
            cube,
            Plane{{1.0f, 0.0f, 0.0f}, 2.0f}
        );

        Require(result.HasValue(), "off-center split should succeed");
        const BrushSplit& split = result.Value();
        Require(split.front.has_value() && split.back.has_value(), "off-center split needs both halves");

        glm::vec3 front_minimum;
        glm::vec3 front_maximum;
        glm::vec3 back_minimum;
        glm::vec3 back_maximum;
        Require(BrushExtents(*split.front, front_minimum, front_maximum), "front extents missing");
        Require(BrushExtents(*split.back, back_minimum, back_maximum), "back extents missing");

        Require(std::abs(back_minimum.x + 5.0f) <= 0.01f && std::abs(back_maximum.x - 2.0f) <= 0.01f, "back should span -5 to 2");
        Require(std::abs(front_minimum.x - 2.0f) <= 0.01f && std::abs(front_maximum.x - 5.0f) <= 0.01f, "front should span 2 to 5");

        const float original_volume = BrushVolume(cube);
        Require(std::abs(BrushVolume(*split.back) + BrushVolume(*split.front) - original_volume) <= 0.01f, "split volumes should add up");
    }

    {
        const auto result = SplitBrush(
            cube,
            Plane{{1.0f, 0.0f, 0.0f}, -6.0f}
        );

        Require(result.HasValue(), "front-only split should succeed");
        Require(result.Value().front.has_value(), "front-only split needs front");
        Require(!result.Value().back.has_value(), "front-only split must omit back");
    }

    {
        const auto result = SplitBrush(
            cube,
            Plane{{1.0f, 0.0f, 0.0f}, 6.0f}
        );

        Require(result.HasValue(), "back-only split should succeed");
        Require(!result.Value().front.has_value(), "back-only split must omit front");
        Require(result.Value().back.has_value(), "back-only split needs back");
    }

    {
        const auto result = SplitBrush(
            cube,
            Plane{{1.0f, 0.0f, 0.0f}, -5.0f}
        );

        Require(result.HasValue(), "face-touching split should succeed");
        Require(result.Value().front.has_value(), "face touch should retain positive side");
        Require(!result.Value().back.has_value(), "face touch should omit negative side");
    }

    {
        const auto result = SplitBrush(
            cube,
            Plane{{1.0f, 1.0f, 0.0f}, 10.0f}
        );

        Require(result.HasValue(), "edge-touching split should succeed");
        Require(!result.Value().front.has_value(), "edge touch must not create positive volume");
        Require(result.Value().back.has_value(), "edge touch should retain negative side");
    }

    {
        constexpr float epsilon = 0.01f;
        const Brush cube = CreateBox(glm::vec3(-5.0f), glm::vec3(5.0f), 1);
        Result<BspTree> result = BuildBspTree({cube}, epsilon);
        Require(result.HasValue(), "single cube BSP build should succeed");
        const BspTree& tree = result.Value();

        uint32_t solid_leaves = 0;
        for (const BspNode& node : tree.nodes) {
            if (node.plane_index != -1) continue;
            if (GetLeafContents(node) != 0) ++solid_leaves;
            for (const Brush& brush : node.brushes) {
                Require(!ValidateBrush(brush, epsilon).HasError(), "leaf brush should validate");
            }
        }
        Require(solid_leaves == 1, "single cube should produce exactly one solid leaf");
    }

    {
        // One x=0 split produces two half-world leaves.  Their shared portal
        // is a 4x4 square and each leaf has five world-boundary portals.
        BspTree tree;
        tree.planes.push_back(Plane{{1.0f, 0.0f, 0.0f}, 0.0f});
        tree.nodes = {
            BspNode{.plane_index = 0, .children = {1, 2}},
            BspNode{},
            BspNode{},
        };

        const Result<PortalGraph> result = BuildPortalGraph(
            tree, glm::vec3(2.0f), 0.001f
        );
        Require(result.HasValue(), "portal graph build should succeed");

        const PortalGraph& graph = result.Value();
        Require(graph.portals.size() == 11, "split world should have ten boundary portals and one internal portal");

        uint32_t boundary_portals = 0;
        uint32_t internal_portals = 0;

        for (const Portal& portal : graph.portals) {
            Require(WindingArea(portal.winding) > 0.001f, "portals must have area");

            if (portal.leaves[1] == -1) {
                ++boundary_portals;
                Require(
                    portal.leaves[0] == 1 || portal.leaves[0] == 2,
                    "boundary portal must reference a leaf"
                );
                continue;
            }

            ++internal_portals;
            Require(
                portal.leaves[0] == 1 && portal.leaves[1] == 2,
                "internal portal should connect front and back leaves"
            );
            Require(
                std::abs(WindingArea(portal.winding) - 16.0f) <= 0.001f,
                "internal portal should cover the whole split face"
            );

            for (const glm::vec3& point : portal.winding.points) {
                Require(std::abs(point.x) <= 0.001f, "internal portal must lie on x=0");
            }
        }

        Require(boundary_portals == 10, "each half-world should have five boundary portals");
        Require(internal_portals == 1, "split world should have one internal portal");
    }

    {
        // A second split in the root's front half must divide the root portal
        // as well as create its own portal: three leaf-to-leaf portals total.
        BspTree tree;
        tree.planes = {
            Plane{{1.0f, 0.0f, 0.0f}, 0.0f},
            Plane{{0.0f, 1.0f, 0.0f}, 0.0f},
        };
        tree.nodes = {
            BspNode{.plane_index = 0, .children = {1, 2}},
            BspNode{.plane_index = 2, .children = {3, 4}},
            BspNode{},
            BspNode{},
            BspNode{},
        };

        const Result<PortalGraph> result = BuildPortalGraph(
            tree, glm::vec3(2.0f), 0.001f
        );
        Require(result.HasValue(), "nested portal graph build should succeed");

        uint32_t internal_portals = 0;

        for (const Portal& portal : result.Value().portals) {
            if (portal.leaves[1] == -1) {
                continue;
            }

            ++internal_portals;
            Require(
                std::abs(WindingArea(portal.winding) - 8.0f) <= 0.001f,
                "each nested internal portal should cover one half face"
            );
        }

        Require(internal_portals == 3, "nested split should create three internal portals");
    }

    {
        constexpr float epsilon = 0.01f;
        const Brush first = CreateBox(glm::vec3(-5.0f), glm::vec3(5.0f), 1);
        const Brush second = CreateBox(glm::vec3(-2.0f), glm::vec3(8.0f), 2);
        Result<BspTree> result = BuildBspTree({first, second}, epsilon);
        Require(result.HasValue(), "overlapping cube BSP build should succeed");
        const BspTree& tree = result.Value();

        for (uint32_t sample = 0; sample < 1000; ++sample) {
            const float x = -8.0f + static_cast<float>(sample % 10) * 1.7f;
            const float y = -8.0f + static_cast<float>((sample / 10) % 10) * 1.7f;
            const float z = -8.0f + static_cast<float>((sample / 100) % 10) * 1.7f;
            const glm::vec3 point(x, y, z);
            const bool original_inside = IsPointInsideBrush(first, point, epsilon) ||
                IsPointInsideBrush(second, point, epsilon);
            const bool leaf_inside = WalkLeafContents(tree, point, epsilon) != 0;
            if (original_inside != leaf_inside) {
                int32_t diagnostic_node = 0;
                for (;;) {
                    const BspNode& diagnostic = tree.nodes[diagnostic_node];
                    if (diagnostic.plane_index == -1) {
                        std::cerr << " leaf_brushes=" << diagnostic.brushes.size();
                        break;
                    }
                    Plane diagnostic_plane = tree.planes[diagnostic.plane_index / 2];
                    if ((diagnostic.plane_index & 1) != 0) {
                        diagnostic_plane.normal = -diagnostic_plane.normal;
                        diagnostic_plane.distance = -diagnostic_plane.distance;
                    }
                    diagnostic_node = diagnostic_plane.SignedDistance(point) > epsilon
                        ? diagnostic.children[0]
                        : diagnostic.children[1];
                }
                std::cerr << "Mismatch at " << point.x << ',' << point.y << ','
                    << point.z << " original=" << original_inside
                    << " leaf=" << leaf_inside << '\n';
            }
            Require(original_inside == leaf_inside,
                "leaf contents should match original brush union");
        }

        for (const BspNode& node : tree.nodes) {
            if (node.plane_index != -1) continue;
            for (const Brush& brush : node.brushes) {
                Require(!ValidateBrush(brush, epsilon).HasError(),
                    "overlap leaf brush should validate");
            }
        }
    }

    {
        constexpr float epsilon = 0.01f;
        const Brush cube = CreateBox(glm::vec3(-5.0f), glm::vec3(5.0f), 1);
        const Plane plane{{1.0f, 0.0f, 0.0f}, 0.0f};
        Result<BrushSplit> split = SplitBrush(cube, plane, epsilon);
        Require(split.HasValue(), "spanning split should succeed");
        Require(split.Value().front.has_value() && split.Value().back.has_value(),
            "spanning split needs both pieces");

        const float original_volume = BrushVolume(cube);
        const float front_volume = BrushVolume(*split.Value().front);
        const float back_volume = BrushVolume(*split.Value().back);
        Require(std::abs(front_volume + back_volume - original_volume) <= 0.1f,
            "split volumes should sum to the original volume");
    }

    {
        constexpr float epsilon = 0.01f;
        const Brush cube = CreateBox(glm::vec3(-5.0f), glm::vec3(5.0f), 1);
        const Plane on_face{{1.0f, 0.0f, 0.0f}, -5.0f};
        const BrushClass classification = ClassifyBrush(cube, on_face, epsilon);
        Require(classification == BrushClass::Front || classification == BrushClass::Back,
            "brush face on splitter plane must not be OnPlane");
    }

    {
        constexpr float epsilon = 0.01f;
        std::mt19937 random(0xC0FFEEu);
        std::uniform_real_distribution<float> coordinate(-20.0f, 20.0f);
        std::uniform_real_distribution<float> size(0.5f, 4.0f);

        std::vector<Brush> brushes;
        for (uint32_t i = 0; i < 50; ++i) {
            const float cx = coordinate(random);
            const float cy = coordinate(random);
            const float cz = coordinate(random);
            const float sx = size(random);
            const float sy = size(random);
            const float sz = size(random);
            brushes.push_back(CreateBox(
                glm::vec3(cx - sx, cy - sy, cz - sz),
                glm::vec3(cx + sx, cy + sy, cz + sz),
                1u
            ));
        }

        const std::vector<Brush> original_brushes = brushes;
        Result<BspTree> result = BuildBspTree(std::move(brushes), epsilon);
        Require(result.HasValue(), "randomized BSP build should terminate");
        const BspTree& tree = result.Value();
        Require(MaxTreeDepth(tree, 0, 0) <= tree.planes.size(),
            "BSP depth must not exceed distinct plane count");

        for (uint32_t sample = 0; sample < 200; ++sample) {
            const glm::vec3 point(
                coordinate(random),
                coordinate(random),
                coordinate(random)
            );

            bool original_inside = false;
            for (const Brush& brush : original_brushes) {
                if (IsPointInsideBrush(brush, point, epsilon)) {
                    original_inside = true;
                    break;
                }
            }

            const bool leaf_inside = WalkLeafContents(tree, point, epsilon) != 0;
            Require(original_inside == leaf_inside,
                "random point contents should match the original brush union");
        }
    }

    // ---- Tests added with the correctness / performance pass ----

    {
        // Plane::Normalize must not move a near-axial plane when it snaps.
        Plane tilted{{1.0f, 0.002f, 0.0f}, 1000.0f};
        const glm::vec3 point_on_plane = glm::vec3(1000.0f, 0.0f, 0.0f) /
            glm::length(glm::vec3(1.0f, 0.002f, 0.0f)) *
            1.0f;
        (void)point_on_plane;
        const glm::vec3 anchor = glm::normalize(glm::vec3(1.0f, 0.002f, 0.0f)) *
            (1000.0f / glm::length(glm::vec3(1.0f, 0.002f, 0.0f)));
        tilted.Normalize();
        Require(tilted.normal == glm::vec3(1.0f, 0.0f, 0.0f), "near-axial normal should snap");
        Require(std::abs(tilted.SignedDistance(anchor)) <= 0.001f,
            "snapping must keep the plane through its original anchor point");

        Plane moved{{0.0f, 1.0f, 0.0f}, 2.0f};
        moved.Translate(glm::vec3(0.0f, 3.0f, 0.0f));
        Require(std::abs(moved.distance - 5.0f) <= 1e-6f, "Translate should shift distance");
    }

    {
        // Windings: every cube face is a 4-point outward-facing quad.
        for (uint32_t i = 0; i < 6; ++i) {
            const Winding w = GenerateBrushSideWinding(cube, i, 0.0001f);
            Require(w.Size() == 4, "cube face should have four vertices");
            glm::vec3 area(0.0f);
            for (uint32_t j = 0; j < w.Size(); ++j) {
                area += glm::cross(w.points[j], w.points[(j + 1) % w.Size()]);
            }
            Require(glm::dot(area, cube.sides[i].plane.normal) > 0.0f,
                "winding must face outward");
        }

        // An open brush (no cap) must not produce huge faces.
        Brush open = CreateCube();
        open.sides.pop_back();
        Require(GenerateBrushSideWinding(open, 0, 0.0001f).Empty(),
            "open side must not produce a winding");
    }

    {
        // A wedge with a slanted face splits and conserves volume.
        Brush wedge;
        wedge.contents = 1;
        const float inv = 0.70710678f;
        wedge.sides = {
            {{{ 1.0f, 0.0f, 0.0f}, 4.0f}, "", false, true},
            {{{-1.0f, 0.0f, 0.0f}, 4.0f}, "", false, true},
            {{{ 0.0f, 0.0f, 1.0f}, 4.0f}, "", false, true},
            {{{ 0.0f, 0.0f,-1.0f}, 4.0f}, "", false, true},
            {{{ 0.0f,-1.0f, 0.0f}, 8.0f}, "", false, true},
            {{{ 0.0f, inv, inv}, 0.0f}, "", false, true},
        };
        Require(!ValidateBrush(wedge, 0.01f).HasError(), "wedge should validate");

        const float original = BrushVolume(wedge);
        Require(original > 1.0f, "wedge should have volume");

        const Plane planes[] = {
            Plane{{1.0f, 0.0f, 0.0f}, 1.0f},
            Plane{{0.0f, 1.0f, 0.0f}, -3.0f},
            Plane{{0.6f, 0.0f, 0.8f}, 0.5f},
        };
        for (const Plane& plane : planes) {
            const auto split = SplitBrush(wedge, plane, 0.01f);
            Require(split.HasValue(), "wedge split should succeed");
            float sum = 0.0f;
            if (split.Value().front) sum += BrushVolume(*split.Value().front);
            if (split.Value().back) sum += BrushVolume(*split.Value().back);
            Require(std::abs(sum - original) <= 0.05f, "wedge split must conserve volume");
        }
    }

    {
        // OnPlane / far-away classification.
        constexpr float epsilon = 0.01f;
        const Brush far_cube = CreateBox(glm::vec3(100.0f), glm::vec3(101.0f), 1);
        Require(ClassifyBrush(far_cube, Plane{{1.0f, 0.0f, 0.0f}, 0.0f}, epsilon) == BrushClass::Front,
            "far brush must classify by position");
        Require(ClassifyBrush(far_cube, Plane{{1.0f, 0.0f, 0.0f}, 500.0f}, epsilon) == BrushClass::Back,
            "far brush behind plane must be Back");
        // Bounds fast path and exact path must agree.
        std::mt19937 rng(7);
        std::uniform_real_distribution<float> dist(-3.0f, 3.0f);
        for (int i = 0; i < 500; ++i) {
            Plane p{glm::normalize(glm::vec3(dist(rng), dist(rng), dist(rng) + 0.1f)), dist(rng)};
            const BrushGeometry g = ComputeBrushGeometry(cube, 0.0001f);
            bool front = false, back = false;
            for (const glm::vec3& v : g.vertices) {
                const float d = p.SignedDistance(v);
                front |= d > epsilon;
                back |= d < -epsilon;
            }
            const BrushClass expected = front && back ? BrushClass::Spanning
                : front ? BrushClass::Front
                : back ? BrushClass::Back : BrushClass::OnPlane;
            Require(ClassifyBrush(g, p, epsilon) == expected,
                "bounds fast path must match exact classification");
        }
    }

    {
        // Nothing may be lost: a thin slab lying on a splitter plane must
        // survive in the tree (it used to be dropped as OnPlane).
        constexpr float epsilon = 0.01f;
        const Brush big = CreateBox(glm::vec3(-5.0f), glm::vec3(5.0f), 1);
        const Brush slab = CreateBox(glm::vec3(-20.0f, -20.0f, 7.995f),
            glm::vec3(20.0f, 20.0f, 8.005f), 2);
        Result<BspTree> result = BuildBspTree({big, slab}, epsilon);
        Require(result.HasValue(), "slab build should succeed");
        const BspTree& tree = result.Value();
        Require(WalkLeafContents(tree, glm::vec3(0.0f, 0.0f, 8.0f), epsilon) == 2,
            "thin slab must remain solid");
        Require(WalkLeafContents(tree, glm::vec3(0.0f, 0.0f, 0.0f), epsilon) == 1,
            "big cube must remain solid");
        Require(WalkLeafContents(tree, glm::vec3(0.0f, 0.0f, 12.0f), epsilon) == 0,
            "empty space must remain empty");
        Require(tree.stats.degenerate_brushes_dropped == 0, "no brush should be dropped");
    }

    {
        // Detail brushes land in every leaf region they overlap.
        constexpr float epsilon = 0.01f;
        const Brush a = CreateBox(glm::vec3(-10.0f, -10.0f, -10.0f), glm::vec3(-2.0f, 10.0f, 10.0f), 1);
        const Brush b = CreateBox(glm::vec3(2.0f, -10.0f, -10.0f), glm::vec3(10.0f, 10.0f, 10.0f), 1);
        Brush detail = CreateBox(glm::vec3(-4.0f, -1.0f, -1.0f), glm::vec3(4.0f, 1.0f, 1.0f), 4);
        detail.detail = true;
        Result<BspTree> result = BuildBspTree({a, b, detail}, epsilon);
        Require(result.HasValue(), "detail build should succeed");
        const BspTree& tree = result.Value();
        Require(WalkLeafContents(tree, glm::vec3(0.0f, 0.0f, 0.0f), epsilon) == 4,
            "detail brush must be present in the gap");
        Require(WalkLeafContents(tree, glm::vec3(-3.5f, 0.0f, 0.0f), epsilon) != 0,
            "detail brush overlapping a structural leaf must be present");
        // Detail brushes never split the tree, so leaf contents are coarse;
        // only leaves they don't touch are guaranteed empty.
        Require(WalkLeafContents(tree, glm::vec3(0.0f, 15.0f, 0.0f), epsilon) == 0,
            "space beyond every brush must be empty");
    }

    {
        // Random brushes with rotated (non-axial) bounding planes.
        constexpr float epsilon = 0.01f;
        std::mt19937 random(1234u);
        std::uniform_real_distribution<float> pos(-8.0f, 8.0f);
        std::uniform_real_distribution<float> angle(0.2f, 1.2f);
        std::vector<Brush> brushes;
        for (int i = 0; i < 12; ++i) {
            Brush box = CreateBox(glm::vec3(-2.0f), glm::vec3(2.0f), 1);
            const float a = angle(random);
            const glm::vec3 axis = glm::normalize(glm::vec3(0.3f, 1.0f, 0.2f));
            const glm::quat q = glm::angleAxis(a, axis);
            const glm::vec3 offset(pos(random), pos(random), pos(random));
            for (BrushSide& side : box.sides) {
                side.plane.Rotate(q);
                side.plane.Translate(offset);
            }
            brushes.push_back(box);
        }
        for (const Brush& b : brushes) {
            Require(!ValidateBrush(b, epsilon).HasError(), "rotated brush should validate");
        }
        Result<BspTree> result = BuildBspTree(brushes, epsilon);
        Require(result.HasValue(), "rotated BSP build should succeed");
        const BspTree& tree = result.Value();
        Require(tree.stats.degenerate_brushes_dropped == 0, "rotated build must drop nothing");

        std::uniform_real_distribution<float> sample(-12.0f, 12.0f);
        for (int i = 0; i < 2000; ++i) {
            const glm::vec3 point(sample(random), sample(random), sample(random));
            bool inside = false;
            bool near_surface = false;
            for (const Brush& b : brushes) {
                inside |= IsPointInsideBrush(b, point, epsilon);
                // Skip points within a few epsilon of any face; tolerance bands
                // legitimately disagree there.
                bool in_wide = IsPointInsideBrush(b, point, epsilon * 6.0f);
                bool in_narrow = IsPointInsideBrush(b, point, -epsilon * 6.0f);
                near_surface |= in_wide && !in_narrow;
            }
            if (near_surface) continue;
            Require(inside == (WalkLeafContents(tree, point, epsilon) != 0),
                "rotated BSP contents must match the brush union");
        }
    }

    {
        const std::vector<uint32_t> priority = {8u, 2u, 1u};
        Require(ResolveContents(3u, priority) == 2u, "highest priority flag should win");
        Require(ResolveContents(16u, priority) == 16u, "unlisted contents pass through");
    }

    {
        // Timing printout (not asserted) for a bigger map.
        constexpr float epsilon = 0.01f;
        std::mt19937 random(99u);
        std::uniform_real_distribution<float> coordinate(-60.0f, 60.0f);
        std::uniform_real_distribution<float> size(1.0f, 5.0f);
        std::vector<Brush> brushes;
        for (uint32_t i = 0; i < 400; ++i) {
            const float cx = coordinate(random);
            const float cy = coordinate(random);
            const float cz = coordinate(random);
            const float s = size(random);
            brushes.push_back(CreateBox(
                glm::vec3(cx - s, cy - s, cz - s),
                glm::vec3(cx + s, cy + s, cz + s), 1u));
        }
        const auto start = std::chrono::steady_clock::now();
        Result<BspTree> result = BuildBspTree(brushes, epsilon);
        const auto elapsed = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start).count();
        Require(result.HasValue(), "400 brush build should succeed");
        std::cout << "400-brush build: " << elapsed << " ms, "
                  << result.Value().nodes.size() << " nodes, "
                  << "split_failures=" << result.Value().stats.split_failures << '\n';
    }

    {
        constexpr float epsilon = 0.001f;

        // A square in the XY plane, centered around the origin.
        Winding square{
            .points = {
                {-5.0f, -5.0f, 0.0f},
                { 5.0f, -5.0f, 0.0f},
                { 5.0f,  5.0f, 0.0f},
                {-5.0f,  5.0f, 0.0f},
            }
        };

        const float original_area = WindingArea(square);

        Require(original_area == 100.0f, "square area should be 100");

        // Test 1: Split square through its center.
        {
            const Plane plane{{1.0f, 0.0f, 0.0f}, 0.0f};

            const WindingSplit split = SplitWinding(
                square,
                plane,
                epsilon
            );

            Require(!split.front.Empty(), "center split needs front winding");
            Require(!split.back.Empty(), "center split needs back winding");

            Require(split.front.Size() == 4, "front should have four points");
            Require(split.back.Size() == 4, "back should have four points");

            Require(
                std::abs(WindingArea(split.front) - 50.0f) <= epsilon,
                "front area should be 50"
            );

            Require(
                std::abs(WindingArea(split.back) - 50.0f) <= epsilon,
                "back area should be 50"
            );

            Require(
                std::abs(
                    WindingArea(split.front) +
                    WindingArea(split.back) -
                    original_area
                ) <= epsilon,
                "split areas should add up to original area"
            );

            Require(
                !HasDuplicatePoints(split.front, epsilon),
                "front must not contain duplicate points"
            );

            Require(
                !HasDuplicatePoints(split.back, epsilon),
                "back must not contain duplicate points"
            );
        }

        // Test 2: Split square off-center.
        {
            const Plane plane{{1.0f, 0.0f, 0.0f}, 2.0f};

            const WindingSplit split = SplitWinding(
                square,
                plane,
                epsilon
            );

            Require(!split.front.Empty(), "off-center front should exist");
            Require(!split.back.Empty(), "off-center back should exist");

            Require(
                std::abs(WindingArea(split.front) - 30.0f) <= epsilon,
                "front area should be 30"
            );

            Require(
                std::abs(WindingArea(split.back) - 70.0f) <= epsilon,
                "back area should be 70"
            );
        }

        // Test 3: Entirely front.
        {
            const Plane plane{{1.0f, 0.0f, 0.0f}, -6.0f};

            const WindingSplit split = SplitWinding(
                square,
                plane,
                epsilon
            );

            Require(!split.front.Empty(), "front-only split needs front");
            Require(split.back.Empty(), "front-only split must omit back");

            Require(
                std::abs(WindingArea(split.front) - original_area) <= epsilon,
                "front-only split must preserve area"
            );
        }

        // Test 4: Entirely back.
        {
            const Plane plane{{1.0f, 0.0f, 0.0f}, 6.0f};

            const WindingSplit split = SplitWinding(
                square,
                plane,
                epsilon
            );

            Require(split.front.Empty(), "back-only split must omit front");
            Require(!split.back.Empty(), "back-only split needs back");

            Require(
                std::abs(WindingArea(split.back) - original_area) <= epsilon,
                "back-only split must preserve area"
            );
        }

        // Test 5: Entirely on plane.
        {
            const Plane plane{{0.0f, 0.0f, 1.0f}, 0.0f};

            const WindingSplit split = SplitWinding(
                square,
                plane,
                epsilon
            );

            Require(!split.front.Empty(), "on-plane winding needs front");
            Require(!split.back.Empty(), "on-plane winding needs back");

            Require(
                std::abs(WindingArea(split.front) - original_area) <= epsilon,
                "on-plane front must preserve area"
            );

            Require(
                std::abs(WindingArea(split.back) - original_area) <= epsilon,
                "on-plane back must preserve area"
            );
        }

        // Test 6: ChopWinding keeps only the back half.
        {
            const Plane plane{{1.0f, 0.0f, 0.0f}, 0.0f};

            const Winding chopped = ChopWinding(
                square,
                plane,
                epsilon
            );

            Require(!chopped.Empty(), "chop should produce a winding");

            Require(
                std::abs(WindingArea(chopped) - 50.0f) <= epsilon,
                "chop should preserve only the back half"
            );

            for (const glm::vec3& point : chopped.points) {
                Require(
                    plane.SignedDistance(point) <= epsilon,
                    "chopped points must be behind the plane"
                );
            }
        }

        // Test 7: Degenerate input.
        {
            Winding line{
                .points = {
                    {0.0f, 0.0f, 0.0f},
                    {5.0f, 0.0f, 0.0f},
                }
            };

            const WindingSplit split = SplitWinding(
                line,
                Plane{{1.0f, 0.0f, 0.0f}, 0.0f},
                epsilon
            );

            Require(split.front.Empty(), "line front should be empty");
            Require(split.back.Empty(), "line back should be empty");
        }

        // Test 8: Split along an existing edge.
        {
            const Plane plane{{1.0f, 0.0f, 0.0f}, -5.0f};

            const WindingSplit split = SplitWinding(
                square,
                plane,
                epsilon
            );

            Require(!split.front.Empty(), "edge split should retain front");
            Require(split.back.Empty(), "edge split should omit back");

            Require(
                std::abs(WindingArea(split.front) - original_area) <= epsilon,
                "edge split should preserve original area"
            );
        }

        std::cout << "Winding split tests passed.\n";
    }

    // Leaf connectivity: sealed and leaking rooms.
    {
        Require(!OriginReachesOutside(CreateRoom()), "sealed room should not leak");

        std::vector<Brush> open_room = CreateRoom();
        open_room.pop_back();
        Require(OriginReachesOutside(open_room), "missing wall should leak");

        std::vector<Brush> detail_wall = CreateRoom();
        detail_wall.back().detail = true;
        Require(OriginReachesOutside(detail_wall), "detail wall should not seal");

        std::vector<Brush> empty_wall = CreateRoom();
        empty_wall.back().contents = 0;
        Require(OriginReachesOutside(empty_wall), "contentless wall should not seal");

        // Replace the +Z wall with two slabs that leave a 1 unit slit.
        std::vector<Brush> slit = open_room;
        slit.push_back(CreateWall({-80.0f, -80.0f, 64.0f}, {0.0f, 80.0f, 80.0f}));
        slit.push_back(CreateWall({1.0f, -80.0f, 64.0f}, {80.0f, 80.0f, 80.0f}));
        Require(OriginReachesOutside(slit), "narrow slit should leak");

        // A rotated room must stay sealed despite non-axial planes.
        std::vector<Brush> rotated = CreateRoom();
        const glm::quat turn = glm::angleAxis(
            0.6f, glm::normalize(glm::vec3(1.0f, 2.0f, 3.0f)));

        for (Brush& wall : rotated) {
            for (BrushSide& side : wall.sides) {
                side.plane.Rotate(turn);
            }
        }

        Require(!OriginReachesOutside(rotated), "rotated room should not leak");

        std::cout << "Leaf connectivity tests passed.\n";
    }

    {
        // A slightly tilted brush far from the origin: its side planes snap to
        // the axes, and geometry must be built from those same snapped planes.
        // This used to recurse until the builder hit its depth limit.
        Brush tilted;
        tilted.contents = 1;
        const glm::quat rotation = glm::angleAxis(
            0.002f, glm::normalize(glm::vec3(1.0f, 0.0f, 1.0f)));

        for (int axis = 0; axis < 3; ++axis) {
            for (const float sign : {1.0f, -1.0f}) {
                Plane plane;
                plane.normal[axis] = sign;
                plane.distance = 4.0f;
                plane.Rotate(rotation);
                plane.Translate(glm::vec3(60.0f, 40.0f, 50.0f));
                tilted.sides.push_back({plane});
            }
        }

        Require(!BuildBspTree({tilted}).HasError(),
            "slightly tilted brush should build");
    }

    // ---- PVS ----
    {
        const auto box = [](glm::vec3 a, glm::vec3 b) {
            Brush brush;
            brush.contents = 1;
            brush.sides = {
                {{{1, 0, 0}, b.x}}, {{{-1, 0, 0}, -a.x}},
                {{{0, 1, 0}, b.y}}, {{{0, -1, 0}, -a.y}},
                {{{0, 0, 1}, b.z}}, {{{0, 0, -1}, -a.z}},
            };
            return brush;
        };

        // A sealed zigzag corridor: the two ends cannot see each other.
        std::vector<Brush> maze = {
            box({-132, -132, -36}, {132, 132, -32}),
            box({-132, -132, 32}, {132, 132, 36}),
            box({-132, -132, -32}, {-128, 132, 32}),
            box({128, -132, -32}, {132, 132, 32}),
            box({-128, -132, -32}, {128, -128, 32}),
            box({-128, 128, -32}, {128, 132, 32}),
            box({-68, -128, -32}, {-60, 96, 32}),
            box({-4, -96, -32}, {4, 128, 32}),
            box({60, -128, -32}, {68, 96, 32}),
        };

        const auto tree = BuildBspTree(maze);
        Require(!tree.HasError(), "vis maze should build");
        const auto graph = BuildPortalGraph(tree.Value(), glm::vec3(200.0f), 0.01f);
        Require(!graph.HasError(), "vis maze portals should build");
        const auto result = BuildVis(tree.Value(), graph.Value());
        Require(!result.HasError(), "vis should build");
        const VisData& vis = result.Value();

        const auto cluster_at = [&](const glm::vec3& point) {
            int32_t index = 0;

            while (tree.Value().nodes[index].plane_index != -1) {
                const BspNode& node = tree.Value().nodes[index];
                const bool front = GetNodePlane(tree.Value(), node)
                    .SignedDistance(point) > 0.0f;
                index = node.children[front ? 0 : 1];
            }

            return vis.node_cluster[index];
        };

        const int32_t left = cluster_at({-100.0f, 1.0f, 1.0f});
        const int32_t middle = cluster_at({-30.0f, 1.0f, 1.0f});
        const int32_t right = cluster_at({100.0f, 1.0f, 1.0f});

        Require(vis.CanSee(left, left), "a cluster sees itself");
        Require(!vis.CanSee(left, right), "corridor ends must be hidden");
        Require(vis.CanSee(left, middle) == vis.CanSee(middle, left),
            "visibility must be symmetric");

        const std::vector<uint8_t> lump = SerializeVis(vis);
        std::vector<uint8_t> row;

        for (uint32_t c = 0; c < vis.cluster_count; ++c) {
            Require(DecompressVisRow(lump.data(), lump.size(), c, row),
                "vis row should decompress");
            Require(std::equal(row.begin(), row.end(),
                vis.bits.begin() + c * vis.RowBytes()),
                "vis row should round trip");
        }

        Require(!DecompressVisRow(lump.data(), 3, 0, row),
            "truncated vis lump should be rejected");

        std::cout << "PVS tests passed.\n";
    }

    std::cout << "All brush split and BSP tests passed.\n";
    return 0;
}
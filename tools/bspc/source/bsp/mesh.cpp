#include "ce_bspc/bsp/mesh.hpp"

#include "ce_bspc/geometry/brush.hpp"
#include "ce_bspc/geometry/winding.hpp"

#include <glm/common.hpp>
#include <glm/geometric.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <numeric>
#include <set>
#include <unordered_map>
#include <utility>

namespace CE::BSPC {
    namespace {
        struct RawFace {
            Winding winding;
            glm::vec3 normal{0.0f};
            float distance = 0.0f;
            uint32_t material = 0;

            // Empty leaves this face touches (BspTree::nodes indices).
            std::vector<int32_t> leaves;

            bool alive = true;
        };

        int32_t Quantize(float value, float step) {
            return static_cast<int32_t>(std::lround(value / step));
        }

        // Sum of cross products = 2 * area * normal, independent of origin.
        glm::vec3 WindingNormal(const Winding& winding) {
            glm::vec3 sum(0.0f);

            for (size_t i = 0; i < winding.points.size(); ++i) {
                sum += glm::cross(
                    winding.points[i],
                    winding.points[(i + 1) % winding.points.size()]
                );
            }

            return sum;
        }

        // Axis-aligned projection (Quake style). u_dir / v_dir are the world
        // directions along which u and v increase.
        void ProjectionAxes(
            const glm::vec3& normal,
            glm::vec3& u_dir,
            glm::vec3& v_dir
        ) {
            const glm::vec3 a = glm::abs(normal);

            if (a.x >= a.y && a.x >= a.z) {
                u_dir = {0.0f, 1.0f, 0.0f};
                v_dir = {0.0f, 0.0f, -1.0f};
            } else if (a.y >= a.z) {
                u_dir = {1.0f, 0.0f, 0.0f};
                v_dir = {0.0f, 0.0f, -1.0f};
            } else {
                u_dir = {1.0f, 0.0f, 0.0f};
                v_dir = {0.0f, 1.0f, 0.0f};
            }
        }

        // Orientation-sensitive key: material, normal and the sorted set of
        // quantised vertices.
        std::vector<int32_t> FaceKey(const RawFace& face, float step) {
            std::vector<std::array<int32_t, 3>> quantised;
            quantised.reserve(face.winding.points.size());

            for (const glm::vec3& p : face.winding.points) {
                quantised.push_back({
                    Quantize(p.x, step),
                    Quantize(p.y, step),
                    Quantize(p.z, step),
                });
            }

            std::sort(quantised.begin(), quantised.end());

            std::vector<int32_t> key;
            key.reserve(4 + quantised.size() * 3);

            key.push_back(static_cast<int32_t>(face.material));
            key.push_back(Quantize(face.normal.x, 1e-3f));
            key.push_back(Quantize(face.normal.y, 1e-3f));
            key.push_back(Quantize(face.normal.z, 1e-3f));

            for (const auto& q : quantised) {
                key.insert(key.end(), q.begin(), q.end());
            }

            return key;
        }

        // Removes collinear vertices and rejects concave polygons. The
        // winding must be CCW around `normal` (unit length).
        bool CleanPolygon(Winding& winding, const glm::vec3& normal) {
            constexpr float kConcave = 1e-4f;
            constexpr float kCollinear = 1e-5f;

            bool changed = true;

            while (changed) {
                changed = false;

                const size_t n = winding.points.size();

                if (n < 3) {
                    return false;
                }

                for (size_t i = 0; i < n; ++i) {
                    const glm::vec3 prev = winding.points[(i + n - 1) % n];
                    const glm::vec3 cur = winding.points[i];
                    const glm::vec3 next = winding.points[(i + 1) % n];

                    glm::vec3 e0 = cur - prev;
                    glm::vec3 e1 = next - cur;

                    const float l0 = glm::length(e0);
                    const float l1 = glm::length(e1);

                    if (l0 < 1e-6f || l1 < 1e-6f) {
                        winding.points.erase(winding.points.begin() + i);
                        changed = true;
                        break;
                    }

                    e0 /= l0;
                    e1 /= l1;

                    const float turn = glm::dot(glm::cross(e0, e1), normal);

                    if (turn < -kConcave) {
                        return false;
                    }

                    if (turn <= kCollinear) {
                        // Straight through is fine (drop the vertex). A
                        // reversal is a spike: refuse.
                        if (glm::dot(e0, e1) <= 0.0f) {
                            return false;
                        }

                        winding.points.erase(winding.points.begin() + i);
                        changed = true;
                        break;
                    }
                }
            }

            return winding.points.size() >= 3;
        }

        // Joins two windings across a shared edge. The edge appears reversed
        // in `b` because both are CCW around the same normal.
        bool TryMergeWindings(
            const Winding& a,
            const Winding& b,
            const glm::vec3& normal,
            float epsilon,
            Winding& out
        ) {
            const size_t na = a.points.size();
            const size_t nb = b.points.size();
            const float e2 = epsilon * epsilon;

            const auto same = [&](const glm::vec3& x, const glm::vec3& y) {
                const glm::vec3 d = x - y;
                return glm::dot(d, d) <= e2;
            };

            bool found = false;
            size_t ia = 0;
            size_t ib = 0;

            for (size_t i = 0; i < na && !found; ++i) {
                const glm::vec3& p1 = a.points[i];
                const glm::vec3& p2 = a.points[(i + 1) % na];

                for (size_t j = 0; j < nb; ++j) {
                    if (same(b.points[j], p2) &&
                        same(b.points[(j + 1) % nb], p1)) {
                        found = true;
                        ia = i;
                        ib = j;
                        break;
                    }
                }
            }

            if (!found) {
                return false;
            }

            Winding merged;
            merged.points.reserve(na + nb - 2);

            // a: p2 ... a[i-1], p1
            for (size_t k = 1; k <= na; ++k) {
                merged.points.push_back(a.points[(ia + k) % na]);
            }

            // b: everything after p1 up to (not including) p2
            for (size_t k = 2; k < nb; ++k) {
                merged.points.push_back(b.points[(ib + k) % nb]);
            }

            if (!CleanPolygon(merged, normal)) {
                return false;
            }

            out = std::move(merged);
            return true;
        }

        void MergeGroup(
            std::vector<RawFace>& faces,
            std::vector<size_t> group,
            float epsilon,
            uint32_t& merges
        ) {
            for (size_t i = 0; i < group.size(); ++i) {
                bool again = true;

                while (again) {
                    again = false;

                    for (size_t j = i + 1; j < group.size(); ++j) {
                        RawFace& target = faces[group[i]];
                        RawFace& source = faces[group[j]];

                        Winding merged;

                        if (!TryMergeWindings(
                                target.winding,
                                source.winding,
                                target.normal,
                                epsilon,
                                merged)) {
                            continue;
                        }

                        target.winding = std::move(merged);

                        target.leaves.insert(
                            target.leaves.end(),
                            source.leaves.begin(),
                            source.leaves.end()
                        );

                        source.alive = false;
                        group.erase(group.begin() + j);

                        ++merges;
                        again = true;
                        break;
                    }
                }
            }
        }

        void MergeCoplanarFaces(
            std::vector<RawFace>& faces,
            const MeshOptions& options,
            MeshStats& stats
        ) {
            std::map<std::array<int32_t, 6>, std::vector<size_t>> groups;

            for (size_t i = 0; i < faces.size(); ++i) {
                const RawFace& f = faces[i];

                groups[{
                    static_cast<int32_t>(f.material),
                    Quantize(f.normal.x, 1e-4f),
                    Quantize(f.normal.y, 1e-4f),
                    Quantize(f.normal.z, 1e-4f),
                    Quantize(f.distance, 0.01f),
                    0,
                }].push_back(i);
            }

            for (auto& [key, group] : groups) {
                if (group.size() < 2 || group.size() > options.max_merge_group) {
                    continue;
                }

                MergeGroup(faces, group, options.epsilon, stats.faces_merged);
            }

            faces.erase(
                std::remove_if(
                    faces.begin(),
                    faces.end(),
                    [](const RawFace& f) { return !f.alive; }
                ),
                faces.end()
            );
        }

        class PointGrid {
        public:
            explicit PointGrid(float cell) : mCell(cell) {}

            uint32_t Add(const glm::vec3& p, float epsilon) {
                std::vector<uint32_t>& bucket = mCells[KeyFor(p)];
                const float e2 = epsilon * epsilon;

                for (const uint32_t index : bucket) {
                    const glm::vec3 d = mPoints[index] - p;

                    if (glm::dot(d, d) <= e2) {
                        return index;
                    }
                }

                const uint32_t index = static_cast<uint32_t>(mPoints.size());
                mPoints.push_back(p);
                bucket.push_back(index);
                return index;
            }

            const glm::vec3& Point(uint32_t index) const {
                return mPoints[index];
            }

            // Collects points strictly inside the edge a->b (within epsilon
            // of the line), with their parameter t along the edge.
            void FindOnEdge(
                const glm::vec3& a,
                const glm::vec3& b,
                float epsilon,
                std::vector<std::pair<float, uint32_t>>& out
            ) const {
                const glm::vec3 d = b - a;
                const float length = glm::length(d);

                if (length <= epsilon * 2.0f) {
                    return;
                }

                const float length2 = length * length;
                const float t_margin = epsilon / length;

                // Long (especially diagonal) edges would cover enormous
                // cell boxes, so query them in short segments.
                const int segments = std::max(
                    1,
                    static_cast<int>(std::ceil(length / (mCell * 4.0f)))
                );

                for (int s = 0; s < segments; ++s) {
                    const glm::vec3 sa =
                        a + d * (static_cast<float>(s) / segments);
                    const glm::vec3 sb =
                        a + d * (static_cast<float>(s + 1) / segments);

                    const glm::vec3 lo = glm::min(sa, sb) - epsilon;
                    const glm::vec3 hi = glm::max(sa, sb) + epsilon;

                    const glm::ivec3 c0 = CellOf(lo);
                    const glm::ivec3 c1 = CellOf(hi);

                    for (int x = c0.x; x <= c1.x; ++x) {
                        for (int y = c0.y; y <= c1.y; ++y) {
                            for (int z = c0.z; z <= c1.z; ++z) {
                                const auto it = mCells.find(Key(x, y, z));

                                if (it == mCells.end()) {
                                    continue;
                                }

                                for (const uint32_t index : it->second) {
                                    const glm::vec3& p = mPoints[index];

                                    const float t =
                                        glm::dot(p - a, d) / length2;

                                    if (t <= t_margin || t >= 1.0f - t_margin) {
                                        continue;
                                    }

                                    const glm::vec3 offset = p - (a + d * t);

                                    if (glm::dot(offset, offset) >
                                        epsilon * epsilon) {
                                        continue;
                                    }

                                    out.emplace_back(t, index);
                                }
                            }
                        }
                    }
                }
            }

        private:
            glm::ivec3 CellOf(const glm::vec3& p) const {
                return {
                    static_cast<int>(std::floor(p.x / mCell)),
                    static_cast<int>(std::floor(p.y / mCell)),
                    static_cast<int>(std::floor(p.z / mCell)),
                };
            }

            uint64_t KeyFor(const glm::vec3& p) const {
                const glm::ivec3 c = CellOf(p);
                return Key(c.x, c.y, c.z);
            }

            static uint64_t Key(int x, int y, int z) {
                constexpr int kOffset = 1 << 20;
                constexpr uint64_t kMask = 0x1FFFFF;

                return (static_cast<uint64_t>(x + kOffset) & kMask) |
                    ((static_cast<uint64_t>(y + kOffset) & kMask) << 21) |
                    ((static_cast<uint64_t>(z + kOffset) & kMask) << 42);
            }

            float mCell;
            std::vector<glm::vec3> mPoints;
            std::unordered_map<uint64_t, std::vector<uint32_t>> mCells;
        };

        // Inserts every vertex of any face that lies on another face's edge
        // into that edge, so neighbouring faces share identical vertices
        // along their seams.
        void FixTJunctions(
            std::vector<RawFace>& faces,
            float epsilon,
            MeshStats& stats
        ) {
            PointGrid grid(128.0f);

            for (const RawFace& face : faces) {
                for (const glm::vec3& p : face.winding.points) {
                    grid.Add(p, epsilon);
                }
            }

            std::vector<std::pair<float, uint32_t>> hits;

            for (RawFace& face : faces) {
                const std::vector<glm::vec3>& points = face.winding.points;
                const size_t n = points.size();

                Winding fixed;
                fixed.points.reserve(n + 4);

                for (size_t i = 0; i < n; ++i) {
                    const glm::vec3& a = points[i];
                    const glm::vec3& b = points[(i + 1) % n];

                    fixed.points.push_back(a);

                    hits.clear();
                    grid.FindOnEdge(a, b, epsilon, hits);

                    std::sort(hits.begin(), hits.end());
                    hits.erase(
                        std::unique(
                            hits.begin(),
                            hits.end(),
                            [](const auto& l, const auto& r) {
                                return l.second == r.second;
                            }
                        ),
                        hits.end()
                    );

                    for (const auto& hit : hits) {
                        fixed.points.push_back(grid.Point(hit.second));
                        ++stats.tjunction_vertices_added;
                    }
                }

                face.winding = std::move(fixed);
            }
        }

        // Ear clipping. Unlike a fan, every polygon edge (including the
        // collinear points T-junction fixing inserted) stays a triangle
        // edge, so the seams remain watertight.
        void Triangulate(
            const std::vector<glm::vec3>& points,
            const glm::vec3& normal,
            uint32_t base,
            std::vector<uint32_t>& out
        ) {
            std::vector<uint32_t> ring(points.size());
            std::iota(ring.begin(), ring.end(), 0u);

            while (ring.size() > 3) {
                bool clipped = false;
                const size_t n = ring.size();

                for (size_t k = 0; k < n; ++k) {
                    const uint32_t prev = ring[(k + n - 1) % n];
                    const uint32_t cur = ring[k];
                    const uint32_t next = ring[(k + 1) % n];

                    const float turn = glm::dot(
                        glm::cross(
                            points[cur] - points[prev],
                            points[next] - points[cur]
                        ),
                        normal
                    );

                    if (turn > 1e-6f) {
                        out.push_back(base + prev);
                        out.push_back(base + cur);
                        out.push_back(base + next);
                        ring.erase(ring.begin() + k);
                        clipped = true;
                        break;
                    }
                }

                if (!clipped) {
                    // Degenerate input; fall back to a fan.
                    for (size_t i = 1; i + 1 < ring.size(); ++i) {
                        out.push_back(base + ring[0]);
                        out.push_back(base + ring[i]);
                        out.push_back(base + ring[i + 1]);
                    }

                    return;
                }
            }

            if (ring.size() == 3) {
                out.push_back(base + ring[0]);
                out.push_back(base + ring[1]);
                out.push_back(base + ring[2]);
            }
        }

        void EmitFace(
            const RawFace& face,
            float units_per_uv,
            BspMesh& mesh,
            MeshFace& out_face
        ) {
            glm::vec3 u_dir;
            glm::vec3 v_dir;
            ProjectionAxes(face.normal, u_dir, v_dir);

            glm::vec3 tangent =
                u_dir - face.normal * glm::dot(u_dir, face.normal);

            tangent = glm::length(tangent) > 1e-6f
                ? glm::normalize(tangent)
                : u_dir;

            const float sign =
                glm::dot(glm::cross(face.normal, tangent), v_dir) < 0.0f
                    ? -1.0f
                    : 1.0f;

            const uint32_t base = static_cast<uint32_t>(mesh.vertices.size());
            const float inverse = 1.0f / units_per_uv;

            for (const glm::vec3& point : face.winding.points) {
                MeshVertex vertex;
                vertex.position = point;
                vertex.normal = face.normal;
                vertex.tangent = glm::vec4(tangent, sign);
                vertex.uv = {
                    glm::dot(point, u_dir) * inverse,
                    glm::dot(point, v_dir) * inverse,
                };

                mesh.vertices.push_back(vertex);
            }

            out_face.material = face.material;
            out_face.first_index = static_cast<uint32_t>(mesh.indices.size());

            Triangulate(face.winding.points, face.normal, base, mesh.indices);

            out_face.index_count =
                static_cast<uint32_t>(mesh.indices.size()) -
                out_face.first_index;
        }

        struct LeafMarker {
            const BspTree& tree;
            const std::vector<uint8_t>& solid;
            float epsilon;

            // Pushes the winding down the tree and collects every empty leaf
            // it touches. A winding lying on a node plane goes down both
            // sides (SplitWinding returns it as both front and back).
            void Mark(
                int32_t node_index,
                const Winding& winding,
                std::vector<int32_t>& out
            ) const {
                if (node_index < 0 ||
                    node_index >= static_cast<int32_t>(tree.nodes.size())) {
                    return;
                }

                const BspNode& node = tree.nodes[node_index];

                if (node.plane_index == -1) {
                    if (!solid[node_index]) {
                        out.push_back(node_index);
                    }

                    return;
                }

                const WindingSplit split = SplitWinding(
                    winding,
                    GetNodePlane(tree, node),
                    epsilon
                );

                if (!split.front.Empty()) {
                    Mark(node.children[0], split.front, out);
                }

                if (!split.back.Empty()) {
                    Mark(node.children[1], split.back, out);
                }
            }
        };
    }

    Result<BspMesh> BuildBspMesh(
        const BspTree& tree,
        const MeshOptions& options,
        Common::Progress* progress
    ) {
        if (options.units_per_uv <= 0.0f ||
            !std::isfinite(options.units_per_uv) ||
            options.epsilon <= 0.0f ||
            !std::isfinite(options.epsilon)) {
            return Error{
                "units_per_uv and epsilon must be finite and positive.",
                "BuildBspMesh",
                {},
            };
        }

        BspMesh mesh;
        const size_t node_count = tree.nodes.size();

        mesh.leaf_ranges.assign(node_count, LeafFaceRange{});

        if (node_count == 0) {
            return mesh;
        }

        // Leaf classification: same rule as BuildLeafConnectivity.
        std::vector<uint8_t> solid(node_count, 0);

        for (size_t i = 0; i < node_count; ++i) {
            if (tree.nodes[i].plane_index != -1) {
                continue;
            }

            for (const Brush& brush : tree.nodes[i].brushes) {
                if (!brush.detail && brush.contents != 0) {
                    solid[i] = 1;
                    break;
                }
            }
        }

        // Step 1: gather faces from every leaf brush.
        std::vector<RawFace> raw;
        std::unordered_map<std::string, uint32_t> material_lookup;

        if (progress) {
            progress->Reset(node_count);
        }

        for (size_t i = 0; i < node_count; ++i) {
            if (progress) {
                progress->Advance();
            }

            const BspNode& node = tree.nodes[i];

            if (node.plane_index != -1) {
                continue;
            }

            for (const Brush& brush : node.brushes) {
                const BrushGeometry geometry =
                    ComputeBrushGeometry(brush, options.epsilon);

                if (geometry.Empty()) {
                    continue;
                }

                for (size_t s = 0; s < brush.sides.size(); ++s) {
                    const BrushSide& side = brush.sides[s];

                    if (!side.visible || side.on_node) {
                        continue;
                    }

                    if (s >= geometry.windings.size() ||
                        geometry.windings[s].Empty()) {
                        continue;
                    }

                    if (options.skip_empty_material &&
                        side.material_path.empty()) {
                        ++mesh.stats.faces_skipped_no_material;
                        continue;
                    }

                    RawFace face;
                    face.winding = geometry.windings[s];

                    // Trust the geometry, not the winding order we were
                    // handed: flip if it disagrees with the side's plane.
                    const glm::vec3 geometric = WindingNormal(face.winding);

                    if (glm::length(geometric) < 1e-8f) {
                        continue;
                    }

                    if (glm::dot(geometric, side.plane.normal) < 0.0f) {
                        std::reverse(
                            face.winding.points.begin(),
                            face.winding.points.end()
                        );
                    }

                    face.normal = glm::normalize(side.plane.normal);
                    face.distance = side.plane.distance;

                    auto [it, inserted] = material_lookup.try_emplace(
                        side.material_path,
                        static_cast<uint32_t>(mesh.materials.size())
                    );

                    if (inserted) {
                        mesh.materials.push_back(side.material_path);
                    }

                    face.material = it->second;
                    raw.push_back(std::move(face));
                }
            }
        }

        mesh.stats.faces_generated = static_cast<uint32_t>(raw.size());

        // Step 2: dedupe.
        if (options.dedupe_faces) {
            std::set<std::vector<int32_t>> seen;
            std::vector<RawFace> unique;
            unique.reserve(raw.size());

            for (RawFace& face : raw) {
                if (seen.insert(FaceKey(face, options.epsilon)).second) {
                    unique.push_back(std::move(face));
                } else {
                    ++mesh.stats.faces_deduped;
                }
            }

            raw = std::move(unique);
        }

        // Step 3: record touched leaves and cull buried faces.
        const LeafMarker marker{tree, solid, options.epsilon};

        if (progress) {
            progress->Reset(raw.size());
        }

        for (RawFace& face : raw) {
            if (progress) {
                progress->Advance();
            }

            marker.Mark(0, face.winding, face.leaves);

            if (face.leaves.empty()) {
                face.alive = false;
                ++mesh.stats.faces_culled_buried;
            }
        }

        raw.erase(
            std::remove_if(
                raw.begin(),
                raw.end(),
                [](const RawFace& f) { return !f.alive; }
            ),
            raw.end()
        );

        // Step 4: merge coplanar neighbours.
        if (options.merge_faces) {
            MergeCoplanarFaces(raw, options, mesh.stats);
        }

        // Step 5: T-junctions. Must run after merging, which removes
        // collinear vertices that neighbours may still depend on.
        if (options.fix_tjunctions) {
            FixTJunctions(raw, options.epsilon, mesh.stats);
        }

        // Step 6: sort by material and emit.
        std::stable_sort(
            raw.begin(),
            raw.end(),
            [](const RawFace& a, const RawFace& b) {
                return a.material < b.material;
            }
        );

        std::vector<std::vector<uint32_t>> per_leaf(node_count);
        mesh.faces.reserve(raw.size());

        for (RawFace& face : raw) {
            std::sort(face.leaves.begin(), face.leaves.end());
            face.leaves.erase(
                std::unique(face.leaves.begin(), face.leaves.end()),
                face.leaves.end()
            );

            const uint32_t face_id = static_cast<uint32_t>(mesh.faces.size());

            MeshFace out_face;
            EmitFace(face, options.units_per_uv, mesh, out_face);
            mesh.faces.push_back(out_face);

            for (const int32_t leaf : face.leaves) {
                per_leaf[leaf].push_back(face_id);
            }
        }

        mesh.stats.faces_final = static_cast<uint32_t>(mesh.faces.size());

        for (size_t i = 0; i < node_count; ++i) {
            mesh.leaf_ranges[i].first =
                static_cast<uint32_t>(mesh.leaf_faces.size());
            mesh.leaf_ranges[i].count =
                static_cast<uint32_t>(per_leaf[i].size());

            mesh.leaf_faces.insert(
                mesh.leaf_faces.end(),
                per_leaf[i].begin(),
                per_leaf[i].end()
            );
        }

        return mesh;
    }
}

#include "ce_bspc/bsp/bsp_tree.hpp"

#include "ce_bspc/geometry/geometry.hpp"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <limits>
#include <string>
#include <thread>
#include <unordered_map>

namespace CE::BSPC {
    namespace {
        // A brush plus everything the builder would otherwise recompute for
        // every node: windings, vertices, bounds, volume and normalized side
        // planes.
        struct WorkBrush {
            GeometricBrush gb;
            std::vector<Plane> side_planes;
        };

        WorkBrush MakeWork(GeometricBrush gb) {
            WorkBrush work;
            work.side_planes.reserve(gb.brush.sides.size());

            for (const BrushSide& side : gb.brush.sides) {
                Plane plane = side.plane;
                plane.Normalize();
                work.side_planes.push_back(plane);
            }

            work.gb = std::move(gb);
            return work;
        }

        bool PlanesCoplanar(const Plane& a, const Plane& b, float epsilon) {
            return PlanesEqual(a, b, epsilon) ||
                PlanesOpposite(a, b, epsilon);
        }

        Plane DecodePlane(const BspTree& tree, int32_t encoded) {
            const int32_t plane_index = encoded / 2;
            Plane plane = tree.planes[plane_index];

            if ((encoded & 1) != 0) {
                plane.normal = -plane.normal;
                plane.distance = -plane.distance;
            }

            return plane;
        }

        // Runs fn(i) for i in [0, count). Work is interleaved across threads
        // only when `cost` (a rough operation count) is large enough to pay for
        // the threads. fn must only write to its own slot.
        template <typename Fn>
        void ParallelFor(size_t count, size_t cost, Fn&& fn) {
            const size_t hardware = std::thread::hardware_concurrency();
            const size_t threads = std::min<size_t>(hardware == 0 ? 1 : hardware, 8);

            if (threads <= 1 || cost < 200000 || count < threads * 2) {
                for (size_t i = 0; i < count; ++i) {
                    fn(i);
                }
                return;
            }

            std::vector<std::thread> pool;
            pool.reserve(threads - 1);

            for (size_t t = 1; t < threads; ++t) {
                pool.emplace_back([&, t]() {
                    for (size_t i = t; i < count; i += threads) {
                        fn(i);
                    }
                });
            }

            for (size_t i = 0; i < count; i += threads) {
                fn(i);
            }

            for (std::thread& thread : pool) {
                thread.join();
            }
        }

        // Spatial hash key for a plane, canonicalised so a plane and its
        // opposite share a bucket. Cell borders can split two near-equal
        // planes into different buckets; that only costs a duplicate
        // candidate, never a wrong merge, because bucket hits are re-checked
        // with PlanesEqual/PlanesOpposite.
        struct PlaneKey {
            int32_t nx;
            int32_t ny;
            int32_t nz;
            int32_t d;

            bool operator==(const PlaneKey&) const = default;
        };

        struct PlaneKeyHash {
            size_t operator()(const PlaneKey& key) const {
                size_t h = static_cast<uint32_t>(key.nx) * 73856093u;
                h ^= static_cast<uint32_t>(key.ny) * 19349663u;
                h ^= static_cast<uint32_t>(key.nz) * 83492791u;
                h ^= static_cast<uint32_t>(key.d) * 2654435761u;
                return h;
            }
        };

        PlaneKey MakePlaneKey(const Plane& plane) {
            constexpr float kTiny = 1e-3f;
            Plane p = plane;

            const bool flip =
                p.normal.x < -kTiny ||
                (std::abs(p.normal.x) <= kTiny &&
                    (p.normal.y < -kTiny ||
                        (std::abs(p.normal.y) <= kTiny && p.normal.z < 0.0f)));

            if (flip) {
                p.normal = -p.normal;
                p.distance = -p.distance;
            }

            return PlaneKey{
                static_cast<int32_t>(std::lround(p.normal.x * 128.0f)),
                static_cast<int32_t>(std::lround(p.normal.y * 128.0f)),
                static_cast<int32_t>(std::lround(p.normal.z * 128.0f)),
                static_cast<int32_t>(std::lround(p.distance * 2.0f)),
            };
        }

        struct PlaneEntry {
            Plane plane;
            int32_t facing = 0;
            bool candidate = false;
        };

        std::optional<Plane> SelectSplitterWork(
            const std::vector<WorkBrush>& brushes,
            float epsilon
        ) {
            // One pass over every side: group coplanar sides (which gives the
            // "facing" count) and collect candidate planes, replacing the
            // quadratic candidate-dedupe and facing loops.
            std::vector<PlaneEntry> entries;
            std::vector<uint32_t> candidate_order;
            std::unordered_map<PlaneKey, std::vector<uint32_t>, PlaneKeyHash> buckets;

            for (const WorkBrush& work : brushes) {
                if (work.gb.brush.detail) {
                    continue;
                }

                for (uint32_t i = 0; i < work.gb.brush.sides.size(); ++i) {
                    const Plane& plane = work.side_planes[i];
                    std::vector<uint32_t>& bucket = buckets[MakePlaneKey(plane)];

                    uint32_t found = std::numeric_limits<uint32_t>::max();

                    for (const uint32_t entry_index : bucket) {
                        if (PlanesCoplanar(plane, entries[entry_index].plane, epsilon)) {
                            found = entry_index;
                            break;
                        }
                    }

                    if (found == std::numeric_limits<uint32_t>::max()) {
                        found = static_cast<uint32_t>(entries.size());
                        entries.push_back(PlaneEntry{plane, 0, false});
                        bucket.push_back(found);
                    }

                    PlaneEntry& entry = entries[found];
                    ++entry.facing;

                    if (!work.gb.brush.sides[i].on_node && !entry.candidate) {
                        entry.candidate = true;
                        entry.plane = plane;
                        candidate_order.push_back(found);
                    }
                }
            }

            if (candidate_order.empty()) {
                return std::nullopt;
            }

            std::vector<int32_t> scores(candidate_order.size());

            ParallelFor(
                candidate_order.size(),
                candidate_order.size() * brushes.size(),
                [&](size_t k) {
                    const PlaneEntry& entry = entries[candidate_order[k]];
                    const Plane& candidate = entry.plane;

                    int32_t splits = 0;
                    int32_t front = 0;
                    int32_t back = 0;

                    for (const WorkBrush& other : brushes) {
                        if (other.gb.brush.detail) {
                            continue;
                        }

                        const BrushClass classification = ClassifyBrush(
                            other.gb.geometry,
                            candidate,
                            epsilon
                        );

                        if (classification == BrushClass::Front) {
                            ++front;
                        } else if (classification == BrushClass::Back) {
                            ++back;
                        } else if (classification == BrushClass::Spanning) {
                            ++splits;
                        }
                    }

                    const bool axial =
                        ((candidate.normal.x == 1.0f || candidate.normal.x == -1.0f) &&
                            candidate.normal.y == 0.0f && candidate.normal.z == 0.0f) ||
                        ((candidate.normal.y == 1.0f || candidate.normal.y == -1.0f) &&
                            candidate.normal.x == 0.0f && candidate.normal.z == 0.0f) ||
                        ((candidate.normal.z == 1.0f || candidate.normal.z == -1.0f) &&
                            candidate.normal.x == 0.0f && candidate.normal.y == 0.0f);

                    scores[k] =
                        5 * entry.facing - 5 * splits -
                        std::abs(front - back) + (axial ? 5 : 0);
                }
            );

            // Sequential argmax in candidate order keeps the result
            // deterministic regardless of thread count (first best wins).
            size_t best = 0;

            for (size_t k = 1; k < scores.size(); ++k) {
                if (scores[k] > scores[best]) {
                    best = k;
                }
            }

            return entries[candidate_order[best]].plane;
        }

        void MarkCoplanarSides(
            std::vector<WorkBrush>& brushes,
            const Plane& splitter,
            float epsilon
        ) {
            for (WorkBrush& work : brushes) {
                const BrushGeometry& geometry = work.gb.geometry;

                if (!geometry.Empty()) {
                    const glm::vec3 center = (geometry.mins + geometry.maxs) * 0.5f;
                    const glm::vec3 half = (geometry.maxs - geometry.mins) * 0.5f;
                    const float radius =
                        std::abs(splitter.normal.x) * half.x +
                        std::abs(splitter.normal.y) * half.y +
                        std::abs(splitter.normal.z) * half.z;

                    if (std::abs(splitter.SignedDistance(center)) - radius > epsilon) {
                        continue;
                    }
                }

                for (uint32_t i = 0; i < work.gb.brush.sides.size(); ++i) {
                    if (PlanesCoplanar(work.side_planes[i], splitter, epsilon)) {
                        work.gb.brush.sides[i].on_node = true;
                    }
                }
            }
        }

        Result<int32_t> BuildNode(
            BspTree& tree,
            std::vector<WorkBrush> brushes,
            float epsilon,
            uint32_t depth
        ) {
            // if (depth > 1024) {
            //     return Error{
            //         "BSP recursion exceeded the safety limit.",
            //         "BSP build",
            //         {},
            //     };
            // }

            tree.stats.max_depth = std::max(tree.stats.max_depth, depth);

            std::optional<Plane> splitter = SelectSplitterWork(brushes, epsilon);

            if (!splitter.has_value()) {
                BspNode leaf;
                leaf.brushes.reserve(brushes.size());

                for (WorkBrush& work : brushes) {
                    leaf.brushes.push_back(std::move(work.gb.brush));
                }

                tree.nodes.push_back(std::move(leaf));
                return static_cast<int32_t>(tree.nodes.size() - 1);
            }

            const int32_t encoded_plane = InternPlane(
                tree,
                splitter.value(),
                epsilon
            );
            const Plane split_plane = DecodePlane(tree, encoded_plane);

            std::vector<WorkBrush> front_brushes;
            std::vector<WorkBrush> back_brushes;

            for (WorkBrush& work : brushes) {
                if (work.gb.brush.detail) {
                    continue;
                }

                const BrushClass classification = ClassifyBrush(
                    work.gb.geometry,
                    split_plane,
                    epsilon
                );

                if (classification == BrushClass::Front) {
                    front_brushes.push_back(std::move(work));
                } else if (classification == BrushClass::Back) {
                    back_brushes.push_back(std::move(work));
                } else if (classification == BrushClass::OnPlane) {
                    if (work.gb.geometry.Empty()) {
                        ++tree.stats.degenerate_brushes_dropped;
                        continue;
                    }

                    // A brush hugging the splitter plane can't be assigned to
                    // one side. Keeping it on both sides never loses volume;
                    // the old code discarded it entirely.
                    ++tree.stats.on_plane_duplicates;
                    front_brushes.push_back(work);
                    back_brushes.push_back(std::move(work));
                } else {
                    const Result<GeometricBrushSplit> split_result =
                        SplitGeometricBrush(work.gb, split_plane, epsilon);

                    if (split_result.HasError()) {
                        // The brush can't be cut cleanly (sliver / epsilon
                        // problem). Keep the whole brush on both sides: each
                        // child only ever answers queries inside its own half
                        // space, so contents stay correct. The old fallback
                        // moved it to one side only, which dropped the other
                        // half's volume from the tree.
                        ++tree.stats.split_failures;
                        front_brushes.push_back(work);
                        back_brushes.push_back(std::move(work));
                        continue;
                    }

                    GeometricBrushSplit split = split_result.Value();

                    if (split.front.has_value()) {
                        front_brushes.push_back(MakeWork(std::move(*split.front)));
                    }

                    if (split.back.has_value()) {
                        back_brushes.push_back(MakeWork(std::move(*split.back)));
                    }
                }
            }

            brushes.clear();
            brushes.shrink_to_fit();

            MarkCoplanarSides(front_brushes, split_plane, epsilon);
            MarkCoplanarSides(back_brushes, split_plane, epsilon);

            const int32_t node_index = static_cast<int32_t>(tree.nodes.size());
            tree.nodes.emplace_back();

            Result<int32_t> front_result = BuildNode(
                tree,
                std::move(front_brushes),
                epsilon,
                depth + 1
            );

            if (front_result.HasError()) {
                return front_result.GetError();
            }

            const int32_t front_index = front_result.Value();

            Result<int32_t> back_result = BuildNode(
                tree,
                std::move(back_brushes),
                epsilon,
                depth + 1
            );

            if (back_result.HasError()) {
                return back_result.GetError();
            }

            const int32_t back_index = back_result.Value();

            BspNode& node = tree.nodes[node_index];
            node.plane_index = encoded_plane;
            node.children[0] = front_index;
            node.children[1] = back_index;

            return node_index;
        }

        Status InsertDetailAtNode(
            BspTree& tree,
            int32_t node_index,
            GeometricBrush brush,
            float epsilon
        ) {
            BspNode& node = tree.nodes[node_index];

            if (node.plane_index == -1) {
                node.brushes.push_back(std::move(brush.brush));
                return Status{};
            }

            const int32_t front_child = node.children[0];
            const int32_t back_child = node.children[1];
            const Plane plane = DecodePlane(tree, node.plane_index);

            const BrushClass classification = ClassifyBrush(
                brush.geometry,
                plane,
                epsilon
            );

            if (classification == BrushClass::Front) {
                return InsertDetailAtNode(
                    tree, front_child, std::move(brush), epsilon
                );
            }

            if (classification == BrushClass::Back) {
                return InsertDetailAtNode(
                    tree, back_child, std::move(brush), epsilon
                );
            }

            if (classification == BrushClass::OnPlane) {
                if (brush.geometry.Empty()) {
                    ++tree.stats.degenerate_brushes_dropped;
                    return Status{};
                }

                // Previously sent to the front child only, which lost the
                // brush for queries on the back side of the plane.
                ++tree.stats.on_plane_duplicates;

                const Status front_status = InsertDetailAtNode(
                    tree, front_child, brush, epsilon
                );

                if (front_status.HasError()) {
                    return front_status.GetError();
                }

                return InsertDetailAtNode(
                    tree, back_child, std::move(brush), epsilon
                );
            }

            const Result<GeometricBrushSplit> split_result =
                SplitGeometricBrush(brush, plane, epsilon);

            if (split_result.HasError()) {
                ++tree.stats.split_failures;

                const Status front_status = InsertDetailAtNode(
                    tree, front_child, brush, epsilon
                );

                if (front_status.HasError()) {
                    return front_status.GetError();
                }

                return InsertDetailAtNode(
                    tree, back_child, std::move(brush), epsilon
                );
            }

            GeometricBrushSplit split = split_result.Value();

            if (split.front.has_value()) {
                const Status front_status = InsertDetailAtNode(
                    tree, front_child, std::move(*split.front), epsilon
                );

                if (front_status.HasError()) {
                    return front_status.GetError();
                }
            }

            if (split.back.has_value()) {
                const Status back_status = InsertDetailAtNode(
                    tree, back_child, std::move(*split.back), epsilon
                );

                if (back_status.HasError()) {
                    return back_status;
                }
            }

            return Status{};
        }
    }

    int32_t InternPlane(BspTree& tree, const Plane& input, float epsilon) {
        Plane plane = input;
        plane.Normalize();

        for (uint32_t i = 0; i < tree.planes.size(); ++i) {
            const Plane& existing = tree.planes[i];

            if (PlanesEqual(plane, existing)) {
                return static_cast<int32_t>(i * 2);
            }

            if (PlanesOpposite(plane, existing)) {
                return static_cast<int32_t>((i * 2) + 1);
            }
        }

        tree.planes.push_back(plane);
        return static_cast<int32_t>((tree.planes.size() - 1) * 2);
    }

    BrushClass ClassifyBrush(
        const BrushGeometry& geometry,
        const Plane& plane,
        float epsilon
    ) {
        if (geometry.vertices.empty()) {
            return BrushClass::OnPlane;
        }

        // Fast path: if the bounding box is entirely on one side there is no
        // need to look at vertices. A small slack keeps this conservative so
        // the result always agrees with the exact vertex test below.
        constexpr float kSlack = 1e-4f;

        const glm::vec3 center = (geometry.mins + geometry.maxs) * 0.5f;
        const glm::vec3 half = (geometry.maxs - geometry.mins) * 0.5f;
        const float radius =
            std::abs(plane.normal.x) * half.x +
            std::abs(plane.normal.y) * half.y +
            std::abs(plane.normal.z) * half.z;
        const float center_distance = plane.SignedDistance(center);

        if (center_distance - radius > epsilon + kSlack) {
            return BrushClass::Front;
        }

        if (center_distance + radius < -epsilon - kSlack) {
            return BrushClass::Back;
        }

        bool has_front = false;
        bool has_back = false;

        for (const glm::vec3& point : geometry.vertices) {
            const float distance = plane.SignedDistance(point);

            if (distance > epsilon) {
                has_front = true;
            } else if (distance < -epsilon) {
                has_back = true;
            }
        }

        if (has_front && has_back) {
            return BrushClass::Spanning;
        }

        if (has_front) {
            return BrushClass::Front;
        }

        if (has_back) {
            return BrushClass::Back;
        }

        return BrushClass::OnPlane;
    }

    BrushClass ClassifyBrush(
        const Brush& brush,
        const Plane& plane,
        float epsilon
    ) {
        return ClassifyBrush(
            ComputeBrushGeometry(brush, epsilon),
            plane,
            epsilon
        );
    }

    std::optional<Plane> SelectSplitter(
        const std::vector<Brush>& brushes,
        float epsilon
    ) {
        std::vector<WorkBrush> work;
        work.reserve(brushes.size());

        for (const Brush& brush : brushes) {
            work.push_back(MakeWork(MakeGeometricBrush(brush, epsilon)));
        }

        return SelectSplitterWork(work, epsilon);
    }


    Result<BspTree> BuildBspTree(
        std::vector<Brush> brushes,
        float epsilon,
        Common::Progress* progress
    ) {
        BspTree tree;

        if (progress) {
            progress->Set(0, brushes.size());
        }

        // Validate and compute geometry exactly once per structural brush.
        std::vector<WorkBrush> structural;
        structural.reserve(brushes.size());

        for (Brush& brush : brushes) {
            if (brush.detail) {
                if (progress) {
                    progress->Advance();
                }

                continue;
            }

            GeometricBrush geometric = MakeGeometricBrush(
                std::move(brush),
                epsilon
            );

            const Status status = ValidateBrush(
                geometric.brush,
                geometric.geometry,
                epsilon
            );

            if (status.HasError()) {
                return status.GetError();
            }

            structural.push_back(MakeWork(std::move(geometric)));

            if (progress) {
                progress->Advance();
            }
        }

        tree.nodes.reserve(structural.size() * 2 + 1);

        Result<int32_t> root_result = BuildNode(
            tree,
            std::move(structural),
            epsilon,
            0
        );

        if (root_result.HasError()) {
            return root_result.GetError();
        }

        std::vector<Brush> detail_brushes;

        for (const Brush& brush : brushes) {
            if (brush.detail) {
                detail_brushes.push_back(brush);
            }
        }

        // Detail insertion starts its own progress phase.
        const Status detail_status = InsertDetailBrushes(
            tree,
            detail_brushes,
            epsilon,
            progress
        );

        if (detail_status.HasError()) {
            return detail_status.GetError();
        }

        return tree;
    }

    Status InsertDetailBrushes(
        BspTree& tree,
        const std::vector<Brush>& brushes,
        float epsilon,
        Common::Progress* progress
    ) {
        if (progress) {
            progress->Set(0, brushes.size());
        }

        if (tree.nodes.empty()) {
            if (progress) {
                progress->Set(brushes.size(), brushes.size());
            }

            return Status{};
        }

        for (const Brush& brush : brushes) {
            if (!brush.detail) {
                if (progress) {
                    progress->Advance();
                }

                continue;
            }

            GeometricBrush geometric = MakeGeometricBrush(brush, epsilon);

            if (geometric.geometry.Empty()) {
                ++tree.stats.degenerate_brushes_dropped;

                if (progress) {
                    progress->Advance();
                }

                continue;
            }

            const Status status = InsertDetailAtNode(
                tree,
                0,
                std::move(geometric),
                epsilon
            );

            if (progress) {
                progress->Advance();
            }

            if (status.HasError()) {
                return status.GetError();
            }
        }

        return Status{};
    }

    uint32_t GetLeafContents(const BspNode& node) {
        uint32_t contents = 0;

        for (const Brush& brush : node.brushes) {
            contents |= brush.contents;
        }

        return contents;
    }

    uint32_t ResolveContents(
        uint32_t contents,
        const std::vector<uint32_t>& priority_high_to_low
    ) {
        for (const uint32_t flag : priority_high_to_low) {
            if ((contents & flag) != 0) {
                return flag;
            }
        }

        return contents;
    }

    Plane GetNodePlane(const BspTree& tree, const BspNode& node) {
        const int32_t encoded = node.plane_index;
        const int32_t plane_index = encoded / 2;

        Plane plane = tree.planes[plane_index];

        if ((encoded & 1) != 0) {
            plane.normal = -plane.normal;
            plane.distance = -plane.distance;
        }

        return plane;
    }
}

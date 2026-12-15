#include "ce_bspc/bsp/vis.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <deque>
#include <numeric>
#include <thread>

namespace CE::BSPC {
    namespace {
        using Bits = std::vector<uint64_t>;

        bool Test(const Bits& bits, size_t i) {
            return (bits[i / 64] >> (i % 64)) & 1u;
        }

        void Set(Bits& bits, size_t i) {
            bits[i / 64] |= uint64_t{1} << (i % 64);
        }

        // Fixed capacity, so the recursive search never allocates for windings.
        struct Poly {
            static constexpr int kMax = 64;
            std::array<glm::vec3, kMax> p;
            int count = 0;
        };

        // Keeps the part of `poly` in front of the plane. If the result would
        // not fit, the polygon is left whole, which only reduces culling.
        void KeepFront(Poly& poly, const Plane& plane, float epsilon) {
            std::array<float, Poly::kMax> d;
            bool front = false;
            bool back = false;

            for (int i = 0; i < poly.count; ++i) {
                d[i] = plane.SignedDistance(poly.p[i]);
                front |= d[i] > epsilon;
                back |= d[i] < -epsilon;
            }

            // Nothing in front. A polygon lying flat on the plane goes too: a
            // sight line cannot pass through it and carry on.
            if (!front) {
                poly.count = 0;
                return;
            }

            if (!back) {
                return;
            }

            Poly out;

            for (int i = 0; i < poly.count; ++i) {
                const int j = (i + 1) % poly.count;

                if (out.count + 2 > Poly::kMax) {
                    return;
                }

                if (d[i] >= -epsilon) {
                    out.p[out.count++] = poly.p[i];
                }

                if ((d[i] > epsilon && d[j] < -epsilon) ||
                    (d[i] < -epsilon && d[j] > epsilon)) {
                    const float t = d[i] / (d[i] - d[j]);
                    out.p[out.count++] = poly.p[i] + t * (poly.p[j] - poly.p[i]);
                }
            }

            poly = out;

            if (poly.count < 3) {
                poly.count = 0;
            }
        }

        // Clips `target` to the planes that separate `source` from `pass`:
        // anything outside them cannot be seen from source through pass.
        void ClipToSeparators(
            const Poly& source,
            const Poly& pass,
            Poly& target,
            bool flip,
            float epsilon
        ) {
            for (int i = 0; i < source.count && target.count > 0; ++i) {
                const int next = (i + 1) % source.count;
                const glm::vec3 edge = source.p[next] - source.p[i];

                for (int j = 0; j < pass.count; ++j) {
                    glm::vec3 normal = glm::cross(edge, pass.p[j] - source.p[i]);
                    const float length = glm::length(normal);

                    if (length < epsilon) {
                        continue;
                    }

                    normal /= length;
                    Plane plane{normal, glm::dot(normal, pass.p[j])};

                    // Orient the plane so that source is behind it.
                    int side = 0;

                    for (int k = 0; k < source.count && side == 0; ++k) {
                        if (k == i || k == next) {
                            continue;
                        }

                        const float d = plane.SignedDistance(source.p[k]);
                        side = d > epsilon ? 1 : (d < -epsilon ? -1 : 0);
                    }

                    if (side == 0) {
                        continue;
                    }

                    if (side > 0) {
                        plane = Plane{-plane.normal, -plane.distance};
                    }

                    // It separates only if all of pass is in front.
                    bool behind = false;
                    bool front = false;

                    for (int k = 0; k < pass.count && !behind; ++k) {
                        const float d = plane.SignedDistance(pass.p[k]);
                        behind = d < -epsilon;
                        front |= d > epsilon;
                    }

                    if (behind || !front) {
                        continue;
                    }

                    if (flip) {
                        plane = Plane{-plane.normal, -plane.distance};
                    }

                    KeepFront(target, plane, epsilon);
                    break;
                }
            }
        }

        // One direction through a portal.
        struct VisPortal {
            Poly winding;
            Plane plane;          // normal points into `to`
            int32_t from = 0;
            int32_t to = 0;
            Bits might;           // portals possibly visible through this one
            Bits visible;         // portals actually visible through it
        };

        struct Level {
            Poly source;
            Poly pass;
            Plane plane;
            Bits might;
        };

        struct Flow {
            const std::vector<VisPortal>& portals;
            const std::vector<std::vector<uint32_t>>& outgoing;
            const std::vector<uint8_t>& done;
            const VisPortal& base;
            float epsilon;
            uint64_t max_steps;

            Bits visible;
            std::vector<uint8_t> on_path;
            std::deque<Level> levels;  // deque: references stay valid
            uint64_t steps = 0;

            // Returns false if the step budget ran out.
            bool Run(int32_t cluster, size_t depth) {
                if (levels.size() <= depth + 1) {
                    levels.emplace_back();
                }

                const Level& previous = levels[depth];
                Level& current = levels[depth + 1];

                // A straight line never enters the same convex leaf twice.
                on_path[cluster] = 1;

                for (const uint32_t index : outgoing[cluster]) {
                    const VisPortal& portal = portals[index];

                    if (!Test(previous.might, index) || on_path[portal.to]) {
                        continue;
                    }

                    if (max_steps != 0 && ++steps > max_steps) {
                        return false;
                    }

                    // Finished portals give a tighter bound than `might`.
                    const Bits& bound = done[index] ? portal.visible : portal.might;
                    current.might.resize(bound.size());
                    uint64_t more = 0;

                    for (size_t w = 0; w < bound.size(); ++w) {
                        current.might[w] = previous.might[w] & bound[w];
                        more |= current.might[w] & ~visible[w];
                    }

                    if (more == 0 && Test(visible, index)) {
                        continue;
                    }

                    current.plane = portal.plane;
                    current.pass = portal.winding;
                    current.source = previous.source;

                    const Plane back{-portal.plane.normal, -portal.plane.distance};

                    KeepFront(current.pass, base.plane, epsilon);
                    KeepFront(current.source, back, epsilon);

                    if (depth > 0) {
                        KeepFront(current.pass, previous.plane, epsilon);

                        if (current.pass.count == 0 || current.source.count == 0) {
                            continue;
                        }

                        ClipToSeparators(
                            current.source,
                            previous.pass,
                            current.pass,
                            false,
                            epsilon
                        );

                        ClipToSeparators(
                            previous.pass,
                            current.source,
                            current.pass,
                            true,
                            epsilon
                        );

                        if (current.pass.count == 0) {
                            continue;
                        }

                        ClipToSeparators(
                            current.pass,
                            previous.pass,
                            current.source,
                            false,
                            epsilon
                        );

                        ClipToSeparators(
                            previous.pass,
                            current.pass,
                            current.source,
                            true,
                            epsilon
                        );
                    }

                    if (current.pass.count == 0 || current.source.count == 0) {
                        continue;
                    }

                    Set(visible, index);

                    if (!Run(portal.to, depth + 1)) {
                        return false;
                    }
                }

                on_path[cluster] = 0;
                return true;
            }
        };

        // Calls fn(i) for i in [0, count); each call must own its output.
        template <typename Fn>
        void ParallelFor(
            size_t count,
            size_t threads,
            Fn&& fn,
            Common::Progress* progress = nullptr
        ) {
            std::atomic<size_t> next{0};

            const auto work = [&]() {
                for (size_t i = next++; i < count; i = next++) {
                    fn(i);

                    if (progress != nullptr) {
                        progress->Advance();
                    }
                }
            };

            std::vector<std::thread> pool;

            for (size_t t = 1; t < std::min(threads, count); ++t) {
                pool.emplace_back(work);
            }

            work();

            for (std::thread& thread : pool) {
                thread.join();
            }
        }
    }

    bool VisData::CanSee(int32_t from, int32_t to) const {
        if (from < 0 || to < 0 ||
            static_cast<uint32_t>(from) >= cluster_count ||
            static_cast<uint32_t>(to) >= cluster_count) {
            return false;
        }

        return (bits[from * RowBytes() + to / 8] >> (to % 8)) & 1u;
    }

    Result<VisData> BuildVis(
        const BspTree& tree,
        const PortalGraph& graph,
        const VisOptions& options,
        Common::Progress* progress
    ) {
        const float epsilon = options.epsilon;
        const size_t node_count = tree.nodes.size();

        if (!(epsilon > 0.0f) || !std::isfinite(epsilon)) {
            return Error{"Epsilon must be finite and positive.", "vis", {}};
        }

        if (graph.connectivity.solid.size() != node_count) {
            return Error{"Portal graph does not match the tree.", "vis", {}};
        }

        VisData vis;
        vis.node_cluster.assign(node_count, -1);

        for (size_t i = 0; i < node_count; ++i) {
            if (tree.nodes[i].plane_index == -1 && !graph.connectivity.solid[i]) {
                vis.node_cluster[i] = static_cast<int32_t>(vis.cluster_count++);
            }
        }

        std::vector<VisPortal> portals;
        std::vector<std::vector<uint32_t>> outgoing(vis.cluster_count);

        for (const Portal& portal : graph.portals) {
            const int32_t a = portal.leaves[0];
            const int32_t b = portal.leaves[1];

            if (b == -1) {
                continue;
            }

            if (a < 0 || b < 0 || static_cast<size_t>(a) >= node_count ||
                static_cast<size_t>(b) >= node_count) {
                return Error{"Portal leaf index is out of range.", "vis", {}};
            }

            const int32_t front = vis.node_cluster[a];
            const int32_t back = vis.node_cluster[b];

            if (front < 0 || back < 0) {
                continue;
            }

            if (glm::length(portal.plane.normal) < 0.5f) {
                return Error{"Portal has no plane.", "vis", {}};
            }

            VisPortal forward;

            if (portal.winding.Size() > Poly::kMax) {
                return Error{"Portal has too many vertices.", "vis", {}};
            }

            forward.winding.count = static_cast<int>(portal.winding.Size());

            std::copy(
                portal.winding.points.begin(),
                portal.winding.points.end(),
                forward.winding.p.begin()
            );

            forward.plane = portal.plane;
            forward.from = back;
            forward.to = front;

            VisPortal reverse = forward;
            reverse.plane = Plane{
                -portal.plane.normal,
                -portal.plane.distance
            };
            reverse.from = front;
            reverse.to = back;

            std::reverse(
                reverse.winding.p.begin(),
                reverse.winding.p.begin() + reverse.winding.count
            );

            for (VisPortal* directed : {&forward, &reverse}) {
                outgoing[directed->from].push_back(
                    static_cast<uint32_t>(portals.size())
                );

                portals.push_back(std::move(*directed));
            }
        }

        const size_t count = portals.size();
        const size_t words = (count + 63) / 64;

        const size_t threads = options.threads != 0
            ? options.threads
            : std::max(1u, std::thread::hardware_concurrency());

        const uint64_t cluster_count = vis.cluster_count;
        const uint64_t pair_count =
            cluster_count * (cluster_count - 1) / 2;

        const uint64_t total_work =
            static_cast<uint64_t>(count) +
            (options.fast ? 0 : static_cast<uint64_t>(count)) +
            cluster_count +
            pair_count;

        if (progress != nullptr) {
            progress->Set(0, total_work);
        }

        // Pass 1: generate potentially visible portal candidates.
        ParallelFor(count, threads, [&](size_t i) {
            VisPortal& base = portals[i];
            Bits candidates(words, 0);

            for (size_t j = 0; j < count; ++j) {
                const Poly& other = portals[j].winding;
                bool ahead = false;

                for (int k = 0; k < other.count && !ahead; ++k) {
                    ahead = base.plane.SignedDistance(other.p[k]) > epsilon;
                }

                bool behind = false;

                for (int k = 0; k < base.winding.count && !behind; ++k) {
                    behind = portals[j].plane.SignedDistance(
                        base.winding.p[k]
                    ) < -epsilon;
                }

                if (ahead && behind) {
                    Set(candidates, j);
                }
            }

            base.might.assign(words, 0);

            std::vector<uint8_t> seen(vis.cluster_count, 0);
            std::vector<int32_t> pending{base.to};
            seen[base.to] = 1;

            while (!pending.empty()) {
                const int32_t cluster = pending.back();
                pending.pop_back();

                for (const uint32_t next : outgoing[cluster]) {
                    if (!Test(candidates, next)) {
                        continue;
                    }

                    Set(base.might, next);

                    if (!seen[portals[next].to]) {
                        seen[portals[next].to] = 1;
                        pending.push_back(portals[next].to);
                    }
                }
            }
        }, progress);

        // Pass 2: clip sight lines through chains of portals. Cheap portals go
        // first so later ones can reuse their results. Results are published a
        // batch at a time, which keeps the output independent of thread count.
        std::vector<uint8_t> done(count, 0);
        std::vector<uint8_t> fell_back(count, 0);

        if (!options.fast) {
            std::vector<size_t> size(count, 0);

            for (size_t i = 0; i < count; ++i) {
                for (size_t j = 0; j < count; ++j) {
                    size[i] += Test(portals[i].might, j);
                }
            }

            std::vector<uint32_t> order(count);
            std::iota(order.begin(), order.end(), 0u);

            std::stable_sort(
                order.begin(),
                order.end(),
                [&](uint32_t a, uint32_t b) {
                    return size[a] < size[b];
                }
            );

            constexpr size_t kBatch = 64;

            for (size_t start = 0; start < count; start += kBatch) {
                const size_t end = std::min(count, start + kBatch);

                ParallelFor(end - start, threads, [&](size_t k) {
                    VisPortal& base = portals[order[start + k]];

                    Flow flow{
                        portals,
                        outgoing,
                        done,
                        base,
                        epsilon,
                        options.max_steps_per_portal,
                        {},
                        {},
                        {},
                        0,
                    };

                    flow.visible.assign(words, 0);
                    flow.on_path.assign(vis.cluster_count, 0);
                    flow.on_path[base.from] = 1;

                    flow.levels.emplace_back();
                    flow.levels[0].source = base.winding;
                    flow.levels[0].pass = base.winding;
                    flow.levels[0].plane = base.plane;
                    flow.levels[0].might = base.might;

                    if (flow.Run(base.to, 0)) {
                        base.visible = std::move(flow.visible);
                    } else {
                        base.visible = base.might;
                        fell_back[order[start + k]] = 1;
                    }
                }, progress);

                for (size_t k = start; k < end; ++k) {
                    done[order[k]] = 1;
                }
            }
        }

        // Build the PVS bit rows.
        const size_t row_bytes = vis.RowBytes();
        vis.bits.assign(row_bytes * vis.cluster_count, 0);

        const auto mark = [&](size_t from, size_t to) {
            vis.bits[from * row_bytes + to / 8] |=
                static_cast<uint8_t>(1u << (to % 8));
        };

        for (uint32_t cluster = 0; cluster < vis.cluster_count; ++cluster) {
            mark(cluster, cluster);

            for (const uint32_t index : outgoing[cluster]) {
                const VisPortal& portal = portals[index];
                const Bits& seen = options.fast
                    ? portal.might
                    : portal.visible;

                mark(cluster, portal.to);

                for (size_t j = 0; j < count; ++j) {
                    if (Test(seen, j)) {
                        mark(cluster, portals[j].to);
                    }
                }
            }

            if (progress != nullptr) {
                progress->Advance();
            }
        }

        // Sight is mutual. Both directions are conservative.
        for (uint32_t a = 0; a < vis.cluster_count; ++a) {
            for (uint32_t b = a + 1; b < vis.cluster_count; ++b) {
                if (!vis.CanSee(a, b) || !vis.CanSee(b, a)) {
                    vis.bits[a * row_bytes + b / 8] &=
                        static_cast<uint8_t>(~(1u << (b % 8)));

                    vis.bits[b * row_bytes + a / 8] &=
                        static_cast<uint8_t>(~(1u << (a % 8)));
                }

                if (progress != nullptr) {
                    progress->Advance();
                }
            }
        }

        vis.fallback_portals = static_cast<uint32_t>(
            std::count(fell_back.begin(), fell_back.end(), 1)
        );

        if (progress != nullptr) {
            progress->Set(total_work, total_work);
        }

        return vis;
    }

    std::vector<uint8_t> SerializeVis(const VisData& vis) {
        std::vector<uint8_t> lump(4 + 4 * size_t{vis.cluster_count});

        const auto write = [&](size_t at, uint32_t value) {
            for (int b = 0; b < 4; ++b) {
                lump[at + b] = static_cast<uint8_t>(value >> (8 * b));
            }
        };

        write(0, vis.cluster_count);
        const size_t row_bytes = vis.RowBytes();

        for (uint32_t c = 0; c < vis.cluster_count; ++c) {
            write(4 + 4 * size_t{c}, static_cast<uint32_t>(lump.size()));

            const uint8_t* row = vis.bits.data() + c * row_bytes;

            for (size_t i = 0; i < row_bytes;) {
                if (row[i] != 0) {
                    lump.push_back(row[i++]);
                    continue;
                }

                uint8_t run = 0;

                while (i < row_bytes && row[i] == 0 && run < 255) {
                    ++i;
                    ++run;
                }

                lump.push_back(0);
                lump.push_back(run);
            }
        }

        return lump;
    }

    bool DecompressVisRow(
        const uint8_t* lump,
        size_t lump_size,
        uint32_t cluster,
        std::vector<uint8_t>& row
    ) {
        if (lump == nullptr || lump_size < 4) {
            return false;
        }

        const auto read = [&](size_t at) {
            uint32_t value = 0;

            for (int b = 0; b < 4; ++b) {
                value |= uint32_t{lump[at + b]} << (8 * b);
            }

            return value;
        };

        const uint32_t clusters = read(0);

        if (cluster >= clusters || (lump_size - 4) / 4 < clusters) {
            return false;
        }

        const size_t row_bytes = (size_t{clusters} + 7) / 8;
        size_t at = read(4 + 4 * size_t{cluster});

        row.clear();

        while (row.size() < row_bytes) {
            if (at >= lump_size) {
                return false;
            }

            const uint8_t value = lump[at++];

            if (value != 0) {
                row.push_back(value);
                continue;
            }

            if (at >= lump_size || lump[at] == 0 ||
                lump[at] > row_bytes - row.size()) {
                return false;
            }

            row.insert(row.end(), lump[at++], 0);
        }

        return true;
    }
}
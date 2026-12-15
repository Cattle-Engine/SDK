#pragma once

// Potentially visible set (PVS). The result is conservative: it may report
// clusters that are not visible, but must never omit one that is.

#include "ce_common/result.hpp"

#include "ce_common/async_result.hpp"

#include "ce_bspc/bsp/bsp_tree.hpp"
#include "ce_bspc/bsp/portal.hpp"

#include <cstdint>
#include <vector>

namespace CE::BSPC {
    struct VisOptions {
        // Skip the exact pass. Much quicker, culls much less. For iteration.
        bool fast = false;

        // 0 uses every hardware thread. The output does not depend on this.
        uint32_t threads = 0;

        // Search steps allowed per portal before falling back to the fast
        // result for that portal. 0 means unlimited.
        uint64_t max_steps_per_portal = 100'000;

        float epsilon = 0.01f;
    };

    struct VisData {
        uint32_t cluster_count = 0;

        // Indexed by BspTree::nodes. -1 for internal nodes and solid leaves.
        std::vector<int32_t> node_cluster;

        // cluster_count rows of RowBytes() each. Bit b of row a: a may see b.
        std::vector<uint8_t> bits;

        // Portals that hit max_steps_per_portal.
        uint32_t fallback_portals = 0;

        size_t RowBytes() const {
            return (cluster_count + 7) / 8;
        }

        bool CanSee(int32_t from, int32_t to) const;
    };

    // `graph` must come from BuildPortalGraph for the same tree.
    Result<VisData> BuildVis(
        const BspTree& tree,
        const PortalGraph& graph,
        const VisOptions& options = {},
        Common::Progress* progress = nullptr
    );

    // Visibility lump: u32 cluster count, u32 row offset per cluster (from the
    // lump start), then the rows. A zero byte is followed by the number of
    // zero bytes it stands for.
    std::vector<uint8_t> SerializeVis(const VisData& vis);

    // Expands one row of a serialized lump. Fails on truncated or bad data.
    bool DecompressVisRow(
        const uint8_t* lump,
        size_t lump_size,
        uint32_t cluster,
        std::vector<uint8_t>& row
    );
}
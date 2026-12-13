#pragma once

#include "ce_common/result.hpp"
#include "ce_common/async_result.hpp"

#include "ce_bspc/geometry/brush.hpp"
#include "ce_bspc/geometry/plane.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace CE::BSPC {
    struct BspNode {
        int32_t plane_index = -1;
        std::array<int32_t, 2> children{-1, -1};
        std::vector<Brush> brushes;
    };

    // Diagnostics collected while building. All counters should normally be
    // zero; a non-zero value points at sliver brushes or an epsilon problem in
    // the source geometry.
    struct BspBuildStats {
        // Spanning brushes that SplitBrush could not split. They are kept
        // whole on BOTH sides of the node (contents stay correct) instead of
        // being pushed to one side.
        uint32_t split_failures = 0;

        // Brushes lying within epsilon of a splitter plane. They are kept on
        // both sides instead of being silently dropped.
        uint32_t on_plane_duplicates = 0;

        // Brushes with no usable geometry. These are discarded.
        uint32_t degenerate_brushes_dropped = 0;

        uint32_t max_depth = 0;
    };

    struct BspTree {
        std::vector<Plane> planes;
        std::vector<BspNode> nodes;
        BspBuildStats stats;
    };

    enum class BrushClass {
        Front,
        Back,
        Spanning,
        OnPlane,
    };

    // InternPlane returns plane_index * 2 for a same-orientation match and
    // plane_index * 2 + 1 for a flipped match. Odd indices encode negative
    // orientation when the index is decoded by Build and InsertDetailBrushes.
    int32_t InternPlane(BspTree& tree, const Plane& plane, float epsilon);

    BrushClass ClassifyBrush(const Brush& brush, const Plane& plane, float epsilon);

    // Same classification using cached geometry. Uses the brush bounds as a
    // fast path and only walks vertices when the bounds touch the plane.
    BrushClass ClassifyBrush(
        const BrushGeometry& geometry,
        const Plane& plane,
        float epsilon
    );

    std::optional<Plane> SelectSplitter(
        const std::vector<Brush>& brushes,
        float epsilon
    );

    Result<BspTree> BuildBspTree(
        std::vector<Brush> brushes,
        float epsilon = 0.01f,
        Common::Progress* progress = nullptr
    );

    Status InsertDetailBrushes(
        BspTree& tree,
        const std::vector<Brush>& brushes,
        float epsilon = 0.01f,
        Common::Progress* progress = nullptr
    );
    
    Plane GetNodePlane(const BspTree& tree, const BspNode& node);

    // Bitwise OR of every brush's contents in the leaf.
    uint32_t GetLeafContents(const BspNode& node);

    // Collapses a contents mask to a single flag. `priority_high_to_low` lists
    // contents flags in the order they win; the first one present in the mask
    // is returned. If none match, the mask is returned unchanged.
    uint32_t ResolveContents(
        uint32_t contents,
        const std::vector<uint32_t>& priority_high_to_low
    );
}

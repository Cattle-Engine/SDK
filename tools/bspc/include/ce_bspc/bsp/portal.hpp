#pragma once

#include "ce_common/async_result.hpp"
#include "ce_common/result.hpp"

#include "ce_bspc/geometry/winding.hpp"

#include <vector>
#include <cstdint>

namespace CE::BSPC {
    struct Portal {
        Winding winding;

        // Indices into BspTree::nodes. Both must refer to leaves.
        // -1 represents the outside of the world
        int32_t leaves[2] = {-1, -1};

        // Plane of the winding; the normal points into leaves[0]. Unset for
        // world boundary portals.
        Plane plane{};
    };

    // Leaf data is indexed by BspTree::nodes. Entries for internal nodes are
    // false/empty; only leaf-node entries are meaningful.
    struct LeafConnectivity {
        // A leaf is solid when it contains a non-detail brush with contents.
        std::vector<uint8_t> solid;

        // Empty leaf-node neighbours joined by a portal. Portals touching a
        // solid leaf do not produce an edge.
        std::vector<std::vector<int32_t>> adjacency;

        // Empty leaves reached by flooding inward from boundary portals.
        std::vector<uint8_t> outside_reachable;
    };

    struct PortalGraph {
        std::vector<Portal> portals;
        LeafConnectivity connectivity;
    };

    std::vector<Winding> GenerateWorldBoundaryWindings(
        const glm::vec3& bounds
    );

    struct BspTree;

    // Classifies leaves, builds empty-space adjacency from graph, and floods
    // empty leaves attached to portals whose second leaf is -1.
    Result<LeafConnectivity> BuildLeafConnectivity(
        const BspTree& tree,
        const PortalGraph& graph,
        Common::Progress* progress
    );

    Result<PortalGraph> BuildPortalGraph(
        const BspTree& tree,
        const glm::vec3& world_bounds,
        float epsilon,
        Common::Progress* progress = nullptr
    );
}
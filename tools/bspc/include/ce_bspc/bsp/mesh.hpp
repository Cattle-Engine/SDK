#pragma once

// Render geometry generated from a built BSP tree.
//
// Pipeline:
//   1. Gather faces from brush sides that are `visible` and not `on_node`.
//   2. Dedupe identical faces (brushes kept whole on both sides of a node).
//   3. Cull faces that touch no empty leaf (buried between solids), and record
//      which empty leaves every other face touches.
//   4. Merge coplanar, same-material neighbours into larger convex faces.
//   5. Emit vertices / indices, sorted by material.
//
// Faces are rendered whole and listed in every empty leaf they touch. Solid
// leaves have no VIS cluster, so a wall's faces must be reachable from the
// empty leaves next to it.
//

#include "ce_common/result.hpp"
#include "ce_common/async_result.hpp"

#include "ce_bspc/bsp/bsp_tree.hpp"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace CE::BSPC {
    struct MeshVertex {
        glm::vec3 position{0.0f};
        glm::vec3 normal{0.0f, 0.0f, 1.0f};
        glm::vec4 tangent{1.0f, 0.0f, 0.0f, 1.0f}; // w = bitangent sign
        glm::vec2 uv{0.0f};
    };

    struct MeshOptions {
        // World units covered by one UV tile (u or v == 1.0). Materials have
        // no UV scale yet, so this applies to every face.
        float units_per_uv = 64.0f;

        // Faces with an empty material path are cap faces from brush
        // splitting/generation. They are skipped by default.
        bool skip_empty_material = true;

        bool dedupe_faces = true;
        bool merge_faces = true;
        bool fix_tjunctions = true;

        // Coplanar groups bigger than this are not merged (merging is
        // quadratic in the group size).
        uint32_t max_merge_group = 2048;

        float epsilon = 0.01f;
    };

    struct MeshFace {
        uint32_t material = 0;    // index into BspMesh::materials
        uint32_t first_index = 0; // into BspMesh::indices
        uint32_t index_count = 0; // multiple of 3
    };

    struct LeafFaceRange {
        uint32_t first = 0; // into BspMesh::leaf_faces
        uint32_t count = 0;
    };

    struct MeshStats {
        uint32_t faces_generated = 0;
        uint32_t faces_skipped_no_material = 0;
        uint32_t faces_deduped = 0;
        uint32_t faces_culled_buried = 0;
        uint32_t faces_merged = 0;          // number of merge operations
        uint32_t tjunction_vertices_added = 0;
        uint32_t faces_final = 0;
    };

    struct BspMesh {
        std::vector<std::string> materials;

        std::vector<MeshVertex> vertices;
        std::vector<uint32_t> indices; // triangle list, CCW seen from the normal

        // Sorted by material, so faces with the same material have adjacent
        // index ranges and can be merged into one draw at runtime.
        std::vector<MeshFace> faces;

        // Indexed by BspTree::nodes. Only empty leaves have entries.
        std::vector<LeafFaceRange> leaf_ranges;

        // Face indices, referenced by leaf_ranges. A face can appear in
        // several leaves, so dedupe with a per-frame stamp when drawing.
        std::vector<uint32_t> leaf_faces;

        MeshStats stats;
    };

    Result<BspMesh> BuildBspMesh(
        const BspTree& tree,
        const MeshOptions& options = {},
        Common::Progress* progress = nullptr
    );
}

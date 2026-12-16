#pragma once

// .cebsp binary format, version 1. Everything is little-endian.
//
// File layout:
//   char     magic[4]       "CEBS"
//   u32      version
//   i32      root           child encoding (see below) of the tree root
//   f32      world_bounds[3]
//   u32      lump_count     == Lump::Count
//   LumpEntry lumps[lump_count]   { u32 offset, u32 size }  (from file start)
//   ...lump data, each lump starting on a 4 byte boundary...
//
// Child encoding (Nodes lump and root): a value >= 0 is an index into the
// Nodes lump; a value < 0 is a leaf, with leaf index = -(value + 1).
//
// Records (sizes are exported as constants below):
//   Node (24)       f32 normal[3], f32 distance, i32 children[2]
//                   children[0] is the front (positive) side.
//                   Plane: dot(normal, p) - distance > 0 is the front.
//                   The plane is already resolved: no flip bit to decode.
//   Leaf (48)       u32 contents      OR of every brush's contents
//                   i32 cluster       -1 for solid leaves
//                   u32 first_face, num_faces       into LeafFaces
//                   u32 first_brush, num_brushes    into Brushes
//                   f32 mins[3], maxs[3]  bounds of the faces listed in the
//                                         leaf (zero when it has none)
//   LeafFaces (4)   u32 face index
//   Brush (16)      u32 contents, u32 first_side, u32 num_sides, u32 flags
//                   flags bit 0 = detail
//   BrushSide (16)  f32 normal[3], f32 distance   (outward-facing)
//   Materials       u32 count, u32 offset[count] (from lump start), then
//                   NUL-terminated UTF-8 paths
//   Vertex (48)     f32 position[3], normal[3], tangent[4], uv[2]
//   Index (4)       u32, triangle list, CCW seen from the face normal
//   Face (12)       u32 material, u32 first_index, u32 index_count
//   Vis             SerializeVis() output (see vis.hpp). Cluster rows are
//                   indexed by Leaf::cluster.
//
// Drawing: for each leaf whose cluster is visible from the camera cluster,
// walk its LeafFaces, skip faces already stamped this frame, then merge the
// stamped faces by material (Faces are sorted by material, so equal
// materials have adjacent index ranges once the ids are sorted).

#include "ce_common/result.hpp"

#include "ce_bspc/bsp/bsp_tree.hpp"
#include "ce_bspc/bsp/mesh.hpp"
#include "ce_bspc/bsp/vis.hpp"

#include <glm/vec3.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace CE::BSPC::IO {
    inline constexpr char kCeBspMagic[4] = {'C', 'E', 'B', 'S'};
    inline constexpr uint32_t kCeBspVersion = 1;

    enum class Lump : uint32_t {
        Nodes = 0,
        Leaves,
        LeafFaces,
        Brushes,
        BrushSides,
        Materials,
        Vertices,
        Indices,
        Faces,
        Vis,
        Count,
    };

    inline constexpr size_t kLumpCount = static_cast<size_t>(Lump::Count);

    inline constexpr uint32_t kNodeSize = 24;
    inline constexpr uint32_t kLeafSize = 48;
    inline constexpr uint32_t kLeafFaceSize = 4;
    inline constexpr uint32_t kBrushSize = 16;
    inline constexpr uint32_t kBrushSideSize = 16;
    inline constexpr uint32_t kVertexSize = 48;
    inline constexpr uint32_t kIndexSize = 4;
    inline constexpr uint32_t kFaceSize = 12;

    inline constexpr uint32_t kBrushFlagDetail = 1u << 0;

    struct LumpEntry {
        uint32_t offset = 0;
        uint32_t size = 0;
    };

    struct CeBspDirectory {
        int32_t root = 0;
        glm::vec3 world_bounds{0.0f};
        std::array<LumpEntry, kLumpCount> lumps{};
    };

    // `mesh` and `vis` must come from the same `tree`.
    Result<std::vector<uint8_t>> SerializeCeBsp(
        const BspTree& tree,
        const BspMesh& mesh,
        const VisData& vis,
        const glm::vec3& world_bounds
    );

    // Returns the number of bytes written.
    Result<size_t> WriteCeBspFile(
        const std::string& path,
        const std::vector<uint8_t>& bytes
    );

    // Validates the header and that every lump lies inside the buffer and is
    // a whole number of records. Does not validate lump contents.
    Result<CeBspDirectory> ParseCeBspDirectory(
        const uint8_t* data,
        size_t size
    );
}

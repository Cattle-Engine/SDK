#include "ce_bspc/io/cebsp.hpp"

#include <glm/common.hpp>

#include <algorithm>
#include <bit>
#include <cstring>
#include <fstream>
#include <limits>

namespace CE::BSPC::IO {
    namespace {
        class ByteWriter {
        public:
            void U32(uint32_t value) {
                for (int i = 0; i < 4; ++i) {
                    mBytes.push_back(static_cast<uint8_t>((value >> (8 * i)) & 0xFF));
                }
            }

            void I32(int32_t value) {
                U32(std::bit_cast<uint32_t>(value));
            }

            void F32(float value) {
                U32(std::bit_cast<uint32_t>(value));
            }

            void Vec3(const glm::vec3& v) {
                F32(v.x);
                F32(v.y);
                F32(v.z);
            }

            void Raw(const void* data, size_t size) {
                const auto* bytes = static_cast<const uint8_t*>(data);
                mBytes.insert(mBytes.end(), bytes, bytes + size);
            }

            std::vector<uint8_t>& Bytes() { return mBytes; }

        private:
            std::vector<uint8_t> mBytes;
        };

        uint32_t ReadU32(const uint8_t* p) {
            return static_cast<uint32_t>(p[0]) |
                (static_cast<uint32_t>(p[1]) << 8) |
                (static_cast<uint32_t>(p[2]) << 16) |
                (static_cast<uint32_t>(p[3]) << 24);
        }

        Error Fail(const char* message) {
            return Error{message, "cebsp", {}};
        }

        uint32_t RecordSize(Lump lump) {
            switch (lump) {
                case Lump::Nodes: return kNodeSize;
                case Lump::Leaves: return kLeafSize;
                case Lump::LeafFaces: return kLeafFaceSize;
                case Lump::Brushes: return kBrushSize;
                case Lump::BrushSides: return kBrushSideSize;
                case Lump::Vertices: return kVertexSize;
                case Lump::Indices: return kIndexSize;
                case Lump::Faces: return kFaceSize;
                default: return 0; // variable-size lumps
            }
        }
    }

    Result<std::vector<uint8_t>> SerializeCeBsp(
        const BspTree& tree,
        const BspMesh& mesh,
        const VisData& vis,
        const glm::vec3& world_bounds
    ) {
        const size_t node_count = tree.nodes.size();

        if (node_count == 0) {
            return Fail("Cannot serialize an empty BSP tree.");
        }

        if (mesh.leaf_ranges.size() != node_count ||
            vis.node_cluster.size() != node_count) {
            return Fail("Mesh and visibility data do not match the BSP tree.");
        }

        if (node_count > static_cast<size_t>(std::numeric_limits<int32_t>::max())) {
            return Fail("Too many BSP nodes.");
        }

        // Split BspTree::nodes into internal nodes and leaves and build the
        // child encoding for each.
        std::vector<int32_t> encoded(node_count, 0);
        std::vector<int32_t> node_order;
        std::vector<int32_t> leaf_order;

        for (size_t i = 0; i < node_count; ++i) {
            if (tree.nodes[i].plane_index == -1) {
                encoded[i] = -static_cast<int32_t>(leaf_order.size()) - 1;
                leaf_order.push_back(static_cast<int32_t>(i));
            } else {
                encoded[i] = static_cast<int32_t>(node_order.size());
                node_order.push_back(static_cast<int32_t>(i));
            }
        }

        // Nodes
        ByteWriter nodes;

        for (const int32_t index : node_order) {
            const BspNode& node = tree.nodes[index];

            const int32_t front = node.children[0];
            const int32_t back = node.children[1];

            if (front < 0 || back < 0 ||
                static_cast<size_t>(front) >= node_count ||
                static_cast<size_t>(back) >= node_count) {
                return Fail("BSP node has a child index out of range.");
            }

            const Plane plane = GetNodePlane(tree, node);

            nodes.Vec3(plane.normal);
            nodes.F32(plane.distance);
            nodes.I32(encoded[front]);
            nodes.I32(encoded[back]);
        }

        // Leaves, collision brushes and brush sides
        ByteWriter leaves;
        ByteWriter brushes;
        ByteWriter sides;

        uint32_t brush_count = 0;
        uint32_t side_count = 0;

        for (const int32_t index : leaf_order) {
            const BspNode& node = tree.nodes[index];
            const LeafFaceRange& range = mesh.leaf_ranges[index];

            const uint32_t first_brush = brush_count;

            for (const Brush& brush : node.brushes) {
                brushes.U32(brush.contents);
                brushes.U32(side_count);
                brushes.U32(static_cast<uint32_t>(brush.sides.size()));
                brushes.U32(brush.detail ? kBrushFlagDetail : 0u);

                for (const BrushSide& side : brush.sides) {
                    sides.Vec3(side.plane.normal);
                    sides.F32(side.plane.distance);
                }

                side_count += static_cast<uint32_t>(brush.sides.size());
                ++brush_count;
            }

            // Bounds of the faces listed in this leaf.
            glm::vec3 mins(std::numeric_limits<float>::max());
            glm::vec3 maxs(std::numeric_limits<float>::lowest());
            bool has_bounds = false;

            for (uint32_t k = 0; k < range.count; ++k) {
                const uint32_t face_id = mesh.leaf_faces[range.first + k];
                const MeshFace& face = mesh.faces[face_id];

                for (uint32_t n = 0; n < face.index_count; ++n) {
                    const glm::vec3& p =
                        mesh.vertices[mesh.indices[face.first_index + n]].position;

                    mins = glm::min(mins, p);
                    maxs = glm::max(maxs, p);
                    has_bounds = true;
                }
            }

            if (!has_bounds) {
                mins = glm::vec3(0.0f);
                maxs = glm::vec3(0.0f);
            }

            leaves.U32(GetLeafContents(node));
            leaves.I32(vis.node_cluster[index]);
            leaves.U32(range.first);
            leaves.U32(range.count);
            leaves.U32(first_brush);
            leaves.U32(static_cast<uint32_t>(node.brushes.size()));
            leaves.Vec3(mins);
            leaves.Vec3(maxs);
        }

        // LeafFaces
        ByteWriter leaf_faces;

        for (const uint32_t face : mesh.leaf_faces) {
            leaf_faces.U32(face);
        }

        // Materials
        ByteWriter materials;
        {
            const size_t count = mesh.materials.size();
            materials.U32(static_cast<uint32_t>(count));

            uint32_t offset = static_cast<uint32_t>(4 + count * 4);

            for (const std::string& path : mesh.materials) {
                materials.U32(offset);
                offset += static_cast<uint32_t>(path.size() + 1);
            }

            for (const std::string& path : mesh.materials) {
                materials.Raw(path.c_str(), path.size() + 1);
            }
        }

        // Vertices
        ByteWriter vertices;

        for (const MeshVertex& v : mesh.vertices) {
            vertices.Vec3(v.position);
            vertices.Vec3(v.normal);
            vertices.F32(v.tangent.x);
            vertices.F32(v.tangent.y);
            vertices.F32(v.tangent.z);
            vertices.F32(v.tangent.w);
            vertices.F32(v.uv.x);
            vertices.F32(v.uv.y);
        }

        // Indices
        ByteWriter indices;

        for (const uint32_t index : mesh.indices) {
            indices.U32(index);
        }

        // Faces
        ByteWriter faces;

        for (const MeshFace& face : mesh.faces) {
            faces.U32(face.material);
            faces.U32(face.first_index);
            faces.U32(face.index_count);
        }

        std::array<std::vector<uint8_t>*, kLumpCount> lump_data{};
        std::vector<uint8_t> vis_bytes = SerializeVis(vis);

        lump_data[static_cast<size_t>(Lump::Nodes)] = &nodes.Bytes();
        lump_data[static_cast<size_t>(Lump::Leaves)] = &leaves.Bytes();
        lump_data[static_cast<size_t>(Lump::LeafFaces)] = &leaf_faces.Bytes();
        lump_data[static_cast<size_t>(Lump::Brushes)] = &brushes.Bytes();
        lump_data[static_cast<size_t>(Lump::BrushSides)] = &sides.Bytes();
        lump_data[static_cast<size_t>(Lump::Materials)] = &materials.Bytes();
        lump_data[static_cast<size_t>(Lump::Vertices)] = &vertices.Bytes();
        lump_data[static_cast<size_t>(Lump::Indices)] = &indices.Bytes();
        lump_data[static_cast<size_t>(Lump::Faces)] = &faces.Bytes();
        lump_data[static_cast<size_t>(Lump::Vis)] = &vis_bytes;

        // Header + lump table
        constexpr size_t kHeaderSize = 4 + 4 + 4 + 12 + 4;
        const size_t table_end = kHeaderSize + kLumpCount * 8;

        size_t total = table_end;

        std::array<LumpEntry, kLumpCount> entries{};

        for (size_t i = 0; i < kLumpCount; ++i) {
            const size_t size = lump_data[i]->size();

            if (total > std::numeric_limits<uint32_t>::max() ||
                size > std::numeric_limits<uint32_t>::max()) {
                return Fail("Map is too large for the .cebsp format.");
            }

            entries[i].offset = static_cast<uint32_t>(total);
            entries[i].size = static_cast<uint32_t>(size);

            total += (size + 3) & ~static_cast<size_t>(3);
        }

        if (total > std::numeric_limits<uint32_t>::max()) {
            return Fail("Map is too large for the .cebsp format.");
        }

        ByteWriter file;
        file.Raw(kCeBspMagic, 4);
        file.U32(kCeBspVersion);
        file.I32(encoded[0]);
        file.Vec3(world_bounds);
        file.U32(static_cast<uint32_t>(kLumpCount));

        for (const LumpEntry& entry : entries) {
            file.U32(entry.offset);
            file.U32(entry.size);
        }

        for (size_t i = 0; i < kLumpCount; ++i) {
            file.Raw(lump_data[i]->data(), lump_data[i]->size());

            const size_t padding =
                ((lump_data[i]->size() + 3) & ~static_cast<size_t>(3)) -
                lump_data[i]->size();

            for (size_t p = 0; p < padding; ++p) {
                file.Bytes().push_back(0);
            }
        }

        return std::move(file.Bytes());
    }

    Result<size_t> WriteCeBspFile(
        const std::string& path,
        const std::vector<uint8_t>& bytes
    ) {
        std::ofstream stream(path, std::ios::binary | std::ios::trunc);

        if (!stream) {
            return Error{"Failed to open output file for writing.", path, {}};
        }

        stream.write(
            reinterpret_cast<const char*>(bytes.data()),
            static_cast<std::streamsize>(bytes.size())
        );

        stream.flush();

        if (!stream) {
            return Error{"Failed to write output file.", path, {}};
        }

        return bytes.size();
    }

    Result<CeBspDirectory> ParseCeBspDirectory(
        const uint8_t* data,
        size_t size
    ) {
        // magic(0) version(4) root(8) bounds(12..23) lump_count(24)
        constexpr size_t kHeaderSize = 28;

        if (data == nullptr || size < kHeaderSize) {
            return Fail("File is too small to be a .cebsp.");
        }

        if (std::memcmp(data, kCeBspMagic, 4) != 0) {
            return Fail("Bad magic; not a .cebsp file.");
        }

        if (ReadU32(data + 4) != kCeBspVersion) {
            return Fail("Unsupported .cebsp version.");
        }

        if (ReadU32(data + 24) != kLumpCount) {
            return Fail("Unexpected lump count.");
        }

        const size_t table_end = kHeaderSize + kLumpCount * 8;

        if (size < table_end) {
            return Fail("Truncated lump table.");
        }

        CeBspDirectory directory;
        directory.root = std::bit_cast<int32_t>(ReadU32(data + 8));
        directory.world_bounds = {
            std::bit_cast<float>(ReadU32(data + 12)),
            std::bit_cast<float>(ReadU32(data + 16)),
            std::bit_cast<float>(ReadU32(data + 20)),
        };

        for (size_t i = 0; i < kLumpCount; ++i) {
            LumpEntry entry;
            entry.offset = ReadU32(data + kHeaderSize + i * 8);
            entry.size = ReadU32(data + kHeaderSize + i * 8 + 4);

            const uint64_t end =
                static_cast<uint64_t>(entry.offset) + entry.size;

            if (entry.offset < table_end || end > size) {
                return Fail("Lump lies outside the file.");
            }

            if (entry.offset % 4 != 0) {
                return Fail("Lump is not 4 byte aligned.");
            }

            const uint32_t record = RecordSize(static_cast<Lump>(i));

            if (record != 0 && entry.size % record != 0) {
                return Fail("Lump size is not a whole number of records.");
            }

            directory.lumps[i] = entry;
        }

        return directory;
    }
}

#include <filesystem>
#include <format>
#include <stdexcept>
#include <cmath>

#include <yaml-cpp/yaml.h>

#include "ce_bspc/io/map_document.hpp"
#include "ce_common/async_result.hpp"

namespace fs = std::filesystem; // NOLINT

namespace CE::BSPC::IO {
    namespace {
        glm::vec3 ParseVector3(const YAML::Node& node) {
            if (!node.IsSequence() || node.size() != 3) {
                throw std::runtime_error("Expected a 3-component vector");
            }

            glm::vec3 result{
                node[0].as<float>(),
                node[1].as<float>(),
                node[2].as<float>()
            };

            if (!std::isfinite(result.x) ||
                !std::isfinite(result.y) ||
                !std::isfinite(result.z)) {
                throw std::runtime_error("Vector contains non-finite values");
            }

            return result;
        }

        Plane ParsePlane(const YAML::Node& node) {
            if (!node.IsMap()) {
                throw std::runtime_error("Plane must be a YAML mapping");
            }

            const YAML::Node normal_node = node["normal"];
            const YAML::Node distance_node = node["distance"];

            if (!normal_node.IsDefined() || !distance_node.IsDefined()) {
                throw std::runtime_error("Plane requires normal and distance");
            }

            Plane plane;
            plane.normal = ParseVector3(normal_node);
            plane.distance = distance_node.as<float>();

            if (!std::isfinite(plane.distance)) {
                throw std::runtime_error("Plane distance is not finite");
            }

            if (glm::length2(plane.normal) < 1e-12f) {
                throw std::runtime_error("Plane has a zero-length normal");
            }

            plane.Normalize();

            return plane;
        }

        BrushSide ParseBrushSide(const YAML::Node& node) {
            if (!node.IsMap()) {
                throw std::runtime_error("Brush side must be a YAML mapping");
            }

            const YAML::Node plane_node = node["plane"];

            if (!plane_node.IsDefined()) {
                throw std::runtime_error("Brush side is missing its plane");
            }

            BrushSide side;
            side.plane = ParsePlane(plane_node);

            side.material_path =
                node["material"].as<std::string>("");

            side.on_node =
                node["on_node"].as<bool>(false);

            side.visible =
                node["visible"].as<bool>(true);

            return side;
        }

        Brush ParseBrush(const YAML::Node& node) {
            if (!node.IsMap()) {
                throw std::runtime_error("Brush must be a YAML mapping");
            }

            Brush brush;

            brush.contents =
                node["contents"].as<uint32_t>(0);

            brush.detail =
                node["detail"].as<bool>(false);

            const YAML::Node sides_node = node["sides"];

            if (!sides_node.IsDefined() || !sides_node.IsSequence()) {
                throw std::runtime_error("Brush sides must be a YAML sequence");
            }

            if (sides_node.size() < 4) {
                throw std::runtime_error("Brush must have at least four sides");
            }

            brush.sides.reserve(sides_node.size());

            for (const YAML::Node& side_node : sides_node) {
                brush.sides.push_back(ParseBrushSide(side_node));
            }

            return brush;
        }
    }

    Result<MapDocument> LoadMapDocument(
        const std::string& path,
        CE::Common::Progress* progress
    ) {
        try {
            if (!fs::exists(path) || !fs::is_regular_file(path)) {
                return Error {
                    .message = std::format(
                        "Path '{}' does not exist or is not a regular file",
                        path
                    ),
                    .context = "LoadMapDocument",
                };
            }

            const YAML::Node root_node = YAML::LoadFile(path);

            if (!root_node.IsMap()) {
                return Error {
                    .message = "Root document must be a YAML mapping",
                    .context = "LoadMapDocument",
                };
            }

            const YAML::Node version_node = root_node["format_version"];

            if (!version_node.IsDefined()) {
                return Error {
                    .message = "format_version does not exist!",
                    .context = "LoadMapDocument",
                };
            }

            MapDocument doc;
            doc.version = version_node.as<uint32_t>();

            if (doc.version != Constants::kCEMapSourceVersion) {
                return Error {
                    .message = std::format(
                        "Unsupported map format version: {}",
                        doc.version
                    ),
                    .context = "LoadMapDocument",
                };
            }

            const YAML::Node world_node = root_node["world"];

            if (!world_node.IsDefined() || !world_node.IsMap()) {
                return Error {
                    .message = "world must exist and be a YAML mapping",
                    .context = "LoadMapDocument",
                };
            }

            const YAML::Node brushes_node = world_node["brushes"];

            if (!brushes_node.IsDefined() || !brushes_node.IsSequence()) {
                return Error {
                    .message = "world.brushes must be a YAML sequence",
                    .context = "LoadMapDocument",
                };
            }

            if (progress) {
                progress->Reset(brushes_node.size());
            }

            for (const YAML::Node& brush_node : brushes_node) {
                Brush brush = ParseBrush(brush_node);

                if (brush.detail) {
                    doc.detail_brushes.push_back(std::move(brush));
                } else {
                    doc.structural_brushes.push_back(std::move(brush));
                }

                if (progress) {
                    progress->Advance();
                }
            }

            return doc;

        } catch (const std::exception& e) {
            return Error {
                .message = e.what(),
                .context = "LoadMapDocument",
            };
        }
    }
}

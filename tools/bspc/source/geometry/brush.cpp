#include "ce_bspc/geometry/brush.hpp"
#include "ce_bspc/geometry/geometry.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace CE::BSPC {
    bool IsPointInsideBrush(
        const Brush& brush,
        const glm::vec3& point,
        float epsilon
    ) {
        for (const BrushSide& side : brush.sides) {
            if (side.plane.SignedDistance(point) > epsilon) {
                return false;
            }
        }

        return true;
    }

    namespace {
        using dvec3 = glm::dvec3;

        // Size of the starting polygon for face generation. Windings that touch
        // this boundary belong to an unbounded (open) brush and are rejected.
        constexpr double kWorldExtent = 1.0e6;

        // Clips a polygon against the half-space dot(n, p) - d <= epsilon.
        // Points within epsilon of the plane are kept unchanged, matching the
        // tolerance of IsPointInsideBrush.
        std::vector<dvec3> ClipPolygon(
            const std::vector<dvec3>& polygon,
            const dvec3& normal,
            double distance,
            double epsilon
        ) {
            const size_t count = polygon.size();
            std::vector<double> dists(count);
            bool any_outside = false;
            bool any_inside = false;

            for (size_t i = 0; i < count; ++i) {
                dists[i] = glm::dot(normal, polygon[i]) - distance;

                if (dists[i] > epsilon) {
                    any_outside = true;
                } else {
                    any_inside = true;
                }
            }

            if (!any_outside) {
                return polygon;
            }

            if (!any_inside) {
                return {};
            }

            std::vector<dvec3> result;
            result.reserve(count + 2);

            for (size_t i = 0; i < count; ++i) {
                const size_t next = (i + 1) % count;
                const double dc = dists[i];
                const double dn = dists[next];

                if (dc <= epsilon) {
                    result.push_back(polygon[i]);
                }

                const bool crossing =
                    (dc > epsilon && dn < -epsilon) ||
                    (dc < -epsilon && dn > epsilon);

                if (crossing) {
                    const double t = dc / (dc - dn);
                    result.push_back(polygon[i] + (polygon[next] - polygon[i]) * t);
                }
            }

            return result;
        }

        float SignedPolyhedronVolume(const std::vector<Winding>& windings) {
            float signed_volume = 0.0f;

            for (const Winding& winding : windings) {
                if (winding.points.size() < 3) {
                    continue;
                }

                const glm::vec3& origin = winding.points[0];

                for (uint32_t j = 1; j + 1 < winding.points.size(); ++j) {
                    signed_volume += glm::dot(
                        origin,
                        glm::cross(winding.points[j], winding.points[j + 1])
                    ) / 6.0f;
                }
            }

            return signed_volume;
        }

        // Fills vertices, bounds and volume from already generated windings.
        void FinalizeGeometry(BrushGeometry& geometry) {
            geometry.vertices.clear();
            geometry.mins = glm::vec3(std::numeric_limits<float>::max());
            geometry.maxs = glm::vec3(std::numeric_limits<float>::lowest());

            for (const Winding& winding : geometry.windings) {
                for (const glm::vec3& point : winding.points) {
                    bool duplicate = false;

                    for (const glm::vec3& existing : geometry.vertices) {
                        if (glm::length(existing - point) <= kVertexDedupeEpsilon) {
                            duplicate = true;
                            break;
                        }
                    }

                    if (!duplicate) {
                        geometry.vertices.push_back(point);
                        geometry.mins = glm::min(geometry.mins, point);
                        geometry.maxs = glm::max(geometry.maxs, point);
                    }
                }
            }

            if (geometry.vertices.empty()) {
                geometry.mins = glm::vec3(0.0f);
                geometry.maxs = glm::vec3(0.0f);
            }

            geometry.volume = std::abs(SignedPolyhedronVolume(geometry.windings));
        }
    }

    // Builds the face polygon for one side by clipping a huge quad on the
    // side's plane against every other side. This is O(sides) per side instead
    // of the O(sides^3) plane-triple enumeration it replaces, and it runs in
    // double precision so the huge starting quad costs no accuracy. The result
    // is wound counter-clockwise around the side's normal.
    Winding GenerateBrushSideWinding(
        const Brush& brush,
        uint32_t side_index,
        float epsilon
    ) {
        Winding winding;

        if (side_index >= brush.sides.size() || brush.sides.size() < 4) {
            return winding;
        }

        const Plane& side_plane = brush.sides[side_index].plane;

        dvec3 normal(side_plane.normal);
        const double length = glm::length(normal);

        if (!(length > 1e-12) || !std::isfinite(length) ||
            !std::isfinite(side_plane.distance)) {
            return winding;
        }

        normal /= length;
        const double distance = static_cast<double>(side_plane.distance) / length;
        const double eps = static_cast<double>(epsilon);

        const dvec3 reference = std::abs(normal.x) < 0.9
            ? dvec3(1.0, 0.0, 0.0)
            : dvec3(0.0, 1.0, 0.0);
        const dvec3 axis_u = glm::normalize(glm::cross(reference, normal));
        const dvec3 axis_v = glm::cross(normal, axis_u);
        const dvec3 center = normal * distance;

        std::vector<dvec3> polygon = {
            center - axis_u * kWorldExtent - axis_v * kWorldExtent,
            center + axis_u * kWorldExtent - axis_v * kWorldExtent,
            center + axis_u * kWorldExtent + axis_v * kWorldExtent,
            center - axis_u * kWorldExtent + axis_v * kWorldExtent,
        };

        for (uint32_t i = 0; i < brush.sides.size() && !polygon.empty(); ++i) {
            if (i == side_index) {
                continue;
            }

            dvec3 other_normal(brush.sides[i].plane.normal);
            const double other_length = glm::length(other_normal);

            if (!(other_length > 1e-12) || !std::isfinite(other_length) ||
                !std::isfinite(brush.sides[i].plane.distance)) {
                return winding;
            }

            other_normal /= other_length;

            polygon = ClipPolygon(
                polygon,
                other_normal,
                static_cast<double>(brush.sides[i].plane.distance) / other_length,
                eps
            );
        }

        if (polygon.size() < 3) {
            return winding;
        }

        // Remove consecutive duplicates (including last == first).
        std::vector<dvec3> cleaned;
        cleaned.reserve(polygon.size());

        for (const dvec3& point : polygon) {
            if (cleaned.empty() ||
                glm::length(point - cleaned.back()) > kVertexDedupeEpsilon) {
                cleaned.push_back(point);
            }
        }

        while (cleaned.size() > 1 &&
               glm::length(cleaned.front() - cleaned.back()) <= kVertexDedupeEpsilon) {
            cleaned.pop_back();
        }

        if (cleaned.size() < 3) {
            return winding;
        }

        // A point near the starting quad means the brush is open on this side.
        for (const dvec3& point : cleaned) {
            if (std::abs(point.x) > kWorldExtent * 0.5 ||
                std::abs(point.y) > kWorldExtent * 0.5 ||
                std::abs(point.z) > kWorldExtent * 0.5) {
                return winding;
            }
        }

        winding.points.reserve(cleaned.size());

        for (const dvec3& point : cleaned) {
            winding.points.emplace_back(
                static_cast<float>(point.x),
                static_cast<float>(point.y),
                static_cast<float>(point.z)
            );
        }

        return winding;
    }

    BrushGeometry ComputeBrushGeometry(const Brush& brush, float epsilon) {
        BrushGeometry geometry;
        geometry.windings.reserve(brush.sides.size());

        for (uint32_t i = 0; i < brush.sides.size(); ++i) {
            geometry.windings.push_back(
                GenerateBrushSideWinding(brush, i, epsilon)
            );
        }

        FinalizeGeometry(geometry);
        return geometry;
    }

    GeometricBrush MakeGeometricBrush(Brush brush, float epsilon) {
        // Geometry and the BSP builder must see the same planes. Normalize()
        // can snap a normal, so do it before any windings are generated.
        for (BrushSide& side : brush.sides) {
            side.plane.Normalize();
        }

        GeometricBrush result;
        result.geometry = ComputeBrushGeometry(brush, epsilon);
        result.brush = std::move(brush);
        return result;
    }

    namespace {
        bool PlaneIsUsable(const Plane& plane, float epsilon) {
            return std::isfinite(plane.normal.x) &&
                std::isfinite(plane.normal.y) &&
                std::isfinite(plane.normal.z) &&
                std::isfinite(plane.distance) &&
                glm::length(plane.normal) > epsilon;
        }

        // Builds a piece from `source` plus one cap plane. Sides that no longer
        // produce a face are dropped. Returns nullopt if nothing is left.
        std::optional<GeometricBrush> BuildClippedPiece(
            const Brush& source,
            const Plane& cap_plane,
            float epsilon
        ) {
            Brush candidate = source;
            candidate.sides.push_back(BrushSide{
                .plane = cap_plane,
                .material_path = kDefaultBrushCapMaterial,
                .on_node = true,
                .visible = false,
            });

            GeometricBrush piece;
            piece.brush.contents = source.contents;
            piece.brush.detail = source.detail;

            for (uint32_t i = 0; i < candidate.sides.size(); ++i) {
                Winding winding = GenerateBrushSideWinding(candidate, i, epsilon);

                if (!winding.Empty()) {
                    piece.brush.sides.push_back(std::move(candidate.sides[i]));
                    piece.geometry.windings.push_back(std::move(winding));
                }
            }

            if (piece.brush.sides.empty()) {
                return std::nullopt;
            }

            FinalizeGeometry(piece.geometry);
            return piece;
        }
    }

    std::optional<GeometricBrush> ClipGeometricBrush(
        const GeometricBrush& brush,
        const Plane& clipping_plane,
        float epsilon
    ) {
        Plane plane = clipping_plane;
        plane.Normalize();

        if (!PlaneIsUsable(plane, epsilon)) {
            return std::nullopt;
        }

        bool has_inside = false;
        bool has_outside = false;

        for (const glm::vec3& point : brush.geometry.vertices) {
            if (plane.SignedDistance(point) > epsilon) {
                has_outside = true;
            } else {
                has_inside = true;
            }
        }

        if (!has_inside) {
            return std::nullopt;
        }

        if (!has_outside) {
            return brush;
        }

        return BuildClippedPiece(brush.brush, plane, epsilon);
    }

    std::optional<Brush> ClipBrush(
        const Brush& brush,
        const Plane& clipping_plane,
        float epsilon
    ) {
        std::optional<GeometricBrush> clipped = ClipGeometricBrush(
            MakeGeometricBrush(brush, epsilon),
            clipping_plane,
            epsilon
        );

        if (!clipped.has_value()) {
            return std::nullopt;
        }

        return std::move(clipped->brush);
    }

    Result<GeometricBrushSplit> SplitGeometricBrush(
        const GeometricBrush& brush,
        const Plane& splitting_plane,
        float epsilon
    ) {
        Plane plane = splitting_plane;
        plane.Normalize();

        if (!PlaneIsUsable(plane, epsilon)) {
            return Error{
                "Splitting plane is invalid.",
                "Splitting plane",
                {},
            };
        }

        bool has_front = false;
        bool has_back = false;

        for (const glm::vec3& point : brush.geometry.vertices) {
            const float distance = plane.SignedDistance(point);

            if (distance > epsilon) {
                has_front = true;
            } else if (distance < -epsilon) {
                has_back = true;
            }
        }

        GeometricBrushSplit split;

        if (!has_front && !has_back) {
            return split;
        }

        if (has_front && !has_back) {
            split.front = brush;
            return split;
        }

        if (has_back && !has_front) {
            split.back = brush;
            return split;
        }

        Plane front_plane = plane;
        front_plane.normal = -front_plane.normal;
        front_plane.distance = -front_plane.distance;

        split.back = BuildClippedPiece(brush.brush, plane, epsilon);
        split.front = BuildClippedPiece(brush.brush, front_plane, epsilon);

        if (!split.back.has_value() || !split.front.has_value()) {
            return Error{
                "Splitting plane intersection did not produce two valid brushes.",
                "Brush split",
                {},
            };
        }

        const Status back_status = ValidateBrush(
            split.back->brush,
            split.back->geometry,
            epsilon
        );

        if (back_status.HasError()) {
            return back_status.GetError();
        }

        const Status front_status = ValidateBrush(
            split.front->brush,
            split.front->geometry,
            epsilon
        );

        if (front_status.HasError()) {
            return front_status.GetError();
        }

        return split;
    }

    Result<BrushSplit> SplitBrush(
        const Brush& brush,
        const Plane& splitting_plane,
        float epsilon
    ) {
        const GeometricBrush geometric = MakeGeometricBrush(brush, epsilon);
        const Status brush_status = ValidateBrush(
            geometric.brush,
            geometric.geometry,
            epsilon
        );

        if (brush_status.HasError()) {
            return brush_status.GetError();
        }

        const Result<GeometricBrushSplit> result = SplitGeometricBrush(
            geometric,
            splitting_plane,
            epsilon
        );

        if (result.HasError()) {
            return result.GetError();
        }

        BrushSplit split;

        if (result.Value().front.has_value()) {
            split.front = result.Value().front->brush;
        }

        if (result.Value().back.has_value()) {
            split.back = result.Value().back->brush;
        }

        return split;
    }

    Status ValidateBrush(const Brush& brush, float epsilon) {
        // Plane sanity must be checked before any geometry is generated, so
        // only build geometry once the cheap checks pass.
        constexpr float kNormalEpsilon = kPlaneNormalEpsilon;

        if (brush.sides.size() >= 4) {
            bool planes_ok = true;

            for (const BrushSide& side : brush.sides) {
                const glm::vec3& n = side.plane.normal;
                const float len = glm::length(n);

                if (!std::isfinite(n.x) || !std::isfinite(n.y) ||
                    !std::isfinite(n.z) || !std::isfinite(side.plane.distance) ||
                    len <= kNormalEpsilon ||
                    glm::abs(len - 1.0f) > kNormalEpsilon) {
                    planes_ok = false;
                    break;
                }
            }

            if (planes_ok) {
                return ValidateBrush(
                    brush,
                    ComputeBrushGeometry(brush, epsilon),
                    epsilon
                );
            }
        }

        return ValidateBrush(brush, BrushGeometry{}, epsilon);
    }

    Status ValidateBrush(
        const Brush& brush,
        const BrushGeometry& geometry,
        float epsilon
    ) {
        Errors errors;

        constexpr float kNormalEpsilon = kPlaneNormalEpsilon;

        const float area_epsilon = epsilon * epsilon;
        const float volume_epsilon = epsilon * epsilon * epsilon;

        auto add_error = [&](const std::string& message, const std::string& context) {
            errors.emplace_back(Error{message, context, {}});
        };

        // A convex polyhedron requires at least four planes.
        if (brush.sides.size() < 4) {
            add_error(
                "Brush must have at least four sides.",
                "Brush"
            );

            return errors;
        }

        // Validate plane data before performing geometric operations.
        bool planes_valid = true;

        for (uint32_t i = 0; i < brush.sides.size(); ++i) {
            const Plane& plane = brush.sides[i].plane;
            const glm::vec3& normal = plane.normal;

            const std::string context = "Side " + std::to_string(i);

            if (!std::isfinite(normal.x) ||
                !std::isfinite(normal.y) ||
                !std::isfinite(normal.z) ||
                !std::isfinite(plane.distance)) {

                add_error(
                    "Plane contains non-finite values.",
                    context
                );

                planes_valid = false;
                continue;
            }

            const float normal_length = glm::length(normal);

            if (normal_length <= kNormalEpsilon) {
                add_error(
                    "Plane has a zero-length normal.",
                    context
                );

                planes_valid = false;
                continue;
            }

            if (glm::abs(normal_length - 1.0f) > kNormalEpsilon) {
                add_error(
                    "Plane normal is not normalized.",
                    context
                );

                planes_valid = false;
            }
        }

        // Check for coincident planes.
        for (uint32_t i = 0; i < brush.sides.size(); ++i) {
            const Plane& a = brush.sides[i].plane;

            const float length_a = glm::length(a.normal);

            if (!std::isfinite(length_a) ||
                glm::abs(length_a - 1.0f) > kNormalEpsilon) {
                continue;
            }

            for (uint32_t j = i + 1; j < brush.sides.size(); ++j) {
                const Plane& b = brush.sides[j].plane;

                const float length_b = glm::length(b.normal);

                if (!std::isfinite(length_b) ||
                    glm::abs(length_b - 1.0f) > kNormalEpsilon) {
                    continue;
                }

                if (PlanesEqual(a, b) || PlanesOpposite(a, b)) {
                    add_error(
                        "Brush contains coincident planes.",
                        "Sides " + std::to_string(i) +
                        " and " + std::to_string(j)
                    );
                }
            }
        }

        // Winding checks assume normalized, valid planes.
        if (!planes_valid) {
            return errors;
        }

        if (geometry.windings.size() != brush.sides.size()) {
            add_error(
                "Brush geometry does not match its sides.",
                "Brush"
            );

            return errors;
        }

        bool volume_valid = true;

        for (uint32_t i = 0; i < brush.sides.size(); ++i) {
            const Winding& winding = geometry.windings[i];
            const std::string context = "Side " + std::to_string(i);

            if (winding.points.size() < 3) {
                add_error(
                    "Brush side does not produce a valid face.",
                    context
                );

                volume_valid = false;
                continue;
            }

            // Polygon area vector.
            glm::vec3 area_vector(0.0f);

            for (uint32_t j = 0; j < winding.points.size(); ++j) {
                const glm::vec3& a = winding.points[j];
                const glm::vec3& b = winding.points[
                    (j + 1) % winding.points.size()
                ];

                area_vector += glm::cross(a, b);
            }

            area_vector *= 0.5f;

            const float area = glm::length(area_vector);

            if (!std::isfinite(area) || area <= area_epsilon) {
                add_error(
                    "Brush side produces a degenerate face.",
                    context
                );

                volume_valid = false;
                continue;
            }

            // Ensure the winding faces outward.
            if (glm::dot(area_vector, brush.sides[i].plane.normal) <= 0.0f) {
                add_error(
                    "Brush face winding has an invalid orientation.",
                    context
                );

                volume_valid = false;
            }
        }

        // A closed convex brush must enclose a non-zero volume.
        if (volume_valid) {
            if (!std::isfinite(geometry.volume) ||
                geometry.volume <= volume_epsilon) {
                add_error(
                    "Brush does not enclose a valid volume.",
                    "Brush"
                );
            }
        }

        if (!errors.empty()) {
            return errors;
        }

        return {};
    }
}
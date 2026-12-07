#include "rounded_edge_builder.h"

#include "mesh_builder.h"
#include "predicates.h"

#include <cmath>
#include <godot_cpp/core/math.hpp>
#include <utility>

using namespace godot;
using namespace octopath_gond::diagnostics;

namespace octopath_gond::geometry {

namespace {

/// Samples an elliptical arc after validating radii, sweep, and segment count.
Result<RoundedEdgeSection> sample_elliptical_arc(
		const Vector2 &radii, real_t sweep_radians, int segments) {
	constexpr auto half_turn = static_cast<real_t>(Math::PI);
	if (!is_usable_length(radii.x) || !is_usable_length(radii.y) ||
			!std::isfinite(sweep_radians) || sweep_radians <= 0 ||
			sweep_radians > half_turn || segments < 1) {
		return std::unexpected(invalid_geometry("Rounded edge profile",
				"requires usable radii, a sweep greater than zero and at most "
				"pi, and at least one segment"));
	}

	const auto count = static_cast<std::size_t>(segments);
	std::vector<Vector2> samples;
	samples.reserve(count + 1);
	samples.emplace_back(0, -radii.y);
	for (std::size_t i = 1; i <= count; ++i) {
		const real_t fraction = static_cast<real_t>(i) /
				static_cast<real_t>(count);
		const real_t angle = sweep_radians * fraction;
		if (i == count && sweep_radians == half_turn) {
			samples.emplace_back(0, radii.y);
		} else {
			samples.emplace_back(
					radii.x * Math::sin(angle), -radii.y * Math::cos(angle));
		}
	}
	return RoundedEdgeSection{ std::move(samples) };
}

/// The caller verifies that each section point has matching end attributes.
std::vector<QuadStripVertex> build_rounded_edge_row(
		const RoundedEdgeSection &section, const RoundedEdgeEnd &end) {
	std::vector<QuadStripVertex> row;
	row.reserve(section.points.size());
	for (std::size_t i = 0; i < section.points.size(); ++i) {
		const Vector2 &point = section.points[i];
		const auto &attributes = end.attributes[i];
		row.push_back({ end.placement.xform(Vector3(point.x, point.y, 0)),
				attributes.normal,
				attributes.uv });
	}
	return row;
}

} // namespace

Result<RoundedEdgeSection> resolve_rounded_edge(
		const IntersectingRoundedEdgeSpec &spec) {
	constexpr auto half_turn = static_cast<real_t>(Math::PI);
	if (!std::isfinite(spec.included_angle) || spec.included_angle <= 0 ||
			spec.included_angle >= half_turn) {
		return std::unexpected(invalid_geometry("Intersecting rounded edge",
				"requires a face angle between zero and pi"));
	}
	return sample_elliptical_arc(Vector2(spec.radius, spec.radius),
			half_turn - spec.included_angle,
			spec.segments);
}

Result<RoundedEdgeSection> resolve_rounded_edge(
		const ParallelRoundedEdgeSpec &spec) {
	return sample_elliptical_arc(Vector2(spec.reach, spec.half_separation),
			static_cast<real_t>(Math::PI),
			spec.segments);
}

Result<void> add_rounded_edge(SurfaceTool &st,
		const RoundedEdgeSection &section,
		const RoundedEdgeEnd &first,
		const RoundedEdgeEnd &second) {
	if (first.attributes.size() != section.points.size() ||
			second.attributes.size() != section.points.size()) {
		return std::unexpected(invalid_geometry("Rounded edge",
				"requires one set of vertex attributes per section point at "
				"each end"));
	}

	const auto first_row = build_rounded_edge_row(section, first);
	const auto second_row = build_rounded_edge_row(section, second);
	return add_quad_strip(st, first_row, second_row);
}

Result<void> add_rounded_edge(SurfaceTool &st, const RoundedEdgeSpec &spec) {
	const Vector3 edge = spec.end - spec.start;
	const real_t length = edge.length();
	if (!spec.start.is_finite() || !spec.end.is_finite() ||
			!is_usable_length(length) || !is_usable_length(spec.radius) ||
			!is_usable_length(spec.tile_size) || spec.segments < 1) {
		return std::unexpected(invalid_geometry("Rounded edge",
				"requires finite endpoints, usable length, radius and tile "
				"size, and at least one segment"));
	}

	const Vector3 along = edge / length;
	const Vector3 &first_direction = spec.first_face_direction;
	const Vector3 &second_direction = spec.second_face_direction;
	const Vector3 cross = first_direction.cross(second_direction);
	const real_t sine = cross.length();
	if (!first_direction.is_normalized() || !second_direction.is_normalized() ||
			!Math::is_zero_approx(first_direction.dot(along)) ||
			!Math::is_zero_approx(second_direction.dot(along)) ||
			Math::is_zero_approx(sine)) {
		return std::unexpected(invalid_geometry("Rounded edge face directions",
				"must be distinct, non-opposite unit directions perpendicular "
				"to the edge"));
	}

	const Vector3 axis = cross / sine;
	const real_t angle = Math::atan2(
			sine, first_direction.dot(second_direction));
	const real_t sweep = static_cast<real_t>(Math::PI) - angle;
	const real_t setback = spec.radius / Math::tan(angle * real_t{ 0.5 });
	const Vector3 start_normal = first_direction.cross(axis).normalized();
	const Vector3 end_normal = axis.cross(second_direction).normalized();
	const Vector3 first_tangent = first_direction * setback;
	const Vector3 center = first_tangent - start_normal * spec.radius;
	const real_t u_end = length / spec.tile_size;
	const real_t v_end = spec.radius * sweep / spec.tile_size;
	const auto rounded_edge_resolved = resolve_rounded_edge(
			IntersectingRoundedEdgeSpec{ .included_angle = angle,
					.radius = spec.radius,
					.segments = spec.segments });
	if (!rounded_edge_resolved) {
		return std::unexpected(rounded_edge_resolved.error());
	}

	const Vector3 arc_x = start_normal.cross(axis).normalized();
	const Vector3 arc_y = -start_normal;
	const Basis placement_basis(arc_x, arc_y, along);
	const std::size_t segments = rounded_edge_resolved->points.size() - 1;
	std::vector<RoundedEdgeVertexAttributes> start_attributes;
	std::vector<RoundedEdgeVertexAttributes> end_attributes;
	start_attributes.reserve(rounded_edge_resolved->points.size());
	end_attributes.reserve(rounded_edge_resolved->points.size());
	for (std::size_t i = 0; i <= segments; ++i) {
		const real_t fraction = static_cast<real_t>(i) /
				static_cast<real_t>(segments);
		const Vector2 &point = rounded_edge_resolved->points[i];
		const Vector3 normal = i == 0 ? start_normal
				: i == segments
				? end_normal
				: ((arc_x * point.x + arc_y * point.y) / spec.radius)
						  .normalized();
		start_attributes.push_back({ normal, Vector2(0, fraction * v_end) });
		end_attributes.push_back({ normal, Vector2(u_end, fraction * v_end) });
	}
	const RoundedEdgeEnd start_end{
		Transform3D(placement_basis, spec.start + center), start_attributes
	};
	const RoundedEdgeEnd finish_end{
		Transform3D(placement_basis, spec.end + center), end_attributes
	};

	// Keep UV directions tied to the authored endpoints and faces even
	// when the face directions are supplied in the opposite order.
	if (axis.dot(along) > 0) {
		return add_rounded_edge(
				st, *rounded_edge_resolved, finish_end, start_end);
	}
	return add_rounded_edge(st, *rounded_edge_resolved, start_end, finish_end);
}

} // namespace octopath_gond::geometry

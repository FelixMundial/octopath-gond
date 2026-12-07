#include "roof_resolver.h"

#include "geometry/predicates.h"
#include "geometry/rounded_edge_builder.h"

#include <algorithm>
#include <cmath>
#include <godot_cpp/core/math.hpp>
#include <utility>

using namespace godot;
using namespace octopath_gond::geometry;
using namespace octopath_gond::diagnostics;

namespace octopath_gond::building {

namespace {

/// Derived dimensions for the roof shell and its lining.
struct RoofShellSpec {
	real_t half_width;
	real_t half_depth;
	real_t ridge_y;
	real_t eave_y;
	real_t thickness;
	real_t edge_radius;
};

/// Resolve the ridge, eaves and usable edge radius before emitting surfaces.
Result<RoofShellSpec> resolve_roof_shell(
		const RoofSpec &spec, const Vector2 &half_footprint) {
	if (!std::isfinite(spec.pitch_degrees) ||
			!has_usable_area(Rect2(-half_footprint.x,
					-half_footprint.y,
					spec.width,
					spec.depth))) {
		return std::unexpected(invalid_geometry("Pitch and wall footprint",
				"pitch must be finite and wall dimensions must be usable"));
	}

	const real_t pitch = Math::deg_to_rad(spec.pitch_degrees);
	const real_t slope = std::tan(pitch);

	const real_t roof_x = half_footprint.x + spec.eave_overhang;
	const real_t roof_z = half_footprint.y + spec.rake_overhang;
	const real_t ridge_y = spec.wall_top + half_footprint.x * slope;
	const real_t eave_y = spec.wall_top - spec.eave_overhang * slope;
	const real_t rise = ridge_y - eave_y;
	if (!has_usable_area(Rect2(-roof_x, -roof_z, 2 * roof_x, 2 * roof_z)) ||
			!is_usable_length(rise)) {
		return std::unexpected(invalid_layout("Roof spans and rise",
				"must remain finite and usable after applying overhangs and "
				"pitch"));
	}

	// The lower tangency sits farther inboard than the upper one. Leave
	// enough eave overhang for its full horizontal setback.
	const real_t pitch_cos = Math::cos(pitch);
	const real_t half_normal_thickness = spec.shell_thickness * pitch_cos *
			real_t{ 0.5 };
	const real_t normal_x = half_normal_thickness * Math::sin(pitch);
	const real_t eave_room = spec.eave_overhang - 2 * normal_x;
	const real_t eave_radius_limit = eave_room > 0
			? std::sqrt(spec.eave_overhang * eave_room) / pitch_cos
			: real_t{ 0 };
	const real_t radius_limit = std::min(
			{ half_normal_thickness, eave_radius_limit, spec.rake_overhang });
	const real_t radius = std::min(
			radius_limit, spec.requested_edge_radius.value_or(radius_limit));
	const real_t edge_radius = spec.rounded_edges && is_usable_length(radius)
			? radius
			: real_t{ 0 };

	return RoofShellSpec{
		.half_width = roof_x,
		.half_depth = roof_z,
		.ridge_y = ridge_y,
		.eave_y = eave_y,
		.thickness = spec.shell_thickness,
		.edge_radius = edge_radius,
	};
}

/// Places each cross-section point on a shared ring around the shell.
Result<std::vector<RoofPerimeter>> resolve_roof_rings(
		const RoofShellSpec &spec, real_t slope) {
	const real_t pitch = Math::atan(slope);
	const real_t pitch_cos = Math::cos(pitch);
	const real_t pitch_sin = Math::sin(pitch);
	const real_t half_normal_thickness = spec.thickness * pitch_cos *
			real_t{ 0.5 };
	const bool is_rounded = is_usable_length(spec.edge_radius);
	auto edge_section = is_rounded
			? resolve_rounded_edge(ParallelRoundedEdgeSpec{
					  .half_separation = half_normal_thickness,
					  .reach = spec.edge_radius })
			: Result<RoundedEdgeSection>{ RoundedEdgeSection{
					  { Vector2(0, -half_normal_thickness),
							  Vector2(0, half_normal_thickness) } } };
	if (!edge_section) {
		return std::unexpected(edge_section.error());
	}

	// Project the eave arc onto X so its outermost vertex stays within the
	// authored overhang. Both adjoining edges use the same corner placement.
	real_t outermost = 0;
	if (is_rounded) {
		for (const Vector2 &point : edge_section->points) {
			outermost = std::max(
					outermost, point.x * pitch_cos + point.y * pitch_sin);
		}
	}
	const real_t eave_x = spec.half_width - outermost;
	const real_t eave_center_y = spec.eave_y + outermost * slope +
			spec.thickness * real_t{ 0.5 };
	const real_t ridge_center_y = spec.ridge_y + spec.thickness * real_t{ 0.5 };
	const real_t rake_z = spec.half_depth - spec.edge_radius;
	const auto eave_transform = [&](real_t side, real_t end) {
		const Vector3 across = is_rounded
				? Vector3(side * pitch_cos, -pitch_sin, end)
				: Vector3(0, 0, end);
		const Vector3 through = is_rounded
				? Vector3(side * pitch_sin, pitch_cos, 0)
				: Vector3(0, 1 / pitch_cos, 0);
		return Transform3D(Basis(across, through, across.cross(through)),
				Vector3(side * eave_x, eave_center_y, end * rake_z));
	};
	const auto ridge_transform = [&](real_t end) {
		const Vector3 across(0, 0, end);
		const Vector3 through(0, 1 / pitch_cos, 0);
		return Transform3D(Basis(across, through, across.cross(through)),
				Vector3(0, ridge_center_y, end * rake_z));
	};

	const std::array placements{ eave_transform(-1, 1),
		ridge_transform(1),
		eave_transform(1, 1),
		eave_transform(1, -1),
		ridge_transform(-1),
		eave_transform(-1, -1) };
	std::vector<RoofPerimeter> rings;
	rings.reserve(edge_section->points.size());
	for (const Vector2 &point : edge_section->points) {
		RoofPerimeter ring;
		for (std::size_t i = 0; i < ring.size(); ++i) {
			ring[i] = placements[i].xform(Vector3(point.x, point.y, 0));
			if (!ring[i].is_finite()) {
				return std::unexpected(invalid_layout(
						"Roof perimeter", "miter points must be finite"));
			}
		}
		rings.push_back(ring);
	}
	return rings;
}

} // namespace

Result<ResolvedRoofLayout> resolve_roof_layout(const RoofSpec &spec) {
	const Vector2 half_footprint = Vector2(spec.width, spec.depth) *
			real_t{ 0.5 };
	const auto shell = resolve_roof_shell(spec, half_footprint);
	if (!shell) {
		return std::unexpected(shell.error());
	}
	const real_t rise = shell->ridge_y - spec.wall_top;
	if (!is_usable_length(spec.gable_wall_thickness) ||
			!is_usable_length(rise) || !std::isfinite(spec.floor_y)) {
		return std::unexpected(invalid_layout("Gables",
				"require a positive rise and wall thickness and a finite UV "
				"origin"));
	}
	const real_t slope = (shell->ridge_y - shell->eave_y) / shell->half_width;
	auto rings = resolve_roof_rings(*shell, slope);
	if (!rings) {
		return std::unexpected(rings.error().in_component("Shell"));
	}
	return ResolvedRoofLayout{
		.gables = {
			.wall_half_width = half_footprint.x,
			.wall_half_depth = half_footprint.y,
			.wall_top = spec.wall_top,
			.ridge_y = shell->ridge_y,
			.wall_thickness = spec.gable_wall_thickness,
			.uv_origin_y = spec.floor_y,
		},
		.slope = slope,
		.edge_radius = shell->edge_radius,
		.rings = std::move(*rings),
	};
}

} // namespace octopath_gond::building

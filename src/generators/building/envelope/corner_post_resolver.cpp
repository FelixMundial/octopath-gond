#include "corner_post_resolver.h"

#include "geometry/cylinder_builder.h"
#include "geometry/predicates.h"

#include <algorithm>

using namespace godot;
using namespace octopath_gond::diagnostics;
using namespace octopath_gond::geometry;

namespace octopath_gond::building {

namespace {

/// Checks the resolved member footprint and vertical placement against the building.
Result<void> validate_member_fit(
		const CornerPostMember &member, const Vector2 &footprint) {
	const Vector2 clearance = footprint - 2 * member.center_inset -
			member.footprint.extents();
	if (!is_usable_length(clearance.x) || !is_usable_length(clearance.y)) {
		return std::unexpected(invalid_layout("Corner spacing",
				"opposite members must leave a usable gap on both axes"));
	}
	if (!is_usable_length(member.top - member.bottom)) {
		return std::unexpected(invalid_layout("Height",
				"the top must leave a usable height above the bottom"));
	}
	return {};
}

/// Measures the full footprint reach along the facade from the corner.
real_t compute_member_footprint_reach(
		const CornerPostMember &member, bool side_facade) {
	const Vector2 half = member.footprint.extents() * real_t{ 0.5 };
	return side_facade ? member.center_inset.y + half.y
					   : member.center_inset.x + half.x;
}

/// Measures where the member meets the facade plane, from the corner.
real_t compute_member_wall_face_reach(
		const CornerPostMember &member, bool side_facade) {
	if (!member.footprint.is_cylindrical()) {
		return compute_member_footprint_reach(member, side_facade);
	}
	const Vector2 center = member.center_inset;
	const real_t along = side_facade ? center.y : center.x;
	const real_t normal = side_facade ? center.x : center.y;
	const real_t radius = member.footprint.diameter * real_t{ 0.5 };
	// A tangent cylinder meets the wall at its center inset along the facade.
	return along + cylinder_chord_half_width(radius, normal);
}

/// Appends facade-local post regions at both ends of a wall.
void append_end_regions(std::vector<Rect2> &regions,
		real_t half_span,
		real_t inset,
		real_t bottom,
		real_t height) {
	if (is_usable_length(inset)) {
		regions.emplace_back(-half_span, bottom, inset, height);
		regions.emplace_back(half_span - inset, bottom, inset, height);
	}
}

} // namespace

Result<std::vector<CornerPostMember>> resolve_corner_posts(
		const CornerPostStyle &style,
		const Vector2 &footprint,
		real_t foundation_top,
		real_t wall_top) {
	if (!style.enabled) {
		return {};
	}
	const real_t projection = style.shaft_projection();
	const Vector2 center = style.shaft.extents() * real_t{ 0.5 } -
			Vector2(projection, projection);
	const real_t shaft_bottom = foundation_top +
			(style.has_base ? style.base_height : real_t{ 0 });
	std::vector<CornerPostMember> members{
		{ CornerPostPart::Shaft, style.shaft, center, shaft_bottom, wall_top },
	};
	if (style.has_base) {
		members.push_back({ CornerPostPart::Base,
				style.base,
				center,
				foundation_top,
				shaft_bottom });
	}
	for (const auto &member : members) {
		if (const auto fit = validate_member_fit(member, footprint); !fit) {
			return std::unexpected(
					fit.error().in_component(member.component_name()));
		}
	}
	return members;
}

CornerPostOcclusion resolve_corner_post_occlusion(
		const std::vector<CornerPostMember> &members,
		bool side_facade,
		real_t exterior_span,
		real_t floor_y) {
	CornerPostOcclusion occlusion;
	const real_t half_span = exterior_span * real_t{ 0.5 };
	for (const CornerPostMember &member : members) {
		const Vector2 half = member.footprint.extents() * real_t{ 0.5 };
		const real_t normal = side_facade ? member.center_inset.x
										  : member.center_inset.y;
		const real_t projection = (side_facade ? half.x : half.y) - normal;
		const real_t footprint_reach = compute_member_footprint_reach(
				member, side_facade);
		occlusion.opening_inset = std::max(
				occlusion.opening_inset, footprint_reach);
		if (projection < 0) {
			continue;
		}
		const real_t join = compute_member_wall_face_reach(member, side_facade);
		const real_t bottom = member.bottom - floor_y;
		const real_t height = member.top - member.bottom;
		append_end_regions(occlusion.rails, half_span, join, bottom, height);
		// Both faces meet the curve when the cylinder spans the exterior
		// corner. This also removes the sharp wall tip at small projections.
		const bool round_corner = member.footprint.is_cylindrical() &&
				half.x >= member.center_inset.x &&
				half.y >= member.center_inset.y;
		const bool coplanar_box = !member.footprint.is_cylindrical() &&
				projection == 0;
		if (round_corner || coplanar_box) {
			append_end_regions(
					occlusion.wall_faces, half_span, join, bottom, height);
		}
	}
	return occlusion;
}

} // namespace octopath_gond::building

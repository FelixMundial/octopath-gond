#include "profile_resolver.h"

#include "diagnostics/diagnostic.h"
#include "envelope/corner_post_resolver.h"
#include "geometry/predicates.h"
#include "validation/building_validator.h"

#include <utility>

using namespace godot;
using namespace octopath_gond::geometry;
using namespace octopath_gond::validation;
using namespace octopath_gond::diagnostics;

namespace octopath_gond::building {

Result<ResolvedBuildingConfig> resolve_profile(const BuildingProfile *profile) {
	if (!profile) {
		return std::unexpected(
				invalid_field("profile", "a BuildingProfile is required"));
	}
	const Ref<BuildingStyle> style = profile->get_style();
	if (style.is_null()) {
		return std::unexpected(
				invalid_field("style", "a BuildingStyle is required"));
	}

	Ref<FacadeStyle> facade = style->get_facade();
	if (facade.is_null()) {
		facade.instantiate();
	}
	Ref<RoofStyle> roof = style->get_roof();
	if (roof.is_null()) {
		roof.instantiate();
	}
	const auto snapshot = style->to_snapshot(*facade.ptr(), *roof.ptr());
	const Vector2 footprint = profile->get_footprint_size();
	if (const auto valid = validate_building_inputs(footprint, snapshot);
			!valid) {
		return std::unexpected(valid.error());
	}

	const auto &walls = snapshot.facade_style;
	const Vector2 interior = footprint -
			Vector2(1, 1) * (2 * walls.wall_thickness);
	if (!is_usable_length(interior.x) || !is_usable_length(interior.y)) {
		return std::unexpected(invalid_layout("Interior footprint",
				"opposite walls must leave usable width and depth"));
	}
	const auto &slabs = snapshot.slab_style;
	const real_t floor_y = slabs.foundation_height + slabs.floor_slab_thickness;
	const real_t wall_top = floor_y + walls.wall_height;
	if (!is_usable_length(floor_y - slabs.foundation_height) ||
			!is_usable_length(wall_top - floor_y)) {
		return std::unexpected(invalid_layout("Building elevations",
				"foundation, floor and wall tops must remain finite and "
				"distinct"));
	}

	auto posts = resolve_corner_posts(
			walls.corner_posts, footprint, slabs.foundation_height, wall_top);
	if (!posts) {
		return std::unexpected(posts.error());
	}

	const Ref<BuildingPalette> palette = style->get_palette();
	return ResolvedBuildingConfig{
		.footprint = footprint,
		.floor_y = floor_y,
		.wall_top = wall_top,
		.side_span = interior.y,
		.style_snapshot = snapshot,
		.corner_members = std::move(*posts),
		.palette = palette.is_valid() ? palette->to_snapshot()
									  : BuildingPalette::default_snapshot(),
	};
}

} // namespace octopath_gond::building

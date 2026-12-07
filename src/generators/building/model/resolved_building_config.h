#ifndef OCTOPATH_GOND_RESOLVED_BUILDING_CONFIG_H
#define OCTOPATH_GOND_RESOLVED_BUILDING_CONFIG_H

#include "building_style_snapshot.h"
#include "corner_post_types.h"
#include "materials/surface_finish_snapshot.h"

#include <godot_cpp/variant/vector2.hpp>
#include <vector>

namespace octopath_gond::building {

/// Checked building dimensions and placements shared by scene builders.
/// Opening styles remain conditional on the layout selected per facade.
struct ResolvedBuildingConfig {
	godot::Vector2 footprint;
	godot::real_t floor_y;
	godot::real_t wall_top;
	godot::real_t side_span;
	BuildingStyleSnapshot style_snapshot;
	std::vector<CornerPostMember> corner_members;
	materials::BuildingPaletteSnapshot palette;
};

} // namespace octopath_gond::building

#endif

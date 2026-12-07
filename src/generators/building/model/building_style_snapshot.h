#ifndef OCTOPATH_GOND_BUILDING_STYLE_SNAPSHOT_H
#define OCTOPATH_GOND_BUILDING_STYLE_SNAPSHOT_H

#include "corner_post_types.h"
#include "opening_style_snapshot.h"

#include <godot_cpp/core/math_defs.hpp>

namespace octopath_gond::building {

/// Style rules for fitting openings to a facade.
struct OpeningLayoutStyle {
	godot::real_t facade_corner_margin;
	godot::real_t door_window_clearance;
	int windows_per_wall;
	godot::real_t window_bay_side_margin;
	int entrance_flanking_window_count;
};

/// Captured layout rules and door and window styles for a facade.
struct FacadeOpeningsSnapshot {
	OpeningLayoutStyle layout_style;
	DoorStyleSnapshot door_style;
	WindowStyleSnapshot window_style;
};

/// Enable flags, center heights, and cross-section for horizontal facade rails.
struct FacadeTimberStyle {
	bool enabled;
	bool lower;
	/// Center heights above the floor. The upper rail accepts -1 for automatic
	/// placement.
	godot::real_t upper_height;
	godot::real_t lower_height;
	godot::real_t width;
	godot::real_t depth;
};

/// Captured wall thickness, timbers, corner posts, and openings.
struct FacadeStyleSnapshot {
	godot::real_t wall_height;
	godot::real_t wall_thickness;
	FacadeTimberStyle timbers;
	CornerPostStyle corner_posts;
	FacadeOpeningsSnapshot openings;
};

/// Captured roof overhangs and shell thickness.
struct RoofStyleSnapshot {
	godot::real_t pitch;
	godot::real_t eave_overhang;
	godot::real_t rake_overhang;
	godot::real_t roof_shell_thickness;
	bool rounded_roof_edges = false;
	bool automatic_roof_edge_radius = true;
	godot::real_t roof_edge_radius = godot::real_t{ 0.10 };
};

/// Captured foundation and floor slab thicknesses.
struct SlabStyle {
	godot::real_t foundation_height;
	godot::real_t floor_slab_thickness;
};

/// Selected component styles, including the authoritative wall height and
/// pitch.
struct BuildingStyleSnapshot {
	FacadeStyleSnapshot facade_style;
	RoofStyleSnapshot roof_style;
	SlabStyle slab_style;
};

} // namespace octopath_gond::building

#endif

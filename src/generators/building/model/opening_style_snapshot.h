#ifndef OCTOPATH_GOND_OPENING_STYLE_SNAPSHOT_H
#define OCTOPATH_GOND_OPENING_STYLE_SNAPSHOT_H

#include "geometry/uv_projection.h"

#include <godot_cpp/core/math_defs.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <optional>

namespace octopath_gond::building {

/// Selects painted or geometric construction for an opening.
enum class OpeningDrawMode {
	/// Painted panel.
	/// A complete texture contains the frame, lattice, glass and sill details.
	/// Suitable for small houses, secondary windows and distant views. Minimal
	/// geometry.
	Painted,
	/// Geometric frame.
	/// Frame members and selected lattice bars are actual 3D geometry with
	/// configurable texture mapping. The remaining space uses an inset texture.
	/// Suitable for prominent windows where shadows and depth are important.
	Framed
};

/// Selects recovery when an opening cannot be resolved or built.
enum class OpeningFailurePolicy {
	/// Omit the failed opening and keep the wall solid.
	SkipCutout,
	/// Retry eligible failures as a painted opening; otherwise keep the wall
	/// solid.
	UseFallback,
};

/// Authored cutout dimensions and fit constraints.
struct OpeningFitStyle {
	godot::real_t preferred_width;
	godot::real_t height;
	/// Cutout bottom relative to the facade base.
	godot::real_t bottom_elevation;
	godot::real_t min_wall_above;
};

/// Authored frame width, depth coordinates, and UV mapping mode.
struct OpeningFrameStyle {
	geometry::UVProjectionMode uv_mode;
	godot::real_t width;
	/// Depth coordinates relative to the facade's exterior plane.
	godot::real_t front_z;
	godot::real_t back_z;
};

/// Authored panel mode and inset, with frame settings retained for framed mode.
struct OpeningPanelStyle {
	OpeningDrawMode draw_mode;
	bool has_panel = true;
	/// A framed panel with no authored inset defaults to the frame midpoint.
	std::optional<godot::real_t> inset_z;
	OpeningFrameStyle frame_style;
};

/// Authored lattice bar counts, dimensions, and offset from the frame midpoint.
struct OpeningLatticeStyle {
	int vertical_bars;
	int horizontal_bars;
	godot::real_t bar_width;
	godot::real_t bar_depth;
	/// Forward from the frame midpoint.
	godot::real_t offset_z;
};

/// Dimensions and depth placement authored for a sill or door threshold.
struct OpeningBaseMemberStyle {
	/// Total additional width, split equally across both ends.
	godot::real_t width_allowance;
	godot::real_t height;
	godot::real_t depth;
	godot::real_t center_z;
};

/// Authored leaf fit, swing, and optional fixed bracket dimensions.
struct OpeningShutterStyle {
	godot::real_t opening_angle;
	godot::real_t depth;
	godot::real_t center_gap;
	godot::real_t wall_clearance;
	bool has_bracket;
	godot::Vector3 bracket_size;
};

/// Authored board dimensions, normalized fastening points, and overhangs.
struct OpeningBoardStyle {
	godot::real_t width;
	godot::real_t depth;
	/// Fastening points in the unit square, measured from the cutout's lower
	/// left.
	godot::Vector2 start;
	godot::Vector2 end;
	/// Additional length beyond each fastening point in world units.
	godot::real_t start_overhang;
	godot::real_t end_overhang;
};

/// Shared authored settings for fitting and building either opening.
struct OpeningStyleSnapshot {
	OpeningFitStyle fit_style;
	OpeningPanelStyle panel_style;
	bool is_boarded;
	OpeningBoardStyle board_style;
	OpeningFailurePolicy failure_policy;
};

/// Authored door fit and optional threshold.
struct DoorStyleSnapshot {
	OpeningStyleSnapshot opening;
	std::optional<OpeningBaseMemberStyle> threshold;
};

/// Authored window fit and the features available only to windows.
struct WindowStyleSnapshot {
	OpeningStyleSnapshot opening;
	godot::real_t min_width;
	std::optional<OpeningBaseMemberStyle> sill;
	OpeningLatticeStyle lattice;
	std::optional<OpeningShutterStyle> shutters;
};

} // namespace octopath_gond::building

#endif

#ifndef OCTOPATH_GOND_OPENING_TYPES_H
#define OCTOPATH_GOND_OPENING_TYPES_H

#include "generators/building/model/opening_style_snapshot.h"
#include "generators/building/model/opening_type.h"
#include "geometry/block_spec.h"

#include <godot_cpp/variant/rect2.hpp>
#include <optional>

namespace octopath_gond::building {

/// Selected frame style and optional base member and lattice before fitting.
struct OpeningFramePlan {
	OpeningFrameStyle style;
	bool has_panel = true;
	std::optional<OpeningBaseMemberStyle> base_member;
	std::optional<OpeningLatticeStyle> lattice;
};

/// Cutout and selected features before their geometry is resolved.
struct OpeningPlan {
	godot::Rect2 bounds;
	OpeningType type;
	OpeningFailurePolicy failure_policy;
	std::optional<godot::real_t> inset_z;
	std::optional<OpeningFramePlan> frame;
	std::optional<OpeningBoardStyle> boarding;
	std::optional<OpeningShutterStyle> shutters;
};

/// Frame style and optional fitted base-member block and lattice settings.
struct ResolvedOpeningFrame {
	OpeningFrameStyle style;
	bool has_panel = true;
	std::optional<geometry::BlockSpec> base_member;
	std::optional<OpeningLatticeStyle> lattice;
};

/// Opening and panel bounds and depth resolved in facade-local coordinates.
struct ResolvedOpening {
	godot::Rect2 outer_bounds;
	godot::Rect2 panel_bounds;
	godot::real_t panel_z;
	/// Maintain the opening type through framed and painted resolution.
	OpeningType type;

	std::optional<ResolvedOpeningFrame> frame;
	std::optional<OpeningBoardStyle> boarding;
	std::optional<OpeningShutterStyle> shutters;

	/// Boards and shutters share a mounting plane. Use the frame front for a
	/// framed opening and the resolved panel depth for a painted opening,
	/// including painted fallback.
	[[nodiscard]] godot::real_t mounting_z() const;
};

} // namespace octopath_gond::building

#endif

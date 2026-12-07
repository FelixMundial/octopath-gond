#ifndef OCTOPATH_GOND_WALL_PLANNER_H
#define OCTOPATH_GOND_WALL_PLANNER_H

#include "diagnostics/diagnostic.h"

#include <godot_cpp/variant/rect2.hpp>
#include <span>
#include <vector>

namespace octopath_gond::building {

/// Solid facade-local region and its diagnostic context.
struct WallSection {
	godot::Rect2 bounds;
	const char *context;
};

/// Supply cutouts left to right, with non-overlapping horizontal spans.
/// Cutouts may touch each other or a boundary. At least one usable solid
/// section must remain, independently of the exterior corner finishes.
[[nodiscard]] diagnostics::Result<std::vector<WallSection>> plan_wall_sections(
		const godot::Rect2 &wall, std::span<const godot::Rect2> cutouts);

} // namespace octopath_gond::building

#endif

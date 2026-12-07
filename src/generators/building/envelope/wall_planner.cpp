#include "wall_planner.h"

#include "geometry/predicates.h"

using namespace godot;
using namespace octopath_gond::diagnostics;
using namespace octopath_gond::geometry;

namespace octopath_gond::building {

Result<std::vector<WallSection>> plan_wall_sections(
		const Rect2 &wall, std::span<const Rect2> cutouts) {
	if (!has_usable_area(wall)) {
		return std::unexpected(
				invalid_layout("Wall bounds", "must have usable dimensions"));
	}
	std::vector<WallSection> sections;
	const auto append_section = [&sections](const Rect2 &bounds,
										const char *context) {
		if (has_usable_area(bounds)) {
			sections.push_back({ bounds, context });
		}
	};
	const Vector2 start = wall.position;
	const Vector2 end = wall.get_end();
	real_t cursor = start.x;
	for (const Rect2 &cutout : cutouts) {
		if (!has_usable_area(cutout) || !wall.encloses(cutout) ||
				cutout.position.x < cursor) {
			return std::unexpected(invalid_layout("Cutout bounds",
					"are unusable, outside the wall, or overlap a preceding "
					"cutout"));
		}
		const Vector2 lower = cutout.position;
		const Vector2 upper = cutout.get_end();
		append_section(
				Rect2(cursor, start.y, lower.x - cursor, wall.size.y), "pier");
		append_section(
				Rect2(lower.x, start.y, cutout.size.x, lower.y - start.y),
				"sill");
		append_section(Rect2(lower.x, upper.y, cutout.size.x, end.y - upper.y),
				"lintel");
		cursor = upper.x;
	}
	append_section(Rect2(cursor, start.y, end.x - cursor, wall.size.y),
			"final wall section");
	if (sections.empty()) {
		return std::unexpected(invalid_layout("Wall sections",
				"accepted openings leave no usable wall area"));
	}
	return sections;
}

} // namespace octopath_gond::building

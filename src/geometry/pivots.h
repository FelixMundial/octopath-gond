#ifndef OCTOPATH_GOND_PIVOTS_H
#define OCTOPATH_GOND_PIVOTS_H

#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace octopath_gond::geometry {

/// Place the pivot at the center of the minimum-Y edge on a constant-Z plane.
[[nodiscard]] inline godot::Vector3 base_center_on_xy_plane(
		const godot::Rect2 &bounds, godot::real_t plane_z) {
	return { bounds.get_center().x, bounds.position.y, plane_z };
}

} // namespace octopath_gond::geometry

#endif

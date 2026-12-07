#ifndef OCTOPATH_GOND_GEOMETRY_PREDICATES_H
#define OCTOPATH_GOND_GEOMETRY_PREDICATES_H

#include <cmath>
#include <godot_cpp/core/math_defs.hpp>
#include <godot_cpp/variant/aabb.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/vector2.hpp>

namespace octopath_gond::geometry {

/// Minimum model-space extent in Godot units, independent of real_t precision.
inline constexpr godot::real_t MIN_GEOMETRY_EXTENT = godot::real_t{ 0.0001 };

/// The edges of the unit square are included.
[[nodiscard]] inline bool is_in_unit_square(const godot::Vector2 &point) {
	return point.x >= 0 && point.x <= 1 && point.y >= 0 && point.y <= 1;
}

/// Require a finite length strictly greater than the minimum model-space
/// extent.
[[nodiscard]] inline bool is_usable_length(godot::real_t length) {
	return std::isfinite(length) && length > MIN_GEOMETRY_EXTENT;
}

/// Require finite endpoints and usable extents on both axes.
[[nodiscard]] inline bool has_usable_area(const godot::Rect2 &bounds) {
	return is_usable_length(bounds.size.x) && is_usable_length(bounds.size.y) &&
			bounds.position.is_finite() && bounds.get_end().is_finite();
}

/// Require finite endpoints and usable extents on all three axes.
[[nodiscard]] inline bool has_usable_volume(const godot::AABB &bounds) {
	return is_usable_length(bounds.size.x) && is_usable_length(bounds.size.y) &&
			is_usable_length(bounds.size.z) && bounds.position.is_finite() &&
			bounds.get_end().is_finite();
}

} // namespace octopath_gond::geometry

#endif

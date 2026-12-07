#include "uv_projection.h"

#include "diagnostics/diagnostic.h"
#include "predicates.h"

#include <cmath>
#include <godot_cpp/core/math.hpp>
#include <limits>

using namespace godot;
using namespace octopath_gond::diagnostics;

namespace octopath_gond::geometry {

namespace {

/// Minimum divisor for repeating UVs. Tile size controls sampling frequency.
constexpr real_t MIN_UV_TILE_SIZE = std::numeric_limits<real_t>::epsilon();

} // namespace

UVProjection::UVProjection(const Vector3 &origin,
		const Vector3 &u_axis,
		const Vector3 &v_axis,
		const Vector2 &units_per_uv) :
		origin(origin),
		u_axis(u_axis),
		v_axis(v_axis),
		units_per_uv(units_per_uv) {
}

Vector2 UVProjection::project(const Vector3 &position) const {
	const Vector3 offset = position - origin;
	return { offset.dot(u_axis) / units_per_uv.x,
		offset.dot(v_axis) / units_per_uv.y };
}

Result<UVProjection> UVProjection::repeating(const Vector3 &origin,
		const Vector3 &unit_u_axis,
		const Vector3 &unit_v_axis,
		real_t tile_size) {
	return repeating(
			origin, unit_u_axis, unit_v_axis, Vector2(tile_size, tile_size));
}

Result<UVProjection> UVProjection::repeating(const Vector3 &origin,
		const Vector3 &unit_u_axis,
		const Vector3 &unit_v_axis,
		const Vector2 &tile_size) {
	if (!origin.is_finite()) {
		return std::unexpected(
				invalid_geometry("UV projection origin", "must be finite"));
	}
	if (!tile_size.is_finite() || tile_size.x <= MIN_UV_TILE_SIZE ||
			tile_size.y <= MIN_UV_TILE_SIZE) {
		return std::unexpected(invalid_geometry(
				"UV tile size", "must be a usable positive length"));
	}
	if (!unit_u_axis.is_finite() || !unit_v_axis.is_finite() ||
			!Math::is_equal_approx(unit_u_axis.length_squared(), real_t{ 1 }) ||
			!Math::is_equal_approx(unit_v_axis.length_squared(), real_t{ 1 }) ||
			!Math::is_zero_approx(unit_u_axis.dot(unit_v_axis))) {
		return std::unexpected(invalid_geometry("UV projection axes",
				"must be finite, unit length, and perpendicular"));
	}

	return UVProjection(origin, unit_u_axis, unit_v_axis, tile_size);
}

Result<UVProjection> UVProjection::normalized_xy(
		const Rect2 &bounds, Side side) {
	if (!has_usable_area(bounds)) {
		return std::unexpected(invalid_geometry("UV rectangle",
				"must have finite endpoints and usable positive extents"));
	}

	const Vector2 lower = bounds.position;
	const Vector2 upper = bounds.get_end();
	// Use the span between the represented endpoints, which can collapse at
	// large coordinates even when the stored rectangle size is positive.
	const Vector2 span = upper - lower;
	if (!is_usable_length(span.x) || !is_usable_length(span.y)) {
		return std::unexpected(invalid_geometry(
				"UV rectangle", "must span a usable distance on both axes"));
	}

	const bool is_back = side == Side::Back;
	return UVProjection(Vector3(is_back ? upper.x : lower.x, upper.y, 0),
			Vector3(is_back ? real_t{ -1 } : real_t{ 1 }, 0, 0),
			Vector3(0, -1, 0),
			span);
}

} // namespace octopath_gond::geometry

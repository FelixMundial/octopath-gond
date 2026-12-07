#include "cylinder_builder.h"

#include "mesh_builder.h"
#include "predicates.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <godot_cpp/core/math.hpp>

using namespace godot;
using namespace octopath_gond::diagnostics;

namespace octopath_gond::geometry {

namespace {

constexpr int CYLINDER_SIDES = 24;
static_assert(CYLINDER_SIDES % 4 == 0);

/// The wall masks and the post mesh sample the same regular polygon.
Vector2 footprint_point(real_t radius, int index) {
	const real_t angle = static_cast<real_t>(Math::TAU) * index /
			CYLINDER_SIDES;
	return Vector2(radius * Math::cos(angle), radius * Math::sin(angle));
}

} // namespace

Result<void> add_cylinder(SurfaceTool &st,
		const Vector3 &bottom_center,
		real_t radius,
		real_t height) {
	// Match the authored diameter limit, including sub-minimum half extents.
	if (!bottom_center.is_finite() || !is_usable_length(2 * radius) ||
			!is_usable_length(height)) {
		return std::unexpected(invalid_geometry("Cylinder",
				"requires a finite center and usable diameter and height"));
	}
	std::array<Vector3, CYLINDER_SIDES> bottom;
	std::array<Vector3, CYLINDER_SIDES> top;
	const Vector3 rise(0, height, 0);
	for (int i = 0; i < CYLINDER_SIDES; ++i) {
		const Vector2 point = footprint_point(radius, i);
		bottom[i] = bottom_center + Vector3(point.x, 0, point.y);
		top[i] = bottom[i] + rise;
	}

	real_t perimeter = 0;
	for (int i = 0; i < CYLINDER_SIDES; ++i) {
		const int next = (i + 1) % CYLINDER_SIDES;
		const Vector3 edge = bottom[next] - bottom[i];
		const std::array face{ bottom[next], bottom[i], top[i], top[next] };
		const auto face_added = add_tiled_face(st,
				face,
				{ .u_axis = edge,
						.v_axis = Vector3(0, -1, 0),
						.origin = top[i] - edge.normalized() * perimeter });
		if (!face_added) {
			return face_added;
		}
		perimeter += edge.length();
	}

	if (const auto face_added = add_tiled_face(st, bottom); !face_added) {
		return face_added;
	}
	std::ranges::reverse(top);
	return add_tiled_face(st, top);
}

real_t cylinder_chord_half_width(real_t radius, real_t normal_offset) {
	const real_t offset = std::abs(normal_offset);
	if (!is_usable_length(2 * radius) || !std::isfinite(offset) ||
			offset >= radius) {
		return 0;
	}
	Vector2 previous(radius, 0);
	for (int i = 1; i <= CYLINDER_SIDES / 4; ++i) {
		const Vector2 next = i == CYLINDER_SIDES / 4
				? Vector2(0, radius)
				: footprint_point(radius, i);
		if (offset <= next.y) {
			const real_t t = (offset - previous.y) / (next.y - previous.y);
			return Math::lerp(previous.x, next.x, t);
		}
		previous = next;
	}
	return 0;
}

} // namespace octopath_gond::geometry

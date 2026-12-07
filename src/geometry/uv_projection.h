#ifndef OCTOPATH_GOND_UV_PROJECTION_H
#define OCTOPATH_GOND_UV_PROJECTION_H

#include "diagnostics/diagnostic.h"

#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace octopath_gond::geometry {

/// Default world-space length of one texture repeat.
inline constexpr godot::real_t DEFAULT_TILE_SIZE{ 1 };

/// Selects how a builder maps artwork onto a surface.
enum class UVProjectionMode {
	/// Repeat artwork at the builder's chosen world-space tile size.
	Repeating,
	/// Fit artwork to the builder's selected bounds.
	Normalized
};

/// Planar projection with a finite origin, orthonormal axes, and usable scales.
class UVProjection {
public:
	/// Selects the viewing direction for normalized XY mapping.
	enum class Side {
		/// View the rectangle from +Z.
		Front,
		/// View the rectangle from -Z, reversing the horizontal UV direction.
		Back
	};

	/// Projects a position using the configured origin, axes, and scales.
	[[nodiscard]] godot::Vector2 project(const godot::Vector3 &position) const;

	/// Repeating planar mapping from unit, perpendicular axes and a usable tile
	/// size.
	[[nodiscard]] static diagnostics::Result<UVProjection> repeating(
			const godot::Vector3 &origin,
			const godot::Vector3 &unit_u_axis,
			const godot::Vector3 &unit_v_axis,
			godot::real_t tile_size);

	/// Repeats at independent world-space lengths along U and V.
	[[nodiscard]] static diagnostics::Result<UVProjection> repeating(
			const godot::Vector3 &origin,
			const godot::Vector3 &unit_u_axis,
			const godot::Vector3 &unit_v_axis,
			const godot::Vector2 &tile_size);

	/// Maps a usable XY rectangle to 0–1 UVs as viewed from the selected side.
	[[nodiscard]] static diagnostics::Result<UVProjection> normalized_xy(
			const godot::Rect2 &bounds, Side side = Side::Front);
private:
	UVProjection(const godot::Vector3 &origin,
			const godot::Vector3 &u_axis,
			const godot::Vector3 &v_axis,
			const godot::Vector2 &units_per_uv);

	godot::Vector3 origin;
	godot::Vector3 u_axis;
	godot::Vector3 v_axis;
	godot::Vector2 units_per_uv;
};

} // namespace octopath_gond::geometry

#endif

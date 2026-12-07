#ifndef OCTOPATH_GOND_CYLINDER_BUILDER_H
#define OCTOPATH_GOND_CYLINDER_BUILDER_H

#include "diagnostics/diagnostic.h"

#include <godot_cpp/classes/surface_tool.hpp>

namespace octopath_gond::geometry {

/// Emits a capped upright cylinder from its bottom center, with world-scale
/// UV repeats around the sides. The diameter and height must be usable.
/// Input errors leave the tool untouched. A later face failure may leave
/// partial geometry, so callers must discard the surface on failure.
[[nodiscard]] diagnostics::Result<void> add_cylinder(godot::SurfaceTool &st,
		const godot::Vector3 &bottom_center,
		godot::real_t radius,
		godot::real_t height);

/// Returns half the chord across the same faceted footprint, measured at an
/// axis-aligned offset from its center. A tangent or miss gives zero.
[[nodiscard]] godot::real_t cylinder_chord_half_width(
		godot::real_t radius, godot::real_t normal_offset);

} // namespace octopath_gond::geometry

#endif

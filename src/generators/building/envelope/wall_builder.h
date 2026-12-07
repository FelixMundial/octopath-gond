#ifndef OCTOPATH_GOND_WALL_BUILDER_H
#define OCTOPATH_GOND_WALL_BUILDER_H

#include "diagnostics/diagnostic.h"
#include "generators/building/model/facade_layout.h"
#include "materials/building_materials.h"

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <span>

namespace octopath_gond::building {

/// Builds the solid wall around ordered, non-overlapping cutouts in
/// facade-local coordinates. Corner masks clip the exterior finishes and
/// preserve their UVs.
[[nodiscard]] diagnostics::Result<godot::Ref<godot::ArrayMesh>> build_wall_mesh(
		const WallSpec &spec,
		std::span<const godot::Rect2> opening_bounds,
		const godot::Ref<godot::Material> &material,
		const godot::Ref<godot::Material> &bottom_material,
		const materials::BottomWallMapping &bottom_wall,
		std::span<const godot::Rect2> corner_masks);

} // namespace octopath_gond::building

#endif

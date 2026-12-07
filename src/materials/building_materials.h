#ifndef OCTOPATH_GOND_BUILDING_MATERIALS_H
#define OCTOPATH_GOND_BUILDING_MATERIALS_H

#include "surface_role.h"

#include <array>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/variant/vector2.hpp>

namespace octopath_gond::materials {

using SurfaceMaterials =
		std::array<godot::Ref<godot::StandardMaterial3D>, SURFACE_ROLE_COUNT>;

/// Visible vertical UV range and aspect of the bottom-wall artwork.
/// An empty range disables the lower course.
struct BottomWallMapping {
	godot::Vector2 visible_rows;
	godot::real_t height_per_width = 0;
};

/// Indexed finishes plus the measurements and derived hardware finishes used
/// by builders. A zero eave strip ratio disables the strip.
struct BuildingMaterials {
	SurfaceMaterials surface_materials;
	BottomWallMapping bottom_wall;
	godot::real_t eave_strip_height_per_width = 0;
	godot::Ref<godot::StandardMaterial3D> left_shutter_bracket;
	godot::Ref<godot::StandardMaterial3D> right_shutter_bracket;

	/// Returns the material for a valid, non-Count surface role.
	[[nodiscard]] const godot::Ref<godot::StandardMaterial3D> &operator[](
			SurfaceRole role) const {
		return surface_materials[static_cast<std::size_t>(role)];
	}
};

} // namespace octopath_gond::materials

#endif

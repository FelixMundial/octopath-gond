#ifndef OCTOPATH_GOND_SURFACE_FINISH_SNAPSHOT_H
#define OCTOPATH_GOND_SURFACE_FINISH_SNAPSHOT_H

#include "surface_role.h"

#include <array>
#include <cstdint>
#include <godot_cpp/classes/base_material3d.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/rect2i.hpp>

namespace octopath_gond::materials {

/// Captured atlas and material settings for one surface finish.
struct SurfaceFinishSnapshot {
	godot::Ref<godot::Texture2D> atlas_texture;
	/// Only an assigned atlas with no texture needs a separate identity.
	std::uint64_t missing_texture_source_id = 0;
	godot::Vector2i grid_size{ 4, 4 };
	godot::Rect2i region;
	int cell;
	godot::Color fallback_color;
	bool repeat;
	godot::BaseMaterial3D::TextureFilter texture_filter;
	godot::real_t roughness;

	/// Compares all captured finish values for material-cache reuse.
	bool operator==(const SurfaceFinishSnapshot &) const = default;
};

/// Retains the authored palette property for each assigned finish. Inherited
/// and default entries have no property and produce no duplicate diagnostics.
struct BuildingPaletteSnapshot {
	std::array<SurfaceFinishSnapshot, SURFACE_ROLE_COUNT> finishes;
	std::array<const char *, SURFACE_ROLE_COUNT> properties{};
};

} // namespace octopath_gond::materials

#endif

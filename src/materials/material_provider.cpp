#include "material_provider.h"

#include "diagnostics/diagnostic.h"

#include <cstddef>
#include <godot_cpp/classes/base_material3d.hpp>
#include <godot_cpp/classes/image.hpp>

using namespace godot;
using namespace octopath_gond::diagnostics;

namespace octopath_gond::materials {

namespace {

/// Creates a material from an extracted texture or the finish fallback color.
Ref<StandardMaterial3D> create_material(const Ref<ImageTexture> &texture,
		const SurfaceFinishSnapshot &finish_snapshot) {
	Ref<StandardMaterial3D> material;
	material.instantiate();
	material->set_roughness(finish_snapshot.roughness);

	if (texture.is_null()) {
		material->set_albedo(finish_snapshot.fallback_color);
		return material;
	}

	material->set_albedo(Color(1, 1, 1));
	material->set_texture(BaseMaterial3D::TEXTURE_ALBEDO, texture);
	material->set_texture_filter(finish_snapshot.texture_filter);
	material->set_flag(
			BaseMaterial3D::FLAG_USE_TEXTURE_REPEAT, finish_snapshot.repeat);
	return material;
}

/// Reads the alpha bounds of the extracted tile, including explicit crops.
BottomWallMapping resolve_bottom_wall_mapping(
		const Ref<ImageTexture> &texture) {
	if (texture.is_null()) {
		return {};
	}
	const Ref<Image> image = texture->get_image();
	if (image.is_null() || image->is_empty() || image->is_compressed()) {
		return {};
	}

	const auto width = static_cast<real_t>(image->get_width());
	const auto height = static_cast<real_t>(image->get_height());
	const Rect2i used = image->get_used_rect();
	return {
		.visible_rows = Vector2(used.position.y, used.get_end().y) / height,
		.height_per_width = height / width,
	};
}

/// Brackets are untextured and match the top-left pixel of their own leaf.
Ref<StandardMaterial3D> create_shutter_bracket_material(
		const Ref<ImageTexture> &texture, Color fallback) {
	Ref<StandardMaterial3D> material;
	material.instantiate();
	if (texture.is_valid()) {
		const Ref<Image> image = texture->get_image();
		if (image.is_valid() && !image->is_empty() && !image->is_compressed()) {
			fallback = image->get_pixel(0, 0);
		}
	}
	material->set_albedo(fallback);
	return material;
}

/// Replace derived values together with their finish, including on fallback.
void prepare_finish(BuildingMaterials &materials,
		SurfaceRole role,
		const SurfaceFinishSnapshot &finish,
		const Ref<ImageTexture> &texture) {
	materials.surface_materials[static_cast<std::size_t>(role)] =
			create_material(texture, finish);
	switch (role) {
		case SurfaceRole::BottomWall:
			materials.bottom_wall = resolve_bottom_wall_mapping(texture);
			break;
		case SurfaceRole::RoofEaveStrip:
			materials.eave_strip_height_per_width = texture.is_valid()
					? static_cast<real_t>(texture->get_height()) /
							texture->get_width()
					: real_t{ 0 };
			break;
		case SurfaceRole::ShutterFace:
			materials.left_shutter_bracket = create_shutter_bracket_material(
					texture, finish.fallback_color);
			break;
		case SurfaceRole::ShutterRightFace:
			materials.right_shutter_bracket = create_shutter_bracket_material(
					texture, finish.fallback_color);
			break;
		default:
			break;
	}
}

/// Texture failures span grids. Grid failures only affect matching layouts.
/// An atlas without a texture is identified by its source Resource.
bool shares_atlas_failure(const SurfaceFinishSnapshot &a,
		const SurfaceFinishSnapshot &b,
		const Failure &failure) {
	if (a.atlas_texture != b.atlas_texture) {
		return false;
	}
	if (a.atlas_texture.is_null()) {
		return a.missing_texture_source_id == b.missing_texture_source_id;
	}
	return failure.property == "atlas_source.texture" ||
			a.grid_size == b.grid_size;
}

/// Reports an atlas fallback and groups related assignments when appropriate.
void report_fallback(const BuildingPaletteSnapshot &palette,
		std::size_t index,
		const Failure &failure,
		GenerationDiagnostics &diagnostics) {
	if (!palette.properties[index]) {
		return;
	}
	const auto property_path = [&palette](std::size_t i) {
		return String("style.palette.") + palette.properties[i];
	};
	auto warning = failure.in_resource(property_path(index));
	if (failure.code == DiagnosticCode::InvalidAtlas) {
		for (std::size_t i = 0; i < palette.finishes.size(); ++i) {
			if (i == index || !palette.properties[i] ||
					!shares_atlas_failure(palette.finishes[index],
							palette.finishes[i],
							failure)) {
				continue;
			}
			if (i < index) {
				return;
			}
			warning.related_properties.append(
					property_path(i) + "." + failure.property);
		}
	}
	diagnostics.warn(warning,
			warning.related_properties.is_empty()
					? "Used the fallback color."
					: "Used each finish's fallback color.");
}

} // namespace

BuildingMaterials MaterialProvider::resolve_materials(
		const BuildingPaletteSnapshot &palette,
		GenerationDiagnostics &diagnostics) {
	for (std::size_t i = 0; i < palette.finishes.size(); ++i) {
		const auto &finish = palette.finishes[i];
		const auto resolved = atlas_cache_.resolve_texture(finish);
		if (!resolved) {
			report_fallback(palette, i, resolved.error(), diagnostics);
		}
		const auto texture = resolved.value_or(Ref<ImageTexture>{});
		auto &cached = finishes_[i];
		if (!cached || cached->snapshot != finish ||
				cached->texture != texture) {
			prepare_finish(
					materials_, static_cast<SurfaceRole>(i), finish, texture);
			cached = CachedFinish{ finish, texture };
		}
	}
	atlas_cache_.finish_generation();
	return materials_;
}

void MaterialProvider::clear() {
	finishes_ = {};
	materials_ = {};
	atlas_cache_.clear();
}

} // namespace octopath_gond::materials

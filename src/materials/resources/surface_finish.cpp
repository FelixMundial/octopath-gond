#include "surface_finish.h"

#include "diagnostics/diagnostic_format.h"
#include "validation/field_validator.h"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;
using namespace octopath_gond::validation;
using namespace octopath_gond::diagnostics;

namespace octopath_gond::materials {

template <typename T> void SurfaceFinish::set_value(T &field, const T &value) {
	if (field != value) {
		field = value;
		emit_changed();
	}
}

SurfaceFinishSnapshot SurfaceFinish::default_snapshot() {
	return {
		.atlas_texture = {},
		.cell = 0,
		.fallback_color = Color(1, 1, 1),
		.repeat = true,
		.texture_filter = BaseMaterial3D::TEXTURE_FILTER_NEAREST_WITH_MIPMAPS,
		.roughness = real_t{ 0.95 },
	};
}

void SurfaceFinish::_bind_methods() {
#define BIND_FINISH_PROPERTY(name, ...)                                        \
	ClassDB::bind_method(                                                      \
			D_METHOD("set_" #name, "value"), &SurfaceFinish::set_##name);      \
	ClassDB::bind_method(D_METHOD("get_" #name), &SurfaceFinish::get_##name);  \
	ADD_PROPERTY(PropertyInfo(__VA_ARGS__), "set_" #name, "get_" #name)

	BIND_FINISH_PROPERTY(atlas_source,
			Variant::OBJECT,
			"atlas_source",
			PROPERTY_HINT_RESOURCE_TYPE,
			"TextureAtlas");
	BIND_FINISH_PROPERTY(cell, Variant::INT, "cell");
	BIND_FINISH_PROPERTY(region, Variant::RECT2I, "region");
	BIND_FINISH_PROPERTY(fallback_color, Variant::COLOR, "fallback_color");
	BIND_FINISH_PROPERTY(repeat, Variant::BOOL, "repeat");
	BIND_FINISH_PROPERTY(texture_filter,
			Variant::INT,
			"texture_filter",
			PROPERTY_HINT_ENUM,
			"Nearest,Linear,Nearest with mipmaps,Linear with mipmaps,"
			"Nearest with anisotropic mipmaps,Linear with anisotropic mipmaps");
	BIND_FINISH_PROPERTY(roughness,
			Variant::FLOAT,
			"roughness",
			PROPERTY_HINT_RANGE,
			"0,1,0.01");

#undef BIND_FINISH_PROPERTY
}

void SurfaceFinish::set_atlas_source(const Ref<TextureAtlas> &value) {
	set_value(atlas_source, value);
}

Ref<TextureAtlas> SurfaceFinish::get_atlas_source() const {
	return atlas_source;
}

void SurfaceFinish::set_region(const Rect2i &value) {
	set_value(finish_snapshot_.region, value);
}

Rect2i SurfaceFinish::get_region() const {
	return finish_snapshot_.region;
}

void SurfaceFinish::set_cell(int value) {
	set_value(finish_snapshot_.cell, value);
}

int SurfaceFinish::get_cell() const {
	return finish_snapshot_.cell;
}

void SurfaceFinish::set_fallback_color(const Color &value) {
	set_value(finish_snapshot_.fallback_color, value);
}

Color SurfaceFinish::get_fallback_color() const {
	return finish_snapshot_.fallback_color;
}

void SurfaceFinish::set_repeat(bool value) {
	set_value(finish_snapshot_.repeat, value);
}

bool SurfaceFinish::get_repeat() const {
	return finish_snapshot_.repeat;
}

void SurfaceFinish::set_texture_filter(int value) {
	if (value < 0 || value >= BaseMaterial3D::TEXTURE_FILTER_MAX) {
		UtilityFunctions::push_error(
				format_diagnostic(invalid_range("SurfaceFinish.texture_filter",
						value,
						0,
						BaseMaterial3D::TEXTURE_FILTER_MAX - 1)));
		return;
	}
	set_value(finish_snapshot_.texture_filter,
			static_cast<BaseMaterial3D::TextureFilter>(value));
}

int SurfaceFinish::get_texture_filter() const {
	return finish_snapshot_.texture_filter;
}

void SurfaceFinish::set_roughness(real_t value) {
	if (const auto valid = validate_range(
				"SurfaceFinish.roughness", value, real_t{ 0 }, real_t{ 1 });
			!valid) {
		UtilityFunctions::push_error(format_diagnostic(valid.error()));
		return;
	}
	set_value(finish_snapshot_.roughness, value);
}

real_t SurfaceFinish::get_roughness() const {
	return finish_snapshot_.roughness;
}

SurfaceFinishSnapshot SurfaceFinish::to_snapshot() const {
	auto snapshot = finish_snapshot_;
	if (atlas_source.is_valid()) {
		snapshot.atlas_texture = atlas_source->get_texture();
		if (snapshot.atlas_texture.is_null()) {
			snapshot.missing_texture_source_id =
					atlas_source->get_instance_id();
		}
		snapshot.grid_size = atlas_source->get_grid_size();
	}
	return snapshot;
}

} // namespace octopath_gond::materials

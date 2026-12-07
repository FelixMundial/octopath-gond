#include "texture_atlas.h"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

namespace octopath_gond::materials {

void TextureAtlas::_bind_methods() {
	ClassDB::bind_method(
			D_METHOD("set_texture", "value"), &TextureAtlas::set_texture);
	ClassDB::bind_method(D_METHOD("get_texture"), &TextureAtlas::get_texture);
	ClassDB::bind_method(
			D_METHOD("set_grid_size", "value"), &TextureAtlas::set_grid_size);
	ClassDB::bind_method(
			D_METHOD("get_grid_size"), &TextureAtlas::get_grid_size);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT,
						 "texture",
						 PROPERTY_HINT_RESOURCE_TYPE,
						 "Texture2D"),
			"set_texture",
			"get_texture");
	ADD_PROPERTY(PropertyInfo(Variant::VECTOR2I, "grid_size"),
			"set_grid_size",
			"get_grid_size");
}

void TextureAtlas::set_texture(const Ref<Texture2D> &value) {
	if (texture != value) {
		texture = value;
		emit_changed();
	}
}

Ref<Texture2D> TextureAtlas::get_texture() const {
	return texture;
}

void TextureAtlas::set_grid_size(Vector2i value) {
	if (grid_size != value) {
		grid_size = value;
		emit_changed();
	}
}

Vector2i TextureAtlas::get_grid_size() const {
	return grid_size;
}

} // namespace octopath_gond::materials

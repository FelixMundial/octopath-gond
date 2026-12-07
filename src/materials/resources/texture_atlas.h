#ifndef OCTOPATH_GOND_TEXTURE_ATLAS_H
#define OCTOPATH_GOND_TEXTURE_ATLAS_H

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/variant/vector2i.hpp>

namespace octopath_gond::materials {

/// Shared image and row-major grid used by atlas finishes.
class TextureAtlas : public godot::Resource {
	GDCLASS(TextureAtlas, godot::Resource)

	godot::Ref<godot::Texture2D> texture;
	godot::Vector2i grid_size{ 4, 4 };

protected:
	/// Registers this class's Godot properties and accessors.
	static void _bind_methods();

public:
	/// Sets the source texture used by finishes sharing this atlas.
	void set_texture(const godot::Ref<godot::Texture2D> &value);
	/// Returns the source texture.
	godot::Ref<godot::Texture2D> get_texture() const;
	/// Sets the column and row counts; extraction validates the grid and image.
	void set_grid_size(godot::Vector2i value);
	/// Returns the column and row counts.
	godot::Vector2i get_grid_size() const;
};

} // namespace octopath_gond::materials

#endif

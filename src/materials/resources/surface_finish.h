#ifndef OCTOPATH_GOND_SURFACE_FINISH_H
#define OCTOPATH_GOND_SURFACE_FINISH_H

#include "materials/surface_finish_snapshot.h"
#include "texture_atlas.h"

#include <godot_cpp/classes/resource.hpp>

namespace octopath_gond::materials {

/// Reusable atlas selection and material settings for a surface finish.
class SurfaceFinish : public godot::Resource {
	GDCLASS(SurfaceFinish, godot::Resource)

private:
	SurfaceFinishSnapshot finish_snapshot_ = default_snapshot();
	godot::Ref<TextureAtlas> atlas_source;

	/// Updates a stored value and emits changed only when it differs.
	template <typename T> void set_value(T &field, const T &value);

protected:
	/// Registers this class's bindings with Godot.
	static void _bind_methods();

public:
	/// Sets the shared image and grid used when extracting this finish.
	/// An unassigned source uses the fallback color silently. An assigned
	/// source with no readable texture also reports a generation warning.
	void set_atlas_source(const godot::Ref<TextureAtlas> &value);
	/// Returns the shared atlas source, if assigned.
	godot::Ref<TextureAtlas> get_atlas_source() const;
	/// Sets a cell-local pixel region; a default Rect2i selects the whole cell.
	void set_region(const godot::Rect2i &value);
	/// Returns the cell-local region, or a default Rect2i for the whole cell.
	godot::Rect2i get_region() const;
	/// Sets the zero-based atlas index, validated against the grid at
	/// extraction.
	void set_cell(int value);
	/// Returns the zero-based atlas cell index.
	[[nodiscard]] int get_cell() const;
	/// Sets the fallback color used when no atlas tile is available.
	void set_fallback_color(const godot::Color &value);
	/// Returns the fallback color used when no atlas tile is available.
	[[nodiscard]] godot::Color get_fallback_color() const;
	/// Sets whether texture sampling repeats.
	void set_repeat(bool value);
	/// Returns whether texture sampling repeats.
	[[nodiscard]] bool get_repeat() const;
	/// Sets the Godot BaseMaterial3D texture filter value. Values outside the
	/// supported filter enum are rejected.
	void set_texture_filter(int value);
	/// Returns the Godot BaseMaterial3D texture filter value.
	[[nodiscard]] int get_texture_filter() const;
	/// Sets the material roughness. Non-finite values or values outside 0–1 are
	/// rejected.
	void set_roughness(godot::real_t value);
	/// Returns the material roughness.
	[[nodiscard]] godot::real_t get_roughness() const;

	/// Captures the current finish settings for material resolution.
	[[nodiscard]] SurfaceFinishSnapshot to_snapshot() const;
	/// Returns the default untextured finish settings.
	[[nodiscard]] static SurfaceFinishSnapshot default_snapshot();
};

} // namespace octopath_gond::materials

#endif

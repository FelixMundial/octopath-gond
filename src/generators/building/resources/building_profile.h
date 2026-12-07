#ifndef OCTOPATH_GOND_BUILDING_PROFILE_H
#define OCTOPATH_GOND_BUILDING_PROFILE_H

#include "building_style.h"

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/vector2.hpp>

namespace octopath_gond::building {

/// A building recipe containing a footprint and a shared style.
class BuildingProfile : public godot::Resource {
	GDCLASS(BuildingProfile, godot::Resource)

private:
	godot::Vector2 footprint_size;
	godot::Ref<BuildingStyle> style;

	/// Width and depth of a building footprint.
	struct BuildingFootprint {
		godot::real_t width;
		godot::real_t depth;
	};

	// todo StoreyProfile

protected:
	/// Registers this class's bindings with Godot.
	static void _bind_methods();

public:
	/// Initializes the recipe with its default footprint.
	BuildingProfile();

	/// Returns width, depth, wall_height, and roof_pitch limits as Vector2
	/// (minimum, maximum) pairs. Roof pitch is measured in degrees.
	[[nodiscard]] static godot::Dictionary get_generation_limits();

	/// Sets the footprint width and depth (x is width and y is depth).
	void set_footprint_size(const godot::Vector2 &value);
	/// Returns the footprint width and depth (x is width and y is depth).
	[[nodiscard]] godot::Vector2 get_footprint_size() const;

	/// Sets the building style resource.
	void set_style(const godot::Ref<BuildingStyle> &value);
	/// Returns the building style resource.
	[[nodiscard]] godot::Ref<BuildingStyle> get_style() const;
};

} // namespace octopath_gond::building

#endif

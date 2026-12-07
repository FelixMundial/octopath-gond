#ifndef OCTOPATH_GOND_FLOOR_STYLE_H
#define OCTOPATH_GOND_FLOOR_STYLE_H

#include <godot_cpp/classes/resource.hpp>

namespace octopath_gond::building {

/// Reusable floor slab geometry settings.
class FloorStyle : public godot::Resource {
	GDCLASS(FloorStyle, godot::Resource)

public:
	static constexpr godot::real_t DEFAULT_THICKNESS = godot::real_t{ 0.05 };

	/// Sets the thickness.
	/// Vertical size of the floor slab in metres.
	void set_thickness(godot::real_t value);
	/// Returns the thickness.
	[[nodiscard]] godot::real_t get_thickness() const;

protected:
	/// Registers the Resource's properties and accessors with Godot.
	static void _bind_methods();

private:
	godot::real_t thickness = DEFAULT_THICKNESS;
};

} // namespace octopath_gond::building

#endif

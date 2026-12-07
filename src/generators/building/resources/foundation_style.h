#ifndef OCTOPATH_GOND_FOUNDATION_STYLE_H
#define OCTOPATH_GOND_FOUNDATION_STYLE_H

#include <godot_cpp/classes/resource.hpp>

namespace octopath_gond::building {

/// Reusable foundation slab geometry settings.
class FoundationStyle : public godot::Resource {
	GDCLASS(FoundationStyle, godot::Resource)

public:
	static constexpr godot::real_t DEFAULT_HEIGHT = godot::real_t{ 0.10 };

	/// Sets the height.
	/// Vertical size of the foundation slab in metres.
	void set_height(godot::real_t value);
	/// Returns the height.
	[[nodiscard]] godot::real_t get_height() const;

protected:
	/// Registers the Resource's properties and accessors with Godot.
	static void _bind_methods();

private:
	godot::real_t height = DEFAULT_HEIGHT;
};

} // namespace octopath_gond::building

#endif

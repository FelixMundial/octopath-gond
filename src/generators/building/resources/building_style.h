#ifndef OCTOPATH_GOND_BUILDING_STYLE_H
#define OCTOPATH_GOND_BUILDING_STYLE_H

#include "building_palette.h"
#include "facade_style.h"
#include "floor_style.h"
#include "foundation_style.h"
#include "generators/building/model/building_style_snapshot.h"
#include "roof_style.h"

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/variant/string.hpp>

namespace octopath_gond::building {

/// Reusable building geometry, opening styles, and material palette settings.
class BuildingStyle : public godot::Resource {
	GDCLASS(BuildingStyle, godot::Resource)

private:
	godot::String display_name;

	godot::Ref<FacadeStyle> facade_style;
	godot::Ref<RoofStyle> roof_style;
	godot::Ref<FoundationStyle> foundation_style;
	godot::Ref<FloorStyle> floor_style;

	godot::Ref<BuildingPalette> palette;

protected:
	/// Registers this class's bindings with Godot.
	static void _bind_methods();

public:
	/// Sets the style display name.
	void set_display_name(const godot::String &value);
	/// Returns the style display name.
	[[nodiscard]] godot::String get_display_name() const;

	/// Assigns reusable façade geometry and openings.
	void set_facade(const godot::Ref<FacadeStyle> &value);
	/// Returns the assigned façade style, or an empty reference.
	[[nodiscard]] godot::Ref<FacadeStyle> get_facade() const;

	/// Assigns reusable roof geometry and pitch settings.
	void set_roof(const godot::Ref<RoofStyle> &value);
	/// Returns the assigned roof style, or an empty reference.
	[[nodiscard]] godot::Ref<RoofStyle> get_roof() const;

	/// Assigns reusable foundation geometry.
	void set_foundation(const godot::Ref<FoundationStyle> &value);
	/// Returns the assigned foundation style, or an empty reference.
	[[nodiscard]] godot::Ref<FoundationStyle> get_foundation() const;

	/// Assigns reusable floor geometry.
	void set_floor(const godot::Ref<FloorStyle> &value);
	/// Returns the assigned floor style, or an empty reference.
	[[nodiscard]] godot::Ref<FloorStyle> get_floor() const;

	/// Sets the surface finish palette.
	void set_palette(const godot::Ref<BuildingPalette> &value);
	/// Returns the surface finish palette.
	[[nodiscard]] godot::Ref<BuildingPalette> get_palette() const;

	/// Copies the selected component styles for generation.
	[[nodiscard]] BuildingStyleSnapshot to_snapshot(
			const FacadeStyle &facade, const RoofStyle &roof) const;
};

} // namespace octopath_gond::building

#endif

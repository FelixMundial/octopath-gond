#include "building_style.h"

#include "generators/building/building_constraints.h"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

namespace octopath_gond::building {

namespace {

/// Relays edits to nested geometry resources through the building style.
template <typename T>
void assign_component(
		BuildingStyle &owner, Ref<T> &component, const Ref<T> &value) {
	if (component == value) {
		return;
	}
	const Callable changed(&owner, "emit_changed");
	if (component.is_valid()) {
		component->disconnect("changed", changed);
	}
	component = value;
	if (component.is_valid()) {
		component->connect("changed", changed);
	}
	owner.emit_changed();
}

} // namespace

void BuildingStyle::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_display_name", "value"),
			&BuildingStyle::set_display_name);
	ClassDB::bind_method(
			D_METHOD("get_display_name"), &BuildingStyle::get_display_name);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "display_name"),
			"set_display_name",
			"get_display_name");

	ClassDB::bind_method(
			D_METHOD("set_roof", "value"), &BuildingStyle::set_roof);
	ClassDB::bind_method(D_METHOD("get_roof"), &BuildingStyle::get_roof);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT,
						 "roof",
						 PROPERTY_HINT_RESOURCE_TYPE,
						 "RoofStyle"),
			"set_roof",
			"get_roof");

	ClassDB::bind_method(D_METHOD("set_foundation", "value"),
			&BuildingStyle::set_foundation);
	ClassDB::bind_method(
			D_METHOD("get_foundation"), &BuildingStyle::get_foundation);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT,
						 "foundation",
						 PROPERTY_HINT_RESOURCE_TYPE,
						 "FoundationStyle"),
			"set_foundation",
			"get_foundation");

	ClassDB::bind_method(
			D_METHOD("set_floor", "value"), &BuildingStyle::set_floor);
	ClassDB::bind_method(D_METHOD("get_floor"), &BuildingStyle::get_floor);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT,
						 "floor",
						 PROPERTY_HINT_RESOURCE_TYPE,
						 "FloorStyle"),
			"set_floor",
			"get_floor");

	ClassDB::bind_method(
			D_METHOD("set_facade", "value"), &BuildingStyle::set_facade);
	ClassDB::bind_method(D_METHOD("get_facade"), &BuildingStyle::get_facade);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT,
						 "facade",
						 PROPERTY_HINT_RESOURCE_TYPE,
						 "FacadeStyle"),
			"set_facade",
			"get_facade");

	ClassDB::bind_method(
			D_METHOD("set_palette", "value"), &BuildingStyle::set_palette);
	ClassDB::bind_method(D_METHOD("get_palette"), &BuildingStyle::get_palette);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT,
						 "palette",
						 PROPERTY_HINT_RESOURCE_TYPE,
						 "BuildingPalette"),
			"set_palette",
			"get_palette");
}

void BuildingStyle::set_display_name(const String &value) {
	if (display_name == value) {
		return;
	}
	display_name = value;
	emit_changed();
}

String BuildingStyle::get_display_name() const {
	return display_name;
}

void BuildingStyle::set_palette(const Ref<BuildingPalette> &value) {
	if (palette == value) {
		return;
	}
	palette = value;
	emit_changed();
}

Ref<BuildingPalette> BuildingStyle::get_palette() const {
	return palette;
}

void BuildingStyle::set_roof(const Ref<RoofStyle> &value) {
	assign_component(*this, roof_style, value);
}

Ref<RoofStyle> BuildingStyle::get_roof() const {
	return roof_style;
}

void BuildingStyle::set_foundation(const Ref<FoundationStyle> &value) {
	assign_component(*this, foundation_style, value);
}

Ref<FoundationStyle> BuildingStyle::get_foundation() const {
	return foundation_style;
}

void BuildingStyle::set_floor(const Ref<FloorStyle> &value) {
	assign_component(*this, floor_style, value);
}

Ref<FloorStyle> BuildingStyle::get_floor() const {
	return floor_style;
}

void BuildingStyle::set_facade(const Ref<FacadeStyle> &value) {
	assign_component(*this, facade_style, value);
}

Ref<FacadeStyle> BuildingStyle::get_facade() const {
	return facade_style;
}

BuildingStyleSnapshot BuildingStyle::to_snapshot(
		const FacadeStyle &facade, const RoofStyle &roof) const {
	return {
		.facade_style = facade.to_snapshot(),
		.roof_style = roof.to_snapshot(),
		.slab_style = {
			.foundation_height = foundation_style.is_valid()
					? foundation_style->get_height() : FoundationStyle::DEFAULT_HEIGHT,
			.floor_slab_thickness = floor_style.is_valid()
					? floor_style->get_thickness() : FloorStyle::DEFAULT_THICKNESS,
		},
	};
}

} // namespace octopath_gond::building

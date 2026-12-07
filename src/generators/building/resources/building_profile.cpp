#include "building_profile.h"

#include "generators/building/building_constraints.h"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

namespace octopath_gond::building {

BuildingProfile::BuildingProfile() : footprint_size{ 5, 5 } {
}

void BuildingProfile::_bind_methods() {
	ClassDB::bind_static_method("BuildingProfile",
			D_METHOD("get_generation_limits"),
			&BuildingProfile::get_generation_limits);

	ClassDB::bind_method(D_METHOD("set_footprint_size", "value"),
			&BuildingProfile::set_footprint_size);
	ClassDB::bind_method(D_METHOD("get_footprint_size"),
			&BuildingProfile::get_footprint_size);
	ADD_PROPERTY(PropertyInfo(Variant::VECTOR2, "footprint_size"),
			"set_footprint_size",
			"get_footprint_size");

	ClassDB::bind_method(
			D_METHOD("set_style", "value"), &BuildingProfile::set_style);
	ClassDB::bind_method(D_METHOD("get_style"), &BuildingProfile::get_style);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT,
						 "style",
						 PROPERTY_HINT_RESOURCE_TYPE,
						 "BuildingStyle"),
			"set_style",
			"get_style");
}

Dictionary BuildingProfile::get_generation_limits() {
	using Limits = BuildingConstraints;
	Dictionary limits;
	limits["width"] = Vector2(Limits::MIN_WIDTH, Limits::MAX_WIDTH);
	limits["depth"] = Vector2(Limits::MIN_DEPTH, Limits::MAX_DEPTH);
	limits["wall_height"] = Vector2(
			Limits::MIN_WALL_HEIGHT, Limits::MAX_WALL_HEIGHT);
	limits["roof_pitch"] = Vector2(
			Limits::MIN_ROOF_PITCH, Limits::MAX_ROOF_PITCH);
	return limits;
}

void BuildingProfile::set_footprint_size(const Vector2 &value) {
	if (footprint_size == value) {
		return;
	}
	footprint_size = value;
	emit_changed();
}

Vector2 BuildingProfile::get_footprint_size() const {
	return footprint_size;
}

void BuildingProfile::set_style(const Ref<BuildingStyle> &value) {
	if (style == value) {
		return;
	}
	style = value;
	emit_changed();
}

Ref<BuildingStyle> BuildingProfile::get_style() const {
	return style;
}

} // namespace octopath_gond::building

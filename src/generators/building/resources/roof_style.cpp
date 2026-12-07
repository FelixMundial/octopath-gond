#include "roof_style.h"

#include "generators/building/building_constraints.h"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

namespace octopath_gond::building {

RoofStyle::RoofStyle() :
		roof_style{
			.pitch = 32,
			.eave_overhang = real_t{ 0.50 },
			.rake_overhang = real_t{ 0.40 },
			.roof_shell_thickness = real_t{ 0.20 },
		} {
}

void RoofStyle::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_pitch", "value"), &RoofStyle::set_pitch);
	ClassDB::bind_method(D_METHOD("get_pitch"), &RoofStyle::get_pitch);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT,
						 "pitch",
						 PROPERTY_HINT_RANGE,
						 BuildingConstraints::format_roof_pitch_range_hint()),
			"set_pitch",
			"get_pitch");
	ClassDB::bind_method(
			D_METHOD("set_thickness", "value"), &RoofStyle::set_thickness);
	ClassDB::bind_method(D_METHOD("get_thickness"), &RoofStyle::get_thickness);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "thickness"),
			"set_thickness",
			"get_thickness");
	ClassDB::bind_method(D_METHOD("set_eave_overhang", "value"),
			&RoofStyle::set_eave_overhang);
	ClassDB::bind_method(
			D_METHOD("get_eave_overhang"), &RoofStyle::get_eave_overhang);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "eave_overhang"),
			"set_eave_overhang",
			"get_eave_overhang");
	ClassDB::bind_method(D_METHOD("set_rake_overhang", "value"),
			&RoofStyle::set_rake_overhang);
	ClassDB::bind_method(
			D_METHOD("get_rake_overhang"), &RoofStyle::get_rake_overhang);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "rake_overhang"),
			"set_rake_overhang",
			"get_rake_overhang");
	ADD_GROUP("Edges", "edge_");
	ClassDB::bind_method(D_METHOD("set_edge_rounded", "value"),
			&RoofStyle::set_edge_rounded);
	ClassDB::bind_method(
			D_METHOD("get_edge_rounded"), &RoofStyle::get_edge_rounded);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "edge_rounded"),
			"set_edge_rounded",
			"get_edge_rounded");
	ClassDB::bind_method(D_METHOD("set_edge_automatic_radius", "value"),
			&RoofStyle::set_edge_automatic_radius);
	ClassDB::bind_method(D_METHOD("get_edge_automatic_radius"),
			&RoofStyle::get_edge_automatic_radius);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "edge_automatic_radius"),
			"set_edge_automatic_radius",
			"get_edge_automatic_radius");
	ClassDB::bind_method(
			D_METHOD("set_edge_radius", "value"), &RoofStyle::set_edge_radius);
	ClassDB::bind_method(
			D_METHOD("get_edge_radius"), &RoofStyle::get_edge_radius);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT,
						 "edge_radius",
						 PROPERTY_HINT_RANGE,
						 "0,1,0.001,or_greater,suffix:m"),
			"set_edge_radius",
			"get_edge_radius");
}

void RoofStyle::set_pitch(real_t value) {
	if (roof_style.pitch == value) {
		return;
	}
	roof_style.pitch = value;
	emit_changed();
}

real_t RoofStyle::get_pitch() const {
	return roof_style.pitch;
}

void RoofStyle::set_eave_overhang(real_t value) {
	if (roof_style.eave_overhang == value) {
		return;
	}
	roof_style.eave_overhang = value;
	emit_changed();
}

real_t RoofStyle::get_eave_overhang() const {
	return roof_style.eave_overhang;
}

void RoofStyle::set_rake_overhang(real_t value) {
	if (roof_style.rake_overhang == value) {
		return;
	}
	roof_style.rake_overhang = value;
	emit_changed();
}

real_t RoofStyle::get_rake_overhang() const {
	return roof_style.rake_overhang;
}

void RoofStyle::set_thickness(real_t value) {
	if (roof_style.roof_shell_thickness == value) {
		return;
	}
	roof_style.roof_shell_thickness = value;
	emit_changed();
}

real_t RoofStyle::get_thickness() const {
	return roof_style.roof_shell_thickness;
}

void RoofStyle::set_edge_rounded(bool value) {
	if (roof_style.rounded_roof_edges != value) {
		roof_style.rounded_roof_edges = value;
		emit_changed();
	}
}

bool RoofStyle::get_edge_rounded() const {
	return roof_style.rounded_roof_edges;
}

void RoofStyle::set_edge_automatic_radius(bool value) {
	if (roof_style.automatic_roof_edge_radius != value) {
		roof_style.automatic_roof_edge_radius = value;
		emit_changed();
	}
}

bool RoofStyle::get_edge_automatic_radius() const {
	return roof_style.automatic_roof_edge_radius;
}

void RoofStyle::set_edge_radius(real_t value) {
	if (roof_style.roof_edge_radius != value) {
		roof_style.roof_edge_radius = value;
		emit_changed();
	}
}

real_t RoofStyle::get_edge_radius() const {
	return roof_style.roof_edge_radius;
}

RoofStyleSnapshot RoofStyle::to_snapshot() const {
	return roof_style;
}

} // namespace octopath_gond::building

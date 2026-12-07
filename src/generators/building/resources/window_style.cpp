#include "window_style.h"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

namespace octopath_gond::building {

WindowStyle::WindowStyle() :
		min_width{ real_t{ 0.40 } },
		sill_enabled(true),
		sill{
			.width_allowance = real_t{ 0.12 },
			.height = real_t{ 0.08 },
			.depth = real_t{ 0.18 },
			.center_z = real_t{ 0.04 },
		},
		lattice{
			.vertical_bars = 0,
			.horizontal_bars = 0,
			.bar_width = real_t{ 0.05 },
			.bar_depth = real_t{ 0.05 },
			.offset_z = real_t{ 0.04 },
		},
		has_shutter(true),
		shutters{
			.opening_angle = real_t{ 120 },
			.depth = real_t{ 0.05 },
			.center_gap = real_t{ 0.01 },
			.wall_clearance = real_t{ 0 },
			.has_bracket = false,
			.bracket_size = Vector3(0.05, 0.1, 0.06),
		} {
	auto &fit = style_snapshot.fit_style;
	fit.preferred_width = real_t{ 0.80 };
	fit.height = real_t{ 1.0 };
	fit.bottom_elevation = real_t{ 0.90 };
}

WindowStyleSnapshot WindowStyle::to_snapshot() const {
	return {
		.opening = basic_snapshot(),
		.min_width = min_width,
		.sill = sill_enabled ? std::optional{ sill } : std::nullopt,
		.lattice = lattice,
		.shutters = has_shutter ? std::optional{ shutters } : std::nullopt,
	};
}

void WindowStyle::_bind_methods() {
#define BIND_OPENING_PROPERTY(name, type)                                      \
	ClassDB::bind_method(                                                      \
			D_METHOD("set_" #name, "value"), &WindowStyle::set_##name);        \
	ClassDB::bind_method(D_METHOD("get_" #name), &WindowStyle::get_##name);    \
	ADD_PROPERTY(PropertyInfo(Variant::type, #name), "set_" #name, "get_" #name)
	ADD_GROUP("Window Fit", "");
	BIND_OPENING_PROPERTY(min_width, FLOAT);

	ADD_GROUP("Bars", "");
	BIND_OPENING_PROPERTY(vertical_bars, INT);
	BIND_OPENING_PROPERTY(horizontal_bars, INT);
	BIND_OPENING_PROPERTY(bar_width, FLOAT);
	BIND_OPENING_PROPERTY(bar_depth, FLOAT);
	BIND_OPENING_PROPERTY(lattice_offset_z, FLOAT);

	ADD_GROUP("Sill", "sill_");
	BIND_OPENING_PROPERTY(sill_enabled, BOOL);
	BIND_OPENING_PROPERTY(sill_width_allowance, FLOAT);
	BIND_OPENING_PROPERTY(sill_height, FLOAT);
	BIND_OPENING_PROPERTY(sill_depth, FLOAT);
	BIND_OPENING_PROPERTY(sill_center_z, FLOAT);

	ADD_GROUP("Shutters", "");
	BIND_OPENING_PROPERTY(has_shutter, BOOL);
	BIND_OPENING_PROPERTY(shutter_opening_angle, FLOAT);
	BIND_OPENING_PROPERTY(shutter_depth, FLOAT);
	BIND_OPENING_PROPERTY(shutter_center_gap, FLOAT);
	BIND_OPENING_PROPERTY(shutter_wall_clearance, FLOAT);
	BIND_OPENING_PROPERTY(has_shutter_hinge_brackets, BOOL);
	BIND_OPENING_PROPERTY(shutter_hinge_bracket_size, VECTOR3);
#undef BIND_OPENING_PROPERTY
}

void WindowStyle::set_min_width(real_t value) {
	set_value(min_width, value);
}

real_t WindowStyle::get_min_width() const {
	return min_width;
}

void WindowStyle::set_vertical_bars(int value) {
	set_value(lattice.vertical_bars, value);
}

int WindowStyle::get_vertical_bars() const {
	return lattice.vertical_bars;
}

void WindowStyle::set_horizontal_bars(int value) {
	set_value(lattice.horizontal_bars, value);
}

int WindowStyle::get_horizontal_bars() const {
	return lattice.horizontal_bars;
}

void WindowStyle::set_bar_width(real_t value) {
	set_value(lattice.bar_width, value);
}

real_t WindowStyle::get_bar_width() const {
	return lattice.bar_width;
}

void WindowStyle::set_bar_depth(real_t value) {
	set_value(lattice.bar_depth, value);
}

real_t WindowStyle::get_bar_depth() const {
	return lattice.bar_depth;
}

void WindowStyle::set_lattice_offset_z(real_t value) {
	set_value(lattice.offset_z, value);
}

real_t WindowStyle::get_lattice_offset_z() const {
	return lattice.offset_z;
}

void WindowStyle::set_sill_enabled(bool value) {
	set_value(sill_enabled, value);
}

bool WindowStyle::get_sill_enabled() const {
	return sill_enabled;
}

void WindowStyle::set_sill_width_allowance(real_t value) {
	set_value(sill.width_allowance, value);
}

real_t WindowStyle::get_sill_width_allowance() const {
	return sill.width_allowance;
}

void WindowStyle::set_sill_height(real_t value) {
	set_value(sill.height, value);
}

real_t WindowStyle::get_sill_height() const {
	return sill.height;
}

void WindowStyle::set_sill_depth(real_t value) {
	set_value(sill.depth, value);
}

real_t WindowStyle::get_sill_depth() const {
	return sill.depth;
}

void WindowStyle::set_sill_center_z(real_t value) {
	set_value(sill.center_z, value);
}

real_t WindowStyle::get_sill_center_z() const {
	return sill.center_z;
}

void WindowStyle::set_has_shutter(bool value) {
	set_value(has_shutter, value);
}

bool WindowStyle::get_has_shutter() const {
	return has_shutter;
}

void WindowStyle::set_shutter_opening_angle(real_t value) {
	set_value(shutters.opening_angle, value);
}

real_t WindowStyle::get_shutter_opening_angle() const {
	return shutters.opening_angle;
}

void WindowStyle::set_shutter_depth(real_t value) {
	set_value(shutters.depth, value);
}

real_t WindowStyle::get_shutter_depth() const {
	return shutters.depth;
}

void WindowStyle::set_shutter_center_gap(real_t value) {
	set_value(shutters.center_gap, value);
}

real_t WindowStyle::get_shutter_center_gap() const {
	return shutters.center_gap;
}

void WindowStyle::set_shutter_wall_clearance(real_t value) {
	set_value(shutters.wall_clearance, value);
}

real_t WindowStyle::get_shutter_wall_clearance() const {
	return shutters.wall_clearance;
}

void WindowStyle::set_has_shutter_hinge_brackets(bool value) {
	set_value(shutters.has_bracket, value);
}

bool WindowStyle::get_has_shutter_hinge_brackets() const {
	return shutters.has_bracket;
}

void WindowStyle::set_shutter_hinge_bracket_size(const Vector3 &value) {
	set_value(shutters.bracket_size, value);
}

Vector3 WindowStyle::get_shutter_hinge_bracket_size() const {
	return shutters.bracket_size;
}

} // namespace octopath_gond::building

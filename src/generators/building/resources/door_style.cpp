#include "door_style.h"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

namespace octopath_gond::building {

DoorStyle::DoorStyle() :
		threshold_enabled(true),
		threshold{
			.width_allowance = real_t{ 0.12 },
			.height = real_t{ 0.08 },
			.depth = real_t{ 0.18 },
			.center_z = real_t{ 0.04 },
		} {
	auto &fit = style_snapshot.fit_style;
	fit.preferred_width = real_t{ 0.90 };
	fit.height = real_t{ 2.0 };
}

DoorStyleSnapshot DoorStyle::to_snapshot() const {
	return {
		.opening = basic_snapshot(),
		.threshold = threshold_enabled ? std::optional{ threshold }
									   : std::nullopt,
	};
}

void DoorStyle::_bind_methods() {
#define BIND_OPENING_PROPERTY(name, type)                                      \
	ClassDB::bind_method(                                                      \
			D_METHOD("set_" #name, "value"), &DoorStyle::set_##name);          \
	ClassDB::bind_method(D_METHOD("get_" #name), &DoorStyle::get_##name);      \
	ADD_PROPERTY(PropertyInfo(Variant::type, #name), "set_" #name, "get_" #name)
	ADD_GROUP("Threshold", "threshold_");
	BIND_OPENING_PROPERTY(threshold_enabled, BOOL);
	BIND_OPENING_PROPERTY(threshold_width_allowance, FLOAT);
	BIND_OPENING_PROPERTY(threshold_height, FLOAT);
	BIND_OPENING_PROPERTY(threshold_depth, FLOAT);
	BIND_OPENING_PROPERTY(threshold_center_z, FLOAT);
#undef BIND_OPENING_PROPERTY
}

void DoorStyle::set_threshold_enabled(bool value) {
	set_value(threshold_enabled, value);
}

bool DoorStyle::get_threshold_enabled() const {
	return threshold_enabled;
}

void DoorStyle::set_threshold_width_allowance(real_t value) {
	set_value(threshold.width_allowance, value);
}

real_t DoorStyle::get_threshold_width_allowance() const {
	return threshold.width_allowance;
}

void DoorStyle::set_threshold_height(real_t value) {
	set_value(threshold.height, value);
}

real_t DoorStyle::get_threshold_height() const {
	return threshold.height;
}

void DoorStyle::set_threshold_depth(real_t value) {
	set_value(threshold.depth, value);
}

real_t DoorStyle::get_threshold_depth() const {
	return threshold.depth;
}

void DoorStyle::set_threshold_center_z(real_t value) {
	set_value(threshold.center_z, value);
}

real_t DoorStyle::get_threshold_center_z() const {
	return threshold.center_z;
}

} // namespace octopath_gond::building

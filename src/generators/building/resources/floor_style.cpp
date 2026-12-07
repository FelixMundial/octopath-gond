#include "floor_style.h"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

namespace octopath_gond::building {

void FloorStyle::_bind_methods() {
	ClassDB::bind_method(
			D_METHOD("set_thickness", "value"), &FloorStyle::set_thickness);
	ClassDB::bind_method(D_METHOD("get_thickness"), &FloorStyle::get_thickness);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "thickness"),
			"set_thickness",
			"get_thickness");
}

void FloorStyle::set_thickness(real_t value) {
	if (thickness != value) {
		thickness = value;
		emit_changed();
	}
}

real_t FloorStyle::get_thickness() const {
	return thickness;
}

} // namespace octopath_gond::building

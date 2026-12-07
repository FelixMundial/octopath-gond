#include "foundation_style.h"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

namespace octopath_gond::building {

void FoundationStyle::_bind_methods() {
	ClassDB::bind_method(
			D_METHOD("set_height", "value"), &FoundationStyle::set_height);
	ClassDB::bind_method(D_METHOD("get_height"), &FoundationStyle::get_height);
	ADD_PROPERTY(
			PropertyInfo(Variant::FLOAT, "height"), "set_height", "get_height");
}

void FoundationStyle::set_height(real_t value) {
	if (height != value) {
		height = value;
		emit_changed();
	}
}

real_t FoundationStyle::get_height() const {
	return height;
}

} // namespace octopath_gond::building

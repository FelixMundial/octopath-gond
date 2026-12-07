#include "facade_style.h"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

namespace octopath_gond::building {

FacadeStyle::FacadeStyle() :
		wall_height{ real_t{ 2.5 } },
		wall_thickness{ real_t{ 0.20 } },
		facade_timbers{
			.enabled = true,
			.lower = false,
			.upper_height = real_t{ -1 },
			.lower_height = real_t{ 0.50 },
			.width = real_t{ 0.15 },
			.depth = real_t{ 0.05 },
		},
		opening_layout_style{
			.facade_corner_margin = real_t{ 0.20 },
			.door_window_clearance = real_t{ 0.15 },
			.windows_per_wall = 2,
			.window_bay_side_margin = real_t{ 0.10 },
			.entrance_flanking_window_count = 1,
		} {
}

void FacadeStyle::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_wall_height", "value"),
			&FacadeStyle::set_wall_height);
	ClassDB::bind_method(
			D_METHOD("get_wall_height"), &FacadeStyle::get_wall_height);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "wall_height"),
			"set_wall_height",
			"get_wall_height");
	ClassDB::bind_method(D_METHOD("set_wall_thickness", "value"),
			&FacadeStyle::set_wall_thickness);
	ClassDB::bind_method(
			D_METHOD("get_wall_thickness"), &FacadeStyle::get_wall_thickness);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "wall_thickness"),
			"set_wall_thickness",
			"get_wall_thickness");
	ADD_GROUP("Openings", "");
	ClassDB::bind_method(D_METHOD("set_facade_corner_margin", "value"),
			&FacadeStyle::set_facade_corner_margin);
	ClassDB::bind_method(D_METHOD("get_facade_corner_margin"),
			&FacadeStyle::get_facade_corner_margin);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "facade_corner_margin"),
			"set_facade_corner_margin",
			"get_facade_corner_margin");
	ClassDB::bind_method(D_METHOD("set_door_window_clearance", "value"),
			&FacadeStyle::set_door_window_clearance);
	ClassDB::bind_method(D_METHOD("get_door_window_clearance"),
			&FacadeStyle::get_door_window_clearance);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "door_window_clearance"),
			"set_door_window_clearance",
			"get_door_window_clearance");
	ClassDB::bind_method(D_METHOD("set_windows_per_wall", "value"),
			&FacadeStyle::set_windows_per_wall);
	ClassDB::bind_method(D_METHOD("get_windows_per_wall"),
			&FacadeStyle::get_windows_per_wall);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "windows_per_wall"),
			"set_windows_per_wall",
			"get_windows_per_wall");
	ClassDB::bind_method(D_METHOD("set_window_bay_side_margin", "value"),
			&FacadeStyle::set_window_bay_side_margin);
	ClassDB::bind_method(D_METHOD("get_window_bay_side_margin"),
			&FacadeStyle::get_window_bay_side_margin);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "window_bay_side_margin"),
			"set_window_bay_side_margin",
			"get_window_bay_side_margin");
	ClassDB::bind_method(
			D_METHOD("set_entrance_flanking_window_count", "value"),
			&FacadeStyle::set_entrance_flanking_window_count);
	ClassDB::bind_method(D_METHOD("get_entrance_flanking_window_count"),
			&FacadeStyle::get_entrance_flanking_window_count);
	ADD_PROPERTY(PropertyInfo(Variant::INT, "entrance_flanking_window_count"),
			"set_entrance_flanking_window_count",
			"get_entrance_flanking_window_count");

	ClassDB::bind_method(D_METHOD("set_door", "value"), &FacadeStyle::set_door);
	ClassDB::bind_method(D_METHOD("get_door"), &FacadeStyle::get_door);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT,
						 "door",
						 PROPERTY_HINT_RESOURCE_TYPE,
						 "DoorStyle",
						 PROPERTY_USAGE_DEFAULT |
								 PROPERTY_USAGE_EDITOR_INSTANTIATE_OBJECT),
			"set_door",
			"get_door");

	ClassDB::bind_method(
			D_METHOD("set_window", "value"), &FacadeStyle::set_window);
	ClassDB::bind_method(D_METHOD("get_window"), &FacadeStyle::get_window);
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT,
						 "window",
						 PROPERTY_HINT_RESOURCE_TYPE,
						 "WindowStyle",
						 PROPERTY_USAGE_DEFAULT |
								 PROPERTY_USAGE_EDITOR_INSTANTIATE_OBJECT),
			"set_window",
			"get_window");

	ADD_GROUP("Timbers", "timber_");
	ClassDB::bind_method(D_METHOD("set_timber_enabled", "value"),
			&FacadeStyle::set_timber_enabled);
	ClassDB::bind_method(
			D_METHOD("get_timber_enabled"), &FacadeStyle::get_timber_enabled);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "timber_enabled"),
			"set_timber_enabled",
			"get_timber_enabled");
	ClassDB::bind_method(D_METHOD("set_timber_lower_rail_enabled", "value"),
			&FacadeStyle::set_timber_lower_rail_enabled);
	ClassDB::bind_method(D_METHOD("get_timber_lower_rail_enabled"),
			&FacadeStyle::get_timber_lower_rail_enabled);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "timber_lower_rail_enabled"),
			"set_timber_lower_rail_enabled",
			"get_timber_lower_rail_enabled");
	ClassDB::bind_method(D_METHOD("set_timber_upper_rail_height", "value"),
			&FacadeStyle::set_timber_upper_rail_height);
	ClassDB::bind_method(D_METHOD("get_timber_upper_rail_height"),
			&FacadeStyle::get_timber_upper_rail_height);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT,
						 "timber_upper_rail_height",
						 PROPERTY_HINT_RANGE,
						 "-1,4,0.01,or_greater,suffix:m"),
			"set_timber_upper_rail_height",
			"get_timber_upper_rail_height");
	ClassDB::bind_method(D_METHOD("set_timber_lower_rail_height", "value"),
			&FacadeStyle::set_timber_lower_rail_height);
	ClassDB::bind_method(D_METHOD("get_timber_lower_rail_height"),
			&FacadeStyle::get_timber_lower_rail_height);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT,
						 "timber_lower_rail_height",
						 PROPERTY_HINT_RANGE,
						 "0,4,0.01,or_greater,suffix:m"),
			"set_timber_lower_rail_height",
			"get_timber_lower_rail_height");
	ClassDB::bind_method(D_METHOD("set_timber_rail_width", "value"),
			&FacadeStyle::set_timber_rail_width);
	ClassDB::bind_method(D_METHOD("get_timber_rail_width"),
			&FacadeStyle::get_timber_rail_width);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "timber_rail_width"),
			"set_timber_rail_width",
			"get_timber_rail_width");
	ClassDB::bind_method(D_METHOD("set_timber_projection", "value"),
			&FacadeStyle::set_timber_projection);
	ClassDB::bind_method(D_METHOD("get_timber_projection"),
			&FacadeStyle::get_timber_projection);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "timber_projection"),
			"set_timber_projection",
			"get_timber_projection");
	ADD_GROUP("Corner Posts", "corner_post_");
	ClassDB::bind_method(D_METHOD("set_corner_post_enabled", "value"),
			&FacadeStyle::set_corner_post_enabled);
	ClassDB::bind_method(D_METHOD("get_corner_post_enabled"),
			&FacadeStyle::get_corner_post_enabled);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "corner_post_enabled"),
			"set_corner_post_enabled",
			"get_corner_post_enabled");
	ClassDB::bind_method(D_METHOD("set_corner_post_shape", "value"),
			&FacadeStyle::set_corner_post_shape);
	ClassDB::bind_method(D_METHOD("get_corner_post_shape"),
			&FacadeStyle::get_corner_post_shape);
	ADD_PROPERTY(PropertyInfo(Variant::INT,
						 "corner_post_shape",
						 PROPERTY_HINT_ENUM,
						 "Rectangular,Cylindrical"),
			"set_corner_post_shape",
			"get_corner_post_shape");
	ClassDB::bind_method(D_METHOD("set_corner_post_size", "value"),
			&FacadeStyle::set_corner_post_size);
	ClassDB::bind_method(D_METHOD("get_corner_post_size"),
			&FacadeStyle::get_corner_post_size);
	ADD_PROPERTY(PropertyInfo(Variant::VECTOR2, "corner_post_size"),
			"set_corner_post_size",
			"get_corner_post_size");
	ClassDB::bind_method(D_METHOD("set_corner_post_diameter", "value"),
			&FacadeStyle::set_corner_post_diameter);
	ClassDB::bind_method(D_METHOD("get_corner_post_diameter"),
			&FacadeStyle::get_corner_post_diameter);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT,
						 "corner_post_diameter",
						 PROPERTY_HINT_RANGE,
						 "0,1,0.01,or_greater,suffix:m"),
			"set_corner_post_diameter",
			"get_corner_post_diameter");
	ClassDB::bind_method(D_METHOD("set_corner_post_projection", "value"),
			&FacadeStyle::set_corner_post_projection);
	ClassDB::bind_method(D_METHOD("get_corner_post_projection"),
			&FacadeStyle::get_corner_post_projection);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT,
						 "corner_post_projection",
						 PROPERTY_HINT_RANGE,
						 "-1,1,0.01,or_greater,suffix:m"),
			"set_corner_post_projection",
			"get_corner_post_projection");
	ADD_SUBGROUP("Base", "corner_post_base_");
	ClassDB::bind_method(D_METHOD("set_corner_post_base_enabled", "value"),
			&FacadeStyle::set_corner_post_base_enabled);
	ClassDB::bind_method(D_METHOD("get_corner_post_base_enabled"),
			&FacadeStyle::get_corner_post_base_enabled);
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "corner_post_base_enabled"),
			"set_corner_post_base_enabled",
			"get_corner_post_base_enabled");
	ClassDB::bind_method(D_METHOD("set_corner_post_base_shape", "value"),
			&FacadeStyle::set_corner_post_base_shape);
	ClassDB::bind_method(D_METHOD("get_corner_post_base_shape"),
			&FacadeStyle::get_corner_post_base_shape);
	ADD_PROPERTY(PropertyInfo(Variant::INT,
						 "corner_post_base_shape",
						 PROPERTY_HINT_ENUM,
						 "Rectangular,Cylindrical"),
			"set_corner_post_base_shape",
			"get_corner_post_base_shape");
	ClassDB::bind_method(D_METHOD("set_corner_post_base_size", "value"),
			&FacadeStyle::set_corner_post_base_size);
	ClassDB::bind_method(D_METHOD("get_corner_post_base_size"),
			&FacadeStyle::get_corner_post_base_size);
	ADD_PROPERTY(PropertyInfo(Variant::VECTOR2, "corner_post_base_size"),
			"set_corner_post_base_size",
			"get_corner_post_base_size");
	ClassDB::bind_method(D_METHOD("set_corner_post_base_diameter", "value"),
			&FacadeStyle::set_corner_post_base_diameter);
	ClassDB::bind_method(D_METHOD("get_corner_post_base_diameter"),
			&FacadeStyle::get_corner_post_base_diameter);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT,
						 "corner_post_base_diameter",
						 PROPERTY_HINT_RANGE,
						 "0,1,0.01,or_greater,suffix:m"),
			"set_corner_post_base_diameter",
			"get_corner_post_base_diameter");
	ClassDB::bind_method(D_METHOD("set_corner_post_base_height", "value"),
			&FacadeStyle::set_corner_post_base_height);
	ClassDB::bind_method(D_METHOD("get_corner_post_base_height"),
			&FacadeStyle::get_corner_post_base_height);
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT,
						 "corner_post_base_height",
						 PROPERTY_HINT_RANGE,
						 "0,1,0.01,or_greater,suffix:m"),
			"set_corner_post_base_height",
			"get_corner_post_base_height");
}

void FacadeStyle::set_wall_thickness(real_t value) {
	if (wall_thickness == value) {
		return;
	}
	wall_thickness = value;
	emit_changed();
}

real_t FacadeStyle::get_wall_thickness() const {
	return wall_thickness;
}

void FacadeStyle::set_timber_enabled(bool value) {
	if (facade_timbers.enabled != value) {
		facade_timbers.enabled = value;
		emit_changed();
	}
}

bool FacadeStyle::get_timber_enabled() const {
	return facade_timbers.enabled;
}

void FacadeStyle::set_timber_lower_rail_enabled(bool value) {
	if (facade_timbers.lower != value) {
		facade_timbers.lower = value;
		emit_changed();
	}
}

bool FacadeStyle::get_timber_lower_rail_enabled() const {
	return facade_timbers.lower;
}

void FacadeStyle::set_timber_upper_rail_height(real_t value) {
	if (facade_timbers.upper_height != value) {
		facade_timbers.upper_height = value;
		emit_changed();
	}
}

real_t FacadeStyle::get_timber_upper_rail_height() const {
	return facade_timbers.upper_height;
}

void FacadeStyle::set_timber_lower_rail_height(real_t value) {
	if (facade_timbers.lower_height != value) {
		facade_timbers.lower_height = value;
		emit_changed();
	}
}

real_t FacadeStyle::get_timber_lower_rail_height() const {
	return facade_timbers.lower_height;
}

void FacadeStyle::set_timber_rail_width(real_t value) {
	if (facade_timbers.width != value) {
		facade_timbers.width = value;
		emit_changed();
	}
}

real_t FacadeStyle::get_timber_rail_width() const {
	return facade_timbers.width;
}

void FacadeStyle::set_timber_projection(real_t value) {
	if (facade_timbers.depth != value) {
		facade_timbers.depth = value;
		emit_changed();
	}
}

real_t FacadeStyle::get_timber_projection() const {
	return facade_timbers.depth;
}

void FacadeStyle::set_corner_post_enabled(bool value) {
	if (corner_posts.enabled != value) {
		corner_posts.enabled = value;
		emit_changed();
	}
}

bool FacadeStyle::get_corner_post_enabled() const {
	return corner_posts.enabled;
}

void FacadeStyle::set_corner_post_shape(int value) {
	const auto shape = static_cast<CornerPostShape>(value);
	if (corner_posts.shaft.shape != shape) {
		corner_posts.shaft.shape = shape;
		emit_changed();
	}
}

int FacadeStyle::get_corner_post_shape() const {
	return static_cast<int>(corner_posts.shaft.shape);
}

void FacadeStyle::set_corner_post_size(const Vector2 &value) {
	if (corner_posts.shaft.size != value) {
		corner_posts.shaft.size = value;
		emit_changed();
	}
}

Vector2 FacadeStyle::get_corner_post_size() const {
	return corner_posts.shaft.size;
}

void FacadeStyle::set_corner_post_diameter(real_t value) {
	if (corner_posts.shaft.diameter != value) {
		corner_posts.shaft.diameter = value;
		emit_changed();
	}
}

real_t FacadeStyle::get_corner_post_diameter() const {
	return corner_posts.shaft.diameter;
}

void FacadeStyle::set_corner_post_projection(real_t value) {
	if (corner_posts.projection != value) {
		corner_posts.projection = value;
		emit_changed();
	}
}

real_t FacadeStyle::get_corner_post_projection() const {
	return corner_posts.projection;
}

void FacadeStyle::set_corner_post_base_enabled(bool value) {
	if (corner_posts.has_base != value) {
		corner_posts.has_base = value;
		emit_changed();
	}
}

bool FacadeStyle::get_corner_post_base_enabled() const {
	return corner_posts.has_base;
}

void FacadeStyle::set_corner_post_base_shape(int value) {
	const auto shape = static_cast<CornerPostShape>(value);
	if (corner_posts.base.shape != shape) {
		corner_posts.base.shape = shape;
		emit_changed();
	}
}

int FacadeStyle::get_corner_post_base_shape() const {
	return static_cast<int>(corner_posts.base.shape);
}

void FacadeStyle::set_corner_post_base_size(const Vector2 &value) {
	if (corner_posts.base.size != value) {
		corner_posts.base.size = value;
		emit_changed();
	}
}

Vector2 FacadeStyle::get_corner_post_base_size() const {
	return corner_posts.base.size;
}

void FacadeStyle::set_corner_post_base_diameter(real_t value) {
	if (corner_posts.base.diameter != value) {
		corner_posts.base.diameter = value;
		emit_changed();
	}
}

real_t FacadeStyle::get_corner_post_base_diameter() const {
	return corner_posts.base.diameter;
}

void FacadeStyle::set_corner_post_base_height(real_t value) {
	if (corner_posts.base_height != value) {
		corner_posts.base_height = value;
		emit_changed();
	}
}

real_t FacadeStyle::get_corner_post_base_height() const {
	return corner_posts.base_height;
}

void FacadeStyle::set_wall_height(real_t value) {
	if (wall_height != value) {
		wall_height = value;
		emit_changed();
	}
}

real_t FacadeStyle::get_wall_height() const {
	return wall_height;
}

void FacadeStyle::set_door(const Ref<DoorStyle> &value) {
	if (door_style == value) {
		return;
	}
	door_style = value;
	emit_changed();
}

Ref<DoorStyle> FacadeStyle::get_door() const {
	return door_style;
}

void FacadeStyle::set_window(const Ref<WindowStyle> &value) {
	if (window_style == value) {
		return;
	}
	window_style = value;
	emit_changed();
}

Ref<WindowStyle> FacadeStyle::get_window() const {
	return window_style;
}

void FacadeStyle::set_facade_corner_margin(real_t value) {
	if (opening_layout_style.facade_corner_margin == value) {
		return;
	}
	opening_layout_style.facade_corner_margin = value;
	emit_changed();
}

real_t FacadeStyle::get_facade_corner_margin() const {
	return opening_layout_style.facade_corner_margin;
}

void FacadeStyle::set_door_window_clearance(real_t value) {
	if (opening_layout_style.door_window_clearance == value) {
		return;
	}
	opening_layout_style.door_window_clearance = value;
	emit_changed();
}

real_t FacadeStyle::get_door_window_clearance() const {
	return opening_layout_style.door_window_clearance;
}

void FacadeStyle::set_windows_per_wall(int value) {
	if (opening_layout_style.windows_per_wall == value) {
		return;
	}
	opening_layout_style.windows_per_wall = value;
	emit_changed();
}

int FacadeStyle::get_windows_per_wall() const {
	return opening_layout_style.windows_per_wall;
}

void FacadeStyle::set_window_bay_side_margin(real_t value) {
	if (opening_layout_style.window_bay_side_margin == value) {
		return;
	}
	opening_layout_style.window_bay_side_margin = value;
	emit_changed();
}

real_t FacadeStyle::get_window_bay_side_margin() const {
	return opening_layout_style.window_bay_side_margin;
}

void FacadeStyle::set_entrance_flanking_window_count(int value) {
	if (opening_layout_style.entrance_flanking_window_count == value) {
		return;
	}
	opening_layout_style.entrance_flanking_window_count = value;
	emit_changed();
}

int FacadeStyle::get_entrance_flanking_window_count() const {
	return opening_layout_style.entrance_flanking_window_count;
}

FacadeStyleSnapshot FacadeStyle::to_snapshot() const {
	Ref<DoorStyle> door = door_style;
	if (door.is_null()) {
		door.instantiate();
	}
	Ref<WindowStyle> window = window_style;
	if (window.is_null()) {
		window.instantiate();
	}
	return {
		.wall_height = wall_height,
		.wall_thickness = wall_thickness,
		.timbers = facade_timbers,
		.corner_posts = corner_posts,
		.openings = {
			.layout_style = opening_layout_style,
			.door_style = door->to_snapshot(),
			.window_style = window->to_snapshot(),
		},
	};
}

} // namespace octopath_gond::building

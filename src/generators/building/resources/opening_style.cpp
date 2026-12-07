#include "opening_style.h"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;
using namespace octopath_gond::geometry;

namespace octopath_gond::building {

OpeningStyle::OpeningStyle() :
		has_inset_z(false),
		inset_z(0),
		style_snapshot{
			.fit_style = {
				.preferred_width = real_t{ 0 },
				.height = real_t{ 0 },
				.bottom_elevation = real_t{ 0 },
				.min_wall_above = real_t{ 0.20 },
			},
			.panel_style = {
				.draw_mode = OpeningDrawMode::Framed,
				.inset_z = std::nullopt,
				.frame_style = {
					.uv_mode = UVProjectionMode::Repeating,
					.width = real_t{ 0.08 },
					.front_z = real_t{ -0.02 },
					.back_z = real_t{ -0.20 },
				},
			},
			.is_boarded = false,
			.board_style = {
				.width = real_t{ 0.03 },
				.depth = real_t{ 0.03 },
				.start = { real_t{ 0.05 }, real_t{ 0.25 } },
				.end = { real_t{ 0.95 }, real_t{ 0.75 } },
				.start_overhang = real_t{ 0 },
				.end_overhang = real_t{ 0 },
			},
			.failure_policy = OpeningFailurePolicy::SkipCutout,
		} {
}

void OpeningStyle::_bind_methods() {
#define BIND_OPENING_PROPERTY(name, type, ...)                                 \
	ClassDB::bind_method(                                                      \
			D_METHOD("set_" #name, "value"), &OpeningStyle::set_##name);       \
	ClassDB::bind_method(D_METHOD("get_" #name), &OpeningStyle::get_##name);   \
	ADD_PROPERTY(                                                              \
			PropertyInfo(Variant::type, #name __VA_OPT__(, ) __VA_ARGS__),     \
			"set_" #name,                                                      \
			"get_" #name)
	BIND_OPENING_PROPERTY(has_panel, BOOL);
	BIND_OPENING_PROPERTY(draw_mode, INT, PROPERTY_HINT_ENUM, "Painted,Framed");
	BIND_OPENING_PROPERTY(
			frame_uv_mode, INT, PROPERTY_HINT_ENUM, "Repeating,Normalized");
	BIND_OPENING_PROPERTY(opening_failure_policy,
			INT,
			PROPERTY_HINT_ENUM,
			"Skip Cutout,Use Painted Fallback");

	ADD_GROUP("Fit", "");
	BIND_OPENING_PROPERTY(preferred_width, FLOAT);
	BIND_OPENING_PROPERTY(height, FLOAT);
	BIND_OPENING_PROPERTY(bottom_elevation, FLOAT);
	BIND_OPENING_PROPERTY(min_wall_above, FLOAT);

	ADD_GROUP("Frame and Inset", "");
	BIND_OPENING_PROPERTY(frame_width, FLOAT);
	BIND_OPENING_PROPERTY(frame_front_z, FLOAT);
	BIND_OPENING_PROPERTY(frame_back_z, FLOAT);
	BIND_OPENING_PROPERTY(has_inset_z, BOOL);
	BIND_OPENING_PROPERTY(inset_z, FLOAT);

	ADD_GROUP("Board", "board_");
	BIND_OPENING_PROPERTY(board_enabled, BOOL);
	BIND_OPENING_PROPERTY(board_width, FLOAT);
	BIND_OPENING_PROPERTY(board_depth, FLOAT);
	BIND_OPENING_PROPERTY(board_start, VECTOR2);
	BIND_OPENING_PROPERTY(board_end, VECTOR2);
	BIND_OPENING_PROPERTY(board_start_overhang, FLOAT);
	BIND_OPENING_PROPERTY(board_end_overhang, FLOAT);

#undef BIND_OPENING_PROPERTY
}

void OpeningStyle::set_has_panel(bool value) {
	set_value(style_snapshot.panel_style.has_panel, value);
}

bool OpeningStyle::get_has_panel() const {
	return style_snapshot.panel_style.has_panel;
}

void OpeningStyle::set_draw_mode(int value) {
	set_value(style_snapshot.panel_style.draw_mode,
			static_cast<OpeningDrawMode>(value));
}

int OpeningStyle::get_draw_mode() const {
	return static_cast<int>(style_snapshot.panel_style.draw_mode);
}

void OpeningStyle::set_frame_uv_mode(int value) {
	set_value(style_snapshot.panel_style.frame_style.uv_mode,
			static_cast<UVProjectionMode>(value));
}

int OpeningStyle::get_frame_uv_mode() const {
	return static_cast<int>(style_snapshot.panel_style.frame_style.uv_mode);
}

void OpeningStyle::set_opening_failure_policy(int value) {
	set_value(style_snapshot.failure_policy,
			static_cast<OpeningFailurePolicy>(value));
}

int OpeningStyle::get_opening_failure_policy() const {
	return static_cast<int>(style_snapshot.failure_policy);
}

void OpeningStyle::set_preferred_width(real_t value) {
	set_value(style_snapshot.fit_style.preferred_width, value);
}

real_t OpeningStyle::get_preferred_width() const {
	return style_snapshot.fit_style.preferred_width;
}

void OpeningStyle::set_height(real_t value) {
	set_value(style_snapshot.fit_style.height, value);
}

real_t OpeningStyle::get_height() const {
	return style_snapshot.fit_style.height;
}

void OpeningStyle::set_bottom_elevation(real_t value) {
	set_value(style_snapshot.fit_style.bottom_elevation, value);
}

real_t OpeningStyle::get_bottom_elevation() const {
	return style_snapshot.fit_style.bottom_elevation;
}

void OpeningStyle::set_min_wall_above(real_t value) {
	set_value(style_snapshot.fit_style.min_wall_above, value);
}

real_t OpeningStyle::get_min_wall_above() const {
	return style_snapshot.fit_style.min_wall_above;
}

void OpeningStyle::set_frame_width(real_t value) {
	set_value(style_snapshot.panel_style.frame_style.width, value);
}

real_t OpeningStyle::get_frame_width() const {
	return style_snapshot.panel_style.frame_style.width;
}

void OpeningStyle::set_frame_front_z(real_t value) {
	set_value(style_snapshot.panel_style.frame_style.front_z, value);
}

real_t OpeningStyle::get_frame_front_z() const {
	return style_snapshot.panel_style.frame_style.front_z;
}

void OpeningStyle::set_frame_back_z(real_t value) {
	set_value(style_snapshot.panel_style.frame_style.back_z, value);
}

real_t OpeningStyle::get_frame_back_z() const {
	return style_snapshot.panel_style.frame_style.back_z;
}

void OpeningStyle::set_has_inset_z(bool value) {
	set_value(has_inset_z, value);
}

bool OpeningStyle::get_has_inset_z() const {
	return has_inset_z;
}

void OpeningStyle::set_inset_z(real_t value) {
	set_value(inset_z, value);
}

real_t OpeningStyle::get_inset_z() const {
	return inset_z;
}

void OpeningStyle::set_board_enabled(bool value) {
	set_value(style_snapshot.is_boarded, value);
}

bool OpeningStyle::get_board_enabled() const {
	return style_snapshot.is_boarded;
}

void OpeningStyle::set_board_width(real_t value) {
	set_value(style_snapshot.board_style.width, value);
}

real_t OpeningStyle::get_board_width() const {
	return style_snapshot.board_style.width;
}

void OpeningStyle::set_board_depth(real_t value) {
	set_value(style_snapshot.board_style.depth, value);
}

real_t OpeningStyle::get_board_depth() const {
	return style_snapshot.board_style.depth;
}

void OpeningStyle::set_board_start(const Vector2 &value) {
	set_value(style_snapshot.board_style.start, value);
}

Vector2 OpeningStyle::get_board_start() const {
	return style_snapshot.board_style.start;
}

void OpeningStyle::set_board_end(const Vector2 &value) {
	set_value(style_snapshot.board_style.end, value);
}

Vector2 OpeningStyle::get_board_end() const {
	return style_snapshot.board_style.end;
}

void OpeningStyle::set_board_start_overhang(real_t value) {
	set_value(style_snapshot.board_style.start_overhang, value);
}

real_t OpeningStyle::get_board_start_overhang() const {
	return style_snapshot.board_style.start_overhang;
}

void OpeningStyle::set_board_end_overhang(real_t value) {
	set_value(style_snapshot.board_style.end_overhang, value);
}

real_t OpeningStyle::get_board_end_overhang() const {
	return style_snapshot.board_style.end_overhang;
}

OpeningStyleSnapshot OpeningStyle::basic_snapshot() const {
	OpeningStyleSnapshot snapshot = style_snapshot;
	auto &panel = snapshot.panel_style;
	const bool emits_panel = panel.draw_mode == OpeningDrawMode::Painted ||
			panel.has_panel;
	panel.inset_z = has_inset_z && emits_panel ? std::optional{ inset_z }
											   : std::nullopt;
	return snapshot;
}

} // namespace octopath_gond::building

#ifndef OCTOPATH_GOND_OPENING_STYLE_H
#define OCTOPATH_GOND_OPENING_STYLE_H

#include "generators/building/model/opening_style_snapshot.h"

#include <godot_cpp/classes/resource.hpp>

namespace octopath_gond::building {

/// Common geometry and finish-independent details for doors and windows.
class OpeningStyle : public godot::Resource {
	GDCLASS(OpeningStyle, godot::Resource)

private:
	// The stored number and its presence survive serialization independently.
	bool has_inset_z;
	godot::real_t inset_z;

protected:
	OpeningStyleSnapshot style_snapshot;

	/// Includes the inset only when enabled and the selected mode emits a
	/// panel.
	[[nodiscard]] OpeningStyleSnapshot basic_snapshot() const;

	/// Updates a stored value and emits changed only when it differs.
	template <typename T> void set_value(T &property, const T &value) {
		if (property != value) {
			property = value;
			emit_changed();
		}
	}

	/// Registers this class's bindings with Godot.
	static void _bind_methods();

public:
	/// Initializes the style with its default opening settings.
	OpeningStyle();

	/// Sets the opening draw mode.
	void set_draw_mode(int value);
	/// Returns the opening draw mode.
	[[nodiscard]] int get_draw_mode() const;

	/// Sets the frame UV projection mode.
	void set_frame_uv_mode(int value);
	/// Returns the frame UV projection mode.
	[[nodiscard]] int get_frame_uv_mode() const;

	/// Sets the opening failure policy.
	void set_opening_failure_policy(int value);
	/// Returns the opening failure policy.
	[[nodiscard]] int get_opening_failure_policy() const;

	/// Sets the preferred opening width.
	void set_preferred_width(godot::real_t value);
	/// Returns the preferred opening width.
	[[nodiscard]] godot::real_t get_preferred_width() const;

	/// Sets the opening height.
	void set_height(godot::real_t value);
	/// Returns the opening height.
	[[nodiscard]] godot::real_t get_height() const;

	/// Sets the cutout bottom elevation relative to the facade base.
	void set_bottom_elevation(godot::real_t value);
	/// Returns the cutout bottom elevation relative to the facade base.
	[[nodiscard]] godot::real_t get_bottom_elevation() const;

	/// Sets the minimum wall above the opening.
	void set_min_wall_above(godot::real_t value);
	/// Returns the minimum wall above the opening.
	[[nodiscard]] godot::real_t get_min_wall_above() const;

	/// Sets the frame width.
	void set_frame_width(godot::real_t value);
	/// Returns the frame width.
	[[nodiscard]] godot::real_t get_frame_width() const;

	/// Sets the frame front depth relative to the facade exterior.
	void set_frame_front_z(godot::real_t value);
	/// Returns the frame front depth relative to the facade exterior.
	[[nodiscard]] godot::real_t get_frame_front_z() const;

	/// Sets the frame back depth relative to the facade exterior.
	void set_frame_back_z(godot::real_t value);
	/// Returns the frame back depth relative to the facade exterior.
	[[nodiscard]] godot::real_t get_frame_back_z() const;

	/// Controls solid panel emission for framed openings.
	void set_has_panel(bool value);
	/// Returns whether a framed opening emits a solid panel.
	bool get_has_panel() const;

	/// Sets whether the stored panel inset depth is used.
	void set_has_inset_z(bool value);
	/// Returns whether the inset is enabled for painted openings and framed
	/// openings with a panel.
	[[nodiscard]] bool get_has_inset_z() const;

	/// Sets the stored panel inset depth relative to the facade exterior.
	void set_inset_z(godot::real_t value);
	/// Returns the stored panel inset depth relative to the facade exterior.
	[[nodiscard]] godot::real_t get_inset_z() const;

	/// Sets whether the opening has a board.
	void set_board_enabled(bool value);
	/// Returns whether the opening has a board.
	[[nodiscard]] bool get_board_enabled() const;

	/// Sets the board width.
	void set_board_width(godot::real_t value);
	/// Returns the board width.
	[[nodiscard]] godot::real_t get_board_width() const;

	/// Sets the board depth.
	void set_board_depth(godot::real_t value);
	/// Returns the board depth.
	[[nodiscard]] godot::real_t get_board_depth() const;

	/// Sets the board start fastening point in normalized opening coordinates.
	void set_board_start(const godot::Vector2 &value);
	/// Returns the board start fastening point in normalized opening
	/// coordinates.
	[[nodiscard]] godot::Vector2 get_board_start() const;

	/// Sets the board end fastening point in normalized opening coordinates.
	void set_board_end(const godot::Vector2 &value);
	/// Returns the board end fastening point in normalized opening coordinates.
	[[nodiscard]] godot::Vector2 get_board_end() const;

	/// Sets the board overhang beyond the start point.
	void set_board_start_overhang(godot::real_t value);
	/// Returns the board overhang beyond the start point.
	[[nodiscard]] godot::real_t get_board_start_overhang() const;

	/// Sets the board overhang beyond the end point.
	void set_board_end_overhang(godot::real_t value);
	/// Returns the board overhang beyond the end point.
	[[nodiscard]] godot::real_t get_board_end_overhang() const;
};

} // namespace octopath_gond::building

#endif

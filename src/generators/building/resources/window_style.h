#ifndef OCTOPATH_GOND_WINDOW_STYLE_H
#define OCTOPATH_GOND_WINDOW_STYLE_H

#include "opening_style.h"

namespace octopath_gond::building {

/// Window opening defaults with a sill, lattice, and shutters.
class WindowStyle : public OpeningStyle {
	GDCLASS(WindowStyle, OpeningStyle)

private:
	godot::real_t min_width;
	bool sill_enabled;
	OpeningBaseMemberStyle sill;
	OpeningLatticeStyle lattice;
	bool has_shutter;
	OpeningShutterStyle shutters;

protected:
	/// Registers this class's Godot properties and accessors.
	static void _bind_methods();

public:
	/// Initializes the window opening defaults.
	WindowStyle();

	/// Captures shared and type-specific settings for generation.
	[[nodiscard]] WindowStyleSnapshot to_snapshot() const;

	/// Sets the minimum fitted window width.
	void set_min_width(godot::real_t value);
	/// Returns the minimum fitted window width.
	[[nodiscard]] godot::real_t get_min_width() const;

	/// Sets the number of vertical lattice bars.
	void set_vertical_bars(int value);
	/// Returns the number of vertical lattice bars.
	[[nodiscard]] int get_vertical_bars() const;

	/// Sets the number of horizontal lattice bars.
	void set_horizontal_bars(int value);
	/// Returns the number of horizontal lattice bars.
	[[nodiscard]] int get_horizontal_bars() const;

	/// Sets the lattice bar width.
	void set_bar_width(godot::real_t value);
	/// Returns the lattice bar width.
	[[nodiscard]] godot::real_t get_bar_width() const;

	/// Sets the lattice bar depth.
	void set_bar_depth(godot::real_t value);
	/// Returns the lattice bar depth.
	[[nodiscard]] godot::real_t get_bar_depth() const;

	/// Sets the lattice offset forward from the frame midpoint.
	void set_lattice_offset_z(godot::real_t value);
	/// Returns the lattice offset forward from the frame midpoint.
	[[nodiscard]] godot::real_t get_lattice_offset_z() const;

	/// Sets whether to build a window sill.
	void set_sill_enabled(bool value);
	/// Returns whether to build a window sill.
	[[nodiscard]] bool get_sill_enabled() const;

	/// Sets the total extra sill width split across both ends.
	void set_sill_width_allowance(godot::real_t value);
	/// Returns the total extra sill width split across both ends.
	[[nodiscard]] godot::real_t get_sill_width_allowance() const;

	/// Sets the sill block height.
	void set_sill_height(godot::real_t value);
	/// Returns the sill block height.
	[[nodiscard]] godot::real_t get_sill_height() const;

	/// Sets the sill block depth.
	void set_sill_depth(godot::real_t value);
	/// Returns the sill block depth.
	[[nodiscard]] godot::real_t get_sill_depth() const;

	/// Sets the sill center depth relative to the facade exterior.
	void set_sill_center_z(godot::real_t value);
	/// Returns the sill center depth relative to the facade exterior.
	[[nodiscard]] godot::real_t get_sill_center_z() const;

	/// Sets whether window shutters are requested.
	void set_has_shutter(bool value);
	/// Returns whether window shutters are requested.
	[[nodiscard]] bool get_has_shutter() const;

	/// Sets the shutter opening angle in degrees.
	void set_shutter_opening_angle(godot::real_t value);
	/// Returns the authored shutter angle in degrees. Generation limits finite
	/// angles to [0, 180].
	[[nodiscard]] godot::real_t get_shutter_opening_angle() const;

	/// Sets the shutter leaf depth.
	void set_shutter_depth(godot::real_t value);
	/// Returns the shutter leaf depth.
	[[nodiscard]] godot::real_t get_shutter_depth() const;

	/// Sets the gap between closed shutter leaves.
	void set_shutter_center_gap(godot::real_t value);
	/// Returns the gap between closed shutter leaves.
	[[nodiscard]] godot::real_t get_shutter_center_gap() const;

	/// Sets the shutter mounting clearance from the opening mounting plane.
	void set_shutter_wall_clearance(godot::real_t value);
	/// Returns the shutter mounting clearance from the opening mounting plane.
	[[nodiscard]] godot::real_t get_shutter_wall_clearance() const;

	/// Controls whether each shutter has two fixed hinge brackets.
	void set_has_shutter_hinge_brackets(bool value);
	/// Returns whether each shutter has two fixed hinge brackets.
	[[nodiscard]] bool get_has_shutter_hinge_brackets() const;
	/// Sets bracket width, height, and depth in world units.
	void set_shutter_hinge_bracket_size(const godot::Vector3 &value);
	/// Returns bracket width, height, and depth in world units.
	[[nodiscard]] godot::Vector3 get_shutter_hinge_bracket_size() const;
};

} // namespace octopath_gond::building

#endif

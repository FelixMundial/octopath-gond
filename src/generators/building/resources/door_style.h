#ifndef OCTOPATH_GOND_DOOR_STYLE_H
#define OCTOPATH_GOND_DOOR_STYLE_H

#include "opening_style.h"

namespace octopath_gond::building {

/// Door opening defaults and a configurable threshold.
class DoorStyle : public OpeningStyle {
	GDCLASS(DoorStyle, OpeningStyle)

private:
	bool threshold_enabled;
	OpeningBaseMemberStyle threshold;

protected:
	/// Registers this class's Godot properties and accessors.
	static void _bind_methods();

public:
	/// Initializes the door opening defaults.
	DoorStyle();

	/// Captures shared and type-specific settings for generation.
	[[nodiscard]] DoorStyleSnapshot to_snapshot() const;

	/// Sets whether to build a door threshold.
	void set_threshold_enabled(bool value);
	/// Returns whether to build a door threshold.
	[[nodiscard]] bool get_threshold_enabled() const;

	/// Sets the total extra threshold width split across both ends.
	void set_threshold_width_allowance(godot::real_t value);
	/// Returns the total extra threshold width split across both ends.
	[[nodiscard]] godot::real_t get_threshold_width_allowance() const;

	/// Sets the threshold block height.
	void set_threshold_height(godot::real_t value);
	/// Returns the threshold block height.
	[[nodiscard]] godot::real_t get_threshold_height() const;

	/// Sets the threshold block depth.
	void set_threshold_depth(godot::real_t value);
	/// Returns the threshold block depth.
	[[nodiscard]] godot::real_t get_threshold_depth() const;

	/// Sets the threshold center depth relative to the facade exterior.
	void set_threshold_center_z(godot::real_t value);
	/// Returns the threshold center depth relative to the facade exterior.
	[[nodiscard]] godot::real_t get_threshold_center_z() const;
};

} // namespace octopath_gond::building

#endif

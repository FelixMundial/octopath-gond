#ifndef OCTOPATH_GOND_FACADE_STYLE_H
#define OCTOPATH_GOND_FACADE_STYLE_H

#include "door_style.h"
#include "generators/building/model/building_style_snapshot.h"
#include "window_style.h"

#include <godot_cpp/classes/resource.hpp>

namespace octopath_gond::building {

/// Reusable façade geometry, opening layout, and opening styles.
class FacadeStyle : public godot::Resource {
	GDCLASS(FacadeStyle, godot::Resource)

private:
	godot::real_t wall_height;
	godot::real_t wall_thickness;
	FacadeTimberStyle facade_timbers;
	CornerPostStyle corner_posts;
	OpeningLayoutStyle opening_layout_style;
	godot::Ref<DoorStyle> door_style;
	godot::Ref<WindowStyle> window_style;

protected:
	/// Registers the Resource's properties and accessors with Godot.
	static void _bind_methods();

public:
	/// Initializes the Resource with its authored defaults.
	FacadeStyle();
	/// Sets the wall height.
	/// Exterior wall height above the floor.
	void set_wall_height(godot::real_t value);
	/// Returns the wall height.
	[[nodiscard]] godot::real_t get_wall_height() const;
	/// Sets the wall thickness.
	void set_wall_thickness(godot::real_t value);
	/// Returns the wall thickness.
	[[nodiscard]] godot::real_t get_wall_thickness() const;
	/// Sets whether the timber enabled setting is active.
	/// Enables the upper rail and permits the optional lower rail. The upper
	/// rail height can be set explicitly or aligned to the wall top.
	void set_timber_enabled(bool value);
	/// Returns whether the timber enabled setting is active.
	[[nodiscard]] bool get_timber_enabled() const;
	/// Sets whether the timber lower rail enabled setting is active.
	/// Adds the lower rail when façade timbers are enabled.
	void set_timber_lower_rail_enabled(bool value);
	/// Returns whether the timber lower rail enabled setting is active.
	[[nodiscard]] bool get_timber_lower_rail_enabled() const;
	/// Sets the timber upper rail height.
	/// Upper rail center height above the floor in world units. Use -1 to align
	/// the rail’s top edge with the wall top.
	void set_timber_upper_rail_height(godot::real_t value);
	/// Returns the timber upper rail height.
	[[nodiscard]] godot::real_t get_timber_upper_rail_height() const;
	/// Sets the timber lower rail height.
	/// Lower rail center height above the floor in world units. Defaults to
	/// 0.50.
	void set_timber_lower_rail_height(godot::real_t value);
	/// Returns the timber lower rail height.
	[[nodiscard]] godot::real_t get_timber_lower_rail_height() const;
	/// Sets the timber rail width.
	/// Vertical width of each rail, in world units.
	void set_timber_rail_width(godot::real_t value);
	/// Returns the timber rail width.
	[[nodiscard]] godot::real_t get_timber_rail_width() const;
	/// Sets the timber projection.
	/// Projection outward from the exterior wall, in world units.
	void set_timber_projection(godot::real_t value);
	/// Returns the timber projection.
	[[nodiscard]] godot::real_t get_timber_projection() const;
	/// Sets whether the corner post enabled setting is active.
	/// Enables a post at each exterior façade corner.
	void set_corner_post_enabled(bool value);
	/// Returns whether the corner post enabled setting is active.
	[[nodiscard]] bool get_corner_post_enabled() const;
	/// Sets the corner post shape.
	/// Shape of the shaft. Rectangular is 0 and Cylindrical is 1.
	void set_corner_post_shape(int value);
	/// Returns the corner post shape.
	[[nodiscard]] int get_corner_post_shape() const;
	/// Sets the corner post size.
	/// Rectangular shaft width and depth in metres along the building axes.
	void set_corner_post_size(const godot::Vector2 &value);
	/// Returns the corner post size.
	[[nodiscard]] godot::Vector2 get_corner_post_size() const;
	/// Sets the corner post diameter.
	/// Diameter of a cylindrical shaft in metres.
	void set_corner_post_diameter(godot::real_t value);
	/// Returns the corner post diameter.
	[[nodiscard]] godot::real_t get_corner_post_diameter() const;
	/// Sets the corner post projection.
	/// Projection beyond both exterior wall planes in metres. Zero aligns the
	/// outermost points with the wall faces. Automatic placement (-1) uses zero
	/// for rectangular shafts and half the diameter for cylindrical shafts.
	/// Positive values may extend up to half the smaller shaft dimension.
	void set_corner_post_projection(godot::real_t value);
	/// Returns the corner post projection.
	[[nodiscard]] godot::real_t get_corner_post_projection() const;
	/// Sets whether the corner post base enabled setting is active.
	/// Enables a separate base under each shaft.
	void set_corner_post_base_enabled(bool value);
	/// Returns whether the corner post base enabled setting is active.
	[[nodiscard]] bool get_corner_post_base_enabled() const;
	/// Sets the corner post base shape.
	/// Shape of the base, independent of the shaft shape. Rectangular is 0 and
	/// Cylindrical is 1.
	void set_corner_post_base_shape(int value);
	/// Returns the corner post base shape.
	[[nodiscard]] int get_corner_post_base_shape() const;
	/// Sets the corner post base size.
	/// Rectangular base width and depth in metres.
	void set_corner_post_base_size(const godot::Vector2 &value);
	/// Returns the corner post base size.
	[[nodiscard]] godot::Vector2 get_corner_post_base_size() const;
	/// Sets the corner post base diameter.
	/// Diameter of a cylindrical base in metres.
	void set_corner_post_base_diameter(godot::real_t value);
	/// Returns the corner post base diameter.
	[[nodiscard]] godot::real_t get_corner_post_base_diameter() const;
	/// Sets the corner post base height.
	/// Height of the base above the top of the foundation in metres.
	void set_corner_post_base_height(godot::real_t value);
	/// Returns the corner post base height.
	[[nodiscard]] godot::real_t get_corner_post_base_height() const;

	/// Sets the door opening style.
	void set_door(const godot::Ref<DoorStyle> &value);
	/// Returns the door opening style.
	[[nodiscard]] godot::Ref<DoorStyle> get_door() const;

	/// Sets the window opening style.
	void set_window(const godot::Ref<WindowStyle> &value);
	/// Returns the window opening style.
	[[nodiscard]] godot::Ref<WindowStyle> get_window() const;

	/// Sets the facade corner margin.
	/// Minimum horizontal clearance from each façade corner to a door or window
	/// opening. Corner posts may increase the clearance during generation.
	void set_facade_corner_margin(godot::real_t value);
	/// Returns the facade corner margin.
	[[nodiscard]] godot::real_t get_facade_corner_margin() const;
	/// Sets the door window clearance.
	/// Clearance must be finite and non-negative when windows flank a fitted
	/// entrance.
	void set_door_window_clearance(godot::real_t value);
	/// Clearance must be finite and non-negative when windows flank a fitted
	/// entrance.
	[[nodiscard]] godot::real_t get_door_window_clearance() const;
	/// Sets the windows per wall.
	/// Regular facades and the entrance fallback accept 0 to 256 windows.
	void set_windows_per_wall(int value);
	/// Regular facades and the entrance fallback accept 0 to 256 windows.
	[[nodiscard]] int get_windows_per_wall() const;
	/// Sets the window bay side margin.
	/// Each side margin must be finite and non-negative when windows are
	/// requested.
	void set_window_bay_side_margin(godot::real_t value);
	/// Each side margin must be finite and non-negative when windows are
	/// requested.
	[[nodiscard]] godot::real_t get_window_bay_side_margin() const;
	/// Sets the entrance flanking window count.
	/// Each side of a fitted entrance accepts 0 to 128 windows. This count is
	/// ignored when the entrance does not fit.
	void set_entrance_flanking_window_count(int value);
	/// Each side of a fitted entrance accepts 0 to 128 windows. This count is
	/// ignored when the entrance does not fit.
	[[nodiscard]] int get_entrance_flanking_window_count() const;

	/// Captures the authored settings for generation.
	[[nodiscard]] FacadeStyleSnapshot to_snapshot() const;
};

} // namespace octopath_gond::building

#endif

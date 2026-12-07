#ifndef OCTOPATH_GOND_ROOF_STYLE_H
#define OCTOPATH_GOND_ROOF_STYLE_H

#include "generators/building/model/building_style_snapshot.h"

#include <godot_cpp/classes/resource.hpp>

namespace octopath_gond::building {

/// Reusable roof geometry and settings.
class RoofStyle : public godot::Resource {
	GDCLASS(RoofStyle, godot::Resource)

private:
	RoofStyleSnapshot roof_style;

protected:
	/// Registers the Resource's properties and accessors with Godot.
	static void _bind_methods();

public:
	/// Initializes the Resource with its authored defaults.
	RoofStyle();
	/// Sets the pitch.
	/// Roof pitch in degrees.
	void set_pitch(godot::real_t value);
	/// Returns the pitch.
	[[nodiscard]] godot::real_t get_pitch() const;
	/// Sets the eave overhang.
	/// The horizontal roof extension beyond each eave-side wall. Must be finite
	/// and non-negative and produce a usable roof span. Zero aligns the eaves
	/// with the footprint.
	void set_eave_overhang(godot::real_t value);
	/// Returns the eave overhang.
	[[nodiscard]] godot::real_t get_eave_overhang() const;
	/// Sets the rake overhang.
	/// The horizontal roof extension beyond each gable-end wall. Must be finite
	/// and non-negative and produce a usable roof span. Zero aligns the rake
	/// edges with the footprint.
	void set_rake_overhang(godot::real_t value);
	/// Returns the rake overhang.
	[[nodiscard]] godot::real_t get_rake_overhang() const;
	/// Sets the thickness.
	/// Vertical thickness of the roof shell in metres.
	void set_thickness(godot::real_t value);
	/// Returns the thickness.
	[[nodiscard]] godot::real_t get_thickness() const;
	/// Sets the edge rounded.
	/// Rounds the roof shell at the eaves and rakes, within the configured
	/// overhangs.
	void set_edge_rounded(bool value);
	/// Returns the edge rounded.
	[[nodiscard]] bool get_edge_rounded() const;
	/// Sets the edge automatic radius.
	/// Uses the largest rounded edge radius permitted by the shell thickness
	/// and both overhangs.
	void set_edge_automatic_radius(bool value);
	/// Returns the edge automatic radius.
	[[nodiscard]] bool get_edge_automatic_radius() const;
	/// Sets the edge radius.
	/// Requested radius in metres when automatic sizing is disabled. The
	/// effective radius is capped by the shell thickness and both overhangs.
	/// Zero gives a flat edge.
	void set_edge_radius(godot::real_t value);
	/// Returns the edge radius.
	[[nodiscard]] godot::real_t get_edge_radius() const;

	/// Captures the authored settings for generation.
	[[nodiscard]] RoofStyleSnapshot to_snapshot() const;
};

} // namespace octopath_gond::building

#endif

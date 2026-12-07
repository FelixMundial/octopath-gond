#ifndef OCTOPATH_GOND_ROOF_RESOLVER_H
#define OCTOPATH_GOND_ROOF_RESOLVER_H

#include "diagnostics/diagnostic.h"

#include <array>
#include <godot_cpp/variant/vector3.hpp>
#include <optional>
#include <vector>

namespace octopath_gond::building {

/// Dimensions and elevations used to construct the roof and gables.
struct RoofSpec {
	godot::real_t width;
	godot::real_t depth;
	godot::real_t floor_y;
	godot::real_t wall_top;
	godot::real_t pitch_degrees;
	godot::real_t eave_overhang;
	godot::real_t rake_overhang;
	godot::real_t shell_thickness;
	godot::real_t gable_wall_thickness;
	bool rounded_edges;
	/// A manual requested radius. Empty selects the largest radius that fits.
	std::optional<godot::real_t> requested_edge_radius;
};

/// Shared dimensions of the two gables. The builder mirrors them along Z.
struct GableLayout {
	godot::real_t wall_half_width;
	godot::real_t wall_half_depth;
	godot::real_t wall_top;
	godot::real_t ridge_y;
	godot::real_t wall_thickness;
	godot::real_t uv_origin_y;
};

/// From the front left eave, across the ridge, then back along the right
/// eave and around the rear gable.
using RoofPerimeter = std::array<godot::Vector3, 6>;

/// Rings run from lining to covering. Adjoining slopes and edge bands use
/// the same miter points. A zero effective radius produces a flat edge.
struct ResolvedRoofLayout {
	GableLayout gables;
	godot::real_t slope;
	godot::real_t edge_radius;
	std::vector<RoofPerimeter> rings;
};

/// Fits the edge within both overhangs and resolves all shell and gable
/// dimensions before mesh emission.
[[nodiscard]] diagnostics::Result<ResolvedRoofLayout> resolve_roof_layout(
		const RoofSpec &spec);

} // namespace octopath_gond::building

#endif

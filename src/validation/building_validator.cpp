#include "building_validator.h"

#include "diagnostics/diagnostic.h"
#include "field_validator.h"
#include "generators/building/building_constraints.h"
#include "geometry/predicates.h"
#include "numeric_validator.h"

#include <algorithm>

using godot::real_t;
using godot::Vector2;
using namespace octopath_gond::building;
using namespace octopath_gond::geometry;
using namespace octopath_gond::diagnostics;

namespace octopath_gond::validation {

namespace {

/// Validates timber settings when facade rails are enabled.
Result<void> validate_timbers(const FacadeTimberStyle &style) {
	if (!style.enabled) {
		return {};
	}
	return validate_fields({
			{ "style.facade.timber_upper_rail_height",
					style.upper_height,
					style.upper_height == -1 ||
							is_non_negative_finite(style.upper_height),
					"must be finite and non-negative or -1 for automatic "
					"placement" },
			{ "style.facade.timber_lower_rail_height",
					style.lower_height,
					!style.lower || is_non_negative_finite(style.lower_height),
					"must be finite and non-negative" },
			{ "style.facade.timber_rail_width",
					style.width,
					is_usable_length(style.width),
					"must be a usable positive width" },
			{ "style.facade.timber_projection",
					style.depth,
					is_usable_length(style.depth),
					"must be a usable positive depth" },
	});
}

/// Validates the active footprint dimensions for a post member.
Result<void> validate_post_footprint(
		const CornerPostFootprint &member, CornerPostPart part) {
	const bool shaft = part == CornerPostPart::Shaft;
	switch (member.shape) {
		case CornerPostShape::Rectangular:
			return validate_fields({
					{ shaft ? "style.facade.corner_post_size.x"
							: "style.facade.corner_post_base_size.x",
							member.size.x,
							is_usable_length(member.size.x),
							"must be a usable positive width" },
					{ shaft ? "style.facade.corner_post_size.y"
							: "style.facade.corner_post_base_size.y",
							member.size.y,
							is_usable_length(member.size.y),
							"must be a usable positive depth" },
			});
		case CornerPostShape::Cylindrical:
			return validate_field(
					{ shaft ? "style.facade.corner_post_diameter"
							: "style.facade.corner_post_base_diameter",
							member.diameter,
							is_usable_length(member.diameter),
							"must be a usable positive diameter" });
	}
	return std::unexpected(
			invalid_number(shaft ? "style.facade.corner_post_shape"
								 : "style.facade.corner_post_base_shape",
					static_cast<int>(member.shape),
					"must be Rectangular or Cylindrical"));
}

/// Validates enabled corner post and base settings.
Result<void> validate_corner_posts(const CornerPostStyle &posts) {
	if (!posts.enabled) {
		return {};
	}
	if (const auto shaft = validate_post_footprint(
				posts.shaft, CornerPostPart::Shaft);
			!shaft) {
		return shaft;
	}
	const Vector2 size = posts.shaft.extents();
	const real_t max_projection = std::min(size.x, size.y) * real_t{ 0.5 };
	if (posts.projection != -1 &&
			!is_finite_in_closed_range(posts.projection, 0, max_projection)) {
		return std::unexpected(
				invalid_number("style.facade.corner_post_projection",
						posts.projection,
						"must be automatic (-1) or between zero and half the "
						"smaller shaft dimension"));
	}
	if (!posts.has_base) {
		return {};
	}
	if (const auto base = validate_post_footprint(
				posts.base, CornerPostPart::Base);
			!base) {
		return base;
	}
	return validate_field({ "style.facade.corner_post_base_height",
			posts.base_height,
			is_usable_length(posts.base_height),
			"must be a usable positive height" });
}

/// Validates the facade settings used for generation.
Result<void> validate_facade(const FacadeStyleSnapshot &style) {
	if (const auto height = validate_range("style.facade.wall_height",
				style.wall_height,
				BuildingConstraints::MIN_WALL_HEIGHT,
				BuildingConstraints::MAX_WALL_HEIGHT);
			!height) {
		return height;
	}
	const real_t margin = style.openings.layout_style.facade_corner_margin;
	const auto fields = validate_fields({
			{ "style.facade.wall_thickness",
					style.wall_thickness,
					is_usable_length(style.wall_thickness),
					"must be a usable positive thickness" },
			{ "style.facade.facade_corner_margin",
					margin,
					is_non_negative_finite(margin),
					"must be finite and non-negative" },
	});
	if (!fields) {
		return fields;
	}
	if (const auto timbers = validate_timbers(style.timbers); !timbers) {
		return timbers;
	}
	return validate_corner_posts(style.corner_posts);
}

/// Validates the roof settings used for generation.
Result<void> validate_roof(const RoofStyleSnapshot &style) {
	if (const auto pitch = validate_range("style.roof.pitch",
				style.pitch,
				BuildingConstraints::MIN_ROOF_PITCH,
				BuildingConstraints::MAX_ROOF_PITCH);
			!pitch) {
		return pitch;
	}
	return validate_fields({
			{ "style.roof.eave_overhang",
					style.eave_overhang,
					is_non_negative_finite(style.eave_overhang),
					"must be finite and non-negative" },
			{ "style.roof.rake_overhang",
					style.rake_overhang,
					is_non_negative_finite(style.rake_overhang),
					"must be finite and non-negative" },
			{ "style.roof.thickness",
					style.roof_shell_thickness,
					is_usable_length(style.roof_shell_thickness),
					"must be a usable positive thickness" },
			{ "style.roof.edge_radius",
					style.roof_edge_radius,
					!style.rounded_roof_edges ||
							style.automatic_roof_edge_radius ||
							is_non_negative_finite(style.roof_edge_radius),
					"must be finite and non-negative when set manually" },
	});
}

} // namespace

Result<void> validate_building_inputs(
		const Vector2 &footprint, const BuildingStyleSnapshot &style) {
	if (const auto valid = validate_range("footprint_size.x",
				footprint.x,
				BuildingConstraints::MIN_WIDTH,
				BuildingConstraints::MAX_WIDTH);
			!valid) {
		return valid;
	}
	if (const auto valid = validate_range("footprint_size.y",
				footprint.y,
				BuildingConstraints::MIN_DEPTH,
				BuildingConstraints::MAX_DEPTH);
			!valid) {
		return valid;
	}
	if (const auto facade = validate_facade(style.facade_style); !facade) {
		return facade;
	}
	if (const auto roof = validate_roof(style.roof_style); !roof) {
		return roof;
	}
	const auto &slabs = style.slab_style;
	return validate_fields({
			{ "style.foundation.height",
					slabs.foundation_height,
					is_usable_length(slabs.foundation_height),
					"must be a usable positive height" },
			{ "style.floor.thickness",
					slabs.floor_slab_thickness,
					is_usable_length(slabs.floor_slab_thickness),
					"must be a usable positive thickness" },
	});
}

} // namespace octopath_gond::validation

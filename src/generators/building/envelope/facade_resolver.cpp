#include "facade_resolver.h"

#include "corner_post_resolver.h"
#include "generators/building/model/resolved_building_config.h"

#include <godot_cpp/core/math.hpp>

using namespace godot;

namespace octopath_gond::building {

real_t WallSpec::exterior_extension() const {
	return corner_faces == FacadeCornerFaces::ExtendExterior ? thickness
															 : real_t{ 0 };
}

Rect2 WallSpec::exterior_bounds() const {
	const real_t extension = exterior_extension();
	return Rect2(bounds.position.x - extension,
			bounds.position.y,
			bounds.size.x + 2 * extension,
			bounds.size.y);
}

OpeningRegion FacadeLayout::opening_region() const {
	return {
		.facade = placement.name,
		.bounds = wall.bounds,
		.post_inset = corner_posts.opening_inset - wall.exterior_extension(),
		.has_entrance = has_entrance,
	};
}

namespace {

/// The side walls fit between the end walls, but own the exterior end caps.
enum class FacadeSide {
	Front,
	Back,
	Right,
	Left
};

/// Resolves placement, wall dimensions, and corner occlusion for one side.
FacadeLayout resolve_facade(
		const ResolvedBuildingConfig &config, FacadeSide side) {
	const auto &style = config.style_snapshot.facade_style;
	const Vector2 half = config.footprint * real_t{ 0.5 };
	const real_t y = config.floor_y;
	constexpr auto pi = static_cast<real_t>(Math::PI);
	FacadePlacement placement;
	switch (side) {
		case FacadeSide::Front:
			placement = { "FrontFacade", Vector3(0, y, half.y), 0 };
			break;
		case FacadeSide::Back:
			placement = { "BackFacade", Vector3(0, y, -half.y), pi };
			break;
		case FacadeSide::Right:
			placement = { "RightFacade", Vector3(half.x, y, 0), pi / 2 };
			break;
		case FacadeSide::Left:
			placement = { "LeftFacade", Vector3(-half.x, y, 0), -pi / 2 };
			break;
	}
	const bool lateral = side == FacadeSide::Right || side == FacadeSide::Left;
	const real_t span = lateral ? config.side_span : config.footprint.x;
	const real_t exterior_span = lateral ? config.footprint.y
										 : config.footprint.x;
	const auto corner_faces = lateral ? FacadeCornerFaces::ExtendExterior
									  : FacadeCornerFaces::OmitEndCaps;
	return {
		.placement = placement,
		.wall = {
			.bounds = Rect2(-span * real_t{ 0.5 }, 0, span, style.wall_height),
			.thickness = style.wall_thickness,
			.corner_faces = corner_faces,
		},
		.has_entrance = side == FacadeSide::Front,
		.corner_posts = resolve_corner_post_occlusion(
				config.corner_members, lateral, exterior_span, y),
	};
}

} // namespace

std::array<FacadeLayout, 4> resolve_facades(
		const ResolvedBuildingConfig &config) {
	return { resolve_facade(config, FacadeSide::Front),
		resolve_facade(config, FacadeSide::Back),
		resolve_facade(config, FacadeSide::Right),
		resolve_facade(config, FacadeSide::Left) };
}

} // namespace octopath_gond::building

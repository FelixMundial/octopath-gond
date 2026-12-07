#include "wall_builder.h"

#include "diagnostics/diagnostic.h"
#include "geometry/mesh_builder.h"
#include "geometry/predicates.h"
#include "wall_planner.h"

#include <algorithm>
#include <array>
#include <godot_cpp/core/math.hpp>
#include <optional>
#include <utility>
#include <vector>

using namespace godot;
using namespace octopath_gond::geometry;
using namespace octopath_gond::materials;
using namespace octopath_gond::diagnostics;

namespace octopath_gond::building {

namespace {

/// Returns the top of the visible lower course in facade-local coordinates.
real_t bottom_wall_top(const WallSpec &spec, const BottomWallMapping &mapping) {
	const real_t height = std::min(
			(mapping.visible_rows.y - mapping.visible_rows.x) *
					(DEFAULT_TILE_SIZE * mapping.height_per_width),
			spec.bounds.size.y);
	return spec.bounds.position.y +
			(is_usable_length(height) ? height : real_t{ 0 });
}

/// Emits a flush facade face in the shared wall coordinate system.
Result<void> add_wall_front(
		SurfaceTool &st, const Rect2 &bounds, const UVProjection &projection) {
	const Vector2 lower = bounds.position;
	const Vector2 upper = bounds.get_end();
	const std::array points{ Vector3(lower.x, lower.y, 0),
		Vector3(upper.x, lower.y, 0),
		Vector3(upper.x, upper.y, 0),
		Vector3(lower.x, upper.y, 0) };
	return add_face(st, points, projection);
}

/// Clips a wall face against the two posts and their optional bases while
/// retaining the original UV origin for every remaining rectangle. Returns
/// whether any geometry was emitted.
Result<bool> add_clipped_wall_front(SurfaceTool &st,
		const Rect2 &bounds,
		const UVProjection &projection,
		std::span<const Rect2> corner_masks) {
	if (corner_masks.empty()) {
		if (const auto added = add_wall_front(st, bounds, projection); !added) {
			return std::unexpected(added.error());
		}
		return true;
	}

	std::vector<Rect2> visible{ bounds };
	for (const Rect2 &mask : corner_masks) {
		std::vector<Rect2> remaining;
		for (const Rect2 &piece : visible) {
			const Rect2 overlap = piece.intersection(mask);
			if (!overlap.has_area()) {
				remaining.push_back(piece);
				continue;
			}
			const Vector2 a = piece.position;
			const Vector2 b = piece.get_end();
			const Vector2 c = overlap.position;
			const Vector2 d = overlap.get_end();
			const std::array strips{
				Rect2(a.x, a.y, b.x - a.x, c.y - a.y),
				Rect2(a.x, d.y, b.x - a.x, b.y - d.y),
				Rect2(a.x, c.y, c.x - a.x, d.y - c.y),
				Rect2(d.x, c.y, b.x - d.x, d.y - c.y),
			};
			for (const Rect2 &strip : strips) {
				if (has_usable_area(strip)) {
					remaining.push_back(strip);
				}
			}
		}
		visible = std::move(remaining);
	}
	for (const Rect2 &piece : visible) {
		if (const auto added = add_wall_front(st, piece, projection); !added) {
			return std::unexpected(added.error());
		}
	}
	return !visible.empty();
}

/// Only sections touching an outer wall end can omit that end cap.
BlockFaces wall_section_faces(const WallSpec &spec, const Rect2 &bounds) {
	if (spec.corner_faces != FacadeCornerFaces::OmitEndCaps) {
		return {};
	}
	return {
		.right = !Math::is_equal_approx(
				bounds.get_end().x, spec.bounds.get_end().x),
		.left = !Math::is_equal_approx(
				bounds.position.x, spec.bounds.position.x),
	};
}

/// Side-wall extensions cover the neighboring end caps without adding volume.
enum class WallSectionKind {
	Solid,
	ExteriorOnly
};

/// Shared emission state for one wall. The lower course is included in the
/// mesh only when some of it survives clipping. Discard both tools on error.
struct WallSurfaces {
	const WallSpec &spec;
	std::span<const Rect2> corner_masks;
	real_t band_top;
	std::optional<UVProjection> bottom_projection;
	Ref<SurfaceTool> main = make_surface_tool();
	Ref<SurfaceTool> bottom = make_surface_tool();
	bool bottom_emitted = false;

	/// Adds one solid or exterior-only section to the shared wall surfaces.
	[[nodiscard]] Result<void> add_section(
			const Rect2 &bounds, WallSectionKind kind = WallSectionKind::Solid);
};

Result<void> WallSurfaces::add_section(
		const Rect2 &bounds, WallSectionKind kind) {
	if (!has_usable_area(bounds)) {
		return std::unexpected(
				invalid_geometry("Wall section", "requires usable bounds"));
	}

	const Vector2 end = bounds.get_end();
	const real_t split = std::min(band_top, end.y);
	const bool has_bottom = bottom_projection &&
			is_usable_length(split - bounds.position.y);
	if (kind == WallSectionKind::Solid) {
		auto faces = wall_section_faces(spec, bounds);
		faces.front = !has_bottom && corner_masks.empty();
		const Vector2 center = bounds.get_center();
		const real_t center_z = -spec.thickness * real_t{ 0.5 };
		const BlockSpec block{
			Transform3D(Basis(), Vector3(center.x, center.y, center_z)),
			Vector3(bounds.size.x, bounds.size.y, spec.thickness),
		};
		const auto added = add_block(*main.ptr(), block, std::nullopt, faces);
		if (!added || faces.front) {
			return added;
		}
	}
	if (has_bottom) {
		const auto lower = add_clipped_wall_front(*bottom.ptr(),
				Rect2(bounds.position,
						Vector2(bounds.size.x, split - bounds.position.y)),
				*bottom_projection,
				corner_masks);
		if (!lower) {
			return std::unexpected(lower.error());
		}
		bottom_emitted |= *lower;
	}
	const real_t upper_start = has_bottom ? split : bounds.position.y;
	if (!is_usable_length(end.y - upper_start)) {
		return {};
	}
	const auto projection = UVProjection::repeating(
			Vector3(), Vector3(1, 0, 0), Vector3(0, -1, 0), DEFAULT_TILE_SIZE);
	if (!projection) {
		return std::unexpected(projection.error());
	}
	const auto upper = add_clipped_wall_front(*main.ptr(),
			Rect2(bounds.position.x,
					upper_start,
					bounds.size.x,
					end.y - upper_start),
			*projection,
			corner_masks);
	if (!upper) {
		return std::unexpected(upper.error());
	}
	return {};
}

/// The solid layout is complete before either surface receives vertices.
Result<void> add_wall_sections(
		WallSurfaces &wall, std::span<const WallSection> sections) {
	for (const auto &section : sections) {
		if (const auto added = wall.add_section(section.bounds); !added) {
			return std::unexpected(added.error().with_context(section.context));
		}
	}
	const Rect2 &wall_bounds = wall.spec.bounds;
	const Vector2 wall_start = wall_bounds.position;
	const Vector2 wall_end = wall_bounds.get_end();
	const real_t extension = wall.spec.exterior_extension();
	if (extension > 0) {
		for (const real_t x : { wall_start.x - extension, wall_end.x }) {
			const auto corner = wall.add_section(
					Rect2(x, wall_start.y, extension, wall_bounds.size.y),
					WallSectionKind::ExteriorOnly);
			if (!corner) {
				return std::unexpected(
						corner.error().with_context("wall corner"));
			}
		}
	}
	return {};
}

} // namespace

Result<Ref<ArrayMesh>> build_wall_mesh(const WallSpec &spec,
		std::span<const Rect2> opening_bounds,
		const Ref<Material> &material,
		const Ref<Material> &bottom_material,
		const BottomWallMapping &bottom_wall,
		std::span<const Rect2> corner_masks) {
	const Rect2 &wall_bounds = spec.bounds;
	if (!is_usable_length(spec.thickness)) {
		return std::unexpected(
				invalid_geometry("Wall thickness", "must be usable"));
	}

	const auto sections = plan_wall_sections(wall_bounds, opening_bounds);
	if (!sections) {
		return std::unexpected(sections.error());
	}

	WallSurfaces wall{
		.spec = spec,
		.corner_masks = corner_masks,
		.band_top = bottom_wall_top(spec, bottom_wall),
		.bottom_projection = std::nullopt,
	};
	if (wall.band_top > wall_bounds.position.y) {
		const real_t vertical_repeat = DEFAULT_TILE_SIZE *
				bottom_wall.height_per_width;
		// Align the last used texture row with the wall base at uniform texel
		// scale.
		const auto projection = UVProjection::repeating(
				Vector3(spec.exterior_bounds().position.x,
						wall_bounds.position.y +
								bottom_wall.visible_rows.y * vertical_repeat,
						0),
				Vector3(1, 0, 0),
				Vector3(0, -1, 0),
				Vector2(DEFAULT_TILE_SIZE, vertical_repeat));
		if (!projection) {
			return std::unexpected(projection.error());
		}
		wall.bottom_projection = *projection;
	}
	if (const auto added = add_wall_sections(wall, *sections); !added) {
		return std::unexpected(added.error());
	}

	const std::array surfaces{ SurfaceSpec{ wall.main, material },
		SurfaceSpec{ wall.bottom, bottom_material } };
	return build_mesh(std::span{ surfaces }.first(wall.bottom_emitted ? 2 : 1));
}

} // namespace octopath_gond::building

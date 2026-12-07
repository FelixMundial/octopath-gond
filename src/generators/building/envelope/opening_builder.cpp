#include "opening_builder.h"

#include "diagnostics/diagnostic.h"
#include "generators/building/building_constraints.h"
#include "geometry/mesh_builder.h"
#include "geometry/pivots.h"
#include "geometry/predicates.h"
#include "geometry/uv_projection.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <vector>

using namespace godot;
using namespace octopath_gond::diagnostics;
using namespace octopath_gond::geometry;
using namespace octopath_gond::materials;

namespace octopath_gond::building {

namespace {

/// Emits the frame members around the resolved panel.
Result<void> add_opening_frame(SurfaceTool &st,
		const ResolvedOpening &opening,
		const OpeningFrameStyle &frame_style) {
	const Rect2 &outer_bounds = opening.outer_bounds;
	const Vector2 center = outer_bounds.get_center();

	const real_t width = frame_style.width;
	const real_t depth = frame_style.front_z - frame_style.back_z;
	const real_t center_z = std::midpoint(
			frame_style.front_z, frame_style.back_z);

	const real_t half_jamb_spacing = (outer_bounds.size.x - width) *
			real_t{ 0.5 };
	const real_t lintel_y = static_cast<real_t>(
			static_cast<double>(outer_bounds.get_end().y) -
			static_cast<double>(width) * 0.5);
	const Vector2 jamb_size(width, outer_bounds.size.y);
	const auto make_frame_member = [center_z, depth](const Vector2 &position,
										   const Vector2 &size) -> BlockSpec {
		return { Transform3D(
						 Basis(), Vector3(position.x, position.y, center_z)),
			Vector3(size.x, size.y, depth) };
	};
	const std::array frame{
		make_frame_member(
				Vector2(center.x - half_jamb_spacing, center.y), jamb_size),
		make_frame_member(
				Vector2(center.x + half_jamb_spacing, center.y), jamb_size),
		make_frame_member(Vector2(center.x, lintel_y),
				Vector2(opening.panel_bounds.size.x, width)),
	};

	std::optional<UVProjection> front_projection;
	if (frame_style.uv_mode == UVProjectionMode::Normalized) {
		const auto projection = UVProjection::normalized_xy(outer_bounds);
		if (!projection) {
			return std::unexpected(projection.error());
		}
		front_projection = *projection;
	}

	return add_blocks(st, frame, front_projection);
}

/// Emits the configured sill or door threshold.
Result<void> add_opening_base_member(SurfaceTool &st, const BlockSpec &base) {
	// Keep this function a simple wrapper for now.
	return add_block(st, base);
}

/// Emits lattice bars in the resolved opening.
Result<void> add_bars(SurfaceTool &st,
		const Rect2 &panel_bounds,
		real_t bar_z,
		const OpeningLatticeStyle &lattice) {
	const int vertical = lattice.vertical_bars;
	const int horizontal = lattice.horizontal_bars;
	if (!BuildingConstraints::supports_bar_counts(vertical, horizontal)) {
		return std::unexpected(
				invalid_geometry("Lattice bar count", "is invalid"));
	}
	const int bar_count = vertical + horizontal;
	if (bar_count == 0) {
		return {};
	}

	const Vector2 lower = panel_bounds.position;
	const Vector2 upper = panel_bounds.get_end();
	if (!is_usable_length(lattice.bar_width) ||
			!is_usable_length(lattice.bar_depth) || !std::isfinite(bar_z)) {
		return std::unexpected(invalid_geometry("Lattice bar",
				"dimensions or depth placement became unusable"));
	}

	std::vector<BlockSpec> block_specs;
	block_specs.reserve(static_cast<std::size_t>(bar_count));
	const auto try_append_bar = [&block_specs, &lattice, bar_z](
										const Vector2 &from,
										const Vector2 &to) {
		const auto block_spec = try_make_beam_between_points(
				from, to, lattice.bar_width, lattice.bar_depth, bar_z);
		if (!block_spec) {
			return false;
		}

		block_specs.push_back(*block_spec);
		return true;
	};

	// Style-dependent lattice bars and crossbars span the inner panel.
	const real_t vertical_slots = static_cast<real_t>(vertical + 1);
	for (int i = 0; i < vertical; ++i) {
		const real_t x = lower.x +
				panel_bounds.size.x * static_cast<real_t>(i + 1) /
						vertical_slots;
		if (!try_append_bar(Vector2(x, lower.y), Vector2(x, upper.y))) {
			return std::unexpected(invalid_geometry("Lattice bar",
					"could not construct a bar between the fitted panel "
					"edges"));
		}
	}

	const real_t horizontal_slots = static_cast<real_t>(horizontal + 1);
	for (int i = 0; i < horizontal; ++i) {
		const real_t y = lower.y +
				panel_bounds.size.y * static_cast<real_t>(i + 1) /
						horizontal_slots;
		if (!try_append_bar(Vector2(lower.x, y), Vector2(upper.x, y))) {
			return std::unexpected(invalid_geometry("Lattice bar",
					"could not construct a bar between the fitted panel "
					"edges"));
		}
	}

	return add_blocks(st, block_specs);
}

/// Adds the frame, optional sill or threshold, and lattice for a framed
/// opening.
Result<void> add_opening_panel_parts(SurfaceTool &st,
		const ResolvedOpening &opening,
		const ResolvedOpeningFrame &frame) {
	if (const auto frame_added = add_opening_frame(st, opening, frame.style);
			!frame_added) {
		return std::unexpected(frame_added.error().with_context("frame"));
	}

	if (frame.base_member) {
		if (const auto base = add_opening_base_member(st, *frame.base_member);
				!base) {
			return std::unexpected(base.error().with_context(
					opening.type == OpeningType::Door ? "threshold" : "sill"));
		}
	}
	if (frame.lattice) {
		const real_t bar_z = std::midpoint(
									 frame.style.front_z, frame.style.back_z) +
				frame.lattice->offset_z;
		if (const auto bars = add_bars(
					st, opening.panel_bounds, bar_z, *frame.lattice);
				!bars) {
			return std::unexpected(bars.error().with_context("lattice"));
		}
	}

	return {};
}

/// Adds a board spanning the configured fastening points and overhangs.
Result<void> add_board(SurfaceTool &st,
		const ResolvedOpening &opening,
		const OpeningBoardStyle &board) {
	const Rect2 &outer_bounds = opening.outer_bounds;

	const Vector2 start = outer_bounds.position +
			outer_bounds.size * board.start;
	const Vector2 end = outer_bounds.position + outer_bounds.size * board.end;
	const Vector2 delta = end - start;
	const real_t length = delta.length();
	if (!is_usable_length(length)) {
		return std::unexpected(invalid_geometry("Fitted board fastening points",
				"do not have usable separation"));
	}

	const Vector2 direction = delta / length;
	// Place the back face against the selected mounting plane.
	const real_t board_center_z = static_cast<real_t>(
			static_cast<double>(opening.mounting_z()) +
			static_cast<double>(board.depth) * 0.5);
	const auto block_spec = try_make_beam_between_points(
			start - direction * board.start_overhang,
			end + direction * board.end_overhang,
			board.width,
			board.depth,
			board_center_z);
	if (!block_spec) {
		return std::unexpected(
				invalid_geometry("Fitted board endpoints and overhangs",
						"could not form a usable beam"));
	}

	return add_block(st, *block_spec);
}

/// Builds the panel and optional parts surfaces around the opening pivot.
Result<Ref<ArrayMesh>> build_opening_mesh(
		const ResolvedOpening &opening, const BuildingMaterials &materials) {
	const auto &material = opening.type == OpeningType::Door
			? materials[SurfaceRole::DoorPanel]
			: materials[SurfaceRole::WindowPanel];

	const bool has_parts = opening.frame || opening.boarding;
	const Ref<SurfaceTool> parts_st = has_parts ? make_surface_tool()
												: Ref<SurfaceTool>{};
	const bool has_panel = !opening.frame || opening.frame->has_panel;
	const Ref<SurfaceTool> panel_st = has_panel ? make_surface_tool()
												: Ref<SurfaceTool>{};

	if (opening.frame) {
		if (const auto parts_added = add_opening_panel_parts(
					*parts_st.ptr(), opening, *opening.frame);
				!parts_added) {
			return std::unexpected(parts_added.error());
		}
	}

	// A painted panel covers the whole opening. A framed panel fills the inset.
	if (has_panel) {
		if (const auto panel_added = add_double_sided_quad(
					*panel_st.ptr(), opening.panel_bounds, opening.panel_z);
				!panel_added) {
			return std::unexpected(panel_added.error().with_context("panel"));
		}
	}

	if (opening.boarding) {
		if (const auto board_added = add_board(
					*parts_st.ptr(), opening, *opening.boarding);
				!board_added) {
			return std::unexpected(
					board_added.error().with_context("requested board"));
		}
	}

	const std::array surface_specs{
		SurfaceSpec{ parts_st, materials[SurfaceRole::OpeningParts] },
		SurfaceSpec{ panel_st, material },
	};

	// Rebase vertex positions after UV projection, then attach at the opening's
	// base.
	const Vector3 origin = base_center_on_xy_plane(opening.outer_bounds, 0);
	return build_mesh(std::span{ surface_specs }.subspan(has_parts ? 0 : 1,
							  static_cast<std::size_t>(has_parts) + has_panel),
			origin);
}

} // namespace

Result<OpeningMeshes> build_opening(
		const ResolvedOpening &opening, const BuildingMaterials &materials) {
	const auto mesh_built = build_opening_mesh(opening, materials);
	if (!mesh_built) {
		return std::unexpected(mesh_built.error());
	}

	OpeningMeshes meshes{ .mesh = *mesh_built };

	if (opening.shutters) {
		// A window sill sits below the leaves and does not limit their swing.
		const ShutterMaterials shutter_materials{
			.left = { materials[SurfaceRole::ShutterFace],
					materials.left_shutter_bracket },
			.right = { materials[SurfaceRole::ShutterRightFace],
					materials.right_shutter_bracket },
			.edge = materials[SurfaceRole::ShutterEdge],
		};

		meshes.shutters.emplace(build_shutters(opening.outer_bounds,
				opening.mounting_z(),
				*opening.shutters,
				shutter_materials));
	}

	return meshes;
}

} // namespace octopath_gond::building

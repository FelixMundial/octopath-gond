#include "roof_builder.h"

#include "diagnostics/diagnostic.h"
#include "geometry/mesh_builder.h"
#include "geometry/predicates.h"
#include "roof_resolver.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>
#include <vector>

using namespace godot;
using namespace octopath_gond::geometry;
using namespace octopath_gond::diagnostics;

namespace octopath_gond::building {

namespace {

/// Identifies the front or back gable.
enum class GableSide {
	/// Gable at the front (+Z) end of the building.
	Front,
	/// Gable at the back (-Z) end of the building.
	Back,
};

/// Selects which roof slope supplies the face geometry.
enum class RoofSlopeSide {
	/// Slope on the negative X side.
	Left,
	/// Slope on the positive X side.
	Right
};

/// Upper shell corners and painted eave-strip depth for one slope.
struct RoofSlopeSpec {
	Vector3 ridge_front;
	Vector3 ridge_back;
	Vector3 eave_front;
	Vector3 eave_back;
	RoofSlopeSide side;
	real_t strip_depth;
};

/// Tiles the covering from the ridge. The optional eave strip repeats along
/// the edge and maps its full painted height once in the downslope direction.
Result<void> add_roof_slope(
		SurfaceTool &covering, SurfaceTool &strip, const RoofSlopeSpec &spec) {
	const Vector3 downslope = spec.eave_front - spec.ridge_front;
	const Vector3 axis(0, 0, -1);
	const Vector3 transition = downslope.normalized() * spec.strip_depth;
	const Vector3 seam_front = spec.eave_front - transition;
	const Vector3 seam_back = spec.eave_back - transition;
	std::array covering_points{
		spec.ridge_front, seam_front, seam_back, spec.ridge_back
	};
	if (spec.side == RoofSlopeSide::Left) {
		std::swap(covering_points[1], covering_points[3]);
	}
	const auto added = add_tiled_face(covering,
			covering_points,
			{ .u_axis = axis,
					.v_axis = downslope,
					.origin = spec.ridge_front });
	if (!added || !is_usable_length(spec.strip_depth)) {
		return added;
	}

	const auto projection = UVProjection::repeating(seam_front,
			axis,
			downslope.normalized(),
			Vector2(DEFAULT_TILE_SIZE, spec.strip_depth));
	if (!projection) {
		return std::unexpected(projection.error());
	}
	std::array strip_points{
		seam_front, spec.eave_front, spec.eave_back, seam_back
	};
	if (spec.side == RoofSlopeSide::Left) {
		std::swap(strip_points[1], strip_points[3]);
	}
	return add_face(strip, strip_points, *projection);
}

/// Joins adjacent perimeter rings and keeps UVs continuous across the bands.
/// Normals are shared across the bands of each edge and creased at the miters.
Result<void> add_roof_perimeter(
		SurfaceTool &surface, const ResolvedRoofLayout &layout) {
	const bool rounded = is_usable_length(layout.edge_radius);
	const auto &profile = layout.rings;
	const std::size_t bands = profile.size() - 1;
	const auto &lower = profile.front();
	const auto &upper = profile.back();
	const real_t slope = layout.slope;
	for (std::size_t edge = 0; edge < lower.size(); ++edge) {
		const std::size_t next = (edge + 1) % lower.size();
		if (!rounded) {
			const auto added = add_tiled_face(surface,
					std::array{ lower[edge],
							lower[next],
							upper[next],
							upper[edge] });
			if (!added) {
				return added;
			}
			continue;
		}

		const Vector3 along = (lower[next] - lower[edge]).normalized();
		const bool left = edge == 0 || edge >= 4;
		const Vector3 top_normal =
				Vector3(left ? -slope : slope, 1, 0).normalized();
		std::vector<Vector3> face_normals(bands);
		for (std::size_t band = 0; band < bands; ++band) {
			face_normals[band] =
					along.cross(profile[band + 1][edge] - profile[band][edge])
							.normalized();
		}
		std::vector<QuadStripVertex> first_row(profile.size());
		std::vector<QuadStripVertex> second_row(profile.size());
		real_t v_distance = 0;
		for (std::size_t ring = 0; ring <= bands; ++ring) {
			const Vector3 &start = profile[ring][edge];
			const Vector3 &end = profile[ring][next];
			Vector3 normal = top_normal;
			if (ring == 0) {
				normal = -top_normal;
			} else if (ring < bands) {
				normal = (face_normals[ring - 1] + face_normals[ring])
								 .normalized();
			}

			// U measures along this edge and V decreases from the lining
			// toward the covering by the unfolded distance across the bands.
			const real_t v = -v_distance / DEFAULT_TILE_SIZE;
			first_row[ring] = { end,
				normal,
				Vector2((end - lower[edge]).dot(along) / DEFAULT_TILE_SIZE,
						v) };
			second_row[ring] = { start,
				normal,
				Vector2((start - lower[edge]).dot(along) / DEFAULT_TILE_SIZE,
						v) };
			if (ring < bands) {
				const Vector3 down = along.cross(face_normals[ring]);
				v_distance += (start - profile[ring + 1][edge]).dot(down);
			}
		}
		if (const auto added = add_quad_strip(surface, first_row, second_row);
				!added) {
			return added;
		}
	}
	return {};
}

/// Builds the roof covering, lining and optional upward-facing eave strip.
Result<Ref<ArrayMesh>> build_roof_shell_mesh(
		const ResolvedRoofLayout &layout, const RoofMaterials &materials) {
	const auto &[lf, ridge_f, rf, rb, ridge_b, lb] = layout.rings.front();
	const auto &[ulf, uridge_f, urf, urb, uridge_b, ulb] = layout.rings.back();

	// Match the covering's world repeat along the eave. Use the strip's
	// aspect ratio to keep texels square across the slope when it fits.
	const auto roof_st = make_surface_tool();
	const auto strip_st = make_surface_tool();
	const real_t texture_depth = DEFAULT_TILE_SIZE *
			materials.eave_strip_height_per_width;
	const real_t depth = std::min(
			texture_depth, (urf - uridge_f).length() * real_t{ 0.5 });
	const real_t strip_depth = is_usable_length(depth) ? depth : real_t{ 0 };
	const std::array slopes{
		RoofSlopeSpec{ .ridge_front = uridge_f,
				.ridge_back = uridge_b,
				.eave_front = urf,
				.eave_back = urb,
				.side = RoofSlopeSide::Right,
				.strip_depth = strip_depth },
		RoofSlopeSpec{ .ridge_front = uridge_f,
				.ridge_back = uridge_b,
				.eave_front = ulf,
				.eave_back = ulb,
				.side = RoofSlopeSide::Left,
				.strip_depth = strip_depth },
	};
	for (const RoofSlopeSpec &slope : slopes) {
		if (const auto added = add_roof_slope(
					*roof_st.ptr(), *strip_st.ptr(), slope);
				!added) {
			return std::unexpected(added.error());
		}
	}

	// Underside faces.
	const auto lining_st = make_surface_tool();

	// Right underside.
	if (const auto added = add_tiled_face(
				*lining_st.ptr(), std::array{ ridge_f, ridge_b, rb, rf });
			!added) {
		return std::unexpected(added.error());
	}

	// Left underside.
	if (const auto added = add_tiled_face(
				*lining_st.ptr(), std::array{ ridge_f, lf, lb, ridge_b });
			!added) {
		return std::unexpected(added.error());
	}

	const auto edge_st = make_surface_tool();
	if (const auto perimeter_added = add_roof_perimeter(*edge_st.ptr(), layout);
			!perimeter_added) {
		return std::unexpected(
				perimeter_added.error().with_context("Roof perimeter"));
	}

	std::vector<SurfaceSpec> surfaces{ { roof_st, materials.shell },
		{ lining_st, materials.lining } };
	if (is_usable_length(strip_depth)) {
		surfaces.push_back({ strip_st, materials.eave_strip });
	}
	surfaces.push_back({ edge_st, materials.edge });
	return build_mesh(surfaces);
}

/// Builds a gable wall mesh on the selected side.
Result<Ref<ArrayMesh>> build_gable_mesh(const GableLayout &layout,
		GableSide side,
		const Ref<Material> &wall_material) {
	const auto gable_st = make_surface_tool();
	const real_t direction = side == GableSide::Front ? real_t{ 1 }
													  : real_t{ -1 };
	const real_t z = direction * layout.wall_half_depth;
	const Vector3 wall_uv_origin(0, layout.uv_origin_y, 0);

	// Outer triangle.
	const Vector3 a(-direction * layout.wall_half_width, layout.wall_top, z);

	const Vector3 b(direction * layout.wall_half_width, layout.wall_top, z);

	const Vector3 c(0, layout.ridge_y, z);

	// Inner triangle.
	const Vector3 inward(0, 0, -direction * layout.wall_thickness);

	const Vector3 ai = a + inward;
	const Vector3 bi = b + inward;
	const Vector3 ci = c + inward;

	// Exterior and interior faces.
	if (const auto added = add_tiled_face(*gable_st.ptr(),
				std::array{ a, b, c },
				{ .origin = wall_uv_origin });
			!added) {
		return std::unexpected(added.error());
	}

	if (const auto added = add_tiled_face(*gable_st.ptr(),
				std::array{ bi, ai, ci },
				{ .origin = wall_uv_origin });
			!added) {
		return std::unexpected(added.error());
	}

	// Three connecting edges.
	if (const auto added = add_tiled_face(
				*gable_st.ptr(), std::array{ b, a, ai, bi });
			!added) {
		return std::unexpected(added.error());
	}

	if (const auto added = add_tiled_face(
				*gable_st.ptr(), std::array{ c, b, bi, ci });
			!added) {
		return std::unexpected(added.error());
	}

	if (const auto added = add_tiled_face(
				*gable_st.ptr(), std::array{ a, c, ci, ai });
			!added) {
		return std::unexpected(added.error());
	}

	return build_mesh(std::array{ SurfaceSpec{ gable_st, wall_material } });
}

} // namespace

Result<RoofMeshes> build_roof(
		const ResolvedRoofLayout &layout, const RoofMaterials &materials) {
	if (layout.rings.size() < 2) {
		return std::unexpected(invalid_layout(
				"Roof perimeter", "requires lining and covering rings"));
	}
	const auto shell = build_roof_shell_mesh(layout, materials);
	if (!shell) {
		return std::unexpected(shell.error().in_component("Shell"));
	}

	RoofMeshes meshes;
	meshes.shell = *shell;
	for (std::size_t i = 0; i < meshes.gables.size(); ++i) {
		const GableSide side = i == 0 ? GableSide::Front : GableSide::Back;
		const auto gable_built = build_gable_mesh(
				layout.gables, side, materials.gable);
		if (!gable_built) {
			return std::unexpected(gable_built.error().in_component(
					RoofMeshes::GABLE_NAMES[i]));
		}
		meshes.gables[i] = *gable_built;
	}

	return meshes;
}

} // namespace octopath_gond::building

#include "facade_builder.h"

#include "facade_timber_builder.h"
#include "opening_planner.h"
#include "wall_builder.h"

#include <utility>
#include <vector>

using namespace godot;
using namespace octopath_gond::diagnostics;
using namespace octopath_gond::materials;

namespace octopath_gond::building {

Result<FacadeMeshes> build_facade(const FacadeLayout &layout,
		const FacadeStyleSnapshot &style,
		const BuildingMaterials &materials,
		GenerationDiagnostics &diagnostics) {
	const WallSpec &wall = layout.wall;
	const auto region = layout.opening_region();
	const auto plans = plan_openings(region, style.openings, diagnostics);
	if (!plans) {
		return std::unexpected(plans.error());
	}

	auto openings = build_openings_with_recovery(
			region, *plans, materials, diagnostics);
	std::vector<Rect2> cutouts;
	cutouts.reserve(openings.size());
	for (const auto &opening : openings) {
		cutouts.push_back(opening.bounds);
	}
	const auto wall_mesh = build_wall_mesh(wall,
			cutouts,
			materials[SurfaceRole::ExteriorWall],
			materials[SurfaceRole::BottomWall],
			materials.bottom_wall,
			layout.corner_posts.wall_faces);
	if (!wall_mesh) {
		return std::unexpected(wall_mesh.error().in_component("Wall"));
	}

	Ref<ArrayMesh> timbers;
	if (style.timbers.enabled) {
		auto rail_masks = std::move(cutouts);
		const auto &post_masks = layout.corner_posts.rails;
		rail_masks.insert(
				rail_masks.end(), post_masks.begin(), post_masks.end());
		const auto built = build_facade_timber_mesh(wall.exterior_bounds(),
				rail_masks,
				style.timbers,
				materials[SurfaceRole::FacadeTimber]);
		if (!built) {
			return std::unexpected(built.error().in_component("Timbers"));
		}
		timbers = *built;
	}
	return FacadeMeshes{ *wall_mesh, timbers, std::move(openings) };
}

} // namespace octopath_gond::building

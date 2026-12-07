#include "building_assembly.h"

#include "envelope/corner_post_builder.h"
#include "envelope/facade_assembly.h"
#include "envelope/facade_builder.h"
#include "envelope/facade_resolver.h"
#include "envelope/floor_builder.h"
#include "envelope/roof_builder.h"
#include "envelope/roof_resolver.h"
#include "scene/scene_assembly.h"

#include <godot_cpp/core/memory.hpp>
#include <memory>
#include <optional>

using namespace godot;
using namespace octopath_gond::materials;
using namespace octopath_gond::scene;
using namespace octopath_gond::diagnostics;

namespace octopath_gond::building {

namespace {

/// Builds and attaches the foundation and floor to the candidate root.
Result<void> assemble_slabs(Node3D &root,
		const ResolvedBuildingConfig &config,
		const BuildingMaterials &materials) {
	const auto &style_snapshot = config.style_snapshot;
	const auto &footprint = config.footprint;
	const real_t width = footprint.x;
	const real_t depth = footprint.y;

	const SlabSpec slab_spec{
		.width = width,
		.depth = depth,
		.thickness = style_snapshot.slab_style.foundation_height,
	};
	const auto foundation_built = build_foundation_mesh(
			slab_spec, materials[SurfaceRole::Foundation]);
	if (!foundation_built) {
		return std::unexpected(
				foundation_built.error().in_component("Foundation"));
	}
	if (const auto foundation_attached = attach_mesh(
				root, "Foundation", *foundation_built);
			!foundation_attached) {
		return std::unexpected(
				foundation_attached.error().in_component("Foundation"));
	}

	const SlabSpec floor_spec{
		.width = width,
		.depth = depth,
		.thickness = style_snapshot.slab_style.floor_slab_thickness,
	};
	const auto floor_built = build_floor_mesh(
			floor_spec, materials[SurfaceRole::FloorFinish]);
	if (!floor_built) {
		return std::unexpected(
				floor_built.error().in_component("Interior/Floor"));
	}
	const auto interior_attached = attach_mesh_group(
			root, "Interior", { .position = Vector3(0, config.floor_y, 0) });
	if (!interior_attached) {
		return std::unexpected(
				interior_attached.error().in_component("Interior"));
	}
	if (const auto floor_attached = attach_mesh(**interior_attached,
				"Floor",
				*floor_built,
				{ .scene_owner = &root });
			!floor_attached) {
		return std::unexpected(
				floor_attached.error().in_component("Interior/Floor"));
	}

	return {};
}

/// Builds and attaches each resolved facade, recording recoverable diagnostics.
Result<void> assemble_facades(Node3D &root,
		const ResolvedBuildingConfig &config,
		const BuildingMaterials &materials,
		GenerationDiagnostics &diagnostics) {
	for (const auto &layout : resolve_facades(config)) {
		const auto meshes = build_facade(layout,
				config.style_snapshot.facade_style,
				materials,
				diagnostics);
		if (!meshes) {
			return std::unexpected(
					meshes.error().in_component(layout.placement.name));
		}
		const auto assembled = assemble_facade(
				root, layout.placement, *meshes, diagnostics);
		if (!assembled) {
			return std::unexpected(
					assembled.error().in_component(layout.placement.name));
		}
	}
	return {};
}

/// Builds and attaches each resolved corner-post member.
Result<void> assemble_corner_posts(Node3D &root,
		const ResolvedBuildingConfig &config,
		const BuildingMaterials &materials) {
	for (const auto &member : config.corner_members) {
		const auto role = member.part == CornerPostPart::Shaft
				? SurfaceRole::CornerPost
				: SurfaceRole::CornerPostBase;
		const char *name = member.component_name();
		const auto mesh = build_corner_post_mesh(
				config.footprint, member, materials[role]);
		if (!mesh) {
			return std::unexpected(mesh.error().in_component(name));
		}
		if (const auto attached = attach_mesh(root, name, *mesh); !attached) {
			return std::unexpected(attached.error().in_component(name));
		}
	}
	return {};
}

/// Resolves, builds, and attaches the roof to the candidate root.
Result<void> assemble_roof(Node3D &root,
		const ResolvedBuildingConfig &config,
		const BuildingMaterials &materials) {
	const auto &style_snapshot = config.style_snapshot;
	const RoofSpec roof_spec{
		.width = config.footprint.x,
		.depth = config.footprint.y,
		.floor_y = config.floor_y,
		.wall_top = config.wall_top,
		.pitch_degrees = style_snapshot.roof_style.pitch,
		.eave_overhang = style_snapshot.roof_style.eave_overhang,
		.rake_overhang = style_snapshot.roof_style.rake_overhang,
		.shell_thickness = style_snapshot.roof_style.roof_shell_thickness,
		.gable_wall_thickness = style_snapshot.facade_style.wall_thickness,
		.rounded_edges = style_snapshot.roof_style.rounded_roof_edges,
		.requested_edge_radius =
				style_snapshot.roof_style.automatic_roof_edge_radius
				? std::optional<real_t>{}
				: std::optional{ style_snapshot.roof_style.roof_edge_radius },
	};
	const auto layout = resolve_roof_layout(roof_spec);
	if (!layout) {
		return std::unexpected(layout.error());
	}
	const RoofMaterials roof_materials{
		.shell = materials[SurfaceRole::RoofCovering],
		.lining = materials[SurfaceRole::RoofLining],
		.edge = materials[SurfaceRole::RoofEdge],
		.eave_strip = materials[SurfaceRole::RoofEaveStrip],
		.eave_strip_height_per_width = materials.eave_strip_height_per_width,
		.gable = materials[SurfaceRole::ExteriorWall],
	};
	const auto meshes = build_roof(*layout, roof_materials);
	if (!meshes) {
		return std::unexpected(meshes.error());
	}

	const auto roof_attached = attach_mesh_group(root, "Roof");
	if (!roof_attached) {
		return std::unexpected(roof_attached.error());
	}
	if (const auto shell_attached = attach_mesh(**roof_attached,
				"Shell",
				meshes->shell,
				{ .scene_owner = &root });
			!shell_attached) {
		return std::unexpected(shell_attached.error().in_component("Shell"));
	}
	for (std::size_t i = 0; i < meshes->gables.size(); ++i) {
		if (const auto gable_attached = attach_mesh(**roof_attached,
					RoofMeshes::GABLE_NAMES[i],
					meshes->gables[i],
					{ .scene_owner = &root });
				!gable_attached) {
			return std::unexpected(gable_attached.error().in_component(
					RoofMeshes::GABLE_NAMES[i]));
		}
	}
	return {};
}

} // namespace

Result<Node3D *> assemble_building(const ResolvedBuildingConfig &config,
		const BuildingMaterials &materials,
		GenerationDiagnostics &diagnostics) {
	const auto free_root = [](Node3D *root) {
		memdelete(root);
	};
	std::unique_ptr<Node3D, decltype(free_root)> candidate(
			memnew(Node3D), free_root);
	auto &root = *candidate;
	root.set_name("BuildingPrototype");

	if (const auto slabs = assemble_slabs(root, config, materials); !slabs) {
		return std::unexpected(slabs.error());
	}
	if (const auto facades = assemble_facades(
				root, config, materials, diagnostics);
			!facades) {
		return std::unexpected(facades.error());
	}
	if (const auto posts = assemble_corner_posts(root, config, materials);
			!posts) {
		return std::unexpected(posts.error());
	}
	if (const auto roof = assemble_roof(root, config, materials); !roof) {
		return std::unexpected(roof.error().in_component("Roof"));
	}
	return candidate.release();
}

} // namespace octopath_gond::building

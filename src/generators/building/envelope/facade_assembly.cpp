#include "facade_assembly.h"

#include "facade_builder.h"
#include "geometry/pivots.h"
#include "scene/scene_assembly.h"

#include <godot_cpp/core/memory.hpp>

using namespace godot;
using namespace octopath_gond::geometry;
using namespace octopath_gond::scene;
using namespace octopath_gond::diagnostics;

namespace octopath_gond::building {

namespace {

/// Attaches a shutter hinge and leaf, deleting the hinge if leaf attachment
/// fails.
Result<Node3D *> attach_shutter(
		Node3D &opening_node, const ShutterLeaf &leaf, Node3D *scene_owner) {
	const auto hinge_attached = attach_mesh_group(opening_node,
			leaf.hinge_name,
			{ .position = leaf.hinge_position, .scene_owner = scene_owner });
	if (!hinge_attached) {
		return std::unexpected(
				hinge_attached.error().in_component(leaf.hinge_name));
	}
	(*hinge_attached)->set_rotation(Vector3(0, leaf.hinge_angle, 0));

	if (const auto leaf_attached = attach_mesh(**hinge_attached,
				"Leaf",
				leaf.mesh,
				{ .scene_owner = scene_owner });
			!leaf_attached) {
		memdelete(*hinge_attached);
		return std::unexpected(leaf_attached.error().in_component(
				String(leaf.hinge_name) + "/Leaf"));
	}

	return *hinge_attached;
}

/// Attaches both shutters, removing the first if the second fails.
Result<void> attach_shutters(Node3D &opening_node,
		const ShutterPair &shutters,
		Node3D *scene_owner) {
	const auto left_attached = attach_shutter(
			opening_node, shutters.left, scene_owner);
	if (!left_attached) {
		return std::unexpected(left_attached.error());
	}

	const auto right_attached = attach_shutter(
			opening_node, shutters.right, scene_owner);
	if (!right_attached) {
		memdelete(*left_attached);
		return std::unexpected(right_attached.error());
	}

	// Brackets are siblings of the rotating hinges.
	Node3D *left_bracket = nullptr;
	for (const ShutterLeaf *leaf : { &shutters.left, &shutters.right }) {
		if (leaf->bracket.is_null()) {
			continue;
		}
		const String name = String(leaf->hinge_name) + "HingeBrackets";
		const auto attached = attach_mesh(opening_node,
				StringName(name),
				leaf->bracket,
				{ .scene_owner = scene_owner });
		if (!attached) {
			if (left_bracket) {
				memdelete(left_bracket);
			}
			memdelete(*left_attached);
			memdelete(*right_attached);
			return std::unexpected(attached.error().in_component(name));
		}
		if (leaf == &shutters.left) {
			left_bracket = *attached;
		}
	}
	return {};
}

/// Attach the required mesh before reporting any optional shutter failure.
Result<void> attach_opening(Node3D &facade_node,
		const AcceptedOpening &opening,
		Node3D *scene_owner,
		GenerationDiagnostics &diagnostics) {
	const auto attached = attach_mesh(facade_node,
			opening.name,
			opening.meshes.mesh,
			{ .position = base_center_on_xy_plane(opening.bounds, 0),
					.scene_owner = scene_owner });
	if (!attached) {
		return std::unexpected(attached.error().in_component(opening.name));
	}

	if (opening.meshes.shutters) {
		const auto shutters = opening.meshes.shutters->and_then(
				[&attached, scene_owner](const ShutterPair &pair) {
					return attach_shutters(**attached, pair, scene_owner);
				});
		if (!shutters) {
			const String context = String(facade_node.get_name()) + "/" +
					String(opening.name);
			diagnostics.warn(shutters.error().in_component(context),
					"Kept the opening and omitted the shutter pair.");
		}
	}
	return {};
}

} // namespace

Result<void> assemble_facade(Node3D &root,
		const FacadePlacement &placement,
		const FacadeMeshes &meshes,
		GenerationDiagnostics &diagnostics) {
	const auto facade = attach_mesh_group(
			root, placement.name, { .position = placement.position });
	if (!facade) {
		return std::unexpected(facade.error());
	}
	(*facade)->set_rotation(Vector3(0, placement.yaw, 0));

	if (const auto wall = attach_mesh(
				**facade, "Wall", meshes.wall, { .scene_owner = &root });
			!wall) {
		return std::unexpected(wall.error().in_component("Wall"));
	}
	if (meshes.timbers.is_valid()) {
		const auto timbers = attach_mesh(
				**facade, "Timbers", meshes.timbers, { .scene_owner = &root });
		if (!timbers) {
			return std::unexpected(timbers.error().in_component("Timbers"));
		}
	}

	for (const auto &opening : meshes.openings) {
		if (const auto result = attach_opening(
					**facade, opening, &root, diagnostics);
				!result) {
			return result;
		}
	}
	return {};
}

} // namespace octopath_gond::building

#include "scene_assembly.h"

#include "diagnostics/diagnostic.h"

#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/core/memory.hpp>
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/variant/string_name.hpp>

using namespace godot;
using namespace octopath_gond::diagnostics;

namespace octopath_gond::scene {

namespace {

/// Checks that parent and scene owner are usable and have the required
/// ancestry.
Result<void> validate_attachment(Node3D &parent, const Node3D &owner) {
	if (parent.is_queued_for_deletion()) {
		return std::unexpected(
				attachment_failed("Parent", "is queued for deletion"));
	}
	if (owner.is_queued_for_deletion()) {
		return std::unexpected(
				attachment_failed("Scene owner", "is queued for deletion"));
	}
	if (&owner != &parent && !owner.is_ancestor_of(&parent)) {
		return std::unexpected(attachment_failed(
				"Scene owner", "must be the parent or an ancestor of it"));
	}
	return {};
}

/// Parents and owns a newly allocated child, checking for scene callback
/// changes.
Result<Node3D *> attach_owned_child(
		Node3D &parent, Node3D *child, Node3D &scene_owner) {
	auto *const expected_parent = &parent;
	auto *const expected_owner = &scene_owner;
	const auto child_id = child->get_instance_id();
	const auto owner_id = scene_owner.get_instance_id();
	parent.add_child(child);
	// An in-tree parent can run callbacks during add_child().
	if (ObjectDB::get_instance(child_id) != child) {
		return std::unexpected(
				attachment_failed("Child", "was freed during attachment"));
	}
	if (child->get_parent() != expected_parent) {
		memdelete(child);
		return std::unexpected(attachment_failed(
				"Child", "did not retain the requested parent"));
	}
	if (ObjectDB::get_instance(owner_id) != expected_owner ||
			expected_owner->is_queued_for_deletion()) {
		memdelete(child);
		return std::unexpected(attachment_failed(
				"Scene owner", "became invalid during attachment"));
	}
	child->set_owner(expected_owner);
	if (child->get_owner() != expected_owner ||
			child->is_queued_for_deletion()) {
		memdelete(child);
		return std::unexpected(attachment_failed("Child",
				"did not retain the scene owner or was queued for deletion"));
	}

	return child;
}

} // namespace

Result<Node3D *> attach_mesh(Node3D &parent,
		const StringName &name,
		const Ref<Mesh> &mesh,
		const AttachmentOptions &options) {
	Node3D &owner = options.scene_owner ? *options.scene_owner : parent;
	if (mesh.is_null()) {
		return std::unexpected(attachment_failed("Mesh", "is missing"));
	}
	if (const auto valid = validate_attachment(parent, owner); !valid) {
		return std::unexpected(valid.error());
	}

	auto *mesh_instance = memnew(MeshInstance3D);

	mesh_instance->set_name(name);
	mesh_instance->set_mesh(mesh);
	mesh_instance->set_position(options.position);

	return attach_owned_child(parent, mesh_instance, owner);
}

Result<Node3D *> attach_mesh_group(Node3D &parent,
		const StringName &name,
		const AttachmentOptions &options) {
	Node3D &owner = options.scene_owner ? *options.scene_owner : parent;
	if (const auto valid = validate_attachment(parent, owner); !valid) {
		return std::unexpected(valid.error());
	}
	auto *group = memnew(Node3D);

	group->set_name(name);
	group->set_position(options.position);

	return attach_owned_child(parent, group, owner);
}

} // namespace octopath_gond::scene

#ifndef OCTOPATH_GOND_SCENE_ASSEMBLY_H
#define OCTOPATH_GOND_SCENE_ASSEMBLY_H

#include "diagnostics/diagnostic.h"

#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace octopath_gond::scene {

/// Position and scene ownership to apply when attaching a new child.
struct AttachmentOptions {
	godot::Vector3 position{};
	/// A null owner uses the parent as the scene owner.
	godot::Node3D *scene_owner = nullptr;
};

/// Returns a child parented and owned as requested, or the reason attachment
/// failed.
[[nodiscard]] diagnostics::Result<godot::Node3D *> attach_mesh(
		godot::Node3D &parent,
		const godot::StringName &name,
		const godot::Ref<godot::Mesh> &mesh,
		const AttachmentOptions &options = {});

/// Attaches an empty owned Node3D group, or returns an attachment error.
[[nodiscard]] diagnostics::Result<godot::Node3D *> attach_mesh_group(
		godot::Node3D &parent,
		const godot::StringName &name,
		const AttachmentOptions &options = {});

} // namespace octopath_gond::scene

#endif

#ifndef OCTOPATH_GOND_CORNER_POST_BUILDER_H
#define OCTOPATH_GOND_CORNER_POST_BUILDER_H

#include "diagnostics/diagnostic.h"
#include "generators/building/model/corner_post_types.h"

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>

namespace octopath_gond::building {

/// Builds one resolved member at all four corners in a single mesh.
[[nodiscard]] diagnostics::Result<godot::Ref<godot::ArrayMesh>>
build_corner_post_mesh(const godot::Vector2 &footprint,
		const CornerPostMember &member,
		const godot::Ref<godot::StandardMaterial3D> &material);

} // namespace octopath_gond::building

#endif

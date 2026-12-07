#ifndef OCTOPATH_GOND_FLOOR_BUILDER_H
#define OCTOPATH_GOND_FLOOR_BUILDER_H

#include "diagnostics/diagnostic.h"

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/core/math_defs.hpp>

namespace octopath_gond::building {

/// Width, depth, and thickness of a rectangular floor or foundation slab.
struct SlabSpec {
	godot::real_t width;
	godot::real_t depth;
	godot::real_t thickness;
};

/// Builds a foundation slab extending above its local origin, or returns an
/// error.
[[nodiscard]] diagnostics::Result<godot::Ref<godot::ArrayMesh>>
build_foundation_mesh(const SlabSpec &spec,
		const godot::Ref<godot::StandardMaterial3D> &material);

/// Builds a floor slab extending below its local origin, or returns an error.
[[nodiscard]] diagnostics::Result<godot::Ref<godot::ArrayMesh>>
build_floor_mesh(const SlabSpec &spec,
		const godot::Ref<godot::StandardMaterial3D> &material);

} // namespace octopath_gond::building

#endif

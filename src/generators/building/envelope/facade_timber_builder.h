#ifndef OCTOPATH_GOND_FACADE_TIMBER_BUILDER_H
#define OCTOPATH_GOND_FACADE_TIMBER_BUILDER_H

#include "diagnostics/diagnostic.h"
#include "generators/building/model/building_style_snapshot.h"

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <span>

namespace octopath_gond::building {

/// Builds facade-local exterior rails at the configured heights, clipped to
/// the exterior bounds and around opening and post masks. An empty mesh
/// reference means no usable rail pieces remain; construction failures return a
/// diagnostic.
[[nodiscard]] diagnostics::Result<godot::Ref<godot::ArrayMesh>>
build_facade_timber_mesh(const godot::Rect2 &exterior,
		std::span<const godot::Rect2> masks,
		const FacadeTimberStyle &style,
		const godot::Ref<godot::Material> &material);

} // namespace octopath_gond::building

#endif

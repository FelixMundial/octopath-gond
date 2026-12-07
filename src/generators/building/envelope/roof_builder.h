#ifndef OCTOPATH_GOND_ROOF_BUILDER_H
#define OCTOPATH_GOND_ROOF_BUILDER_H

#include "diagnostics/diagnostic.h"

#include <array>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/core/math_defs.hpp>

namespace octopath_gond::building {

struct ResolvedRoofLayout;

/// Materials for the shell, its lining, an optional textured eave strip, and
/// the gables.
struct RoofMaterials {
	godot::Ref<godot::StandardMaterial3D> shell;
	godot::Ref<godot::StandardMaterial3D> lining;
	godot::Ref<godot::StandardMaterial3D> edge;
	godot::Ref<godot::StandardMaterial3D> eave_strip;
	godot::real_t eave_strip_height_per_width;
	godot::Ref<godot::StandardMaterial3D> gable;
};

/// Required roof geometry in attachment order. Gable identifiers are shared
/// by construction diagnostics and scene assembly.
struct RoofMeshes {
	static constexpr std::array GABLE_NAMES{ "FrontGable", "BackGable" };

	godot::Ref<godot::ArrayMesh> shell;
	std::array<godot::Ref<godot::ArrayMesh>, GABLE_NAMES.size()> gables;
};

/// Returns a complete shell and both gables, or the first failure.
[[nodiscard]] diagnostics::Result<RoofMeshes> build_roof(
		const ResolvedRoofLayout &layout, const RoofMaterials &materials);

} // namespace octopath_gond::building

#endif

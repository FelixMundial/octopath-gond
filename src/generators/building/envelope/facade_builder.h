#ifndef OCTOPATH_GOND_FACADE_BUILDER_H
#define OCTOPATH_GOND_FACADE_BUILDER_H

#include "diagnostics/diagnostic.h"
#include "generators/building/model/building_style_snapshot.h"
#include "generators/building/model/facade_layout.h"
#include "opening_recovery.h"

#include <vector>

namespace octopath_gond::building {

/// A complete facade. Timbers are empty when disabled or fully masked.
struct FacadeMeshes {
	godot::Ref<godot::ArrayMesh> wall;
	godot::Ref<godot::ArrayMesh> timbers;
	std::vector<AcceptedOpening> openings;
};

/// Completes the wall, rails and accepted openings before any scene mutation.
[[nodiscard]] diagnostics::Result<FacadeMeshes> build_facade(
		const FacadeLayout &layout,
		const FacadeStyleSnapshot &style,
		const materials::BuildingMaterials &materials,
		diagnostics::GenerationDiagnostics &diagnostics);

} // namespace octopath_gond::building

#endif

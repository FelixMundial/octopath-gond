#ifndef OCTOPATH_GOND_BUILDING_ASSEMBLY_H
#define OCTOPATH_GOND_BUILDING_ASSEMBLY_H

#include "diagnostics/diagnostic.h"
#include "materials/building_materials.h"
#include "model/resolved_building_config.h"

#include <godot_cpp/classes/node3d.hpp>

namespace octopath_gond::building {

/// Transfers the complete unparented root to the caller on success.
/// Failure frees the whole candidate hierarchy and preserves earlier warnings.
[[nodiscard]] diagnostics::Result<godot::Node3D *> assemble_building(
		const ResolvedBuildingConfig &config,
		const materials::BuildingMaterials &materials,
		diagnostics::GenerationDiagnostics &diagnostics);

} // namespace octopath_gond::building

#endif

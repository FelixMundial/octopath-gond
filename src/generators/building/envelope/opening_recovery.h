#ifndef OCTOPATH_GOND_OPENING_RECOVERY_H
#define OCTOPATH_GOND_OPENING_RECOVERY_H

#include "opening_builder.h"

#include <godot_cpp/variant/string_name.hpp>
#include <span>
#include <vector>

namespace octopath_gond::building {

struct OpeningRegion;

/// A successful candidate retains its original identifier and wall cutout.
struct AcceptedOpening {
	godot::StringName name;
	godot::Rect2 bounds;
	OpeningMeshes meshes;
};

/// Tries ordered candidates and eligible painted retries. Only a successful
/// mesh consumes wall space. Skipped candidates still consume their numbers.
[[nodiscard]] std::vector<AcceptedOpening> build_openings_with_recovery(
		const OpeningRegion &region,
		std::span<const OpeningPlan> plans,
		const materials::BuildingMaterials &materials,
		diagnostics::GenerationDiagnostics &diagnostics);

} // namespace octopath_gond::building

#endif

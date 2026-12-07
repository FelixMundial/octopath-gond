#ifndef OCTOPATH_GOND_OPENING_BUILDER_H
#define OCTOPATH_GOND_OPENING_BUILDER_H

#include "diagnostics/diagnostic.h"
#include "materials/building_materials.h"
#include "opening_types.h"
#include "shutter_builder.h"

#include <optional>

namespace octopath_gond::building {

/// A finished opening mesh. A requested shutter pair carries either both
/// leaves or a deferred failure, reported when the opening is attached.
struct OpeningMeshes {
	godot::Ref<godot::ArrayMesh> mesh;
	std::optional<diagnostics::Result<ShutterPair>> shutters;
};

/// Builds one resolved candidate. An optional shutter failure preserves the
/// mesh.
[[nodiscard]] diagnostics::Result<OpeningMeshes> build_opening(
		const ResolvedOpening &opening,
		const materials::BuildingMaterials &materials);

} // namespace octopath_gond::building

#endif

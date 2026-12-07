#ifndef OCTOPATH_GOND_MATERIAL_PROVIDER_H
#define OCTOPATH_GOND_MATERIAL_PROVIDER_H

#include "atlas_cache.h"
#include "building_materials.h"
#include "diagnostics/diagnostic.h"
#include "surface_finish_snapshot.h"

#include <optional>

namespace octopath_gond::materials {

/// Resolves palette snapshots into materials, caching atlas tiles and finishes.
class MaterialProvider {
private:
	/// A retry can produce a texture even if the authored values are unchanged.
	struct CachedFinish {
		SurfaceFinishSnapshot snapshot;
		godot::Ref<godot::ImageTexture> texture;
	};

	AtlasCache atlas_cache_;
	std::array<std::optional<CachedFinish>, SURFACE_ROLE_COUNT> finishes_;
	BuildingMaterials materials_;

public:
	/// Returns materials for the palette and appends atlas warnings. Unreadable
	/// atlases use fallback colors; unchanged finishes reuse cached materials.
	[[nodiscard]] BuildingMaterials resolve_materials(
			const BuildingPaletteSnapshot &palette,
			diagnostics::GenerationDiagnostics &diagnostics);

	/// Clears cached atlas images, extracted tiles, and finish materials.
	void clear();
};

} // namespace octopath_gond::materials

#endif

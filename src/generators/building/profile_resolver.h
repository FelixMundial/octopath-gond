#ifndef OCTOPATH_GOND_PROFILE_RESOLVER_H
#define OCTOPATH_GOND_PROFILE_RESOLVER_H

#include "diagnostics/diagnostic.h"
#include "model/resolved_building_config.h"
#include "resources/building_profile.h"

namespace octopath_gond::building {

/// Captures the selected style, validates building inputs and resolves shared
/// dimensions and corner placements. A missing palette uses default finishes.
[[nodiscard]] diagnostics::Result<ResolvedBuildingConfig> resolve_profile(
		const BuildingProfile *profile);

} // namespace octopath_gond::building

#endif

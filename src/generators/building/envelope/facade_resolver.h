#ifndef OCTOPATH_GOND_FACADE_RESOLVER_H
#define OCTOPATH_GOND_FACADE_RESOLVER_H

#include "generators/building/model/facade_layout.h"

#include <array>

namespace octopath_gond::building {

struct ResolvedBuildingConfig;

/// Resolves front, back, right and left in scene and diagnostic order.
[[nodiscard]] std::array<FacadeLayout, 4> resolve_facades(
		const ResolvedBuildingConfig &config);

} // namespace octopath_gond::building

#endif

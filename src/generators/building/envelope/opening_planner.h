#ifndef OCTOPATH_GOND_OPENING_PLANNER_H
#define OCTOPATH_GOND_OPENING_PLANNER_H

#include "diagnostics/diagnostic.h"
#include "opening_types.h"

#include <vector>

namespace octopath_gond::building {

struct FacadeOpeningsSnapshot;
struct OpeningRegion;

/// Plans all door and window placements or returns the first failure.
/// Confirmed fit warnings survive a later failure in the same facade.
[[nodiscard]] diagnostics::Result<std::vector<OpeningPlan>> plan_openings(
		const OpeningRegion &region,
		const FacadeOpeningsSnapshot &style,
		diagnostics::GenerationDiagnostics &diagnostics);

} // namespace octopath_gond::building

#endif

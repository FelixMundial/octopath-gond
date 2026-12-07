#ifndef OCTOPATH_GOND_OPENING_RESOLVER_H
#define OCTOPATH_GOND_OPENING_RESOLVER_H

#include "diagnostics/diagnostic.h"
#include "opening_types.h"

namespace octopath_gond::building {

/// Safe depth for a painted panel when no usable inset is specified.
inline constexpr godot::real_t FALLBACK_PANEL_Z = godot::real_t{ -0.10 };

/// Checks placement against the available wall and resolves panel geometry.
/// Returns a placement or frame-fit error when the opening cannot be built.
[[nodiscard]] diagnostics::Result<ResolvedOpening> resolve_opening(
		const OpeningPlan &plan, const godot::Rect2 &available_wall);

/// Converts a plan to a painted panel at panel_z without validating its fit.
[[nodiscard]] ResolvedOpening resolve_painted_opening(
		const OpeningPlan &plan, godot::real_t panel_z);

} // namespace octopath_gond::building

#endif

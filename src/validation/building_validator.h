#ifndef OCTOPATH_GOND_BUILDING_VALIDATOR_H
#define OCTOPATH_GOND_BUILDING_VALIDATOR_H

#include "diagnostics/diagnostic.h"
#include "generators/building/model/building_style_snapshot.h"

#include <godot_cpp/core/math_defs.hpp>
#include <godot_cpp/variant/vector2.hpp>

namespace octopath_gond::validation {

/// Checks profile and active style fields before resolving building dimensions.
/// Door and window settings are checked when the planner requests them.
[[nodiscard]] diagnostics::Result<void> validate_building_inputs(
		const godot::Vector2 &footprint,
		const building::BuildingStyleSnapshot &style);

} // namespace octopath_gond::validation

#endif

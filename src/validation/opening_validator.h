#ifndef OCTOPATH_GOND_OPENING_VALIDATOR_H
#define OCTOPATH_GOND_OPENING_VALIDATOR_H

#include "diagnostics/diagnostic.h"
#include "generators/building/model/building_style_snapshot.h"

namespace octopath_gond::validation {

/// Validates an active entrance before testing whether the door fits.
[[nodiscard]] diagnostics::Result<void> validate_door_style(
		const building::DoorStyleSnapshot &style);

/// Returns the safe per-interval count for the selected layout. Zero skips
/// the window style and spacing checks. Flanking windows share one check.
[[nodiscard]] diagnostics::Result<int> validate_window_request(
		const building::FacadeOpeningsSnapshot &style, bool flanking);

} // namespace octopath_gond::validation

#endif

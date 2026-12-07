#ifndef OCTOPATH_GOND_NUMERIC_VALIDATOR_H
#define OCTOPATH_GOND_NUMERIC_VALIDATOR_H

#include <cmath>
#include <godot_cpp/core/math_defs.hpp>

namespace octopath_gond::validation {

/// Returns whether value is finite and at least zero.
[[nodiscard]] inline bool is_non_negative_finite(godot::real_t value) {
	return std::isfinite(value) && value >= 0;
}

/// Includes both endpoints. Reversed or NaN bounds reject every value.
[[nodiscard]] inline bool is_finite_in_closed_range(
		godot::real_t value, godot::real_t low, godot::real_t high) {
	return std::isfinite(value) && low <= value && value <= high;
}

} // namespace octopath_gond::validation

#endif

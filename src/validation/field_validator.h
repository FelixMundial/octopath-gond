#ifndef OCTOPATH_GOND_FIELD_VALIDATOR_H
#define OCTOPATH_GOND_FIELD_VALIDATOR_H

#include "diagnostics/diagnostic.h"

#include <godot_cpp/core/math_defs.hpp>
#include <initializer_list>

namespace octopath_gond::validation {

/// A precomputed validity check and the information needed for a diagnostic.
struct FieldCheck {
	const char *name;
	double value;
	bool is_valid;
	const char *requirement;
};

/// Returns a diagnostic if the field check is invalid.
[[nodiscard]] diagnostics::Result<void> validate_field(const FieldCheck &field);

/// Returns the first invalid field diagnostic, or success if all pass.
[[nodiscard]] diagnostics::Result<void> validate_fields(
		std::initializer_list<FieldCheck> fields);

/// Checks that a value is finite and within the inclusive, ordered bounds.
[[nodiscard]] diagnostics::Result<void> validate_range(const char *name,
		godot::real_t value,
		godot::real_t low,
		godot::real_t high);

/// Checks an integer value against the inclusive bounds.
[[nodiscard]] diagnostics::Result<void> validate_range(
		const char *name, int value, int low, int high);

} // namespace octopath_gond::validation

#endif

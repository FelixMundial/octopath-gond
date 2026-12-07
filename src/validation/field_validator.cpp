#include "field_validator.h"

#include "diagnostics/diagnostic.h"
#include "numeric_validator.h"

using namespace octopath_gond::diagnostics;

namespace octopath_gond::validation {

Result<void> validate_field(const FieldCheck &field) {
	if (!field.is_valid) {
		return std::unexpected(
				invalid_number(field.name, field.value, field.requirement));
	}
	return {};
}

Result<void> validate_fields(std::initializer_list<FieldCheck> fields) {
	for (const auto &field : fields) {
		if (auto valid = validate_field(field); !valid) {
			return valid;
		}
	}
	return {};
}

Result<void> validate_range(const char *name,
		godot::real_t value,
		godot::real_t low,
		godot::real_t high) {
	if (!is_finite_in_closed_range(value, low, high)) {
		return std::unexpected(invalid_range(name, value, low, high));
	}
	return {};
}

Result<void> validate_range(const char *name, int value, int low, int high) {
	if (value < low || value > high) {
		return std::unexpected(invalid_range(name, value, low, high));
	}
	return {};
}

} // namespace octopath_gond::validation

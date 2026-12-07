#ifndef OCTOPATH_GOND_DIAGNOSTIC_FORMAT_H
#define OCTOPATH_GOND_DIAGNOSTIC_FORMAT_H

#include "diagnostic.h"

#include <godot_cpp/variant/dictionary.hpp>

namespace octopath_gond::diagnostics {

/// Formats an individual failure, including immediate Resource setter errors.
[[nodiscard]] godot::String format_diagnostic(const Failure &failure);

/// Converts a completed outcome to the dictionary consumed by the editor.
/// The display message includes any retry failure and recovery.
[[nodiscard]] godot::Dictionary diagnostic_dictionary(
		const Diagnostic &diagnostic);

} // namespace octopath_gond::diagnostics

#endif

#include "diagnostic.h"

using godot::String;

namespace octopath_gond::diagnostics {

Failure Failure::in_component(const String &parent) const {
	Failure result = *this;
	result.component = component.is_empty() ? parent : parent + "/" + component;
	return result;
}

Failure Failure::in_resource(const String &path) const {
	Failure result = *this;
	if (!property.is_empty()) {
		result.property = path + "." + property;
	}
	return result;
}

Failure Failure::with_context(const String &context) const {
	Failure result = *this;
	result.subject = subject.is_empty() ? context : context + " / " + subject;
	return result;
}

Failure invalid_field(const String &property, const String &reason) {
	return { .code = DiagnosticCode::InvalidField,
		.reason = reason,
		.property = property };
}

Failure invalid_number(
		const char *name, double value, const String &requirement) {
	return invalid_field(name, String::num_real(value) + " " + requirement);
}

Failure invalid_range(const char *name, double value, double low, double high) {
	return invalid_number(name,
			value,
			String("must be finite and within [") + String::num_real(low) +
					", " + String::num_real(high) + "]");
}

Failure invalid_geometry(const String &subject, const String &reason) {
	return { .code = DiagnosticCode::InvalidGeometry,
		.reason = reason,
		.subject = subject };
}

Failure invalid_layout(const String &subject, const String &reason) {
	return { .code = DiagnosticCode::InvalidLayout,
		.reason = reason,
		.subject = subject };
}

Failure attachment_failed(const String &subject, const String &reason) {
	return { .code = DiagnosticCode::AttachmentFailed,
		.reason = reason,
		.subject = subject };
}

void GenerationDiagnostics::warn(const Failure &failure,
		const String &recovery,
		const std::optional<Failure> &retry_failure) {
	entries.push_back(
			{ DiagnosticSeverity::Warning, failure, recovery, retry_failure });
}

void GenerationDiagnostics::fail(const Failure &failure) {
	entries.push_back({ DiagnosticSeverity::Error, failure, {}, std::nullopt });
}

} // namespace octopath_gond::diagnostics

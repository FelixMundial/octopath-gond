#include "diagnostic_format.h"

#include <godot_cpp/variant/variant.hpp>

using godot::Dictionary;
using godot::String;

namespace octopath_gond::diagnostics {

namespace {

const char *code_name(DiagnosticCode code) {
	switch (code) {
		case DiagnosticCode::InvalidField:
			return "invalid_field";
		case DiagnosticCode::InvalidLayout:
			return "invalid_layout";
		case DiagnosticCode::OpeningDoesNotFit:
			return "opening_does_not_fit";
		case DiagnosticCode::FrameDoesNotFit:
			return "frame_does_not_fit";
		case DiagnosticCode::ShutterDoesNotFit:
			return "shutter_does_not_fit";
		case DiagnosticCode::InvalidGeometry:
			return "invalid_geometry";
		case DiagnosticCode::InvalidAtlas:
			return "invalid_atlas";
		case DiagnosticCode::InvalidRegion:
			return "invalid_region";
		case DiagnosticCode::TextureExtractionFailed:
			return "texture_extraction_failed";
		case DiagnosticCode::AttachmentFailed:
			return "attachment_failed";
	}
	return "unknown";
}

} // namespace

String format_diagnostic(const Failure &failure) {
	String text;
	const String properties = failure.related_properties.is_empty()
			? failure.property
			: failure.property + String(", ") +
					String(", ").join(failure.related_properties);
	for (const String *part :
			{ &failure.component, &properties, &failure.subject }) {
		if (part->is_empty()) {
			continue;
		}
		if (!text.is_empty()) {
			text += String::utf8(" · ");
		}
		text += *part;
	}
	if (!text.is_empty()) {
		text += ": ";
	}
	text += failure.reason;
	if (!text.ends_with(".")) {
		text += ".";
	}
	return text;
}

Dictionary diagnostic_dictionary(const Diagnostic &diagnostic) {
	const Failure &failure = diagnostic.failure;
	String message = format_diagnostic(failure);
	if (diagnostic.retry_failure) {
		message += " Painted fallback failed: ";
		message += format_diagnostic(*diagnostic.retry_failure);
	}
	if (!diagnostic.recovery.is_empty()) {
		message += " ";
		message += diagnostic.recovery;
	}

	Dictionary result;
	result["severity"] = diagnostic.severity == DiagnosticSeverity::Warning
			? "warning"
			: "error";
	result["code"] = code_name(failure.code);
	result["component"] = failure.component;
	result["property"] = failure.property;
	if (!failure.related_properties.is_empty()) {
		result["related_properties"] = failure.related_properties;
	}
	result["message"] = message;
	result["recovery"] = diagnostic.recovery;
	return result;
}

} // namespace octopath_gond::diagnostics

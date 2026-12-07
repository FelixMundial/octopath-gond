#ifndef OCTOPATH_GOND_DIAGNOSTIC_H
#define OCTOPATH_GOND_DIAGNOSTIC_H

#include <expected>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <optional>
#include <vector>

namespace octopath_gond::diagnostics {

/// Identifies the cause independently of how the caller handles it.
enum class DiagnosticCode {
	/// An authored value is invalid.
	InvalidField,
	/// A requested arrangement is invalid.
	InvalidLayout,
	/// An opening cannot fit its available region.
	OpeningDoesNotFit,
	/// The frame or panel cannot fit its opening.
	FrameDoesNotFit,
	/// The shutter cannot fit its opening.
	ShutterDoesNotFit,
	/// Geometry input or generated data is invalid.
	InvalidGeometry,
	/// An atlas image or grid is invalid.
	InvalidAtlas,
	/// An atlas cell or region is invalid.
	InvalidRegion,
	/// Texture extraction failed.
	TextureExtractionFailed,
	/// Scene attachment failed.
	AttachmentFailed,
};

/// A failure in an operation. Component paths identify generated nodes,
/// property paths identify authored inputs, and subject names a local detail.
struct Failure {
	DiagnosticCode code;
	godot::String reason;
	godot::String property;
	godot::String component;
	godot::String subject;
	/// Additional authored paths affected by the same shared input failure.
	godot::PackedStringArray related_properties;

	/// Returns a copy with a parent component prepended to its path.
	[[nodiscard]] Failure in_component(const godot::String &parent) const;
	/// Returns a copy with the resource path prepended to a nonempty property path.
	[[nodiscard]] Failure in_resource(const godot::String &path) const;
	/// Returns a copy with context prepended to the local subject.
	[[nodiscard]] Failure with_context(const godot::String &context) const;
};

/// Operations return a value or a cause. The caller decides how to recover.
template <typename T> using Result = std::expected<T, Failure>;

/// Creates an invalid authored-field failure.
[[nodiscard]] Failure invalid_field(
		const godot::String &property, const godot::String &reason);
/// Creates an invalid-field failure with its value and requirement.
[[nodiscard]] Failure invalid_number(
		const char *name, double value, const godot::String &requirement);
/// Creates an invalid-field failure describing an inclusive finite range.
[[nodiscard]] Failure invalid_range(
		const char *name, double value, double low, double high);
/// Creates an invalid-geometry failure for the given subject.
[[nodiscard]] Failure invalid_geometry(
		const godot::String &subject, const godot::String &reason);
/// Creates an invalid-layout failure for the given subject.
[[nodiscard]] Failure invalid_layout(
		const godot::String &subject, const godot::String &reason);
/// Creates an attachment failure for the given subject.
[[nodiscard]] Failure attachment_failed(
		const godot::String &subject, const godot::String &reason);

/// Assigned when the outcome of a failure is known.
enum class DiagnosticSeverity {
	/// A failure was recovered.
	Warning,
	/// Generation failed.
	Error
};

/// A reported outcome. A failed painted retry belongs to the original warning.
struct Diagnostic {
	DiagnosticSeverity severity;
	Failure failure;
	godot::String recovery;
	std::optional<Failure> retry_failure;
};

/// Accumulates confirmed outcomes in order for one generation attempt.
class GenerationDiagnostics {
	std::vector<Diagnostic> entries;

public:
	/// Appends a recovered failure and its action, including an optional retry failure.
	void warn(const Failure &failure,
			const godot::String &recovery,
			const std::optional<Failure> &retry_failure = std::nullopt);
	/// Appends a fatal failure.
	void fail(const Failure &failure);
	/// Returns the accumulated diagnostics in insertion order.
	[[nodiscard]] const std::vector<Diagnostic> &all() const {
		return entries;
	}
};

} // namespace octopath_gond::diagnostics

#endif

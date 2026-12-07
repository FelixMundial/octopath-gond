#ifndef OCTOPATH_GOND_CORNER_POST_TYPES_H
#define OCTOPATH_GOND_CORNER_POST_TYPES_H

#include <godot_cpp/core/math_defs.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <vector>

namespace octopath_gond::building {

/// Values match the shaft and base Inspector choices.
enum class CornerPostShape {
	/// Rectangular footprint with independent width and depth.
	Rectangular,
	/// Circular footprint specified by diameter.
	Cylindrical,
};

/// Only the dimensions for the selected shape are active.
struct CornerPostFootprint {
	CornerPostShape shape = CornerPostShape::Rectangular;
	godot::Vector2 size{ godot::real_t{ 0.20 }, godot::real_t{ 0.20 } };
	godot::real_t diameter = godot::real_t{ 0.20 };

	/// Returns whether the active footprint is cylindrical.
	[[nodiscard]] bool is_cylindrical() const {
		return shape == CornerPostShape::Cylindrical;
	}

	/// Returns width and depth for the selected shape.
	[[nodiscard]] godot::Vector2 extents() const {
		return is_cylindrical() ? godot::Vector2(diameter, diameter) : size;
	}
};

/// Corner post settings in metres. Automatic projection (-1) aligns boxes
/// with the wall and places round shafts halfway out. The base shares the
/// shaft center.
struct CornerPostStyle {
	bool enabled = false;
	CornerPostFootprint shaft;
	godot::real_t projection = -1;

	/// Returns the explicit projection or the shape-dependent automatic value.
	[[nodiscard]] godot::real_t shaft_projection() const {
		if (projection != -1) {
			return projection;
		}
		return shaft.is_cylindrical() ? shaft.diameter * godot::real_t{ 0.5 }
									  : 0;
	}
	bool has_base = false;
	CornerPostFootprint base{
		.size = { godot::real_t{ 0.26 }, godot::real_t{ 0.26 } },
		.diameter = godot::real_t{ 0.26 },
	};
	godot::real_t base_height = godot::real_t{ 0.15 };
};

/// Identifies the authored settings and generated mesh for a post member.
enum class CornerPostPart {
	/// Main vertical post member.
	Shaft,
	/// Optional separate post base.
	Base,
};

/// Footprint, shared center inset, and vertical extent of a post member.
struct CornerPostMember {
	CornerPostPart part;
	CornerPostFootprint footprint;
	godot::Vector2 center_inset;
	godot::real_t bottom;
	godot::real_t top;

	/// Returns the scene component name for this member kind.
	[[nodiscard]] const char *component_name() const {
		return part == CornerPostPart::Shaft ? "CornerPosts"
											 : "CornerPostBases";
	}
};

/// Facade-local masks and clearance occupied by mirrored post members.
struct CornerPostOcclusion {
	std::vector<godot::Rect2> wall_faces;
	std::vector<godot::Rect2> rails;
	godot::real_t opening_inset = 0;
};

} // namespace octopath_gond::building

#endif

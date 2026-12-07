#ifndef OCTOPATH_GOND_FACADE_LAYOUT_H
#define OCTOPATH_GOND_FACADE_LAYOUT_H

#include "corner_post_types.h"

#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace octopath_gond::building {

/// Assigns the visible corner faces independently of the wall volumes.
enum class FacadeCornerFaces {
	/// The adjacent facades supply the exterior faces at these wall ends.
	OmitEndCaps,
	/// Extend the exterior plane across the ends of the adjacent walls.
	ExtendExterior,
};

/// Local bounds and thickness of the solid wall before openings are cut out.
struct WallSpec {
	godot::Rect2 bounds;
	godot::real_t thickness;
	FacadeCornerFaces corner_faces;

	/// Width of the exterior face beyond each end of the local wall.
	[[nodiscard]] godot::real_t exterior_extension() const;

	/// Extends the exterior plane across adjacent wall ends when required.
	[[nodiscard]] godot::Rect2 exterior_bounds() const;
};

/// Centered wall in facade-local coordinates. The name is diagnostic context.
/// The post inset is measured from each end of the usable wall.
struct OpeningRegion {
	godot::StringName facade;
	godot::Rect2 bounds;
	godot::real_t post_inset;
	bool has_entrance;
};

/// Transform of one named facade relative to the building root.
struct FacadePlacement {
	godot::StringName name;
	godot::Vector3 position;
	godot::real_t yaw;
};

/// Local dimensions and post masks shared by the opening, wall and timber
/// builders.
struct FacadeLayout {
	FacadePlacement placement;
	WallSpec wall;
	bool has_entrance;
	CornerPostOcclusion corner_posts;

	/// Expresses post clearance relative to the wall that can receive cutouts.
	[[nodiscard]] OpeningRegion opening_region() const;
};

} // namespace octopath_gond::building

#endif

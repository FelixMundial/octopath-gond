#ifndef OCTOPATH_GOND_ROUNDED_EDGE_BUILDER_H
#define OCTOPATH_GOND_ROUNDED_EDGE_BUILDER_H

#include "diagnostics/diagnostic.h"
#include "uv_projection.h"

#include <godot_cpp/classes/surface_tool.hpp>
#include <godot_cpp/variant/transform3d.hpp>
#include <span>
#include <vector>

namespace octopath_gond::geometry {

inline constexpr int DEFAULT_ROUNDED_EDGE_SEGMENTS = 6;

/// Local cross-section of a rounded edge, from the first attachment to the
/// second. Both attachments are included as the first and last points.
struct RoundedEdgeSection {
	std::vector<godot::Vector2> points;
};

/// Angle, radius, and segment count for intersecting-face rounding.
struct IntersectingRoundedEdgeSpec {
	godot::real_t included_angle;
	godot::real_t radius;
	int segments = DEFAULT_ROUNDED_EDGE_SEGMENTS;
};

/// Cross-section dimensions and segment count for rounding parallel faces.
struct ParallelRoundedEdgeSpec {
	/// Half the distance between the faces, measured perpendicular to them.
	godot::real_t half_separation;
	/// Maximum distance the arc extends beyond the line between attachments.
	godot::real_t reach;
	int segments = DEFAULT_ROUNDED_EDGE_SEGMENTS;
};

/// Resolves a circular fillet from the negative Y axis toward positive X.
[[nodiscard]] diagnostics::Result<RoundedEdgeSection> resolve_rounded_edge(
		const IntersectingRoundedEdgeSpec &spec);

/// Resolves an elliptical half-arc between parallel faces in local XY.
[[nodiscard]] diagnostics::Result<RoundedEdgeSection> resolve_rounded_edge(
		const ParallelRoundedEdgeSpec &spec);

/// Mesh-space normal and UV for a rounded-edge vertex.
struct RoundedEdgeVertexAttributes {
	godot::Vector3 normal;
	godot::Vector2 uv;
};

/// Maps a section's local XY points to one end. The placement may shear the
/// section to fit a miter. Attributes are in mesh space and indexed by point.
struct RoundedEdgeEnd {
	godot::Transform3D placement;
	std::span<const RoundedEdgeVertexAttributes> attributes;
};

/// Emits a resolved section between two placements in the same row order as
/// add_quad_strip().
[[nodiscard]] diagnostics::Result<void> add_rounded_edge(godot::SurfaceTool &st,
		const RoundedEdgeSection &section,
		const RoundedEdgeEnd &first,
		const RoundedEdgeEnd &second);

/// Describes the convex rounding of a straight edge. The endpoints describe
/// the sharp intersection. Both directions are unit vectors perpendicular to
/// the edge and point from the intersection into the adjoining faces.
struct RoundedEdgeSpec {
	godot::Vector3 start;
	godot::Vector3 end;
	godot::Vector3 first_face_direction;
	godot::Vector3 second_face_direction;
	/// Caller-selected fillet radius in model units.
	godot::real_t radius;
	int segments = DEFAULT_ROUNDED_EDGE_SEGMENTS;
	godot::real_t tile_size = DEFAULT_TILE_SIZE;
};

/// Emits an open-ended constant-radius convex fillet between two faces. The
/// caller trims the faces at radius / tan(half the included angle) and builds
/// any caps or joins. U follows start to end and V follows the arc from the
/// first face to the second, at the specified world-space repeat size.
[[nodiscard]] diagnostics::Result<void> add_rounded_edge(
		godot::SurfaceTool &st, const RoundedEdgeSpec &spec);

} // namespace octopath_gond::geometry

#endif

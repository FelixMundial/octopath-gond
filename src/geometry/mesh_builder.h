#ifndef OCTOPATH_GOND_MESH_BUILDER_H
#define OCTOPATH_GOND_MESH_BUILDER_H

#include "block_spec.h"
#include "diagnostics/diagnostic.h"
#include "uv_projection.h"

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/classes/surface_tool.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/transform3d.hpp>
#include <optional>
#include <span>

namespace octopath_gond::geometry {

/// Axes, origin, and world-space repeat size for a tiled face projection.
struct TiledUVSpec {
	godot::Vector3 u_axis{};
	godot::Vector3 v_axis{};
	godot::Vector3 origin{};

	godot::real_t tile_size = DEFAULT_TILE_SIZE;
};

/// Surface geometry and material to commit to a mesh.
struct SurfaceSpec {
	godot::Ref<godot::SurfaceTool> st;
	godot::Ref<godot::Material> material;
};

/// Construct a face with UV mapping.
/// Pass the corners of a planar, convex face in counterclockwise order as seen
/// from the intended front. All fan triangles must be nondegenerate and
/// consistently wound. Invalid positions or projected UVs leave the tool
/// untouched. Optional unit normals correspond to the input points in order.
[[nodiscard]] diagnostics::Result<void> add_face(godot::SurfaceTool &st,
		std::span<const godot::Vector3> points,
		const UVProjection &projection,
		std::span<const godot::Vector3> normals = {});

/// Construct a face with repeating UV mapping.
/// By default, U follows the first polygon edge and V derives from the normal
/// and U. The UV origin is in the same coordinate space as the points.
[[nodiscard]] diagnostics::Result<void> add_tiled_face(godot::SurfaceTool &st,
		std::span<const godot::Vector3> points,
		const TiledUVSpec &uv_spec = {});

/// Construct a panel with UV mapping on both sides.
/// UV directions on each side keep the texture upright when viewed from that
/// side.
[[nodiscard]] diagnostics::Result<void> add_double_sided_quad(
		godot::SurfaceTool &st, const godot::Rect2 &bounds, godot::real_t z);

/// A strip vertex with caller-supplied sampling and shading attributes.
struct QuadStripVertex {
	godot::Vector3 position;
	godot::Vector3 normal;
	godot::Vector2 uv;
};

/// Connects two equally sized rows of at least two vertices. Each quad runs
/// first[i], first[i + 1], second[i + 1], second[i] counterclockwise as viewed
/// from the front, and is split from its first to its third vertex. All
/// positions and UVs must be finite and all normals must be unit length.
[[nodiscard]] diagnostics::Result<void> add_quad_strip(godot::SurfaceTool &st,
		std::span<const QuadStripVertex> first,
		std::span<const QuadStripVertex> second);

/// Selects box faces that may be emitted separately by the caller.
struct BlockFaces {
	bool front = true;
	bool right = true;
	bool left = true;
};

/// Emits a validated block. The front can be emitted separately with another
/// material.
[[nodiscard]] diagnostics::Result<void> add_block(godot::SurfaceTool &st,
		const BlockSpec &block_spec,
		const std::optional<UVProjection> &front_projection = std::nullopt,
		BlockFaces faces = {});

/// Emits the entire batch after validation. An explicit front projection is
/// shared.
[[nodiscard]] diagnostics::Result<void> add_blocks(godot::SurfaceTool &st,
		std::span<const BlockSpec> block_specs,
		const std::optional<UVProjection> &front_projection = std::nullopt);

/// Returns only a complete mesh. Every required surface must have a material,
/// matching finite attributes, unit normals and clockwise triangles that
/// remain usable after subtracting the mesh origin.
[[nodiscard]] diagnostics::Result<godot::Ref<godot::ArrayMesh>> build_mesh(
		std::span<const SurfaceSpec> surface_specs,
		const godot::Vector3 &origin = godot::Vector3());

/// Describes a block along an XY segment at a fixed center Z.
/// Returns nullopt for non-finite inputs, unusable dimensions, or a zero-length
/// segment.
std::optional<BlockSpec> try_make_beam_between_points(
		const godot::Vector2 &from,
		const godot::Vector2 &to,
		godot::real_t width,
		godot::real_t depth,
		godot::real_t center_z);

/// Creates a SurfaceTool begun with triangle primitives.
godot::Ref<godot::SurfaceTool> make_surface_tool();

} // namespace octopath_gond::geometry

#endif

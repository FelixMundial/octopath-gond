#include "mesh_builder.h"

#include "diagnostics/diagnostic.h"
#include "predicates.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <tuple>
#include <utility>
#include <vector>

#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>

using namespace godot;
using namespace octopath_gond::diagnostics;

namespace octopath_gond::geometry {

namespace {

/// Validated face normal and projection ready for triangle emission.
struct PreparedFace {
	Vector3 normal;
	UVProjection projection;
};

/// Validated face vertices and projections for a complete block.
struct PreparedBlock {
	std::array<Vector3, 8> corners;
	std::array<PreparedFace, 6> prepared_faces;
};

// Front, back, right, left, top, bottom. The order also defines winding.
constexpr std::array<std::array<std::size_t, 4>, 6> BLOCK_FACE_CORNERS{ {
		{ 0, 1, 2, 3 },
		{ 5, 4, 7, 6 },
		{ 1, 5, 6, 2 },
		{ 4, 0, 3, 7 },
		{ 3, 2, 6, 7 },
		{ 4, 5, 1, 0 },
} };

/// Selects the ordered corners of one block face.
std::array<Vector3, 4> block_face(
		const std::array<Vector3, 8> &corners, std::size_t face_index) {
	const auto &indices = BLOCK_FACE_CORNERS[face_index];
	return { corners[indices[0]],
		corners[indices[1]],
		corners[indices[2]],
		corners[indices[3]] };
}

/// Computes the normal from the first three corners or reports degeneracy.
Result<Vector3> calculate_face_normal(std::span<const Vector3> points) {
	// Ordered, planar, convex corners with a non-collinear first triple
	if (points.size() < 3) {
		return std::unexpected(
				invalid_geometry("Face", "requires at least three points"));
	}

	// Calculate the outward-facing normal from the corner order.
	const Vector3 normal =
			(points[1] - points[0]).cross(points[2] - points[0]).normalized();
	if (!normal.is_normalized()) {
		return std::unexpected(
				invalid_geometry("First triangle", "is degenerate"));
	}

	return normal;
}

/// Resolves repeating UV axes and scale for a prepared face.
Result<UVProjection> resolve_tiled_projection(std::span<const Vector3> points,
		const Vector3 &normal,
		const TiledUVSpec &uv_spec) {
	// Local directions used for repeating UV projection.
	const Vector3 u = uv_spec.u_axis.is_zero_approx()
			? (points[1] - points[0]).normalized()
			: uv_spec.u_axis.normalized();
	const Vector3 v = uv_spec.v_axis.is_zero_approx()
			? -normal.cross(u).normalized()
			: uv_spec.v_axis.normalized();
	return UVProjection::repeating(uv_spec.origin, u, v, uv_spec.tile_size);
}

/// Validates finite coplanar corners and resolves a usable UV projection.
Result<PreparedFace> prepare_face(std::span<const Vector3> points,
		const UVProjection *explicit_projection,
		const TiledUVSpec &uv_spec = {}) {
	if (!std::ranges::all_of(points, &Vector3::is_finite)) {
		return std::unexpected(
				invalid_geometry("Face points", "must be finite"));
	}

	const auto normal = calculate_face_normal(points);
	if (!normal) {
		return std::unexpected(normal.error());
	}

	// Coplanarity measures a numerical residual relative to the local face
	// span.
	constexpr real_t relative_plane_tolerance = 32 *
			std::numeric_limits<real_t>::epsilon();
	for (std::size_t i = 3; i < points.size(); ++i) {
		const Vector3 offset = points[i] - points.front();
		const Vector3 cross = (points[i - 1] - points.front()).cross(offset);
		const real_t area = normal->dot(cross);
		if (!std::isfinite(area) || area <= 0) {
			return std::unexpected(invalid_geometry("Face triangle fan",
					"contains a degenerate or reversed triangle"));
		}
		const real_t scale = std::max({ real_t{ 1 },
				std::abs(offset.x),
				std::abs(offset.y),
				std::abs(offset.z) });
		const real_t distance = normal->dot(offset);
		if (!std::isfinite(distance) ||
				std::abs(distance) > relative_plane_tolerance * scale) {
			return std::unexpected(
					invalid_geometry("Face points", "are not coplanar"));
		}
	}

	const auto projection = explicit_projection
			? Result<UVProjection>{ *explicit_projection }
			: resolve_tiled_projection(points, *normal, uv_spec);
	if (!projection) {
		return std::unexpected(projection.error());
	}
	for (const Vector3 &point : points) {
		if (!projection->project(point).is_finite()) {
			return std::unexpected(
					invalid_geometry("Projected UVs", "must be finite"));
		}
	}
	return PreparedFace{ *normal, *projection };
}

/// SurfaceTool records the current normal and UV when the vertex is added.
void emit_vertex(SurfaceTool &st,
		const Vector3 &position,
		const Vector3 &normal,
		const Vector2 &uv) {
	st.set_normal(normal);
	st.set_uv(uv);
	st.add_vertex(position);
}

/// Emits a quad-strip vertex with its normal and UV.
void emit_vertex(SurfaceTool &st, const QuadStripVertex &vertex) {
	emit_vertex(st, vertex.position, vertex.normal, vertex.uv);
}

/// Emits a prepared convex face as a triangle fan with Godot winding.
void emit_triangles(SurfaceTool &st,
		std::span<const Vector3> points,
		const PreparedFace &prepared_face,
		std::span<const Vector3> normals = {}) {
	const auto emit_face_vertex = [&](std::size_t index) {
		const Vector3 &point = points[index];
		const Vector3 &normal = normals.empty() ? prepared_face.normal
												: normals[index];
		emit_vertex(st, point, normal, prepared_face.projection.project(point));
	};

	// Godot clockwise winding.
	for (std::size_t i = 1; i + 1 < points.size(); ++i) {
		emit_face_vertex(0);
		emit_face_vertex(i + 1);
		emit_face_vertex(i);
	}
}

/// Validates a block and prepares all six faces before any geometry is emitted.
Result<PreparedBlock> prepare_block(
		const BlockSpec &block_spec, const UVProjection *front_projection) {
	const auto &transform = block_spec.transform;
	const auto &size = block_spec.size;
	const Vector3 half_size = size * real_t{ 0.5 };
	if (!has_usable_volume(AABB(-half_size, size))) {
		return std::unexpected(invalid_geometry(
				"Block size", "must have three usable positive extents"));
	}
	if (!transform.is_finite()) {
		return std::unexpected(
				invalid_geometry("Block transform", "must be finite"));
	}

	const Basis &basis = transform.basis;
	const Vector3 x = basis.get_column(0);
	const Vector3 y = basis.get_column(1);
	const Vector3 z = basis.get_column(2);
	if (!Math::is_equal_approx(x.length_squared(), real_t{ 1 }) ||
			!Math::is_equal_approx(y.length_squared(), real_t{ 1 }) ||
			!Math::is_equal_approx(z.length_squared(), real_t{ 1 }) ||
			!Math::is_zero_approx(x.dot(y)) ||
			!Math::is_zero_approx(x.dot(z)) ||
			!Math::is_zero_approx(y.dot(z)) || !(basis.determinant() > 0)) {
		return std::unexpected(
				invalid_geometry("Block basis", "must be a proper rotation"));
	}

	// Select a box corner using signs (-1 or +1).
	const auto transformed_corner = [&transform, &half_size](
											int x, int y, int z) {
		return transform.xform(Vector3(static_cast<real_t>(x) * half_size.x,
				static_cast<real_t>(y) * half_size.y,
				static_cast<real_t>(z) * half_size.z));
	};

	const std::array corners{
		transformed_corner(-1, -1, 1),
		transformed_corner(1, -1, 1),
		transformed_corner(1, 1, 1),
		transformed_corner(-1, 1, 1),
		transformed_corner(-1, -1, -1),
		transformed_corner(1, -1, -1),
		transformed_corner(1, 1, -1),
		transformed_corner(-1, 1, -1),
	};

	// A failed face must leave the destination buffer untouched.
	std::array<std::optional<PreparedFace>, BLOCK_FACE_CORNERS.size()>
			staged_faces;
	for (std::size_t i = 0; i < BLOCK_FACE_CORNERS.size(); ++i) {
		const auto face_prepared = prepare_face(
				block_face(corners, i), i == 0 ? front_projection : nullptr);
		if (!face_prepared) {
			return std::unexpected(face_prepared.error().with_context(
					String("Block face ") +
					String::num_int64(static_cast<std::int64_t>(i) + 1)));
		}
		staged_faces[i] = *face_prepared;
	}

	const auto prepared_faces = std::apply(
			[](const auto &...face) {
				return std::array{ *face... };
			},
			staged_faces);
	return PreparedBlock{ corners, prepared_faces };
}

/// Emits the six previously prepared block faces.
void emit_block(SurfaceTool &st,
		const PreparedBlock &prepared_block,
		BlockFaces faces = {}) {
	for (std::size_t i = 0; i < prepared_block.prepared_faces.size(); ++i) {
		if ((i == 0 && !faces.front) || (i == 2 && !faces.right) ||
				(i == 3 && !faces.left)) {
			continue;
		}
		emit_triangles(st,
				block_face(prepared_block.corners, i),
				prepared_block.prepared_faces[i]);
	}
}

/// Validate the actual triangle stream after rebasing. A large translation
/// can collapse distinct source vertices to a single representable point.
Result<void> validate_triangles(std::span<const Vector3> vertices,
		std::span<const Vector3> normals,
		std::span<const std::int32_t> indices) {
	const auto count = indices.empty() ? vertices.size() : indices.size();
	if (count % 3 != 0) {
		return std::unexpected(
				invalid_geometry("Surface triangles", "are incomplete"));
	}
	for (const auto index : indices) {
		if (index < 0 || static_cast<std::size_t>(index) >= vertices.size()) {
			return std::unexpected(invalid_geometry(
					"Triangle index", "is outside the vertex array"));
		}
	}
	const auto vertex_index = [indices](std::size_t i) {
		return indices.empty() ? i : static_cast<std::size_t>(indices[i]);
	};
	for (std::size_t i = 0; i < count; i += 3) {
		const auto a = vertex_index(i);
		const auto b = vertex_index(i + 1);
		const auto c = vertex_index(i + 2);
		const Vector3 cross =
				(vertices[c] - vertices[a]).cross(vertices[b] - vertices[a]);
		const real_t facing = cross.dot(normals[a] + normals[b] + normals[c]);
		if (!std::isfinite(facing) || facing <= 0) {
			return std::unexpected(invalid_geometry("Surface triangle",
					"is degenerate or faces away from its normals"));
		}
	}
	return {};
}

/// Borrow a packed array once for the whole pass through its elements.
template <typename PackedArray> auto packed_values(const PackedArray &values) {
	return std::span(values.ptr(), static_cast<std::size_t>(values.size()));
}

/// Validates committed surface attributes and triangle data.
Result<void> validate_surface_arrays(const Array &arrays) {
	const PackedVector3Array positions = arrays[Mesh::ARRAY_VERTEX];
	const PackedVector3Array vertex_normals = arrays[Mesh::ARRAY_NORMAL];
	const PackedVector2Array coordinates = arrays[Mesh::ARRAY_TEX_UV];
	const PackedInt32Array indices = arrays[Mesh::ARRAY_INDEX];
	const auto vertices = packed_values(positions);
	const auto normals = packed_values(vertex_normals);
	const auto uvs = packed_values(coordinates);
	if (vertices.empty() || normals.size() != vertices.size() ||
			uvs.size() != vertices.size()) {
		return std::unexpected(invalid_geometry("Surface attributes",
				"require one normal and UV for every vertex"));
	}
	for (std::size_t i = 0; i < vertices.size(); ++i) {
		if (!vertices[i].is_finite() || !normals[i].is_normalized() ||
				!uvs[i].is_finite()) {
			return std::unexpected(invalid_geometry("Surface attributes",
					"require finite positions and UVs and unit normals"));
		}
	}

	return validate_triangles(vertices, normals, packed_values(indices));
}

/// Commits a surface, shifts vertices to the mesh origin, and assigns its
/// material.
Result<void> append_surface(const Vector3 &origin,
		ArrayMesh &mesh,
		const SurfaceSpec &surface_spec,
		std::int64_t surface_number) {
	if (surface_spec.st.is_null()) {
		return std::unexpected(invalid_geometry("Surface tool", "is missing"));
	}

	if (surface_spec.material.is_null()) {
		return std::unexpected(
				invalid_geometry("Surface material", "is missing"));
	}

	Array arrays = surface_spec.st->commit_to_arrays();
	if (arrays.size() != Mesh::ARRAY_MAX) {
		return std::unexpected(
				invalid_geometry("Surface tool", "did not produce arrays"));
	}

	// Move the vertices to the mesh origin after UV projection.
	if (origin != Vector3()) {
		PackedVector3Array vertices = arrays[Mesh::ARRAY_VERTEX];
		for (Vector3 &vertex : vertices) {
			vertex -= origin;
		}
		arrays[Mesh::ARRAY_VERTEX] = vertices;
	}

	if (const auto valid = validate_surface_arrays(arrays); !valid) {
		return valid;
	}
	mesh.add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arrays);
	const auto surface_count = mesh.get_surface_count();
	if (surface_count != surface_number) {
		return std::unexpected(invalid_geometry(
				"Surface arrays", "Godot rejected the arrays"));
	}

	mesh.surface_set_material(surface_count - 1, surface_spec.material);
	return {};
}

} // anonymous namespace

Result<void> add_face(SurfaceTool &st,
		std::span<const Vector3> points,
		const UVProjection &projection,
		std::span<const Vector3> normals) {
	if (!normals.empty() &&
			(normals.size() != points.size() ||
					!std::ranges::all_of(normals, &Vector3::is_normalized))) {
		return std::unexpected(invalid_geometry(
				"Face normals", "must provide one unit normal per point"));
	}
	const auto face_prepared = prepare_face(points, &projection);
	if (!face_prepared) {
		return std::unexpected(face_prepared.error());
	}

	emit_triangles(st, points, *face_prepared, normals);
	return {};
}

Result<void> add_tiled_face(SurfaceTool &st,
		std::span<const Vector3> points,
		const TiledUVSpec &uv_spec) {
	const auto face_prepared = prepare_face(points, nullptr, uv_spec);
	if (!face_prepared) {
		return std::unexpected(face_prepared.error());
	}

	emit_triangles(st, points, *face_prepared);
	return {};
}

Result<void> add_double_sided_quad(
		SurfaceTool &st, const Rect2 &bounds, real_t z) {
	if (!has_usable_area(bounds) || !std::isfinite(z)) {
		return std::unexpected(invalid_geometry("Double-sided panel",
				"bounds and depth must be usable and finite"));
	}

	const Vector2 lower = bounds.position;
	const Vector2 upper = bounds.get_end();

	const std::array front_points{ Vector3(lower.x, lower.y, z),
		Vector3(upper.x, lower.y, z),
		Vector3(upper.x, upper.y, z),
		Vector3(lower.x, upper.y, z) };
	// Reverse the back face around the same first corner to keep the diagonal.
	const std::array back_points{
		front_points[0], front_points[3], front_points[2], front_points[1]
	};

	const auto front_projection = UVProjection::normalized_xy(bounds);
	const auto back_projection = UVProjection::normalized_xy(
			bounds, UVProjection::Side::Back);
	if (!front_projection || !back_projection) {
		return std::unexpected(!front_projection ? front_projection.error()
												 : back_projection.error());
	}

	const auto front_face_prepared = prepare_face(
			front_points, &*front_projection);
	const auto back_face_prepared = prepare_face(
			back_points, &*back_projection);
	if (!front_face_prepared || !back_face_prepared) {
		return std::unexpected(!front_face_prepared
						? front_face_prepared.error()
						: back_face_prepared.error());
	}

	emit_triangles(st, front_points, *front_face_prepared);
	emit_triangles(st, back_points, *back_face_prepared);
	return {};
}

Result<void> add_quad_strip(SurfaceTool &st,
		std::span<const QuadStripVertex> first,
		std::span<const QuadStripVertex> second) {
	if (first.size() < 2 || first.size() != second.size()) {
		return std::unexpected(invalid_geometry("Quad strip",
				"requires two equal rows of at least two vertices"));
	}
	const auto is_valid_vertex = [](const QuadStripVertex &vertex) {
		return vertex.position.is_finite() && vertex.normal.is_normalized() &&
				vertex.uv.is_finite();
	};
	if (!std::ranges::all_of(first, is_valid_vertex) ||
			!std::ranges::all_of(second, is_valid_vertex)) {
		return std::unexpected(invalid_geometry("Quad strip vertices",
				"require finite positions and UVs and unit normals"));
	}

	// Validate both triangles of every quad before writing to the surface.
	for (std::size_t i = 0; i + 1 < first.size(); ++i) {
		const Vector3 &a = first[i].position;
		const Vector3 &b = first[i + 1].position;
		const Vector3 &c = second[i + 1].position;
		const Vector3 &d = second[i].position;
		if (!calculate_face_normal(std::array{ a, b, c }) ||
				!calculate_face_normal(std::array{ a, c, d })) {
			return std::unexpected(invalid_geometry(
					"Quad strip", "contains a degenerate triangle"));
		}
	}

	for (std::size_t i = 0; i + 1 < first.size(); ++i) {
		// Godot clockwise winding.
		emit_vertex(st, first[i]);
		emit_vertex(st, second[i + 1]);
		emit_vertex(st, first[i + 1]);
		emit_vertex(st, first[i]);
		emit_vertex(st, second[i]);
		emit_vertex(st, second[i + 1]);
	}
	return {};
}

Result<void> add_block(SurfaceTool &st,
		const BlockSpec &block_spec,
		const std::optional<UVProjection> &front_projection,
		BlockFaces faces) {
	const auto block_prepared = prepare_block(
			block_spec, front_projection ? &*front_projection : nullptr);
	if (!block_prepared) {
		return std::unexpected(block_prepared.error());
	}

	emit_block(st, *block_prepared, faces);
	return {};
}

Result<void> add_blocks(SurfaceTool &st,
		std::span<const BlockSpec> block_specs,
		const std::optional<UVProjection> &front_projection) {
	if (block_specs.empty()) {
		return {};
	}

	// Validation Pass
	std::vector<PreparedBlock> prepared_blocks;
	prepared_blocks.reserve(block_specs.size());
	std::int64_t block_number = 1;
	for (const BlockSpec &block_spec : block_specs) {
		const auto block_prepared = prepare_block(
				block_spec, front_projection ? &*front_projection : nullptr);
		if (!block_prepared) {
			return std::unexpected(block_prepared.error().with_context(
					String("Block ") + String::num_int64(block_number)));
		}

		prepared_blocks.push_back(*block_prepared);
		++block_number;
	}

	// Emission Pass
	for (const auto &block : prepared_blocks) {
		emit_block(st, block);
	}
	return {};
}

Result<Ref<ArrayMesh>> build_mesh(
		std::span<const SurfaceSpec> surface_specs, const Vector3 &origin) {
	if (!origin.is_finite()) {
		return std::unexpected(
				invalid_geometry("Mesh origin", "must be finite"));
	}
	if (surface_specs.empty()) {
		return std::unexpected(
				invalid_geometry("Mesh", "requires at least one surface"));
	}

	Ref<ArrayMesh> mesh;
	mesh.instantiate();
	std::int64_t surface_number = 1;
	for (const SurfaceSpec &surface_spec : surface_specs) {
		const auto surface_appended = append_surface(
				origin, *mesh.ptr(), surface_spec, surface_number);
		if (!surface_appended) {
			return std::unexpected(surface_appended.error().with_context(
					String("Surface ") + String::num_int64(surface_number)));
		}

		++surface_number;
	}

	return mesh;
}

std::optional<BlockSpec> try_make_beam_between_points(const Vector2 &from,
		const Vector2 &to,
		real_t width,
		real_t depth,
		real_t center_z) {
	if (!from.is_finite() || !to.is_finite() || !is_usable_length(width) ||
			!is_usable_length(depth) || !std::isfinite(center_z)) {
		return std::nullopt;
	}

	const Vector2 delta = to - from;
	const real_t length = delta.length();
	if (!is_usable_length(length)) {
		return std::nullopt;
	}

	const Vector3 center(
			std::midpoint(from.x, to.x), std::midpoint(from.y, to.y), center_z);
	// Keep axis-aligned blocks on their original axes for tiled UVs.
	if (delta.x == 0 || delta.y == 0) {
		const Vector3 size(delta.x == 0 ? width : std::abs(delta.x),
				delta.y == 0 ? width : std::abs(delta.y),
				depth);
		return BlockSpec{ Transform3D(Basis(), center), size };
	}

	const Basis rotation(Vector3(0, 0, 1), delta.angle());
	return BlockSpec{ Transform3D(rotation, center),
		Vector3(length, width, depth) };
}

Ref<SurfaceTool> make_surface_tool() {
	Ref<SurfaceTool> st;
	st.instantiate();
	st->begin(Mesh::PRIMITIVE_TRIANGLES);
	return st;
}

} // namespace octopath_gond::geometry

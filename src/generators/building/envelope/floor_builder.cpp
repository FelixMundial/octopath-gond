#include "floor_builder.h"

#include "geometry/mesh_builder.h"

#include <array>

using namespace godot;
using namespace octopath_gond::diagnostics;
using namespace octopath_gond::geometry;

namespace octopath_gond::building {

namespace {

/// Builds a rectangular slab centered at the supplied local Y coordinate.
Result<Ref<ArrayMesh>> build_slab_mesh(const SlabSpec &spec,
		real_t center_y,
		const Ref<StandardMaterial3D> &material) {
	const auto st = make_surface_tool();

	const auto block_added = add_block(*st.ptr(),
			{ Transform3D(Basis(), Vector3(0, center_y, 0)),
					Vector3(spec.width, spec.thickness, spec.depth) });
	if (!block_added) {
		return std::unexpected(block_added.error());
	}

	return build_mesh(std::array{ SurfaceSpec{ st, material } });
}

} // anonymous namespace

Result<Ref<ArrayMesh>> build_foundation_mesh(
		const SlabSpec &spec, const Ref<StandardMaterial3D> &material) {
	return build_slab_mesh(spec, spec.thickness * real_t{ 0.5 }, material);
}

Result<Ref<ArrayMesh>> build_floor_mesh(
		const SlabSpec &spec, const Ref<StandardMaterial3D> &material) {
	return build_slab_mesh(spec, -spec.thickness * real_t{ 0.5 }, material);
}

} // namespace octopath_gond::building

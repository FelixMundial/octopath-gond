#include "corner_post_builder.h"

#include "diagnostics/diagnostic.h"
#include "geometry/cylinder_builder.h"
#include "geometry/mesh_builder.h"

#include <array>

using namespace godot;
using namespace octopath_gond::diagnostics;
using namespace octopath_gond::geometry;

namespace octopath_gond::building {

Result<Ref<ArrayMesh>> build_corner_post_mesh(const Vector2 &footprint,
		const CornerPostMember &member,
		const Ref<StandardMaterial3D> &material) {
	const Vector2 size = member.footprint.extents();
	const Vector2 center = footprint * real_t{ 0.5 } - member.center_inset;
	const real_t height = member.top - member.bottom;
	const real_t center_y = member.bottom + height * real_t{ 0.5 };
	const auto surface = make_surface_tool();
	for (const real_t x : { -center.x, center.x }) {
		for (const real_t z : { -center.y, center.y }) {
			const auto added = member.footprint.is_cylindrical()
					? add_cylinder(*surface.ptr(),
							  Vector3(x, member.bottom, z),
							  size.x * real_t{ 0.5 },
							  height)
					: add_block(*surface.ptr(),
							  { Transform3D(Basis(), Vector3(x, center_y, z)),
									  Vector3(size.x, height, size.y) });
			if (!added) {
				return std::unexpected(added.error());
			}
		}
	}
	return build_mesh(std::array{ SurfaceSpec{ surface, material } });
}

} // namespace octopath_gond::building

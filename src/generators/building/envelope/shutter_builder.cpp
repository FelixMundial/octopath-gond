#include "shutter_builder.h"

#include "diagnostics/diagnostic.h"
#include "geometry/mesh_builder.h"
#include "geometry/predicates.h"
#include "geometry/uv_projection.h"

#include <array>
#include <cmath>

using namespace godot;
using namespace octopath_gond::diagnostics;
using namespace octopath_gond::geometry;

namespace octopath_gond::building {

namespace {

/// Leaf-local bounds and depth for one shutter.
struct ShutterSpec {
	Rect2 bounds;
	real_t depth;
};

/// Builds a leaf with separate face and edge material surfaces.
Result<Ref<ArrayMesh>> build_shutter_leaf_mesh(const ShutterSpec &spec,
		const Ref<Material> &face,
		const Ref<Material> &edge) {
	const Rect2 &bounds = spec.bounds;
	const real_t half_depth = spec.depth * real_t{ 0.5 };
	const Vector2 lower = bounds.position;
	const Vector2 upper = bounds.get_end();

	// Front corners (+Z).
	const std::array front{ Vector3(lower.x, lower.y, half_depth),
		Vector3(upper.x, lower.y, half_depth),
		Vector3(upper.x, upper.y, half_depth),
		Vector3(lower.x, upper.y, half_depth) };

	// Rear corners (-Z).
	const std::array back{ Vector3(lower.x, lower.y, -half_depth),
		Vector3(upper.x, lower.y, -half_depth),
		Vector3(upper.x, upper.y, -half_depth),
		Vector3(lower.x, upper.y, -half_depth) };

	const auto front_st = make_surface_tool();
	const auto edge_st = make_surface_tool();

	// Exterior and interior faces use the shutter artwork.
	const auto front_uv = UVProjection::normalized_xy(bounds);
	if (!front_uv) {
		return std::unexpected(front_uv.error().with_context("front face"));
	}
	const auto back_uv = UVProjection::normalized_xy(
			bounds, UVProjection::Side::Back);
	if (!back_uv) {
		return std::unexpected(back_uv.error().with_context("back face"));
	}
	if (const auto added = add_face(*front_st.ptr(), front, *front_uv);
			!added) {
		return std::unexpected(added.error().with_context("front face"));
	}
	if (const auto added = add_face(*front_st.ptr(),
				std::array{ back[1], back[0], back[3], back[2] },
				*back_uv);
			!added) {
		return std::unexpected(added.error().with_context("back face"));
	}

	// Narrow edges, ordered bottom, right, top, left.
	for (std::size_t i = 0; i < front.size(); ++i) {
		const std::size_t next = (i + 1) % front.size();
		if (const auto added = add_tiled_face(*edge_st.ptr(),
					std::array{ back[i], back[next], front[next], front[i] });
				!added) {
			return std::unexpected(added.error().with_context("leaf edge"));
		}
	}

	// todo Add the optional painted ironwork overlay.

	return build_mesh(std::array{
			SurfaceSpec{ front_st, face }, SurfaceSpec{ edge_st, edge } });
}

/// Builds fixed hardware with a flat color sampled from the leaf face.
Result<Ref<ArrayMesh>> build_hinge_bracket_mesh(real_t hinge_x,
		real_t mounting_z,
		real_t window_height,
		const Vector3 &size,
		const Ref<Material> &material) {
	const auto st = make_surface_tool();
	for (const real_t height_fraction : { real_t{ 0.3 }, real_t{ 0.7 } }) {
		const Vector3 center(hinge_x,
				window_height * height_fraction,
				mounting_z + size.z * real_t{ 0.5 });
		if (const auto added = add_block(
					*st.ptr(), { Transform3D(Basis(), center), size });
				!added) {
			return std::unexpected(added.error());
		}
	}
	return build_mesh(std::array{ SurfaceSpec{ st, material } });
}

} // namespace

Result<ShutterPair> build_shutters(const Rect2 &opening_bounds,
		real_t mounting_z,
		const OpeningShutterStyle &settings,
		const ShutterMaterials &materials) {
	const real_t leaf_width = (opening_bounds.size.x - settings.center_gap) *
			real_t{ 0.5 };
	const real_t hinge_z = mounting_z + settings.wall_clearance;
	if (!has_usable_area(opening_bounds) || !is_usable_length(leaf_width)) {
		return std::unexpected(
				Failure{ .code = DiagnosticCode::ShutterDoesNotFit,
						.reason = String("fitted opening width ") +
								String::num_real(opening_bounds.size.x) +
								" and shutter_center_gap " +
								String::num_real(settings.center_gap) +
								" do not leave usable shutter leaves" });
	}
	if (!std::isfinite(hinge_z)) {
		return std::unexpected(
				invalid_geometry("Shutter hinge depth", "became non-finite"));
	}

	// Each leaf extends inward from its own window-edge hinge.
	const real_t height = opening_bounds.size.y;
	const ShutterSpec left_spec{
		.bounds = Rect2(0, 0, leaf_width, height),
		.depth = settings.depth,
	};
	const auto left = build_shutter_leaf_mesh(
			left_spec, materials.left.face, materials.edge);
	if (!left) {
		return std::unexpected(left.error().in_component("LeftShutter/Leaf"));
	}
	const ShutterSpec right_spec{
		.bounds = Rect2(-leaf_width, 0, leaf_width, height),
		.depth = settings.depth,
	};
	const auto right = build_shutter_leaf_mesh(
			right_spec, materials.right.face, materials.edge);
	if (!right) {
		return std::unexpected(right.error().in_component("RightShutter/Leaf"));
	}

	const real_t half_width = opening_bounds.size.x * real_t{ 0.5 };
	const real_t angle = Math::deg_to_rad(settings.opening_angle);
	ShutterPair pair{
		.left = {
				.hinge_name = "LeftShutter",
				.hinge_position = Vector3(-half_width, 0, hinge_z),
				.hinge_angle = -angle,
				.mesh = *left,
		},
		.right = {
				.hinge_name = "RightShutter",
				.hinge_position = Vector3(half_width, 0, hinge_z),
				.hinge_angle = angle,
				.mesh = *right,
		},
	};
	if (settings.has_bracket) {
		for (ShutterLeaf *leaf : { &pair.left, &pair.right }) {
			const auto bracket = build_hinge_bracket_mesh(
					leaf->hinge_position.x,
					mounting_z,
					height,
					settings.bracket_size,
					leaf == &pair.left ? materials.left.bracket
									   : materials.right.bracket);
			if (!bracket) {
				return std::unexpected(bracket.error().in_component(
						String(leaf->hinge_name) + "HingeBrackets"));
			}
			leaf->bracket = *bracket;
		}
	}
	return pair;
}

} // namespace octopath_gond::building

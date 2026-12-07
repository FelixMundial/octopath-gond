#include "facade_timber_builder.h"

#include "geometry/mesh_builder.h"
#include "geometry/predicates.h"

#include <algorithm>
#include <array>
#include <vector>

using namespace godot;
using namespace octopath_gond::diagnostics;
using namespace octopath_gond::geometry;

namespace octopath_gond::building {

namespace {

/// Appends the usable span between two horizontal positions on the strip.
void append_strip_piece(std::vector<BlockSpec> &blocks,
		const Rect2 &strip,
		real_t start,
		real_t end,
		real_t depth) {
	const Rect2 piece(start, strip.position.y, end - start, strip.size.y);
	if (!has_usable_area(piece)) {
		return;
	}
	const Vector2 center = piece.get_center();
	blocks.push_back({
			Transform3D(Basis(),
					Vector3(center.x, center.y, depth * real_t{ 0.5 })),
			Vector3(piece.size.x, piece.size.y, depth),
	});
}

/// Clips a horizontal seam strip around the full extent of each mask.
void append_strip(std::vector<BlockSpec> &blocks,
		const Rect2 &strip,
		std::span<const Rect2> masks,
		real_t depth) {
	if (!has_usable_area(strip)) {
		return;
	}
	std::vector<Vector2> blocked;
	for (const Rect2 &mask : masks) {
		const Rect2 overlap = strip.intersection(mask);
		if (overlap.has_area()) {
			blocked.emplace_back(overlap.position.x, overlap.get_end().x);
		}
	}
	std::ranges::sort(blocked, {}, &Vector2::x);

	real_t cursor = strip.position.x;
	for (const Vector2 &interval : blocked) {
		append_strip_piece(blocks, strip, cursor, interval.x, depth);
		cursor = std::max(cursor, interval.y);
	}
	append_strip_piece(blocks, strip, cursor, strip.get_end().x, depth);
}

} // namespace

Result<Ref<ArrayMesh>> build_facade_timber_mesh(const Rect2 &exterior,
		std::span<const Rect2> masks,
		const FacadeTimberStyle &style,
		const Ref<Material> &material) {
	const Vector2 start = exterior.position;
	const Vector2 end = exterior.get_end();
	const real_t half_width = style.width * real_t{ 0.5 };
	std::vector<BlockSpec> blocks;

	const real_t upper_center = style.upper_height == -1
			? end.y - half_width
			: start.y + style.upper_height;
	const real_t upper_start = std::max(start.y, upper_center - half_width);
	const real_t upper_end = std::min(end.y, upper_center + half_width);
	append_strip(blocks,
			Rect2(start.x,
					upper_start,
					exterior.size.x,
					upper_end - upper_start),
			masks,
			style.depth);
	if (style.lower) {
		const real_t midpoint = start.y + style.lower_height;
		const real_t low = std::max(start.y, midpoint - half_width);
		const real_t ceiling =
				is_usable_length(upper_end - upper_start) ? upper_start : end.y;
		const real_t high = std::min(ceiling, midpoint + half_width);
		append_strip(blocks,
				Rect2(start.x, low, exterior.size.x, high - low),
				masks,
				style.depth);
	}

	if (blocks.empty()) {
		return Ref<ArrayMesh>{};
	}
	const auto st = make_surface_tool();
	if (const auto added = add_blocks(*st.ptr(), blocks); !added) {
		return std::unexpected(added.error());
	}
	return build_mesh(std::array{ SurfaceSpec{ st, material } });
}

} // namespace octopath_gond::building

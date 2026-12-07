#ifndef OCTOPATH_GOND_CORNER_POST_RESOLVER_H
#define OCTOPATH_GOND_CORNER_POST_RESOLVER_H

#include "diagnostics/diagnostic.h"
#include "generators/building/model/corner_post_types.h"

#include <vector>

namespace octopath_gond::building {

/// Resolves the mirrored shaft and optional base from validated settings.
/// Checks spacing and vertical extents at their actual placement coordinates.
[[nodiscard]] diagnostics::Result<std::vector<CornerPostMember>>
resolve_corner_posts(const CornerPostStyle &style,
		const godot::Vector2 &footprint,
		godot::real_t foundation_top,
		godot::real_t wall_top);

/// Uses the full exterior span, including any faces owned on adjacent walls.
[[nodiscard]] CornerPostOcclusion resolve_corner_post_occlusion(
		const std::vector<CornerPostMember> &members,
		bool side_facade,
		godot::real_t exterior_span,
		godot::real_t floor_y);

} // namespace octopath_gond::building

#endif

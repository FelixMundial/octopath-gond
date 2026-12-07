#ifndef OCTOPATH_GOND_SURFACE_ROLE_H
#define OCTOPATH_GOND_SURFACE_ROLE_H

#include <cstddef>

namespace octopath_gond::materials {

/// Identifies a building surface whose finish can be assigned in a palette.
/// Roles index the finish and material arrays; Count is a sentinel.
enum class SurfaceRole {
	/// Foundation slab surfaces.
	Foundation,
	/// Interior floor slab surfaces.
	FloorFinish,
	/// Exterior walls and gable walls.
	ExteriorWall,
	/// Outer roof shell.
	RoofCovering,
	/// Underside of the roof shell.
	RoofLining,
	/// Door opening panel.
	DoorPanel,
	/// Window opening panel.
	WindowPanel,
	/// Shared frame, sill or threshold, lattice, and board surfaces.
	OpeningParts,
	/// Front and back faces of shutter leaves.
	ShutterFace,
	/// Narrow edges of shutter leaves.
	ShutterEdge,
	/// Optional artwork for the right shutter leaf.
	ShutterRightFace,
	/// Flush lower course on exterior facade faces.
	BottomWall,
	/// Trim strips covering exterior wall tile borders.
	FacadeTimber,
	/// Corner post shaft and separate base surfaces.
	CornerPost,
	CornerPostBase,
	/// Upward-facing transition strip along the eaves.
	RoofEaveStrip,
	/// Flat or rounded eave and rake perimeter.
	RoofEdge,
	/// Number of assignable roles; not a surface role.
	Count,
};

inline constexpr std::size_t SURFACE_ROLE_COUNT = static_cast<std::size_t>(
		SurfaceRole::Count);

} // namespace octopath_gond::materials

#endif

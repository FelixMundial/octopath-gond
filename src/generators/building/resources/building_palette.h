#ifndef OCTOPATH_GOND_BUILDING_PALETTE_H
#define OCTOPATH_GOND_BUILDING_PALETTE_H

#include "materials/resources/surface_finish.h"

#include <array>
#include <godot_cpp/classes/resource.hpp>

namespace octopath_gond::building {

/// Assigns reusable finishes to building surface roles.
class BuildingPalette : public godot::Resource {
	GDCLASS(BuildingPalette, godot::Resource)

private:
	std::array<godot::Ref<materials::SurfaceFinish>,
			materials::SURFACE_ROLE_COUNT>
			finishes;

	/// Assigns a finish to a role and emits changed when the reference differs.
	template <materials::SurfaceRole role>
	void set_finish(const godot::Ref<materials::SurfaceFinish> &value);

	/// Returns the assigned finish for a role, or an empty reference.
	template <materials::SurfaceRole role>
	[[nodiscard]] godot::Ref<materials::SurfaceFinish> get_finish() const;

protected:
	/// Registers this class's bindings with Godot.
	static void _bind_methods();

public:
	/// Captures each assigned finish, using defaults for unassigned roles.
	[[nodiscard]] materials::BuildingPaletteSnapshot to_snapshot() const;
	/// Returns a palette of default untextured finishes.
	[[nodiscard]] static materials::BuildingPaletteSnapshot default_snapshot();
};

} // namespace octopath_gond::building

#endif

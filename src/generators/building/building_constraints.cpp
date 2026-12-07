#include "building_constraints.h"

namespace octopath_gond::building {

godot::String BuildingConstraints::format_roof_pitch_range_hint() {
	return godot::String::num(MIN_ROOF_PITCH) + "," +
			godot::String::num(MAX_ROOF_PITCH) + ",0.5";
}

} // namespace octopath_gond::building

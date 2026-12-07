#include "opening_types.h"

namespace octopath_gond::building {

godot::real_t ResolvedOpening::mounting_z() const {
	return frame ? frame->style.front_z : panel_z;
}

} // namespace octopath_gond::building

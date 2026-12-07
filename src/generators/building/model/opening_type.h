#ifndef OCTOPATH_GOND_OPENING_TYPE_H
#define OCTOPATH_GOND_OPENING_TYPE_H

namespace octopath_gond::building {

/// Identifies the kind of opening for planning and construction.
enum class OpeningType {
	/// Entrance opening, which may have a threshold.
	Door,
	/// Window opening, which may have shutters.
	Window
};

} // namespace octopath_gond::building

#endif

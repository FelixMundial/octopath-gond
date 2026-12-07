#ifndef OCTOPATH_GOND_BUILDING_CONSTRAINTS_H
#define OCTOPATH_GOND_BUILDING_CONSTRAINTS_H

#include <godot_cpp/core/math_defs.hpp>
#include <godot_cpp/variant/string.hpp>

namespace octopath_gond::building {

/// Shared generation limits and editor hints for building profiles.
struct BuildingConstraints {
	static constexpr godot::real_t MIN_WIDTH{ 3 };
	static constexpr godot::real_t MAX_WIDTH{ 10 };

	static constexpr godot::real_t MIN_DEPTH{ 3 };
	static constexpr godot::real_t MAX_DEPTH{ 10 };

	static constexpr godot::real_t MIN_WALL_HEIGHT = godot::real_t{ 2.4 };
	static constexpr godot::real_t MAX_WALL_HEIGHT{ 4 };

	static constexpr godot::real_t MIN_ROOF_PITCH{ 15 };
	static constexpr godot::real_t MAX_ROOF_PITCH{ 50 };

	static constexpr int MAX_BARS_PER_OPENING = 64;
	static constexpr int MAX_WINDOWS_PER_FACADE = 256;

	/// Each side of the entrance receives the same number of windows.
	static constexpr int MAX_WINDOWS_PER_FLANK = MAX_WINDOWS_PER_FACADE / 2;

	/// Checks both bar counts before their sum is used for allocation.
	[[nodiscard]] static constexpr bool supports_bar_counts(
			int vertical, int horizontal) {
		return vertical >= 0 && vertical <= MAX_BARS_PER_OPENING &&
				horizontal >= 0 &&
				horizontal <= MAX_BARS_PER_OPENING - vertical;
	}

	/// Formats the Godot Inspector range hint for roof pitch in degrees, with a
	/// 0.5-degree step.
	[[nodiscard]] static godot::String format_roof_pitch_range_hint();
};

} //namespace octopath_gond::building

#endif //OCTOPATH_GOND_BUILDING_CONSTRAINTS_H

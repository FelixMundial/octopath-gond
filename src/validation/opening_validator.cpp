#include "opening_validator.h"

#include "diagnostics/diagnostic.h"
#include "field_validator.h"
#include "generators/building/building_constraints.h"
#include "generators/building/model/opening_type.h"
#include "geometry/predicates.h"
#include "numeric_validator.h"

#include <cmath>
#include <utility>

using godot::real_t;
using godot::String;
using namespace octopath_gond::building;
using namespace octopath_gond::geometry;
using namespace octopath_gond::diagnostics;

namespace octopath_gond::validation {

namespace {

/// Checks opening settings shared by doors and windows.
Result<void> validate_common_fields(
		const OpeningStyleSnapshot &style_snapshot) {
	const auto &fit = style_snapshot.fit_style;
	const auto &panel = style_snapshot.panel_style;
	const auto fields = validate_fields({
			{ "preferred_width",
					fit.preferred_width,
					is_usable_length(fit.preferred_width),
					"must be a usable positive width" },
			{ "height",
					fit.height,
					is_usable_length(fit.height),
					"must be a usable positive height" },
			{ "bottom_elevation",
					fit.bottom_elevation,
					is_non_negative_finite(fit.bottom_elevation),
					"must be finite and non-negative" },
			{ "min_wall_above",
					fit.min_wall_above,
					is_non_negative_finite(fit.min_wall_above),
					"must be finite and non-negative" },
			{ "draw_mode",
					static_cast<double>(static_cast<int>(panel.draw_mode)),
					panel.draw_mode == OpeningDrawMode::Framed ||
							panel.draw_mode == OpeningDrawMode::Painted,
					"must be Painted or Framed" },
			{ "opening_failure_policy",
					static_cast<double>(
							static_cast<int>(style_snapshot.failure_policy)),
					style_snapshot.failure_policy ==
									OpeningFailurePolicy::SkipCutout ||
							style_snapshot.failure_policy ==
									OpeningFailurePolicy::UseFallback,
					"must be Skip Cutout or Use Painted Fallback" },
	});
	if (!fields) {
		return fields;
	}
	if (!std::isfinite(fit.bottom_elevation + fit.height)) {
		return std::unexpected(invalid_layout("Opening top",
				"bottom elevation and height must have a finite sum"));
	}
	return {};
}

/// Checks active panel and frame settings.
Result<void> validate_panel(const OpeningPanelStyle &panel) {
	if (panel.inset_z) {
		const real_t inset_z = *panel.inset_z;
		const auto inset = validate_field({
				"inset_z",
				inset_z,
				std::isfinite(inset_z),
				"must be finite when specified",
		});
		if (!inset) {
			return inset;
		}
	}
	if (panel.draw_mode == OpeningDrawMode::Framed) {
		const auto &frame_style = panel.frame_style;
		const auto frame = validate_fields({
				{ "frame_width",
						frame_style.width,
						is_usable_length(frame_style.width),
						"must be a usable positive width" },
				{ "frame_back_z",
						frame_style.back_z,
						std::isfinite(frame_style.back_z),
						"must be finite" },
				{ "frame_front_z",
						frame_style.front_z,
						is_usable_length(
								frame_style.front_z - frame_style.back_z),
						"must leave a usable positive depth ahead of "
						"frame_back_z" },
				{ "frame_uv_mode",
						static_cast<double>(
								static_cast<int>(frame_style.uv_mode)),
						frame_style.uv_mode == UVProjectionMode::Normalized ||
								frame_style.uv_mode ==
										UVProjectionMode::Repeating,
						"must be Repeating or Normalized" },
		});
		if (!frame) {
			return frame;
		}
		if (panel.inset_z &&
				!is_finite_in_closed_range(*panel.inset_z,
						frame_style.back_z,
						frame_style.front_z)) {
			return std::unexpected(invalid_number("inset_z",
					*panel.inset_z,
					"must lie between frame_back_z and frame_front_z"));
		}
	}
	return {};
}

/// Checks the active sill or threshold settings for the opening type.
Result<void> validate_base_member(
		const OpeningBaseMemberStyle &base, OpeningType type) {
	const bool is_door = type == OpeningType::Door;
	return validate_fields({
			{ is_door ? "threshold_width_allowance" : "sill_width_allowance",
					base.width_allowance,
					is_non_negative_finite(base.width_allowance),
					"must be finite and non-negative" },
			{ is_door ? "threshold_height" : "sill_height",
					base.height,
					is_usable_length(base.height),
					"must be a usable positive height" },
			{ is_door ? "threshold_depth" : "sill_depth",
					base.depth,
					is_usable_length(base.depth),
					"must be a usable positive depth" },
			{ is_door ? "threshold_center_z" : "sill_center_z",
					base.center_z,
					std::isfinite(base.center_z),
					"must be finite" },
	});
}

/// Checks lattice bar counts and dimensions.
Result<void> validate_lattice(const OpeningLatticeStyle &lattice) {
	const auto bar_counts = validate_fields({
			{ "vertical_bars",
					static_cast<double>(lattice.vertical_bars),
					lattice.vertical_bars >= 0,
					"must be non-negative" },
			{ "horizontal_bars",
					static_cast<double>(lattice.horizontal_bars),
					lattice.horizontal_bars >= 0,
					"must be non-negative" },
	});
	if (!bar_counts) {
		return bar_counts;
	}
	if (!BuildingConstraints::supports_bar_counts(
				lattice.vertical_bars, lattice.horizontal_bars)) {
		return std::unexpected(invalid_layout("vertical_bars + horizontal_bars",
				String("must be at most ") +
						String::num_int64(
								BuildingConstraints::MAX_BARS_PER_OPENING)));
	}
	if (lattice.vertical_bars > 0 || lattice.horizontal_bars > 0) {
		const auto bars = validate_fields({
				{ "bar_width",
						lattice.bar_width,
						is_usable_length(lattice.bar_width),
						"must be a usable positive width when bars are "
						"enabled" },
				{ "bar_depth",
						lattice.bar_depth,
						is_usable_length(lattice.bar_depth),
						"must be a usable positive depth when bars are "
						"enabled" },
				{ "lattice_offset_z",
						lattice.offset_z,
						std::isfinite(lattice.offset_z),
						"must be finite when bars are enabled" },
		});
		if (!bars) {
			return bars;
		}
	}
	return {};
}

/// Checks board settings when boarding is enabled.
Result<void> validate_boarding(const OpeningStyleSnapshot &style_snapshot) {
	if (style_snapshot.is_boarded) {
		const auto &boarding = style_snapshot.board_style;
		for (const auto &[name, point] :
				{ std::pair{ "board_start", boarding.start },
						std::pair{ "board_end", boarding.end } }) {
			if (!is_in_unit_square(point)) {
				return std::unexpected(invalid_field(name,
						String("(") + String::num_real(point.x) + ", " +
								String::num_real(point.y) +
								") must have both coordinates within [0, 1]"));
			}
		}
		if (boarding.start == boarding.end) {
			return std::unexpected(invalid_field("board_end",
					String("(") + String::num_real(boarding.end.x) + ", " +
							String::num_real(boarding.end.y) +
							") must differ from board_start"));
		}
		const auto board = validate_fields({
				{ "board_width",
						boarding.width,
						is_usable_length(boarding.width),
						"must be a usable positive width" },
				{ "board_depth",
						boarding.depth,
						is_usable_length(boarding.depth),
						"must be a usable positive depth" },
				{ "board_start_overhang",
						boarding.start_overhang,
						is_non_negative_finite(boarding.start_overhang),
						"must be finite and non-negative" },
				{ "board_end_overhang",
						boarding.end_overhang,
						is_non_negative_finite(boarding.end_overhang),
						"must be finite and non-negative" },
		});
		if (!board) {
			return board;
		}
	}
	return {};
}

/// Checks active shutter and bracket settings.
Result<void> validate_shutters(const OpeningShutterStyle &shutters) {
	if (shutters.has_bracket) {
		const auto size = shutters.bracket_size;
		const auto bracket = validate_fields({
				{ "shutter_hinge_bracket_size.x",
						size.x,
						is_usable_length(size.x),
						"must be a usable positive width" },
				{ "shutter_hinge_bracket_size.y",
						size.y,
						is_usable_length(size.y),
						"must be a usable positive height" },
				{ "shutter_hinge_bracket_size.z",
						size.z,
						is_usable_length(size.z),
						"must be a usable positive depth" },
		});
		if (!bracket) {
			return bracket;
		}
	}
	return validate_fields({
			{ "shutter_depth",
					shutters.depth,
					is_usable_length(shutters.depth),
					"must be a usable positive depth" },
			{ "shutter_center_gap",
					shutters.center_gap,
					is_non_negative_finite(shutters.center_gap),
					"must be finite and non-negative" },
			{ "shutter_wall_clearance",
					shutters.wall_clearance,
					is_non_negative_finite(shutters.wall_clearance),
					"must be finite and non-negative" },
			{ "shutter_opening_angle",
					shutters.opening_angle,
					std::isfinite(shutters.opening_angle),
					"must be finite" },
	});
}

/// Validates the selected window style and its active features.
Result<void> validate_window_style(const WindowStyleSnapshot &style) {
	if (const auto common = validate_common_fields(style.opening); !common) {
		return common;
	}
	const auto width = validate_field({
			"min_width",
			style.min_width,
			is_non_negative_finite(style.min_width),
			"must be finite and non-negative",
	});
	if (!width) {
		return width;
	}
	if (const auto panel = validate_panel(style.opening.panel_style); !panel) {
		return panel;
	}
	if (style.opening.panel_style.draw_mode == OpeningDrawMode::Framed) {
		if (style.sill) {
			if (const auto base = validate_base_member(
						*style.sill, OpeningType::Window);
					!base) {
				return base;
			}
		}
		if (const auto lattice = validate_lattice(style.lattice); !lattice) {
			return lattice;
		}
	}
	if (const auto board = validate_boarding(style.opening); !board) {
		return board;
	}
	return style.shutters ? validate_shutters(*style.shutters) : Result<void>{};
}

} // namespace

Result<void> validate_door_style(const DoorStyleSnapshot &style) {
	if (const auto common = validate_common_fields(style.opening); !common) {
		return common;
	}
	if (const auto panel = validate_panel(style.opening.panel_style); !panel) {
		return panel;
	}
	if (style.threshold &&
			style.opening.panel_style.draw_mode == OpeningDrawMode::Framed) {
		if (const auto base = validate_base_member(
					*style.threshold, OpeningType::Door);
				!base) {
			return base;
		}
	}
	return validate_boarding(style.opening);
}

Result<int> validate_window_request(
		const FacadeOpeningsSnapshot &style, bool flanking) {
	const auto &layout = style.layout_style;
	const int count = flanking ? layout.entrance_flanking_window_count
							   : layout.windows_per_wall;
	if (count == 0) {
		return 0;
	}
	const auto budget = validate_range(flanking
					? "style.facade.entrance_flanking_window_count"
					: "style.facade.windows_per_wall",
			count,
			0,
			flanking ? BuildingConstraints::MAX_WINDOWS_PER_FLANK
					 : BuildingConstraints::MAX_WINDOWS_PER_FACADE);
	if (!budget) {
		return std::unexpected(budget.error());
	}
	if (flanking && !is_non_negative_finite(layout.door_window_clearance)) {
		return std::unexpected(
				invalid_number("style.facade.door_window_clearance",
						layout.door_window_clearance,
						"must be finite and non-negative"));
	}
	if (!is_non_negative_finite(layout.window_bay_side_margin)) {
		return std::unexpected(
				invalid_number("style.facade.window_bay_side_margin",
						layout.window_bay_side_margin,
						"must be finite and non-negative"));
	}
	if (const auto valid = validate_window_style(style.window_style); !valid) {
		return std::unexpected(
				valid.error().in_resource("style.facade.window"));
	}
	return count;
}

} // namespace octopath_gond::validation

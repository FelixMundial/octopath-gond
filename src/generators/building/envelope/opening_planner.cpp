#include "opening_planner.h"

#include "diagnostics/diagnostic.h"
#include "generators/building/model/building_style_snapshot.h"
#include "generators/building/model/facade_layout.h"
#include "geometry/predicates.h"
#include "validation/opening_validator.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <optional>

using namespace godot;
using namespace octopath_gond::diagnostics;
using namespace octopath_gond::geometry;
using namespace octopath_gond::validation;

namespace octopath_gond::building {

namespace {

/// One interval with a validated positive count and active bay constraints.
struct WindowPlanSpec {
	StringName facade;
	real_t left;
	real_t right;
	int count;
	real_t wall_height;
	real_t bay_side_margin;
};

/// Selects construction features for a cutout after authored validation.
OpeningPlan make_opening_plan(const Rect2 &bounds,
		OpeningType type,
		const OpeningStyleSnapshot &style,
		const std::optional<OpeningBaseMemberStyle> &base_member) {
	OpeningPlan plan{
		.bounds = bounds,
		.type = type,
		.failure_policy = style.failure_policy,
		.inset_z = style.panel_style.inset_z,
	};
	if (style.panel_style.draw_mode == OpeningDrawMode::Framed) {
		plan.frame = OpeningFramePlan{
			.style = style.panel_style.frame_style,
			.has_panel = style.panel_style.has_panel,
			.base_member = base_member,
		};
	}
	if (style.is_boarded) {
		plan.boarding = style.board_style;
	}
	return plan;
}

/// Selects active window features and limits the generated swing without
/// modifying the authored angle.
OpeningPlan make_window_plan(
		const Rect2 &bounds, const WindowStyleSnapshot &style) {
	auto plan = make_opening_plan(
			bounds, OpeningType::Window, style.opening, style.sill);
	if (plan.frame &&
			(style.lattice.vertical_bars > 0 ||
					style.lattice.horizontal_bars > 0)) {
		plan.frame->lattice = style.lattice;
	}
	plan.shutters = style.shutters;
	if (plan.shutters) {
		auto &angle = plan.shutters->opening_angle;
		angle = std::clamp(angle, real_t{ 0 }, real_t{ 180 });
	}
	return plan;
}

/// Plans a centered entrance if it fits the wall and required margins.
std::optional<Rect2> try_plan_door(real_t half_span,
		real_t top_limit,
		real_t corner_margin,
		const OpeningFitStyle &fit) {
	const real_t door_half = fit.preferred_width * real_t{ 0.5 };
	const real_t door_top = fit.bottom_elevation + fit.height;

	if (door_half + corner_margin > half_span || door_top > top_limit) {
		return std::nullopt;
	}

	return Rect2(
			-door_half, fit.bottom_elevation, fit.preferred_width, fit.height);
}

/// Describes the available space when the requested entrance cannot fit.
Failure door_fit_failure(real_t half_span,
		real_t top_limit,
		real_t corner_margin,
		const OpeningFitStyle &fit) {
	const real_t available_width = std::max(
			real_t{ 0 }, 2 * (half_span - corner_margin));
	const real_t available_height = std::max(
			real_t{ 0 }, top_limit - fit.bottom_elevation);
	return { .code = DiagnosticCode::OpeningDoesNotFit,
		.reason = String("cannot fit a ") +
				String::num_real(fit.preferred_width) + String::utf8(" × ") +
				String::num_real(fit.height) + " door in the available " +
				String::num_real(available_width) + String::utf8(" × ") +
				String::num_real(available_height),
		.subject = "entrance" };
}

/// Validates a requested entrance and reports a fit warning if needed.
Result<std::optional<OpeningPlan>> plan_entrance(
		GenerationDiagnostics &diagnostics,
		const OpeningRegion &region,
		real_t corner_margin,
		const DoorStyleSnapshot &door_style) {
	if (!region.has_entrance) {
		return std::nullopt;
	}

	if (const auto valid = validate_door_style(door_style); !valid) {
		return std::unexpected(valid.error()
						.in_resource("style.facade.door")
						.with_context("entrance"));
	}

	const real_t half_span = region.bounds.size.x * real_t{ 0.5 };
	const real_t top_limit = region.bounds.size.y -
			door_style.opening.fit_style.min_wall_above;
	const auto door_bounds = try_plan_door(
			half_span, top_limit, corner_margin, door_style.opening.fit_style);
	if (!door_bounds) {
		const Failure failure = door_fit_failure(half_span,
				top_limit,
				corner_margin,
				door_style.opening.fit_style);
		diagnostics.warn(failure.in_component(region.facade),
				"Trying the regular window layout.");
		return std::nullopt;
	}
	return make_opening_plan(*door_bounds,
			OpeningType::Door,
			door_style.opening,
			door_style.threshold);
}

/// Fits one window to a bay, returning no plan when the minimum fit fails.
std::optional<Rect2> try_plan_window(real_t clear_width,
		real_t top_limit,
		const WindowStyleSnapshot &style) {
	const auto &fit = style.opening.fit_style;
	const real_t window_width = std::min(fit.preferred_width, clear_width);
	const real_t window_top = fit.bottom_elevation + fit.height;

	if (!is_usable_length(window_width) || window_width < style.min_width ||
			window_top > top_limit) {
		return std::nullopt;
	}

	return Rect2(-window_width * real_t{ 0.5 },
			fit.bottom_elevation,
			window_width,
			fit.height);
}

/// Describes the usable bay dimensions when the requested windows cannot fit.
Failure window_fit_failure(int count,
		real_t clear_width,
		real_t top_limit,
		const WindowStyleSnapshot &style,
		const char *label) {
	const auto &fit = style.opening.fit_style;
	const real_t usable_width = std::max(real_t{ 0 }, clear_width);
	const real_t usable_height = std::max(
			real_t{ 0 }, top_limit - fit.bottom_elevation);
	return Failure{
		.code = DiagnosticCode::OpeningDoesNotFit,
		.reason = String("cannot fit ") + String::num_int64(count) +
				(count == 1 ? " window of preferred size "
							: " windows of preferred size ") +
				String::num_real(fit.preferred_width) + String::utf8(" × ") +
				String::num_real(fit.height) + " (minimum width " +
				String::num_real(style.min_width) + ") in usable bays of " +
				String::num_real(usable_width) + String::utf8(" × ") +
				String::num_real(usable_height),
		.subject = label,
	};
}

/// Plans equally spaced windows and appends them only after all bays succeed.
Result<void> plan_window_interval(std::vector<OpeningPlan> &plans,
		GenerationDiagnostics &diagnostics,
		const WindowPlanSpec &spec,
		const WindowStyleSnapshot &window_style,
		const char *label) {
	const real_t left = spec.left;
	const real_t right = spec.right;
	const int count = spec.count;
	const auto interval_error = [label](const Failure &failure) {
		return std::unexpected(failure.with_context(label));
	};

	if (!std::isfinite(left) || !std::isfinite(right) ||
			!std::isfinite(right - left)) {
		const Failure failure = invalid_layout(String("Window interval [") +
						String::num_real(left) + ", " +
						String::num_real(right) + "]",
				"must have finite endpoints and width");
		return interval_error(failure);
	}

	const real_t bay_width = std::max(
			real_t{ 0 }, (right - left) / static_cast<real_t>(count));
	const real_t clear_width = spec.bay_side_margin >= bay_width * real_t{ 0.5 }
			? real_t{ 0 }
			: bay_width - 2 * spec.bay_side_margin;
	const real_t top_limit = spec.wall_height -
			window_style.opening.fit_style.min_wall_above;
	const auto window_bounds = try_plan_window(
			clear_width, top_limit, window_style);
	if (!window_bounds) {
		const Failure failure = window_fit_failure(
				count, clear_width, top_limit, window_style, label);
		diagnostics.warn(failure.in_component(spec.facade),
				"Omitted the requested windows.");
		return {};
	}

	const auto window_template = make_window_plan(*window_bounds, window_style);
	const bool fills_bay = window_bounds->size.x == bay_width;
	real_t bay_left = left;
	std::vector<OpeningPlan> resolved_plans;
	resolved_plans.reserve(static_cast<std::size_t>(count));
	for (int i = 1; i <= count; ++i) {
		const real_t bay_right = i == count
				? right
				: std::min(right, left + static_cast<real_t>(i) * bay_width);
		auto window_plan = window_template;
		Rect2 &bounds = window_plan.bounds;
		if (fills_bay) {
			bounds.position.x = bay_left;
			bounds.size.x = bay_right - bay_left;
		} else {
			bounds.position.x += std::midpoint(bay_left, bay_right);
			const real_t window_right = bounds.get_end().x;
			if (bounds.position.x < bay_left || window_right > bay_right) {
				bounds.position.x = std::max(bay_left, bounds.position.x);
				bounds.size.x = std::min(window_right, bay_right) -
						bounds.position.x;
			}
		}
		if (bounds.get_end().x > bay_right) {
			bounds.size.x = std::nextafter(bounds.size.x, real_t{ 0 });
		}

		if (!has_usable_area(bounds) || bounds.get_end().x > bay_right) {
			const Failure failure = invalid_layout(
					String("Calculated bounds for bay ") + String::num_int64(i),
					"must have finite endpoints and positive extents");
			return interval_error(failure);
		}
		bay_left = bay_right;
		resolved_plans.push_back(window_plan);
	}

	plans.insert(plans.end(), resolved_plans.begin(), resolved_plans.end());
	return {};
}

/// Plans windows in the two wall intervals left by the entrance and its
/// clearance.
Result<void> plan_flanking_windows(std::vector<OpeningPlan> &plans,
		GenerationDiagnostics &diagnostics,
		const WindowPlanSpec &spec,
		const Rect2 &door_bounds,
		real_t clearance,
		const WindowStyleSnapshot &window_style) {
	auto left_spec = spec;
	left_spec.right = door_bounds.position.x - clearance;
	const auto left_planned = plan_window_interval(plans,
			diagnostics,
			left_spec,
			window_style,
			"left flanking windows");
	if (!left_planned) {
		return left_planned;
	}

	auto right_spec = spec;
	right_spec.left = door_bounds.get_end().x + clearance;
	return plan_window_interval(plans,
			diagnostics,
			right_spec,
			window_style,
			"right flanking windows");
}

} // namespace

Result<std::vector<OpeningPlan>> plan_openings(const OpeningRegion &region,
		const FacadeOpeningsSnapshot &style,
		GenerationDiagnostics &diagnostics) {
	const real_t corner_margin = std::max(
			style.layout_style.facade_corner_margin, region.post_inset);
	const Rect2 &wall_bounds = region.bounds;
	if (!has_usable_area(wall_bounds)) {
		return std::unexpected(
				invalid_layout("Facade bounds", "must have usable spans"));
	}

	std::vector<OpeningPlan> plans;
	const auto entrance_planned = plan_entrance(
			diagnostics, region, corner_margin, style.door_style);
	if (!entrance_planned) {
		return std::unexpected(entrance_planned.error());
	}

	const auto &door_planned = *entrance_planned;
	if (door_planned) {
		plans.push_back(*door_planned);
	}

	const auto count = validate_window_request(style, door_planned.has_value());
	if (!count) {
		return std::unexpected(count.error());
	}
	if (*count == 0) {
		return plans;
	}

	const WindowPlanSpec window_spec{
		.facade = region.facade,
		.left = wall_bounds.position.x + corner_margin,
		.right = wall_bounds.get_end().x - corner_margin,
		.count = *count,
		.wall_height = region.bounds.size.y,
		.bay_side_margin = style.layout_style.window_bay_side_margin,
	};

	const auto windows_planned = door_planned
			? plan_flanking_windows(plans,
					  diagnostics,
					  window_spec,
					  door_planned->bounds,
					  style.layout_style.door_window_clearance,
					  style.window_style)
			: plan_window_interval(plans,
					  diagnostics,
					  window_spec,
					  style.window_style,
					  "regular windows");
	if (!windows_planned) {
		return std::unexpected(windows_planned.error());
	}

	// Order openings from left to right.
	std::ranges::sort(plans, {}, [](const OpeningPlan &plan) {
		return plan.bounds.position.x;
	});

	return plans;
}

} // namespace octopath_gond::building

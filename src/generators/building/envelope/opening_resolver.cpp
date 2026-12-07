#include "opening_resolver.h"

#include "diagnostics/diagnostic.h"
#include "geometry/predicates.h"
#include "validation/numeric_validator.h"

#include <algorithm>
#include <cmath>
#include <numeric>

using namespace godot;
using namespace octopath_gond::diagnostics;
using namespace octopath_gond::geometry;
using namespace octopath_gond::validation;

namespace octopath_gond::building {

namespace {

/// Places a sill below the cutout or extends a door threshold to the inset.
BlockSpec resolve_base_member(const Rect2 &bounds,
		OpeningType type,
		real_t panel_z,
		const OpeningFrameStyle &frame,
		const OpeningBaseMemberStyle &base) {
	const bool is_threshold = type == OpeningType::Door;
	// Recess the window sill's top below the wall reveal to avoid coplanar
	// faces.
	const real_t top_clearance = is_threshold
			? real_t{ 0 }
			: std::min(real_t{ 0.001 }, base.height * real_t{ 0.25 });
	const real_t height = base.height - top_clearance;
	const real_t half_height = height * real_t{ 0.5 };
	const real_t center_y = bounds.position.y +
			(is_threshold ? half_height : -half_height - top_clearance);
	real_t center_z = base.center_z;
	real_t depth = base.depth;
	if (is_threshold) {
		const real_t half_depth = depth * real_t{ 0.5 };
		const real_t back_z = std::min(
				{ center_z - half_depth, frame.back_z, panel_z });
		const real_t front_z = std::max(
				{ center_z + half_depth, frame.front_z, panel_z });
		center_z = std::midpoint(back_z, front_z);
		depth = front_z - back_z;
	}
	const Vector3 center(bounds.get_center().x, center_y, center_z);
	return {
		.transform = Transform3D(Basis(), center),
		.size = Vector3(bounds.size.x + base.width_allowance, height, depth),
	};
}

/// Resolves the panel within a framed opening whose wall placement is valid.
Result<ResolvedOpening> resolve_framed_opening(
		const OpeningPlan &plan, const OpeningFramePlan &frame) {
	const Rect2 &outer_bounds = plan.bounds;
	const real_t width = frame.style.width;
	const real_t threshold_height = plan.type == OpeningType::Door &&
					frame.base_member
			? frame.base_member->height
			: 0;
	const Rect2 panel_bounds(outer_bounds.position.x + width,
			outer_bounds.position.y + threshold_height,
			outer_bounds.size.x - 2 * width,
			outer_bounds.size.y - width - threshold_height);

	const real_t front_z = frame.style.front_z;
	const real_t back_z = frame.style.back_z;
	const real_t panel_z = plan.inset_z.value_or(
			std::midpoint(front_z, back_z));
	const real_t depth = front_z - back_z;
	if (!is_usable_length(width) || !is_usable_length(depth)) {
		return std::unexpected(Failure{ .code = DiagnosticCode::FrameDoesNotFit,
				.reason = "frame width and depth must be usable positive "
						  "lengths" });
	}
	if (!has_usable_area(panel_bounds)) {
		String reason = String("no usable panel area remains in the ") +
				String::num_real(outer_bounds.size.x) + String::utf8(" × ") +
				String::num_real(outer_bounds.size.y) +
				" opening with frame width " + String::num_real(width);
		if (threshold_height > 0) {
			reason += String(" and threshold height ") +
					String::num_real(threshold_height);
		}
		return std::unexpected(Failure{
				.code = DiagnosticCode::FrameDoesNotFit, .reason = reason });
	}
	if (!is_finite_in_closed_range(panel_z, back_z, front_z)) {
		return std::unexpected(Failure{ .code = DiagnosticCode::FrameDoesNotFit,
				.reason = "panel depth must lie within the frame" });
	}

	ResolvedOpeningFrame resolved_frame{
		.style = frame.style,
		.has_panel = frame.has_panel,
		.lattice = frame.lattice,
	};
	if (frame.base_member) {
		resolved_frame.base_member = resolve_base_member(outer_bounds,
				plan.type,
				panel_z,
				frame.style,
				*frame.base_member);
	}
	return ResolvedOpening{
		.outer_bounds = outer_bounds,
		.panel_bounds = panel_bounds,
		.panel_z = panel_z,
		.type = plan.type,
		.frame = resolved_frame,
		.boarding = plan.boarding,
		.shutters = plan.shutters,
	};
}

} // namespace

ResolvedOpening resolve_painted_opening(
		const OpeningPlan &plan, real_t panel_z) {
	return {
		.outer_bounds = plan.bounds,
		.panel_bounds = plan.bounds,
		.panel_z = panel_z,
		.type = plan.type,
		.frame = std::nullopt,
		.boarding = plan.boarding,
		.shutters = plan.shutters,
	};
}

Result<ResolvedOpening> resolve_opening(
		const OpeningPlan &plan, const Rect2 &available_wall) {
	const Rect2 &outer_bounds = plan.bounds;

	if (!has_usable_area(available_wall) || !has_usable_area(outer_bounds) ||
			!available_wall.encloses(outer_bounds)) {
		return std::unexpected(Failure{
				.code = DiagnosticCode::OpeningDoesNotFit,
				.reason = "cutout does not fit the remaining wall span" });
	}

	if (!plan.frame) {
		const real_t panel_z = plan.inset_z.value_or(FALLBACK_PANEL_Z);
		if (!std::isfinite(panel_z)) {
			return std::unexpected(
					invalid_geometry("Painted panel depth", "must be finite"));
		}
		return resolve_painted_opening(plan, panel_z);
	}
	return resolve_framed_opening(plan, *plan.frame);
}

} // namespace octopath_gond::building

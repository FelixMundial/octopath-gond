#include "opening_recovery.h"

#include "generators/building/model/facade_layout.h"
#include "opening_resolver.h"

#include <cstdio>
#include <optional>
#include <utility>

using namespace godot;
using namespace octopath_gond::diagnostics;
using namespace octopath_gond::materials;

namespace octopath_gond::building {

namespace {

/// Formats a per-kind sequence number as a scene node name.
String format_opening_name(OpeningType type, int sequence_number) {
	char name[32];
	std::snprintf(name,
			sizeof(name),
			type == OpeningType::Door ? "Door_%02d" : "Window_%02d",
			sequence_number);
	return name;
}

/// A painted retry changes the frame or depth, never the cutout.
bool can_retry_painted(const OpeningPlan &plan,
		const Result<ResolvedOpening> &resolved,
		DiagnosticCode cause) {
	return plan.failure_policy == OpeningFailurePolicy::UseFallback &&
			cause != DiagnosticCode::OpeningDoesNotFit &&
			(!resolved || resolved->frame ||
					resolved->panel_z != FALLBACK_PANEL_Z);
}

/// Resolves and builds one candidate, applying eligible painted recovery.
std::optional<OpeningMeshes> try_build_opening(const OpeningPlan &plan,
		const Rect2 &available_wall,
		const BuildingMaterials &materials,
		const String &component,
		GenerationDiagnostics &diagnostics) {
	const auto resolved = resolve_opening(plan, available_wall);
	auto attempted = resolved.and_then(
			[&materials](const ResolvedOpening &opening) {
				return build_opening(opening, materials);
			});
	if (attempted) {
		return std::move(*attempted);
	}

	const Failure original = attempted.error().in_component(component);
	if (!can_retry_painted(plan, resolved, original.code)) {
		diagnostics.warn(original, "Kept solid wall.");
		return std::nullopt;
	}

	const auto fallback = resolve_painted_opening(plan, FALLBACK_PANEL_Z);
	auto retried = build_opening(fallback, materials);
	if (!retried) {
		diagnostics.warn(original, "Kept solid wall.", retried.error());
		return std::nullopt;
	}
	diagnostics.warn(original, "Used painted fallback.");
	return std::move(*retried);
}

} // namespace

std::vector<AcceptedOpening> build_openings_with_recovery(
		const OpeningRegion &region,
		std::span<const OpeningPlan> plans,
		const BuildingMaterials &materials,
		GenerationDiagnostics &diagnostics) {
	std::vector<AcceptedOpening> accepted;
	accepted.reserve(plans.size());
	int door_number = 0;
	int window_number = 0;
	const Rect2 &wall = region.bounds;
	real_t cursor = wall.position.x;
	for (const OpeningPlan &plan : plans) {
		const int number = plan.type == OpeningType::Door ? ++door_number
														  : ++window_number;
		const String name = format_opening_name(plan.type, number);
		const Rect2 remaining(cursor,
				wall.position.y,
				wall.get_end().x - cursor,
				wall.size.y);
		auto meshes = try_build_opening(plan,
				remaining,
				materials,
				String(region.facade) + "/" + name,
				diagnostics);
		if (meshes) {
			accepted.push_back({ name, plan.bounds, std::move(*meshes) });
			cursor = plan.bounds.get_end().x;
		}
	}
	return accepted;
}

} // namespace octopath_gond::building

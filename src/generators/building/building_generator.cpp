#include "building_generator.h"

#include "building_assembly.h"
#include "diagnostics/diagnostic_format.h"
#include "profile_resolver.h"

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace godot;
using namespace octopath_gond::building;
using namespace octopath_gond::diagnostics;

void BuildingGenerator::_bind_methods() {
	ClassDB::bind_method(D_METHOD("generate_from_profile", "profile"),
			&BuildingGenerator::generate_from_profile);

	ClassDB::bind_method(D_METHOD("get_last_diagnostics"),
			&BuildingGenerator::get_last_diagnostics);

	ClassDB::bind_method(D_METHOD("clear_material_cache"),
			&BuildingGenerator::clear_material_cache);
}

Node3D *BuildingGenerator::generate_from_profile(
		const Ref<BuildingProfile> &profile) {
	GenerationDiagnostics diagnostics;
	const auto resolved = resolve_profile(profile.ptr());
	const auto building = resolved.and_then(
			[this, &diagnostics](const ResolvedBuildingConfig &config) {
				const auto materials = material_provider_.resolve_materials(
						config.palette, diagnostics);
				return assemble_building(config, materials, diagnostics);
			});
	if (!building) {
		diagnostics.fail(building.error());
	}

	publish_diagnostics(diagnostics);
	return building.value_or(nullptr);
}

void BuildingGenerator::publish_diagnostics(
		const GenerationDiagnostics &diagnostics) {
	TypedArray<Dictionary> report;
	for (const auto &entry : diagnostics.all()) {
		report.push_back(diagnostic_dictionary(entry));
	}
	last_diagnostics_ = report;
	for (std::size_t i = 0; i < diagnostics.all().size(); ++i) {
		const Dictionary entry = report[i];
		const String message = entry["message"];
		if (diagnostics.all()[i].severity == DiagnosticSeverity::Warning) {
			UtilityFunctions::push_warning(message);
		} else {
			UtilityFunctions::push_error(message);
		}
	}
}

TypedArray<Dictionary> BuildingGenerator::get_last_diagnostics() const {
	return last_diagnostics_.duplicate(true);
}

void BuildingGenerator::clear_material_cache() {
	material_provider_.clear();
}

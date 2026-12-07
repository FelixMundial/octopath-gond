#ifndef BUILDING_GENERATOR_H
#define BUILDING_GENERATOR_H

#include "diagnostics/diagnostic.h"
#include "materials/material_provider.h"
#include "resources/building_profile.h"

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace octopath_gond::building {

/// Generates building scenes from profiles and retains the latest diagnostics.
class BuildingGenerator : public godot::RefCounted {
	// NOLINTNEXTLINE(modernize-use-auto)
	GDCLASS(BuildingGenerator, godot::RefCounted)

private:
	materials::MaterialProvider material_provider_;
	godot::TypedArray<godot::Dictionary> last_diagnostics_;

	/// Replaces the complete report before logging each outcome once.
	void publish_diagnostics(
			const diagnostics::GenerationDiagnostics &diagnostics);

protected:
	/// Registers this class's bindings with Godot.
	static void _bind_methods();

public:
	/// Generates a new, unparented building root from a validated profile.
	/// Returns nullptr on failure; inspect get_last_diagnostics() for details.
	/// The caller must add a successful result to a scene tree or free it.
	[[nodiscard("The generated building must be used or freed")]]
	godot::Node3D *generate_from_profile(
			const godot::Ref<BuildingProfile> &profile);

	/// Returns a deep copy of the latest warnings followed by any fatal error.
	/// Each dictionary contains severity ("warning" or "error"), code,
	/// component, property, message and recovery. The message includes the
	/// recovery. Unavailable component, property or recovery strings are empty.
	/// Shared warnings also list additional authored paths in the optional
	/// PackedStringArray related_properties.
	[[nodiscard]] godot::TypedArray<godot::Dictionary> get_last_diagnostics()
			const;

	/// Discards atlas images, extractions, artwork measurements and materials.
	/// Previously generated buildings retain their material references.
	void clear_material_cache();
};

} //namespace octopath_gond::building

#endif

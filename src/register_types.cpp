#include "register_types.h"

#include <gdextension_interface.h>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

#include "example/example_class.h"
#include "generators/building/building_generator.h"
#include "generators/building/resources/building_profile.h"
#include "generators/building/resources/building_style.h"
#include "generators/building/resources/opening_style.h"
#include "materials/resources/surface_finish.h"
#include "materials/resources/texture_atlas.h"

using namespace godot;
using namespace octopath_gond::building;
using namespace octopath_gond::materials;

void initialize_gdextension_types(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}
	GDREGISTER_CLASS(ExampleClass);
	GDREGISTER_ABSTRACT_CLASS(OpeningStyle);
	GDREGISTER_CLASS(DoorStyle);
	GDREGISTER_CLASS(WindowStyle);
	GDREGISTER_CLASS(TextureAtlas);
	GDREGISTER_CLASS(SurfaceFinish);
	GDREGISTER_CLASS(BuildingPalette);
	GDREGISTER_CLASS(FacadeStyle);
	GDREGISTER_CLASS(RoofStyle);
	GDREGISTER_CLASS(FoundationStyle);
	GDREGISTER_CLASS(FloorStyle);
	GDREGISTER_CLASS(BuildingStyle);
	GDREGISTER_CLASS(BuildingProfile);
	GDREGISTER_CLASS(BuildingGenerator);
}

void uninitialize_gdextension_types(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {}
}

extern "C" {
// Initialization
/// Configures Godot to call the extension initialization and termination hooks.
GDExtensionBool GDE_EXPORT octopath_gond_library_init(
		GDExtensionInterfaceGetProcAddress p_get_proc_address,
		GDExtensionClassLibraryPtr p_library,
		GDExtensionInitialization *r_initialization) {
	GDExtensionBinding::InitObject init_obj(
			p_get_proc_address, p_library, r_initialization);
	init_obj.register_initializer(initialize_gdextension_types);
	init_obj.register_terminator(uninitialize_gdextension_types);
	init_obj.set_minimum_library_initialization_level(
			MODULE_INITIALIZATION_LEVEL_SCENE);

	return init_obj.init();
}
}

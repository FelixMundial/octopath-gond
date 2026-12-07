#ifndef OCTOPATH_GOND_SHUTTER_BUILDER_H
#define OCTOPATH_GOND_SHUTTER_BUILDER_H

#include "diagnostics/diagnostic.h"
#include "generators/building/model/opening_style_snapshot.h"

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace octopath_gond::building {

/// One shutter mesh with its hinge placement and rotation in radians.
struct ShutterLeaf {
	godot::StringName hinge_name;
	godot::Vector3 hinge_position;
	godot::real_t hinge_angle;

	godot::Ref<godot::ArrayMesh> mesh;
	/// Optional bracket in opening-local coordinates, outside the rotating
	/// hinge.
	godot::Ref<godot::ArrayMesh> bracket;
};

/// Left and right shutter leaves, ready for scene assembly.
struct ShutterPair {
	ShutterLeaf left;
	ShutterLeaf right;
};

/// One leaf's artwork and matching untextured hinge hardware.
struct ShutterLeafMaterials {
	godot::Ref<godot::Material> face;
	godot::Ref<godot::Material> bracket;
};

/// Both leaves share a single edge finish.
struct ShutterMaterials {
	ShutterLeafMaterials left;
	ShutterLeafMaterials right;
	godot::Ref<godot::Material> edge;
};

/// Builds both leaves from a validated plan with an angle in [0, 180] degrees.
[[nodiscard]] diagnostics::Result<ShutterPair> build_shutters(
		const godot::Rect2 &opening_bounds,
		godot::real_t mounting_z,
		const OpeningShutterStyle &settings,
		const ShutterMaterials &materials);

} // namespace octopath_gond::building

#endif

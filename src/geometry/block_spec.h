#ifndef OCTOPATH_GOND_BLOCK_SPEC_H
#define OCTOPATH_GOND_BLOCK_SPEC_H

#include <godot_cpp/variant/transform3d.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace octopath_gond::geometry {

/// A block described by its local dimensions and transform.
struct BlockSpec {
	/// Proper rotation and translation.
	godot::Transform3D transform;
	/// Full dimensions along the block's local axes.
	godot::Vector3 size;
};

} // namespace octopath_gond::geometry

#endif

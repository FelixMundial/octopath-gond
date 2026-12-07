#ifndef OCTOPATH_GOND_FACADE_ASSEMBLY_H
#define OCTOPATH_GOND_FACADE_ASSEMBLY_H

#include "diagnostics/diagnostic.h"

#include <godot_cpp/classes/node3d.hpp>

namespace octopath_gond::building {

struct FacadePlacement;
struct FacadeMeshes;

/// Attaches a complete facade to the candidate root. A shutter pair can be
/// omitted with a warning. Discard the candidate on any other failure.
[[nodiscard]] diagnostics::Result<void> assemble_facade(godot::Node3D &root,
		const FacadePlacement &placement,
		const FacadeMeshes &meshes,
		diagnostics::GenerationDiagnostics &diagnostics);

} // namespace octopath_gond::building

#endif

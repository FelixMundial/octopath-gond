#include "building_palette.h"

#include <godot_cpp/core/class_db.hpp>
#include <string_view>

using namespace godot;
using namespace octopath_gond::materials;

namespace octopath_gond::building {

namespace {

/// Indexed by SurfaceRole and checked against each property at binding time.
constexpr std::array FINISH_PROPERTIES{ "foundation",
	"floor_finish",
	"exterior_wall",
	"roof_covering",
	"roof_lining",
	"door_panel",
	"window_panel",
	"opening_parts",
	"shutter_face",
	"shutter_edge",
	"shutter_right_face",
	"bottom_wall",
	"facade_timber",
	"corner_post",
	"corner_post_base",
	"roof_eave_strip",
	"roof_edge" };
static_assert(FINISH_PROPERTIES.size() == SURFACE_ROLE_COUNT);

} // namespace

BuildingPaletteSnapshot BuildingPalette::default_snapshot() {
	BuildingPaletteSnapshot snapshot;
	snapshot.finishes.fill(SurfaceFinish::default_snapshot());
	const auto assign_finish_defaults = [&snapshot](SurfaceRole role,
												Color fallback,
												bool repeat = true) {
		auto &finish = snapshot.finishes[static_cast<std::size_t>(role)];
		finish.fallback_color = fallback;
		finish.repeat = repeat;
	};

	assign_finish_defaults(SurfaceRole::Foundation, Color(0.45f, 0.45f, 0.45f));
	assign_finish_defaults(
			SurfaceRole::FloorFinish, Color(0.38f, 0.25f, 0.18f));
	assign_finish_defaults(
			SurfaceRole::FacadeTimber, Color(0.40f, 0.25f, 0.20f));
	assign_finish_defaults(SurfaceRole::CornerPost, Color(0.40f, 0.25f, 0.20f));
	assign_finish_defaults(
			SurfaceRole::CornerPostBase, Color(0.45f, 0.45f, 0.45f));
	assign_finish_defaults(
			SurfaceRole::ExteriorWall, Color(0.78f, 0.72f, 0.6f));
	assign_finish_defaults(
			SurfaceRole::RoofCovering, Color(0.48f, 0.22f, 0.15f));
	assign_finish_defaults(SurfaceRole::RoofLining, Color(0.36f, 0.25f, 0.20f));
	assign_finish_defaults(
			SurfaceRole::DoorPanel, Color(0.40f, 0.25f, 0.20f), false);
	assign_finish_defaults(
			SurfaceRole::WindowPanel, Color(0.35f, 0.50f, 0.55f), false);
	assign_finish_defaults(
			SurfaceRole::OpeningParts, Color(0.40f, 0.25f, 0.20f));
	assign_finish_defaults(
			SurfaceRole::ShutterFace, Color(0.35f, 0.50f, 0.55f), false);
	assign_finish_defaults(
			SurfaceRole::ShutterEdge, Color(0.40f, 0.30f, 0.25f));
	snapshot.finishes[static_cast<std::size_t>(SurfaceRole::ShutterRightFace)] =
			snapshot.finishes[static_cast<std::size_t>(
					SurfaceRole::ShutterFace)];

	snapshot.finishes[static_cast<std::size_t>(SurfaceRole::RoofEdge)] =
			snapshot.finishes[static_cast<std::size_t>(
					SurfaceRole::RoofLining)];
	return snapshot;
}

template <SurfaceRole role>
void BuildingPalette::set_finish(const Ref<SurfaceFinish> &value) {
	auto &finish = finishes[static_cast<std::size_t>(role)];
	if (finish != value) {
		finish = value;
		emit_changed();
	}
}

template <SurfaceRole role>
Ref<SurfaceFinish> BuildingPalette::get_finish() const {
	return finishes[static_cast<std::size_t>(role)];
}

void BuildingPalette::_bind_methods() {
#define BIND_ASSIGNMENT(name, role)                                            \
	static_assert(std::string_view(FINISH_PROPERTIES[static_cast<std::size_t>( \
						  SurfaceRole::role)]) == #name);                      \
	ClassDB::bind_method(D_METHOD("set_" #name, "value"),                      \
			&BuildingPalette::set_finish<SurfaceRole::role>);                  \
	ClassDB::bind_method(D_METHOD("get_" #name),                               \
			&BuildingPalette::get_finish<SurfaceRole::role>);                  \
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT,                                 \
						 #name,                                                \
						 PROPERTY_HINT_RESOURCE_TYPE,                          \
						 "SurfaceFinish"),                                     \
			"set_" #name,                                                      \
			"get_" #name)

	ADD_GROUP("Roof", "roof_");
	BIND_ASSIGNMENT(roof_covering, RoofCovering);
	BIND_ASSIGNMENT(roof_eave_strip, RoofEaveStrip);
	BIND_ASSIGNMENT(roof_edge, RoofEdge);
	BIND_ASSIGNMENT(roof_lining, RoofLining);

	ADD_GROUP("Foundation", "");
	BIND_ASSIGNMENT(foundation, Foundation);

	ADD_GROUP("Floor", "floor_");
	BIND_ASSIGNMENT(floor_finish, FloorFinish);

	ADD_GROUP("Facade", "");
	BIND_ASSIGNMENT(exterior_wall, ExteriorWall);
	BIND_ASSIGNMENT(bottom_wall, BottomWall);
	BIND_ASSIGNMENT(facade_timber, FacadeTimber);
	BIND_ASSIGNMENT(corner_post, CornerPost);
	BIND_ASSIGNMENT(corner_post_base, CornerPostBase);

	ADD_GROUP("Openings", "");
	BIND_ASSIGNMENT(door_panel, DoorPanel);
	BIND_ASSIGNMENT(window_panel, WindowPanel);
	BIND_ASSIGNMENT(opening_parts, OpeningParts);

	ADD_SUBGROUP("Shutters", "shutter_");
	BIND_ASSIGNMENT(shutter_face, ShutterFace);
	BIND_ASSIGNMENT(shutter_right_face, ShutterRightFace);
	BIND_ASSIGNMENT(shutter_edge, ShutterEdge);

#undef BIND_ASSIGNMENT
}

BuildingPaletteSnapshot BuildingPalette::to_snapshot() const {
	auto snapshot = default_snapshot();
	for (std::size_t i = 0; i < finishes.size(); ++i) {
		if (finishes[i].is_valid()) {
			snapshot.finishes[i] = finishes[i]->to_snapshot();
			snapshot.properties[i] = FINISH_PROPERTIES[i];
		}
	}

	constexpr auto right = static_cast<std::size_t>(
			SurfaceRole::ShutterRightFace);
	if (finishes[right].is_null()) {
		snapshot.finishes[right] = snapshot.finishes[static_cast<std::size_t>(
				SurfaceRole::ShutterFace)];
	}
	constexpr auto roof_edge = static_cast<std::size_t>(SurfaceRole::RoofEdge);
	if (finishes[roof_edge].is_null()) {
		snapshot.finishes[roof_edge] =
				snapshot.finishes[static_cast<std::size_t>(
						SurfaceRole::RoofLining)];
	}
	return snapshot;
}

} // namespace octopath_gond::building

extends SceneTree

const Fixtures = preload("style_fixtures.gd")
const GeometryTests = preload("geometry_test.gd")
const MaterialTests = preload("material_provider_test.gd")
const DockTests = preload("editor/dock_test.gd")
const SAMPLE_PROFILE = preload("res://addons/octopath-gond/config/profile/house.tres")

var _failures := 0
var _case := ""


func _initialize() -> void:
	_run.call_deferred()


func _run() -> void:
	var generator := BuildingGenerator.new()
	if "--western-house" in OS.get_cmdline_user_args():
		_check_western_house(generator)
		if _failures == 0:
			print("Western House 01 regression passed.")
		quit(0 if _failures == 0 else 1)
		return
	_check_opening_defaults(generator)
	var profile := BuildingProfile.new()
	_case = "profile"
	_expect(profile.style == null, "new recipe requires a selected style")
	_expect(profile.footprint_size == Vector2(5, 5), "default footprint")

	_check_western_house(generator)
	_check_profile_round_trip(generator)
	_check_window_round_trip_and_edit(generator)
	_check_generation_limits(generator)
	_check_roof_overhangs(generator)
	_check_roof_edge_radius(generator)
	_check_roof_edge_finish(generator)
	_check_scene_assembly(generator)
	_check_facade_recovery(generator)
	_check_generation_diagnostics(generator)
	_check_window_planning_diagnostics(generator)
	_check_construction_settings(generator)
	_check_corner_post_validation(generator)
	_check_active_opening_settings(generator)
	_check_derived_dimensions(generator)
	_check_window_limits_and_angles(generator)
	_check_opening_hardening(generator)
	_check_touching_bays(generator)
	_failures += GeometryTests.new().run()
	_failures += MaterialTests.new().run()
	_failures += DockTests.new().run(root)

	if _failures == 0:
		print("Octopath Gond refactor regression passed.")
	quit(0 if _failures == 0 else 1)


func _check_generation_diagnostics(generator: BuildingGenerator) -> void:
	_case = "generation diagnostics"
	var building := generator.generate_from_profile(SAMPLE_PROFILE)
	_expect(building != null, "initial valid recipe generates")
	if building != null:
		_expect(building.get_parent() == null and building.get_node("Interior/Floor").owner == building,
			"success returns a detached root that owns its descendants")
		building.free()
	_expect(generator.get_last_diagnostics().is_empty(), "clean success has no diagnostics")
	_expect_generation(generator, BuildingProfile.new(), false, "missing style fails the attempt")
	var diagnostics: Array = generator.get_last_diagnostics()
	_expect(diagnostics.size() == 1 and diagnostics[0].severity == "error"
		and diagnostics[0].get("code") == "invalid_field"
		and diagnostics[0].get("property") == "style"
		and diagnostics[0].get("component") == "" and diagnostics[0].get("recovery") == ""
		and not diagnostics[0].message.is_empty(), "one fatal diagnostic names the missing style")
	if diagnostics.size() == 1:
		var copy: Array = generator.get_last_diagnostics()
		copy[0].message = "edited by caller"
		_expect(diagnostics[0].message != copy[0].message, "diagnostic dictionaries are independent copies")
	_expect_generation(generator, SAMPLE_PROFILE, true, "generation succeeds after a failure")
	_expect(generator.get_last_diagnostics().is_empty(), "next attempt replaces stale messages")
	_expect(diagnostics.size() == 1, "the previous result survives later attempts")


func _check_window_planning_diagnostics(generator: BuildingGenerator) -> void:
	_case = "window planning diagnostics"
	var profile := SAMPLE_PROFILE.duplicate() as BuildingProfile
	profile.style = profile.style.duplicate(true) as BuildingStyle
	var style := profile.style
	style.facade.windows_per_wall = 0
	style.facade.entrance_flanking_window_count = 0
	style.facade.window.height = -1.0
	style.facade.window_bay_side_margin = INF
	style.facade.door_window_clearance = -1.0
	_expect_generation(generator, profile, true, "zero requested windows leave invalid inactive dimensions unused")
	_expect(generator.get_last_diagnostics().is_empty(), "zero requested windows are silent")
	style.facade.windows_per_wall = -1
	_expect_generation(generator, profile, false, "negative window count is rejected")
	_expect(generator.get_last_diagnostics()[0].property == "style.facade.windows_per_wall", "invalid count names its property")
	style.facade.windows_per_wall = 1
	style.facade.facade_corner_margin = INF
	_expect_generation(generator, profile, false, "non-finite corner margin is rejected")
	_expect(generator.get_last_diagnostics()[0].property == "style.facade.facade_corner_margin", "non-finite margin names its property")
	style.facade.facade_corner_margin = 0.2
	style.facade.window_bay_side_margin = 5.0
	_expect_generation(generator, profile, false, "invalid active window height is fatal even in a narrow bay")
	var diagnostics := generator.get_last_diagnostics()
	_expect(diagnostics.size() == 1 and diagnostics[0].severity == "error"
		and diagnostics[0].get("code") == "invalid_field"
		and diagnostics[0].get("component") == "BackFacade"
		and diagnostics[0].get("property") == "style.facade.window.height",
		"invalid height identifies the facade and property")
	style.facade.window.height = 1.0
	style.facade.window_bay_side_margin = 0.0
	style.facade.door_window_clearance = 0.15
	style.facade.window.vertical_bars = 0
	style.facade.window.horizontal_bars = 0
	style.facade.window.bar_depth = -1.0
	style.facade.windows_per_wall = 0
	style.facade.entrance_flanking_window_count = 1
	style.facade.door_window_clearance = 3.0
	var building := generator.generate_from_profile(profile)
	diagnostics = generator.get_last_diagnostics()
	_expect(building != null and building.has_node("FrontFacade/Door_01")
		and building.has_node("FrontFacade/Wall") and not building.has_node("FrontFacade/Window_01"),
		"exhausted flanking intervals retain the door and solid wall")
	_expect(diagnostics.size() == 2 and diagnostics[0].severity == "warning"
		and diagnostics[0].code == "opening_does_not_fit" and diagnostics[1].code == "opening_does_not_fit"
		and diagnostics[1].severity == "warning" and diagnostics[0].component == "FrontFacade"
		and diagnostics[1].component == "FrontFacade",
		"one contextual fit warning per flanking interval")
	if building != null:
		building.free()
	style.facade.door.preferred_width = 20.0
	style.facade.windows_per_wall = 1
	building = generator.generate_from_profile(profile)
	diagnostics = generator.get_last_diagnostics()
	_expect(building != null and building.has_node("FrontFacade/Window_01")
		and not building.has_node("FrontFacade/Door_01"), "unfit entrance gives way to regular windows")
	_expect(diagnostics.size() == 1 and diagnostics[0].severity == "warning"
		and diagnostics[0].code == "opening_does_not_fit" and diagnostics[0].component == "FrontFacade", "unfit entrance produces one warning")
	if building != null:
		building.free()

	style.facade.window.height = -1.0
	_expect_generation(generator, profile, false, "invalid regular window after entrance fit warning")
	diagnostics = generator.get_last_diagnostics()
	_expect(diagnostics.size() == 2 and diagnostics[0].get("code") == "opening_does_not_fit"
		and diagnostics[0].severity == "warning" and diagnostics[0].get("component") == "FrontFacade"
		and diagnostics[1].severity == "error" and diagnostics[1].get("property") == "style.facade.window.height",
		"confirmed warnings precede the fatal error even when planning fails")


func _check_touching_bays(generator: BuildingGenerator) -> void:
	_case = "touching facade bays"
	var profile := SAMPLE_PROFILE.duplicate() as BuildingProfile
	profile.footprint_size = Vector2(4, 5)
	profile.style = Fixtures.copy_building_style(profile.style)
	var style := profile.style
	style.facade.timber_enabled = false
	style.facade.facade_corner_margin = 0.0
	style.facade.window_bay_side_margin = 0.0
	style.facade.windows_per_wall = 5
	var building := generator.generate_from_profile(profile)
	_expect(building != null, "five touching bays that require float rounding generate")
	if building != null:
		var back := building.get_node_or_null("BackFacade")
		_expect(back != null and back.find_children("Window_*", "", false).size() == 5,
			"the wall sweep retains all five touching cutouts")
		building.free()

	style.facade.window = style.facade.window.duplicate() as WindowStyle
	style.facade.windows_per_wall = 10
	style.facade.window.preferred_width = 0.3999999761581421
	style.facade.window.min_width = 0.2
	building = generator.generate_from_profile(profile)
	_expect(building != null, "ten nearly touching bays generate")
	if building != null:
		var back := building.get_node_or_null("BackFacade")
		_expect(back != null and back.find_children("Window_*", "", false).size() == 10,
			"rounding retains all ten nearly touching cutouts")
		building.free()
	style.facade.window.preferred_width = 0.8
	style.facade.window.min_width = 0.4

	style.facade.windows_per_wall = 257
	_expect_generation(generator, profile, false, "window count above the facade budget")
	style.facade.windows_per_wall = 5
	style.facade.entrance_flanking_window_count = 129
	_expect_generation(generator, profile, false, "combined flankers above the facade budget")
	style.facade.entrance_flanking_window_count = 1
	style.facade.window_bay_side_margin = -0.1
	_expect_generation(generator, profile, false, "negative bay margin is invalid")


func _check_opening_hardening(generator: BuildingGenerator) -> void:
	_case = "opening hardening"
	var profile := SAMPLE_PROFILE.duplicate() as BuildingProfile
	profile.style = Fixtures.copy_building_style(profile.style)
	var style := profile.style
	style.facade.door = style.facade.door.duplicate() as DoorStyle
	style.facade.window = style.facade.window.duplicate() as WindowStyle
	style.facade.windows_per_wall = 0 # Keep the two entrance flankers as the window fixtures.

	style.facade.door.frame_back_z = -0.28
	style.facade.door.has_inset_z = true
	style.facade.door.inset_z = -0.17
	var building := generator.generate_from_profile(profile)
	_expect(building != null, "custom inset recipe generates")
	if building != null:
		var door := building.get_node_or_null("FrontFacade/Door_01") as MeshInstance3D
		_expect(door != null, "framed door remains present")
		if door != null:
			var vertices: PackedVector3Array = door.mesh.surface_get_arrays(0)[Mesh.ARRAY_VERTEX]
			var threshold_min_z := INF
			var threshold_max_z := -INF
			for vertex in vertices:
				# The single threshold projects beyond the two jambs.
				if absf(vertex.x) > style.facade.door.preferred_width * 0.5:
					threshold_min_z = minf(threshold_min_z, vertex.z)
					threshold_max_z = maxf(threshold_max_z, vertex.z)
			_expect(is_equal_approx(threshold_min_z, -0.28)
				and threshold_min_z <= style.facade.door.inset_z
				and is_equal_approx(threshold_max_z, 0.13),
				"threshold reaches the frame back and inset and keeps its front projection")

		var left := building.get_node_or_null("FrontFacade/Window_01/LeftShutter") as Node3D
		var right := building.get_node_or_null("FrontFacade/Window_01/RightShutter") as Node3D
		_expect(left != null and right != null, "both window hinges exist")
		if left != null and right != null:
			var right_transform := right.transform
			left.rotation.y = 0.0
			_expect(right.transform == right_transform and left.has_node("Leaf") and right.has_node("Leaf"),
				"shutter leaves move around separate hinges")
		building.free()

	style.facade.door.threshold_enabled = false
	style.facade.window.vertical_bars = 64
	style.facade.window.horizontal_bars = 0
	building = generator.generate_from_profile(profile)
	_expect(building != null, "64 lattice bars are supported")
	if building != null:
		var door := building.get_node_or_null("FrontFacade/Door_01") as MeshInstance3D
		_expect(door != null and is_equal_approx(door.mesh.get_aabb().size.x, style.facade.door.preferred_width),
			"disabling the threshold removes the projection beyond the jambs")
		_expect(building.has_node("FrontFacade/Window_01"), "64 bars retain the framed opening")
		building.free()

	style.facade.window.horizontal_bars = 1
	_expect_generation(generator, profile, false, "65 bars across both axes are invalid")
	_expect(generator.get_last_diagnostics()[0].code == "invalid_layout",
		"invalid bar count identifies the combined limit")
	style.facade.window.vertical_bars = 0
	style.facade.window.horizontal_bars = 0
	style.facade.window.bar_width = 0.0
	building = generator.generate_from_profile(profile)
	_expect(building != null and building.has_node("FrontFacade/Window_01"),
		"zero bars accept an unused bar width")
	if building != null:
		building.free()

	style.facade.window.board_enabled = true
	var board_end := style.facade.window.board_end
	style.facade.window.board_end = style.facade.window.board_start
	for policy in [0, 1]:
		style.facade.window.opening_failure_policy = policy
		_expect_generation(generator, profile, false, "malformed board is fatal under policy %d" % policy)
		_expect(generator.get_last_diagnostics()[0].property == "style.facade.window.board_end", "malformed board names its property")

	style.facade.window.board_end = board_end
	style.facade.window.sill_center_z = 1.0e20
	building = generator.generate_from_profile(profile)
	_expect_window_panel_z(building, -0.10) # Painted fallback still carries the requested board.
	if building != null:
		var opening := building.get_node_or_null("FrontFacade/Window_01") as MeshInstance3D
		_expect(opening != null and opening.mesh.get_surface_count() == 2, "painted retry keeps the board")
		building.free()
	_expect_opening_warnings(generator, "invalid_geometry")
	style.facade.window.board_end_overhang = 1.0e30
	_expect_skipped_windows(generator, profile, "valid construction failure also exhausts painted fallback")
	_expect_opening_warnings(generator, "invalid_geometry")
	var retry_report := generator.get_last_diagnostics()
	style.facade.window.opening_failure_policy = 0
	_expect_skipped_windows(generator, profile, "skip policy keeps solid wall on a valid construction failure")
	_expect_opening_warnings(generator, "invalid_geometry")
	var skip_report := generator.get_last_diagnostics()
	_expect(not retry_report.is_empty() and not skip_report.is_empty()
		and retry_report[0].message != skip_report[0].message,
		"the displayed warning distinguishes an exhausted retry from a direct skip")
	style.facade.window.board_enabled = false
	style.facade.window.sill_center_z = 0.04
	style.facade.window.shutter_center_gap = 2.0
	building = generator.generate_from_profile(profile)
	_expect(building != null and building.has_node("FrontFacade/Window_01")
		and not building.has_node("FrontFacade/Window_01/LeftShutter")
		and not building.has_node("FrontFacade/Window_01/RightShutter"),
		"unbuildable requested shutter pair leaves the opening intact")
	_expect_opening_warnings(generator, "shutter_does_not_fit")
	if building != null:
		building.free()
	style.facade.window.shutter_depth = -0.05
	_expect_generation(generator, profile, false, "malformed active shutter is fatal")
	_expect(generator.get_last_diagnostics()[0].property == "style.facade.window.shutter_depth", "malformed shutter names its property")


func _expect_opening_warnings(generator: BuildingGenerator, code: String) -> void:
	var diagnostics := generator.get_last_diagnostics()
	_expect(diagnostics.size() == 2, "one warning per flanking window")
	for i in diagnostics.size():
		var diagnostic := diagnostics[i]
		_expect(diagnostic.severity == "warning" and diagnostic.code == code
			and diagnostic.component == "FrontFacade/Window_%02d" % (i + 1)
			and not diagnostic.recovery.is_empty(), "warning identifies the opening and reports recovery")


func _expect_skipped_windows(generator: BuildingGenerator, profile: BuildingProfile, label: String) -> void:
	var building := generator.generate_from_profile(profile)
	_expect(building != null, label + " leaves a complete structure")
	if building == null:
		return
	_expect(building.has_node("FrontFacade/Wall") and building.has_node("FrontFacade/Door_01")
		and not building.has_node("FrontFacade/Window_01")
		and not building.has_node("FrontFacade/Window_02"), label)
	building.free()


func _check_construction_settings(generator: BuildingGenerator) -> void:
	_case = "construction settings"
	var profile := SAMPLE_PROFILE.duplicate() as BuildingProfile
	var custom := Fixtures.copy_building_style(SAMPLE_PROFILE.style)
	custom.floor.thickness = 0.2
	custom.foundation.height = 0.15
	for style: BuildingStyle in [custom, SAMPLE_PROFILE.style]:
		profile.style = style
		var thickness := 0.2 if style == custom else 0.05
		var building := generator.generate_from_profile(profile)
		_expect(building != null, "construction recipe generates")
		if building == null:
			continue
		var interior := building.get_node_or_null("Interior") as Node3D
		var floor := building.get_node_or_null("Interior/Floor") as MeshInstance3D
		var front := building.get_node_or_null("FrontFacade") as Node3D
		_expect(interior != null and floor != null and front != null, "floor and wall groups exist")
		if interior != null and floor != null and front != null:
			_expect(is_equal_approx(floor.get_aabb().size.y, thickness), "slab uses style thickness")
			_expect(is_equal_approx(front.position.y, interior.position.y)
				and is_equal_approx(front.position.y, style.foundation.height + thickness), "wall base sits on slab top")
		building.free()

	profile.style = custom
	custom.floor.thickness = 0
	_expect_generation(generator, profile, false, "zero slab thickness")
	custom.floor.thickness = 0.00005
	_expect_generation(generator, profile, false, "slab below minimum geometry extent")
	custom.floor.thickness = 0.0001
	_expect_generation(generator, profile, false, "slab at minimum geometry extent")
	custom.floor.thickness = 0.0002
	_expect_generation(generator, profile, true, "slab above minimum geometry extent")
	custom.floor.thickness = 0.2
	custom.facade.entrance_flanking_window_count = -1
	_expect_generation(generator, profile, false, "negative entrance flanking window count")
	custom.facade.entrance_flanking_window_count = 1
	custom.facade.window = custom.facade.window.duplicate() as WindowStyle
	custom.facade.door = custom.facade.door.duplicate() as DoorStyle
	custom.facade.door.threshold_enabled = true
	custom.facade.window.sill_enabled = true
	for role in ["door", "window"]:
		var opening: Resource = custom.facade.get(role)
		var prefix := "threshold_" if role == "door" else "sill_"
		for suffix in ["width_allowance", "height", "depth", "center_z"]:
			var field: String = prefix + suffix
			var original: float = opening.get(field)
			opening.set(field, INF)
			_expect_generation(generator, profile, false, "non-finite " + field)
			var diagnostics := generator.get_last_diagnostics()
			_expect(diagnostics.size() == 1 and diagnostics[0].code == "invalid_field"
				and diagnostics[0].property == "style.facade.%s.%s" % [role, field],
				"base member error identifies the bound property " + field)
			opening.set(field, original)


func _expect_failure(generator: BuildingGenerator, profile: BuildingProfile,
		code: String, property: String, label: String, component := "") -> void:
	_expect_generation(generator, profile, false, label)
	var report := generator.get_last_diagnostics()
	_expect(not report.is_empty() and report[-1].severity == "error" and report[-1].code == code
		and report[-1].property == property and report[-1].component == component,
		label + " identifies the failure and its source")


func _check_corner_post_validation(generator: BuildingGenerator) -> void:
	_case = "corner post validation"
	var profile := SAMPLE_PROFILE.duplicate() as BuildingProfile
	profile.style = Fixtures.copy_building_style(profile.style)
	var facade := profile.style.facade
	facade.corner_post_enabled = false
	facade.corner_post_shape = 2
	facade.corner_post_base_shape = -1
	facade.corner_post_base_enabled = true
	_expect_generation(generator, profile, true, "disabled posts ignore both shapes")
	facade.corner_post_enabled = true
	_expect_failure(generator, profile, "invalid_field", "style.facade.corner_post_shape", "unknown shaft shape")
	facade.corner_post_shape = 0
	facade.corner_post_size = Vector2(-0.2, 0.2)
	_expect_failure(generator, profile, "invalid_field", "style.facade.corner_post_size.x",
		"invalid shaft width precedes projection checks")
	facade.corner_post_size = Vector2(0.2, 0.2)
	facade.corner_post_diameter = NAN
	facade.corner_post_base_enabled = false
	_expect_generation(generator, profile, true, "box ignores diameter and disabled base")
	facade.corner_post_base_enabled = true
	_expect_failure(generator, profile, "invalid_field", "style.facade.corner_post_base_shape", "unknown base shape")
	facade.corner_post_base_shape = 1
	facade.corner_post_base_diameter = INF
	_expect_failure(generator, profile, "invalid_field", "style.facade.corner_post_base_diameter", "non-finite base")
	facade.corner_post_base_diameter = 0.26
	facade.corner_post_base_size = Vector2(NAN, NAN)
	facade.corner_post_base_height = 0.0
	_expect_failure(generator, profile, "invalid_field", "style.facade.corner_post_base_height", "zero base height")
	facade.corner_post_base_height = profile.style.floor.thickness + facade.wall_height
	_expect_failure(generator, profile, "invalid_layout", "", "base consumes shaft height", "CornerPosts")
	facade.corner_post_base_height = 0.15
	facade.corner_post_projection = 0.1
	var building := generator.generate_from_profile(profile)
	_expect(building != null and building.has_node("CornerPosts") and building.has_node("CornerPostBases")
		and generator.get_last_diagnostics().is_empty(), "maximum projection and mixed shapes generate")
	if building != null:
		building.free()
	facade.corner_post_projection = 0.101
	_expect_failure(generator, profile, "invalid_field", "style.facade.corner_post_projection", "projection past center")
	facade.corner_post_projection = -1.0
	facade.corner_post_base_diameter = profile.footprint_size.x
	_expect_failure(generator, profile, "invalid_layout", "", "opposite bases overlap", "CornerPostBases")


func _check_active_opening_settings(generator: BuildingGenerator) -> void:
	_case = "active opening settings"
	var profile := SAMPLE_PROFILE.duplicate() as BuildingProfile
	profile.style = Fixtures.copy_building_style(profile.style)
	var facade := profile.style.facade
	facade.window = WindowStyle.new()
	facade.door = DoorStyle.new()
	var window := facade.window
	window.has_inset_z = true
	window.inset_z = NAN
	window.has_panel = false
	_expect_generation(generator, profile, true, "framed window without a panel ignores inset")
	_expect(is_nan(window.inset_z) and generator.get_last_diagnostics().is_empty(), "inactive inset remains authored")
	window.has_panel = true
	_expect_failure(generator, profile, "invalid_field", "style.facade.window.inset_z", "active inset", "FrontFacade")
	window.has_panel = false
	window.draw_mode = 0
	_expect_failure(generator, profile, "invalid_field", "style.facade.window.inset_z", "painted panel uses inset", "FrontFacade")
	window.has_inset_z = false
	window.frame_uv_mode = 7
	window.sill_height = -1.0
	window.vertical_bars = -1
	window.shutter_hinge_bracket_size = Vector3.ZERO
	_expect_generation(generator, profile, true, "painted windows ignore frame, sill, lattice and disabled brackets")
	window.draw_mode = 1
	_expect_failure(generator, profile, "invalid_field", "style.facade.window.frame_uv_mode", "active UV mode", "FrontFacade")
	facade.window = WindowStyle.new()
	facade.door.preferred_width = 20.0
	facade.entrance_flanking_window_count = 129
	facade.door_window_clearance = NAN
	_expect_generation(generator, profile, true, "unfit entrance leaves flanking settings inactive")
	var report := generator.get_last_diagnostics()
	_expect(report.size() == 1 and report[0].code == "opening_does_not_fit", "only entrance fit is reported")
	facade.door.preferred_width = 0.9
	_expect_failure(generator, profile, "invalid_field", "style.facade.entrance_flanking_window_count",
		"flanking budget before clearance", "FrontFacade")
	facade.entrance_flanking_window_count = 1
	_expect_failure(generator, profile, "invalid_field", "style.facade.door_window_clearance",
		"active clearance", "FrontFacade")


func _check_derived_dimensions(generator: BuildingGenerator) -> void:
	_case = "derived dimensions"
	var profile := SAMPLE_PROFILE.duplicate() as BuildingProfile
	profile.style = Fixtures.copy_building_style(profile.style)
	var facade := profile.style.facade
	facade.wall_thickness = 0.0
	_expect_failure(generator, profile, "invalid_field", "style.facade.wall_thickness", "zero wall thickness")
	facade.wall_thickness = profile.footprint_size.y * 0.5
	_expect_failure(generator, profile, "invalid_layout", "", "no space between walls")
	facade.wall_thickness = 0.2
	profile.style.foundation.height = 1.0e20
	_expect_failure(generator, profile, "invalid_layout", "", "floor elevation lost to rounding")
	profile.style.foundation.height = 0.15
	facade.timber_lower_rail_enabled = false
	facade.timber_lower_rail_height = INF
	profile.style.roof.edge_radius = NAN
	profile.style.roof.edge_automatic_radius = true
	_expect_generation(generator, profile, true, "automatic radius and disabled lower rail ignore unused values")
	facade.timber_lower_rail_enabled = true
	_expect_failure(generator, profile, "invalid_field", "style.facade.timber_lower_rail_height", "active lower rail")
	facade.timber_enabled = false
	profile.style.roof.rake_overhang = 2.0e38
	_expect_failure(generator, profile, "invalid_layout", "", "roof span overflows", "Roof")


func _check_window_limits_and_angles(generator: BuildingGenerator) -> void:
	_case = "window limits and shutter angles"
	var profile := SAMPLE_PROFILE.duplicate() as BuildingProfile
	profile.style = Fixtures.copy_building_style(profile.style)
	var facade := profile.style.facade
	facade.window = WindowStyle.new()
	facade.windows_per_wall = 256
	facade.entrance_flanking_window_count = 128
	_expect_generation(generator, profile, true, "both exact window budgets are valid")
	var warnings := generator.get_last_diagnostics()
	_expect(warnings.size() == 5, "two flanks and three regular walls report exhausted space")
	for warning in warnings:
		_expect(warning.severity == "warning" and warning.code == "opening_does_not_fit",
			"legal counts in narrow bays give fit warnings")
	facade.windows_per_wall = 0
	facade.entrance_flanking_window_count = 1
	for angle in [-15.0, 0.0, 75.0, 180.0, 195.0]:
		facade.window.shutter_opening_angle = angle
		var building := generator.generate_from_profile(profile)
		_expect(building != null and generator.get_last_diagnostics().is_empty(), "finite shutter angle %s" % angle)
		if building != null:
			var right := building.get_node_or_null("FrontFacade/Window_01/RightShutter") as Node3D
			var expected := Basis(Vector3.UP, deg_to_rad(clampf(angle, 0.0, 180.0)))
			_expect(right != null and right.basis.is_equal_approx(expected)
				and facade.window.shutter_opening_angle == angle, "only the generated angle is clamped")
			building.free()
	facade.window.shutter_opening_angle = INF
	_expect_failure(generator, profile, "invalid_field", "style.facade.window.shutter_opening_angle",
		"non-finite shutter angle", "FrontFacade")
	facade.window.has_shutter = false
	_expect_generation(generator, profile, true, "disabled shutters ignore angle")
	facade.window.height = 2.0e38
	facade.window.bottom_elevation = 2.0e38
	_expect_failure(generator, profile, "invalid_layout", "", "opening top overflows", "FrontFacade")


func _check_scene_assembly(generator: BuildingGenerator) -> void:
	_case = "scene assembly"
	var profile := SAMPLE_PROFILE.duplicate() as BuildingProfile
	var original := generator.generate_from_profile(profile)
	_expect(original != null, "building available for packing")
	if original != null:
		var packed := PackedScene.new()
		var packed_ok := packed.pack(original) == OK
		_expect(packed_ok, "detached root packs")
		if packed_ok:
			var restored := packed.instantiate()
			_expect(restored != null, "packed building instantiates")
			if restored != null:
				var original_paths := _owned_paths(original)
				_expect(_owned_paths(restored) == original_paths, "paths and root ownership survive packing")
				for path in ["Interior/Floor", "Roof/FrontGable", "Roof/BackGable",
						"FrontFacade/Window_01/LeftShutter/Leaf", "FrontFacade/Window_01/RightShutter/Leaf"]:
					_expect(original_paths.has(NodePath(path)), path + " is owned by the building")
				restored.free()
		original.free()

	profile.style = Fixtures.copy_building_style(profile.style)
	profile.style.facade.door = profile.style.facade.door.duplicate() as DoorStyle
	profile.style.facade.window = profile.style.facade.window.duplicate() as WindowStyle
	profile.style.facade.timber_enabled = false
	profile.style.facade.door.frame_width = 10.0
	profile.style.facade.window.frame_width = 10.0
	var solid := generator.generate_from_profile(profile)
	var diagnostics := generator.get_last_diagnostics()
	_expect(not diagnostics.is_empty() and diagnostics[0].code == "frame_does_not_fit"
		and diagnostics[0].component == "FrontFacade/Window_01", "frame fit identifies the rejected candidate")
	_expect(solid != null, "unbuildable openings still allow structural assembly")
	if solid != null:
		var facade := solid.get_node_or_null("FrontFacade")
		_expect(facade != null and facade.has_node("Wall") and not facade.has_node("Door_01")
			and facade.find_children("Window_*", "", false).is_empty(),
			"skipped openings leave a solid wall")
		_expect(solid.has_node("Roof/FrontGable") and solid.has_node("Roof/BackGable"),
			"recovered building has both gables")
		solid.free()


# Cast through the doorway in facade-local coordinates, away from triangle edges.
func _crosses_doorway(mesh: MeshInstance3D, height: float) -> bool:
	var start := Vector3(0.075, height, 1.0)
	var end := Vector3(0.075, height, -1.0)
	var faces := mesh.mesh.get_faces()
	for i in range(0, faces.size(), 3):
		if Geometry3D.segment_intersects_triangle(start, end, faces[i], faces[i + 1], faces[i + 2]) != null:
			return true
	return false


func _check_facade_recovery(generator: BuildingGenerator) -> void:
	_case = "facade opening acceptance"
	var profile := SAMPLE_PROFILE.duplicate() as BuildingProfile
	profile.style = Fixtures.copy_building_style(profile.style)
	var facade := profile.style.facade
	facade.door = DoorStyle.new()
	facade.door.frame_width = 2.0
	facade.timber_lower_rail_enabled = true
	for policy in [0, 1]:
		facade.door.opening_failure_policy = policy
		var painted: bool = policy == 1
		var building := generator.generate_from_profile(profile)
		_expect(building != null, "door recovery leaves a complete building")
		if building == null:
			continue
		var front := building.get_node("FrontFacade")
		var report := generator.get_last_diagnostics()
		_expect(report.size() == 1 and report[0].component == "FrontFacade/Door_01"
			and report[0].code == "frame_does_not_fit" and report[0].severity == "warning",
			"one warning for the rejected frame")
		_expect(front.has_node("Door_01") == painted, "only a successful retry retains a door")
		_expect(front.has_node("Window_01/LeftShutter/Leaf") and front.has_node("Window_02/RightShutter/Leaf"),
			"openings on both sides keep their names and shutters")
		for path in ["Wall", "Timbers"]:
			var mesh := front.get_node_or_null(path) as MeshInstance3D
			_expect(mesh != null and _crosses_doorway(mesh, facade.timber_lower_rail_height) == (not painted),
				path + " clips only accepted openings")
		building.free()

	# A late roof failure must release the already attached facades and shutters.
	profile.style.roof.rake_overhang = 2.0e38
	var orphan_count := Node.get_orphan_node_ids().size()
	_expect_failure(generator, profile, "invalid_layout", "", "late failure after recovery", "Roof")
	var diagnostics := generator.get_last_diagnostics()
	_expect(diagnostics.size() == 2 and diagnostics[0].component == "FrontFacade/Door_01"
		and diagnostics[0].severity == "warning", "recovery precedes the fatal roof error")
	_expect(Node.get_orphan_node_ids().size() == orphan_count, "failed assembly releases the whole candidate")
	_expect_generation(generator, SAMPLE_PROFILE, true, "clean generation after rollback")
	_expect(generator.get_last_diagnostics().is_empty(), "rollback leaves no stale diagnostics")


func _owned_paths(building: Node) -> Array[NodePath]:
	var paths: Array[NodePath] = []
	for child in building.find_children("*", "", true, false):
		var path := building.get_path_to(child)
		_expect(child.owner == building, "%s is owned by the building" % path)
		paths.append(path)
	return paths


# Return a single surface in triangle order, including for indexed meshes.
func _surface_faces(arrays: Array) -> PackedVector3Array:
	var vertices: PackedVector3Array = arrays[Mesh.ARRAY_VERTEX]
	var indices = arrays[Mesh.ARRAY_INDEX]
	if indices == null or indices.is_empty():
		return vertices
	var faces := PackedVector3Array()
	for index in indices:
		faces.append(vertices[index])
	return faces


func _surface_material(building: Node3D, path: NodePath, surface: int) -> StandardMaterial3D:
	return (building.get_node(path) as MeshInstance3D).mesh.surface_get_material(surface) as StandardMaterial3D


func _check_profile_round_trip(generator: BuildingGenerator) -> void:
	_case = "profile round-trip"
	var profile := SAMPLE_PROFILE.duplicate() as BuildingProfile
	profile.footprint_size = Vector2(7, 4)
	var restored := _round_trip(profile, "asymmetric") as BuildingProfile
	_expect(restored != null and restored.style == SAMPLE_PROFILE.style
		and restored.footprint_size.is_equal_approx(Vector2(7, 4)),
		"footprint and shared style reference survive")
	var style := Fixtures.copy_building_style(profile.style)
	profile.style = style
	style.facade.wall_height = 2.8
	style.roof.pitch = 40.0
	var restored_style := _round_trip(style, "component-styles") as BuildingStyle
	_expect(restored_style != null and is_equal_approx(restored_style.facade.wall_height, 2.8)
		and is_equal_approx(restored_style.roof.pitch, 40.0),
		"nested façade height and roof pitch survive")
	var ridge := _roof_ridge(generator, profile)
	style.roof.pitch = 32.0
	_expect(_roof_ridge(generator, profile) < ridge, "generation uses the selected roof's pitch")


func _roof_ridge(generator: BuildingGenerator, profile: BuildingProfile) -> float:
	var building := generator.generate_from_profile(profile)
	if building == null:
		_expect(false, "pitch test generated no building")
		return NAN
	var shell := building.get_node_or_null("Roof/Shell") as MeshInstance3D
	_expect(shell != null, "pitch test generated a roof shell")
	var ridge := shell.get_aabb().end.y if shell != null else NAN
	building.free()
	return ridge


func _limit_samples(bounds: Vector2) -> Array:
	return [[bounds.x, true], [bounds.y, true], [bounds.x - 0.01, false],
		[bounds.y + 0.01, false], [NAN, false], [INF, false]]


func _check_generation_limits(generator: BuildingGenerator) -> void:
	_case = "generation limits"
	var limits := BuildingProfile.get_generation_limits()
	for bounds in [limits.width, limits.depth, limits.wall_height, limits.roof_pitch]:
		_expect(bounds.is_finite() and bounds.x > 0 and bounds.x < bounds.y, "native limits form a usable interval")
	var profile := SAMPLE_PROFILE.duplicate() as BuildingProfile
	var style := Fixtures.copy_building_style(profile.style)
	profile.style = style
	style.palette = BuildingPalette.new()

	var original_footprint := profile.footprint_size
	for axis in 2:
		var bounds: Vector2 = limits.width if axis == 0 else limits.depth
		for sample in _limit_samples(bounds):
			var footprint := original_footprint
			footprint[axis] = sample[0]
			profile.footprint_size = footprint
			_expect_generation(generator, profile, sample[1], "footprint %s" % footprint)
	profile.footprint_size = original_footprint
	var original_height := style.facade.wall_height
	for sample in _limit_samples(limits.wall_height):
		style.facade.wall_height = sample[0]
		_expect_generation(generator, profile, sample[1], "wall height %s" % sample[0])
	style.facade.wall_height = original_height

	var original_pitch := style.roof.pitch
	for sample in _limit_samples(limits.roof_pitch):
		style.roof.pitch = sample[0]
		_expect_generation(generator, profile, sample[1], "pitch %s" % sample[0])
	style.roof.pitch = original_pitch

	_expect_generation(generator, null, false, "missing profile")
	style.facade.window = null
	_expect_generation(generator, profile, true, "unset window uses the default")


func _check_roof_overhangs(generator: BuildingGenerator) -> void:
	_case = "roof overhangs"
	var profile := SAMPLE_PROFILE.duplicate() as BuildingProfile
	var style := Fixtures.copy_building_style(profile.style)
	profile.style = style
	profile.footprint_size = Vector2(7, 4)
	for property in [&"eave_overhang", &"rake_overhang"]:
		for value in [-0.1, NAN, INF]:
			style.roof.set(property, value)
			var label := "%s = %s" % [property, value]
			_expect_generation(generator, profile, false, label)
			var diagnostics := generator.get_last_diagnostics()
			_expect(not diagnostics.is_empty() and diagnostics[0].property == "style.roof." + String(property),
				label + " names the invalid property")
		style.roof.set(property, 0.0)

	var building := generator.generate_from_profile(profile)
	_expect(building != null, "zero overhangs allow generation")
	if building != null:
		var shell := building.get_node_or_null("Roof/Shell") as MeshInstance3D
		_expect(shell != null, "zero overhangs generate a roof shell")
		if shell != null:
			var bounds := shell.get_aabb()
			_expect(Vector2(bounds.position.x, bounds.position.z).is_equal_approx(
				-profile.footprint_size / 2.0) and Vector2(bounds.end.x, bounds.end.z).is_equal_approx(
				profile.footprint_size / 2.0), "roof shell is flush with the footprint")
		building.free()


func _check_roof_edge_radius(generator: BuildingGenerator) -> void:
	_case = "roof edge radius"
	var profile := SAMPLE_PROFILE.duplicate() as BuildingProfile
	var style := Fixtures.copy_building_style(profile.style)
	profile.style = style
	style.roof.edge_rounded = true
	_expect(style.roof.edge_automatic_radius, "automatic is the default")
	var pitch := deg_to_rad(style.roof.pitch)
	var shell_limit := style.roof.thickness * cos(pitch) * 0.5
	_expect(is_equal_approx(_roof_edge_reach(generator, profile), shell_limit),
		"automatic radius reaches the shell thickness limit")

	style.roof.edge_automatic_radius = false
	style.roof.edge_radius = 0.04
	_expect(is_equal_approx(_roof_edge_reach(generator, profile), 0.04),
		"a smaller manual radius is used")
	style.roof.edge_radius = 1.0
	_expect(is_equal_approx(_roof_edge_reach(generator, profile), shell_limit),
		"manual radius is capped by shell thickness")
	style.roof.rake_overhang = 0.025
	_expect(is_equal_approx(_roof_edge_reach(generator, profile), 0.025),
		"manual radius is capped by the rake overhang")
	style.roof.rake_overhang = 0.4
	style.roof.eave_overhang = 0.11
	var eave_limit := sqrt(style.roof.eave_overhang *
		(style.roof.eave_overhang - 2.0 * shell_limit * sin(pitch))) / cos(pitch)
	_expect(is_equal_approx(_roof_edge_reach(generator, profile), eave_limit),
		"manual radius is capped by the eave overhang")
	style.roof.edge_radius = 0.0
	_expect(is_zero_approx(_roof_edge_reach(generator, profile)),
		"zero selects a flat edge")
	for invalid in [-0.1, NAN, INF]:
		style.roof.edge_radius = invalid
		_expect_generation(generator, profile, false, "invalid manual radius %s" % invalid)


func _check_roof_edge_finish(generator: BuildingGenerator) -> void:
	_case = "roof edge finish"
	var profile := SAMPLE_PROFILE.duplicate() as BuildingProfile
	var style := Fixtures.copy_building_style(profile.style)
	profile.style = style
	var edge_finish := SurfaceFinish.new()
	edge_finish.fallback_color = Color(0.1, 0.2, 0.3)
	style.palette = style.palette.duplicate() as BuildingPalette
	style.palette.roof_edge = edge_finish
	for rounded in [true, false]:
		style.roof.edge_rounded = rounded
		var building := generator.generate_from_profile(profile)
		_expect(building != null, "separate roof edge finish generates")
		if building == null:
			continue
		var edge := _surface_material(building, "Roof/Shell", 3)
		var lining := _surface_material(building, "Roof/Shell", 1)
		_expect(edge != null and edge.albedo_texture == null
			and edge.albedo_color.is_equal_approx(edge_finish.fallback_color),
			"explicit solid finish applies to the perimeter")
		_expect(lining != null and lining.albedo_texture != null,
			"the underside retains the lining texture")
		building.free()


func _roof_edge_reach(generator: BuildingGenerator, profile: BuildingProfile) -> float:
	var building := generator.generate_from_profile(profile)
	if building == null:
		return NAN
	var shell := building.get_node("Roof/Shell") as MeshInstance3D
	var covering: PackedVector3Array = shell.mesh.surface_get_arrays(0)[Mesh.ARRAY_VERTEX]
	var covering_end := -INF
	for point in covering:
		covering_end = maxf(covering_end, point.z)
	var reach := shell.get_aabb().end.z - covering_end
	building.free()
	return reach


func _expect_generation(generator: BuildingGenerator, profile: BuildingProfile,
		valid: bool, label: String) -> void:
	var printing_errors := Engine.is_printing_error_messages()
	if not valid:
		Engine.set_print_error_messages(false)
	var building := generator.generate_from_profile(profile)
	Engine.set_print_error_messages(printing_errors)
	_expect((building != null) == valid, label)
	if building != null:
		_expect(building.has_node("Roof/Shell") and building.has_node("RightFacade/Wall"), label + " mesh")
		building.free()


func _check_window_round_trip_and_edit(generator: BuildingGenerator) -> void:
	_case = "window Resource round-trip and edit"
	var window := WindowStyle.new()
	window.frame_front_z = 0.02  # Accepts both an explicit zero and the frame midpoint.
	window.has_inset_z = true
	window.inset_z = 0.0
	var explicit := _round_trip(window, "explicit-inset") as WindowStyle
	window.has_inset_z = false
	window.inset_z = -0.15
	var omitted := _round_trip(window, "omitted-inset") as WindowStyle
	_expect(explicit != null and explicit != window, "fresh explicit window loaded")
	_expect(omitted != null and omitted != window, "fresh omitted window loaded")
	if explicit == null or omitted == null:
		return
	_expect(explicit.has_inset_z and is_zero_approx(explicit.inset_z), "explicit zero survives")
	_expect(not omitted.has_inset_z and is_equal_approx(omitted.inset_z, -0.15),
		"omission survives independently of the stored number")

	var profile := SAMPLE_PROFILE.duplicate() as BuildingProfile
	profile.style = Fixtures.copy_building_style(SAMPLE_PROFILE.style)
	profile.style.facade.window = omitted
	var original := generator.generate_from_profile(profile)
	_expect_window_panel_z(original, -0.09)

	omitted.inset_z = explicit.inset_z
	omitted.has_inset_z = explicit.has_inset_z
	var edited := generator.generate_from_profile(profile)
	_expect_window_panel_z(edited, 0.0)
	_expect_window_panel_z(original, -0.09)
	if original != null:
		original.free()
	if edited != null:
		edited.free()


func _expect_window_panel_z(building: Node3D, depth: float) -> void:
	var window: MeshInstance3D
	if building != null:
		window = building.get_node_or_null("FrontFacade/Window_01") as MeshInstance3D
	var has_panel := window != null and window.mesh != null and window.mesh.get_surface_count() == 2
	_expect(has_panel, "framed window has a panel")
	if not has_panel:
		return
	var vertices: PackedVector3Array = window.mesh.surface_get_arrays(1)[Mesh.ARRAY_VERTEX]
	_expect(not vertices.is_empty(), "panel has vertices")
	for vertex in vertices:
		_expect(is_equal_approx(vertex.z, depth), "panel depth %s, expected %s" % [vertex.z, depth])


func _round_trip(resource: Resource, name: String) -> Resource:
	var path := OS.get_temp_dir().path_join("octopath-%d-%s.tres" % [OS.get_process_id(), name])
	var result := ResourceSaver.save(resource, path)
	_expect(result == OK, "saved " + name)
	if result != OK:
		return null
	var restored := ResourceLoader.load(path, "", ResourceLoader.CACHE_MODE_IGNORE)
	_expect(DirAccess.remove_absolute(path) == OK, "removed temporary " + name)
	return restored


func _expect(condition: bool, message: String) -> void:
	if not condition:
		_failures += 1
		printerr("%s: %s" % [_case, message])


func _check_opening_defaults(generator: BuildingGenerator) -> void:
	_case = "Opening defaults"
	var style := BuildingStyle.new()
	var profile := BuildingProfile.new()
	profile.style = style
	_expect_generation(generator, profile, true, "unset overrides generate with opening defaults")
	style.facade = FacadeStyle.new()
	style.facade.door = DoorStyle.new()
	style.facade.window = WindowStyle.new()
	_expect(is_equal_approx(style.facade.door.preferred_width, 0.9)
		and is_equal_approx(style.facade.door.height, 2.0)
		and is_zero_approx(style.facade.door.bottom_elevation), "default door fits a floor-level 0.9 × 2.0 opening")
	_expect(is_equal_approx(style.facade.window.preferred_width, 0.8)
		and is_equal_approx(style.facade.window.height, 1.0)
		and is_equal_approx(style.facade.window.bottom_elevation, 0.9)
		and is_equal_approx(style.facade.window.min_width, 0.4), "default window has a usable raised opening")
	style.facade.door.height = 2.15
	style.facade.windows_per_wall = 3
	var restored := _round_trip(style, "door_override") as BuildingStyle
	_expect(restored != null and is_equal_approx(restored.facade.door.height, 2.15)
		and is_equal_approx(restored.facade.window.height, 1.0)
		and restored.facade.windows_per_wall == 3,
		"saved styles retain an explicit door override alongside default dimensions")


func _check_western_house(generator: BuildingGenerator) -> void:
	_case = "Western House 01"
	var style := load("res://addons/octopath-gond/config/styles/western_house_01.tres") as BuildingStyle
	_expect(style != null, "style loads")
	if style == null:
		return
	var profile := SAMPLE_PROFILE.duplicate() as BuildingProfile
	profile.style = style
	var building := generator.generate_from_profile(profile)
	_expect(building != null, "mixed-grid style generates")
	if building == null:
		return
	var palette := style.palette
	var restored := _round_trip(palette, "western_house_palette") as BuildingPalette
	_expect(restored != null and restored.floor_finish.atlas_source.grid_size == Vector2i(2, 2)
		and restored.roof_lining.cell == 4 and restored.roof_lining.region == Rect2i(0, 32, 64, 14)
		and restored.roof_eave_strip.cell == 4 and restored.roof_eave_strip.region == Rect2i(0, 0, 64, 46),
		"grid and roof crops round-trip")

	var floor_image: Image = palette.floor_finish.atlas_source.texture.get_image()
	var roof_image: Image = palette.roof_covering.atlas_source.texture.get_image()
	_check_western_crop(building, "Interior/Floor", 0, floor_image, Rect2i(0, 64, 64, 64))
	_check_western_crop(building, "Foundation", 0, floor_image, Rect2i(64, 0, 64, 64))
	_check_facade_timbers(building, style, profile.style.facade.wall_height)
	var front_wall := building.get_node("FrontFacade/Wall") as MeshInstance3D
	_expect(front_wall.mesh.get_surface_count() == 2, "front wall has a distinct lower course")
	_check_western_crop(building, "FrontFacade/Wall", 1, roof_image, Rect2i(64, 64, 64, 64))
	if front_wall.mesh.get_surface_count() == 2:
		var arrays := front_wall.mesh.surface_get_arrays(1)
		var vertices: PackedVector3Array = arrays[Mesh.ARRAY_VERTEX]
		var uvs: PackedVector2Array = arrays[Mesh.ARRAY_TEX_UV]
		const COURSE_HEIGHT := 0.75
		var top_y := 0.0
		var half_door_width := style.facade.door.preferred_width * 0.5
		var half_wall_width := profile.footprint_size.x * 0.5
		var flush := true
		var continuous := true
		var clear_door := true
		for i in vertices.size():
			var point := vertices[i]
			flush = flush and is_zero_approx(point.z) and point.y >= 0 and point.y <= COURSE_HEIGHT
			top_y = maxf(top_y, point.y)
			continuous = continuous and uvs[i].is_equal_approx(
				Vector2(point.x + half_wall_width, COURSE_HEIGHT - point.y))
		var faces := _surface_faces(arrays)
		for i in range(0, faces.size(), 3):
			var triangle_left := minf(faces[i].x, minf(faces[i + 1].x, faces[i + 2].x))
			var triangle_right := maxf(faces[i].x, maxf(faces[i + 1].x, faces[i + 2].x))
			clear_door = clear_door and (triangle_right <= -half_door_width + 0.00001
				or triangle_left >= half_door_width - 0.00001)
		_expect(flush and continuous and clear_door and is_equal_approx(top_y, COURSE_HEIGHT),
			"course stays flush, clears the door, and maps 48 visible rows at square texel scale")


	var posts := building.get_node_or_null("CornerPosts") as MeshInstance3D
	_expect(posts != null and not building.has_node("CornerPostBases"),
		"Western House 01 enables corner shafts with separate bases disabled")
	if posts != null:
		_expect(is_equal_approx(posts.get_aabb().position.y, style.foundation.height)
			and is_equal_approx(posts.get_aabb().size.x, profile.footprint_size.x)
			and is_equal_approx(posts.get_aabb().size.z, profile.footprint_size.y),
			"corner shafts start on the foundation and sit flush with both walls")
		_expect(_surface_material(building, "CornerPosts", 0).albedo_texture != null,
			"corner shafts use the assigned shared wood finish")

	for facade in ["LeftFacade", "RightFacade"]:
		var side_wall := building.get_node(facade + "/Wall") as MeshInstance3D
		var side_arrays := side_wall.mesh.surface_get_arrays(1)
		var side_vertices: PackedVector3Array = side_arrays[Mesh.ARRAY_VERTEX]
		var side_uvs: PackedVector2Array = side_arrays[Mesh.ARRAY_TEX_UV]
		var half_depth := profile.footprint_size.y * 0.5
		var post_edge := half_depth - style.facade.corner_post_size.y
		var left := INF
		var right := -INF
		var continuous := true
		for i in side_vertices.size():
			var x := side_vertices[i].x
			left = minf(left, x)
			right = maxf(right, x)
			continuous = continuous and is_equal_approx(side_uvs[i].x, x + half_depth)
		_expect(is_equal_approx(left, -post_edge) and is_equal_approx(right, post_edge)
			and continuous, facade + " Bottom Wall ends at both posts with continuous UVs")

		var rails := building.get_node(facade + "/Timbers") as MeshInstance3D
		var rail_bounds := rails.get_aabb()
		_expect(is_equal_approx(rail_bounds.position.x, -post_edge)
			and is_equal_approx(rail_bounds.end.x, post_edge),
			facade + " rails end where they meet both posts")

	_check_western_crop(building, "Roof/Shell", 0, roof_image, Rect2i(0, 0, 64, 64))
	_check_western_crop(building, "Roof/Shell", 1, roof_image, Rect2i(0, 96, 64, 14))
	_check_western_crop(building, "Roof/Shell", 2, roof_image, Rect2i(0, 64, 64, 46))
	_check_western_crop(building, "Roof/Shell", 3, roof_image, Rect2i(0, 96, 64, 14))
	var roof_shell := building.get_node("Roof/Shell") as MeshInstance3D
	if roof_shell.mesh.get_surface_count() == 4:
		var strip := roof_shell.mesh.surface_get_arrays(2)
		var vertices: PackedVector3Array = strip[Mesh.ARRAY_VERTEX]
		var normals: PackedVector3Array = strip[Mesh.ARRAY_NORMAL]
		var uvs: PackedVector2Array = strip[Mesh.ARRAY_TEX_UV]
		var outer_x := profile.footprint_size.x * 0.5 + style.roof.eave_overhang
		var upper_edge_x := 0.0
		for point in vertices:
			upper_edge_x = maxf(upper_edge_x, absf(point.x))
		_expect(style.roof.edge_rounded and is_equal_approx(roof_shell.get_aabb().end.x, outer_x)
			and is_equal_approx(roof_shell.get_aabb().end.z, profile.footprint_size.y * 0.5 + style.roof.rake_overhang),
			"rounded roof retains the configured eave and rake overhangs")
		var up_and_dark_at_edge := true
		var left_edge := false
		var right_edge := false
		for i in vertices.size():
			up_and_dark_at_edge = up_and_dark_at_edge and normals[i].y > 0.0
			if is_equal_approx(absf(vertices[i].x), upper_edge_x):
				up_and_dark_at_edge = up_and_dark_at_edge and is_equal_approx(uvs[i].y, 1.0)
				left_edge = left_edge or vertices[i].x < 0
				right_edge = right_edge or vertices[i].x > 0
		_expect(left_edge and right_edge and up_and_dark_at_edge,
			"both eave strips face up and end at the start of the rounded edge")
		var pitch := deg_to_rad(style.roof.pitch)
		var tangent := Vector2(cos(pitch), -sin(pitch))
		var normal := Vector2(sin(pitch), cos(pitch))
		var perimeter: PackedVector3Array = roof_shell.mesh.surface_get_arrays(3)[Mesh.ARRAY_VERTEX]
		var section: Array[Vector2] = []
		for point in perimeter:
			if point.x <= profile.footprint_size.x * 0.5:
				continue
			var sample := Vector2(point.x, point.y)
			var projected := Vector2(sample.dot(tangent), sample.dot(normal))
			if not section.has(projected):
				section.append(projected)
		section.sort_custom(func(a: Vector2, b: Vector2) -> bool: return a.y < b.y)
		var symmetric := section.size() >= 3
		if symmetric:
			var center_y: float = (section.front().y + section.back().y) * 0.5
			for i in section.size():
				var opposite := section[section.size() - 1 - i]
				symmetric = symmetric and is_equal_approx(section[i].x, opposite.x) \
					and is_equal_approx(section[i].y + opposite.y, 2.0 * center_y)
		_expect(symmetric, "the eave arc is symmetric in the plane across the roof thickness")

	_check_western_crop(building, "FrontFacade/Door_01", 1, roof_image, Rect2i(0, 128, 32, 58))
	var path := "BackFacade/Window_01"
	var window := building.get_node_or_null(path) as MeshInstance3D
	_expect(window != null and window.mesh.get_surface_count() == 1,
		"open window emits parts without a panel surface")
	_check_western_crop(building, path + "/LeftShutter/Leaf", 0, roof_image, Rect2i(128, 192, 22, 36))
	_check_western_crop(building, path + "/RightShutter/Leaf", 0, roof_image, Rect2i(150, 192, 22, 36))
	for side in ["Left", "Right"]:
		var bracket := building.get_node_or_null(path + "/" + side + "ShutterHingeBrackets") as MeshInstance3D
		_expect(bracket != null, side + " bracket is fixed to the opening")
		if bracket != null:
			var sample_x := 128 if side == "Left" else 150
			var material := bracket.mesh.surface_get_material(0) as StandardMaterial3D
			_expect(material != null and material.albedo_texture == null
				and material.albedo_color.is_equal_approx(roof_image.get_pixel(sample_x, 192)),
				side + " bracket uses only its leaf's top-left pixel")
			var vertices: PackedVector3Array = bracket.mesh.surface_get_arrays(0)[Mesh.ARRAY_VERTEX]
			var half_height := style.facade.window.shutter_hinge_bracket_size.y * 0.5
			var lower := style.facade.window.height * 0.3
			var upper := style.facade.window.height * 0.7
			var expected_y := [lower - half_height, lower + half_height, upper - half_height, upper + half_height]
			var matched_y := [false, false, false, false]
			for vertex in vertices:
				for index in expected_y.size():
					if is_equal_approx(vertex.y, expected_y[index]):
						matched_y[index] = true
						break
			_expect(not matched_y.has(false),
				side + " hinge brackets are centered at 30% and 70% of the leaf height")
			var size := bracket.mesh.get_aabb().size
			var authored := style.facade.window.shutter_hinge_bracket_size
			_expect(is_equal_approx(size.x, authored.x) and is_equal_approx(size.z, authored.z),
				side + " hinge brackets use the authored width and depth")

	building.free()

	style = style.duplicate(true) as BuildingStyle
	profile.style = style
	var alternate_grid := TextureAtlas.new()
	alternate_grid.texture = style.palette.roof_covering.atlas_source.texture
	alternate_grid.grid_size = Vector2i(2, 2)
	style.palette.roof_covering.atlas_source = alternate_grid
	style.facade.window.has_shutter_hinge_brackets = false
	style.facade.timber_lower_rail_enabled = false
	style.facade.timber_rail_width = 0.1
	style.facade.timber_projection = 0.06
	var mixed := generator.generate_from_profile(profile)
	_expect(mixed != null, "one image can be read through two grids")
	if mixed != null:
		_check_facade_timbers(mixed, style, profile.style.facade.wall_height)
		_expect(mixed.has_node(path + "/LeftShutter/Leaf")
			and not mixed.has_node(path + "/LeftShutterHingeBrackets"),
			"disabling the brackets retains the shutters")
		var expected := roof_image.get_region(Rect2i(0, 0, 128, 128))
		expected.resize(64, 64, Image.INTERPOLATE_NEAREST)
		expected.generate_mipmaps()
		var roof := _surface_material(mixed, "Roof/Shell", 0)
		_expect(roof.albedo_texture.get_image().get_data() == expected.get_data(),
			"same image and cell use the newly selected grid")
		_check_western_crop(mixed, "Roof/Shell", 1, roof_image, Rect2i(0, 96, 64, 14))
		mixed.free()
	# A crop and a transparent-padded square cell describe the same course.
	var cropped_region := Rect2i(64, 80, 64, 32)
	style.palette.bottom_wall.region = Rect2i(0, 16, 64, 32)
	_check_half_height_bottom_wall(generator, profile, roof_image, cropped_region, 2.0)
	var padded := Image.create_empty(64, 64, false, Image.FORMAT_RGBA8)
	padded.blit_rect(roof_image, cropped_region, Vector2i(0, 32))
	var padded_atlas := TextureAtlas.new()
	padded_atlas.texture = ImageTexture.create_from_image(padded)
	padded_atlas.grid_size = Vector2i.ONE
	style.palette.bottom_wall.atlas_source = padded_atlas
	style.palette.bottom_wall.cell = 0
	style.palette.bottom_wall.region = Rect2i()
	_check_half_height_bottom_wall(generator, profile, padded, Rect2i(0, 0, 64, 64), 1.0)


func _check_half_height_bottom_wall(generator: BuildingGenerator, profile: BuildingProfile,
		source: Image, region: Rect2i, v_per_unit: float) -> void:
	var building := generator.generate_from_profile(profile)
	_expect(building != null and generator.get_last_diagnostics().is_empty(),
		"half-height Bottom Wall generates without diagnostics")
	if building == null:
		return
	var wall := building.get_node("RightFacade/Wall") as MeshInstance3D
	_check_western_crop(building, "RightFacade/Wall", 1, source, region)
	if wall.mesh.get_surface_count() == 2:
		var arrays := wall.mesh.surface_get_arrays(1)
		var vertices: PackedVector3Array = arrays[Mesh.ARRAY_VERTEX]
		var uvs: PackedVector2Array = arrays[Mesh.ARRAY_TEX_UV]
		var top_y := 0.0
		var square_texels := true
		for i in vertices.size():
			top_y = maxf(top_y, vertices[i].y)
			square_texels = square_texels and uvs[i].is_equal_approx(Vector2(
				vertices[i].x + profile.footprint_size.y * 0.5, 1.0 - vertices[i].y * v_per_unit))
		_expect(is_equal_approx(top_y, 0.5) and square_texels,
			"32 visible rows produce a half-unit course with square texels")
	building.free()


func _check_facade_timbers(building: Node3D, style: BuildingStyle, wall_height: float) -> void:
	var front := building.get_node("FrontFacade") as Node3D
	var timbers := front.get_node_or_null("Timbers") as MeshInstance3D
	_expect(timbers != null, "facade tile borders have timber geometry")
	if timbers == null:
		return
	var openings: Array[Rect2] = []
	for node in front.get_children():
		if node.name.begins_with("Door_"):
			openings.append(Rect2(node.position.x - style.facade.door.preferred_width * 0.5,
				node.position.y, style.facade.door.preferred_width, style.facade.door.height))
		elif node.name.begins_with("Window_"):
			openings.append(Rect2(node.position.x - style.facade.window.preferred_width * 0.5,
				node.position.y, style.facade.window.preferred_width, style.facade.window.height))

	var faces := timbers.mesh.get_faces()
	var width := style.facade.timber_rail_width
	var upper_center := wall_height - width * 0.5
	var lower_center := style.facade.timber_lower_rail_height
	var upper_span := Vector2(INF, -INF)
	var lower_span := Vector2(INF, -INF)
	var all_horizontal := true
	var clears_openings := true
	for i in range(0, faces.size(), 3):
		var bounds := AABB(faces[i], Vector3.ZERO).expand(faces[i + 1]).expand(faces[i + 2])
		if absf(bounds.get_center().y - upper_center) <= width * 0.5 + 0.00001:
			upper_span.x = minf(upper_span.x, bounds.position.y)
			upper_span.y = maxf(upper_span.y, bounds.end.y)
		elif style.facade.timber_lower_rail_enabled:
			lower_span.x = minf(lower_span.x, bounds.position.y)
			lower_span.y = maxf(lower_span.y, bounds.end.y)
		else:
			all_horizontal = false
		var footprint := Rect2(Vector2(bounds.position.x, bounds.position.y),
			Vector2(bounds.size.x, bounds.size.y))
		for opening in openings:
			var overlap := footprint.intersection(opening)
			clears_openings = clears_openings and (overlap.size.x < 0.00001 or overlap.size.y < 0.00001)
	var upper_expected := Vector2(wall_height - width, wall_height)
	var lower_expected := Vector2(lower_center - width * 0.5, lower_center + width * 0.5)
	_expect(all_horizontal and upper_span.is_equal_approx(upper_expected)
		and (not style.facade.timber_lower_rail_enabled or lower_span.is_equal_approx(lower_expected)),
		"only the wall-top and optional lower rails are emitted")
	_expect(clears_openings, "full timber widths clear the door and window apertures")
	_expect(is_equal_approx(timbers.mesh.get_aabb().size.z, style.facade.timber_projection),
		"timbers use the authored projection depth")


func _check_western_crop(building: Node3D, path: String, surface: int, source: Image,
		region: Rect2i) -> void:
	var instance := building.get_node_or_null(path) as MeshInstance3D
	_expect(instance != null and instance.mesh.get_surface_count() > surface, path + " surface exists")
	if instance == null or instance.mesh.get_surface_count() <= surface:
		return
	var material := instance.mesh.surface_get_material(surface) as StandardMaterial3D
	var expected := source.get_region(region)
	expected.generate_mipmaps()
	_expect(material != null and material.albedo_texture != null
		and material.albedo_texture.get_image().get_data() == expected.get_data(),
		path + " samples the expected atlas pixels")

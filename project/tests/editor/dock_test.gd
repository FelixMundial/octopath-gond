extends RefCounted

const Fixtures = preload("../style_fixtures.gd")
const Dock = preload("res://addons/octopath-gond/editor/generator_dock.gd")
const DOCK = preload("res://addons/octopath-gond/editor/generator_dock.tscn")
const SAMPLE_PROFILE = preload("res://addons/octopath-gond/config/profile/house.tres")

var _failures := 0
var _case := ""
var _root: Window


func run(root: Window) -> int:
	_root = root
	_check_bundled_style()
	_check_dock_fractional_footprint()
	_check_dock_inherited_pitch()
	_check_dock_generation_diagnostics()
	_check_preview()
	return _failures


func _open_dock() -> Dock:
	var dock := DOCK.instantiate() as Dock
	_root.add_child(dock)
	return dock


func _expect(condition: bool, message: String) -> void:
	if not condition:
		_failures += 1
		printerr("%s: %s" % [_case, message])


func _check_bundled_style() -> void:
	_case = "Bundled style selection"
	var dock := _open_dock()
	var picker := dock.get_node("%Style") as OptionButton
	_expect(picker.get_selected_metadata() == dock.profile_controls.profile.style,
		"initial selection matches the working profile")
	var candidate := dock.create_placement_candidate() as Node3D
	_expect(candidate != null, "the initial profile generates a placement candidate")
	if candidate != null:
		candidate.free()
	var found := false
	for index in picker.item_count:
		if picker.get_item_metadata(index) != SAMPLE_PROFILE.style:
			continue
		found = true
		picker.select(index)
		picker.item_selected.emit(index)
		dock.get_node("%Generate").pressed.emit()
		var preview := dock.preview.current_model as Node3D
		_expect(preview != null and preview.has_node("FrontFacade/Door_01"), "sample style generates a preview")
		break
	_expect(found, "the sample profile's style is available")
	dock.free()


func _check_dock_generation_diagnostics() -> void:
	_case = "Dock generation diagnostics"
	var dock := _open_dock()
	var status := dock.get_node_or_null("%GenerationDiagnostics") as TextEdit
	_expect(status != null, "Dock exposes a readable generation status")
	if status == null:
		dock.free()
		return
	var source := SAMPLE_PROFILE.duplicate() as BuildingProfile
	source.style = Fixtures.copy_building_style(source.style)
	source.style.facade.window = source.style.facade.window.duplicate() as WindowStyle
	dock.profile_controls.load_profile(source)
	dock.get_node("%Generate").pressed.emit()
	var original := dock.preview.current_model as Node3D
	_expect(original != null and not status.visible, "clean initial preview has no messages")
	source.style.facade.window.height = -1.0
	# The dock also logs this expected rejection to the engine console.
	var printing_errors := Engine.is_printing_error_messages()
	Engine.set_print_error_messages(false)
	dock.get_node("%Generate").pressed.emit()
	Engine.set_print_error_messages(printing_errors)
	_expect(dock.preview.current_model == original and status.visible
		and "Error:" in status.text and "window.height" in status.text,
		"malformed opening shows its property and retains the exact preview")
	source.style.facade.window.height = 8.0
	dock.get_node("%Generate").pressed.emit()
	var replacement := dock.preview.current_model as Node3D
	_expect(replacement != null and replacement != original and replacement.has_node("FrontFacade/Wall")
		and not replacement.has_node("FrontFacade/Window_01"), "valid non-fitting opening produces a new solid wall")
	_expect(status.visible and "Warning:" in status.text and "Error:" not in status.text, "a fit warning replaces the fatal message")
	source.style.facade.window.height = 1.0
	dock.get_node("%Generate").pressed.emit()
	_expect(dock.preview.current_model != replacement and not status.visible and status.text.is_empty(),
		"clean regeneration installs a new preview and clears stale messages")
	dock.free()


func _check_dock_fractional_footprint() -> void:
	_case = "Dock fractional footprint"
	var dock := _open_dock()
	var source := SAMPLE_PROFILE.duplicate() as BuildingProfile
	var width := dock.get_node("%Width") as SpinBox
	var depth := dock.get_node("%Depth") as SpinBox
	source.footprint_size = Vector2(5.25, 6.75)
	dock.profile_controls.load_profile(source)
	_expect(is_equal_approx(width.value, 5.25) and is_equal_approx(depth.value, 6.75),
		"loaded footprint displays fractional dimensions")
	width.value = 8
	_expect(dock.profile_controls.profile.footprint_size == Vector2(8, 6.75), "width edit preserves depth")
	dock.profile_controls.load_profile(source)
	depth.value = 4
	_expect(dock.profile_controls.profile.footprint_size == Vector2(5.25, 4), "depth edit preserves width")
	dock.free()


func _check_dock_inherited_pitch() -> void:
	_case = "Dock live inherited pitch"
	var dock := _open_dock()
	var source := SAMPLE_PROFILE.duplicate() as BuildingProfile
	var first := Fixtures.copy_building_style(SAMPLE_PROFILE.style)
	var second := Fixtures.copy_building_style(SAMPLE_PROFILE.style)
	second.roof.pitch = 35.0
	source.style = first
	dock.profile_controls.load_profile(source)

	var pitch := dock.get_node("%Pitch") as HSlider
	var pitch_value := dock.get_node("%PitchValue") as SpinBox
	var picker := dock.get_node("%Style") as OptionButton
	var cancellations := [0]
	dock.placement_cancellation_requested.connect(func(): cancellations[0] += 1)
	var edits := [0]
	pitch.value_changed.connect(func(_value: float) -> void: edits[0] += 1)
	pitch_value.value_changed.connect(func(_value: float) -> void: edits[0] += 1)
	first.roof.pitch = 40.0
	_expect(cancellations[0] == 1, "nested roof edit invalidates once")
	_expect(is_equal_approx(pitch.value, 40.0) and is_equal_approx(pitch_value.value, 40.0)
		and not pitch.editable and edits[0] == 0, "live style edit refreshes both inherited controls silently")
	first.roof = RoofStyle.new()
	first.roof.pitch = 42.0
	_expect(is_equal_approx(pitch.value, 42.0), "new roof reference is observed")

	cancellations[0] = 0
	var index := picker.item_count
	picker.add_item("Test style")
	picker.set_item_metadata(index, second)
	picker.select(index)
	picker.item_selected.emit(index)
	_expect(cancellations[0] == 1, "style selection invalidates once")
	second.roof.pitch = 37.0
	first.roof.pitch = 45.0
	_expect(cancellations[0] == 2, "old style no longer invalidates")
	_expect(is_equal_approx(pitch.value, 37.0), "style selection follows the new style's live default")
	var old_profile: BuildingProfile = dock.profile_controls.profile
	source.style = first
	dock.profile_controls.load_profile(source)
	cancellations[0] = 0
	old_profile.footprint_size = Vector2(7, 8)
	_expect(cancellations[0] == 0, "replaced profile no longer invalidates")
	first.roof.pitch = 46.0
	_expect(is_equal_approx(pitch.value, 46.0), "loading a recipe restores live inheritance")
	dock.free()


func _check_preview() -> void:
	_case = "Preview isolation and camera controls"
	var dock := _open_dock()
	dock.get_node("%ShowRoof").button_pressed = false
	dock.get_node("%ShowFrontFaçade").button_pressed = false
	var candidate: Node3D = dock.create_placement_candidate()
	var model: Node3D = dock.preview.current_model
	_expect(candidate != null and model != null and candidate != model, "independent preview copy")
	if candidate != null and model != null:
		for path in ["Roof", "FrontFacade"]:
			_expect(candidate.get_node(path).visible and not model.get_node(path).visible,
				"preview hides only its own " + path)
	if candidate != null:
		candidate.free()

	var layer = dock.get_node("%InputLayer")
	var camera := dock.get_node("%Camera3D") as Camera3D
	layer.reset_requested.emit()
	var original := camera.transform
	layer.orbit_requested.emit(Vector2(40, 25))
	layer.zoom_requested.emit(1.2)
	_expect(not camera.transform.is_equal_approx(original), "orbit moves the camera")
	_expect(dock.get_node("%YawValue").value == dock.get_node("%Yaw").value, "shared yaw")
	layer.reset_requested.emit()
	_expect(camera.transform.is_equal_approx(original), "reset restores framing")
	_expect(dock.get_node("%ZoomValue").value == 1.0, "reset restores shared zoom")
	dock.free()

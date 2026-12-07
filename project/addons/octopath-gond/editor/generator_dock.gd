@tool
extends Container

signal placement_requested
signal placement_cancellation_requested

const PreviewPanel = preload("preview_panel.gd")
const ConfigurationPanel = preload("configuration_panel.gd")

const DEFAULT_PROFILE = preload("res://addons/octopath-gond/config/profile/house.tres")
const ProfileControls = preload("profile_controls.gd")

@onready var profile_controls: ProfileControls = %ParameterContainer
@onready var _configuration_panel: ConfigurationPanel = $ConfigurationWrapper
@onready var preview: PreviewPanel = $PreviewFrame
@onready var _yaw: HSlider = %Yaw
@onready var _yaw_value: SpinBox = %YawValue
@onready var _elevation: HSlider = %Elevation
@onready var _elevation_value: SpinBox = %ElevationValue
@onready var _zoom: HSlider = %Zoom
@onready var _zoom_value: SpinBox = %ZoomValue

@onready var _generate_button: Button = %Generate
@onready var _place_button: Button = %Place
# todo Place the tooltip in a more prominent location in the viewport, or make it a popup.
@onready var _placement_tooltip: RichTextLabel = %PlacementTooltip
@onready var _generation_diagnostics: TextEdit = %GenerationDiagnostics

@onready var _view_mode: CheckButton = %ViewModeButton
@onready var _show_roof: CheckBox = %ShowRoof
@onready var _show_front_facade: CheckBox = %ShowFrontFaçade

var editor_scale := 1.0
var _generator: BuildingGenerator


## Initializes the generator and connects profile, placement, and preview controls.
func _ready() -> void:
	if not _initialize_generator():
		return

	_configuration_panel.apply_editor_scale(editor_scale)
	profile_controls.load_profile(DEFAULT_PROFILE)
	profile_controls.profile_changed.connect(_cancel_placement)
	_generate_button.pressed.connect(_update_preview)
	_place_button.pressed.connect(placement_requested.emit)
	_setup_preview_controls()


## Instantiates the registered native generator and reports whether it succeeded.
func _initialize_generator() -> bool:
	if not ClassDB.class_exists("BuildingGenerator"):
		push_error("BuildingGenerator: the extension class is not registered.")
		return false

	_generator = ClassDB.instantiate("BuildingGenerator") as BuildingGenerator
	return _generator != null


## Connects camera and component visibility controls to the preview.
func _setup_preview_controls() -> void:
	_yaw.share(_yaw_value)
	_elevation.share(_elevation_value)
	_zoom.share(_zoom_value)

	preview.bind_camera_controls(_yaw, _elevation, _zoom)
	_view_mode.toggled.connect(preview.camera.set_perspective_enabled)
	preview.camera.set_perspective_enabled(_view_mode.button_pressed)

	_show_roof.toggled.connect(preview.set_roof_visible)
	_show_front_facade.toggled.connect(preview.set_front_facade_visible)
	preview.set_roof_visible(_show_roof.button_pressed)
	preview.set_front_facade_visible(_show_front_facade.button_pressed)


## Generates a new, detached building and displays diagnostics.
## The caller must attach or free the returned node.
func _request_generation() -> Node3D:
	if _generator == null or profile_controls.profile == null:
		return null

	var building := _generator.generate_from_profile(profile_controls.profile) as Node3D
	_show_diagnostics(_generator.get_last_diagnostics())
	return building


## Displays the latest diagnostic messages and hides the panel when empty.
func _show_diagnostics(diagnostics: Array) -> void:
	var messages := PackedStringArray()
	for diagnostic in diagnostics:
		var severity := String(diagnostic["severity"]).capitalize()
		messages.append("%s: %s" % [
			severity,
			diagnostic["message"]
		])

	_generation_diagnostics.text = "\n".join(messages)
	_generation_diagnostics.visible = not messages.is_empty()


## Cancels placement and replaces the preview only after successful generation.
func _update_preview() -> void:
	_cancel_placement()

	var building := _request_generation()
	if building != null:
		preview.show_building(building)


## The caller owns the detached candidate. Preview edits affect only the copy.
func create_placement_candidate() -> Node3D:
	var building := _request_generation()

	if building == null:
		return null

	var display_copy := building.duplicate(0) as Node3D

	if display_copy != null:
		preview.show_building(display_copy)

	return building


## Requests cancellation of the active placement session.
func _cancel_placement() -> void:
	placement_cancellation_requested.emit()


## Displays the placement session status message.
func set_placement_tooltip(message: String) -> void:
	_placement_tooltip.text = message

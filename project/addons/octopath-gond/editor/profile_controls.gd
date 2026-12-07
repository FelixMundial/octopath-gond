@tool
extends VBoxContainer

## Emitted once when the current recipe or its shared style changes.
signal profile_changed

const BUNDLED_STYLES: Array[BuildingStyle] = [
	preload("res://addons/octopath-gond/config/styles/western_house_01.tres"),
]

@onready var _building_style: OptionButton = %Style
@onready var _width: SpinBox = %Width
@onready var _depth: SpinBox = %Depth

@onready var _pitch: HSlider = %Pitch
@onready var _pitch_value: SpinBox = %PitchValue

var profile: BuildingProfile
var _observed_style: BuildingStyle


## Configures generation limits and connects profile controls.
func _ready() -> void:
	var limits := BuildingProfile.get_generation_limits()
	_set_generation_range(_width, limits.width)
	_set_generation_range(_depth, limits.depth)
	_set_generation_range(_pitch, limits.roof_pitch)
	_pitch.share(_pitch_value)

	_width.value_changed.connect(_on_footprint_changed.bind(_width))
	_depth.value_changed.connect(_on_footprint_changed.bind(_depth))
	_building_style.item_selected.connect(_on_style_selected)


## Applies the minimum and maximum generation limits to a range control.
func _set_generation_range(control: Range, limits: Vector2) -> void:
	control.min_value = limits.x
	control.max_value = limits.y


## Duplicates the recipe for local editing and populates the style and size controls.
func load_profile(source: BuildingProfile) -> void:
	if profile != null:
		profile.changed.disconnect(_on_profile_changed)
	# Edit the recipe locally while retaining its shared style Resource.
	profile = source.duplicate() as BuildingProfile
	profile.changed.connect(_on_profile_changed)
	_refresh_footprint()

	_populate_styles()
	_observe_profile_style()
	profile_changed.emit()


## Displays the current profile dimensions without emitting change signals.
func _refresh_footprint() -> void:
	_width.set_value_no_signal(profile.footprint_size.x)
	_depth.set_value_no_signal(profile.footprint_size.y)


## Populates bundled styles and includes the selected external style if needed.
func _populate_styles() -> void:
	var styles := BUNDLED_STYLES.duplicate()
	if profile.style != null and not styles.has(profile.style):
		styles.append(profile.style)

	_building_style.clear()
	for style: BuildingStyle in styles:
		_building_style.add_item(style.display_name)
		_building_style.set_item_metadata(_building_style.item_count - 1, style)
	_building_style.select(styles.find(profile.style))


## Synchronizes controls and style observation, then emits profile_changed.
func _on_profile_changed() -> void:
	_refresh_footprint()
	if _observed_style != profile.style:
		if _building_style.get_selected_metadata() != profile.style:
			_populate_styles()
		_observe_profile_style()
	profile_changed.emit()


## Assigns the style selected in the control.
func _on_style_selected(index: int) -> void:
	profile.style = _building_style.get_item_metadata(index) as BuildingStyle


## Reconnects style change notifications and refreshes the roof pitch controls.
func _observe_profile_style() -> void:
	if _observed_style != profile.style:
		if _observed_style != null:
			_observed_style.changed.disconnect(_on_selected_style_changed)
		_observed_style = profile.style
		if _observed_style != null:
			_observed_style.changed.connect(_on_selected_style_changed)
	_update_pitch_controls()


## Refreshes the inherited roof pitch when the selected style changes.
func _on_selected_style_changed() -> void:
	_update_pitch_controls()
	profile_changed.emit()


## Applies a whole-unit edit while preserving the other profile dimension.
func _on_footprint_changed(value: float, control: SpinBox) -> void:
	control.set_value_no_signal(roundf(value))
	var size := profile.footprint_size
	if control == _width:
		size.x = control.value
	else:
		size.y = control.value
	profile.footprint_size = size


## Displays the selected style's roof pitch.
func _update_pitch_controls() -> void:
	var roof := profile.style.roof if profile.style != null else null
	if roof == null:
		roof = RoofStyle.new()
	_pitch.set_value_no_signal(roof.pitch)

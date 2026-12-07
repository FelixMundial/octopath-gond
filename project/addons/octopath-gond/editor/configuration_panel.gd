@tool
extends ScrollContainer

const ViewModeControl = preload("view_mode_button.gd")

@onready var _configuration_container: VBoxContainer = %ConfigurationContainer
@onready var _parameters_section: FoldableContainer = %ConfigurationContainer/GenerationFolder
@onready var _camera_section: FoldableContainer = %ConfigurationContainer/CameraControlsWrapper
@onready var _view_mode: ViewModeControl = %ViewModeButton
@onready var _sliders: Array[HSlider] = [%Pitch, %Yaw, %Elevation, %Zoom]
@onready var _labels: Array[Control] = [
	%StyleLabel, %PitchLabel, %YawLabel, %ElevationLabel, %ZoomLabel, %ViewModeLabel,
]
@onready var _spin_boxes: Array[Control] = [%PitchValue, %YawValue, %ElevationValue, %ZoomValue]
@onready var _slider_heights := _sliders.map(
	func(slider: HSlider) -> float: return slider.custom_minimum_size.y
)


## Watches foldable content size changes to preserve the configuration width.
func _ready() -> void:
	for section: FoldableContainer in [_parameters_section, _camera_section]:
		var content := section.get_child(0) as Control
		content.minimum_size_changed.connect(_reserve_configuration_width_on_collapse)


## Scales editor controls and theme assets, then aligns and reserves column widths.
func apply_editor_scale(editor_scale: float) -> void:
	_view_mode.apply_editor_scale(editor_scale)

	var scene_theme := ThemeDB.get_default_theme()
	_scale_slider_styles(scene_theme, editor_scale)
	_scale_slider_icons(scene_theme, editor_scale)
	_scale_slider_heights(editor_scale)
	_match_column_widths(_labels)
	_match_column_widths(_spin_boxes)
	_reserve_configuration_width_on_collapse()


## Applies scaled slider theme styles to the configuration controls.
func _scale_slider_styles(scene_theme: Theme, editor_scale: float) -> void:
	for style_name in ["slider", "grabber_area", "grabber_area_highlight"]:
		var base_style := scene_theme.get_stylebox(style_name, "HSlider")
		var scaled_style := _scaled_corners(base_style, editor_scale)
		for side in [SIDE_TOP, SIDE_BOTTOM]:
			scaled_style.set_content_margin(side, base_style.get_margin(side) * editor_scale)
		for slider in _sliders:
			slider.add_theme_stylebox_override(style_name, scaled_style)


## Applies scaled slider icons to the configuration controls.
func _scale_slider_icons(scene_theme: Theme, editor_scale: float) -> void:
	for icon_name in ["grabber", "grabber_highlight", "grabber_disabled"]:
		var icon := scene_theme.get_icon(icon_name, "HSlider")
		if icon is DPITexture:
			icon = DPITexture.create_from_string(
				icon.get_source(), icon.base_scale * editor_scale, icon.saturation, icon.color_map
			)
		for slider in _sliders:
			slider.add_theme_icon_override(icon_name, icon)


## Scales slider minimum heights from their original values.
func _scale_slider_heights(editor_scale: float) -> void:
	for index in _sliders.size():
		var height: float = _slider_heights[index]
		_sliders[index].custom_minimum_size.y = maxf(height, roundf(height * editor_scale))


## Sets each control minimum width to the largest combined minimum in the group.
func _match_column_widths(controls: Array[Control]) -> void:
	var width := 0.0
	for control in controls:
		width = maxf(width, control.get_combined_minimum_size().x)
	for control in controls:
		control.custom_minimum_size.x = width


## Returns a copy of a flat style with its corner radii scaled.
func _scaled_corners(base_style: StyleBox, editor_scale: float) -> StyleBoxFlat:
	var scaled_style := base_style.duplicate() as StyleBoxFlat
	for corner in [CORNER_TOP_LEFT, CORNER_TOP_RIGHT, CORNER_BOTTOM_RIGHT, CORNER_BOTTOM_LEFT]:
		scaled_style.set_corner_radius(corner, roundi(scaled_style.get_corner_radius(corner) * editor_scale))
	return scaled_style


## Reserves the widest section content and panel padding when sections collapse.
func _reserve_configuration_width_on_collapse() -> void:
	var width := 0.0
	for section: FoldableContainer in [_parameters_section, _camera_section]:
		var content := section.get_child(0) as Control
		var padding := section.get_theme_stylebox("panel").get_minimum_size().x
		width = maxf(width, content.get_combined_minimum_size().x + padding)
	_configuration_container.custom_minimum_size.x = width

@tool
extends CheckButton

const ORTHOGONAL_CAPTION := "Orthogonal"
const PERSPECTIVE_CAPTION := "Perspective"

@onready var _track: PanelContainer = $Panel
@onready var _thumb: Panel = $Panel/Contents/Thumb
@onready var _caption: Label = $Panel/Contents/Text
@onready var _thumb_width := _thumb.custom_minimum_size.x
@onready var _track_style := _track.get_theme_stylebox("panel") as StyleBoxFlat


## Connects the toggle and initializes the caption and thumb position.
func _ready() -> void:
	toggled.connect(_update_presentation)
	_update_presentation(button_pressed)


## Scales the toggle styles and reserves room for both view-mode captions.
func apply_editor_scale(editor_scale: float) -> void:
	var thumb_size := roundf(_thumb_width * editor_scale)
	_thumb.custom_minimum_size = Vector2(thumb_size, thumb_size)
	var thumb_style := _thumb.get_theme_stylebox("panel").duplicate() as StyleBoxFlat
	thumb_style.set_corner_radius_all(roundi(thumb_size * 0.5))
	_thumb.add_theme_stylebox_override("panel", thumb_style)

	var track_style := _track_style.duplicate() as StyleBoxFlat
	for corner in [CORNER_TOP_LEFT, CORNER_TOP_RIGHT, CORNER_BOTTOM_RIGHT, CORNER_BOTTOM_LEFT]:
		track_style.set_corner_radius(
			corner, roundi(track_style.get_corner_radius(corner) * editor_scale)
		)
	_track.add_theme_stylebox_override("panel", track_style)

	_reserve_caption_width()


## Reserves enough space for either projection caption and the toggle track.
func _reserve_caption_width() -> void:
	var font := _caption.get_theme_font("font")
	var font_size := _caption.get_theme_font_size("font_size")
	_caption.custom_minimum_size.x = maxf(
		font.get_string_size(ORTHOGONAL_CAPTION, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size).x,
		font.get_string_size(PERSPECTIVE_CAPTION, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size).x
	)
	custom_minimum_size = custom_minimum_size.max(
		_track.get_combined_minimum_size() + Vector2(4, 4)
	)


## Updates the caption and thumb position to reflect the selected projection.
func _update_presentation(is_perspective: bool) -> void:
	_caption.text = PERSPECTIVE_CAPTION if is_perspective else ORTHOGONAL_CAPTION
	_thumb.get_parent().move_child(_thumb, 1 if is_perspective else 0)

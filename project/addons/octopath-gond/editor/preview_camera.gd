@tool
extends Camera3D

const PreviewInput = preload("preview_input.gd")

const DEFAULT_YAW := 35.0
const DEFAULT_ELEVATION := 28.0
const DEFAULT_ZOOM := 1.0
const ORBIT_SENSITIVITY := 0.35

var _input_layer: PreviewInput
var _viewport: SubViewport
var _yaw: Range
var _elevation: Range
var _zoom: Range

var _center := Vector3.ZERO
var _radius := 3.0
var _pan_offset := Vector3.ZERO
var _orbit_remainder := Vector2.ZERO
var _zoom_target := DEFAULT_ZOOM


## Connects camera sliders, preview input, and viewport resizing.
func bind_controls(
	yaw_control: Range,
	elevation_control: Range,
	zoom_control: Range,
	layer: PreviewInput
) -> void:
	_input_layer = layer
	_viewport = get_viewport() as SubViewport
	_yaw = yaw_control
	_elevation = elevation_control
	_zoom = zoom_control
	_zoom_target = _zoom.value

	# Refresh the camera when either orbit slider changes.
	var update_from_slider := func(_value: float) -> void:
		_update_camera()
	_yaw.value_changed.connect(update_from_slider)
	_elevation.value_changed.connect(update_from_slider)
	_zoom.value_changed.connect(_on_zoom_changed)
	_viewport.size_changed.connect(_update_camera)

	make_current()
	keep_aspect = Camera3D.KEEP_HEIGHT
	fov = 45.0

	_input_layer.orbit_started.connect(_on_orbit_started)
	_input_layer.orbit_requested.connect(_orbit_camera)
	_input_layer.pan_requested.connect(_pan_camera)
	_input_layer.zoom_requested.connect(_apply_zoom_factor)
	_input_layer.reset_requested.connect(_reset_camera)


## Frames a model using its center in camera-parent coordinates and radius.
func frame_model(center_in_parent: Vector3, model_radius: float) -> void:
	_center = center_in_parent
	_radius = model_radius
	_pan_offset = Vector3.ZERO
	_update_camera()


## Selects perspective or orthographic projection and updates the camera.
func set_perspective_enabled(is_perspective: bool) -> void:
	projection = (
		Camera3D.PROJECTION_PERSPECTIVE if is_perspective else Camera3D.PROJECTION_ORTHOGONAL
	)
	_update_camera()


## Positions and scales the camera from the sliders, model bounds, and pan offset.
func _update_camera() -> void:
	var target := _center + _pan_offset

	var az := deg_to_rad(_yaw.value)
	var el := deg_to_rad(_elevation.value)
	var horizontal := cos(el)

	var direction := Vector3(
		sin(az) * horizontal,
		sin(el),
		cos(az) * horizontal
	)

	var aspect := float(maxi(1, _viewport.size.x)) \
		/ maxi(1, _viewport.size.y)

	var view_scale := 1.0 / (_zoom.value * minf(1.0, aspect))
	var distance := _radius * 3.0
	if projection == Camera3D.PROJECTION_ORTHOGONAL:
		size = 2.2 * _radius * view_scale
	else:
		distance = maxf(_radius * 1.2, distance * view_scale)

	position = target + direction * distance
	look_at((get_parent() as Node3D).to_global(target), Vector3.UP)


## Clears accumulated sub-degree orbit movement at the start of an orbit gesture.
func _on_orbit_started() -> void:
	_orbit_remainder = Vector2.ZERO


## Applies drag movement to orbit sliders, preserving movement lost to slider snapping.
func _orbit_camera(delta: Vector2) -> void:
	# The sliders snap to whole degrees, so carry sub-degree movement into the next event.
	var movement := Vector2(-delta.x, delta.y) * ORBIT_SENSITIVITY + _orbit_remainder
	var new_yaw := wrapf(
		_yaw.value + movement.x,
		_yaw.min_value,
		_yaw.max_value
	)

	var new_elevation := clampf(
		_elevation.value + movement.y,
		_elevation.min_value,
		_elevation.max_value
	)

	_yaw.set_value_no_signal(new_yaw)
	_elevation.set_value_no_signal(new_elevation)
	_orbit_remainder = Vector2(new_yaw - _yaw.value, new_elevation - _elevation.value)
	_update_camera()


## Preserve sub-step gesture changes independently of the rounded control.
func _apply_zoom_factor(factor: float) -> void:
	var next_zoom := clampf(_zoom_target * factor, _zoom.min_value, _zoom.max_value)
	_zoom_target = next_zoom
	_zoom.set_value_no_signal(next_zoom)
	_update_camera()


## Updates the zoom target and camera when the zoom slider changes.
func _on_zoom_changed(value: float) -> void:
	_zoom_target = value
	_update_camera()


## Moves the camera target along screen axes using the current view scale.
func _pan_camera(delta: Vector2) -> void:
	var target := _center + _pan_offset
	var visible_height: float

	if projection == Camera3D.PROJECTION_ORTHOGONAL:
		visible_height = size
	else:
		var distance := position.distance_to(target)

		visible_height = (
			2.0 * distance
			* tan(deg_to_rad(fov * 0.5))
		)

	var units_per_pixel := (
		visible_height / maxf(1.0, _input_layer.size.y)
	)

	# Pan along screen axes regardless of orbit angle.
	var right := transform.basis.x.normalized()
	var up := transform.basis.y.normalized()

	_pan_offset += (
		-right * delta.x
		+ up * delta.y
	) * units_per_pixel

	_update_camera()


## Restores default orbit and zoom values and clears the pan offset.
func _reset_camera() -> void:
	_pan_offset = Vector3.ZERO
	_orbit_remainder = Vector2.ZERO

	_yaw.set_value_no_signal(DEFAULT_YAW)
	_elevation.set_value_no_signal(DEFAULT_ELEVATION)
	_zoom.set_value_no_signal(DEFAULT_ZOOM)
	_zoom_target = DEFAULT_ZOOM

	_update_camera()

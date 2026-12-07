@tool
extends Control

signal orbit_started
signal orbit_requested(delta: Vector2)
signal pan_requested(delta: Vector2)
signal zoom_requested(factor: float)
signal reset_requested

const TRACKPAD_DRAG_SCALE := 24.0
const ZOOM_FACTOR := 1.12


## Translates mouse and trackpad events into orbit, pan, zoom, and reset signals.
func _gui_input(event: InputEvent) -> void:
	if event is InputEventMouseButton:
		_handle_mouse_button(event)
	elif event is InputEventMouseMotion:
		_handle_mouse_motion(event)
	elif event is InputEventPanGesture:
		_handle_pan_gesture(event)
	elif event is InputEventMagnifyGesture:
		zoom_requested.emit(event.factor)
		accept_event()


## Emits zoom, reset, or orbit-start signals for supported mouse buttons.
func _handle_mouse_button(event: InputEventMouseButton) -> void:
	if not event.pressed:
		return
	match event.button_index:
		MOUSE_BUTTON_WHEEL_UP:
			zoom_requested.emit(ZOOM_FACTOR)
		MOUSE_BUTTON_WHEEL_DOWN:
			zoom_requested.emit(1.0 / ZOOM_FACTOR)
		MOUSE_BUTTON_LEFT:
			if event.double_click:
				reset_requested.emit()
		MOUSE_BUTTON_MIDDLE:
			orbit_started.emit()
		_:
			return
	accept_event()


## Emits pan or orbit movement for the active mouse drag.
func _handle_mouse_motion(motion: InputEventMouseMotion) -> void:
	var left_pressed := (motion.button_mask & MOUSE_BUTTON_MASK_LEFT) != 0
	var middle_pressed := (motion.button_mask & MOUSE_BUTTON_MASK_MIDDLE) != 0

	if left_pressed or (middle_pressed and motion.shift_pressed):
		pan_requested.emit(motion.relative)
		accept_event()

	elif middle_pressed:
		orbit_requested.emit(motion.relative)
		accept_event()


## Converts trackpad pan gestures into zoom, pan, or orbit requests.
func _handle_pan_gesture(gesture: InputEventPanGesture) -> void:
	if gesture.ctrl_pressed:
		zoom_requested.emit(pow(ZOOM_FACTOR, -gesture.delta.y))
	else:
		# Convert scroll deltas to approximate drag deltas for the camera controls.
		var drag := -gesture.delta * TRACKPAD_DRAG_SCALE
		if gesture.shift_pressed:
			pan_requested.emit(drag)
		else:
			orbit_requested.emit(drag)
	accept_event()

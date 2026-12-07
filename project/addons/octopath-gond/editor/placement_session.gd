@tool
extends RefCounted

signal tooltip_changed(message: String)

const ScenePlacement = preload("scene_placement.gd")
const Ghost = preload("placement_ghost.gd")
const Picker = preload("placement_picker.gd")

const ROTATION_STEP_DEGREES := 15.0

var _scene_root: Node3D
var _candidate: Node3D
var _ghost: Node3D

var _yaw := 0.0
var _grid_step := 1.0


## Starts a session. Takes responsibility for building on success.
func begin_session(
	scene_root: Node3D,
	building: Node3D,
	grid_step: float
) -> bool:
	cancel_placement()

	if not ScenePlacement.can_place(scene_root):
		return false

	if not is_instance_valid(building):
		return false

	if building.get_parent() != null or building.is_queued_for_deletion():
		return false

	if not is_finite(grid_step) or grid_step < 0.0:
		return false

	var ghost := Ghost.create(building)

	if ghost == null:
		return false

	_scene_root = scene_root
	_candidate = building
	_ghost = ghost

	_yaw = 0.0
	_grid_step = grid_step

	_scene_root.add_child(_ghost, false, Node.INTERNAL_MODE_BACK)

	_ghost.top_level = true

	tooltip_changed.emit(
		"Move in 3D viewport · Q/E rotate · Click place · Esc cancel"
	)

	return true


## Moves the ghost to a valid placement point.
func _move_ghost(
	camera: Camera3D,
	mouse_position: Vector2
) -> bool:
	var hit: Variant = Picker.pick_ground(camera, mouse_position, _grid_step)

	if hit == null:
		_ghost.hide()
		return false

	var point: Vector3 = hit

	_ghost.global_transform = Transform3D(
		Basis(Vector3.UP, deg_to_rad(_yaw)),
		point
	)

	_ghost.show()

	return true


## Changes orientation without regenerating geometry.
func _rotate_ghost(degrees: float) -> void:
	_yaw = wrapf(_yaw + degrees, -180.0, 180.0)

	_ghost.global_basis = Basis(
		Vector3.UP,
		deg_to_rad(_yaw)
	)


## Disposes of any objects still owned by this session.
func _clear_session() -> void:
	if is_instance_valid(_ghost):
		_ghost.free()

	if is_instance_valid(_candidate):
		_candidate.free()

	_ghost = null
	_candidate = null
	_scene_root = null


## Cancels the session without changing the edited scene.
func cancel_placement() -> void:
	var was_active := (
		is_instance_valid(_candidate)
		or is_instance_valid(_ghost)
	)

	_clear_session()

	if was_active:
		tooltip_changed.emit("Placement cancelled.")


## Transfers the detached candidate out of the session.
func _take_candidate() -> Node3D:
	var building := _candidate
	_candidate = null
	return building


## Transfers the candidate to the editor's undo history.
func _confirm_placement(undo: EditorUndoRedoManager) -> void:
	var building := _take_candidate()
	var scene_root := _scene_root
	var world_transform := _ghost.global_transform

	_clear_session()

	if not ScenePlacement.commit_placement(undo, scene_root, building, world_transform):
		if is_instance_valid(building):
			building.free()

		tooltip_changed.emit("Placement failed.")
		return

	tooltip_changed.emit(
		"Building placed. Save the scene to retain it."
	)


## Handles only the input required by an active placement session.
func handle_input(
	camera: Camera3D,
	event: InputEvent,
	undo: EditorUndoRedoManager
) -> int:
	if not _ensure_active_session():
		return EditorPlugin.AFTER_GUI_INPUT_PASS

	if event is InputEventKey:
		return _handle_key_input(event)
	if event is InputEventMouse:
		return _handle_mouse_input(camera, event, undo)
	return EditorPlugin.AFTER_GUI_INPUT_PASS


## Checks session objects and cancels an invalid session.
func _ensure_active_session() -> bool:
	if not is_instance_valid(_candidate):
		if is_instance_valid(_ghost):
			cancel_placement()
		return false
	if not ScenePlacement.can_place(_scene_root) or not is_instance_valid(_ghost):
		cancel_placement()
		return false
	return true


## Returns whether editor navigation modifiers are pressed.
func _has_navigation_modifier(event: InputEventWithModifiers) -> bool:
	return event.alt_pressed or event.ctrl_pressed or event.meta_pressed


## Handles placement cancellation and rotation while preserving editor navigation.
func _handle_key_input(event: InputEventKey) -> int:
	if not event.pressed or event.echo:
		return EditorPlugin.AFTER_GUI_INPUT_PASS

	if event.keycode == KEY_ESCAPE:
		cancel_placement()
		return EditorPlugin.AFTER_GUI_INPUT_STOP

	if (
		_has_navigation_modifier(event)
		or Input.is_mouse_button_pressed(MOUSE_BUTTON_RIGHT)
		or Input.is_mouse_button_pressed(MOUSE_BUTTON_MIDDLE)
	):
		return EditorPlugin.AFTER_GUI_INPUT_PASS

	match event.keycode:
		KEY_Q:
			_rotate_ghost(-ROTATION_STEP_DEGREES)
			return EditorPlugin.AFTER_GUI_INPUT_STOP

		KEY_E:
			_rotate_ghost(ROTATION_STEP_DEGREES)
			return EditorPlugin.AFTER_GUI_INPUT_STOP

	return EditorPlugin.AFTER_GUI_INPUT_PASS


## Updates or confirms placement while preserving editor navigation.
func _handle_mouse_input(
	camera: Camera3D,
	event: InputEventMouse,
	undo: EditorUndoRedoManager
) -> int:
	# Preserve normal editor camera navigation and modifier shortcuts.
	if (
		_has_navigation_modifier(event)
		or (
			event.button_mask
			& (MOUSE_BUTTON_MASK_RIGHT | MOUSE_BUTTON_MASK_MIDDLE)
		) != 0
	):
		return EditorPlugin.AFTER_GUI_INPUT_PASS

	if event is InputEventMouseMotion:
		_move_ghost(camera, event.position)
		return EditorPlugin.AFTER_GUI_INPUT_STOP

	if event is InputEventMouseButton:
		if event.button_index != MOUSE_BUTTON_LEFT:
			return EditorPlugin.AFTER_GUI_INPUT_PASS

		# The camera may have moved since the last motion event.
		if event.pressed and _move_ghost(camera, event.position):
			_confirm_placement(undo)

		return EditorPlugin.AFTER_GUI_INPUT_STOP

	return EditorPlugin.AFTER_GUI_INPUT_PASS

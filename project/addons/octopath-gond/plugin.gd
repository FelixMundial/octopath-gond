@tool
extends EditorPlugin

const DOCK_SCENE = preload("editor/generator_dock.tscn")
const DockContent = preload("editor/generator_dock.gd")
const PlacementSession = preload("editor/placement_session.gd")
const ScenePlacement = preload("editor/scene_placement.gd")
const DEFAULT_GRID_STEP := 1.0

var _dock: EditorDock
var _dock_content: DockContent
var _placement_session: PlacementSession


## Creates the placement session and dock, and connects editor events.
func _enter_tree() -> void:
	_placement_session = PlacementSession.new()
	_create_dock()
	_connect_placement_signals()
	scene_changed.connect(_on_scene_changed)
	main_screen_changed.connect(_on_main_screen_changed)

	set_input_event_forwarding_always_enabled()


## Creates and registers the scaled bottom-panel dock.
func _create_dock() -> void:
	_dock = EditorDock.new()
	_dock.name = "Octopath Gond"
	_dock.layout_key = "octopath-gond"
	_dock.title_color = Color("#00ff00")

	_dock.custom_minimum_size.y = 350.0
	_dock.default_slot = EditorDock.DOCK_SLOT_BOTTOM
	_dock.available_layouts = EditorDock.DOCK_LAYOUT_HORIZONTAL

	_dock_content = DOCK_SCENE.instantiate() as DockContent
	_dock_content.editor_scale = EditorInterface.get_editor_scale()
	_dock.add_child(_dock_content)
	add_dock(_dock)


## Connects dock placement requests and session status updates.
func _connect_placement_signals() -> void:
	_dock_content.placement_requested.connect(_on_place_requested)
	_dock_content.placement_cancellation_requested.connect(_placement_session.cancel_placement)
	_placement_session.tooltip_changed.connect(_dock_content.set_placement_tooltip)


## Cancels placement, disconnects editor events, and removes the dock.
func _exit_tree() -> void:
	if _placement_session != null:
		_placement_session.cancel_placement()

	scene_changed.disconnect(_on_scene_changed)
	main_screen_changed.disconnect(_on_main_screen_changed)

	if is_instance_valid(_dock):
		remove_dock(_dock)
		_dock.queue_free()

	_dock_content = null
	_dock = null
	_placement_session = null


## Accepts 3D nodes for editor input forwarding.
func _handles(object: Object) -> bool:
	return object is Node3D


## Generates a detached candidate and starts placement in the edited 3D scene.
func _on_place_requested() -> void:
	_placement_session.cancel_placement()

	var scene_root := EditorInterface.get_edited_scene_root() as Node3D

	if not ScenePlacement.can_place(scene_root):
		_dock_content.set_placement_tooltip("Open a scene with a Node3D root first.")
		return

	var building := _dock_content.create_placement_candidate()

	if building == null:
		_dock_content.set_placement_tooltip("Generation failed. Check the diagnostics.")
		return

	EditorInterface.set_main_screen_editor("3D")

	if not _placement_session.begin_session(scene_root, building, DEFAULT_GRID_STEP):
		building.free()
		_dock_content.set_placement_tooltip("Could not start placement.")


## Forwards 3D viewport input to the active placement session.
func _forward_3d_gui_input(
	camera: Camera3D,
	event: InputEvent
) -> int:
	if _placement_session == null:
		return AFTER_GUI_INPUT_PASS

	return _placement_session.handle_input(camera, event, get_undo_redo())


## Cancels placement when the edited scene changes.
func _on_scene_changed(_scene_root: Node) -> void:
	if _placement_session != null:
		_placement_session.cancel_placement()


## Cancels placement when leaving the 3D editor.
func _on_main_screen_changed(screen_name: String) -> void:
	if screen_name != "3D" and _placement_session != null:
		_placement_session.cancel_placement()

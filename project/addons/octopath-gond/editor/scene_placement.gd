@tool
extends RefCounted


## Only the active, invertible 3D scene root can receive a building.
static func can_place(root: Node3D) -> bool:
	if not is_instance_valid(root):
		return false

	if not root.is_inside_tree() or root.is_queued_for_deletion():
		return false

	if root != EditorInterface.get_edited_scene_root():
		return false

	var world := root.global_transform

	return (
		world.is_finite()
		and not is_zero_approx(world.basis.determinant())
	)


## Registers ownership for an embedded generated hierarchy.
static func _register_scene_ownership(
	undo: EditorUndoRedoManager,
	node: Node,
	scene_root: Node
) -> void:
	undo.add_do_method(node, &"set_owner", scene_root)

	for child in node.get_children():
		_register_scene_ownership(undo, child, scene_root)


## Adds a detached building through the editor's undo history.
## On validation failure, ownership remains with the caller.
static func commit_placement(
	undo: EditorUndoRedoManager,
	scene_root: Node3D,
	building: Node3D,
	world_transform: Transform3D
) -> bool:
	if not can_place(scene_root):
		return false

	if not is_instance_valid(building):
		return false

	if building.get_parent() != null or building.is_queued_for_deletion():
		return false

	if not world_transform.is_finite():
		return false

	var local_transform := (
		scene_root.global_transform.affine_inverse()
		* world_transform
	)

	if not local_transform.is_finite():
		return false

	building.transform = local_transform
	building.name = "Building"

	undo.create_action(
		"Place Generated Building",
		UndoRedo.MERGE_DISABLE,
		scene_root
	)

	undo.add_do_method(scene_root, &"add_child", building, true)

	undo.add_do_property(building, &"transform", local_transform)

	_register_scene_ownership(undo, building, scene_root)

	undo.add_undo_method(scene_root, &"remove_child", building)

	undo.add_do_reference(building)

	undo.commit_action()

	_select_building(building, scene_root)
	return true


## Selects the placed building if it remains under the edited scene root.
static func _select_building(building: Node3D, scene_root: Node3D) -> void:
	if is_instance_valid(building) and building.get_parent() == scene_root:
		var selection := EditorInterface.get_selection()
		selection.clear()
		selection.add_node(building)

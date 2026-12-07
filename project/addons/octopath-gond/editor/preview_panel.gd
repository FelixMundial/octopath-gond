@tool
extends Control

const PreviewInput = preload("preview_input.gd")

const PreviewCamera = preload("preview_camera.gd")
const ROOF_PATH := ^"Roof"
const FRONT_FACADE_PATH := ^"FrontFacade"

@onready var camera: PreviewCamera = %Camera3D
@onready var _model_root: Node3D = %ModelRoot
@onready var _input_layer: PreviewInput = %InputLayer

var current_model: Node3D
var _roof_visible := true
var _front_facade_visible := true


## Connects camera controls and the preview input layer.
func bind_camera_controls(yaw: Range, elevation: Range, zoom: Range) -> void:
	camera.bind_controls(yaw, elevation, zoom, _input_layer)


## Returns whether the current preview model is still a valid instance.
func has_building() -> bool:
	return is_instance_valid(current_model)


## Replaces the preview model, queues the previous model for deletion, and reframes the camera.
func show_building(building: Node3D) -> void:
	if has_building():
		_model_root.remove_child(current_model)
		current_model.queue_free()

	current_model = building
	_model_root.add_child(current_model)

	_apply_visibility()
	var bounds := _calculate_bounds(building)
	camera.frame_model(bounds.get_center(), maxf(0.5, bounds.size.length() * 0.5))


## Return bounds in the camera parent's coordinates. Empty models frame the origin.
func _calculate_bounds(building: Node3D) -> AABB:
	var bounds := AABB()
	var first := true
	var world := camera.get_parent() as Node3D
	var world_inverse := world.global_transform.affine_inverse()
	for node in building.find_children("*", "MeshInstance3D", true, false):
		var mesh := node as MeshInstance3D
		if mesh.mesh == null:
			continue
		var box: AABB = world_inverse * mesh.global_transform * mesh.get_aabb()
		bounds = box if first else bounds.merge(box)
		first = false
	return bounds


## Sets whether the preview roof and gables are visible.
func set_roof_visible(visible: bool) -> void:
	_roof_visible = visible
	_apply_visibility()


## Sets whether the preview front facade is visible.
func set_front_facade_visible(visible: bool) -> void:
	_front_facade_visible = visible
	_apply_visibility()


## Applies stored roof and front-facade visibility to the current model.
func _apply_visibility() -> void:
	if not is_instance_valid(current_model):
		return

	# Hide the roof and attic gables together.
	var roof := current_model.get_node_or_null(ROOF_PATH) as Node3D
	if roof:
		roof.visible = _roof_visible

	var front := current_model.get_node_or_null(FRONT_FACADE_PATH)

	if front is Node3D:
		front.visible = _front_facade_visible

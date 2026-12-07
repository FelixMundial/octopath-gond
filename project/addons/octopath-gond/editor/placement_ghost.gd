@tool
extends RefCounted


## Returns a detached visual duplicate. The placement session must free it.
static func create(building: Node3D) -> Node3D:
	# todo Once introducing authored components containing scripts, physics bodies or other behavior,
	# construct a strictly visual ghost from their mesh instances instead.
	var ghost := building.duplicate(0) as Node3D

	if ghost == null:
		return null

	ghost.name = "PlacementGhost"
	ghost.owner = null
	ghost.process_mode = Node.PROCESS_MODE_DISABLED

	var material := StandardMaterial3D.new()
	material.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	material.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	material.albedo_color = Color(0.15, 0.75, 1.0, 0.45)

	# The ghost must not belong to the saved scene.
	for child in ghost.find_children("*", "", true, false):
		child.owner = null

	for node in ghost.find_children("*", "MeshInstance3D", true, false):
		var mesh := node as MeshInstance3D
		mesh.material_override = material
		mesh.cast_shadow = (
			GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		)

	ghost.hide()

	return ghost

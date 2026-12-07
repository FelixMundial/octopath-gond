extends RefCounted

const SAMPLE = preload("res://addons/octopath-gond/config/profile/house.tres")
const Fixtures = preload("style_fixtures.gd")

var _failures := 0


func run() -> int:
	var generator := BuildingGenerator.new()
	var profile := SAMPLE.duplicate() as BuildingProfile
	profile.style = Fixtures.copy_building_style(SAMPLE.style)
	_check_meshes(generator, profile)
	profile.style.facade.corner_post_shape = 1
	profile.style.roof.edge_rounded = false
	_check_meshes(generator, profile)
	_check_wall_remainders(generator, profile)
	return _failures


func _expect(condition: bool, label: String) -> void:
	if not condition:
		_failures += 1
		printerr("Geometry test failed: ", label)


func _check_meshes(generator: BuildingGenerator, profile: BuildingProfile) -> void:
	var building := generator.generate_from_profile(profile)
	_expect(building != null, "valid building has inspectable meshes")
	if building == null:
		return
	for instance in building.find_children("*", "MeshInstance3D", true, false):
		var mesh := instance.mesh as ArrayMesh
		var path := str(building.get_path_to(instance))
		_expect(mesh != null and mesh.get_surface_count() > 0, path + " has geometry")
		if mesh == null:
			continue
		for surface in mesh.get_surface_count():
			var label := "%s surface %d" % [path, surface]
			_expect(mesh.surface_get_material(surface) != null, label + " has a material")
			_expect(mesh.surface_get_primitive_type(surface) == Mesh.PRIMITIVE_TRIANGLES,
				label + " uses triangles")
			_check_triangles(mesh.surface_get_arrays(surface), label)
	building.free()


func _check_triangles(arrays: Array, label: String) -> void:
	if (arrays.size() != Mesh.ARRAY_MAX
			or not arrays[Mesh.ARRAY_VERTEX] is PackedVector3Array
			or not arrays[Mesh.ARRAY_NORMAL] is PackedVector3Array
			or not arrays[Mesh.ARRAY_TEX_UV] is PackedVector2Array):
		_expect(false, label + " is missing vertex attributes")
		return
	var vertices: PackedVector3Array = arrays[Mesh.ARRAY_VERTEX]
	var normals: PackedVector3Array = arrays[Mesh.ARRAY_NORMAL]
	var uvs: PackedVector2Array = arrays[Mesh.ARRAY_TEX_UV]
	if vertices.is_empty() or vertices.size() != normals.size() or vertices.size() != uvs.size():
		_expect(false, label + " requires matching positions, normals and UVs")
		return
	for i in vertices.size():
		if not vertices[i].is_finite() or not uvs[i].is_finite() or not normals[i].is_normalized():
			_expect(false, label + " requires finite attributes and unit normals")
			return

	var indices: PackedInt32Array = arrays[Mesh.ARRAY_INDEX] if arrays[Mesh.ARRAY_INDEX] != null else PackedInt32Array()
	var count := vertices.size() if indices.is_empty() else indices.size()
	if count % 3 != 0:
		_expect(false, label + " has an incomplete triangle")
		return
	for i in range(0, count, 3):
		var a := i if indices.is_empty() else indices[i]
		var b := i + 1 if indices.is_empty() else indices[i + 1]
		var c := i + 2 if indices.is_empty() else indices[i + 2]
		# Godot uses clockwise front faces. Smooth edge normals may vary.
		if mini(a, mini(b, c)) < 0 or maxi(a, maxi(b, c)) >= vertices.size():
			_expect(false, label + " index outside the vertex array")
			return
		var cross := (vertices[c] - vertices[a]).cross(vertices[b] - vertices[a])
		var facing := cross.dot(normals[a] + normals[b] + normals[c])
		if not is_finite(facing) or facing <= 0.0:
			_expect(false, "%s triangle %d is degenerate or faces inward" % [label, i / 3])
			return


func _check_wall_remainders(generator: BuildingGenerator, profile: BuildingProfile) -> void:
	var facade := profile.style.facade
	facade.corner_post_enabled = false
	facade.entrance_flanking_window_count = 0
	facade.windows_per_wall = 1
	facade.facade_corner_margin = 0.0
	facade.window_bay_side_margin = 0.0
	facade.window = WindowStyle.new()
	facade.window.draw_mode = 0
	facade.window.has_shutter = false
	facade.window.preferred_width = profile.footprint_size.x
	facade.window.bottom_elevation = 0.0
	facade.window.min_wall_above = 0.0
	for remainder in [0.0, 0.00005, 0.0002]:
		facade.window.height = facade.wall_height - remainder
		var printing := Engine.is_printing_error_messages()
		if remainder < 0.0001:
			Engine.set_print_error_messages(false)
		var building := generator.generate_from_profile(profile)
		Engine.set_print_error_messages(printing)
		var report := generator.get_last_diagnostics()
		if remainder < 0.0001:
			_expect(building == null and not report.is_empty() and report[-1].code == "invalid_layout"
				and report[-1].component == "BackFacade/Wall" and report[-1].severity == "error",
				"fully consumed wall fails at layout with remainder %s" % remainder)
		else:
			_expect(building != null and building.has_node("BackFacade/Wall")
				and building.has_node("BackFacade/Window_01"), "usable lintel survives")
		if building != null:
			building.free()

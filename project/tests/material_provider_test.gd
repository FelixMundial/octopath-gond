extends RefCounted

const SAMPLE = preload("res://addons/octopath-gond/config/profile/house.tres")
const LEFT_BRACKET = "BackFacade/Window_01/LeftShutterHingeBrackets"

var _failures := 0


# A single texture can become readable between generation attempts.
class TestTexture extends Texture2D:
	var image: Image
	var reads := 0

	func _get_image() -> Image:
		reads += 1
		return image


func run() -> int:
	_check_shared_failures()
	_check_cache_lifetime()
	_check_artwork_recovery()
	return _failures


func _expect(condition: bool, message: String) -> void:
	if not condition:
		_failures += 1
		printerr("Material test failed: ", message)


func _profile() -> BuildingProfile:
	var profile := SAMPLE.duplicate() as BuildingProfile
	profile.style = SAMPLE.style.duplicate() as BuildingStyle
	profile.style.palette = BuildingPalette.new()
	return profile


func _finish(atlas: TextureAtlas, color: Color) -> SurfaceFinish:
	var finish := SurfaceFinish.new()
	finish.atlas_source = atlas
	finish.fallback_color = color
	return finish


func _image(color: Color) -> Image:
	var image := Image.create(8, 8, false, Image.FORMAT_RGBA8)
	image.fill(color)
	return image


func _material(root: Node3D, path: String) -> StandardMaterial3D:
	var node := root.get_node(path) as MeshInstance3D
	return node.mesh.surface_get_material(0) as StandardMaterial3D


func _check_shared_failures() -> void:
	var generator := BuildingGenerator.new()
	var profile := _profile()
	var palette := profile.style.palette
	var atlas := TextureAtlas.new()
	atlas.grid_size = Vector2i.ONE
	palette.foundation = _finish(atlas, Color.RED)
	palette.floor_finish = _finish(atlas, Color.BLUE)
	palette.roof_lining = _finish(atlas, Color.GREEN)
	for attempt in range(2):
		var building := generator.generate_from_profile(profile)
		_expect(building != null, "missing texture recovers")
		if building == null:
			return
		var report := generator.get_last_diagnostics()
		_expect(report.size() == 1 and report[0].property == "style.palette.foundation.atlas_source.texture"
			and report[0].get("related_properties") == PackedStringArray([
				"style.palette.floor_finish.atlas_source.texture", "style.palette.roof_lining.atlas_source.texture"]),
			"an assigned empty atlas reports each authored property once on attempt %d" % attempt)
		_expect(_material(building, "Foundation").albedo_color == Color.RED
			and _material(building, "Interior/Floor").albedo_color == Color.BLUE,
			"each finish uses its own fallback")
		building.free()

	var texture := TestTexture.new()
	atlas.texture = texture
	var other := TextureAtlas.new()
	other.texture = texture
	other.grid_size = Vector2i(0, 2)
	palette.roof_lining.atlas_source = other
	var unreadable := generator.generate_from_profile(profile)
	_expect(unreadable != null and texture.reads == 1, "one failed read per shared texture")
	if unreadable != null:
		unreadable.free()
	var warnings := generator.get_last_diagnostics()
	_expect(warnings.size() == 1 and warnings[0].code == "invalid_atlas"
		and warnings[0].get("related_properties", []).size() == 2,
		"an unreadable texture groups different grids, excluding inherited roof edge")

	texture.image = _image(Color.YELLOW)
	atlas.grid_size = Vector2i(3, 3)
	var bad_grids := generator.generate_from_profile(profile)
	if bad_grids != null:
		bad_grids.free()
	warnings = generator.get_last_diagnostics()
	_expect(warnings.size() == 2 and warnings[0].property == "style.palette.foundation.atlas_source.grid_size"
		and warnings[0].get("related_properties") == PackedStringArray(["style.palette.floor_finish.atlas_source.grid_size"])
		and warnings[1].property == "style.palette.roof_lining.atlas_source.grid_size",
		"different bad grids are independent, shared grids retain both paths")

	atlas.grid_size = Vector2i.ONE
	other.grid_size = Vector2i.ONE
	palette.foundation.cell = 2
	palette.floor_finish.cell = 7
	palette.roof_lining.region = Rect2i(7, 7, 2, 2)
	var bad_regions := generator.generate_from_profile(profile)
	if bad_regions != null:
		bad_regions.free()
	warnings = generator.get_last_diagnostics()
	_expect(warnings.size() == 3 and warnings[0].property == "style.palette.foundation.cell"
		and warnings[1].property == "style.palette.floor_finish.cell"
		and warnings[2].property == "style.palette.roof_lining.region" and warnings[2].code == "invalid_region",
		"independent cells and crops have distinct warnings")
	# Equal invalid selections remain independent on repeated attempts.
	palette.floor_finish.cell = palette.foundation.cell
	palette.roof_lining.region = Rect2i()
	for attempt in range(2):
		var fallback := generator.generate_from_profile(profile)
		warnings = generator.get_last_diagnostics()
		_expect(fallback != null and warnings.size() == 2
			and warnings[0].property == "style.palette.foundation.cell"
			and warnings[1].property == "style.palette.floor_finish.cell",
			"identical invalid cells are reported for both assignments on attempt %d" % attempt)
		for warning in warnings:
			_expect(warning.code == "invalid_region" and warning.severity == "warning"
				and not warning.recovery.is_empty(), "invalid cell identifies the cause and recovery")
		if fallback != null:
			_expect(_material(fallback, "Interior/Floor").albedo_texture == null, "invalid cell uses color")
			fallback.free()
	palette.foundation.cell = 0
	palette.floor_finish.cell = 0
	palette.roof_lining.region = Rect2i(7, 7, 1, 1)
	var fixed := generator.generate_from_profile(profile)
	_expect(fixed != null and generator.get_last_diagnostics().is_empty() and texture.reads == 2,
		"retry a failed image without clearing, then reuse the readable atlas")
	if fixed != null:
		_expect(_material(fixed, "Foundation").albedo_texture != null, "recovered texture replaces fallback")
		fixed.free()


func _check_cache_lifetime() -> void:
	var generator := BuildingGenerator.new()
	var profile := _profile()
	var palette := profile.style.palette
	var atlas := TextureAtlas.new()
	atlas.grid_size = Vector2i.ONE
	var texture := TestTexture.new()
	texture.image = _image(Color.RED)
	atlas.texture = texture
	palette.shutter_face = _finish(atlas, Color.GREEN)
	palette.foundation = _finish(atlas, Color.BLUE)
	palette.floor_finish = _finish(atlas, Color.BLUE)
	palette.floor_finish.region = Rect2i(0, 0, 8, 8)
	var first := generator.generate_from_profile(profile)
	var second := generator.generate_from_profile(profile)
	var bracket := _material(first, LEFT_BRACKET)
	var foundation := _material(first, "Foundation")
	_expect(bracket == _material(first, "FrontFacade/Window_01/LeftShutterHingeBrackets")
		and bracket == _material(second, LEFT_BRACKET) and bracket.albedo_color == Color.RED,
		"bracket materials are reused across openings and generations")
	_expect(foundation == _material(second, "Foundation") and foundation.albedo_texture.get_width() == 64
		and _material(first, "Interior/Floor").albedo_texture.get_width() == 8,
		"whole cells and exact-size crops use different resize policies")
	texture.image = _image(Color.BLUE)
	generator.clear_material_cache()
	var refreshed := generator.generate_from_profile(profile)
	_expect(_material(refreshed, "Foundation") != foundation and _material(refreshed, LEFT_BRACKET) != bracket
		and _material(refreshed, LEFT_BRACKET).albedo_color == Color.BLUE and bracket.albedo_color == Color.RED,
		"clearing replaces extracted textures and derived materials without changing old buildings")
	palette.shutter_face.cell = 1
	var fallback := generator.generate_from_profile(profile)
	_expect(_material(fallback, LEFT_BRACKET).albedo_color == Color.GREEN
		and generator.get_last_diagnostics().size() == 1, "inherited shutters share one authored fallback warning")
	for building in [first, second, refreshed, fallback]:
		building.free()


func _check_artwork_recovery() -> void:
	var generator := BuildingGenerator.new()
	var profile := _profile()
	var palette := profile.style.palette
	var texture := TestTexture.new()
	texture.image = _image(Color.WHITE)
	var atlas := TextureAtlas.new()
	atlas.grid_size = Vector2i.ONE
	atlas.texture = texture
	palette.bottom_wall = _finish(atlas, Color.GRAY)
	palette.roof_eave_strip = _finish(atlas, Color.GRAY)
	for valid in [true, false, true]:
		atlas.grid_size = Vector2i.ONE if valid else Vector2i.ZERO
		var building := generator.generate_from_profile(profile)
		_expect(building != null, "artwork fallback preserves the building")
		if building == null:
			return
		var wall := building.get_node("FrontFacade/Wall") as MeshInstance3D
		var roof := building.get_node("Roof/Shell") as MeshInstance3D
		_expect(wall.mesh.get_surface_count() == (2 if valid else 1),
			"bottom artwork is used only while its texture is valid")
		_expect(roof.mesh.get_surface_count() == (4 if valid else 3),
			"eave strip is used only while its texture is valid")
		if valid:
			_expect(wall.mesh.surface_get_material(1).albedo_texture == roof.mesh.surface_get_material(2).albedo_texture,
				"two roles reuse the same extracted region")
		building.free()
	_expect(texture.reads == 1, "a layout change reuses the shared image")
	profile.style.palette = null
	var plain := generator.generate_from_profile(profile)
	_expect(generator.get_last_diagnostics().is_empty(), "default finishes are intentionally untextured")
	if plain != null:
		plain.free()
	profile.style.palette = palette
	var restored := generator.generate_from_profile(profile)
	_expect(texture.reads == 2, "an atlas dropped from the palette is released")
	if restored != null:
		restored.free()

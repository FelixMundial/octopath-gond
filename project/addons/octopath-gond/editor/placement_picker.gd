@tool
extends RefCounted

const MAX_PICK_DISTANCE := 1000.0


## Returns a snapped ground point, or null for a missed or out-of-range ray.
static func pick_ground(
	camera: Camera3D,
	mouse_position: Vector2,
	grid_step: float
) -> Variant:
	var origin := camera.project_ray_origin(mouse_position)
	var direction := camera.project_ray_normal(mouse_position)

	var plane := Plane(Vector3.UP, 0.0)
	var hit: Variant = plane.intersects_ray(origin, direction)

	if not hit is Vector3:
		return null

	var point: Vector3 = hit

	if not point.is_finite():
		return null

	# Avoid extremely distant intersections near the horizon.
	if origin.distance_to(point) > MAX_PICK_DISTANCE:
		return null

	if grid_step > 0.0:
		point.x = snappedf(point.x, grid_step)
		point.z = snappedf(point.z, grid_step)

	return point

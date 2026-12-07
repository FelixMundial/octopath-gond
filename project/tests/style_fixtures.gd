extends RefCounted


## Isolate component edits while retaining shared external finishes.
static func copy_building_style(source: BuildingStyle) -> BuildingStyle:
	var copy := source.duplicate() as BuildingStyle
	copy.foundation = source.foundation.duplicate() as FoundationStyle if source.foundation != null else FoundationStyle.new()
	copy.floor = source.floor.duplicate() as FloorStyle if source.floor != null else FloorStyle.new()
	copy.facade = source.facade.duplicate() as FacadeStyle if source.facade != null else FacadeStyle.new()
	copy.roof = source.roof.duplicate() as RoofStyle if source.roof != null else RoofStyle.new()
	return copy

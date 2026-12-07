# Octopath Gond

Octopath Gond is a Godot addon for generating procedural 3D buildings. A C++ GDExtension constructs the geometry, while an editor dock provides controls for configuring and previewing buildings. The current generator produces a single-storey building with a foundation, floor, façades, openings, and a pitched roof.

The addon is under development and has not yet been released.

## Requirements

- Godot 4.7 or later.
- To build the extension: Git, SCons, Python, and a C++23-capable toolchain for the target platform.

## Build and open the project

From the repository root, initialize the `godot-cpp` submodule and build the native extension:

```sh
git submodule update --init --recursive
scons
```

The build installs the extension library under `project/bin/` for the selected platform. Godot loads it through [octopath_gond.gdextension](./project/bin/octopath_gond.gdextension). Import and open the [project](./project/) directory in Godot after building.

## Preview a building

1. Enable **octopath-gond** under **Project → Project Settings → Plugins** if it is not already enabled.
2. Open **Octopath Gond** in the editor's bottom panel.
3. Choose a style and footprint, then click **Generate**. The dock displays warnings or errors from generation.
4. Use the camera controls and visibility options to inspect the result. The dock displays the selected style’s roof pitch.

Western House 01 is the default style. The dock edits a local copy of the bundled recipe and displays the generated building in its preview. A [BuildingProfile](./project/addons/octopath-gond/config/profile/house.tres) stores the footprint and a reference to a shared [BuildingStyle](./project/addons/octopath-gond/config/styles/). The style combines reusable roof, foundation, floor, and façade resources with a material palette. Set wall height in **Facade** and pitch in **Roof**.

When a roof, foundation, floor, or façade resource is unset, generation uses that resource type’s defaults. Open **Facade** or **Roof** on the building style to edit its settings or assign a reusable resource.

When opening overrides are unset, generation uses a **0.90 × 2.00-unit door** at floor level and a **0.80 × 1.00-unit window** starting 0.90 units above the floor. The **Openings** group in **Facade** contains the layout, door, and window settings. Omit either opening assignment to use its defaults. For custom openings, create a **DoorStyle** under **Door** or a **WindowStyle** under **Window**. Doors have threshold settings. Windows have sill, lattice, and shutter settings. In GDScript, construct `DoorStyle.new()` or `WindowStyle.new()`.

### Active settings and fit

Generation checks the requested door before testing its fit. A fitted entrance allows 0–128 windows on each side. If the door cannot fit, the façade uses the regular layout of 0–256 windows and ignores the flanking count and door clearance. A zero count skips the window style and bay margins for that layout. An invalid active setting stops generation even if the opening would have been too large.

Painted openings always have a panel. Framed openings without a panel ignore the stored inset. Shutter angles must be finite when shutters are requested. Generation limits their swing to 0–180° and leaves the authored angle unchanged.

### Corner posts

The **Corner Posts** group in `FacadeStyle` controls the four shafts and their optional bases. A shaft can be rectangular (width and depth) or cylindrical (diameter). Automatic projection aligns a rectangular shaft with both exterior wall faces and projects a cylindrical shaft by its radius. Set the projection in metres to override that placement, with zero aligning the shaft’s outermost points with the wall faces.

Only the selected shape’s dimensions are checked. Opposite shafts and bases must leave a gap on both axes. A separate base sits on the foundation, shares the shaft’s center, and has its own shape, footprint, and height. Assign reusable `SurfaceFinish` resources to **Corner Post** and **Corner Post Base** in the palette. Western House 01 enables flush 0.20 × 0.20 m shafts with the shared wood finish and leaves bases disabled.

### Roof finishes

**Roof Eave Strip** is an optional textured finish for the upward-facing strip along each eave. Its artwork repeats along the eave and runs once down the slope, with its last row at the outer edge. Western House 01 uses the full painted area of cell 4 for the strip and its darkest rows for **Roof Lining**.

**Roof Edge** in `BuildingPalette` assigns a finish to the eave and rake perimeter. An unset Roof Edge uses the palette’s **Roof Lining** finish. Western House 01 uses this fallback.

**Rounded** in the roof’s **Edges** group uses six segments across the eave and rake profile with smooth shading between them. Western House 01 enables it. The arc is symmetric across the shell thickness in roof-local coordinates. **Automatic Radius** selects the largest radius that fits. Turn it off to set **Radius** in metres. Both modes limit the effective radius to half the thickness measured perpendicular to the roof and to the available eave and rake overhangs. A manual value of zero gives a flat edge, as does insufficient overhang.

## Generate from GDScript

In a `Node` method, pass a `BuildingProfile` to `BuildingGenerator.generate_from_profile()`:

```gdscript
var generator := BuildingGenerator.new()
var profile := load("res://addons/octopath-gond/config/profile/house.tres") as BuildingProfile
var building := generator.generate_from_profile(profile)

for diagnostic in generator.get_last_diagnostics():
    print("%s: %s" % [diagnostic["severity"], diagnostic["message"]])

if building != null:
    add_child(building)
```

Generation returns `null` on failure. On success it returns an unparented `Node3D`. Add it to a scene or free it when it is no longer needed.

### Generation diagnostics

`get_last_diagnostics()` returns a deep copy of the latest attempt’s warnings in occurrence order, followed by any fatal error. A clean attempt replaces the previous report with an empty array. Each dictionary contains six required strings.

| Field | Meaning |
| --- | --- |
| `severity` | `warning` for a recovered issue or `error` for a failed generation |
| `code` | The cause, independent of display wording |
| `component` | Generated or proposed node path relative to the building, such as `FrontFacade/Window_01` |
| `property` | Authored input path, such as `style.facade.window.height` |
| `message` | Complete display text, including any failed retry and the recovery |
| `recovery` | The action taken, such as retaining a solid wall |

`component`, `property` and `recovery` are empty when inapplicable. Use `code` and the paths for programmatic checks. Display `message` once.

For a shared atlas or grid failure, `property` is the first affected palette path. When other authored assignments share the problem, `related_properties` lists their paths as a `PackedStringArray`. The display message names all affected assignments. Inherited finishes add no duplicate warnings. An invalid cell or crop is reported separately for each authored finish.

The [native diagnostics](./src/diagnostics/diagnostic.h) distinguish `invalid_field`, `invalid_layout`, `opening_does_not_fit`, `frame_does_not_fit`, `shutter_does_not_fit`, `invalid_geometry`, `invalid_atlas`, `invalid_region`, `texture_extraction_failed` and `attachment_failed`. A failed painted retry retains the original code and includes both causes in one warning.

## Authoring surfaces, components, and finishes

A surface role identifies where a finish is applied, such as **Exterior Wall**, **Floor Finish**, or **Shutter Face**. A finish describes the appearance assigned there. Change the palette to change how an existing surface looks. Change the builder when a component needs new geometry, different UVs, or an independently assignable surface.

### Atlas format

- **Grid.** Use equally sized **square cells**. Set the column and row counts on the shared `TextureAtlas`. The image dimensions must divide evenly into the declared grid, and Godot must expose readable, uncompressed image data. Cells are numbered from zero, left to right and top to bottom. The Western House atlas uses a 4 × 4 grid and the Basic Materials atlas uses a 2 × 2 grid, both with 64 × 64 px cells.
- **Artwork and regions.** Use seamless swatches for repeated finishes and fitted artwork for normalized panels. A `SurfaceFinish` can use the whole cell or select a pixel rectangle inside it via **Region**, measured from the cell's top-left corner. Whole cells are extracted at 64 × 64 px. Explicit regions retain their native dimensions and may be rectangular. Keep the selected region within one cell.
- **Bottom Wall.** Use either a whole square cell with transparent padding or an explicit **64 × X px** crop within a 64 × 64 cell. Both forms can contain stone alone or include plaster above it. Leave unused rows fully transparent when using padding. Keep the visible artwork full width and make its left and right edges tile together. Enable **Repeat** on the finish.
- **Bottom Wall scale.** The tile repeats every **1 world unit horizontally**. The builder aligns the bottom of the visible artwork with the wall base and derives the course height as **visible rows ÷ resolved texture width** in world units. The visible span runs from the first row containing a non-transparent pixel through the last such row. A 64 × 32 opaque crop and a 64 × 64 cell with 32 visible rows both produce a 0.5-unit course with square texels. The regular exterior wall finish starts above the course.

### Create or update a finish

1. Pack the artwork using the atlas format above. Assign the image and grid to a shared `TextureAtlas`. If an atlas is full, add another atlas. Each finish selects its own source.
2. Open a `BuildingStyle` in the Inspector and assign or expand its **Palette**. Choose a role and create or edit its `SurfaceFinish`. Set the atlas source, cell, fallback color, repeat, filtering, and roughness. An optional cell-relative region selects part of a tile at its native size. Leave the atlas source empty to use a solid fallback color. An unassigned role uses its default untextured finish.
3. Save the finish as a separate `.tres` to reuse it across styles. Share the finish Resource when assignments should change together. Use separate finishes when their settings should differ, even if both use the same atlas cell.
4. Click **Generate** to preview the edit. If the image of an existing atlas is replaced in place, clear the extraction cache with `BuildingGenerator.clear_material_cache()` before regenerating from a script, or reopen the project to refresh the Dock's generator.

For example, put a red-brick swatch in a free cell and assign it to **Exterior Wall**. Paint the brick and mortar into one swatch if both should share the same surface. Stone, ceramic, wax, cement, and mortar can all be added as finish Resources. A glazed ceramic floor can use lower roughness and matte cement can use higher roughness. Effects such as translucency or normal maps require support in `SurfaceFinish` and material resolution.

The [atlas cache](./src/materials/atlas_cache.cpp) reads each texture once and shares successful extractions by pixel bounds and resize policy. An assigned atlas with a missing or unreadable texture produces a warning. A failed read or extraction uses each affected finish’s fallback color for that generation. The next generation retries the operation. Unused atlases are released after resolving the palette.

The [material provider](./src/materials/material_provider.cpp) reuses unchanged materials, including shutter bracket finishes. It measures the bottom wall’s visible rows and the eave strip’s aspect ratio. Builders use these measurements to place geometry and map UVs. Editing a finish or clearing the cache leaves previously generated buildings unchanged.

### Add or update a building component

| Change | Development workflow |
|---|---|
| Add geometry that uses an existing finish | Have the builder request an existing [surface role](./src/materials/surface_role.h). For example, a new exterior wall section can use `ExteriorWall`. Styles supply the finish through their palettes. |
| Add a surface that styles should assign independently | Add a role, expose its assignment in [BuildingPalette](./src/generators/building/resources/building_palette.cpp), and have the builder request it for that surface. For example, a future gable-window role could fall back to the regular window finish when left unassigned. |
| Give part of an existing component its own finish | Emit the part as a separate material surface, then assign its role. An opening's frame, sill or threshold, lattice bars, and board currently share one parts surface. Separate mortar geometry would also need its own surface if authors should assign its finish independently. |
| Change how artwork maps onto a face | Update the builder's UV projection. For example, switching a panel from fitted artwork to world-scale tiling changes its UVs. |

After a builder change, regenerate the affected components and check the surface assignments and UVs in Western House 01. The [generation regression](./project/tests/refactor_generation.gd) also checks material reuse, assignment changes on shared atlases, and retained materials on previously generated buildings.

The [wall planner](./src/generators/building/envelope/wall_planner.cpp) turns accepted openings into solid wall sections. Cutouts can touch, but they must leave usable wall area. The wall builder applies corner masks and keeps UVs continuous across finish splits. The [cylinder builder](./src/geometry/cylinder_builder.cpp) uses the same faceted footprint for round posts and their intersections with walls and rails.

The [rounded edge builder](./src/geometry/rounded_edge_builder.cpp) resolves cross-sections for intersecting or parallel faces and can emit a fillet between two placements. The [roof resolver](./src/generators/building/envelope/roof_resolver.cpp) fits the radius to both overhangs and places the section around the roof. The [roof builder](./src/generators/building/envelope/roof_builder.cpp) shares the resulting perimeter points between slopes, lining and edge strips.

The [mesh builder](./src/geometry/mesh_builder.cpp) checks projected UVs before face emission. Before adding each surface to the mesh, it verifies the material, rebased positions, UVs, unit normals and triangle winding. Callers discard partial output on failure.

## Configuring an IDE

Most IDEs can use `compile_commands.json` to configure C++ indexing. Generate it from the repository root:

```shell
# Generate compile_commands.json while compiling
scons compiledb=yes

# Generate compile_commands.json without compiling
scons compiledb=yes compile_commands.json
```

For a CMake IDE profile, configure the profile and build its `generate_bindings` target before indexing. For example, with CLion's `cmake-build-debug` directory:

```shell
cmake --build cmake-build-debug --target generate_bindings
```

Run this again if generated headers are missing after changing the Godot API version or resetting the build directory.

## Project layout

- [src/](./src/) contains the C++ GDExtension, building generators, geometry, materials, and validation code.
- [project/addons/octopath-gond/](./project/addons/octopath-gond/) contains the editor plugin, dock, and bundled recipes and styles.
- [doc_classes/](./doc_classes/) contains Godot class reference documentation.
- [project/tests/](./project/tests/) contains generation regression checks.

### Native generation

[BuildingGenerator](./src/generators/building/building_generator.cpp) resolves the profile and materials, requests a building, and publishes diagnostics. [Building assembly](./src/generators/building/building_assembly.cpp) owns the candidate root until the slabs, façades, corner posts, and roof are in place. A fatal error frees the entire candidate.

- The [façade resolver](./src/generators/building/envelope/facade_resolver.cpp) places the four walls and converts post clearance to local coordinates. The [opening planner](./src/generators/building/envelope/opening_planner.cpp) fits doors and windows inside those bounds.
- [Opening recovery](./src/generators/building/envelope/opening_recovery.cpp) assigns candidate numbers and tries eligible painted fallbacks. The [façade builder](./src/generators/building/envelope/facade_builder.cpp) cuts the wall and clips timber rails only for accepted openings.
- Mesh builders return geometry. [Façade assembly](./src/generators/building/envelope/facade_assembly.cpp) places the nodes and handles shutters as a pair. A failed pair leaves its opening intact.

### Editor responsibilities

The [plugin](./project/addons/octopath-gond/plugin.gd) links the dock to the edited scene and forwards 3D input. Scripts under [editor/](./project/addons/octopath-gond/editor/) divide the work as follows.

- `configuration_panel.gd` scales the configuration controls and keeps their columns aligned when sections collapse. `view_mode_button.gd` presents the projection toggle.
- `profile_controls.gd` edits a local recipe and observes its shared style. Replacing the recipe, changing dimensions or receiving a style change cancels active placement. `generator_dock.gd` generates on request and replaces the diagnostics after each attempt. A failed generation leaves the last successful preview in place.
- `preview_panel.gd` owns the displayed model. Its visibility controls use the generated `Roof` and `FrontFacade` children. `preview_input.gd` translates gestures for `preview_camera.gd`, which frames the model using bounds in the camera parent’s coordinates.
- `placement_session.gd` takes ownership of a detached candidate only after a successful start. The preview uses a separate copy. `placement_ghost.gd` creates the unsaved visual duplicate and `placement_picker.gd` projects the pointer onto the ground grid. Cancellation frees both the candidate and the ghost.
- On confirmation, `scene_placement.gd` converts the world transform into scene-local coordinates and registers insertion and recursive scene ownership with editor undo history. A rejected commit leaves disposal to the caller.

## Retired atlas and styles

The former fixed 4×4 extractor used row-major indices 0–15, extracted one square cell, and resized to 64×64 using nearest-neighbor sampling before generating mipmaps. The grid-aware extractor now handles every atlas. Jiangnan and Forest have been retired from the project and regression suite. To migrate a style saved with the old resource types, change `AtlasFinish` to `SurfaceFinish` and replace its direct texture assignment with `atlas_source` referencing a `TextureAtlas` with a 4×4 grid.

## Validation

After building the extension, run the generation regression from the repository root:

```sh
godot --headless --path project --script res://tests/refactor_generation.gd
```

The runner checks generation and recovery, [mesh geometry and wall boundaries](./project/tests/geometry_test.gd), [materials and cache lifetime](./project/tests/material_provider_test.gd), and [dock and preview behavior](./project/tests/editor/dock_test.gd). [Style fixtures](./project/tests/style_fixtures.gd) copy mutable components while retaining shared external finishes. Append `-- --western-house` to run only the Western House 01 smoke test.

The [automatic CI workflow](./.github/workflows/ci.yml) is disabled. The [platform build workflow](./.github/workflows/make_build.yml) can be run manually.

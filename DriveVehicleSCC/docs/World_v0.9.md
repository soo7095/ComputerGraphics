# DriveVehicleSCC v0.9 — High-Fidelity VTK World and Shared Graphics Pipeline

## 1. Scope

v0.9 upgrades the **rendered world**, not the 1D longitudinal vehicle dynamics. It is not an Unreal scene, a real video reconstruction, a Tesla Reality View clone, or a curved-road vehicle dynamics implementation.

The old flat plane, boxes and primitive trees were replaced in the default driving scene with the following:

- 300 m user-configured **straight, single-lane** road from the existing `road.length` and `road.width` physics config.
- Textured asphalt road and shoulders, edge markings and small roadside reflectors.
- Procedural triangular terrain mesh with grass Base Color + OpenGL Normal + packed ORM roughness; **visual relief** is kept away from the physical roadway.
- A pair of continuous concrete barrier meshes with a **user-supplied concrete texture**. The supplied `.blend` mesh itself is not imported; Blender isn't part of the VTK runtime.
- Optional **LOD1 tree geometry extracted from the user's real GLB**. One LOD1 tree variant (A) is preprocessed offline into four VTP submeshes, reducing the original ~827k triangles to approximately 46k, while preserving UVs and foliage alpha. Trees share the same mappers and textures per instance.
- Optional 1K HDR panoramic **Image Based Lighting** and separately configurable LDR tone-mapped skybox. The default sky is a gradient because an equirectangular ground photograph can look unnatural with an independent procedural terrain at the horizon; both HDRI options can be enabled in World Settings.
- The existing vehicle OBJ and dynamics/controller logic are unchanged. Driving view uses the same current vehicle states as before.

## 2. Program architecture

```text
config/default.cfg ---> Simulation / vehicle physics (unchanged)
                     |   ego position, lead position, wheel states
                     v
                Scene.cpp ------ World.cpp
                     |            |-- asphalt/shoulder VTK mesh + PBR maps
                     |            |-- procedural terrain VTK triangle mesh
                     |            |-- concrete barrier geometry + PBR maps
                     |            |-- instanced lightweight pine VTP parts
                     |            +-- optional HDRI + skybox
                     v
                VTK renderers: Chase/Driver/Bird/Side/Inset

Graphics Lab Experiment B ----[Apply B material/lights to Driving View]----> Scene.cpp
                         Qt-managed graphics settings / never physics

View > World Settings ----> QSettings and .sccworld ----> World::add()
```

`Scene::rebuild()` removes old scene actors and rebuilds the world using the active `WorldSettings` and `GraphicsOptions` values. `Scene::update()` continues to reposition ego/lead actors from simulation `Sample`; the world itself is static during a run. The existing camera interaction, picking, data logs and test analysis remain.

## 3. GUI usage

1. Extract v0.9 ZIP to a **new** directory. Open it in VS Code with the existing MSVC2022, Qt6.12 and VTK9.7 installation.
2. Run **CMake: Delete Cache and Reconfigure** (new World.cpp, WorldEditor.cpp; VTK modules `IOImage` and `IOXML`). Build `DriveVehicleSCC`.
3. Click **Start** and inspect the new straight-road environment.
4. Use **View → World Settings | terrain, trees, HDRI** to change terrain, tree count/offset, barrier visibility, lighting multiplier and optional HDRI settings. Press **Apply** to rebuild only the visual scene.
5. Use **Open/Save .sccworld** to manage world presentation independently from the vehicle physics `.cfg`/`.sccscenario`.
6. Open **Graphics Lab**. In Experiment B choose surface, Phong/PBR, roughness, metallic, opacity, edge visibility, FXAA and light intensity/azimuth, and press **Apply B material / lights to Driving View**. Return to the driving window to see the change. The UV checker and demo sphere are not transferred.
7. Use **View → Graphics Settings** for existing car OBJ selection, roadside environment, forces, SCC overlay and shadows. `View → Graphics Lab` continues to perform independent A/B comparisons.
8. The status bar shows **VTK render N ms**: this measures CPU time spent in the last `Render()` call, not fully GPU-timed FPS.

The new world is ON by default. If the assets are absent, most world geometry still appears with flat colors; the pine VTP cannot appear. Uncheck **Enable high-fidelity road world** to use the original v0.8 primitive road/environment.

## 4. Known physical and rendering limits

- `road.grade_percent`, `road.mu` and current SCC remain controlled only by the **physics config**. Editing visual terrain has no effect on the force model. The road remains straight and flat: no road curvature, steering, yaw, suspension, collision or environment sensor simulation is added by v0.9.
- The `.sccworld` file saves **rendering/world** parameters. It is not yet included in old `.scccase` or `.sccrun` archives, and it does not embed external assets.
- The user-supplied original tree has many LODs. Only **one** LOD1 geometry was converted to VTP for this release, so tree shape variety is limited. Long-range billboards, more LOD levels and real glTF instance import are future work.
- User-supplied `.blend` barrier is **not parsed as geometry**. v0.9 generates a simpler VTK Jersey-like shape and applies the provided concrete texture.
- Normal/roughness PBR shader effect depends on the installed VTK OpenGL2 driver and GPU. Use FXAA, HDRI/IBL and dynamic shadows carefully if FPS falls.
- World geometric realism is improved, but the built-in SUV is still a deliberately small, low-poly OBJ. This is an engineering visualization, not a photorealistic Tesla rendering.
- Windows **Qt6 C++ GUI compilation and UI interaction were not run in this container**. Python VTK 9.6.2 offscreen rendering of the actual bundled assets is separately verified; check Windows/MSVC/VTK9.7 upon installation.

## 5. Validation and files

| Test | Result |
|---|---|
| All six existing C++ headless core/controller/archive/review tests | PASS |
| 30-second batch CSV compared with v0.8 | byte-identical |
| Bundled PBR maps and pine `.vtp` data read with Python VTK | PASS |
| UV-preserving pine conversion | four meshes, 81,272 triangles |
| User-provided HDRI converted into 1K HDR and loaded via `vtkHDRReader` | PASS |
| Python VTK offscreen render with terrain, pine tree, textures, barriers, OBJ vehicles | PASS (`results/v0.9_world_offscreen.png`) |
| Qt6/MSVC2022 GUI run against VTK9.7 | NOT TESTED |

### New/changed source

- `src/World.h`, `src/World.cpp`: VTK road, terrain, repeated assets, PBR and environment lighting.
- `src/WorldEditor.h`, `src/WorldEditor.cpp`: isolated World Settings window and `.sccworld` open/save.
- `src/Scene.h`, `src/Scene.cpp`: uses shared world; applies Graphics Lab properties; exposes VTK render time.
- `src/GraphicsLab.h`, `src/GraphicsLab.cpp`: **Apply B to Driving View** callback.
- `src/MainWindow.h`, `src/MainWindow.cpp`: World menu, Graphics Lab apply callback and render time label.
- `config/Highway_Day.sccworld`: sample visual preset.
- `assets/world/`: derived user assets, not the original large files. See `ASSET_SOURCES.md`.
- `tests/vtk_world_smoke.py`: headless renderer verification.

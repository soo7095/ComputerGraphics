# DriveVehicleSCC v0.8 — Graphics Lab

## 1. Development objective

This version adds a **dedicated graphics experiment environment** to the Qt6/VTK driving simulator. The vehicle dynamics, SCC graph engine, Run Manager and 3D analysis window remain unchanged. The new Graphics Lab is an independent, modal Qt dialog; graphics settings in this dialog are **presentation-only**, and never alter the vehicle simulation.

The lab is designed for computer graphics demonstrations using actual VTK primitives and the project's OBJ files, not a mock screenshot.

## 2. Launch and interface

- Open `View → Graphics Lab | A/B rendering comparison...` or click `Graphics Lab` on the main simulation toolbar.
- Left half: **A | Reference**, right half: **B | Experiment**.
- `Comparison preset` configures both halves to highlight one technique at a time.
- `Experiment B settings` changes B immediately while A is retained as the reference.
- `Use B settings as new A reference` captures the current B settings into A for subsequent exploration.
- `Reset cameras` uses the same default viewpoint for both, while `Copy A camera to B` aligns the camera after interactive orbit/pan/zoom. **Drag controls are independent in each viewport**, so the camera does not silently overwrite the other view.
- `Save A/B preset JSON` and `Load A/B preset JSON` store graphics settings in a versioned human-readable file. Camera position is not persisted.
- `Export PNG` captures the full VTK A/B viewport. The separate controls are not included in the PNG output.

## 3. Eight built-in graphics comparisons

| Preset | View A | View B | Demonstrates |
|---|---|---|---|
| Wireframe vs Surface | Wireframe | Shaded surface | Polygon representation, mesh density |
| Flat vs Smooth shading | Flat | Smooth (Phong interpolation) | Per-face vs interpolated surface lighting |
| Phong vs PBR material | Phong | PBR metallic/roughness | Material/shading model and highlights |
| UV texture OFF / ON | Texture off | Checkerboard texture on | Texture coordinates, sampling and tiling |
| Perspective vs Orthographic | Perspective | Parallel projection | Depth perspective vs scale-preserving projection |
| Dim vs Bright lighting | Key 0.35 | Key 1.7 with different azimuth | Light strength and position |
| FXAA OFF / ON | FXAA off | FXAA on | Screen-space anti-aliasing of thin edges |
| Hidden edges vs edges | No visible edges | Wireframe edge overlay | Face boundaries superimposed on surface |

Additional `Experiment B` controls: Surface/Wireframe/Points, flat/smooth, Phong/PBR, checkerboard on/off, edge overlay, FXAA, orthographic camera, light intensity and azimuth, roughness, metallic, perspective FOV, object opacity (transparency).

### UV limitations (important)

The bundled `assets/suv_body.obj` and `assets/suv_cabin.obj` contain **no `vt` texture coordinates**. VTK therefore cannot map the test texture directly onto those original vehicle OBJ surfaces. With the SUV selection, the checkerboard appears on the *ground* only. Choose **UV sphere** to demonstrate UV mapping of the visible object. `vtkTexturedSphereSource` supplies texture coordinates and the ground's `vtkPlaneSource` coordinates are tiled programmatically.

In PBR mode the checkerboard is assigned using `vtkProperty::SetBaseColorTexture` with an sRGB `vtkTexture`. Phong/Flat uses `vtkActor::SetTexture`. This is deliberate: setting the actor texture alone does not demonstrate the correct PBR albedo mapping on recent VTK versions.

### PBR limitations

VTK PBR shading here uses **direct scene lights without an image-based lighting (IBL) environment**. Material appearance is therefore not equivalent to a full production renderer. Roughness and metallic values have a visible effect primarily under suitable lighting. This version does not implement normal maps, tone mapping controls, or environment cubemaps.

## 4. Graphics data pipeline

```
SUV OBJ (mesh data) ------- vtkOBJReader ---- vtkTransformFilter
                                                |  (body scaling)
                                                v
                                         vtkPolyDataNormals
                                                |
UV sphere ----------- vtkTexturedSphereSource ---+-- vtkPolyDataMapper
                                                |
Ground plane ------------- vtkPlaneSource -------+-- vtkActor/vtkProperty
                                                    |
                                              A / B vtkRenderer
                                                    |
                                       vtkGenericOpenGLRenderWindow
                                                    |
                                       QVTKOpenGLNativeWidget
```

**Graphic transformations** are applied to actors or source meshes; they are not applied to vehicle dynamic states. The `vtkRenderer` viewports use normalized rectangles `[0,0,0.5,1]` and `[0.5,0,1,1]`.

**Lighting/shading:** the two renderers own independent `vtkLight` instances. `vtkProperty` controls interpolation and material. PBR base color texture requires sRGB input. `vtkCamera` supports perspective and parallel projection and editable view angle. `vtkRenderer::SetUseFXAA()` enables screen-space anti-aliasing.

**Graphics inspection:** selected object, total OBJ vertices / polygon faces (before wheel primitives), current A/B rendering modes and UV availability are displayed below the preview.

## 5. Build and run on Windows

1. Extract the full `drive-vehicle-scc_v0.8.zip` into a new version folder (do not overwrite v0.7).
2. Open the extracted `drive-vehicle-scc` in VS Code with the existing MSVC 2022, Qt 6.12 and VTK 9.7 installation.
3. Run `CMake: Delete Cache and Reconfigure` (new `src/GraphicsLab.cpp` was added to `DriveVehicleSCC`).
4. Build target `DriveVehicleSCC`, then start the GUI.
5. In `View` open the Graphics Lab. Select `UV sphere`, `UV texture OFF/ON`, and `Apply comparison preset` to inspect a textured object. You can also export the viewport to PNG.

There are no new external library dependencies. Required VTK components are already listed for v0.7 in `CMakeLists.txt`, in particular `RenderingOpenGL2`, `FiltersSources`, `FiltersGeneral`, `IOGeometry` and `GUISupportQt`.

## 6. Verification and boundaries

- `ctest`: six **existing headless C++ tests** pass. This checks backward compatibility with simulation / controller / archive, but does **not** exercise Qt UI.
- `tests/vtk_graphics_lab_smoke.py`: uses installed Python VTK 9.6.2 to check the OBJ read, UV availability, checker image, two viewport render, wireframe, flat shading, PBR and PNG capture; a genuine VTK image is stored in `results/v0.8_graphics_lab_offscreen.png`.
- **Not verified in this environment**: compiling and running the complete Qt6 C++ dialog in Windows/MSVC against VTK 9.7, drag interaction on the actual window, GPU-dependent FXAA/transparency, and GUI screenshots.

## 7. Why this suits a Computer Graphics course

Suggested demonstration order: inspect OBJ mesh topology and polygon representation → discuss face/vertex normals and flat vs smooth shading → vary Phong/PBR material under fixed illumination → compare procedural UV texturing on an actual UV sphere → change perspective/parallel projection and FOV → test FXAA and opacity → export the same scene for a side-by-side report.

The resulting presentation showcases **modeling, geometry, shading, materials, texture sampling, camera projection, GPU rendering and interaction** while keeping the original control / vehicle-model context intact.

## 8. Files changed

- `src/GraphicsLab.h`, `src/GraphicsLab.cpp`: new standalone Qt/VTK lab.
- `src/MainWindow.cpp`: toolbar and View-menu entry.
- `CMakeLists.txt`: new source file and build-time asset path fallback.
- `tests/vtk_graphics_lab_smoke.py`: rendering smoke test.
- `results/v0.8_graphics_lab_offscreen.png`: real VTK offscreen evidence; not a screenshot of the Qt GUI.
- `README.md`, `docs/Graphics_Lab_v0.8.md`, `docs/Manual_and_Programmer_Guide.md`: updated instructions.

Additional offscreen evidence: `tests/vtk_graphics_lab_suv_smoke.py` renders the original SUV OBJ as surface and wireframe in two viewports. The result is saved in `results/v0.8_suv_comparison.png` and is also not a Qt GUI screenshot.

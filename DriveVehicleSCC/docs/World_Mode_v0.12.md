# DriveVehicleSCC v0.12 — City World Mode

## 1. Status and build

This source release extends the uploaded v0.11 source, retaining C++17, Qt6 and VTK. It contains the actual converted assets; no Unity, Unreal or runtime FBX/glTF importer is needed. Windows Qt6 + VTK C++ GUI build has NOT been executed in the delivery environment (missing Qt6Config.cmake; no C++ VTK SDK found). The C++17 headless build and Python VTK 9.6.2 offscreen preview were executed. Do not interpret the preview as a screenshot of the Qt GUI.

### Windows (existing v0.11 development environment)

1. Extract ZIP into a new directory; do not overwrite v0.11. Open the folder containing `CMakeLists.txt` in Visual Studio 2022 (or VS Code CMake Tools). Use an x64 developer terminal.
2. Inspect `CMakePresets.json`: the original paths `D:/dev/Qt/6.12.0/msvc2022_64` and `D:/dev/VTK/vtk-install` are retained. Change them and the PATH entries only if your installed locations differ. Use the same Qt6/MSVC/VTK Qt-support combination as v0.11. Ninja is required for the presets.
3. Configure and build, then run from project root:

```powershell
cmake --preset x64-release
cmake --build --preset build-release
ctest --test-dir out/build/x64-release -C Release --output-on-failure
$env:PATH="D:\dev\VTK\vtk-install\bin;D:\dev\Qt\6.12.0\msvc2022_64\bin;$env:PATH"
.\out\build\x64-release\DriveVehicleSCC.exe
```

The existing CMake custom copy targets copy city assets and Default_City.scccity alongside the executable. If a previous binary folder is reused, clear its CMake cache; the ZIP does not contain stale build artifacts.

### Headless (Linux or Windows)

```sh
cmake -S . -B build-headless -DSCC_BUILD_GUI=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-headless --parallel
ctest --test-dir build-headless --output-on-failure
mkdir -p results/v0.12
./build-headless/scc_city config/default.cfg results/v0.12/default_city
python tests/city_asset_smoke.py
```

On Windows use `scc_city.exe` (may be under `Release/` for a multi-configuration generator). The smoke script requires Python `vtk`, not Qt. To run a saved city add a third argument `config/Default_City.scccity`. CLI produces ego CSV, applied cfg, traffic CSV (0.1 s), route CSV, and the exact city document. The C++ tests do not depend on Qt, VTK or Python. The original `scc_batch` and `scc_sweep` are unchanged.

## 2. GUI operation

- Starts in the original Test Mode. Select `Simulation Mode > World Mode | Downtown city + traffic`. The default city is generated in memory automatically. Switching modes resets the run and restores the corresponding physics configuration. Unapplied parameter edits remain staged.
- `Simulation Mode > World Editor | objects and traffic...`: change NPC count (0–40) and target speed (5–60 km/h). Select an asset, Add, Delete, Duplicate. Edit X/Y/Z (meters), Yaw (degrees), Scale X/Y/Z directly in the table. Apply / Reset commits and displays the world; Close discards staged edits. Generate default city resets the staged document; Save/Load `.scccity` saves/loads its objects and traffic settings. Saved values are validated (unknown asset, nonfinite value, transform bounds, max 1000 objects rejected). Save may be used before Apply. The road network is fixed; editing it is not supported. No 3D gizmo or mesh collision editor is included.
- Select `Simulation Mode > City overview camera` to inspect all blocks. Select Chase/Driver/Bird eye/Side through the existing camera controls to resume ego following. Start / Pause / Reset, speed multiplier, plot workspace and in-memory run replay are retained. NPC poses and signal time are stored with samples. Save CSV + config exports ego data plus `.scccity` and `_traffic.csv` in World Mode. Old Test Manager archives are intentionally disabled for City Mode because their format does not serialize the city/NPC snapshots. The existing Test Mode archive path is unchanged.
- The original `Road Editor` is retained; it returns to Test Mode, stages the authored road, then Apply + Reset. Original v0.11 scenic World Settings remain in source, but the previous scenic World Mode is replaced by the city; only lighting settings affect the city. Existing Test Mode/Graphics Lab logic is retained.

## 3. City implementation

| Component | Implementation |
|---|---|
| `City.h/.cpp` | City document, deterministic layout, 9 intersections, 16 routes (12 directed straight routes, 4 right-turn loops), fixed signal cycle, IDM and NPC spawn/respawn |
| `CityRender.h/.cpp` | VTP + JPEG loader, static batching by texture/material, procedural road and street furniture, original SUV meshes and shared wheel geometry for NPCs, signal color updates |
| `CityEditor.h/.cpp` | Qt table-based editor, numerical transforms, validated file read/write |
| `Simulation.h/.cpp` | Existing wheel/powertrain/brake + SCC integration, nearest eastbound NPC target, signal speed cap, NPC state snapshots |
| `MainWindow.*`, `Scene.*` | Mode switching and UI integration; Test Mode config retained separately |
| `city_cli.cpp` | Reproducible headless run, asset/document and route/traffic traces |
| `tools/prepare_city_assets.py` | Reproducible selective asset conversion; requires numpy, Pillow, vtk only for conversion |

The city uses a fixed 300 m eastbound ego lane (y=0); three E–W roads and three N–S roads with 3.5 m lanes. Default city: 481 placed objects (24 buildings, plazas, sidewalks, planters, lamps, trees, benches, bollards, covers). Road and lane geometry are procedural so markings align with the mathematical traffic network. The 10 selected MegaKit assets are converted from glTF Y-up to VTK Z-up, centered on the ground, UVs preserved, base-color JPEG textures shared and downsampled to <=1024px; 45 VTP material parts, 11 shared textures, ~2.3 MB total. Original MegaKit CC0 notice included. No normal/ORM maps or custom shaders from the kit are used. No GPU performance benchmark was possible in the target Windows environment.

Coordinates: simulation +X east, +Y north, +Z up; VTK uses (-X,+Y,+Z) as in original Scene. NPC position is front bumper, not vehicle center. NPCs run the 20 ms traffic step; vehicle physics retains 1 ms (or original configured smaller step) and SCC 10 ms. IDM parameters: a=1.6 m/s², b=2.2 m/s², s0=2 m, T=1.4 s, exponent 4. Target speed reduced near turns to 5 m/s; braking bounded in IDM to -6 m/s², with discrete no-cross/no-overlap longitudinal travel cap that can cause stronger effective deceleration. Leader projection uses route polyline and heading agreement. Signals use a 44 s phase: E–W green 18 s, yellow 3 s, all-red 1 s, N–S green 18 s, yellow 3 s, all-red 1 s, with intersection offsets. Red/yellow act as stop constraints; a simple occupancy check delays cross traffic. Boundary traffic respawns only with entry clearance. Not a certified traffic simulator.

Ego World Mode uses original longitudinal dynamics and SCC; `cityConfig` derives a temporary straight, level, 300 m configuration with the scripted leader disabled; original Test config remains unchanged. Actual nearest eastbound NPC provides lead presence, gap, relative speed and acceleration. Signal supervisor caps desired acceleration independently of SCC. Original longitudinal physics and pedal controller execute normally. Ego does NOT choose routes/turn, steer manually, or change lanes in City Mode; use original Road Editor and lateral dynamics in Test Mode. Static city props have no collision physics. NPCs use path-following kinematics, not the ego's full dynamics. No vehicle-to-vehicle impact physics, comprehensive intersection collision avoidance, traffic-rule compliance guarantee, or sensor simulation is included. Signal/traffic safety is not guaranteed for arbitrary speeds, controller gains, road friction, or edited scenes. City layouts can place decorative objects over roads; editor does not check spatial conflicts.

## 4. Verification performed

See `results/v0.12/ctest.log`, `city_tests.log`, `render.log`, `gui_configure.log`, `build.log`, `asset_conversion.log`. CTest: 9/9 tests (8 existing, 1 new). New test validates city serialization, object edit round-trip, invalid asset rejection, route loop continuity, nonconflicting green phases, IDM signs, deterministic NPC count 0/18/40, 120 s movement/stop, ego red-light stop/restart (0 NPC), ego target tracking (18 NPC), in-memory NPC snapshots and switch/reset to Test Mode. Both 90 s ego scenarios reached road end. Default 30 s CLI run ended on time limit with 18 NPC and ego x≈127.851 m. Python VTK smoke loads actual assets and renders the generated document and C++ NPC initial poses; two PNGs included. It exercises VTK file format, texture and offscreen rasterization, not the C++ Qt rendering code. The GUI configuration attempt failed before compilation due to missing Qt6 SDK. GUI build, Qt interactions, Windows MSVC, real-time frame rate, and broad safety/collision testing remain unverified.

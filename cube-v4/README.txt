Cube-v3: floor + gravity + dice collision / roll (simplified rigid body)

INSTALL
1. Backup cube-v3/mainwidget.cpp and cube-v3/mainwidget.h.
2. Replace only these two files with the versions in this archive.
3. Keep geometryengine.cpp/h, main.cpp, cube.png, existing shaders, CMakeLists.txt as-is.
4. In VS Code run CMake: Build, then run cube-v3.

CONTROLS
Space  : Toss the dice (random initial translation + 3D angular velocity)
R      : Reset pose
Drag   : Manually rotate dice (suspended during active toss)
Click  : Display pip value on selected face

CHANGES
- Added a ground plane using a second shader and a separate OpenGL VAO/VBO.
- Camera uses an angled lookAt view, and clip planes are widened to show the ground.
- Implemented fixed-step (120 Hz) approximation: gravity, angular velocity,
  8 vertex-ground contacts, normal restitution impulses, Coulomb friction,
  and damped resting detection.
- Does NOT choose a final top face or slerp into alignment. On-ground contact
  forces drive the orientation. The displayed top value is read after rest.
- Physically inspired approximation, not an industrial-grade physics engine.
- Does NOT simulate realistic rotating shadow or dice-dice collisions.

NOTE: This version has not been built on your Windows Qt/MSVC environment.
If build errors arise, share the exact error output.

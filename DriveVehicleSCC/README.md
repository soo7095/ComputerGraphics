# DriveVehicleSCC

Windows vehicle simulation project built with C++17, Qt 6 and VTK. It includes Test Mode, a road editor, city traffic simulation, the World Editor, SCC and controller tuning, Graphics Lab, Test Manager and Run Analysis.

See [project context (Korean)](docs/PROJECT_CONTEXT_KO.md) for the current implementation. The historical notes below describe earlier development milestones. The provided CMake presets assume local Qt and VTK installation paths. Adjust the paths for your machine before configuring.

Third-party assets retain their original notices. See [CARLA city](assets/city/carla/town10hd/NOTICE.md), [Tesla](assets/city/carla/tesla_model3/NOTICE.md), [traffic vehicles](assets/city/carla/traffic/NOTICE.md), [MegaKit](assets/city/LICENSE_MegaKit.txt), and [world assets](assets/world/ASSET_SOURCES.md).

## Earlier implementation notes


Current development build: see [README_v0.13_dev2_KO.md](README_v0.13_dev2_KO.md). The original README below is retained as historical documentation. GUI build is not verified.

# v0.12 — Downtown City World Mode

See [Korean quick start](README_v0.12_KO.md) and [World Mode v0.12 guide](docs/World_Mode_v0.12.md). Actual C++ headless and Python VTK verification logs are included under `results/v0.12`; GUI SDK build not verified.

---

# v0.11 — Test Road Editor, Global XY GT and Waypoint Following

- New interactive `Simulation Mode > Road Editor` for straight / circular arc / cubic Bezier road primitives.
- Curved road surface, GT centerline and road boundaries from one `.sccroad` file.
- Pure Pursuit lateral controller in `scenario.lateral_mode=3`, integrated with existing bicycle dynamics.
- Import driven vehicle XY CSV as an alternative reference route; export GT and driven trace separately.
- Separate Test and legacy scenic World modes; MegaKit city world reserved for future work.
- Scenario embeds a frozen `road.snapshot` for portable archive replay.

**See [Road_Editor_v0.11.md](docs/Road_Editor_v0.11.md) for setup and limitations.**

---

# DriveVehicleSCC v0.10 — Longitudinal + Lateral Vehicle Dynamics

**New:** 2-DOF lateral/yaw dynamic bicycle model, front steering actuator, manual steering or S-curve tracking, 3D yaw/XY movement, lateral plots and CSV, versioned run archives, GUI examples.

**Quick start:** `Setup → Lateral dynamics examples → S-curve path tracking (36 km/h)` → `Apply + Reset` → `Start`. The original v0.9.1 SCC and longitudinal dynamics are preserved in `scenario.lateral_mode=0`.

See [Lateral dynamics guide](docs/Lateral_Dynamics_v0.10.md), [Graphics Lab](docs/Graphics_Lab_v0.8.md), [World](docs/World_v0.9.md), and [Full programmer guide](docs/Manual_and_Programmer_Guide.md).

**Important limitation:** The roadway mesh is still straight and the yellow S-line is a reference trajectory, not a curved road. Longitudinal SCC ground truth is 1-D and does not distinguish lanes. Do not treat this as a validated full-vehicle dynamics model.

---

## v0.8 — Graphics Lab: VTK A/B rendering experiments

The simulation and controller editor from v0.7 are preserved. A new independent **Graphics Lab** is available via `View → Graphics Lab | A/B rendering comparison...` or the `Graphics Lab` toolbar button.

**Graphics demos:** Surface/Wireframe/Points, Flat/Smooth, Phong/PBR, UV checker texture, perspective/orthographic projection, light intensity/azimuth, FXAA, mesh edges, FOV, opacity. Choose the **UV sphere** for textures on an object because the bundled SUV OBJ meshes have no `vt` UV coordinates. The 8 A/B presets keep other graphics properties controlled.

**Files:** `src/GraphicsLab.cpp`, `src/GraphicsLab.h`, `docs/Graphics_Lab_v0.8.md`; settings can be saved as a `*.graphicslab.json` file and the A/B viewport exported as PNG.

**Build:** Reconfigure CMake after extracting v0.8. The new module uses existing VTK/Qt6 dependencies; Windows Qt6+VTK 9.7 GUI build was not verified in this container. Headless C++ tests (6) and a separate Python-VTK rendering smoke test pass.

---

# DriveVehicleSCC v0.8
독립 실행형 SCC 튜닝 시뮬레이터 (Qt6 / VTK / C++17). v0.1의 Vehicle, Controller, Simulation, Config 계산부와 기본 설정은 변경하지 않았습니다. v0.2 분석 UI 및 SignalRegistry를 유지하고 v0.3에서 시험 관리와 자동화 기능을 확장했습니다. v0.4는 독립 설정 파일과 기본 파일 관리 명령을 추가합니다. v0.5는 VTK 그래픽 고도화와 Test Manager 수치 정렬을 추가합니다.

## v0.7 Controller Editor / 정리된 GUI (최신 사용 경로)
- 기본 화면: 주행 장면 + 대표 4개 플롯. Setup, Camera & Graphics, Signals / Runs는 필요할 때 열기. File / Setup / Tests / View / Analysis 메뉴에서 기존 기능 접근. 이전 설명 중 툴바 위치가 변경된 항목은 최신 메뉴를 사용한다.
- Controller Editor에서 Upper / Lower 블록 모델을 선택하고 Validate → Apply model to setup → Apply + Reset. 미선택 단계는 기존 C++ 제어기.
- `config/models/editable_scc_and_pi.cfg`를 전체 설정으로 열면 상·하위 블록 실행 예제를 시험할 수 있다. 독립 `.sccmodel`은 구조, `.scccontroller`/`.cfg`/시험 아카이브는 모델 및 실제 설정 보존.
- 28종 이산 스칼라 블록, 독립 파일, 검증, Kp/Ki Sweep 연계. Native SCC 상태 판단 유지. 사용자 State Machine, SLX import, 일반화된 블록 신호 기록은 미포함.
- 상세 지침: `docs/Controller_Editor_v0.7.md`. C++ 자동 테스트 6종 통과, Windows Qt/VTK GUI 빌드 미검증.

## v0.6 3D Run Analysis
- Test Manager에서 보존한 Run을 Show selected in plots로 불러오고 Run Manager에서 비교 대상 체크 후 **Analysis → 3D Run Analysis** 또는 View 툴바 버튼을 누른다(실행 중에는 비활성).
- 최대 8개 시험의 기록을 동일 시간축으로 재생한다. 주행 궤적/속도·가속도·TTC 색상 매핑, Ghost, 이벤트, Multi viewport, Vehicle dynamics, Plot 연동, 측정, PNG/20fps 프레임 저장 및 선택적 FFmpeg MP4를 제공한다.
- **Alt+플롯 클릭**: 기록 시간 이동. 기존 주행 화면의 **Ctrl+Shift+휠 객체 좌클릭**: 해당 휠의 Fx/Fz/Slip 플롯 추가.
- CMake VTK 모듈 RenderingAnnotation, InteractionWidgets 추가. 자세한 사용/개발 문서는 `docs/Analysis_v0.6.md` 참조. Windows Qt/VTK C++ GUI 통합 실행 미검증.

## 실행
1. 이 프로젝트를 기존 drive-vehicle과 별도 폴더로 배치합니다. v0.2의 사용자 설정은 Save config로 먼저 보존하세요(같은 cfg 키 구조).
2. VS 2022 x64 Native Tools Command Prompt에서 프로젝트 폴더로 이동하여 `code -n .` 실행.
3. CMakePresets.json에서 실제 Qt/VTK 설치 경로 확인 (기본 D:/dev/Qt/6.12.0/msvc2022_64, D:/dev/VTK/vtk-install).
4. Select Configure Preset → x64 RelWithDebInfo → Delete Cache and Reconfigure → Build → Set Launch Target: DriveVehicleSCC → Run Without Debugging.

## v0.5 VTK Graphics 및 KPI 정렬
- View 툴바의 **Graphics Settings**: 독립 자차/선행차 OBJ(차체만, +X 후방, +Z 위), 자체 생성한 일반 SUV 기본 Mesh, 도로 텍스처, PBR/Phong, 그림자(기본 OFF), FXAA(기본 OFF), 도로 시설물, 타이어 및 SCC 오버레이.
- Chase / Driver / Bird eye / Side 카메라; Follow ego 해제 후 자유 카메라, Road overview 및 Front view 유지. Ctrl+클릭으로 자차/선행차 및 자차 휠 상태 확인.
- Dynamics: Fx/Fz 화살표, 속도/가속도/CG, 슬립률 색상(절댓값 0.15에서 포화). SCC: RD, RV, 목표거리, 유효 Target, Mode/TTC HUD. 표시 전용이며 계산부 불변.
- Test Manager 열 제목 클릭: Kp/Ki/Min RD/Ax RMSE/Jerk RMS/Min TTC 수치 오름차순·내림차순. 저장된 전체 정밀도를 사용하며 선택한 Run 파일 ID는 행과 함께 이동. 다른 텍스트 열도 정렬 가능.
- 외부 OBJ는 외관만 교체하며 물리 파라미터는 Vehicle 파일에서 결정. OBJ 기본 형상은 일반 SUV이며 OEM CAD 아님. 그래픽 설정은 QSettings에 별도 보존. 경사 노면, 횡방향 운동, 센서 모델은 추가하지 않음.
- CMake VTK 모듈에 IOGeometry, FiltersCore, FiltersGeneral, CommonTransforms 추가. 기존 설치에 없으면 VTK 재빌드/설치 필요. 기본 OBJ는 빌드 시 assets 폴더로 복사.
- [v0.5 Graphics 및 정렬 가이드](docs/Graphics_and_KPI_v0.5.md).

## v0.2 분석 화면
- 제목 더블클릭 / [ ]: 선택 플롯 최대화. Plots only: 3D 및 Config 숨김, ESC 복귀. 우클릭 Open separate window: 별도 확대 대화창, Full screen / normal.
- Signal Browser: 87개(66개 시계열 + 21개 설정값 기준선). 검색 후 드래그. 중앙: 신호 추가. 좌우 가장자리: 새 플롯 삽입. + Plot, ×, 제목 드래그, 1~4열, 분할선 조절. 최대 16플롯 / 24신호 / 2단위.
- 휠 Zoom, 좌우 드래그 Pan, Shift+드래그 구간 확대, Link X, Cursor, Events, 우클릭 통계/축 범위/PNG/CSV/신호 관리.
- Run Manager: 최대 50 스냅샷; Config 포함. Auto keep on reset, Show current, Rename/Delete/Config/Clear all. 저장 시험은 메모리 내 유지. Clear comparison은 현재 기록을 지우지 않음.
- Review current run: Pause/종료 후 슬라이더 및 Replay 1x, Return live. 현재 기록만 재생; 계산 상태는 변경하지 않음.
- Save layout / Load layout: JSON, 시뮬레이션 cfg와 독립. Default 6 plots: 기본 레이아웃 복원. 예제: config/scc_tuning_layout.json.

## v0.4 설정 파일 관리
- File 메뉴 및 Configuration 범위 선택: Full configuration / Vehicle / Controller / Scenario / run. 각 범위별 New, Open, Save, Save As.
- `.sccvehicle`, `.scccontroller`, `.sccscenario`는 상호 배타적인 설정 묶음. 기존 `.cfg`는 전체 스냅샷으로 그대로 지원.
- 현재 파일 경로, 변경 상태, 저장 전 확인, 외부 변경 확인, 원자적 파일 저장. 저장/로드 후 적용은 Apply + Reset.
- Test Manager의 Save case 및 Save case as로 기존 시험조건 갱신 또는 새 시험조건 생성. 이전 Run 스냅샷은 그대로 유지.
- 세 가지 기본 예제 파일을 config에 포함. [v0.4 설정 파일 상세 가이드](docs/Configuration_Files_v0.4.md).

## v0.3 시험 관리
- **Test Manager** (상단): 프로젝트 폴더 선택, Save case as / Save case / Duplicate / Load case, 시험 종료 자동 보존, 선택 아카이브 플롯 표시, Baseline 및 Restore parameters, KPI CSV 리포트.
- 테스트 그룹과 시험별 실제 적용 설정은 구분한다. 조건 복원 후 Apply + Reset. 과거 시험은 메모리 비교로 가져오며 기존 계산 상태를 변경하지 않는다.
- Batch selected cases 및 Kp / Ki sweep: 렌더링 없이 별도 Simulation으로 계산하고 완료 시험을 디스크에 저장. 200회/1억 physics step 제한. 35회 예제 리포트: `results/example_sweep_report.csv`.
- 확장자 `*.scccase`, `*.sccrun`은 전용 버전형 아카이브이며 일반 CSV가 아니다. 프로젝트 폴더째 백업/복사할 수 있다.

## 문서
- [v0.3 Test Manager 사용/개발 가이드](docs/Test_Manager_v0.3.md)
- [User Manual & Programmer Guide (한국어)](docs/Manual_and_Programmer_Guide.md)
- [v0.1 모델 이식 및 근사 구현 세부 기록](docs/Implementation_notes_v0.1.md)
- `docs/Signal_Catalog.csv`: 신호 ID/표시명/단위 목록.
- `results/test_summary_v0.5.txt`: 코어, 정렬 로직 및 VTK 별도 시험 결과.

## 검증 상태
Linux GCC/CMake에서 코어 빌드 및 4개 CTest 성공. Python VTK 9.6.2에서 OBJ, 법선, 텍스처, PBR 오프스크린 참고 렌더 시험 통과(FXAA OFF). Windows GUI는 미검증. 설정 분할·재조합·검증·파일 스냅샷 테스트 추가. 기본 run CSV가 v0.2와 바이트 단위 일치하며 35개 Kp/Ki 조합 CLI 실행도 완료. Windows Qt/VTK GUI는 이 환경에서 실제 컴파일 또는 조작 테스트를 수행하지 못했습니다. 별도 확대창은 모달 뷰어입니다. 전용 아카이브 재불러오기는 구현했지만 외부 CSV 직접 불러오기 및 저장 시험 VTK 재생은 미구현입니다. 기존 v0.2 DOCX는 이전 버전 참고용입니다. RTTire BIN 및 CarMaker 내부 알고리즘은 근사 모델을 유지합니다. 원본 Simulink 및 CarMaker·실차 응답과의 수치적 동등성은 별도 검증이 필요합니다.

## v0.5.2 카메라 조작 개선

- Follow ego에서도 회전·Pan·Zoom 유지. Z-up orbit, 평행투영 pan, Reset camera 추가.
- [카메라 사용법](docs/Camera_v0.5.2.md)

## v0.9: High-Fidelity VTK World

The driving view now includes an asset-backed procedural world: PBR asphalt/grass/concrete,
triangular terrain, optimized actual pine LOD1 meshes and optional HDRI lighting.
Use **View → World Settings** to toggle terrain, trees, barriers and HDRI; save `.sccworld`.
In **Graphics Lab**, press **Apply B material / lights to Driving View** to transfer the car
representation and material/lighting settings, **not** the A/B demo sphere or checker UV pattern.
The vehicle dynamics and 1D longitudinal road are unchanged. See `docs/World_v0.9.md`.

For the Windows GUI build, run **CMake: Delete Cache and Reconfigure**, then rebuild.
The new VTK components are `IOImage` and `IOXML`. Derived external world assets in
`assets/world/` are automatically copied to the executable directory.

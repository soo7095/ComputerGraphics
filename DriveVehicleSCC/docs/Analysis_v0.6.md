# DriveVehicleSCC v0.6 — 3D 시험 데이터 분석

## 1. 개발 범위
v0.5.2 기반. 기존 차량 동역학/제어기/시험 아카이브를 변경하지 않고 독립적인 VTK 분석 창을 추가했다. Qt6 메뉴 **Analysis → 3D Run Analysis** 또는 View 툴바의 동일 버튼으로 접근한다. 분석 창을 열려면 실시간 시험을 일시 중지하거나 종료해야 한다. 분석 중 live 계산은 진행되지 않으며, 창을 닫으면 현재 실제 계산 상태를 다시 표시한다.

### 시나리오 및 시험 결과 선택
1. Test Manager에서 저장한 Run을 선택하고 **Show selected in plots**를 실행한다. 현재 시험을 직접 수행하거나 Keep run으로 보존한 경우도 동일하게 사용할 수 있다.
2. Run Manager에서 비교할 시험의 표시 체크박스를 활성화한다. 현재 시험이 필요하면 Show current run도 활성화한다.
3. **3D Run Analysis**를 누른 뒤 왼쪽 목록에서 원하는 Run을 최대 8개 선택한다. 최초에는 현재 시험(있는 경우)과 최대 3개 비교 시험을 선택한다. 현재 시험이 없으면 최대 4개 비교 시험을 선택한다.
4. Reference 콤보에서 상세 동역학 분석/이벤트 목록의 기준 시험을 선택한다. 동일 시간축 위에서 기록된 모든 시험을 비교한다. 시간이 기록 범위를 벗어난 시험은 숨긴다. 저장된 데이터를 재적분하거나 외삽하지 않는다.

## 2. 분석 창 조작
| 조작 | 기능 |
|---|---|
| Play / Pause | 기록된 시간 기준 재생 및 일시정지 |
| 0.25x / 0.5x / 1x / 2x / 5x | 배속 설정 |
| 하단 타임라인 | 원하는 시간으로 이동 (표시 시간은 공통, 각 차량은 가장 가까운 실제 기록 샘플 사용) |
| Alt+플롯 좌클릭 | 분석 창의 재생을 정지하고 해당 시간으로 이동 |
| 이벤트 목록 더블클릭 또는 3D 이벤트 구체 Ctrl+클릭 | 해당 이벤트 시간으로 이동; 3D 구체 클릭 시 해당 시험이 Reference가 됨 |
| Ctrl+클릭 휠 | 선택된 시험/휠의 상세 정보 및 Fx/Fz 플롯 표시 |
| Restore analysis plots | 표시된 3개 기본 플롯 복원 |
| 플롯 제목 더블클릭 | 분석 플롯 최대화/복원 |
| 좌클릭 드래그 | Perspective에서 세계 Z축 기준 orbit, 평행투영에서는 pan |
| 가운데 버튼 또는 Shift+좌클릭 드래그 | Pan |
| 마우스 휠 / 우클릭 드래그 | Zoom |
| Reset cameras | 선택된 뷰의 기본 시점 복원 |
| Measure 체크 후 Ctrl+클릭 두 번 | VTK CellPicker로 선택된 두 표면 위치의 유클리드 거리 계산 (m) |

기존 MainWindow에서도 정지/일시정지 상태에서 Alt+플롯 클릭하면 **현재 시험**의 기록으로 이동한다. 현재 시험의 기록 범위 밖이면 이동하지 않는다. 주행 화면에서 Ctrl+Shift+자차 휠 클릭하면 해당 휠의 Fx/Fz/Slip Ratio 플롯을 기존 Plot Workspace에 추가한다. Ctrl+클릭만 하면 기존 상태 표시 기능을 유지한다.

## 3. VTK 시각화 기능
- **Track / comparison:** 자차와 선행차, 시험별 색상, 전체 주행 궤적, 시점별 차량 위치와 Ghost 차량. 자차 Mesh 및 cabin은 기존 프로젝트의 기본 SUV OBJ를 공유하고 각 Run의 L/W/H, 타이어 반경/폭, 트랙, 휠 위치를 적용한다. 외부 OBJ 파일은 live 그래픽 전용이며 아카이브에 저장되지 않는다. 3D 비교 창에서는 기본 SUV를 사용하고 파일이 없으면 기본 형상으로 대체한다.
- **Trajectories:** Run color / Speed (0~120 km/h) / Acceleration (-4~2 m/s²) / Closing TTC (0~10 s). 범위를 벗어난 값은 색상 범위 끝에 매핑한다. Closing TTC는 `RD / (-RV)` (RD>0, RV<0, lead present)이고 유효하지 않으면 회색이다. Lead TTC 색상은 같은 자차-선행차 상호작용의 TTC이다. 각 시험 경로는 최대 약 4000개 점으로 표본화하고 동일 위치에서의 길이 0인 선분은 제외한다. 시간별 정차 데이터는 2D 플롯에 그대로 존재한다.
- **Separate runs (visual):** 서로 가려지는 차량을 구분할 수 있도록 Run별 Y 방향 2.8 m의 시각적 간격을 부여한다. 실제 차선 변경을 의미하지 않는다. OFF에서는 실제 좌표(종방향)로 표시한다. 양쪽 궤적 선은 가독성을 위해 각각 Y ±0.18 m만큼 표시 위치를 달리한다. 도로는 실제 선형 시험의 공통 최대 길이·폭을 이용한 평면 그래픽이며, 서로 다른 도로를 가진 시험의 독립 3D 도로가 아니다. 측정값은 화면에 표시된 위치 기준이며 시각 오프셋의 영향을 받을 수 있다.
- **Ghosts:** 각 시험의 현재 시간에서 1/2/3/4초 전 기록 위치에 반투명 차량을 표시한다. 기록 범위 밖의 Ghost는 숨긴다.
- **Events:** SCC mode 변경, 실제 가속도 -2 m/s² 하강 통과, 충돌 시점. 반복 임계값 통과도 이벤트이므로 진동이 많은 시험에서는 여러 개가 존재할 수 있다. 3D 구체는 Run당 최대 250개, 이벤트 목록은 모두 표시한다.
- **Multi viewport:** perspective + Bird eye(평행투영) + Side(평행투영) 동시 표시. 동일 Actor를 여러 renderer에 등록하며 동일 시간 데이터를 공유한다. 각 뷰는 별도의 카메라를 사용한다. 방향 위젯은 세계 좌표축 방향을 표시한다.
- **Vehicle dynamics:** Reference 차량만 표시하고 차체·캐빈을 투명화한다. 4륜 Fx/Fz 벡터, Slip에 따른 색상, CG 및 X/Y/Z 축, 각 휠의 구동·제동토크와 힘을 3D 텍스트로 표시한다. 엔진 RPM·토크, 컨버터 토크, Gear, 브레이크 압력을 하단 상세 패널에서 확인한다. 이는 실제 엔진/변속기의 기구학 모델이나 내부 CAD가 아니다. Vector scale은 시각적 배율이며 개별 벡터 길이는 3 m로 제한된다. 카메라는 Reference 차량의 종방향 이동량만 추적한다(사용자가 변경한 조작 상태 유지).

## 4. 이미지, 동영상 및 Preset
- PNG: 현재 VTK 렌더링 영역을 RGB 이미지로 저장. Qt 메뉴와 플롯은 포함하지 않는다.
- Export video / frames: 고정 20 fps, 90초 이하의 전체 비교 구간을 PNG 시퀀스로 출력한다. 취소 가능하다. FFmpeg가 PATH에 설치되어 있으면 MP4/H.264 인코딩 선택지가 나타난다(선택 설치, 없으면 PNG 시퀀스만 저장). 수동 변환 명령: `ffmpeg -framerate 20 -i frame_%06d.png -vf "pad=ceil(iw/2)*2:ceil(ih/2)*2" -c:v libx264 -pix_fmt yuv420p review.mp4`. 프레임 수는 실제 기록에 따라 정해지고 원본 시험 결과는 그대로 유지된다.
- Preset: Comparison, Dynamics, Multiview. Save settings / Load settings는 분석 옵션(모드, 필드, 궤적, Ghost, 이벤트, 선행차, 오프셋, 힘, 배율)을 Qt QSettings에 하나의 사용자 설정으로 보존한다. Run 선택, 카메라 세부 변환, 시험 파일을 저장하는 기능은 아니다.

## 5. Programmer Guide
| 소스 | 책임 |
|---|---|
| ReviewData.h/.cpp | Qt/VTK 독립 모듈: 기록에서 최근접 샘플 탐색, 이벤트 추출, Trace Scalar 생성 및 표본화 |
| AnalysisWindow.h/.cpp | Modal Qt 분석 창; RunView 참조; VTK scene 및 renderers, 3D/2D 연동, PNG 및 프레임 출력 |
| PlotWidget.h/.cpp | timeSelected callback (Alt+클릭), 기존 plot 기능 유지 |
| PlotWorkspace.h/.cpp | analysisViews(), addWheelPlots(), timeSelected 연결 |
| Scene.h/.cpp | 기존 VTK wheel picking에서 추가 callback (Ctrl+Shift+클릭) |
| MainWindow.h/.cpp | Analysis 버튼/메뉴, 정지 상태 보장 및 current review 연결 |

데이터 흐름: `TestArchive → PlotWorkspace::importArchive → RunView → openAnalysisWindow → reviewIndex → Sample → VTK actors + PlotWidget cursors`. Modal 창에서 RunView의 data와 config에 대한 읽기 전용 참조를 사용한다. 실행 중에는 분석 창을 열 수 없으며 기존 시험 데이터를 교체할 수 없어 창 수명 동안 포인터가 유지된다. 창을 닫으면 참조를 제거한다. 시각화는 Simulation/Vehicle/Controller를 호출해 재계산하지 않는다.

VTK 파이프라인: `vtkOBJReader → vtkPolyDataNormals → vtkPolyDataMapper → vtkActor`; `vtkPoints + vtkCellArray + vtkDoubleArray → vtkPolyData → vtkTubeFilter → vtkPolyDataMapper + vtkLookupTable → vtkActor`; `vtkScalarBarActor`, `vtkBillboardTextActor3D`, `vtkArrowSource`, `vtkSphereSource`, `vtkPropPicker`, `vtkCellPicker`, `vtkOrientationMarkerWidget`, `vtkAxesActor`, `vtkCamera`, `vtkWindowToImageFilter`를 사용한다. `AnalysisCameraStyle`은 world Z-up 회전과 평행투영 pan을 처리한다. `AddViewProp`을 사용해 VTK 9.7에서 삭제된 AddActor2D를 사용하지 않는다.

CMake에는 `RenderingAnnotation`, `InteractionWidgets` 모듈을 추가한다. 기존 Qt6/VTK 설치에서 해당 모듈을 사용할 수 있어야 한다. 기존 Windows 빌드 폴더는 복사하지 않고 **Delete Cache and Reconfigure** 후 DriveVehicleSCC를 빌드한다. FFmpeg는 선택 사항으로 C++ 링크 의존성을 추가하지 않는다.

## 6. 검증 및 제한
- `cmake -S . -B build-headless -DSCC_BUILD_GUI=OFF -DBUILD_TESTING=ON` / `cmake --build build-headless --config Release` / `ctest --test-dir build-headless -C Release --output-on-failure`: 기존 4개 및 신규 1개 테스트.
- 기본 CSV와 v0.5.2 결과 바이트 단위 일치. 기존 계산부 및 Config/Archive 파일 변경 없음.
- Python VTK 9.6.2 오프스크린 독립 테스트(`tests/vtk_review_smoke.py`). 두 실제 C++ 시험 CSV를 사용하여 Mesh, Tube, LUT, Ghost, Event actor, RGB capture 검증. `results/vtk_review_preview.png`는 C++ Qt GUI의 스크린샷이 아니다.
- 이 환경에 Qt6 C++ SDK가 없으므로 C++ GUI 빌드, VTK 9.7 Windows 통합, UI 조작, 영상 파일 인코딩은 미검증이다. 신규 모듈의 실제 GUI 동작은 사용자 환경에서 확인해야 한다.
- 도로는 직선이며 3D 비교 좌표는 -egoS 또는 -leadS이다. 횡방향 운동, 곡선도로, 실제 센서, 피치/롤, 상세 구동계 3D 형상은 새로 구현하지 않았다.

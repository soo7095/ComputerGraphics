# DriveVehicleSCC v0.5 — Graphics & KPI Sorting

## 1. 업데이트 및 설치
기존 v0.4 디렉터리를 백업하고 새 소스 폴더로 교체한다. `CMake: Delete Cache and Reconfigure` 이후 기존 x64 RelWithDebInfo 설정으로 빌드한다. 추가된 VTK CMake 구성요소는 `CommonTransforms`, `FiltersCore`, `FiltersGeneral`, `IOGeometry`이다. VTK 설치가 해당 모듈을 포함하지 않으면 VTK에서 해당 모듈을 활성화하고 다시 설치한다. 별도 상용 차량 모델, 이미지 또는 Python은 GUI 실행에 필요하지 않다. Python VTK는 선택적인 개발자용 스모크 테스트 전용이다.

빌드 과정에서 `assets/suv_body.obj`, `assets/suv_cabin.obj`가 실행 파일 옆 `assets/`에 복사된다. `assets/generate_mesh.py`는 두 자체 생성 Mesh를 재생성하는 개발 도구이다. 원본 OEM CAD가 아니며 동일 차체 제원에 맞추어 스케일되는 일반 SUV 형상이다.

## 2. Test Manager 수치 정렬
1. Test Manager에서 시험 Case를 선택하고 Kp / Ki sweep 또는 Batch를 실행한다.
2. `Ax RMSE` 열 제목을 클릭하면 오름차순/내림차순 전환이 가능하다. 상단 화살표로 방향을 확인한다. 다시 클릭하면 방향이 반전된다.
3. Kp, Ki, Min RD, Jerk RMS, Min TTC의 열 제목도 같은 방식으로 사용할 수 있다. Run / UTC / End / Baseline 등 텍스트 열은 문자열 정렬을 지원한다.
4. Ctrl 또는 Shift로 여러 행을 선택하고 `Show selected in plots`를 누르면 선택한 파일의 결과를 비교 플롯에 표시한다. `Restore parameters`는 정확히 한 행만 선택할 때 가능하다.

| KPI | 비교 방향 예시 | 유의사항 |
|---|---|---|
| Ax RMSE | 오름차순 | 목표 가속도 추종 오차 |
| Jerk RMS | 오름차순 | 종방향 가속도 변화의 크기 |
| Min RD | 내림차순 | 최소 상대거리; 너무 큰 거리도 추종 성능 측면에서 별도 평가 |
| Min TTC | 내림차순 | 유효한 closing TTC가 있을 때 비교; --는 계산 불가/비유한 값 |

표시는 소수 3자리이고 수치 비교는 아카이브에서 복원한 `double` 값으로 이루어진다. 툴팁에서는 수치의 더 높은 정밀도를 확인할 수 있다. 비유한 값은 `--` 표시이며 두 방향에서 유효한 수치 뒤에 놓이도록 비교 로직을 구성했다. 정렬 방향은 현재 Test Manager 창에서 Case 전환 및 결과 갱신 시 유지한다. 테이블을 채우는 동안 정렬을 끄므로 정렬된 상태로 새 행이 들어갈 때 열과 행이 섞이는 문제를 방지한다. 실제 파일 경로는 이름 셀의 Qt::UserRole에 있으므로 행을 이동해도 파일과 연결이 유지된다. 정렬은 아카이브를 변경하지 않는다. 충돌 여부와 종료 원인, 동일한 시험 시간·조건도 함께 검토한다.

## 3. Graphics Settings (View 툴바)
| 옵션 | 내용 |
|---|---|
| Ego body / Lead body | 각각의 OBJ 차체 Mesh 불러오기. Default는 번들 Mesh 사용 |
| Asphalt texture | 절차적으로 생성한 반복 RGB 아스팔트 텍스처 |
| PBR materials | 차체와 림에 metallic/roughness 기반 렌더링; OFF는 Phong |
| Shadow mapping | 메인 렌더러 그림자. GPU 비용과 호환성 때문에 기본 OFF |
| Roadside environment | 가드레일, 반사 표식, 나무 모델 |
| Dynamics | Fx, Fz, 속도, 가속도 화살표 및 차체 CG |
| Tire slip color | 자차 타이어를 어두운 색에서 붉은 색으로 보간. 절댓값 0.15에서 포화 |
| SCC target / gap / HUD | 유효 선행차 Bounding Box, 실제 RD/RV, 목표거리 선분, Mode/TTC HUD |
| FXAA | 경계 계단 완화. 환경에 따라 화면 문제가 생길 수 있어 기본 OFF |

OK를 누르면 장면이 재구성되며 현재 Sample이 다시 표시된다. 차량 물리 상태·제어기·기록 데이터는 초기화되지 않는다. 그래픽 상태는 `QSettings("KMU","DriveVehicleSCC")`의 `Graphics` 그룹에 별도 저장된다. 외부 OBJ를 이동하거나 지원되지 않는 경로를 지정하면 기본 Mesh가 사용될 수 있으며 재지정할 수 있다. Windows의 비ASCII 경로에서 VTK 빌드에 따라 파일 읽기가 제한될 수 있으므로 ASCII 경로를 권장한다.

## 4. 카메라와 Picking
- Chase: 자차 후방 사선 추적 시점.
- Driver: 자차 전방 시점.
- Bird eye: 평행투영 상단 관찰, 후방 차량의 화면 위치가 아래쪽이 되도록 ViewUp 설정.
- Side: 평행투영 측면 시점.
- Follow ego 해제: 기존 Trackball 카메라로 자유 조작. Road overview: 전체 도로 조망. Front view: 별도의 인셋 카메라 유지.
- 메인 렌더러에서 Ctrl+왼쪽 클릭: vtkPropPicker로 자차 차체/휠/선행차 선택. 선택한 휠의 omega, slip, Fx, Fz, 구동·제동 토크가 실시간 갱신된다. 도로나 빈 공간 클릭 시 선택 해제. 선행차는 운동 프로파일 기반이므로 실제 타이어 데이터는 없음.
- Replay에서도 현재 Review Sample을 기준으로 애니메이션과 시각화 갱신.

## 5. OBJ 입력 규칙 및 그래픽 좌표계
- 차체만 포함하는 하나의 polygon OBJ를 사용한다. 휠은 시뮬레이션 모델에서 별도로 생성하고 회전한다. 원본 Mesh의 앞은 -X, 뒤는 +X, 상단 +Z, 왼쪽 +Y이어야 한다. 단위는 상대값이어도 된다.
- 외부 OBJ의 bounding box를 설정된 차량 길이/폭/높이에 맞추며 하단 z=0.16m를 적용한다. 비균일 스케일링에 의해 비율이 바뀔 수 있다. 독립 휠의 위치는 물리 파라미터인 축 위치 및 윤거를 따른다.
- 기본 body/cabin은 같은 정규화 좌표계를 공유한다. 메쉬 변환 후 `vtkPolyDataNormals`로 normal을 계산한다. 외부 OBJ의 MTL, UV 재질, glTF/PBR 텍스처 전체 복원은 지원하지 않음. GPU에 따라 PBR 광택, 그림자 표현은 다를 수 있다.
- 차량의 물리 reference는 전면 범퍼, `X_world = -s + X_local`이며 +X local은 후방이다. 휠은 Y축 독립 회전. SCC 상대거리 표시 기준은 자차 전면에서 선행차 후면이다. Fx 양수는 -X, Fz 양수는 +Z. 힘 화살표는 보기 좋은 축척과 최대 3m 길이 제한을 사용한다. 실제 힘은 선택 창 또는 플롯의 수치로 확인한다.
- 도로 경사·노면은 기존 물리 Config대로 계산되며 그래픽의 도로 Mesh는 평면이다. 가상 인지 센서나 횡방향 모델은 구현하지 않는다. Target 표시는 Ground Truth 기반 제어기 valid 신호이며 센서의 측정값이 아님.

## 6. Programmer Guide
| 구현 | VTK 클래스 / 코드 |
|---|---|
| 기본·사용자 차량 Mesh | `Scene.cpp`: vtkOBJReader → vtkTransformPolyDataFilter → vtkPolyDataNormals → vtkPolyDataMapper → vtkActor |
| 4륜 | vtkCylinderSource + vtkCubeSource의 독립 Actor, `updateCar`에서 SetPosition/SetOrientation |
| 도로 | vtkPlaneSource, PointData TCoords, vtkImageData, vtkTexture |
| 조명 및 재질 | vtkLight, vtkProperty PBR/Phong, vtkRenderer::SetUseShadows / SetUseFXAA |
| 차량 운동 시각화 | vtkArrowSource, vtkSphereSource, vtkActor scale/position/orientation |
| SCC 시각화 | vtkLineSource, Bounding Box wireframe, vtkBillboardTextActor3D, vtkTextActor |
| Picking | vtkCallbackCommand, vtkPropPicker, 파트 ID → 현재 Sample 연결 |
| 카메라 | vtkCamera Projection / ViewUp / FocalPoint / ClippingRange |
| 설정창 | Qt Widgets, MainWindow.cpp, GraphicsOptions::load/save |
| 수치 정렬 | TestManager.cpp의 NumericRunItem, RunSort.h, tests/run_sort_tests.cpp |

`Scene`은 `Config` 및 `Sample`을 읽어 표시한다. `Simulation`, `VehicleDynamics`, `SCCController`, `GasBrakeController`, `TestArchive` 및 기본 Config는 v0.4와 동일하다. `setOptions`는 그래픽 장면만 rebuild하며, 저장된 이전 시험 결과 해석에 영향을 주지 않는다. 외부 Mesh는 경로 설정만 저장하며 차량 파일/시험 아카이브에 포함하지 않는다. 기존 archive, case 및 config 호환성 유지.

## 7. 검증 및 제한
- Linux SDK에서 headless C++17 CMake build, 4개 CTest 통과. v0.4 기본 CSV와 byte-for-byte 일치.
- 신규 정렬 비교함수의 양방향, 소수 표시값이 같은 두 원값, 음수, 2와 10, NaN/inf 테스트 통과. Qt 테이블 실제 클릭·행 선택은 Windows에서 확인 필요.
- Python VTK 9.6.2의 OBJ 읽기, scale/normal, texture, PBR 및 대표 장면 offscreen 렌더 테스트 통과. FXAA를 켠 offscreen 테스트에서 검은 화면이 발생해 기본 FXAA 옵션은 OFF로 설정했다. VTK/Python 대표 장면은 C++ Qt GUI 실행 결과가 아니다.
- Windows Qt 6.12/MSVC/VTK SDK가 없으므로 Windows GUI 통합 빌드, 그림자 성능 및 실제 picking 조작은 미검증.
- 영상 녹화, glTF/MTL 재질 전체 Import, 3D 노면, 조향/횡방향 동역학은 이번 업데이트 범위에 포함하지 않았다.

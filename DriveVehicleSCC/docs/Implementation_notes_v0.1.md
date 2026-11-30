# DriveVehicleSCC — KMU Kona longitudinal simulation (v0.1)

독립 실행형 C++17 / Qt 6 / VTK SCC 제어기 튜닝 도구입니다. 원본 `vtk/drive-vehicle`을 수정하지 않고 별도 폴더로 실행합니다. 원본의 QMainWindow → QVTKOpenGLNativeWidget → RenderWindow → Renderer/Actor → 전방 카메라 및 QTimer 구조를 참고해 새롭게 구성했습니다. 기존 PID 트리/Picker 기능 자체는 이 버전에 포함하지 않았습니다.

## 1. Windows 실행 절차

ZIP 압축을 풀어 다음 폴더가 되도록 배치합니다.

```
D:\3dgrahpics\Autocomputergraphics2026\vtk\drive-vehicle-scc\CMakeLists.txt
```

VS 2022 x64 Native Tools Command Prompt에서:

```cmd
cd /d D:\3dgrahpics\Autocomputergraphics2026\vtk\drive-vehicle-scc
code -n .
```

`CMakePresets.json`의 Qt 및 VTK 설치 경로를 실제 환경에 맞게 확인합니다. 현재 기본값은 `D:/dev/Qt/6.12.0/msvc2022_64`, `D:/dev/VTK/vtk-install`입니다. VTK는 Qt6 GUI support를 포함해 RelWithDebInfo 구성으로 설치되어 있어야 합니다. Ninja 및 CMake 3.25 이상 필요. Qt의 OpenGLWidgets 모듈이 설치되어 있어야 합니다.

VS Code의 CMake Tools에서 다음 순서로 실행합니다.

1. CMake: Select Configure Preset / x64 RelWithDebInfo
2. CMake: Delete Cache and Reconfigure
3. CMake: Build
4. CMake: Set Launch Target / **DriveVehicleSCC** (scc_batch, scc_tests가 아닙니다.)
5. CMake: Run Without Debugging

CMD에서 직접 빌드 및 실행하는 방법:

```cmd
cmake --preset x64-relwithdebinfo
cmake --build --preset build-relwithdebinfo --parallel 4
set "PATH=D:\dev\VTK\vtk-install\bin;D:\dev\Qt\6.12.0\msvc2022_64\bin;%PATH%"
out\build\x64-relwithdebinfo\DriveVehicleSCC.exe
```

DLL 또는 Qt platform plugin 오류 시 위 PATH와 Qt bin에 `platforms\qwindows.dll`이 있는지 확인합니다. VTK 설치가 Release라면 x64 Release preset으로 빌드 구성을 맞추세요. 이전 Cube 프로젝트의 out/build 파일을 복사하지 마세요.

## 2. GUI 사용법

- 시작 전 Scenario / Road / SCC / Gas-Brake / Body-Wheel / Powertrain / Brake / Tire / Run 탭에서 Value 셀을 더블클릭해 수정합니다.
- Scenario의 `lead_enabled=0`은 선행차 없는 Cruise 시험입니다. `profile_type=0`은 가속도 프로파일, `1`은 속도 프로파일입니다. **Edit lead profile (table)**에서 시간과 값을 추가/삭제할 수 있습니다. 첫 행은 0초, 시간은 오름차순입니다.
- 가속도 프로파일에서는 `lead_speed_kmh`를 초기속도로 사용합니다. 속도 프로파일에서는 0초의 속도가 유일한 초기속도이며 `lead_speed_kmh`는 사용하지 않습니다. 마지막 시점 이후 마지막 명령/속도를 유지합니다.
- **Apply + Reset**: 입력값을 검증한 뒤 하나의 새 Config로 전체 시뮬레이션을 초기화합니다. 실행 중 설정 편집, 적용을 막습니다. 변경된 값은 Apply 이전에는 계산에 적용되지 않습니다.
- Start / Resume, Pause, Reset, 0.5~10x 속도, Fast 실행. Reset 또는 Apply시 기존 기록이 있으면 이전 시험으로 자동 보존하고, Keep run으로 현재 결과를 직접 보존할 수도 있습니다. 이전 시험은 그래프에 점선으로 중첩됩니다.
- Follow ego / Road overview / Wireframe / Front view: 그래픽 표시 기능이며 SCC에 카메라 입력을 사용하지 않습니다.
- Save CSV + config: 실제 적용된 설정을 CSV 옆의 `.cfg`에 함께 저장. 편집 중인 미적용 설정과 구분합니다. Load/Save config는 설정 재사용.
- 모든 차량 위치는 전방 범퍼 기준이며 0~도로 길이의 종방향 s 좌표입니다. 기본 차량 동일 길이 적용. 차량 간격은 lead front - ego front - vehicle length.
- 내부 단위 SI, GUI 속도 항목 `_kmh`는 km/h. 토크 Nm, 각속도 rad/s, RPM은 명시. VTK 좌표는 -X 방향 전진. 도로 경사값은 동역학에는 반영되지만 3D 도로는 평면으로 표시합니다.
- 종료: 설정 시간, 자차/선행차 전방범퍼의 도로 끝 도달, 충돌, 수치 오류.

## 3. 모듈 구성

| 파일 | 역할 |
|---|---|
| `src/Config.*` | 단일 cfg 파싱, 검증, 질량 유도 및 저장 |
| `src/Controller.*` | SCC 상태 전이 및 Gas/Brake PI, 필터 |
| `src/Vehicle.*` | 엔진/토크 컨버터/변속기/브레이크/4휠/타이어/차체 종방향 동역학 |
| `src/Simulation.*` | 고정스텝, 선행차 프로파일, Ground Truth, 기록, KPI |
| `src/Scene.*` | VTK 도로, 코나 근사 형상, 4륜 회전, 카메라 |
| `src/MainWindow.*` | GUI, 단일 설정 편집, 실행/초기화/저장/비교 |
| `src/PlotWidget.*` | Qt QPainter 실시간 그래프 (Qt Charts 불필요) |
| `src/cli.cpp` | GUI 없는 배치 시뮬레이션 |
| `tests/core_tests.cpp` | 핵심 계산부 검증 |
| `config/default.cfg` | 유일한 기본 설정 원본 (CMake가 실행 디렉터리로 복사) |
| `reference/` | 사용자가 제공한 차량/타이어 원본 자료; 계산 시 직접 읽지 않음 |
| `results/` | 실제 C++ 기본 시험 결과 CSV, 테스트 요약 |

`Config`는 실행 시작 시 복사되어 하나의 고정된 시험 설정으로 사용됩니다. `VehicleDynamics`만 자차 상태를 갱신하고, `Simulation`은 시계열/선행차/제어 주기를 관리합니다. `Scene`은 상태를 읽어 표시만 합니다. SCC 출력에 별도의 가속도 지연 및 제한을 추가 적용하지 않습니다. 1 ms 물리 스텝, 10 ms 제어스텝 (ZOH), 기본 20 ms 표시 목표. GUI 스케줄은 hard real-time을 보장하지 않습니다. 동일 설정의 계산 결과는 렌더링 배속과 분리됩니다.

## 4. 원본 파일에서 확인한 제어기

`Santafe_Control_Radar_mil.slx` 압축 내부 XML 기준으로 수동 이식:

- `simulink/stateflow/chart_719.xml`: 활성 Longitudinal Planning, safety_gap=13, acc_tau=1.3, 전방 객체 범위 100 m. `chart_544.xml`은 비활성 Planning1 (1.5 m)로 제외. 직선 주행만 이식, 신호등/LC/Stop_Info는 제외. RDset = Vtarget * time_gap + safety_gap. 거리/속도의 원본 측정 기준과 실제 센서 장착 위치가 다를 수 있으므로 이 버전은 범퍼 간격으로 정의.
- `simulink/stateflow/chart_1053.xml`: Cruise/Follow.runmode/Follow.stopmode/AEB. AEB는 ACC의 외부 상태로, 독립적인 종료 조건을 적용. 최초 Cruise. 상태 진입/전환 조건을 C++로 옮겼으며, 실제 Stateflow 이벤트/샘플 실행 순서와 동일한지는 MATLAB에서 별도 검증 필요.
- `simulink/systems/system_56130.xml`, `system_56143.xml`: K_RD=4.5*0.05, K_RV=-0.922, 20 km/h 미만에서 각각 [2,1], [0.05,1] 선형 보정. 20 km/h 이상 고정.
- `system_56116.xml`: Dead Zone [-0.05,0.05], 최종 Saturation [-3.99,1.99]. 주석 처리된 별도 출력 필터 제외. AEB raw=-6, 최종 -3.99. 별도 비상 제동 우회 없음.
- `system_57985.xml`, `system_58208.xml`: 활성 Tx/Subsystem만 적용, 비활성 AccelCtrl/AccelCtrl1 제외. (ades-ax)/9.81, P=5.3, I=3, anti-windup=1, saturation [-1,1], H(z)=0.064493/(z-0.935507), Dead Zone [-0.1,0.05], 속도 <=0.1 m/s 상승 에지 적분기 reset. Forward Euler 적분기 default로 해석. Strictly proper 이산 필터는 한 샘플 상태 지연 포함. |deadzone| 부호 분리.
- SCC의 원본 TTC = abs(RD/(Vtarget-Vego))와 결과 KPI의 closing-only TTC는 구분합니다.
- 제어기와 CarMaker 간 rate transition/I/O 샘플 지연의 완전 일치는 검증되지 않았습니다. 코드는 독립 C++ 모델이며 Simulink 또는 MATLAB을 실행하지 않습니다.

## 5. 차량 모델과 추정값

차량 데이터셋 `KMU_kona_2026_4`에서 차체 1217.8 kg, 전후 휠 캐리어 및 휠 질량을 합산한 1400.028 kg 사용. 적재 질량 0 kg. 전체 질량은 독립적으로 입력하지 않고 자동 계산합니다.

- 엔진: FullLoadPower/DragPower 원본 표 선형보간. 표 수치는 최대 토크 247 Nm와 일치하므로 토크로 해석; 가속페달 exponent 0.8. 엔진 회전 관성, 아이들 RPM 반영.
- 파워트레인: 전륜 구동, 6단 기어비, 종감속비 3.055, ShiftCtrl 표와 지연. 컨버터 맵 `k_E`, `mue`를 이용한 `(k_E * rpm)^2`의 추정 법칙; 오버런 및 고속 결합은 근사 점성 커플링. 실제 CarMaker LockUp/idle/shift ECU 및 관성 분배, 엔진 start logic은 완전히 복제하지 않음. 변속 중 토크 0.65 배, 결합/아이들 보정은 구현상의 임시 추정.
- 제동: pedalForce 500, pressure gain 0.4, 응답지연 .08s, build-up .22s, 전륜 8.25/후륜 4.125 압력-토크 변환을 사용. Hyd 파라미터의 단위를 압력과 토크의 일관된 모델 단위로 해석한 추정 모델. ABS 미구현(원본 NoController). 정지 상태의 회전방향 반전 방지. 경사 후진 및 정적 접촉력의 완전 모델은 제외.
- 차체: 4개 종힘 합 - 공기저항 - 구름저항 - 경사저항. 전후 하중 이동은 준정적 근사, 좌우 균등. Pitch/Heave/Roll/서스펜션 동역학 계산 없음. 휠 동역학 개별 적용.
- RTTire: `KinRollRadius=.31718`, `NomRadius=.326`, `NomWidth=.205`, `LongFrc.Length=.05` 사용. `RollResist.Factor=.0214`는 이 버전에서 Crr로 근사. RTTire `TrqLoad`의 정확한 단위/함수 미확인. Magic Formula B=10, C=1.65, E=.97은 **추정값**. D=road.mu * Fz, 타이어 힘 relaxation, 저속 regularization/회전방향 한계 적용. BIN 포맷을 검증하지 못하여 바이너리 lookup table을 실제로 사용하지 않습니다. 원본 BIN은 참고 자료로 보존. 수직 강성/댐핑은 수직 운동 모델이 제외되었으므로 미사용.
- 본 모델은 SCC 튜닝용 연구 프로토타입이며 실차 제어 명령을 송신하지 않습니다. CarMaker Compact Car 및 코나 실차와 응답 동등성을 보장하지 않습니다. 특히 변속, 급제동, 정차, 저마찰 및 고슬립에서 보정이 필요합니다. 저속 휠 힘 계산은 수치 안정화를 포함한 근사이며 강한 역방향 접촉/마찰 상태는 범위 외입니다.

## 6. 테스트 및 배치 실행

GUI 의존성이 없는 계산부 테스트 (Linux/Windows 공통):

```cmd
cmake -S . -B out/core -DSCC_BUILD_GUI=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build out/core --config Release
ctest --test-dir out/core -C Release --output-on-failure
```

VS 2022 Native Tools + Ninja 사용 시 위 configure 명령에 `-G Ninja`를 추가하면 단일 구성으로 빌드됩니다. Windows GUI preset을 이미 빌드한 경우:

```cmd
out\build\x64-relwithdebinfo\scc_batch.exe config\default.cfg test.csv
ctest --test-dir out\build\x64-relwithdebinfo --output-on-failure
```

검증 환경: Linux g++ C++17 + CMake, GUI 없이 컴파일 및 CTest 통과. 테스트는 질량, 기본 SCC 모드, AEB cap, 저속 Gain, PI 필터, 가스/브레이크 배타성, 재실행 동일성, 정차 출발 및 설정 검증을 포함합니다. 기본 30초 시나리오 CSV는 실제 계산 결과입니다. `Max |jerk|`는 저장된 10 ms 가속도의 차분이며 필터를 임의 추가하지 않아 과도응답에서 큰 값이 포함될 수 있습니다. 결과 비교는 원본 Simulink/CarMaker와 비교한 검증이 아닙니다.

**Windows Qt/VTK GUI 전체 빌드/실행은 아직 검증되지 않았습니다.** 사용자 환경에서 최초 Configure/Build 후 컴파일 오류와 화면 동작을 확인해야 합니다. 원본 SLX의 수치적 동등성, 차량 응답 동등성도 이후 과제로 남아 있습니다.

원본 그래픽스 예제: https://github.com/kevindskim/Autocomputergraphics2026/tree/main/vtk/drive-vehicle

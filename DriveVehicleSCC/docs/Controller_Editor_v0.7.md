# v0.7 Controller Editor 및 통합 GUI 가이드

## 1. 목적과 범위
기존 차량 동역학, VTK 렌더링, 시험 아카이브는 유지한다. 기존 C++ SCC/PI 모드를 기본으로 제공하고 사용자가 상위 또는 하위 제어기 계산을 그래프로 선택하여 대체할 수 있다. GUI는 Qt Widgets / QGraphicsScene / QGraphicsView이며 VTK는 차량·도로·3D 분석에 사용한다.

## 2. 메인 화면
기본 화면은 3D 주행과 4개 대표 플롯이다. 설정 Dock, Camera & Graphics 툴바, Signals / Runs 패널은 초기에는 숨겨진다. 기존 기능은 아래 메뉴에서 접근한다.

| 목적 | 조작 |
|---|---|
| 시뮬레이션 실행 | Start / Resume, Pause, Reset, 배속 |
| 차량·도로·제어기 파라미터 | Setup 버튼, 설정 분류 선택 |
| 모델 구조 편집 | Controller Editor 버튼 또는 Setup 메뉴 |
| 변경 적용 | Apply + Reset |
| 시험 저장/비교/자동 스윕 | Tests → Test Manager, Keep run, Clear comparison, Save CSV + config |
| 카메라 및 그래픽 | View → Camera & Graphics, Graphics Settings, Reset camera |
| 화면 종류 | View → Overview, 3D driving only, Plots only |
| 신호/비교 시험 관리 | 플롯의 Signals / Runs 버튼 |
| 플롯 구성 | Layout → Overview 4 plots / Default 6 plots / Save layout / Load layout |
| 3D 시험 분석 | Analysis → 3D Run Analysis |
| 설정 파일 | File → Full configuration / Vehicle / Controller / Scenario |

상태 표시줄의 Upper/Lower Native 또는 Block은 **현재 적용된** 계산 방식이다. 편집 중에는 활성 시험이 바뀌지 않는다.

## 3. 첫 블록 시험
1. Pause 또는 Reset 상태에서 Controller Editor를 연다.
2. Upper / desired acceleration 탭에서 Editable SCC를 선택하고 Use block model for this stage를 체크한다.
3. Lower / Gas-Brake 탭에서도 Original PI와 해당 체크박스를 선택한다.
4. Validate로 연결과 파라미터를 확인한다. Apply model to setup을 클릭한다.
5. 메인 화면에서 Apply + Reset 후 Start / Resume를 누른다.
6. 기본 조건에서는 기존 C++ 제어기의 결과와 동일하다. 비교 시험을 보존하려면 Tests의 Keep run 또는 Test Manager를 사용한다.
7. Native 방식으로 복귀하려면 Editor에서 해당 단계의 체크를 해제하고 다시 Apply model to setup, Apply + Reset 한다.

## 4. 편집기 조작
- 좌측 Block Library 검색, 더블클릭 또는 Canvas로 드래그하여 배치한다.
- 노드를 드래그하여 이동한다. 파란 출력 포트에서 주황 입력 포트로 드래그해 연결한다. 이미 연결된 입력에 다시 연결하면 기존 연결을 대체한다. 출력은 여러 입력으로 연결할 수 있다.
- 블록 선택 후 우측 속성에서 key, a, b를 설정하고 Apply block properties를 누른다. 입력 연결선 또는 블록 선택 후 삭제할 수 있다.
- Fit은 전체 모델 보기, 마우스 휠은 확대/축소, 스크롤바는 화면 이동에 사용한다.
- New blank는 빈 모델을 만든다. Upper는 Native pass-through / Editable SCC, Lower는 Original PI 템플릿을 제공한다.
- Open, Save, Save As는 .sccmodel 파일을 관리한다. Validate는 실행 구조 오류를 확인한다. 모델 적용 후 반드시 메인 화면에서 Apply + Reset한다.

## 5. 블록 라이브러리 (28종)
| 분류 | 블록 | 설명 |
|---|---|---|
| Sources | Input, Parameter, Constant, Step, Ramp | 차량 신호, 설정 키 참조, 상수, 시간 기반 입력 |
| Math | Sum, Subtract, Product, Divide, Gain, Abs, Min, Max | 스칼라 연산 |
| Nonlinear | Saturation, DeadZone, Clamp, DeadZoneVar | 상수/신호 기반 범위 및 불감대 |
| State | Delay, Integrator, ResetIntegrator, Filter | 이산 상태 출력 및 다음 스텝 갱신 |
| Logic | Greater, Less, And, Or, Not, Switch | 비교, 논리, 분기 |
| Sink | Output | 지정된 역할에 연결 |

세부 포트 및 a/b 의미는 ControllerGraph.cpp의 blockSpec / 실행 구현과 편집기 설명을 참조한다. Filter의 상태는 초기 0이며 y[k+1]=a*y[k]+b*u[k] (a,b는 입력 포트). 상태 출력은 갱신 전 값이다. ResetIntegrator는 기존 PI의 정차 진입 시 초기화 규칙을 따른다. 모델은 스칼라, 단일 제어기 주기이며 차량 물리 계산 주기와 분리된다.

## 6. 입출력 및 모델 실행
입력은 SI 단위이다(속도 m/s, 가속도 m/s², 거리 m, 시간 s). time, dt, ego_v, ego_a, lead_v, rd, rv, valid, rd_set, mode, cruise_ax, follow_ax를 사용한다. Upper에는 native_ax, Lower에는 desired_ax를 추가로 사용한다. Parameter는 현재 전체 Config의 숫자 키를 참조한다.
- Upper 필수 Output: desired. Native SCC의 상태 판단(Cruise/Follow/Stop/AEB)은 계속 실행된다. Cruise/Follow 계산은 상위 그래프로 대체할 수 있으나 Stop/AEB의 기존 목표 가속도는 유지하고 상위 출력은 SCC 설정 범위로 제한된다.
- Lower 필수 Output: command. 양수는 Gas, 음수는 Brake이며 각 정규화 범위 [0,1]로 제한된다. 기존 하위 PI 대신 그래프가 해당 명령을 결정한다. 따라서 비정상적인 하위 그래프에서 차량 안전 성능이 보장되는 것은 아니다.
- Lower 선택 Output: raw, saturated, filtered, integral. 기존 진단용 플롯에 연결된다. 출력이 정의되지 않으면 해당 진단값은 0으로 기록된다.
- SCC 기존 상태 및 진단 필드는 Native 감독 로직 기준이며 실제 적용 목표 가속도는 desired에 기록된다. 사용자 정의 내부 블록별 신호 기록은 향후 개발 대상이다.

GraphEngine은 입력 포트, ID, 출력 역할, 파라미터, 순환 연결을 검증하고 직접 전달 경로를 위상 정렬한다. 상태 블록 출력과 다음 상태를 분리한다. 상태 없는 순환(Algebraic loop)을 지원하지 않고 오류로 처리한다. 나눗셈 0/비유한 연산을 검사한다. 시험 초기화 시 상태를 재설정한다. 원본 제어기 모드는 수정하지 않았다. 블록 모드 실행은 기존 제어기 주기(기본 10ms), 차량은 기존 물리 주기(기본 1ms)를 이용한다.

## 7. 저장 파일 및 자동 시험
.sccmodel은 SCCGRAPH1 텍스트 형식이다. stage, 노드 ID/유형/key/a/b/좌표, 입력 소스 ID를 기록한다. 그래프 자체는 참조 Parameter의 값 전체를 포함하지 않는다. 시험 재현에는 File → Controller → Save As 또는 전체 Config / Test Case / Run 저장을 사용한다. 그래프는 scc.graph / pedal.graph 키에 문자열로 내장되어 외부 모델 파일 경로 없이도 실행된다. 과거 Run은 당시 구조까지 보존한다. 기존 v0.6 설정 및 시험 파일은 v0.7에서 로드 가능하며, 새 그래프를 포함한 설정을 과거 실행 파일로 로드하는 것은 보장하지 않는다.

Batch Test는 케이스별 저장된 모델 구조를 사용한다. Kp/Ki Sweep은 기존 pedal.kp, pedal.ki가 command 출력에 연결된 Parameter 블록으로 참조될 때 지원한다. 임의 Gain 상수는 자동 변경하지 않는다. 해당 연결이 없는 모델은 스윕에서 거부한다. 모든 런은 독립 초기화된다.

| 제공 예제 | 목적 |
|---|---|
| config/models/Native_SCC_PassThrough.sccmodel | 기본 목표 가속도 전달 |
| config/models/Editable_SCC.sccmodel | Cruise/Follow 계산 및 제한 블록화 |
| config/models/Original_PI.sccmodel | 정규화, PI, anti-windup, reset, 필터 및 dead zone 재현 |
| config/models/PI_Feedforward_Example.sccmodel | 목표 가속도 비례 경로를 signed 명령에 추가하는 실험 예시(튜닝/안전 검증되지 않음) |
| config/models/graph_example.cfg | Native 전달 + Original PI |
| config/models/editable_scc_and_pi.cfg | Editable SCC + Original PI |
| config/models/pi_feedforward.cfg | Native 전달 + Feedforward 예제 |

전체 cfg 예제는 File → Full configuration → Open으로 불러온 후 Apply + Reset 한다. 구조 편집 후 파라미터 수정을 저장하려면 전체 Controller 설정과 모델 파일을 구분한다.

## 8. 개발자 구조
ControllerGraph.h/.cpp: 그래프 데이터, 노드 정의, 직렬화, Validator, 이산 실행기 및 템플릿.
ControllerEditor.h/.cpp: Qt 그래프 편집기, 모델 파일 및 설정 초안 연동.
Simulation.cpp/h: 기존 제어기 스케줄 안에서 선택적 그래프 실행, 안전 범위 제한 및 페달 전달.
Config.cpp / ConfigParts.cpp: 선택적 그래프 설정 검증, 저장·분리·병합.
TestManager.cpp / sweep_cli.cpp: 모델별 파라미터 참조 검증, 자동 시험.
MainWindow.cpp / PlotWorkspace.cpp: 목적별 메뉴, 선택적 패널 및 기본 레이아웃.

새 블록은 ControllerGraph의 포트/키/파라미터 정의와 검증, 직접 전달/상태 갱신 단계의 연산, GUI 라이브러리 및 단위 테스트를 함께 확장해야 한다.

## 9. 검증 및 제한
C++ headless 6개 자동 테스트 통과. 800스텝 기존 PI 비교 및 기본 30초 CSV 동일성 확인(원본/Native pass-through+PI/Editable SCC+PI). 변경된 feedforward 그래프는 서로 다른 시험 결과를 생성함. 블록 모델의 4개 Kp/Ki 스윕 완료. GUI 전체 Windows Qt6/VTK 9.7 통합 빌드는 현재 환경에 Qt6 C++ SDK가 없어 미검증 상태이다.

이번 버전은 이산 스칼라 제어기 편집 및 실행의 첫 구현이다. 계층 Subsystem, 사용자 Stateflow형 상태 전이 편집, 임의 수식/벡터/다중 제어 주기, 연속시간 solver, algebraic loop solver, 내부 개별 연결선 실시간 값/Scope/Signal Browser 자동 등록, 일반화된 블록별 Sweep, SLX import, 외부 DLL/FMU는 포함하지 않는다. 이러한 기능은 별도 단계에서 확장한다. 기존 시뮬레이션의 실차 물리 검증 범위가 확대된 것은 아니다.

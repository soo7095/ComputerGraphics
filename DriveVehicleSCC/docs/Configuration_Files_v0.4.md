# DriveVehicleSCC v0.4 — Configuration File Manager

## 1. 목적
차량, 제어기, 시나리오를 각각 파일로 저장하고 조합해 시험한다. v0.3의 단일 Config와 시험 아카이브는 유지한다. 차량·제어기·시나리오 파일은 계산에 직접 연결되는 별도 객체가 아니라, 편집 중인 하나의 Config를 구성하는 서로 겹치지 않는 설정 묶음이다.

## 2. 파일 형식 및 담당 영역
| 파일 | 담당 섹션 | 내용 |
|---|---|---|
| `.sccvehicle` | `vehicle`, `engine`, `brake`, `tire` | 질량, 형상, 휠, 엔진 토크 맵, 변속기, 토크 컨버터, 브레이크, 타이어 |
| `.scccontroller` | `scc`, `pedal` | SCC 모드 조건, LQR Gain, Time Gap, 목표 가속도 제한, Gas/Brake PI 및 필터 |
| `.sccscenario` | `road`, `scenario`, `run` | 도로 길이·폭·경사·마찰, 초기 위치·속도, 선행차 프로파일, 시험 시간 및 계산·렌더링 주기 |
| `.cfg` | 위 9개 섹션 전체 | 독립적인 전체 Config 스냅샷; v0.1~v0.3의 cfg와 호환 |
| `.scccase` | 전체 Config | Test Manager의 시험 조건 스냅샷 |
| `.sccrun` | 전체 Config + 기록 | 실제 적용 Config, 시계열, KPI와 시험 메타데이터 |

부분 파일은 사람이 읽을 수 있는 INI 형태의 텍스트이다. 확장자 및 키 집합을 확인한다. 기존 cfg에서 임의로 일부 키만 복사한 파일은 반드시 해당 묶음의 모든 키가 있어야 한다. 기본 제공 파일은 `config/Kona_1400kg.sccvehicle`, `config/SCC_default.scccontroller`, `config/Lead_Deceleration.sccscenario`이다. 예제는 default.cfg와 동일한 값이다.

## 3. 화면 사용법
상단 File 메뉴 또는 Configuration 창 하단의 범위 선택 상자에서 Full configuration, Vehicle, Controller, Scenario / run 중 하나를 선택한다.

| 명령 | 기능 |
|---|---|
| New / defaults | 선택 범위를 시작 시 읽은 기본 설정으로 초기화하고 기존 파일 연결 해제 |
| Open... | 선택 범위 파일을 읽고 해당 범위만 교체; 나머지 범위 유지 |
| Save | 선택 범위에 연결된 파일에 저장; 연결되지 않았다면 Save As 방식 |
| Save As... | 새 이름·경로에 저장하고 이후 Save의 대상 변경; 기존 파일은 그대로 유지 |
| Apply + Reset | GUI에 편집된 전체 Config로 시뮬레이션 재초기화; 파일 쓰기는 하지 않음 |

전체 설정 단축키: Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Shift+S. 부분 설정은 해당 메뉴 또는 선택 상자에서 조작한다. 선택된 파일의 연결 경로와 `*`(해당 문서의 마지막 저장/로드 스냅샷과 값이 다름)를 표시한다. 전체 창 제목의 `*`는 어떤 저장 스냅샷에서도 보존되지 않은 변경이 있을 때 표시한다. 전체 cfg 저장은 부분 파일을 자동 덮어쓰지 않는다. 전체 cfg 열기/기본값 초기화 및 Test Manager의 조건 복원은 기존 부분 파일 연결을 해제한다. 실행 중 파일 편집·변경은 제한된다. New/Open/종료 시 보존되지 않은 편집이 있으면 Save/Discard/Cancel을 선택할 수 있다. Save As 덮어쓰기 및 연결 파일의 외부 변경에 대한 확인 절차를 제공한다.

### 예: 하나의 차량으로 여러 제어기 비교
1. Vehicle을 선택하고 `Kona_1400kg.sccvehicle`을 Open한다.
2. Controller에서 `SCC_default.scccontroller`를 Open한다. Kp, Ki를 변경한다. Save As에서 `Kp3p5_Ki3.scccontroller` 등을 저장한다.
3. Scenario / run에서 `Lead_Deceleration.sccscenario`를 Open한다. 도로 길이, 초기 거리 또는 선행차 프로파일을 변경하고 Save As로 시나리오를 복제할 수 있다.
4. Apply + Reset을 누르고 Start한다. 다른 제어기 파일만 열어 4단계를 반복하면 나머지 조건이 유지된다.
5. 전체 조건을 한 번에 다시 사용하려면 Full configuration → Save As에서 `Kona_Following.cfg`를 저장한다.

### 기존 v0.3 설정을 분리하는 방법
1. Full configuration → Open에서 이전에 저장한 `.cfg`를 선택한다.
2. Vehicle → Save As, Controller → Save As, Scenario / run → Save As를 각각 실행한다.
3. 이후 개별 파일을 재사용할 수 있다. 기존 cfg, case, run은 덮어쓰지 않아도 된다.

## 4. Test Manager와의 관계
- Save case as... (이전 New from GUI): 현재 GUI 전체 조건을 새로운 시험 Case로 저장하고 해당 그룹을 선택한다.
- Save case: 선택한 기존 Case의 조건만 현재 GUI 전체 조건으로 갱신한다. 확인을 거친다. 저장된 기존 Run과 Baseline은 유지한다.
- Duplicate: 저장되어 있는 Case 조건 자체를 새 이름으로 복제한다(현재 GUI의 미적용 편집과 무관).
- Load case / Restore parameters: 전체 편집 상태를 복원하고 부분 파일 연결을 해제한다. Apply + Reset을 별도로 실행한다. 기존 미저장 편집의 보존/취소 선택을 제공한다.
- 시험별 아카이브에는 외부 파일 경로 대신 실제 적용된 전체 설정값이 들어간다. 따라서 이후 차량 또는 제어기 파일을 수정해도 과거 기록이나 해당 Gain 기준선이 변하지 않는다.

## 5. 검증 및 개발자 참고
`ConfigParts.{h,cpp}`: 범위 분류, 키의 정확한 분할, 스키마 검사, 추출·합성, 텍스트 직렬화, 저장 스냅샷 추적을 담당한다. `Config::read/write`는 기존 파서를 스트림에 재사용한다. `MainWindow`는 GUI 파일 경로 및 파일 선택·저장·복원 상태만 관리한다. `QSaveFile`로 저장하고, 성공 이후에만 경로와 저장 기준 상태를 업데이트한다.

설정 파일 열기는 현재 GUI의 원본을 변경하기 전에 임시 전체 Config에서 스키마와 `Config::validate()`를 검사한다. 잘못된 파일·누락·추가 키·중복 키를 거부한다. 예를 들어 차량 폭보다 도로 폭이 좁으면 그 조합을 열 수 없다. 다른 범위에 잘못된 미적용 값이 있으면 전체 유효성 검사에 실패할 수 있으므로 수정 후 저장 또는 불러오기한다. 부분 파일의 형식은 현재 키 스키마에 종속된다.

시뮬레이션은 기존과 같이 Apply + Reset의 전체 Config만 사용한다. 부분 문서의 저장과 전체 스냅샷, 현재 적용된 Config는 서로 구분된다. 부분 파일은 실제 차량 모델 알고리즘 파일(DLL, SLX, CarMaker 파일)을 교체하는 기능은 아니며, 동일 모델 구조의 파라미터를 교체한다. 세 파일을 참조하는 별도 프로젝트 manifest는 추가하지 않았다. 필요하면 전체 cfg 혹은 Test Case로 조합을 저장한다.

코어 테스트: `scc_config_tests`는 전체 키 분할의 완전성과 상호 배타성, 독립 로드 및 보존, 잘못된 스키마 거부, 범위 간 교차 조건 검사, 스냅샷 추적, 예제와 기본 cfg의 동일성 등을 검증한다. Windows Qt/VTK GUI 실제 컴파일과 파일 대화상자 및 단축키 조작은 사용자 환경에서 확인해야 한다.

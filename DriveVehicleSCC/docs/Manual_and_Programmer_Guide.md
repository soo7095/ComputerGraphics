## v0.10 lateral dynamics addition

Refer to `docs/Lateral_Dynamics_v0.10.md`. Steering actuator, 2-DOF bicycle lateral dynamics, yaw and XY pose, path-following demo, new Signal Browser signals, CSV columns and v2 run archive. Lateral OFF by default preserves old longitudinal behavior.

---

# v0.8 Graphics Lab addendum

v0.8 adds a dedicated graphics rendering comparison window and makes no changes to the simulation's numerical integration, SCC architecture, 3D Run Analysis or test archive. From the main GUI select **Graphics Lab** or **View → Graphics Lab**. For a step-by-step graphics demonstration, technical architecture, screenshots, and caveats, see [`Graphics_Lab_v0.8.md`](Graphics_Lab_v0.8.md).

---

# DriveVehicleSCC
## User Manual & Programmer Guide
**Version 0.7 | KMU Kona longitudinal vehicle simulator**

Qt 6 · VTK · C++17 · MSVC 2022

본 문서는 300 m 직선 도로에서 SCC 및 Gas/Brake 제어기를 독립 실행하고, 물리 기반 종방향 차량 모델의 응답을 분석하는 프로그램의 사용 및 개발 지침이다. v0.2는 v0.1 계산부를 유지하면서 사용자 정의 플롯, 신호 탐색, 시험 비교 및 기록 재생을 추가한 버전이다. v0.3은 이를 유지하며 Test Manager, 시험 영구 저장 및 자동 반복시험을 추가한다. v0.4는 차량·제어기·시나리오 독립 설정 파일, Save/Save As 및 안전한 파일 관리를 추가한다. v0.5는 VTK 그래픽 및 Test Manager KPI 수치 정렬을 추가한다.

> **v0.7 최신 안내:** GUI 메뉴 위치 및 Controller Editor 사용 절차는 문서 마지막의 v0.7 부록을 우선 참조한다. 기존 버전 설명은 기능 참조용으로 유지한다.

### 문서 구성
| 장 | 주요 내용 |
|---|---|
| 1 | 설치, 빌드, 실행 |
| 2 | GUI 및 시험 실행 절차 |
| 3 | 선행차 프로파일 및 SCC 시험 |
| 4 | 플롯 레이아웃과 Signal Browser |
| 5 | 그래프 분석, 시험 비교, 기록 재생 |
| 6 | 설정 파일 및 파라미터 참조 |
| 7 | 프로그램 구조 및 시뮬레이션 실행 순서 |
| 8 | SCC/Gas/Brake 제어 모델 |
| 9 | 차량 동역학 및 VTK 구현 |
| 10 | 신호 추가, 확장 및 검증 |
| 11 | Test Manager 및 시험 자동화 |
| 12 | 독립 설정 파일 및 기본 파일 관리 (v0.4) |
| 13 | VTK Graphics Settings, 카메라 및 KPI 정렬 (v0.5) |
| 부록 | Signal Catalog (87개) |

**검증 범위:** Linux에서 GUI 없는 C++17 코어 빌드, 기존 및 추가 자동 테스트 통과, v0.1/v0.2 기본 CSV와 완전 일치, 아카이브 87개 신호 복원 및 35회 자동 sweep 검증. Windows Qt/VTK GUI는 소스 구현 완료 상태이며 실제 컴파일 및 화면 조작 검증은 사용자 환경에서 필요하다. CarMaker 및 Simulink 원본과의 수치적 동등성 검증은 별도 과제이다.

---PAGE---
# 1. 설치 및 실행
## 1.1 요구 환경
| 항목 | 요구 사항 |
|---|---|
| 컴파일러 | Visual Studio 2022 MSVC x64 |
| GUI | Qt6 Widgets, OpenGL, OpenGLWidgets |
| 렌더링 | Qt6 지원 VTK (GUISupportQt 포함) |
| 빌드 | CMake 3.25 이상, Ninja, VS Code CMake Tools |
| 독립 실행 | MATLAB, Simulink, CarMaker 실행 불필요 |

## 1.2 기존 프로젝트에서 업데이트
기존 v0.2와 원본 drive-vehicle을 보존한다. 기존 GUI에서 Save config로 사용자 설정을 별도 파일에 저장한 뒤 ZIP을 별도 폴더에 해제한다. v0.3의 default.cfg는 기존 v0.1 배포본 기본값이며 사용자가 로컬에서 변경한 값은 포함하지 않는다. v0.1/v0.2 cfg는 동일한 키 구조를 사용하므로 Load config → Apply + Reset으로 재사용한다. 기존 out/build는 복사하지 않는다.

```cmd
cd /d D:\3dgrahpics\Autocomputergraphics2026\vtk\drive-vehicle-scc
code -n .
```

VS Code에서 Select Configure Preset → x64 RelWithDebInfo → Delete Cache and Reconfigure → Build → Set Launch Target (DriveVehicleSCC) → Run Without Debugging 순서로 실행한다.

## 1.3 CMD 빌드 및 실행
```cmd
cmake --preset x64-relwithdebinfo
cmake --build --preset build-relwithdebinfo --parallel 4
set "PATH=D:\dev\VTK\vtk-install\bin;D:\dev\Qt\6.12.0\msvc2022_64\bin;%PATH%"
out\build\x64-relwithdebinfo\DriveVehicleSCC.exe
```

CMakePresets.json의 CMAKE_PREFIX_PATH와 PATH를 설치 경로에 맞게 수정한다. VTK가 Release로 설치된 경우 x64-release/build-release 프리셋을 사용한다. DLL 또는 Qt platform plugin 오류는 VTK bin, Qt bin 및 Qt plugins/platforms/qwindows.dll 경로를 확인한다.

---PAGE---
# 2. 기본 GUI 및 시험 운용
## 2.1 화면의 기능 영역
| 영역 | 기능 |
|---|---|
| Simulation toolbar | Start / Resume, Pause, Reset, 배속, Keep run, Clear comparison, Save CSV + config |
| View toolbar | Follow ego, Road overview, Wireframe, Front view |
| Configuration dock | Scenario, Road, SCC, Gas/Brake, Body/Wheel, Powertrain, Brake, Tire, Run 탭 |
| 3D View | 도로, 자차, 선행차, 4륜 회전, 전방 카메라 인셋 |
| 상태 표시줄 | 시각, 속도, RD, SCC 모드, 가속도, Gas/Brake, RPM, Gear 및 KPI |
| Analysis workspace | Signal Browser, Run Manager, 사용자 정의 플롯, Review 슬라이더 |

## 2.2 시험 절차
1. Pause 상태에서 Value 셀을 더블클릭해 파라미터를 변경한다.
2. Apply + Reset을 눌러 유효성을 검사하고 새 시험을 초기화한다. 미적용 편집 상태에서는 Start를 사용할 수 없다.
3. Start / Resume으로 실행한다. Pause는 현재 상태를 유지하며 정지한다. 실행 배속은 0.5/1/2/5/10배 또는 Fast이다.
4. 결과를 확인한 뒤 Keep run으로 비교 시험을 보존하거나 Save CSV + config로 디스크에 저장한다.
5. Reset은 차량, SCC 상태, 적분기, 필터, 기어, 휠, 시간과 현재 시험 기록을 초기화한다. Auto keep on reset이 켜져 있으면 이전 기록은 Run Manager에 보존된다.

### 비교 데이터를 남기지 않는 시험
Auto keep on reset을 해제하고 Reset → Clear comparison을 실행한다. 현재 기록만 지워야 한다면 Reset을 사용한다. Clear comparison은 저장된 비교 시험만 제거한다.

### 종료 조건
설정된 run.duration 도달, 자차 또는 활성 선행차의 전방 범퍼가 도로 종점 도달, 충돌(RD ≤ 0), 수치 오류 중 하나가 발생하면 시험을 자동 종료한다. 300 m 도로에서 60 km/h는 약 18초 만에 300 m를 이동하므로 장시간 시험은 도로 길이와 초기 위치를 함께 고려한다.

---PAGE---
# 3. 선행차 및 SCC 시험 시나리오
## 3.1 초기조건과 좌표계
모든 위치는 도로 시작점부터 차량 전방 범퍼까지의 종방향 거리 s [m]이다. 두 차량은 동일한 vehicle.length를 사용한다. RD = lead_front − ego_front − vehicle.length, RV = lead_v − ego_v이다. 차량 동역학은 전진을 +s로, VTK는 −X로 표시한다. 내부 속도는 m/s이며 _kmh 설정과 플롯에서는 km/h로 변환한다.

## 3.2 프로파일 설정
| 설정 | 의미 |
|---|---|
| lead_enabled | 1: 선행차 존재, 0: Cruise 단독 시험 |
| profile_type = 0 | 시간[s] / 가속도[m/s²]의 구간 일정값 |
| profile_type = 1 | 시간[s] / 속도[km/h]의 선형 보간 |
| lead_speed_kmh | type 0에서만 초기 속도로 사용 |
| profile | 첫 행 t=0, 이후 오름차순. 세미콜론으로 행 구분 |

Edit lead profile (table) 버튼으로 행을 추가/삭제할 수 있다. 마지막 행 이후에는 마지막 명령을 유지한다. 가속도 방식은 속도를 적분하며 0 미만으로 내려가지 않는다. 속도 방식은 첫 행 값이 초기 속도이므로 lead_speed_kmh를 중복 적용하지 않는다.

### 예제 A — 선행차 감속 및 재가속
```ini
lead_speed_kmh=36
profile_type=0
profile=0 0; 5 -2; 8 0; 12 1; 16 0
```
0~5 s: 36 km/h 유지, 5~8 s: −2 m/s² 감속, 8~12 s: 14.4 km/h 유지, 12~16 s: +1 m/s² 가속, 이후 28.8 km/h 유지.

### 예제 B — 속도를 직접 설정
```ini
profile_type=1
profile=0 60; 5 60; 10 30; 15 30; 20 50; 25 50
```
60→30 km/h 감속 이후 50 km/h까지 재가속한다. 도로 종점이 먼저 도달하면 뒤쪽 이벤트는 실행되지 않는다.

---PAGE---
# 4. 사용자 정의 플롯
## 4.1 레이아웃 조작
| 조작 | 기능 |
|---|---|
| 제목 더블클릭 또는 [ ] | 선택 플롯만 분석 영역에 최대화 / 복원 |
| Plots only | VTK 화면과 Config dock을 숨겨 분석 영역 확대 |
| Esc | 최대화 및 Plots only 상태 복원 |
| 우클릭 → Open separate window | 별도 확대 대화창, Full screen / normal로 전체화면 전환 |
| + Plot / × | 빈 플롯 추가 / 해당 플롯 삭제 |
| 열 수 선택 | 1~4열, 최대 16개 플롯 |
| 경계선 드래그 | 행/열 크기 조절 |
| 제목 드래그 → 다른 플롯 | 플롯 위치 교환 |
| Default 6 plots | 기본 신호 및 배치로 복원 (시험 기록 유지) |

별도 확대창은 모달 뷰어이며 닫으면 해당 플롯의 신호 및 축 설정을 원래 플롯에 반영한다. 메인 창과 동시에 조작하는 독립 비모달 창은 아니다. 최대화 복원 시 기존 플롯의 신호와 축 범위, 가능한 경우 분할 크기를 유지한다.

## 4.2 Signal Browser
좌측 트리에서 검색어로 이름, ID, 분류, 단위를 검색한다. 원하는 신호를 플롯 중앙에 끌어다 놓으면 해당 신호가 추가된다. 플롯 좌우 가장자리 약 12 px에 놓으면 해당 플롯 앞/뒤에 새 플롯을 삽입한다. + Plot으로 빈 플롯을 먼저 생성해 넣어도 된다. 신호 더블클릭은 마지막 선택/호버한 플롯에 추가한다.

기본 66개 시계열 신호와 21개 설정값 참조 신호를 제공한다. Config / SCC, Config / Gas-Brake, Config / Vehicle & road의 참조선은 각 시험에서 적용된 설정값을 읽어 표시한다. 예를 들어 cfg.scc.ax_min, cfg.scc.ttc_threshold를 응답 그래프에 추가할 수 있다. 한 플롯은 최대 24개 신호와 두 종류 단위를 지원한다. 첫 단위는 왼쪽 Y축, 두 번째 단위는 오른쪽 Y축으로 배정되며 범례의 L/R로 구분한다. 세 번째 단위는 별도 플롯에 배치한다. 동일 신호는 중복 추가되지 않는다. 범례 클릭은 숨김/표시, 우클릭 Remove signal은 제거, Move signal to first axis/order는 표시 순서 및 축 기준 변경, Clear signals는 전체 신호 제거이다.

### 추천 튜닝 레이아웃
Velocity (ego.v, lead.v, scc.vset) / Gap (rel.rd, scc.rdset) / Ax (ego.a, scc.des, scc.raw) / Pedal (pedal.gas, pedal.brake) / Error (pedal.err) / Slip (wheel.FL.slip, wheel.FR.slip).

---PAGE---
# 5. 분석 및 시험 비교
## 5.1 그래프 분석 기능
| 기능 | 조작 및 의미 |
|---|---|
| Zoom | 그래프 영역에서 마우스 휠 |
| Pan | 그래프 영역을 좌우 드래그 |
| 구간 확대 | Shift + 드래그로 시간영역 선택 |
| Link X | 모든 플롯의 시간축 범위를 동기화 |
| Auto scale | 자동 X/Y 범위로 복원 (툴바: 전체, 우클릭: 개별) |
| Manual X / Y range | 우클릭에서 시간/좌우 Y축 범위 지정 |
| Cursor | 마우스 이동 시 시간 커서 공유, 가까운 기록 시점 값 표시 |
| Events | 현재 시험 SCC 모드 전환선 및 선행차 프로파일 이벤트선 |
| Visible interval statistics | 현재 표시 시간 구간의 min/max/mean/RMS/유효 표본 수 |
| Export plot PNG | 현재 플롯 이미지 저장 |
| Export plotted signals CSV | 현재 시간 범위, 표시 중인 Run, 구성된 신호를 long format으로 저장 |

NaN/Inf 신호는 플롯과 통계에서 제외한다. 구간 통계는 저장 표본의 산술 평균/RMS이며 시간 가중 통계는 아니다. 플롯은 긴 기록을 그릴 때 연속 신호를 일부 샘플링할 수 있지만 CSV 및 통계는 저장된 전체 표본을 사용한다. SCC mode, Gear 등은 계단 파형이다.

## 5.2 Run Manager
Keep run 또는 자동 보존으로 현재 기록과 그 시험에 실제 적용된 Config를 스냅샷으로 저장한다. 최대 50개 비교 시험, 동일 시험의 같은 길이 스냅샷은 중복 저장하지 않는다. 체크박스로 시험 표시 여부를 선택하고 Rename, Delete, Config, Clear all을 사용한다. Show current run으로 현재 시험도 숨길 수 있다. 현재는 실선, 비교는 점선/점/일점쇄선 스타일(3종 반복)이다. 색상은 신호 기준(8색 반복)이며 스타일과 Run 이름을 함께 확인한다.

Run Manager의 비교 기록은 메모리 사본이다. v0.3에서는 Test Manager가 별도로 전용 .sccrun에 시험 결과를 저장하고 Show selected in plots로 로드한다. 일반 CSV 직접 로드는 지원하지 않는다. 자세한 사용법은 11장을 참조한다.

---PAGE---
# 5.3 재생 및 레이아웃 저장
## Review current run
Pause 또는 시험 종료 후 Review 슬라이더를 움직이면 저장된 현재 시험의 시각에 맞춰 VTK 차량, 상태 표시, 시간 커서가 변경된다. Replay 1x는 약 10 ms 간격으로 저장된 기록을 20 ms 타이머에서 두 표본씩 진행한다. Pause replay로 중단하고 Return live로 최종 계산 상태의 표시로 돌아간다. Start / Resume 및 Reset은 재생을 종료한다. 재생은 과거 상태의 표시만 바꾸며 실제 동역학 및 SCC 상태를 되감거나 새로 적분하지 않는다. 저장 시험(archive)의 VTK 재생은 지원하지 않는다.

## 사용자 레이아웃 저장
Save layout / Load layout은 JSON 파일에 열 수, 플롯 순서, 제목, 신호 ID, 숨김 신호, X 범위, 수동 Y축 범위, Link X/Events 설정을 저장하고 복원한다. 구성 변경은 시뮬레이션 Config 및 결과에 영향을 주지 않는다. 분할선 픽셀 크기와 Run 자료는 JSON에 저장하지 않는다.

## 실제 튜닝 워크플로
1. 기본 파라미터로 시험 후 Keep run → Rename에서 Baseline으로 이름을 변경한다.
2. Pause → SCC 또는 Gas/Brake 탭의 Gain 수정 → Apply + Reset.
3. 동일한 초기조건/프로파일로 다시 실행하고 변경된 결과를 확인한다.
4. 가속도 추종 오차, Gas/Brake 전환, 모드 전환 시점, 최소 RD 등을 비교한다.
5. 동일 시간축에서 Shift+드래그로 관심 구간을 확대하고 구간 통계를 확인한다.
6. 결과 CSV, 적용 Config 및 레이아웃 JSON을 시험별 폴더에 저장한다.

### KPI 정의
| 항목 | 정의 |
|---|---|
| Min RD | 선행차 존재 시 전체 표본 중 최소 범퍼 간격 |
| RMSE RD | valid 표본의 (RD − RDset) RMS |
| Min TTC | RD>0, RV<0인 접근 표본의 최소 RD/(−RV) |
| Max decel | 실제 자차 가속도 최솟값 (초기 0 포함) |
| Max abs jerk | 기록 가속도를 시간차로 나눈 값의 최대 절댓값 |

SCC Chart의 TTC는 원본 로직과 같이 abs(RD/RV)이며 안전 평가용 closing-only TTC와 구분한다. 현재 제어기 튜닝용 지표는 실차 안전성 인증 기준이 아니다.

---PAGE---
# 6. Config 구조 및 파라미터
## 6.1 단일 설정 원본
config/default.cfg는 전체 설정의 유일한 기본 원본이다. GUI는 Config 키로 편집하고 Apply + Reset 시 검증된 새 Config를 적용한다. 계산 모듈은 적용된 설정만 읽는다. Save config는 편집중 설정, Save CSV + config는 실제 시험에 적용된 설정을 저장한다. 원본 CarMaker 파일과 RTTire 파일은 reference에 보존하되 실행 중 직접 파싱하지 않는다.

## 6.2 Run / Road / Scenario
| 키 | 기본값 | 기능 및 단위 |
|---|---|---|
| run.duration | 30 | 최대 시험 시간 [s] (≤600) |
| run.physics_dt | 0.001 | 물리 적분 [s] (≤0.001) |
| run.controller_dt | 0.01 | 제어 및 기록 주기 [s], 고정 |
| run.render_dt | 0.02 | 화면 갱신 목표 [s] |
| road.length | 300 | 도로 길이 [m] |
| road.width | 3.5 | 도로 폭 [m] |
| road.mu | 1 | 노면 마찰계수 (0.05~1.5) |
| road.grade_percent | 0 | 경사율 [%], ±15% |
| scenario.ego_front | 10 | 자차 전방 범퍼 [m] |
| scenario.lead_front | 50 | 선행차 전방 범퍼 [m] |
| scenario.ego_speed_kmh | 36 | 자차 초기속도 [km/h] |
| scenario.lead_speed_kmh | 36 | 가속도 프로파일 초기속도 [km/h] |
| scenario.lead_enabled | 1 | 선행차 활성 [0/1] |
| scenario.profile_type | 0 | 0=가속도, 1=속도 |
| scenario.profile | 0 0; 5 -2; 8 0; 12 1; 16 0 | 이벤트 목록 |

제어 및 렌더링 주기는 물리 주기의 정수배여야 한다. 선행차 활성 시 초기 차간거리는 양수이며 자차, 선행차 전방 위치는 도로 끝보다 작아야 한다. 도로 폭은 차량 폭 이상이어야 한다. 경사는 물리 계산에만 반영하고 VTK 도로는 평면으로 표시한다.

---PAGE---
# 6.3 SCC 및 Gas/Brake 파라미터
| SCC 키 (scc.) | 기본값 | 기능 |
|---|---|---|
| set_speed_kmh | 60 | 설정속도 [km/h] |
| safety_gap / time_gap | 13 / 1.3 | 목표 차간거리 상수[m] / 시간[s] |
| krd / krv | 0.225 / -0.922 | 거리 / 상대속도 Gain |
| low_speed_kmh | 20 | 저속 Gain 보간 상한[km/h] |
| krd_low_multiplier / krv_low_multiplier | 2 / 0.05 | 0 km/h에서 Gain 배수 |
| cruise_gain / cruise_min_speed | 4 / 5 | Cruise Gain / 분모 속도 하한[m/s] |
| cruise_stop_speed | 0.5 | 설정속도 0에서 정지 판단[m/s] |
| rd_lower / rd_upper | 80 / 80 | Follow 진입·탈출 거리[m] |
| object_range / ttc_threshold | 100 / 3 | 대상 유효거리[m] / TTC[s] |
| stop_ax / aeb_ax | -1 / -6 | 원시 정지·AEB 가속도[m/s²] |
| stop_gap / stop_target_speed / stop_ego_speed | 10 / 0.1 / 0.5 | Stop 판단 거리·속도[m, m/s] |
| restart_target_speed / restart_gap | 1 / 30 | Follow 재진입 속도·거리 |
| aeb_entry_front / aeb_stop_gap / aeb_restart_gap | 1.5 / 5 / 6 | AEB 진입/탈출 거리[m] |
| dead_low / dead_high | -0.05 / 0.05 | 가속도 Dead Zone[m/s²] |
| ax_min / ax_max | -3.99 / 1.99 | 최종 가속도 제한[m/s²] |

| Gas/Brake 키 (pedal.) | 기본값 | 기능 |
|---|---|---|
| kp / ki / aw | 5.3 / 3 / 1 | PI 및 Anti-windup 계수 |
| filter_b / filter_a | 0.064493 / 0.935507 | 이산 전달함수 b/(z−a) |
| dead_low / dead_high | -0.1 / 0.05 | 페달 출력 Dead Zone |
| reset_speed | 0.1 | 적분 초기화 조건[m/s] |
| output_min / output_max | -1 / 1 | PI 포화 하한·상한 |

SCC ax_min은 −3.99보다 낮게 설정할 수 없다. 새 Gain은 반드시 Apply + Reset으로 적용한다. 제어기의 단위 및 오차 부호를 바꾸지 않는다.

---PAGE---
# 6.4 차량 및 타이어 파라미터
| Vehicle 키 (vehicle.) | 기본값 | 기능 및 단위 |
|---|---|---|
| body_mass / extra_mass | 1217.8 / 0 | 차체 / 추가 질량 [kg] |
| carrier_front_mass / carrier_rear_mass | 25.004 / 15.636 | 전후 개별 휠 캐리어 질량[kg] |
| wheel_front_mass / wheel_rear_mass | 26.586 / 23.888 | 전후 개별 휠 질량[kg] |
| body_cg_x / body_cg_z | 2.373 / 0.6 | 원본 차체 CG 좌표[m] |
| front_axle_x / rear_axle_x / axle_z | 3.37 / 0.77 / 0.297 | 원본 축 좌표[m] |
| length / width / height | 4.205 / 1.8 / 1.55 | 차량 외형[m] |
| track_front / track_rear | 1.576 / 1.572 | 전후 윤거[m] |
| cd / area / air_density | 0.3 / 2.409 / 1.225 | 공기저항 계수 / 면적[m²] / 밀도[kg/m³] |
| wheel_inertia_front / wheel_inertia_rear | 1.334 / 1.294 | 개별 휠 관성[kg·m²] |

총질량 = body_mass + extra_mass + 2×(전후 캐리어 질량 + 전후 휠 질량) = 1400.028 kg (기본). 차량 CG와 축간 거리는 이 구성요소를 기준으로 유도한다. total mass를 별도 중복 설정하지 않는다.

| Tire 키 (tire.) | 기본값 | 기능 및 단위 |
|---|---|---|
| radius / nom_radius | 0.31718 / 0.326 | 유효 구름반경 / 렌더링 반경[m] |
| width | 0.205 | 타이어 폭[m] |
| relax_length | 0.05 | 종방향 힘 Relaxation Length[m] |
| rolling_factor | 0.0214 | RTTire 계수, Crr로 근사 |
| B / C / E | 10 / 1.65 / 0.97 | Magic Formula 추정 계수 |
| low_speed | 1.0 | 슬립 정규화 저속 하한[m/s] |

마찰계수는 tire가 아닌 road.mu에서 정의한다. RTTire BIN의 내부 표를 검증하지 못해 실제 힘 특성 맵 대신 근사식을 사용한다. 수직 타이어 강성/댐핑은 수직 동역학이 없으므로 미사용한다.

---PAGE---
# 6.5 파워트레인 및 제동 파라미터
| Engine 키 (engine.) | 기본값 / 형태 | 기능 |
|---|---|---|
| inertia | 0.104 | 엔진 관성[kg·m²] |
| idle_rpm / exponent | 752.73 / 0.8 | 아이들 RPM / 페달 토크 지수 |
| full_map / drag_map | RPM torque; ... | 최대/드래그 토크 맵[Nm] |
| converter_k / converter_mu | speed_ratio value; ... | 컨버터 용량 및 토크비 맵 |
| lock_coupling / lock_ratio | 30 / 0.88 | 결합 근사 계수 및 속도비 |
| gear_ratios | 2 1.9 1.798 1.278 1.0 0.86 | 6단 기어비 |
| final_ratio / efficiency | 3.055 / 1 | 종감속비 / 전달 효율 |
| shift_delay | 0.5 | 변속 지연[s] |
| shift_map | gear downRPM upRPM; ... | 1~N−1단 변속 경계 |

맵은 셀에 세미콜론으로 구분된 행을 입력한다. 첫 열은 엄격한 오름차순이어야 한다. RPM 및 속도비는 선형 보간하며 맵 범위 밖에서는 끝값을 유지한다. gear_ratios는 공백으로 구분한다. 변속맵은 기어수−1개의 행을 가져야 하며 다운시프트 RPM보다 업시프트 RPM이 커야 한다. 전체 원본 값은 default.cfg를 참조한다.

| Brake 키 (brake.) | 기본값 | 기능 |
|---|---|---|
| pedal_force | 500 | 페달 입력 환산 최대 힘 |
| pressure_gain | 0.4 | 압력 환산 계수 (모델 단위) |
| response_delay | 0.08 | 브레이크 입력 지연[s] |
| build_time | 0.22 | 압력 응답 시정수 근사[s] |
| front_gain / rear_gain | 8.25 / 4.125 | 휠별 압력-토크 환산 계수 |

제동 압력의 물리 단위와 CarMaker 유압 모델 내부 알고리즘이 확인되지 않았으므로 본 프로그램의 압력은 모델 단위로 표기한다. ABS와 실제 정지마찰/후진은 구현 범위 외이다. 엔진 맵 토크 해석 및 컨버터 결합은 CarMaker 내부 알고리즘의 근사이다.

---PAGE---
# 7. Programmer Guide — 소스 구조
## 7.1 파일별 책임
| 파일/모듈 | 책임 |
|---|---|
| main.cpp | QApplication, OpenGL format, Config 로드 |
| Config.h/.cpp | cfg 파싱, 검증, 질량 유도, 저장 |
| Controller.h/.cpp | Observation, SCC 상태기계, Gas/Brake PI |
| Vehicle.h/.cpp | VehicleState, 엔진, 변속, 제동, 4륜·차체 적분 |
| Simulation.h/.cpp | 고정스텝 스케줄, 선행차 프로파일, Ground Truth, 기록/KPI |
| SignalRegistry.h/.cpp | 고유 신호 ID, 단위, 접근 함수, 파생값, 구간 통계 |
| Scene.h/.cpp | VTK Actor/Camera 생성 및 표시 |
| MainWindow.h/.cpp | 전체 GUI, 설정 편집, 실행 타이머, 재생 및 저장 |
| PlotWidget.h/.cpp | PlotSpec, 멀티 Run 렌더링, 축/커서/드롭/내보내기 |
| PlotWorkspace.h/.cpp | Signal Browser, 플롯 관리, 저장 Run, JSON 레이아웃 |
| cli.cpp / tests/core_tests.cpp | 배치 계산 / GUI 없는 코어 테스트 |

## 7.2 의존 관계 및 상태 소유권
```text
Config --> Simulation --> SCCController --> GasBrakeController
                 |                  |                |
                 +--> VehicleDynamics <---- Gas/Brake
                 +--> Lead profile + Ground Truth
                 +--> records : vector<Sample>
                         |          |
                         |          +--> SignalRegistry --> PlotWidget
                         +--> Scene / MainWindow
PlotWorkspace owns: PlotSpec, saved runs (Config + samples), layout
```

Simulation만 물리 시간을 갱신하며 VehicleDynamics만 자차 운동 상태를 갱신한다. Scene은 Sample을 읽어 표시하며, PlotWorkspace는 계산부를 수정하지 않는다. MainWindow가 실행 중인 Simulation을 소유하며 Reset/Apply 시 plot의 current pointers를 새 기록으로 즉시 교체한다. 저장 Run은 Config와 Sample의 독립 복사본을 보존하며 이전 시험 설정과 현재 설정이 섞이지 않는다.

---PAGE---
# 7.3 고정 스텝 시뮬레이션
Simulation::reset(c)는 c.validate(), Config 복사, VehicleDynamics::reset, SCCController::reset, GasBrakeController::reset, 프로파일 초기화, tick=0, 기록 삭제, 최초 상태 관측을 수행한다.

```cpp
// Simulation::step() 개념 순서 (실제 코드는 src/Simulation.cpp)
observe();
if (tick % ctrlTicks == 0) {
    // 동일 시점의 자차/선행차 상태로 입력 구성
    output = scc.step(config, observation);
    command = pedal.step(config, output.desired, egoA, egoV);
    observe();
    records.push_back(current);
}
vehicle.step(command.gas, command.brake, dt);
// lead profile을 같은 dt로 갱신
++tick;
observe();
// 종료 조건 검사
```

| 스케줄 | 기본값 |
|---|---|
| 물리 및 선행차 | 1 ms (fixed step) |
| SCC/Gas-Brake 및 기록 | 10 ms, 물리 tick 10개마다 |
| 렌더링 | 20 ms 목표 |
| 플롯 GUI 갱신 | 약 100 ms |
| Review 표시 | 20 ms, 데이터 재생 전용 |

제어 입력은 다음 제어 tick까지 유지한다. Qt 타이머는 물리 시간 자체가 아니며, 배속은 매 GUI 호출에서 계산할 고정 스텝 수에 영향을 준다. Fast는 최대 1500 스텝/타이머 호출을 계산한다. 계산부는 GUI와 독립되어 있고 타이머는 경성 실시간을 보장하지 않는다.

관측 Sample에는 t, egoS/V/A, leadS/V/A, rd, rv, valid, leadPresent, SccOutput, PedalOutput, VehicleState가 포함된다. 최초 Reset 직후의 current는 아직 제어기를 실행하지 않은 상태이며 첫 제어 tick부터 records를 저장한다. 종료 시 마지막 표본을 추가할 수 있다.

---PAGE---
# 8. 제어기 구현
## 8.1 SCCController
Santafe_Control_Radar_mil.slx의 활성 Longitudinal Planning 및 Longitudinal Controller를 수동 이식한다. Stateflow chart_719, chart_1053과 system_56130/56143/56116 XML을 기준으로 한 C++ 구현이다. 직선 주행의 Ground Truth를 사용하며 센서·CAN·차선변경·신호등 로직은 제외한다.

목표 차간거리: RDset = time_gap × Vtarget + safety_gap (유효 객체인 경우). 속도별 Gain은 ego 속도 0~20 km/h에서 저속 배수부터 기본값까지 선형 보간한다. Cruise 가속도는 (Vset−Vego)/max(Vset, cruise_min_speed)×cruise_gain이며 Follow 가속도는 −[K_RD(RDset−RD)+K_RV(Vtarget−Vego)]이다.

| Mode | 값 | 기본 출력/의미 |
|---|---|---|
| Cruise | 1 | 설정속도 추종 |
| Follow | 2 | 차간거리 및 상대속도 제어 |
| Stop | 3 | −1 m/s² (정지 상태) |
| AEB | 4 | 원시 −6 m/s², 후처리 −3.99 m/s² |

최초 Cruise, Follow 상위 탈출 조건 우선 등 세부 전이는 Controller.cpp에서 관리한다. Stateflow의 실제 실행 순서와 완전 일치하는지는 원본 Simulink와 별도 검증이 필요하다. 원시 ax에 Dead Zone [−0.05,0.05]와 Saturation [−3.99,1.99]를 순차 적용한다. AEB 우회 제동 명령을 만들지 않는다.

## 8.2 GasBrakeController
활성 Tx/Subsystem(system_57985, system_58208)만 이식한다. 비활성 AccelCtrl/AccelCtrl1 및 별도의 신규 PI는 사용하지 않는다.

```text
e = (ax_des - ax_actual) / 9.81
u_raw = Kp*e + integral
u_sat = clamp(u_raw, -1, 1)
integral += dt*Ki*(e - aw*(u_raw-u_sat))
filter_next = a*filter + b*u_sat
u = deadzone(filter, -0.1, 0.05)
gas = clamp(u,0,1); brake = clamp(-u,0,1)
```

Strictly proper filter는 이전 필터 상태를 출력하고 다음 상태를 갱신한다. 속도 ≤0.1 m/s 조건 상승 에지에서 적분기를 초기화한다. Gas/Brake는 동시에 양수가 되지 않는다. 제어 출력은 물리 모델의 페달 입력이지 실제 가속도가 아니다.

---PAGE---
# 9. 차량 동역학 및 VTK
## 9.1 VehicleDynamics::step
입력 gas, brake, dt와 이전 VehicleState로부터 엔진 회전, 휠 회전 및 차량 가속도를 계산한다.

| 모델 | 주요 계산 |
|---|---|
| 엔진 | T = Tdrag + gas^exponent (Tfull−Tdrag); 토크 맵 및 회전 관성 |
| 컨버터 | 펌프 토크 (k_E·rpm)² 근사, 토크비 맵, 고속 결합 및 오버런 근사 |
| 변속 | 터빈 RPM과 shift_map의 변속 경계, 지연, 변속 중 토크 0.65배 근사 |
| 제동 | 입력 지연 큐, 1차 압력 응답 및 휠별 토크 변환 |
| 수직하중 | 종방향 전후 하중 이동, 좌우 동일 분배 |
| 타이어 | 유효 반경 기반 슬립률, Magic Formula Fx 및 Relaxation |
| 휠 | I·dω/dt = Tdrive − Tbrake − R·Fx; 근사 implicit bisection |
| 차체 | a = (ΣFx−Fdrag−Froll−Fgrade)/m, 속도 및 위치 적분 |

구동력은 전륜 두 휠에 균등 분배된다. 공기저항은 0.5ρCdAv², 구름저항은 Crr·mg·cos(grade)와 저속 보정, 경사저항은 mg·sin(grade)로 계산한다. 타이어 D=μFz, B/C/E는 추정값이다. 저속 슬립 분모는 max(low_speed, v, |Rω|)로 안정화하고 휠 및 차량의 역방향 회전/이동을 제한한다. 별도의 가속도 1차 지연을 추가하지 않는다.

## 9.2 Scene과 VTK
Scene::rebuild는 vtkCubeSource, vtkCylinderSource → vtkPolyDataMapper → vtkActor → vtkRenderer를 이용하여 차체와 바퀴, 도로를 생성한다. 각 휠 각도를 Actor orientation에 반영한다. 기존 drive-vehicle의 QVTKOpenGLNativeWidget 및 두 Renderer 구성을 참조했으며 원본 PID 트리/Picker 자체는 이 버전에 포함하지 않는다.

Scene::update는 동역학 좌표 s를 VTK의 −X로 변환하고 전방 범퍼부터 +X 쪽에 차량 형상을 배치한다. 자차 추종 카메라, Road overview, 차량 전방 인셋을 제공한다. 전방 카메라는 시각화용이며 SCC 입력이 아니다.

---PAGE---
# 10. 신호 추가 및 플롯 확장
## 10.1 기존 기록으로 신호 추가
SignalRegistry는 신호 ID, group, label, unit, discrete, value 함수를 포함한 Signal의 목록이다. PlotSpec에는 신호 ID만 보관한다. 신호를 추가할 때 PlotWidget에 별도 switch-case를 만들지 않는다.

```cpp
// SignalRegistry.cpp의 signalRegistry() 내부 예시
add("rel.ego_speed_mps", "Relative", "Ego speed", "m/s",
    [](const Sample& s, const Config&) { return s.egoV; });
```

고유 ID를 사용하고 단위가 같은 신호는 같은 표기를 사용한다. 정수 모드/플래그는 마지막 인자 discrete=true를 지정한다. SignalTree는 registry를 순회하므로 새로운 신호는 별도 GUI 수정 없이 Browser에 표시된다. 과거 시험에서도 Config 기반 신호는 해당 시험의 Config로 평가된다. 예: scc.vset.

## 10.2 새 동역학 상태를 기록해야 하는 경우
1. VehicleState 또는 SccOutput/PedalOutput에 값을 추가하고 해당 계산 모듈의 step에서 갱신한다.
2. Simulation::observe에서 Sample에 해당 상태가 복사되는지 확인한다. 별도 신호면 Sample 및 observe를 수정한다.
3. SignalRegistry의 접근 함수를 등록한다. 파생 신호가 이전 표본을 요구하면 signalValue에서 처리한다(ego.jerk 참고).
4. 전체 기록 CSV가 필요하면 Simulation::saveCsv의 헤더와 행 출력을 같은 순서로 확장한다.
5. 자동 테스트에서 값/단위/Reset과 저장 신호 일치 여부를 검증한다.

## 10.3 분석 모듈 확장 규칙
PlotWorkspace::views는 각 Run의 records 및 Config 포인터 묶음을 생성하고 PlotWidget::setRuns로 전달한다. PlotWidget은 읽기 전용으로 signalValue를 호출한다. plot_layout.json의 버전 및 신호 ID를 유지하고, 신호 이름 변경 시 호환 처리를 고려한다. PlotWidget의 paintEvent에서 차량 계산이나 제어기 step을 실행해서는 안 된다.

---PAGE---
# 10.4 검증 및 문제 해결
## GUI 없이 계산부 실행
```cmd
cmake -S . -B out/core -G Ninja -DSCC_BUILD_GUI=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build out/core
ctest --test-dir out/core --output-on-failure
out\core\scc_batch.exe config\default.cfg test.csv
```

GUI 빌드 프리셋을 이미 사용했다면 out/build/x64-relwithdebinfo의 scc_batch 및 scc_tests를 실행할 수 있다. tests/core_tests.cpp는 질량, SCC 전이/AEB 상한, PI 필터, 페달 배타성, Reset 재현성, 정차 출발, 설정 오류, 신호 ID/단위, 시험별 Config 참조, 파생 신호/구간 통계를 확인한다.

| 기본 30초 계산 결과 | 실제 v0.2 결과 |
|---|---|
| 차량 질량 | 1400.028 kg |
| 종료 | Time limit, 30 s, 충돌 없음 |
| 최소 RD / RMSE | 17.3531 m / 3.21141 m |
| 최소 TTC | 6.84401 s |
| 최대 감속 / 최대 절대 Jerk | −3.10723 m/s² / 38.0213 m/s³ |

v0.1 default_run.csv와 v0.2 재계산 CSV는 바이트 단위로 일치했다. 단, 이 결과는 자체 C++ 모델의 결과이며 원본 CarMaker/Simulink와의 일치성을 보증하지 않는다. 큰 순간 Jerk, 정차, 변속, 저마찰 모델은 추가 보정 대상이다.

### Windows GUI 확인 체크리스트
- Configure/Build 후 DriveVehicleSCC 실행 → 기본 주행 및 플롯 6개 확인.
- 플롯 최대화/복원, 가장자리 드롭, 2단위 축, Link X, Zoom/Pan 확인.
- Keep run/Reset/삭제/현재 표시 토글, layout 저장 및 재로딩 확인.
- Review/Return live, CSV 및 PNG 내보내기, SCC 파라미터 변경 후 재실행 확인.

### 구현 제한
별도 Signal Browser 및 분석 레이아웃은 구현했으나 Windows GUI 실제 빌드는 미검증이다. 바이너리 RTTire lookup은 사용하지 않는다. 독립 비모달 플롯 창, CSV 비교시험 가져오기, 저장 Run VTK 재생, 실차 검증은 후속 범위이다. 원본 예제: https://github.com/kevindskim/Autocomputergraphics2026/tree/main/vtk/drive-vehicle

---PAGE---
# 부록 A.1 자차·선행차·상대정보·SCC

Signal Browser의 고유 ID 및 표시 단위이다. ID는 레이아웃 JSON에서 사용한다. 계단형 신호는 표시명 뒤에 *를 붙였다.

| Signal ID | 표시명 | 단위 |
|---|---|---|
| ego.s | Ego front position | m |
| ego.v | Ego speed | km/h |
| ego.a | Actual acceleration | m/s² |
| ego.jerk | Jerk | m/s³ |
| lead.s | Lead front position | m |
| lead.v | Lead speed | km/h |
| lead.a | Lead acceleration | m/s² |
| rel.rd | RD | m |
| rel.rv | RV (lead - ego) | m/s |
| rel.ttc | Closing TTC | s |
| rel.valid | Target valid * | flag |
| scc.vset | Set speed | km/h |
| scc.rdset | RD set | m |
| scc.err_rd | RD error (actual - set) | m |
| scc.raw | Raw ax command | m/s² |
| scc.des | Desired acceleration | m/s² |
| scc.cruise | Cruise acceleration | m/s² |
| scc.follow | Follow acceleration | m/s² |
| scc.krd | K_RD | gain |
| scc.krv | K_RV | gain |
| scc.ttc | Chart TTC | s |
| scc.mode | Mode (1/2/3/4) * | index |
| scc.aeb | AEB flag * | flag |

---PAGE---
# 부록 A.2 Gas/Brake·파워트레인·저항

Signal Browser의 고유 ID 및 표시 단위이다. ID는 레이아웃 JSON에서 사용한다. 계단형 신호는 표시명 뒤에 *를 붙였다.

| Signal ID | 표시명 | 단위 |
|---|---|---|
| pedal.gas | Gas | 0..1 |
| pedal.brake | Brake | 0..1 |
| pedal.err | Ax error (desired - actual) | m/s² |
| pedal.raw | PI raw | ratio |
| pedal.sat | PI saturated | ratio |
| pedal.filter | Filter output | ratio |
| pedal.integral | PI integral | ratio |
| engine.rpm | Engine speed | rpm |
| engine.torque | Engine torque | Nm |
| engine.converter | Converter torque | Nm |
| engine.gear | Gear * | index |
| brake.pressure | Brake pressure (model) | model unit |
| force.drag | Air drag | N |
| force.roll | Rolling resistance | N |
| force.grade | Grade force | N |

---PAGE---
# 부록 A.3 개별 4륜 및 타이어

Signal Browser의 고유 ID 및 표시 단위이다. ID는 레이아웃 JSON에서 사용한다. 계단형 신호는 표시명 뒤에 *를 붙였다.

| Signal ID | 표시명 | 단위 |
|---|---|---|
| wheel.FL.omega | FL angular speed | rad/s |
| wheel.FL.angle | FL angle | rad |
| wheel.FL.slip | FL slip ratio | ratio |
| wheel.FL.fx | FL longitudinal force | N |
| wheel.FL.fz | FL vertical load | N |
| wheel.FL.drive | FL drive torque | Nm |
| wheel.FL.brake | FL brake torque | Nm |
| wheel.FR.omega | FR angular speed | rad/s |
| wheel.FR.angle | FR angle | rad |
| wheel.FR.slip | FR slip ratio | ratio |
| wheel.FR.fx | FR longitudinal force | N |
| wheel.FR.fz | FR vertical load | N |
| wheel.FR.drive | FR drive torque | Nm |
| wheel.FR.brake | FR brake torque | Nm |
| wheel.RL.omega | RL angular speed | rad/s |
| wheel.RL.angle | RL angle | rad |
| wheel.RL.slip | RL slip ratio | ratio |
| wheel.RL.fx | RL longitudinal force | N |
| wheel.RL.fz | RL vertical load | N |
| wheel.RL.drive | RL drive torque | Nm |
| wheel.RL.brake | RL brake torque | Nm |
| wheel.RR.omega | RR angular speed | rad/s |
| wheel.RR.angle | RR angle | rad |
| wheel.RR.slip | RR slip ratio | ratio |
| wheel.RR.fx | RR longitudinal force | N |
| wheel.RR.fz | RR vertical load | N |
| wheel.RR.drive | RR drive torque | Nm |
| wheel.RR.brake | RR brake torque | Nm |

---PAGE---
# 부록 A.4 시험별 설정 참조선

Signal Browser의 고유 ID 및 표시 단위이다. ID는 레이아웃 JSON에서 사용한다. 계단형 신호는 표시명 뒤에 *를 붙였다.

| Signal ID | 표시명 | 단위 |
|---|---|---|
| cfg.scc.safety_gap | Safety gap (config) | m |
| cfg.scc.time_gap | Time gap (config) | s |
| cfg.scc.krd | K_RD base (config) | gain |
| cfg.scc.krv | K_RV base (config) | gain |
| cfg.scc.rd_lower | Follow entry range | m |
| cfg.scc.rd_upper | Follow exit range | m |
| cfg.scc.object_range | Object range | m |
| cfg.scc.ttc_threshold | TTC threshold | s |
| cfg.scc.ax_min | Ax lower limit | m/s² |
| cfg.scc.ax_max | Ax upper limit | m/s² |
| cfg.scc.stop_ax | Stop ax (raw) | m/s² |
| cfg.scc.aeb_ax | AEB ax (raw) | m/s² |
| cfg.pedal.kp | Pedal Kp (config) | gain |
| cfg.pedal.ki | Pedal Ki (config) | gain |
| cfg.pedal.aw | Anti-windup (config) | gain |
| cfg.pedal.dead_low | Pedal dead zone low | ratio |
| cfg.pedal.dead_high | Pedal dead zone high | ratio |
| cfg.road.mu | Road friction (config) | ratio |
| cfg.road.grade_percent | Road grade (config) | % |
| cfg.tire.radius | Rolling radius (config) | m |
| cfg.vehicle.mass | Total vehicle mass (derived) | kg |

정적 설정 참조선은 각 Run의 스냅샷 Config에서 값을 읽는다. 총질량은 Config::mass()로 계산한다. Signal Catalog 전체는 docs/Signal_Catalog.csv로도 제공한다.


---PAGE---
# 11. Test Manager 및 시험 자동화


## 목적 및 실행

이 버전은 v0.2의 동역학, SCC, PI 및 신호 정의를 유지하면서 Test Case, Test Result의 영구 보존, 비교, 자동 반복시험을 추가한다. 기존 Config를 이식하려면 v0.2에서 Save config를 실행하고 v0.3에서 Load config → Apply + Reset을 수행한다. `out/build`를 복사하지 않는다. 기존 Qt 6.12.0 및 VTK 설치를 사용한다. 실행 타깃은 `DriveVehicleSCC`이다. 새 상단 **Test Manager** 버튼은 정지 또는 Pause 상태에서 사용할 수 있다.

## 1. 프로젝트/시험 관리

| 버튼 | 동작 |
|---|---|
| Open / choose project folder | 기존 프로젝트 폴더 열기 또는 새 폴더 지정. 마지막 위치를 QSettings에 보존 |
| New from GUI | 현재 GUI 편집값을 검증하여 새 케이스로 저장. 해당 케이스를 이후 시험의 그룹으로 지정 |
| Duplicate | 선택 케이스의 저장된 조건만 새 이름으로 복제. Run은 복제하지 않음 |
| Load case | 저장된 조건을 GUI에 채우고 해당 케이스를 이후 시험 그룹으로 지정. Apply + Reset 필요 |
| Use as group | 조건은 변경하지 않고 이후 시험의 저장 그룹만 변경 |
| Auto archive completed runs | 일반 시험이 종료되면 Run 파일 자동 저장 (기본 ON, QSettings 유지) |
| Archive current run | 현재 적용 Config와 기록을 수동 저장. Pause 중에는 Partial / paused로 표시 |
| Show selected in plots | 선택한 저장 시험을 기존 Run Manager에 추가 (Ctrl/Shift로 다중 선택) |
| Restore parameters | 선택 시험의 당시 Config 전체를 편집 GUI로 복원. Apply + Reset 필요 |
| Set baseline + show | 해당 케이스 기준 Run 지정 및 비교 플롯에 추가 |
| Show baseline | 기준 Run을 비교에 로드 또는 다시 표시 |
| View run config | 저장된 Run의 실제 적용 조건 확인 |
| Delete archived run | 확인 후 디스크의 선택 Run 파일을 삭제. 이미 로드된 메모리 복사본에는 영향 없음 |
| Export KPI report | 선택 Run들의 정량 평가 결과를 새 CSV로 저장 |
| Batch selected cases | 선택 케이스의 저장 조건으로 한 번씩 독립 실행 |
| Kp / Ki sweep | 선택 케이스에서 Gas/Brake PI의 Kp, Ki 두 축 전체 조합 반복시험 |

처음 실행 시 저장 케이스를 지정하지 않으면 Start 시 Default 케이스가 생성된다. 실제 저장 경로는 Test Manager 상단 Project에 표시된다. 기본값은 Qt의 사용자 AppDataLocation 아래 `TestProject`이며 사용자 지정 폴더 사용을 권장한다. 실행을 시작할 때 현재 케이스를 고정하므로 Pause에 다른 프로젝트나 케이스를 지정해도 진행 중 시험의 저장 대상이 바뀌지 않는다. Reset / Apply 시 다음 시험의 그룹 지정 상태를 갱신한다. 케이스의 저장 조건은 변경되지 않으며 새로운 조건은 New from GUI로 별도 케이스를 만든다.

## 2. Gain 튜닝 — 자동 저장 및 비교 절차

1. Test Manager → Open / choose project folder로 예: `D:\\SCC_TestProject` 지정.
2. Config GUI에서 기준 시나리오와 차량 초기조건을 작성한다.
3. Test Manager → New from GUI → 예: `Lead_Deceleration`으로 저장한다. Close 후 Apply + Reset.
4. Start → 종료 시 자동 저장. Test Manager의 Run 목록에서 종료 원인, Kp/Ki, Min RD, Ax RMSE, Jerk RMS, Min TTC를 확인한다.
5. Gain을 수정하고 Apply + Reset → Start를 반복한다. 같은 케이스 폴더에 Run별 실제 적용 Config를 독립 저장한다.
6. 원하는 회차를 선택하고 Show selected in plots를 누른다. 닫은 뒤 Run Manager 체크박스로 표시 대상을 선택한다. 프로그램 재시작 후에도 같은 프로젝트를 열어 불러올 수 있다.
7. 가장 좋은 후보 시험은 Set baseline + show로 지정한다. 여러 시험 간 조건이 동일한지 View run config로 확인한다. Restore parameters → Apply + Reset으로 해당 조건을 재시험한다.

Run Manager의 Auto keep on reset는 메모리 보존이며 Auto archive completed runs는 디스크 저장이다. 두 옵션은 독립적이다. Clear comparison은 메모리 비교만 삭제하며 저장 파일을 삭제하지 않는다. 한 세션에서 메모리 비교는 최대 50개 또는 총 500,000개 샘플(먼저 도달하는 한계)을 지원한다. 디스크 케이스/Run 개수에는 별도 개수 제한이 없으며 디스크 용량에 주의한다. 불러올 때 동일한 아카이브 절대경로는 중복 추가하지 않는다. 완료 시험의 아카이브 ID를 자동 보존 메모리 스냅샷과 연결하여 동일 파일의 중복 로드를 방지한다. 수동 저장 전에 별도로 보존한 부분 시험은 독립 기록이다. 기준 시험은 케이스마다 1개이며 기존 세션에 로드된 기준 시험은 Reset 후에도 비교에 남는다. 재실행 시 Show baseline으로 다시 표시한다.

## 3. 자동 시험 및 KPI

Kp / Ki sweep은 선택한 케이스의 **저장된** Config를 기준으로 `pedal.kp`, `pedal.ki` 두 항목만 변경한다. 현재 GUI의 미적용 값이나 현재 시험 상태를 참조하지 않는다. 예:

- Kp start/end/step = 2 / 5 / 0.5
- Ki start/end/step = 1 / 3 / 0.5
- 7 × 5 = 35회 독립 실행

양의 간격이 필요하며 끝점에 정확히 맞지 않으면 범위 내 마지막 값까지 적용한다. 1회 작업은 최대 200개 조합 및 예상 1억 physics step으로 제한된다. 일괄 검증 후 새 Simulation으로 한 회차씩 실행, 렌더링하지 않고 계산하며 완료 Run은 곧바로 디스크에 저장한다. Cancel은 500 physics step마다 확인하고 미완료 Run은 저장하지 않는다. 완료 Run은 유지된다. 수치 오류로 비유한 상태가 발생하면 잘못된 자료를 저장하지 않고 배치가 중단된다. 현재 GUI의 차량 및 제어기 상태/시계열과 기본 Config는 변경하지 않는다.

KPI report의 계산은 기록 샘플(대체로 10 ms) 기준이다. Ax RMSE = sqrt(mean((ax_actual - ax_desired)^2)), Jerk RMS = sqrt(mean(((ax[k]-ax[k-1])/(t[k]-t[k-1]))^2)), Max abs Jerk는 해당 차분 절댓값 최대치이다. Gap RMSE는 유효 객체 시점만 계산하고 TTC는 양의 RD와 접근 중(RV<0)일 때만 산출한다. 전체 시간에 대한 표본 기준 평가이며 구간별 지표는 기존 플롯 통계를 사용한다. 정의되지 않은 값은 표에서 `--`, CSV에서 빈 필드이다. Collision 및 종료 시각/사유, Min RD도 함께 비교한다. Road end/Collision 등 종료 시각이 다른 시험을 RMSE만으로 순위화하면 안 된다. 낮은 Jerk가 곧 좋은 추종을 의미하지 않으므로 다중 지표 및 시계열을 함께 평가한다.

별도의 Qt 없이 CLI로도 자동 시험 가능하다(새 출력 폴더 필요):

```cmd
scc_sweep.exe config/default.cfg D:/SCC_TestProject/DefaultSweep 2 5 0.5 1 3 0.5
```

출력 폴더는 Test Manager에서 케이스로 인식된다(상위 `D:/SCC_TestProject` 열기). CLI는 중간 Cancel UI가 없으며 콘솔 중단 시 기존 완료 Run 파일은 남는다. `results/example_sweep_report.csv`는 기본 cfg에서 생성한 35회 전체 시험의 계산 결과이다. 이 예제는 사용자의 별도 로컬 변경 설정을 포함하지 않는다.

## 4. 파일 구조 및 개발자 가이드

```text
TestProject/
  Lead_Deceleration/
    case.scccase              # 기본 시험조건 전체
    2026..._id.sccrun         # 해당 시험 Config + 메타데이터 + KPI + 전체 Sample
    2026..._id.sccrun
    baseline.txt              # 기준 Run 파일명만 기록
  AnotherCase/
    case.scccase
  report_....csv              # 선택 시험 KPI 비교
```

- `TestArchive.h/.cpp`: C++17만 의존. 명시적 버전 헤더, std::quoted 문자열, double max_digits10 및 classic locale 기반 텍스트 아카이브; 구조체 메모리 덤프가 아님. Config 키 중복 검증, 유한 데이터 및 샘플 수/시간 순서 확인, 임시 파일을 통한 신규 파일 저장. TTC의 infinity와 KPI의 NaN 허용. 메타데이터 조회는 헤더만 읽고, 실제 플롯 복원은 전체 샘플을 파싱한다. 저장된 KPI는 목록 표시용이며 CSV 리포트는 실제 Sample에서 재계산한다. 기존 파일에 덮어쓰지 않는다. 아카이브 버전은 `SCC_CASE 1` / `SCC_RUN 1`이며 이후 필드 변경 시 버전을 올려야 한다. 외부 임의 CSV는 이 포맷으로 직접 불러올 수 없다.
- `TestManager.h/.cpp`: 프로젝트 폴더, 케이스 및 Baseline, 자동 보존 설정, Batch/Sweep 작업 명세, 선택 Run 비교 및 Config 복원을 관리한다. 자동 실행은 모달 진행창에서 일정 계산량마다 이벤트를 처리한다. 작업 스레드 병렬화는 하지 않는다.
- `MainWindow.cpp`: Start 시 실행 그룹 고정, 종료 시 자동 아카이브, Reset 시 보존 상태 초기화. 복원은 `fill()`로 편집값을 바꾸고 dirty 상태로 표시하며 `Apply + Reset`만이 active Config를 변경한다.
- `PlotWorkspace`: `importArchive()`는 Config 및 Sample 소유권을 비교용 SavedRun으로 이전하며 현재 Simulation 객체를 변경하지 않는다. 기존 SignalRegistry와 PlotWidget으로 87개 신호를 복원한다. 메모리 비교 제한 50개 또는 500,000개 샘플. 저장된 Run 3D 재생은 아직 미지원(현재 Run 재생만 가능).
- `sweep_cli.cpp`: GUI 없는 반복 시험 실행 타깃 `scc_sweep`.
- `tests/archive_tests.cpp`: 전체 87개 신호의 수치 왕복, Config 분리, KPI, 손상 파일, sweep 범위, CSV 보고서, Unicode 경로, 덮어쓰기 거부 검증.

기존 `Vehicle.cpp`, `Controller.cpp`, `Simulation.cpp`, `Config.cpp`, 기본 `config/default.cfg`, `SignalRegistry.cpp`는 변경하지 않았다. Linux C++ 코어 및 아카이브 테스트가 통과했고, 기본 CSV는 v0.2와 바이트 단위로 일치한다. 35개 조합의 실제 CLI 계산도 완료했다. Windows Qt/VTK GUI 빌드 및 실제 조작 시험은 사용자의 설치 환경에서 필요하다. 원본 Simulink/CarMaker·실차와 동등성은 별도 검증 대상이다.


---PAGE---
# 12. 독립 설정 파일 및 기본 파일 관리 (v0.4)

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


# 13. VTK Graphics 및 KPI 정렬 (v0.5)

- View 툴바의 **Graphics Settings**: 독립 자차/선행차 OBJ(차체만, +X 후방, +Z 위), 자체 생성한 일반 SUV 기본 Mesh, 도로 텍스처, PBR/Phong, 그림자(기본 OFF), FXAA(기본 OFF), 도로 시설물, 타이어 및 SCC 오버레이.
- Chase / Driver / Bird eye / Side 카메라; Follow ego 해제 후 자유 카메라, Road overview 및 Front view 유지. Ctrl+클릭으로 자차/선행차 및 자차 휠 상태 확인.
- Dynamics: Fx/Fz 화살표, 속도/가속도/CG, 슬립률 색상(절댓값 0.15에서 포화). SCC: RD, RV, 목표거리, 유효 Target, Mode/TTC HUD. 표시 전용이며 계산부 불변.
- Test Manager 열 제목 클릭: Kp/Ki/Min RD/Ax RMSE/Jerk RMS/Min TTC 수치 오름차순·내림차순. 저장된 전체 정밀도를 사용하며 선택한 Run 파일 ID는 행과 함께 이동. 다른 텍스트 열도 정렬 가능.
- 외부 OBJ는 외관만 교체하며 물리 파라미터는 Vehicle 파일에서 결정. OBJ 기본 형상은 일반 SUV이며 OEM CAD 아님. 그래픽 설정은 QSettings에 별도 보존. 경사 노면, 횡방향 운동, 센서 모델은 추가하지 않음.
- CMake VTK 모듈에 IOGeometry, FiltersCore, FiltersGeneral, CommonTransforms 추가. 기존 설치에 없으면 VTK 재빌드/설치 필요. 기본 OBJ는 빌드 시 assets 폴더로 복사.
- [v0.5 Graphics 및 정렬 가이드](docs/Graphics_and_KPI_v0.5.md).


세부 사용법, 좌표계, 구현 구조, 테스트 범위는 `Graphics_and_KPI_v0.5.md`를 참조한다.

# 14. 카메라 조작 개선 (v0.5.2)

카메라 추적은 자차의 이동량만 적용하고, 사용자가 지정한 시점은 보존한다. Chase는 Z-up orbit, Bird eye/Side는 pan, Driver 추적은 고정 시점이다. Reset camera로 선택된 preset을 복원한다. 자세한 조작은 `Camera_v0.5.2.md` 참조.


## v0.6 — VTK 3D 시험 데이터 분석 및 플롯 연계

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


---

# 부록: v0.7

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

---

## v0.9 — High-Fidelity World and Graphics Lab integration

v0.9 adds a dedicated `World` renderer (`src/World.cpp`) for straight asphalt roads,
triangulated grassy roadside terrain, textured concrete barriers, an optimized
real LOD1 pine tree and optional HDRI IBL/skybox. The world remains **graphics only**;
road `mu`, grade, vehicle dynamics and longitudinal SCC are unchanged.

- Menu **View → World Settings** opens the new isolated World dialog. Save/open a
  `.sccworld` visual preset. This does not replace physical `.cfg` values.
- In **Graphics Lab**, B experiment material, mesh representation, lights and FXAA
  can be transferred to the actual driving scene using **Apply B material / lights to Driving View**.
  The two windows now share this rendering configuration path (simulation state is not changed).
- The status bar displays CPU time of `vtkRenderWindow::Render` in ms.
- For compile/runtime restrictions and asset processing, see `World_v0.9.md` and
  `assets/world/ASSET_SOURCES.md`.

# DriveVehicleSCC v0.3 — Test Manager

## 목적 및 실행

이 버전은 v0.2의 동역학, SCC, PI 및 신호 정의를 유지하면서 Test Case, Test Result의 영구 보존, 비교, 자동 반복시험을 추가한다. 기존 Config를 이식하려면 v0.2에서 Save config를 실행하고 v0.3에서 Load config → Apply + Reset을 수행한다. `out/build`를 복사하지 않는다. 기존 Qt 6.12.0 및 VTK 설치를 사용한다. 실행 타깃은 `DriveVehicleSCC`이다. 새 상단 **Test Manager** 버튼은 정지 또는 Pause 상태에서 사용할 수 있다.

## 1. 프로젝트/시험 관리

| 버튼 | 동작 |
|---|---|
| Open / choose project folder | 기존 프로젝트 폴더 열기 또는 새 폴더 지정. 마지막 위치를 QSettings에 보존 |
| Save case as (v0.4; v0.3 New from GUI) | 현재 GUI 편집값을 검증하여 새 케이스로 저장. 해당 케이스를 이후 시험의 그룹으로 지정 |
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

처음 실행 시 저장 케이스를 지정하지 않으면 Start 시 Default 케이스가 생성된다. 실제 저장 경로는 Test Manager 상단 Project에 표시된다. 기본값은 Qt의 사용자 AppDataLocation 아래 `TestProject`이며 사용자 지정 폴더 사용을 권장한다. 실행을 시작할 때 현재 케이스를 고정하므로 Pause에 다른 프로젝트나 케이스를 지정해도 진행 중 시험의 저장 대상이 바뀌지 않는다. Reset / Apply 시 다음 시험의 그룹 지정 상태를 갱신한다. 케이스의 저장 조건은 변경되지 않으며 새로운 조건은 Save case as (v0.4; v0.3 New from GUI)로 별도 케이스를 만든다.

## 2. Gain 튜닝 — 자동 저장 및 비교 절차

1. Test Manager → Open / choose project folder로 예: `D:\\SCC_TestProject` 지정.
2. Config GUI에서 기준 시나리오와 차량 초기조건을 작성한다.
3. Test Manager → Save case as (v0.4; v0.3 New from GUI) → 예: `Lead_Deceleration`으로 저장한다. Close 후 Apply + Reset.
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


## v0.4 추가: Save case
선택한 기존 Case의 case.scccase를 GUI 전체 조건으로 갱신한다. 기존 Run과 Baseline은 변경하지 않는다. Save case as는 새 Case를 만들며 Duplicate는 저장된 Case를 복제한다. 자세한 내용은 Configuration_Files_v0.4.md 참조.

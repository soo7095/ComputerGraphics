# v0.10 — 횡방향·Yaw 차량 동역학 (C++17 / VTK)

## 1. 목표와 기존 버전과의 관계
기존 v0.9.1의 전륜 구동, 브레이크 압력, 타이어 종방향 슬립 및 SCC 폐루프는 변경하지 않고, **차량의 횡속도·Yaw Rate·Heading·평면 위치를 계산하는 2-DOF Bicycle Model**과 조향 액추에이터를 추가한다. 기본 설정 `scenario.lateral_mode=0`은 기존 종방향 시뮬레이션과 동일하다.

## 2. 계산 순서

```mermaid
flowchart TD
A[Scenario / Desired Path] --> B[Steering command]
B --> C[Steering actuator 1st-order]
C --> D[Linear cornering stiffness and friction saturation]
D --> E[Lateral velocity + Yaw rate dynamics]
E --> F[Yaw and global XY integration]
F --> G[VTK car orientation / CSV / Plots]
F --> B
H[SCC longitudinal controller] --> I[Gas/Brake + Powertrain + Wheels]
I --> J[Longitudinal speed vx]
J --> E
```

- SCC 및 조향 제어기: 10 ms, `Simulation::step()`의 제어 틱에서 갱신.
- 종방향 차량 모델, 조향 액추에이터, 횡방향 모델: 1 ms.
- 기존 SCC 목표거리/상대속도 센서는 **여전히 종방향 1-D 상대거리**이다. 옆 차선 객체를 구별하는 레이더·카메라 인지는 미구현이다.

## 3. 동역학 방정식
좌표계: 물리 모델의 X 전방, Y 좌측, Yaw 양수 좌회전. 화면(VTK)에서는 진행 방향이 -X이므로 위치를 `(-X,Y,Z)`로 매핑하고 Mesh 회전을 `-Yaw`로 표현한다.

```text
alpha_f = delta - atan2(vy + lf*r, max(vx, 1.5))
alpha_r =       - atan2(vy - lr*r, max(vx, 1.5))
Fy_f = clamp(Cf*alpha_f, -mu*Fzf, mu*Fzf)
Fy_r = clamp(Cr*alpha_r, -mu*Fzr, mu*Fzr)
vy_dot = (Fy_f + Fy_r)/m - vx*r
r_dot  = (lf*Fy_f - lr*Fy_r)/Iz
psi_dot = r
X_dot = vx*cos(psi) - vy*sin(psi)
Y_dot = vx*sin(psi) + vy*cos(psi)
```

`Fzf,Fzr`은 정적 축하중, `Cf,Cr`은 각 축 기준 코너링 강성. 저속 0.5~2.0 m/s 사이에는 단순 Kinematic Bicycle 결과와 블렌딩한다. 조향 액추에이터는 1차 지연(`steer_tau_s`) 및 최대 조향각 제한(`steer_max_deg`)을 사용한다. 타이어의 횡방향 힘은 `mu*Fz`로 포화되지만 **종·횡방향 결합 슬립(마찰원), 하중이동, Roll/Pitch, 서스펜션, 조향 컴플라이언스, 타이어 이력 특성**은 아직 포함하지 않았다. 이 때문에 고가속·급조향 및 한계주행을 정밀하게 예측하는 모델이 아니다.

## 4. 조향 모드
| `scenario.lateral_mode` | 의미 | 필요 설정 |
|---|---|---|
| 0 | OFF / 기존 종방향 주행 | 기본값, 과거 시험 호환 |
| 1 | 정해진 앞바퀴 조향각 | `scenario.steer_angle_deg` (좌회전 +) |
| 2 | S자 기준 경로 추종 | `road.path_amplitude_m`, `road.path_wavelength_m`, `scc.lateral_ky_radpm`, `scc.lateral_kpsi` |

경로는 `y_ref(X)=A/2*[1-cos(2*pi*X/L)]`로 구현한다. 제어는 곡률에 따른 Feedforward `atan(wheelbase*kappa)` + 횡방향 오차·Heading 오차 피드백이다. **시각화 도로 Geometry는 아직 직선이다.** VTK에는 황색으로 곡선 기준경로를 표시한다. `road.width`가 좁으면 횡방향 경로가 도로 밖으로 나가지 않도록 설정 검증을 수행한다.

## 5. 실행 방법 (Windows)
1. `v0.10`을 별도 폴더에 압축 해제하고 기존 MSVC 2022 + Qt 6.12 + VTK 9.7 환경으로 CMake 재구성.
2. GUI `Setup → Lateral dynamics examples → S-curve path tracking (36 km/h)` 선택.
3. `Apply + Reset → Start`. 또는 `File → Open Full configuration`에서 `config/Lateral_S_Curve.cfg`를 직접 불러오기.
4. `Signals / Runs`에서 Lateral/Steering/Path 그룹의 `lat.y`, `lat.yaw`, `lat.r`, `lat.ay`, `lat.steer`, `lat.ey` 등 신호를 플롯에 추가.
5. `Tests → 3D Run Analysis`로 시험 재생. 새 저장 Run은 `SCC_RUN 2` 형식이며 이전 `SCC_RUN 1` 파일도 읽을 수 있다.

**예제:** `config/Lateral_S_Curve.cfg` (곡선 경로 추종), `config/Lateral_Fixed_Steer.cfg` (2° 고정 조향). 샘플은 기존 SCC 가속 로직과 함께 작동하나 주변 차량이 없는 조건을 사용한다.

## 6. 물리·시각화 분리 및 제한
- 횡방향 상태는 새로운 `src/Lateral.cpp`가 처리한다. 종방향 파워트레인/휠 모델과 약결합이며 `vx`만 공유한다.
- 3D 차량 Mesh·휠의 위치 및 Z축 회전, 카메라의 XY 이동, 기준 경로, 기본 플롯 신호, CSV 및 `.sccrun`에 연결했다.
- `road.path_*`는 **차선 중심선 기준 궤적**이지 실제 도로 곡률/노면의 수학적 형상이 아니다. Road Editor 및 물리 도로좌표계는 후속 구현이 필요하다.
- 장애물·선행차는 아직 직선도로에서 시나리오에 따른 1-D 이동이며, 차로별 인지/측면 충돌 판단은 하지 않는다.
- 유효성 테스트는 계산 코드에 대한 일관성·부호·기본 동작 시험이다. 실차 검증 데이터와의 물리 파라미터 피팅은 별도로 필요하다.

## 7. 검증
`cmake -S . -B build -DSCC_BUILD_GUI=OFF && cmake --build build && ctest --test-dir build --output-on-failure`.
`tests/lateral_tests.cpp`에서 OFF 시 기존 위치와 일치, +조향 시 +Y/+Yaw, 무조향 직진, S자 경로 오차, 조향 Saturation, 파라미터 오류를 검사한다. Qt/VTK GUI는 Linux 컨테이너에서 통합 빌드할 수 없어 Windows에서 추가 컴파일·시각화 검증이 필요하다.

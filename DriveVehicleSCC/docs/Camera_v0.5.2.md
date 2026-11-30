# v0.5.2 Camera navigation patch

기존 v0.5.1의 VTK 9.7 호환 수정(AddViewProp, vtkTransformFilter)을 유지한다. Follow ego 상태에서 프레임마다 카메라 preset을 재설정하던 동작을 제거하고, 자차의 위치 변화량만큼 카메라 위치와 초점을 동일하게 이동한다. 사용자가 설정한 orbit, pan, zoom, projection은 유지한다.

| 조작 | 동작 |
|---|---|
| Chase / perspective 좌클릭 드래그 | 초점을 중심으로 Z-up orbit (추적 시 5~85도 elevation 제한) |
| Bird eye / Side 좌클릭 드래그 | 평행투영 방향을 유지하며 pan |
| 가운데 버튼 또는 Shift+좌클릭 드래그 | Pan |
| 마우스 휠 / 우클릭 드래그 | Zoom / dolly |
| Ctrl+좌클릭 | 기존 객체 선택 (orbit과 분리) |
| Driver + Follow ego | 고정 운전자 시점; 추적 해제 시 카메라 조작 가능 |
| Follow ego 해제 | 월드 좌표계 기준 자유 시점 (현재 투영 모드 유지) |
| Reset camera | 선택한 preset으로 복원하고 추적 재개 |
| Road overview | 도로 전체 시점; 추적 해제 |

전방 카메라 inset에서 시작하는 마우스 조작/객체 선택은 무시한다. 화면 밖에서 시작하지 않은 드래그는 마우스를 놓으면 끝난다. 일반 Reset 시 상대 카메라 위치 유지; Apply+Reset 또는 Graphics Settings의 장면 재구성 시 추적 중인 카메라 preset 초기화. 카메라 preset 변경 또는 Follow ego 재활성화도 preset 초기화. 카메라 변경은 차량/제어기 계산과 분리되어 있다.

## 교체 파일

`src/Scene.cpp`, `src/MainWindow.cpp`를 v0.5.1 프로젝트의 같은 경로에 덮어쓰고 Build. CMake 및 추가 라이브러리 변경 없음. Windows Qt/VTK 9.7 GUI 조작 검증은 사용자 환경에서 필요하다.

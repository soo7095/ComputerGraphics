Cube-v3: 자연스러운 무작위 감속 회전 (상단 면 정렬 제거)

1. cube-v3/mainwidget.cpp, mainwidget.h 백업
2. 이 ZIP의 파일 두 개를 cube-v3에 덮어쓰기
3. VS Code에서 CMake: Build -> 실행

변경 내용:
- 마지막 28% 구간의 주사위 면 강제 정렬(slerp) 제거
- throwTarget / throwMid 및 목표면 계산 제거
- 무작위 회전축 두 개, 서로 다른 방향과 회전량 유지
- throwSeconds 2.2초 동안 각 축별 ease-out으로 자연스럽게 감속
- 던진 후 마지막 회전 자세를 그대로 유지; 수평으로 정렬하지 않음
- Top Dice Value는 가장 위쪽을 향한 면의 눈 개수로 판정 (면이 수평일 필요 없음)

단순 회전 애니메이션이며 중력/충돌을 계산하지 않습니다.

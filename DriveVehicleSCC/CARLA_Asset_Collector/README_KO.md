# CARLA Asset Collector

DriveVehicleSCC v0.13-dev2.3 에셋 검토용. 기존 C++/Qt/VTK 프로젝트는 변경하지 않습니다.

## 실행 (Windows / VS Code PowerShell)
1. 이 ZIP을 원하는 폴더에 압축 해제합니다.
2. VS Code 터미널에서 압축 해제한 폴더로 이동합니다.
3. `python -m pip install -r requirements.txt`
4. `python download_assets.py` 를 실행합니다. 후보와 용량이 표시되면 `y` 입력.
   또는 `Download_Assets.bat` 더블클릭 (설치 및 실행 통합).
5. 생성된 `D:\CARLA_Assets\CARLA_Selected_Assets.zip`을 ChatGPT에 전달합니다.

목록만 확인: `python download_assets.py --plan` (USD 다운로드 없음).
차량만: `python download_assets.py --vehicles-only`
작은 시험: `python download_assets.py --vehicles-only --budget-mib 150 --group-mib 100`
출력 위치 변경: `python download_assets.py --output "D:\CARLA_Assets"`

## 선별 기준
- Tesla Model 3, Audi e-tron, Toyota Prius, Nissan Patrol 2021, Mitsubishi Fuso Rosa, European HGV 우선 후보.
- Town10HD/Props 및 vehicles/props의 이름을 기반으로 건물 최대 3그룹, 수목 최대 2그룹, 시설물 최대 3그룹. 도로/보도 재질 최대 2그룹(Town10HD/Materials 포함).
- 후보 카테고리를 번갈아 처리. 실제 수량은 저장소의 파일 구조와 용량, 참조 관계에 따라 달라집니다. 이름만으로 모델 의미를 확정할 수 없으므로 후속 검토 필요.
- 전체 Town10HD.usd는 최초 선택에서 제외. 개별 모델의 의존성으로 참조될 경우에도 전체 용량 제한을 적용합니다.
- 기본 500 MiB 전체 / 100 MiB 그룹별 원본 파일 크기 제한. 네트워크 재시도, 캐시 메타데이터, ZIP 오버헤드 및 기존 파일의 디스크 사용량은 이 제한에 포함되지 않습니다. 용량을 초과하는 후보는 제외하거나 미완료로 기록.
- 저장소 revision 고정, 원본 상대 경로 보존. USD 레이어의 외부 참조 및 텍스처 경로 수집, MDL의 문자열 기반 파일 참조 일부 수집, OpenUSD ComputeAllDependencies 재검사. 절대 경로, resolver 전용 경로, MDL 모듈 import, 일부 특수 참조는 자동 해석하지 못할 수 있습니다.
- NOTICE.md와 README 및 존재하는 메타데이터, 원본 MANIFEST.sha256 포함. 파일 크기, MANIFEST에 존재하는 항목의 SHA-256, ZIP CRC 검사. 라이선스는 저장소 표기 CC-BY 4.0, CARLA 팀 출처 표시 필요. 자동차 브랜드/로고 상표는 별도 권리입니다.

## 결과
- `asset_plan.json`: 후보 및 파일 크기
- `collection_report.json`: 실제 포함 목록, 누락/미해결 참조, 검증 결과
- `CARLA_Selected_Assets.zip`: 선별한 원본 및 보고서. 일부 미완료 후보가 들어갈 수 있으며 보고서에서 구분합니다.
- `cache`: 재실행 시 재사용되는 다운로드 캐시. 업로드 불필요.

오류가 발생하거나 ZIP이 생성되지 않으면 터미널 출력과 생성된 JSON을 전달해 주세요. 기존 ZIP이 있다면 오류 발생 시 자동 갱신되지 않을 수 있으므로 파일 수정 시간을 확인하세요.

## 검증 범위
제작 환경에서 Python 구문 검사 및 오프라인 모의 데이터 테스트 4개 통과. 실제 Hugging Face 파일 다운로드, OpenUSD 바이너리 레이어 분석, Windows 실행은 미검증(DNS 제한 및 pxr 미설치). 이 도구는 원본 수집용이며 VTK 변환 또는 실제 그래픽 검증 도구가 아닙니다. Isaac Sim 전용 MDL 재질은 후속 변환이 필요합니다.

Source: https://huggingface.co/datasets/jerry73204/carla-0.9.16-isaac-usd

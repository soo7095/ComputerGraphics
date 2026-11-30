# DriveVehicleSCC 프로젝트 인수인계

기준: v0.13-dev2.2, 2026-11-27 대화 기록. 이 문서는 개발 대화 기반이며, 현재 로컬 소스 및 실행 환경을 새로 검사한 결과가 아니다. 코드·빌드 로그·테스트로 확인하고 차이가 있으면 수정한다.

## 목적과 환경
- 차량 동역학과 SCC 등 제어기를 직접 구성하고 튜닝·검증할 수 있는 공학적 시뮬레이터. CarMaker와 같은 기능을 참고하되 동일 수준의 물리 정확성을 이미 확보한 것은 아니다.
- 기존 C++17/Qt6/VTK 환경을 유지하며 도시 주행환경, 가상 센서, 외부 제어기, 차량 동역학 연구 및 E2E/VLA 연구로 확장할 계획.
- 프로젝트 위치(사용자 터미널 기준): `D:/3dgrahpics/Autocomputergraphics2026/vtk/drive-vehicle-scc/v13/DriveVehicleSCC_v0.13_dev2.2`.
- 빌드 프리셋 과거 사용 예: `cmake --preset x64-release`, `cmake --build --preset build-release`. 실제 CMakePresets.json 및 설치 경로 확인 필요.

## 버전 이력 (대화에서 보고된 구현 범위)
| 버전 | 변경 내용 |
|---|---|
| v0.11 | Test Mode, Road Editor, 차량 동역학 및 SCC, 데이터 분석 |
| v0.12 | MegaKit 선별 에셋, 도시 자동 배치, World Editor, 차로 경로, IDM, 신호 대응, 자차 SCC 연계 |
| v0.13-dev1 | PBR, Normal/ORM, HDRI, SSAO, 건물·수목 다양화, 평면 편집, 교차로 위치 조절, 차량 애니메이션 |
| v0.13-dev2 | VTK 3D 객체 선택·변환, Asset Browser, Undo/Redo, 공원·주차장, 주간·황혼·야간, 품질 프리셋, 메시 캐시 |
| v0.13-dev2.1 | 사진 대신 합성 하늘, 환경광 및 광량 제어, 건물 밀집도 개선, 원거리 도시 배경 |
| v0.13-dev2.2 | 태양광 중심 그림자, 환경광·보조광 분리, 선택적 Filmic, High/Ultra, 도로 끝 차선 수정, 외부 에셋 가져오기 도구 |

이전 개발 환경에서는 C++ 코어 CTest 10/10 통과 및 Python VTK 오프스크린 렌더링을 보고했지만 Windows Qt6 C++ GUI 빌드·실행 및 GPU 성능은 검증하지 못했다. 사용자는 dev2.2가 로컬에서 실행됨을 확인했다. 현재 코드로 재시험할 것.

## 현재 문제 (사용자 관찰)
1. `City HDR image-based lighting` ON 시 화면이 뿌옇게 보임. OFF와 비교해 원인을 확인했다는 사용자 보고. 정확한 원인은 미확정(환경광 세기, HDR 입력, sRGB/linear 처리, PBR 조합 등 후보).
2. VTK 오류 반복: `vtkShaderProgram`, `Could not set shader program`, `attempt to add attribute without a bound program for attribute vertexMC`, `Error setting 'vertexMC' in shader VAO`. GLSL 컴파일/링크 상세 오류와 발생 조건은 미확정. Shadow/PBR/IBL/SSAO/FXAA/Filmic, 다중 renderer 및 actor 공유를 개별적으로 검증할 것.
3. 차량·건물·수목·도로 형상과 재질이 단순하여 사실성이 부족. 조명만으로 해결하기 어려움.
4. 그림자 효과가 이전 오프스크린 비교에서 약했음. 실제 Windows 환경에서의 그림자 정상 동작은 미확인.

## CARLA 외부 에셋
- Graphics Lab의 `Your car`에서 차체 색상 프리셋 또는 사용자 지정 색상과 Gloss·Metallic·Satin·Matte 마감을 선택할 수 있다. 오른쪽 B 미리보기에 즉시 반영되며 `Apply to my car`를 누르면 자차에 적용하고 Qt 설정에 저장한다. World Mode의 기본 자차 미리보기는 Tesla를 사용한다. 기존 A/B 도구는 `Advanced rendering`에 있다. Release GUI를 빌드했고, 기존 RelWithDebInfo CTest는 9/10 통과했다. 아카이브의 Windows 인코딩 오류와 GUI 시각 확인은 남아 있다.
- World Mode의 기본 Tesla 자차는 흰색으로, 주변차는 8색으로 표시한다. VS Code의 `DriveVehicleSCC dev2.2 (Tesla)` 실행 구성은 색상 변경을 빌드한 `out/build/x64-release`를 사용한다. `cmake --preset x64-release`와 `cmake --build --preset build-release --target DriveVehicleSCC -j 4`를 실행했으며, VTK에서 자차 도장값을 확인했다. GUI 시각 검증은 미수행이다.
- World Mode 자차에도 Tesla Model 3 기본 외형을 적용했다. 차체는 현재 차량 설정의 길이·폭·높이에 맞추고 바퀴는 설정된 차축·윤거·타이어 치수와 실제 시뮬레이션 바퀴 상태를 사용한다. 유효한 사용자 지정 자차 OBJ는 우선 적용하며, Tesla 메시가 없으면 기본 SUV를 사용한다. Test Mode는 기존 외형 경로를 사용한다. Windows GUI를 다시 빌드했고 VTK 검사에서 자차 12개 파트와 차축·바퀴 반경 정렬을 확인했다. CTest는 기존과 같이 9/10 통과했으며 아카이브의 Windows 인코딩 오류가 남아 있다. 새 외형의 GUI 시각 검증은 수행하지 않았다.
- 2026-11-28 로컬 적용: World Mode의 주변차 ID 0, 3, 6…에 Tesla Model 3 표시 모델을 연결했다. 차체·등화 8개 파트와 바퀴 4개의 VTP, 번호판 텍스처, 변환 메타데이터와 NOTICE는 `assets/city/carla/tesla_model3/`에 있다. 원본 리비전은 `38347e26ab35c223492235de06234b614430f664`이다.
- 렌더링에서 Tesla를 기존 주변차 길이 4.2 m에 맞춰 균일 축소하고, 앞 범퍼 위치와 기존 교통 좌표를 정렬한다. 기존 주행 상태로 앞바퀴 조향, 네 바퀴 회전과 후미등 색을 갱신한다. 나머지 주변차는 기존 모델을 쓰고, Tesla 메시 로드 실패 시에도 기존 모델로 표시한다. 유리·등화의 미해결 MDL은 단순 재질로 대체했다.
- Windows `cmake --build --preset build-relwithdebinfo -j 4`로 GUI를 빌드했다. `ctest --test-dir out/build/x64-relwithdebinfo --output-on-failure -j 4`는 9/10 통과했고, 아카이브 시험은 Windows 멀티바이트 코드 페이지 오류로 실패했다. 별도 VTK 검사에서 Tesla 액터 12개와 앞 범퍼 정렬, 바퀴 변환 갱신을 확인했다. GUI에서는 World Mode에서 기본 도시를 시작하고 주변차 중 Tesla의 외형, 교차로 앞바퀴 조향과 감속 시 후미등을 확인할 수 있다. 실제 GPU에서의 외관과 동작은 미검증이다.
- Hugging Face dataset: `jerry73204/carla-0.9.16-isaac-usd` (제3자 OpenUSD 변환 데이터). 원본 CARLA/개별 에셋 라이선스 및 NOTICE 확인 필요.
- 사용자 PC: `D:/CARLA_Assets`. CARLA Asset Collector로 다운로드 진행 중. `asset_plan.json`, `collection_report.json`, `cache/`, `CARLA_Selected_Assets.zip` 생성 예정. 실제 파일 구조와 완결성 확인 필요. 도시 에셋이 수집되지 않았을 가능성이 있음.
- 저장소에서 확인된 폴더: `vehicles/`, `Town10HD/Props/`, `Town10HD/Materials/`, `Town10HD/Town10HD.usd`, `Town10HD/main.xodr` 등.
- 최초 후보: Tesla Model 3, Audi e-tron, Toyota Prius, Nissan Patrol, Mitsubishi Fuso Rosa, European HGV. 실제 확보 여부 확인할 것.
- 전체 USD 지도 및 데이터셋을 무조건 다운로드하지 않는다. 작은 차량 1종부터 USD의 레이어·참조·payload·재질·텍스처·단위·upAxis·변환을 확인한다. 차체/바퀴 분리 가능성을 검증하고 VTK에서 로딩 가능한 VTP/glTF 등으로 변환한다. 실제 재질 변환 및 투명도는 독립 시험한다.
- 원본 메시 치수와 시뮬레이션 차량 치수를 구분한다. 차체 원점·바퀴 피벗·조향 축·좌표계·단위를 기록한다. 기존 주변차 모델의 차량 길이 고정 여부를 확인하고 버스/트럭을 승용차와 동일한 물리 모델로 무조건 적용하지 않는다.

## 2026-11-28 Town10HD 도시 적용

- World Mode 기본은 기존 동서 도로의 x=25–125 m 구간을 개선한 프리셋이다. World Editor의 `CARLA city...`에서 `100 m corridor`와 `Expanded city`를 선택할 수 있다. 확장 시 다른 블록에도 호텔·주거용 모듈, 수목과 가로등이 섞여 배치된다. 기존 기본 도시와 혼합 지구, 저장된 도시 문서는 계속 사용할 수 있다. 도로망 좌표, NPC 경로, 신호 타이밍, 차량 동역학과 SCC 파라미터는 유지했다.
- 원본 리비전 `38347e26ab35c223492235de06234b614430f664`에서 가로등, 신호등 헤드, 야자수 두 후보, 두 MDL 모듈, OpenDRIVE와 필요한 텍스처를 약 18.8 MiB 선별 확보했다. 13개 파일의 SHA-256을 검증했으며 기존 원본 및 ZIP은 유지했다. Town10HD OpenDRIVE에는 도로 레코드 108개와 교차로 9개가 있다. 교차로·블록 구성의 참고 자료로 사용했고, DriveVehicleSCC 지형에 통째로 덮지 않았다. [CARLA Town 10](https://carla.readthedocs.io/en/latest/map_town10/) · [OpenUSD 원본](https://huggingface.co/datasets/jerry73204/carla-0.9.16-isaac-usd)
- 실제 적용한 도시 에셋은 호텔, 조립형 주거 블록, 벤치, 표지판 부품, 가로등, 신호등 부품, 야자수, 아스팔트다. 보도·연석, 횡단보도, 맨홀·배수구, 잔디와 콘크리트에는 기존 프로젝트 에셋을 활용한다. 변환본은 `assets/city/carla/town10hd/`와 `assets/city/carla/traffic/`에 있고, 각 디렉터리에 NOTICE와 원본·변환 메타데이터가 있다.
- Tesla 자차 및 주변차 표시를 유지했다. 개선 도시에는 Prius 세단과 Patrol SUV의 차체와 개별 조향·회전 바퀴가 추가되었다. 시각 모델은 기존 교통 길이 4.2 m에 맞춰 균일 스케일로 표시한다. Fuso Rosa는 원본 크기의 정적 주차 배치에 사용했다. 움직이는 대형 버스·트럭은 차량 길이를 간격, 교차로 점유, 정지선 계산에 일관되게 반영하는 후속 작업이 필요하다. European HGV 전체 그룹 계획 용량은 약 175.7 MiB이며 이번에는 받지 않았다. 차량과 일부 건물의 미해결 유리·등화 MDL은 근사 재질로 표시한다.
- `tools/convert_carla_city.py`와 `tools/convert_carla_traffic.py`를 Blender 백그라운드에서 실행하고, `--` 뒤에 캐시 리비전 경로와 별도의 출력 디렉터리를 전달한다. 메시의 UV와 노멀을 보존하고, 텍스처를 최대 1024px로 변환한다. 차량 메시를 파트별로 간소화하고 일부 도시 부품에 별도 LOD VTP를 생성한다. High는 경량 메시와 태양 그림자, Ultra는 원본 수준 도시 메시와 태양 그림자를 사용한다. LOD는 품질 설정 기준이다. Asset Browser는 기존 도시 매니페스트 경로를 사용한다. Collector에는 명시적 `--include REPO_PATH` 수집, 상대 MDL 모듈 참조 해석, 가로등의 수목 오분류 방지를 추가했다.
- HDR IBL 기본값은 OFF다. 실험적으로 켜면 선형 조명 입력의 밝기 90백분위로 노출을 맞추고 과도한 하이라이트만 제한한다. 별도 하늘 이미지는 해당 보정의 대상이 아니다. CARLA 아스팔트는 MDL의 선형 컬러 입력을 VTK sRGB 컬러 텍스처로 변환하고, 선형 노멀 및 ORM 거칠기 채널을 사용한다. 야자수의 Opacity는 RGBA 텍스처에 보존한다. High·Ultra에서 FXAA, SSAO, Filmic, IBL은 자동으로 함께 켜지지 않는다. 별도 Color Grading 및 보고된 셰이더 오류의 원인 확정은 미완료다.
- 빌드 명령은 `cmake --preset x64-relwithdebinfo`, `cmake --build --preset build-relwithdebinfo -j 4`, `ctest --test-dir out/build/x64-relwithdebinfo --output-on-failure -j 4`다. 최종 VS Code 실행 구성은 이 빌드를 가리킨다. CTest는 9/10, Collector 단위시험은 4/4 통과했다. 아카이브 시험은 이전과 같은 Windows 멀티바이트 인코딩 오류다. [시점별 전후 렌더링과 Intel GPU 측정값](../results/v0.13-dev2.2/carla-city/)
- 최종 Qt GUI에서 World Mode에 진입해 주변차 18대와 자차 25.94초 시점의 SCC 정지 상태를 확인했다. 당시 GUI 상태 표시줄은 18.7 display FPS를 표시했다. Intel Iris Xe의 별도 Windows VTK 1920×1080, 두 뷰, 12프레임 시험은 시범 구간 30.3 FPS, 확장 도시 11.5 FPS였다. 장면 구성은 각각 약 0.99초, 0.81초였다. DXGI 어댑터 0의 프로세스 로컬 메모리 사용량은 약 849 MiB, 900 MiB였으며 iGPU 전용 VRAM 용량을 뜻하지 않는다. 장면은 동일 프로세스에서 순차 구성했으므로 로딩 수치는 콜드 스타트 비교로 해석하지 않는다. 독립 그림자/IBL 렌더에서 기존 `vertexMC` 오류는 재현되지 않았다.

## 다음 작업: v0.13-dev2.3
1. 실제 로컬 소스 및 에셋 인벤토리 조사, 현재 빌드 및 CTest 기준선 확립. 사용자 실행 로그에서 VTK/OpenGL/GPU/드라이버와 셰이더 실패 최초 원인을 수집.
2. HDRI 기본 OFF, 텍스처+Phong 기준 → PBR → HDRI → Shadow를 별개 시험. 안정적 기본 경로 유지. 그림자와 톤매핑/SSAO/FXAA의 조합은 별도 검증 후 채택. 메인과 운전자 시점의 상태 충돌 점검.
3. CARLA 차량 1종 변환 및 렌더링, 차체와 바퀴 움직임을 기존 상태에 연계. 원본과 변환 결과 비교 후 추가 차종 확대.
4. 실제 확보 가능한 건물·수목·신호등·도로 재질을 선별 적용. 약 100m 시범 도로에서 시각적 개선 및 성능을 확인한 뒤 전체 도시로 확장. 원본 에셋 불충분 시 목록과 필요한 파일을 보고.
5. 메시/텍스처 캐시, 선택적 간소화, LOD 등 적용. FPS와 VRAM은 사용자 GPU에서 측정. Full HD 60FPS는 목표이지 검증 결과가 아님.
6. 기존 모드 및 차량 동역학 회귀시험, Windows GUI 빌드와 실행 검증, 변경 및 미검증 사항 기록.

## 후속 로드맵 (아직 구현 완료 아님)
- dev3: 자유형 도로·다차로·교차로 연결·경로 탐색·차로변경, 자차 회전 주행.
- v0.13 정식: 통합 안정화·성능 최적화.
- v0.14: RGB/Depth/Semantic, LiDAR/Radar, Ground Truth 및 외부 제어기 연계.
- v0.15 이후: 차량 동역학·구동계 확장, 모델 식별, 반복시험/KPI/실차 상관성 평가, AI 학습 데이터와 E2E/VLA 연계.

## 컴퓨터그래픽스 발표 보완 자료

- Graphics Lab의 Tesla 미리보기는 활성 VTP의 점·폴리곤·파트 수를 표시한다. 기존 SUV의 절차 메시 통계는 해당 미리보기에서 유지한다.
- 실제 Qt 시연과 동일 조건 VTK 비교 이미지, Intel Iris Xe 렌더링 벤치마크 14조건의 원시 CSV를 `Presentation_Materials_Additional/`에 정리했다. Configure 및 RelWithDebInfo 빌드 완료. CTest는 9/10 통과했고 `scc_archive_test`의 Windows 유니코드 인코딩 실패가 남았다. 상세 측정 조건과 미검증 범위는 `ADDITIONAL_MATERIALS_GUIDE_KO.md`에 기록했다.

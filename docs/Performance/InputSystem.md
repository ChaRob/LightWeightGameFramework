# InputSystem 메모리 및 오류 처리 검증

## 1-5 자동 검증

대상은 PR #39 병합 커밋 `28aa919`의 InputSystem이다. 테스트는 Window와 GPU 없이 실제 입력 처리 함수를 호출한다.
`BUILD_TESTING=ON`으로 구성한 Debug와 Release 빌드에서 다음 명령으로 재현할 수 있다.

```powershell
cmake --build <빌드경로> --target InputMemoryTests
ctest --test-dir <빌드경로> -R '^InputMemoryTests$' -V
```

Windows CI의 **Input memory measurements** 단계에서도 해당 실행의 측정값을 확인할 수 있다.
테스트가 의도적으로 발생시키는 초기 할당 실패, 잘못된 Unicode, 두 종류의 Overflow 진단은 정상이다.
최종 판정은 CTest 결과로 확인한다.

### 버퍼 재사용

GCC x64 독립 Debug / Release 빌드에서 아래 값이 동일했다. Windows MSVC의 객체 크기는 빌드 설정에 따라 달라질 수 있다.

| 항목 | 관측값 |
| --- | ---: |
| sizeof(InputEvent) | 48 B |
| sizeof(InputFrameState) | 448 B |
| sizeof(InputSystem), 힙 제외 | 984 B |
| 두 버퍼 초기 capacity | 256 / 256 |
| 두 버퍼 확장 횟수 | 4 / 4 |
| 확장 후 capacity | 4,096 / 4,096 |
| 준비 후 추가 reserve | 0회 |

두 버퍼에 각각 4,096건을 기록한 뒤 빈 프레임 2개와 4,096건 프레임 2개를 64회 반복했다.
각 버퍼가 두 부하를 모두 거치며 주소와 capacity를 유지했다. 양쪽 capacity에 이벤트 크기를 곱한 값은 초기 24 KiB,
확장 후 384 KiB다. 할당기 오버헤드, 확장 중 임시 저장 공간, 프로세스 전체 RAM은 이 계산에서 제외한다.

MSVC Debug에서는 같은 256프레임 동안 CRT의 할당 및 재할당 시도를 별도 확인한다.
초기화, 1,024건 기록, 프레임 공개, 추가 입력, 종료를 32회 반복하기 전후에 일반 힙 블록 수와 바이트 총량도 비교한다.
두 검사는 전용 테스트 실행 파일에서 수행하며 측정 구간 밖의 할당과 외부 라이브러리의 누수 여부는 판정하지 않는다.

### 실패와 복구

- 첫 번째 또는 두 번째 초기 reserve에서 각각 실패를 주입했다. 초기화가 실패하고 두 버퍼가 모두 해제된 뒤 재초기화에 성공했다.
- Shift와 8번 버튼을 누른 상태에서 확장에 실패하도록 설정했다. 256건을 순서대로 유지했고 실패 시도는 한 번이었다.
  휠, 이동, 포커스 상실, 강제 해제 2건, 창 이탈까지 6건이 누락됐다. 무효 문자, 중복 포커스 상실, 비활성 휠은 누락 수에서 제외됐다.
  해제 상태와 누적 이동량, 휠은 정상 반영됐다.
- 다음 구간에서 정상 기록을 재개했다. 실패했던 버퍼를 다시 사용해 4,097건을 전달했을 때 4,096건을 보존하고 1건을 누락했다.
  이후 빈 프레임에서 누락 수와 Overflow가 초기화됐다.

이 결과는 내부 입력 검증에 한정된다. SampleGame의 변경 전후 성능 비교와 MazeRunner 회귀는 별도 단계에서 다룬다.

## 1-6 검증 기록과 재측정

[Windows x64 CI 실측](https://github.com/ChaRob/LightWeightGameFramework/actions/runs/52433105598)에서
MSVC Debug / Release 모두 이벤트 48 B, 프레임 상태 448 B였다. InputSystem은 각각 1,000 B / 984 B였다.
두 버퍼 모두 256개에서 4회씩 확장해 4,096개에 도달했고 준비 후 추가 reserve는 없었다.
Debug CRT에서 준비 후 256프레임 동안 할당 시도 0회, 초기화와 종료 32회 후 일반 블록 순증가 0개, 0 B였다.
Release에서는 CRT Debug 전용 수치를 측정하지 않았다.

### 변경 전 SampleGame

- 기준 커밋 `adb0103`, Windows 10 Home 빌드 19045, i7-12700, RAM 15.79 GiB, GTX 1660 SUPER 드라이버 560.94.
- x64 Release, Ninja, DIRECTORY, 1280×720, PresentMon. VSync 및 FPS 제한 설정, 백그라운드 부하는 미기록이다. 약 75 FPS가 관측됐으나 제한 원인은 확정하지 않았다.
- SampleGame.exe 984,576 B, 에셋 8개 251,322 B, 합계 1,235,898 B. 시스템 런타임과 빌드 산출물 전체 크기는 포함하지 않았다.
- 실행 요청부터 메인 창 핸들 확인까지 107, 78, 80, 79, 79 ms. 평균 84.6 ms, 중앙값 79 ms. 첫 화면 표시 시간은 별도다.
- 작업 관리자 Idle 순간 표시값은 메모리 29.53 MiB, CPU 0%, GPU 5%였다. 실행 중 CPU, GPU, RAM의 구간 평균은 없다.

시나리오별 원본 MsBetweenPresents를 합쳐 평균과 백분위수를 구했다. FPS는 1,000 / 평균 간격(ms)이다.
초기 x86 측정은 제외했다. Heavy는 1회 참고값이며 입력량을 자동 재현하지 않았다.

| 조건 | 횟수 | 프레임 | FPS | 회차 FPS 범위 | 평균 ms | P95 ms | P99 ms | 최대 ms |
|---|---:|---:|---:|---|---:|---:|---:|---:|
| Idle | 3 | 13,485 | 74.978 | 74.955~74.989 | 13.3373 | 13.9463 | 14.3892 | 53.5458 |
| Normal | 3 | 13,485 | 74.994 | 74.989~75.005 | 13.3344 | 13.9649 | 14.3173 | 25.5774 |
| Heavy | 1 | 4,495 | 74.989 | 단일 측정 | 13.3352 | 13.9341 | 14.2484 | 23.9053 |

### 변경 후 측정 절차

저장소 루트에서 같은 PC, x64 개발 환경, 드라이버, 전원 설정과 화면 주사율을 유지한다.
빌드 디렉터리는 기존 기준 빌드와 분리한다. 실행 중인 SampleGame을 닫고 다음과 같이 실행한다.

```powershell
cmake -S . -B out/build/input-x64-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DLWGF_SAMPLE_ASSET_MODE=DIRECTORY
cmake --build out/build/input-x64-release
ctest --test-dir out/build/input-x64-release --output-on-failure
.\tests\Manual\Measure-Input.ps1 -PresentMon .\PresentMon.exe
```

- PresentMon CLI의 실제 경로를 지정한다. 옵션을 생략하면 빌드 정보와 시작 시간만 측정한다. 기존과 동일한 CLI 옵션을 사용한다.
- 시작 시간은 10 ms 간격으로 5회 실행을 관찰한다. 실행 요청 시점부터 메인 창 핸들을 확인할 때까지 측정한다.
- 안내가 나오면 Enter를 눌러 시나리오별로 게임을 실행한다. 5초 대기 후 60초씩 측정하며 같은 시나리오의 회차는 자동으로 이어진다. Idle은 무입력, Normal은 이동·클릭·드래그, Heavy는 지속적인 마우스 이동과 키 반복이다. 게임에 포커스를 유지하고 ESC는 누르지 않는다.
- 작업 관리자에서 SampleGame의 동일한 메모리 열과 CPU, GPU, GPU 엔진을 확인한다. 스크립트는 이 순간값을 자동 수집하지 않는다. 이전과 다른 부하나 설정은 결과와 함께 기록한다.
- 결과는 `out/input-날짜-시간`의 build.json, 원본 CSV, 회차별 summary.csv에 저장된다. 원본 CSV를 합쳐 위 표와 동일한 기준으로 계산한다. 회차별 P99를 평균 내지 않는다.
- 기존 CSV만 다시 읽으려면 `.\tests\Manual\Measure-Input.ps1 -Csv .\idle_01.csv`를 사용한다.
- 변경 후 동일 환경 측정은 대기 중이다. CI 실행 파일 크기와 이전 PC의 크기를 직접 비교하지 않는다.

### 수동 검증 상태

| 항목 | 확인 내용 | 남은 확인 |
|---|---|---|
| 마우스 | 이전 Windows 로그에서 이동, 수직 휠, 버튼 1~3 확인 | 수평 휠 및 버튼 4~8은 장치 입력 미확인 |
| 문자 | ABC123!한글 확정 문자 순서 확인 | IME 조합 및 후보 창은 범위 밖 |
| 포커스·커서 | W와 Alt 강제 해제, 외부 드래그, Confined / Disabled의 요청 유지와 적용값 복귀 확인 | 복귀 후 물리적 제한 여부는 로그만으로 확정 불가 |
| 키와 이벤트 순서 | 자동 테스트 및 모의 입력 확인 | 메뉴 4에서 좌우 Modifier, Repeat 및 장치 간 순서 확인 |
| 프레임 지연 | 자동 테스트 및 모의 입력 확인 | 메뉴 5에서 짧은 입력 후 다음 프레임 초기화 확인 |
| SampleGame | 기존 입력 API 유지 | 최종 빌드의 WASD, 드래그, 오디오, ESC 종료 확인 |

수동 검사는 [README](../../README.md)의 안내를 따른다. MazeRunner 검증은 1-7에서 수행한다.

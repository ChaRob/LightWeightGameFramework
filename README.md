# LightWeightGameFramework

LightWeightGameFramework(LWGF)는 저사양 Windows PC에서도 작은 2D 게임을 코드 중심으로 개발할 수 있도록 만드는 개인용 C++ 게임 Framework입니다.

이 저장소에는 Framework 코드, 문서, Framework 동작 확인을 위한 최소 Sample만 둡니다. 실제 게임 프로젝트는 별도의 Git 저장소에서 관리하고 LWGF를 Git Submodule로 참조합니다.

## v0.1.0 입력 시스템

새 입력 코드는 `app.GetInput()`을 사용합니다. 기존 Application 조회 함수는 호환용입니다. [검증 기록과 측정 결과](docs/Performance/InputSystem.md)를 참고하세요.

## 기본 구조

예시:

```text
GameProject/
├─ CMakeLists.txt
├─ CMakePresets.json
├─ src/
├─ assets/
└─ external/
   └─ LightWeightGameFramework/   <- Git Submodule
```

게임 코드는 LWGF 저장소 내부에 넣지 않습니다.

## 게임 프로젝트에 LWGF 추가

게임 프로젝트 루트에서 다음 명령을 실행합니다.

```bash
git submodule add https://github.com/ChaRob/LightWeightGameFramework.git external/LightWeightGameFramework
```

이 명령을 실행하면 `.gitmodules` 파일과 LWGF Submodule 참조가 게임 저장소에 추가됩니다.

Submodule은 LWGF의 특정 Commit을 가리키므로 게임마다 서로 다른 LWGF 상태를 사용할 수 있습니다.

## CMake에서 LWGF 연결

게임 프로젝트의 `CMakeLists.txt`에서 LWGF를 하위 프로젝트로 추가합니다.

```cmake
add_subdirectory(
    external/LightWeightGameFramework
)
```

게임 실행 Target에서는 `LWGF::Framework`를 링크합니다.

```cmake
target_link_libraries(
    GameProject
    PRIVATE
        LWGF::Framework
)
```

최소 구성 예시는 다음과 같습니다.

```cmake
cmake_minimum_required(VERSION 3.20)

project(
    GameProject
    VERSION 0.0.1
    LANGUAGES C CXX
)

add_subdirectory(
    external/LightWeightGameFramework
)

add_executable(
    GameProject
    src/main.cpp
)

target_compile_features(
    GameProject
    PRIVATE
        cxx_std_20
)

target_link_libraries(
    GameProject
    PRIVATE
        LWGF::Framework
)
```

## Submodule이 포함된 게임 저장소 Clone

새 PC에서 게임 저장소를 처음 Clone할 때는 Submodule까지 함께 받는 방법을 권장합니다.

```bash
git clone --recurse-submodules <게임 저장소 URL>
```

예시:

```bash
git clone --recurse-submodules https://github.com/ChaRob/LWGF-MazeRunner.git
```

일반 `git clone`으로 이미 저장소를 받은 경우에는 다음 명령을 한 번 실행합니다.

```bash
git submodule update --init --recursive
```

## LWGF 버전 변경

Git Submodule은 Branch 자체가 아니라 특정 Commit을 기록합니다.

게임 개발 중 새로운 LWGF 버전이 필요하다면 Submodule 디렉터리에서 원하는 Tag 또는 Commit으로 이동한 뒤 게임 저장소에서 변경된 Submodule 참조를 Commit합니다.

예시:

```bash
cd external/LightWeightGameFramework
git fetch --tags
git checkout v0.2.0
cd ../..
git add external/LightWeightGameFramework
git commit -m "chore: update LWGF to v0.2.0"
```

개발 중에는 필요한 Commit을 직접 참조할 수 있습니다. 게임의 안정적인 체크포인트나 Release에서는 가능하면 LWGF Tag가 지정된 Commit을 사용하는 것을 권장합니다.

## 다른 PC에서 Submodule 상태 적용

게임 저장소에서 Submodule 참조가 변경된 Commit을 Pull한 뒤 다음 명령을 실행합니다.

```bash
git submodule update --init --recursive
```

이 명령은 게임 저장소가 기록하고 있는 LWGF Commit으로 Submodule을 맞춥니다.

## 입력 상태 조회

`Application::BeginFrame()` 이후 `const auto& input = app.GetInput();`으로 현재 프레임의 입력을 조회합니다.
기존 `app.IsKeyPressed(Key::W)` 등의 키보드·마우스 API는 호환용이며 향후 제거될 수 있습니다.
새 코드에서는 `input.IsKeyPressed(Key::W)`, `input.IsMouseButtonDown(MouseButton::Left)`, `input.GetMousePosition()`을 사용합니다.
마우스 위치는 창의 좌측 하단이 원점이며 다음 BeginFrame까지 유지됩니다.

같은 프레임에 눌렀다 떼면 Pressed와 Released가 모두 true입니다. 마지막 눌림 상태는 Down으로 확인합니다.
키를 길게 눌러 발생한 OS 반복 입력은 Pressed를 다시 발생시키지 않습니다.

개발용 테스트는 기본적으로 꺼져 있습니다. CMake 구성 시 `-DBUILD_TESTING=ON`을 지정하고 빌드한 뒤
`ctest --test-dir <빌드 디렉터리> --output-on-failure`로 실행합니다.

## 프레임 입력 이벤트

키보드(Press, Release, OS Repeat), 마우스 8버튼, 이동, 휠, 확정 문자를 수신 순서대로 기록합니다.
포커스 전환과 창 경계 진입·이탈도 같은 순서로 조회할 수 있습니다.

- `GetMouseDelta()`는 오른쪽과 위쪽을 양수로 하는 프레임 이동량입니다. `GetMouseWheel()`은 수평·수직 스크롤 누적값입니다. 두 값은 소수점을 보존하며 입력이 없는 프레임에는 0입니다.
- `event.GetIf<MouseWheelEvent>()`로 각 스크롤의 위치와 이동량을 확인합니다. `MouseButton::Button4`부터 `Button8`까지도 기존 버튼 API로 조회합니다. 실제 수신 여부는 장치와 OS에 따라 달라집니다.
- `event.GetIf<TextInputEvent>()`의 `codePoint`는 플랫폼이 전달한 확정 문자 하나입니다. 키 반복과 문자 입력은 독립적입니다. IME 조합, 후보 창, 문자열 편집은 이번 범위에서 제외합니다.

```cpp
const auto& input = app.GetInput();
for (const auto& event : input.GetEvents())
{
    const auto* key = event.GetIf<KeyboardEvent>();
    if (key && key->key == Key::S && key->action == InputAction::Press
        && event.GetModifiers().IsCtrl())
    {
        // Ctrl을 같은 프레임에 뗐어도 S를 누른 시점의 상태로 처리합니다.
    }
}
```

- `event.GetModifiers()`는 해당 입력 직후의 상태이며 `input.GetModifiers()`는 BeginFrame에서 확정된 상태입니다.
- `GetEvents()`는 여러 번 읽어도 내용이 유지됩니다. 반환된 span과 내부 포인터·참조는 다음 BeginFrame 시작 또는 종료 시 만료됩니다. 오래 보관할 이벤트는 값으로 복사하세요.
- 두 버퍼는 각각 256개로 시작하며 필요한 경우 두 배씩 확장하고 종료까지 재사용합니다.
- 수집 구간당 4,096개를 초과하거나 확장에 실패하면 그 구간의 남은 이벤트 기록을 중단합니다. `HasEventOverflow()`와 `GetDroppedEventCount()`로 누락을 확인하세요. 기록된 부분의 순서는 유지되며 현재 입력 상태는 계속 갱신됩니다.

### 포커스와 커서 제어

`IsFocused()`와 `IsCursorInside()`는 프레임에 공개된 서로 독립적인 상태입니다.
포커스를 잃으면 FocusEvent 뒤에 눌린 키와 마우스 버튼의 Release 이벤트가 각각 열거형 순서로 기록됩니다.
강제 해제는 `ReleaseReason::FocusLost`로 구분합니다. 창 밖으로 나가는 것만으로는 강제 해제하지 않습니다.
포커스가 없는 동안에는 일반 입력을 무시하며 복귀 시 눌림 상태를 자동 복원하지 않습니다.

```cpp
auto& input = app.GetInput();
if (input.IsKeyPressed(Key::F))
    input.SetCursorMode(CursorMode::Confined);
if (input.IsKeyPressed(Key::ESCAPE))
    input.SetCursorMode(CursorMode::Normal);
```

- Normal은 일반 커서, Hidden은 숨김, Confined는 표시 및 창 내부 제한, Disabled는 숨김 및 무제한 가상 좌표입니다. Disabled의 좌표는 화면상의 물리적 위치와 다를 수 있습니다.
- `GetCursorMode()`는 요청, `GetEffectiveCursorMode()`는 확인한 GLFW 설정을 즉시 반환합니다. 적용 상태가 불확실하면 `std::nullopt`입니다. 실제 OS 제한은 별도로 확인하세요.
- `SetCursorMode()`는 포커스가 있으면 즉시 적용하며 실패 시 false를 반환하고 이전 모드 복구를 시도합니다. 포커스를 잃으면 일시적으로 Normal로 전환합니다. 이때 true는 요청 수락을 뜻하며 복귀 시 최신 요청을 프레임 공개 전에 적용합니다.
- ESC 처리, 드래그 취소, 게임 일시정지 정책은 게임에서 결정합니다.

### Windows 수동 입력 테스트

`BUILD_TESTING=ON`으로 빌드한 뒤 Ninja 기준으로 빌드 폴더의 `tests/InputManualTests.exe`를 실행합니다.
콘솔에서 항목을 선택하고 열린 검은 창에 입력하세요. ESC로 창을 닫은 뒤 콘솔에 p(통과), f(실패) 또는 Enter(미검증)를 입력합니다.

1. 마우스를 오른쪽·위쪽으로 이동해 양의 Delta를 확인합니다. 가능한 버튼의 누름·해제와 휠의 개별 값 및 프레임 합계를 확인합니다.
2. 영문, 숫자, 기호를 입력하고 한글 ‘한’을 입력한 뒤 공백으로 확정합니다. 콘솔에서 `U+D55C`를 확인합니다. 한글 조합 중 표시나 글꼴 렌더링은 검사하지 않습니다.
3. Focus and cursor에서 숫자 키 1~4로 Normal, Hidden, Confined, Disabled를 전환합니다. W를 누른 채 Alt+Tab으로 나가서 키를 떼고 복귀합니다. FocusLost 해제, 요청 유지, 적용 모드 복구, 마우스를 움직이지 않았을 때 좌표 점프에 따른 가짜 Delta가 없는지 확인합니다. Normal에서 창 밖으로 드래그한 뒤 놓으면 플랫폼에서 전달한 일반 Release가 표시되어야 합니다.

4. Keys and order에서 W를 길게 누릅니다. 처음에는 Down/Pressed/Released가 1/1/0, 유지 중에는 1/0/0입니다. F2로 상세 출력을 켜고 좌우 Shift와 W, 클릭을 조합합니다. 각 Modifier의 두 자리는 왼쪽·오른쪽 순서입니다. Repeat에서 Pressed가 다시 켜지지 않는지 확인합니다.
5. Frame delay에서 Space를 누른 직후 0.5초 안에 W를 짧게 눌렀다 뗍니다. 같은 구간에 두 전환이 수집되면 0/1/1, 다음 빈 프레임에는 0/0/0입니다. 실제 장치에서 Overflow가 발생하지 않아도 정상입니다. 정확한 용량과 누락 수는 InputMemoryTests로 검증합니다.

각 항목을 종료하고 다른 메뉴를 다시 실행해 창 생성과 커서 복구를 확인합니다.
성능은 [측정 절차](docs/Performance/InputSystem.md)에 따라 상세 로그가 없는 SampleGame에서 확인합니다.

## 키보드 입력

`<framework/Key.h>`의 `Key`는 GLFW 3.5.1에서 정의한 **120개의 실제 키 식별자**를 모두 지원합니다. 기존 `Key::W`, `Key::ESCAPE`, 방향키 API는 그대로 사용할 수 있습니다.

- 문자/숫자 행: `Key::A` ~ `Key::Z`, `Key::NUM_0` ~ `Key::NUM_9`, `Key::SPACE`, 기호 키
- 이동/편집: 방향키, `Key::ENTER`, `Key::TAB`, `Key::BACKSPACE`, `Key::DELETE_KEY`, `Key::HOME`, `Key::END`, `Key::PAGE_UP`, `Key::PAGE_DOWN`
- 기능/특수: `Key::F1` ~ `Key::F25`, `Key::PRINT_SCREEN`, `Key::PAUSE`, `Key::CAPS_LOCK` 등
- 숫자패드/수정키: `Key::KP_0` ~ `Key::KP_9`, `Key::KP_ENTER`, `Key::LEFT_SHIFT`, `Key::RIGHT_CONTROL`, `Key::LEFT_ALT`, `Key::RIGHT_SUPER` 등

`Application::BeginFrame()` 이후 `IsKeyDown`(누르고 있음), `IsKeyPressed`(이번 프레임에 눌림), `IsKeyReleased`(이번 프레임에 떼어짐)를 사용합니다.

```cpp
if (_app.GetInput().IsKeyPressed(Key::SPACE))
{
    // 점프 등 1회 동작
}

if (_app.GetInput().IsKeyDown(Key::LEFT_SHIFT) && _app.GetInput().IsKeyDown(Key::NUM_1))
{
    // Shift + 숫자행 1
}

if (_app.GetInput().IsKeyReleased(Key::KP_ENTER))
{
    // 숫자패드 Enter를 뗀 순간
}
```

`NUM_1`은 숫자행, `KP_1`은 숫자패드 키입니다. 입력은 GLFW 키 코드 기준이며 문자 입력(한글 IME/유니코드), OS가 가로채는 단축키, 키의 스캔코드 구분은 지원 범위에 포함되지 않습니다. 현재 프레임 폴링 방식이므로 두 프레임 사이에 눌렀다 떼는 매우 짧은 입력은 놓칠 수 있습니다.

## 문서

- [Goals](docs/Goals.md): LWGF의 목적, 범위, 개발 원칙

## 기본 원칙

- 실제 게임 코드는 LWGF 저장소와 분리합니다.
- 게임 프로젝트는 LWGF를 Git Submodule로 참조합니다.
- LWGF 소스 코드를 게임 저장소에 복사하지 않습니다.
- 게임별로 필요한 LWGF Commit을 독립적으로 유지합니다.
- Framework 기능은 실제 게임 개발에서 필요성이 확인된 뒤 추가합니다.

## Text rendering

- [Text rendering V1](docs/TextRendering.md): font asset loading, ASCII HUD text, limits and verification.

## Audio V1

LWGF는 miniaudio를 이용하여 짧은 효과음을 메모리에 로드한 뒤 중첩 재생하고,
BGM을 스트리밍 방식으로 반복 재생할 수 있습니다.
Audio 초기화 실패는 Game이 처리하며, 파일 로드 실패 시 다른 사운드에 영향이 없습니다.
전체 효과음 동시 재생 수에 한도를 두고, 초과 요청은 거절합니다.

Sample: SPACE = 효과음, M = BGM, P = 일시정지, R = 재개, N = 정지.

- [Audio V1 사용법 및 정책](docs/Audio.md)

## Sprite Rendering & Animation V1

- [Sprite Rendering & Animation 사용법 및 정책](docs/SpriteRendering.md): Texture filtering, pixel regions, Loop/Once playback, Sample 검증.

## Asset Package V1

- [Asset Package V1 사용법 및 정책](docs/AssetPackage.md): Directory/Package 모드, AssetReader, Packer CLI, CMake 자동 패키징 및 배포 검증.

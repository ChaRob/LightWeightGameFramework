# LWGF 기능 확장 계획 및 설계 결정 기록

- 상태: LWGF 1. Input System의 Product Goal / Requirement / Policy / Technical Design 전체 설계 합의 완료. 구현 및 검증은 미수행.
- 다음 단계: **설계 PR 최종 검토 및 병합 후 별도 feature 브랜치에서 Input System 구현 시작**. LWGF 2~6은 후속 설계 대상이다.
- 이 문서는 구현 완료를 의미하지 않는다. 합의한 정책을 동일 Draft PR에 커밋으로 누적하고, 후보 및 미결정 사항을 구분한다.
- 관련 기획: [MazeRunner PR #32, Step 7.2](https://github.com/ChaRob/LWGF-MazeRunner/pull/32)
- 기본 원칙: [Goals.md](Goals.md) 유지.

## 1. 배경 및 Product Goal

LWGF를 사용하는 MazeRunner의 Puzzle / Endless / Editor / Custom Mode를 설계하면서 입력, 문자 표시·편집, 렌더링, UI 및 Viewport의 공통 기능 필요성이 확인되었다. MazeRunner의 후속 구조 설계를 잠시 중단하고 LWGF 확장 설계를 진행한다.

**Game First, Keep It Lightweight.** 범용 게임 엔진을 만드는 것이 목적이 아니다. 작은 2D 게임을 코드 중심으로 개발할 때 플랫폼 처리의 반복, 개발 시간 및 실수를 줄이면서 경량성과 자유도를 유지한다. 실제 필요성이 확인된 기능부터 최소 구현·검증하고 과도한 추상화 및 측정 전 최적화를 피한다.

- C++20, CMake, Windows 우선, GLFW / OpenGL / GLAD, stb / miniaudio.
- Android는 향후 검토 대상이며 이번 구현 범위는 아니다.
- 실제 게임은 별도 저장소에서 LWGF를 Git Submodule로 참조한다.
- [LWGF 저장소](https://github.com/ChaRob/LightWeightGameFramework), [MazeRunner 저장소](https://github.com/ChaRob/LWGF-MazeRunner).

## 2. 현재 기준 상태

2026-12-08 문서 작성 전 브랜치 확인 기준:

- LWGF v0.0.9.
- main: 6e1184bb0b397d0d3b8d8561b4eb1042438f6a36.
- develop: 26a9adb73d1c92ec84494ea2dbf9bdc0df5a0057.
- develop은 main보다 4커밋 뒤에 있으며 develop에만 있는 커밋은 없다. 두 HEAD의 Git tree SHA는 39aa04f235132ff4ac4a16b85b80cd7496a164f5로 동일하다. 이 문서 PR은 develop을 기준으로 하며 기존 브랜치 동기화는 수행하지 않는다.

기존 구현: Application / Game Loop / Window / Frame Time, 120개 Key 식별자, 3개 Mouse Button 처리, Rectangle / Texture / Texture Region / Sprite Animation, 출력 가능한 ASCII 95개 문자 기반 Text Rendering 및 Font Loading / Text Width Measurement, Audio / Volume, Asset Reader / Asset Package, SampleGame / CTest. GLFW 3.5.1, CMake의 Windows Debug / Release CI 구조를 이전 검토에서 확인했다.

주요 제약:

- Application에서 프레임별 상태 폴링을 하므로 같은 프레임 내 Press와 Release가 모두 발생하면 누락될 수 있다.
- MouseButton에 8개 버튼이 정의되어 있지만 실제 처리는 3개이며, 미지원 값이 Left로 잘못 매핑될 수 있다.
- Mouse Wheel, Mouse Delta, 순서 있는 입력 이벤트 및 Unicode 문자 입력 API가 없다.
- IME와 한글 렌더링, Line / Rotation / Clipping 공개 API, 범용 UI Core / Component, Camera2D는 아직 구현되지 않았다.

위 기준은 기존 코드의 정적 검토이며 실행·성능 측정 결과가 아니다. 실제 구현 전 최신 저장소 상태 및 차이를 다시 확인한다.

## 3. Framework와 Game의 책임 경계 (합의)

| LWGF | Game |
| --- | --- |
| Application / 플랫폼 실행 환경 | 게임 규칙 및 상태 |
| Keyboard / Mouse / 향후 Touch, 문자 입력 | 게임 행동·단축키·입력 예약 |
| Text / Font / Resource | 게임 모드, Scene 및 화면 전환 |
| Rendering / Animation / Audio / Asset | UI 배치·스타일·게임별 동작 |
| 범용 UI Core 및 재사용 가능한 Component | 스테이지 데이터, 게임 전용 Editor, 자동 검증 및 탐색 |
| 범용 입력 정보 제공 | 게임 기록, Steam 연동 |

SceneManager의 LWGF 편입은 보류한다. UI Component에 게임 규칙을 포함하지 않는다. Puzzle Core는 LWGF 및 그래픽 실행 환경에 직접 의존하지 않고 독립적으로 실행·테스트할 수 있게 한다.

## 4. 확장 Roadmap

6단계 개발 계획은 채택하되 아래 기능은 별도 합의가 없는 한 개발 후보이다. 모든 항목을 완성한 뒤에만 다음 단계를 시작해야 한다는 의미는 아니며 실제 게임 요구 및 의존 관계에 따라 최소 단위로 검증한다.

| 단계 | 우선 후보 | 후속 후보 | 보류 |
| --- | --- | --- | --- |
| LWGF 1. Input System | Wheel, Delta, 입력 이벤트, Unicode 확정 문자, 8개 마우스 버튼, Cursor Mode 및 공통 예외 정책 (아래 상세 합의 참조) | IME, Clipboard | Touch, Gamepad, 정밀 입력 기록, 장치 식별, Raw Mouse Input |
| LWGF 2. Text / Font System | UTF-8 및 한글 렌더링, 크기 측정 개선, 정렬 | 여러 줄, Word Wrap | Kerning, Font Fallback |
| LWGF 3. Rendering System | Line, Rectangle Border, Clipping, Texture / Shape Rotation | Dashed Line | Render Target, Batch 최적화 |
| LWGF 4. UI Core System | UI Element, Bounds / Hit Test, Focus, Input Routing 및 소비, Visibility, Enabled / Disabled, Parent / Child, Hover / Pressed, Z-Order, Style, Layout / Alignment, Anchor | 실제 사용에 따라 검토 | 복잡한 자동 Layout, 범용 UI Animation |
| LWGF 5. UI Components | Label, Button, Panel, TextBox, CheckBox, Numeric Input, ListBox, ScrollView, ComboBox, Dialog, ProgressBar | RadioButton, Slider, TabControl, Tooltip | TreeView, DataGrid |
| LWGF 6. Viewport / Camera | Zoom, Pan, 화면·게임 좌표 변환, Viewport 영역 제한 | 해상도 Scaling | Camera Shake, Camera Following |

UI는 Retained / Immediate / Hybrid를 비교한다. Retained Mode를 우선 검토하되 미확정이다. UI Core는 최소 Component로 사용성을 검증하며 모든 후보를 필수로 취급하지 않는다. TextBox의 커서·선택·편집·Clipboard·IME 연동은 별도 설계한다. Unicode 전체 글리프를 무조건 로드하지 않는다. 렌더링 최적화는 측정 후 진행한다.

이번 확장 제외: SceneManager, ECS, Physics Engine, Networking, Global Event Bus, 범용 ThreadPool / Job System, 범용 Game Editor / UI Editor, Android 구현. 향후 실제 필요성에 따라 별도 검토한다.

---

# LWGF 1. Input System

## Product Goal 및 사용 사례

기존 상태 조회 API의 간편함을 유지하면서 프레임 사이 짧은 입력의 누락을 줄이고, Game 및 UI에서 입력의 순서·횟수·발생 당시 정보를 확인할 수 있게 한다. 저사양 환경에서 프레임 지연이 발생할 수 있음을 고려한다.

MazeRunner의 직접적인 사용 사례: Puzzle Mode 유효 행동과 입력 순서, Editor Mode 클릭·드래그·단축키(Ctrl+Z/Y/S/D 등), 휠 확대·축소와 가운데 버튼 화면 이동, UI와 스테이지 이름·속성 입력. Editor Mode의 Cursor 제한도 사용 후보이다.

LWGF는 수신한 입력을 정확하게 제공한다. 모든 입력을 게임 행동으로 처리할지, 예약할지, 무시할지, 편집 이력을 어떻게 관리할지는 Game의 책임이다. OS / 플랫폼이 전달하지 못한 입력까지 복구한다고 보장하지 않는다.

## 1.1 입력 이벤트 및 상태 조회 (합의 완료)

### 1.1.1 이벤트 보존 범위 — B-2안

- 기존 상태 조회 API와 순서 있는 이벤트를 함께 제공한다.
- Keyboard Press / Repeat / Release 및 Mouse Button Press / Release를 구분한다.
- 동일 프레임 내 복수 입력, 장치 간 수신 순서를 보존한다.
- 이벤트 발생 당시 Modifier 및 Mouse Button 좌표를 제공한다.
- 정밀 Timestamp, 장치 식별, 장기 기록 및 Replay(B-3)는 후속 후보이며 선행 구현하지 않는다.

### 1.1.2 이벤트 보존 기간 — A안

- BeginFrame 완료 이후 해당 프레임 동안 조회할 수 있고, 다음 프레임 시작 시 이전 이벤트 및 프레임별 전환 정보를 제거한다.
- 지속적인 Down 상태는 유지한다.
- 아직 Game에 전달되지 않은 신규 입력을 초기화 과정에서 제거하지 않는다.
- 입력을 여러 번 조회할 수 있다. 장기간 보존 및 예약은 Game에서 담당한다.

### 1.1.3 상태 조회 API 반환 정책 — B안

이번 전환에서는 기존 API 명칭과 호출 방식을 유지한다 (향후 중복 API 정리 정책은 1.5.2 참조). Keyboard 및 Mouse Button에 동일하게 적용한다.

| API | 의미 |
| --- | --- |
| Down | 프레임에서 확정된 현재 눌림 상태 |
| Pressed | 해당 프레임에 한 번 이상 Press 발생 |
| Released | 해당 프레임에 한 번 이상 Release 발생 (강제 해제 포함, 1.4.1 참조) |

| 입력 (별도 명시 없는 경우 처음에는 Up) | Down | Pressed | Released |
| --- | --- | --- | --- |
| 없음 | false | false | false |
| Press | true | true | false |
| 이전부터 Down, 변화 없음 | true | false | false |
| 이전부터 Down, Release | false | false | true |
| Press → Release | false | true | true |
| Press → Release → Press | true | true | true |

Pressed와 Released는 동시에 true일 수 있다. 상태 API는 입력 횟수 및 순서를 표현하지 않으므로 필요 시 이벤트를 사용한다. 주석·사용 문서에 의미 변경을 명시하고 기존 SampleGame 및 MazeRunner의 회귀를 확인한다. 특히 Pressed / Released를 상호 배타적으로 가정한 코드에 주의한다.

### 1.1.4 Repeat — B안

- OS Repeat와 최초 Press를 구분하고 Repeat는 순서 있는 이벤트로 제공한다.
- Repeat는 Pressed에 영향을 주지 않는다.
- 별도의 IsKeyRepeated API 및 Framework 자체 반복 타이머는 초기 제외한다.
- 게임의 반복 이동·공격 등의 반복 주기는 Game에서 결정한다.
- 문자 반복 입력은 Text Input으로 별도 처리하며 Keyboard Repeat에서 문자를 직접 생성하지 않는다.

### 1.1.5 이벤트 정보 및 순서 — B안

- Left / Right Ctrl, Shift, Alt, Super를 구분하며 좌우 통합 Modifier 조회도 제공한다.
- Caps Lock / Num Lock의 키 이벤트는 기존처럼 지원하되 잠금 활성화 상태 제공은 보류한다.
- 이벤트의 Modifier는 해당 입력 전환이 반영된 직후의 상태를 기록한다. 좌우 중 하나라도 눌려 있으면 통합 상태는 활성이다.
- 플랫폼 수신 순서를 유지하며 장치 간 임의 정렬, 병합, 중복 제거는 하지 않는다. 하드웨어의 정밀 발생 시간 순서는 보장하지 않는다.
- Keyboard에는 Key 및 Press / Repeat / Release, Mouse Button에는 Button 및 Press / Release와 발생 당시 좌표를 제공한다. 해제 원인, 기타 이벤트별 정보는 아래 정책에 따른다.

### 1.1.6 조회 및 소비 — A안

비소비형 조회를 적용한다. 동일 프레임에서는 조회 순서와 횟수에 따라 원본 정보가 달라지지 않는다. InputSystem은 Routing 및 소비 기능을 구현하지 않는다.

UI와 Game의 입력 충돌 및 명시적 소비는 LWGF 4 UI Core에서 별도로 검토한다. UI가 입력을 사용하더라도 원본 Down 상태를 임의로 변경하지 않는다.

## 1.2 Mouse Input (합의 완료)

### 1.2.1 Mouse Wheel — C안

- 프레임별 수직·수평 누적 스크롤 이동량과 개별 Wheel 이벤트를 제공한다.
- 소수점 이동량을 보존하고 다음 프레임에서 누적값을 0으로 초기화한다.
- 개별 이벤트의 이동량, 발생 당시 좌표 및 Modifier, 다른 입력과의 수신 순서를 보존한다.
- 확대 배율, 스크롤 속도, 방향 반전, 최소·최대 범위는 상위 계층 책임이다.

### 1.2.2 Mouse Delta — C안

- 이번 전환에서는 기존 Mouse Position API를 유지하고 프레임별 Delta X / Y 및 개별 Move 이벤트를 제공한다. 향후 중복 API 정리 정책은 1.5.2를 따른다.
- 이벤트별 이동량, 이동 후 좌표 및 발생 당시 Modifier를 제공하며 다른 입력과의 순서를 유지한다.
- 기존 좌측 하단 원점 좌표계를 유지한다. 오른쪽·위쪽은 양수, 왼쪽·아래쪽은 음수이다.
- 프레임마다 Delta를 초기화하며 이동 없는 프레임에서는 0이다.
- 최초 실행, Focus 복구, Cursor Mode 변경 및 추적 단절 후 재진입 시 가짜 Delta가 생기지 않도록 기준점을 재설정한다. 이미 수신한 정상 이동량은 보존한다.
- 실제 수신한 Move 이벤트만 제공한다. OS에서 병합하거나 전달하지 않은 이동 경로를 복원하지 않는다. 빠른 미로 편집의 중간 Tile 보간은 Game 담당이다.
- Raw Mouse Input은 보류, 마우스 가속 및 감도 설정은 제외한다.

### 1.2.3 Mouse Button — B안

- 기존 Enum의 Left, Right, Middle, Button4~Button8을 모두 지원한다. 기존 Roadmap의 추가 버튼 보류를 변경한다.
- 모든 버튼에 Down / Pressed / Released 및 순서 있는 이벤트, 발생 당시 좌표와 Modifier 정책을 동일 적용한다.
- 잘못된 버튼 조회는 false를 반환한다. 다른 버튼으로 대체하지 않는다.
- 플랫폼이 전달하지 않는 물리 버튼 입력을 보장하거나 별도 장치 감지를 요구하지 않는다.
- 8개 초과 버튼 및 장치별 식별은 보류한다.

## 1.3 Unicode Text Input — B안 (합의 완료)

- Keyboard Input과 Text Input을 분리한다.
- 플랫폼에서 전달하는 확정 문자를 Unicode Code Point 단위로 수신한다. 영문, 숫자, 특수문자 및 다국어 코드 포인트를 지원한다.
- 동일 프레임 복수 문자 및 다른 입력과의 플랫폼 수신 순서를 보존한다.
- OS가 생성한 반복 문자 입력을 그대로 수신한다. 입력을 임의로 정규화하거나 콘텐츠 기준으로 필터링하지 않는다. 유효하지 않은 코드 포인트는 1.4.4에 따라 무시한다.
- Backspace / Delete / 방향키 등의 편집 동작은 Keyboard Input에서 제공한다. 최대 길이, 숫자만 허용 등의 제한 및 실제 편집은 TextBox 또는 Game 책임이다.
- UTF-8 문자열 처리 및 한글 렌더링은 LWGF 2에서, 커서·선택·삽입·삭제 등 편집 기능은 LWGF 5 TextBox에서 설계한다.
- 한글 입력은 최종 지원 대상이다. 완전한 IME 조합 및 후보 창 연동은 TextBox 요구사항 확정 후 검토한다. Windows에서 한글 확정 문자 수신을 이번 단계에서 검증하고, 불가능하거나 불완전하면 최소 IME 처리의 선행 필요성을 다시 검토한다. 현재 지원을 보장한다는 의미가 아니다.
- Clipboard는 후속 검토 대상으로 유지한다.

## 1.4 공통 예외 정책 (합의 완료)

### 1.4.1 Window Focus — C안

- Focus 상태 조회 및 상실·복구 이벤트를 제공한다.
- Focus 상실 시 눌려 있는 Key와 Mouse Button을 강제 해제하고, 일반 Release와 강제 Release를 이벤트에서 구분한다. 강제 해제도 Released 상태 API에 반영한다.
- GLFW가 Focus 상실 이후 인위적인 Release를 전달할 수 있으므로 중복 해제를 방지한다.
- Focus가 없는 동안 일반 입력을 차단하고, 복구 시 이미 눌려 있는 키의 임의 Press를 생성하지 않는다.
- 복구 시 Mouse Delta 기준점을 재설정한다. 해당 프레임에서 이미 수신한 정상 이벤트는 제거하지 않고 순서를 유지한다.
- 게임 자동 일시정지, 타이머 정지, 드래그 취소·완료, 문자열 유지 여부는 Game / UI 담당이다. 실제 사용자의 Release에만 반응하는 기능은 이벤트의 해제 원인을 확인한다.
- 복구 시 실제로 눌린 채 유지된 키 및 플랫폼 Callback의 정확한 순서·처리는 Input Lifecycle에서 검토한다.

### 1.4.2 Cursor Boundary / Mode — 수정 C안

- Cursor 내부 여부 조회 및 Enter / Leave 이벤트를 제공한다. Window 경계 이탈과 Focus 상실을 구분한다.
- Window 밖으로 이동했다는 이유만으로 강제 해제하지 않는다. 플랫폼에서 전달하는 외부 Move / Release는 처리하고 외부 좌표를 강제로 제한하지 않는다.
- 재진입 시 임의 Press 생성 금지, 추적 단절 후 Delta 기준점 재설정. Focus 상실 시 1.4.1 정책을 적용한다.
- Window 외부의 모든 입력이 전달된다고 보장하지 않으며 Windows에서 외부 드래그·Release를 검증한다.

Cursor Mode 4개 지원 (이름은 후보, 실제 Signature 미확정):

| 모드 | 의미 | GLFW 대응 |
| --- | --- | --- |
| Normal | 일반 커서 | GLFW_CURSOR_NORMAL |
| Hidden | 커서 숨김 | GLFW_CURSOR_HIDDEN |
| Confined | 커서 표시 및 Window 내부 이동 제한 | GLFW_CURSOR_CAPTURED |
| Disabled | 커서 숨김 및 제한 없는 상대 이동용 가상 좌표 | GLFW_CURSOR_DISABLED |

- 기본값 Normal. 실행 중 Mode 변경 및 조회 지원.
- Focus 상실 시 이동 제한을 해제하고 복구 시 기존에 설정한 Mode를 복원한다.
- Mode 변경이 만든 좌표 변화는 실제 사용자 Delta로 처리하지 않는다. 해당 프레임의 기존 정상 이동량과 이벤트는 보존한다.
- 종료 시 Cursor 제어 해제. 잘못된 값 또는 플랫폼 미지원 모드 요청은 기존 Mode 유지 및 실패 반환.
- ESC 자동 해제는 구현하지 않는다. 사용 여부와 적용 시점은 Game 담당이다. MazeRunner Editor Mode의 작업 중 외부 이탈 방지에 활용할 수 있다.
- Cursor 위치 강제 변경, 명시적 Mouse Capture, 특정 내부 영역만 제한, Raw Mouse Input은 보류한다.
- 실제 플랫폼 적용 상태와 요청 상태의 표현, Disabled 좌표 및 Focus / Cursor 전환 처리 방식은 후속 기술 설계에서 검토한다.

### 1.4.3 Event Overflow — C안

- 기본 이벤트 저장 공간을 확보하고 필요한 경우 동적으로 확장하되 최대 용량을 제한한다. 확보한 메모리는 다음 프레임에서도 재사용한다.
- 최대 용량 초과 시 신규 이벤트 기록을 중단하고 기존 이벤트의 순서를 보존한다.
- 기록 실패와 상태 갱신을 분리하여 Key / Mouse의 Down / Pressed / Released, Mouse Delta / Wheel 누적 및 Focus / Cursor 상태를 계속 갱신한다.
- Overflow 여부 및 저장하지 못한 이벤트 수를 조회할 수 있어야 한다. 누락 횟수는 LWGF가 수신했지만 기록하지 못한 이벤트만 의미한다.
- 다음 프레임에서 이벤트 및 Overflow 정보·누락 횟수를 초기화한다.
- Overflow만으로 프로그램을 종료하지 않는다. Game / UI는 해당 프레임의 불완전한 이벤트 목록을 완전한 기록으로 취급하지 않아야 한다.
- 이벤트 중요도에 따른 제거, Move 자동 병합, 장치별 Queue, 멀티스레드 입력 처리는 제외한다.
- 기본·최대 용량, 자료구조, 할당 실패 처리 및 진단 정책은 Technical Design에서 확정한다.

### 1.4.4 Invalid Input — B안

| 상황 | 정책 |
| --- | --- |
| 잘못된 Key / MouseButton 조회 | false 반환 |
| 잘못된 CursorMode 설정 | 실패 반환, 기존 Mode 유지 |
| 플랫폼의 알 수 없는 Key / 미지원 버튼 | 무시 |
| 유효하지 않은 Unicode Code Point | 무시 |
| NaN / Infinity 등 유효하지 않은 Mouse 좌표 및 Wheel 값 | 해당 입력 무시 |
| 정상적인 외부 좌표 (음수 등) | 허용 |
| 다른 정상 입력으로 임의 대체 | 금지 |
| 잘못된 입력만으로 강제 종료 | 금지 |

Debug / Release의 실제 입력 처리 결과는 동일하게 유지한다. Debug에서는 잘못된 API 사용 및 비정상 입력의 진단 정보를 제공하고 일반적인 미지원 플랫폼 입력은 오류로 취급하지 않는다. 반복적인 출력으로 성능이 저하되지 않도록 하며 별도 범용 Logging System은 도입하지 않는다.

## 1.5 Technical Design (논의 중)

### 1.5.1 Architecture — B안 (합의 완료)

Application이 InputSystem을 독립 클래스의 직접 멤버 객체로 소유하며 생명주기를 관리한다.

| Application | InputSystem |
| --- | --- |
| GLFW 초기화 및 종료, Window 생성·제거 | Keyboard / Mouse 상태 및 Modifier |
| Game Loop, Frame Time | Unicode 문자 및 입력 이벤트 저장 |
| OS 이벤트 수집 호출 | Overflow, Focus에 따른 상태 처리 |
| InputSystem 생명주기 관리 | Cursor Mode 정책 및 요청 관리 |

InputSystem은 GLFW Window를 소유하거나 생성하지 않는다. KeyboardSystem, MouseSystem, TextInputSystem 등으로 선제 세분화하지 않는다. Singleton, Service Locator, DI Framework, 불필요한 소유권 동적 할당을 도입하지 않는다.

플랫폼 입력 수신과 내부 상태 처리를 구분해 Window 없이 입력 상태를 독립 테스트할 수 있게 한다. 실제 Callback 등록과 Window 제어 호출의 책임 및 플랫폼 접점은 Input Lifecycle에서 확정한다.

예상 파일 구조 (후보):

    include/framework/Application.h
    include/framework/InputSystem.h
    include/framework/InputEvent.h
    include/framework/CursorMode.h
    include/framework/Key.h
    include/framework/MouseButton.h
    src/Application.cpp
    src/InputSystem.cpp
    tests/InputSystemTests.cpp

### 1.5.2 Public API 접근 정책 — B안 (합의 완료)

- 기존 Application 입력 API는 이번 전환의 호환 목적으로 유지하며 InputSystem으로 위임한다. 이는 영구 호환성 보장이 아니다.
- InputSystem을 입력 기능의 표준 공개 접근 경로로 삼는다. 같은 역할의 중복 API를 계속 유지하거나 추가하지 않는다. 기존 Application 입력 API는 향후 정리 / 제거될 수 있음을 사용 문서 및 변경 안내에 명시하고 대체 InputSystem API와 호출 변경 방법을 제공한다. 제거 시점과 구체적인 Deprecated 표시 방식은 후속 결정 사항이며 이번에 기존 API를 즉시 제거하지 않는다.
- 신규 입력 API는 InputSystem에만 추가한다.
- 단일 입력 상태를 관리하고 중복 저장하지 않는다.
- Game은 Application이 소유한 InputSystem을 참조로 접근한다.
- Game에서 조회와 Cursor 제어는 가능하지만 내부 입력 상태를 임의로 변경할 수 없다.

사용 예시 (구체적 함수명 및 타입은 후보, 확정된 Signature가 아님):

    // 기존 코드
    _app.IsKeyPressed(Key::W);

    // 신규 코드
    auto& input = _app.GetInput();
    input.IsKeyPressed(Key::W);
    input.GetMouseX();
    input.GetMouseDeltaX();
    input.GetMouseWheelY();
    input.GetEvents();
    input.SetCursorMode(CursorMode::Confined);

### 1.5.3 Event Structure — 합의 완료

#### 1.5.3.1 이벤트 데이터 표현 방식 — C안 (합의 완료)

- 단일 Struct, Tagged Union, `std::variant`를 비교한 결과 `std::variant` 기반의 종류별 Payload 표현을 채택한다.
- 공통 정보와 이벤트별 Payload를 구분하고 단일 이벤트 컬렉션에서 수신 순서를 유지한다.
- 이벤트 타입과 활성 Payload의 불일치 위험을 줄이기 위해 표준 라이브러리의 타입 관리를 활용한다. 이벤트별 상속, 가상 함수, 개별 Heap Allocation, Event Dispatcher, Global Event Bus 및 구독 시스템은 도입하지 않는다.
- 실제 메모리 크기와 처리 비용은 구현 단계에서 `sizeof` 및 측정으로 검증한다. 구체적인 타입, 필드, 접근 API와 Signature는 후속 합의 대상이다.

#### 1.5.3.2 이벤트 종류 및 Payload 구성 — B안 (합의 완료)

- 행동별 독립 타입 대신 입력 종류별 7개 Payload 타입으로 구분하고, 동일 종류 내 행동은 내부 데이터로 표현한다.
- `std::variant`의 대안 타입으로 아래 7개 범주를 사용한다. 표의 타입명 및 필드명은 구체적인 API Signature 확정 전까지 후보이며, 필요한 정보의 구성은 합의 사항이다.

| Payload (이름 후보) | 필요한 정보 |
| --- | --- |
| `KeyboardEvent` | Key, Action (Press / Release / Repeat), ReleaseReason |
| `MouseButtonEvent` | Button, Action (Press / Release), Position, ReleaseReason |
| `MouseMoveEvent` | 이동 후 Position, Delta |
| `MouseWheelEvent` | 발생 당시 Position, 수직·수평 ScrollDelta |
| `TextInputEvent` | Unicode CodePoint |
| `FocusEvent` | Focus 상태 (Gained / Lost) |
| `CursorBoundaryEvent` | Cursor 내부 여부 (Enter / Leave) |

- 입력 종류별 처리 편의성과 유사 데이터 구조의 중복 감소를 우선한다. 기존 수신 순서 및 발생 당시 정보 보존 정책을 유지한다.
- Modifier는 1.5.3.3에서 확정한 공통 영역 표현을 사용한다. ReleaseReason의 표현과 유효 조건은 1.5.3.4에서 확정한다. 좌표 및 문자 타입은 1.5.3.5에서 확정한다. Action의 타입과 조회 API 등은 후속 논의에서 결정한다.

#### 1.5.3.3 Modifier 표현 방식 — C안 (합의 완료)

- Left / Right Ctrl, Shift, Alt, Super의 8개 상태를 `uint8_t` 기반 Bit Flag로 저장하고, Game에 좌우별 및 통합 조회 함수를 제공한다. Game이 직접 Bit 연산을 수행할 필요가 없도록 캡슐화한다.
- 통합 상태는 좌우 중 하나라도 눌려 있으면 true이며 별도로 중복 저장하지 않는다.
- 모든 InputEvent의 공통 영역에 Modifier 상태를 값으로 저장한다. 해당 입력 전환이 반영된 직후의 상태를 보존하는 기존 1.1.5 정책을 유지한다. 이후 현재 입력 상태가 변경되어도 기록된 이벤트의 Modifier 상태는 달라지지 않는다.
- 예시 조회 함수: `IsLeftCtrl()`, `IsRightCtrl()`, `IsCtrl()`, `IsShift()`, `IsAlt()`, `IsSuper()` 등. 구체적 함수명 및 Bit 배치는 후속 API 설계에서 확정한다.
- Bit Flag 저장값은 1바이트이며 전체 이벤트 크기는 Alignment 등을 고려하여 구현 단계에서 측정한다. Caps Lock / Num Lock 활성 상태 제공은 기존 정책대로 보류한다.

#### 1.5.3.4 일반·강제 Release 표현 방식 — B안 (합의 완료)

- 행동(Action)과 해제 원인(ReleaseReason)을 분리한다. 일반 해제와 강제 해제 모두 Action은 Release이다.
- ReleaseReason은 KeyboardEvent와 MouseButtonEvent에만 포함하고 InputEvent 공통 영역이나 다른 Payload에는 추가하지 않는다.
- `uint8_t` 기반 `enum class ReleaseReason`으로 다음 세 가지 의미를 표현한다. 구체적인 식별자와 API Signature는 최종 구조에서 확정한다.

| Action | ReleaseReason (이름 후보) | 의미 |
| --- | --- | --- |
| Press / Repeat | None | 해제가 아닌 입력 (Repeat는 Keyboard만 해당) |
| Release | Normal | 일반 입력 해제 |
| Release | FocusLost | Focus 상실에 따른 강제 해제 |

- 위 Action과 ReleaseReason의 유효 조합을 유지한다. 강제 해제도 기존 1.4.1에 따라 Released 상태에 반영하며 GLFW의 중복 해제를 방지한다.
- Game / UI는 원인을 확인하여 드래그 취소 또는 완료 등 필요한 동작을 결정한다. Framework가 게임 행동을 결정하지 않는다.
- 실제 필요가 확인되지 않은 다른 해제 원인은 선제적으로 추가하지 않는다. 구체적인 이벤트 생성 및 Focus 전환 순서는 1.5.4에서 설계한다.

#### 1.5.3.5 좌표 및 Unicode 데이터 타입 — 합의 완료 (double + X/Y Struct + char32_t)

- Mouse Position, Mouse Delta 및 수직·수평 Mouse Wheel 값의 자료형은 `double`을 채택한다 (C안). GLFW 입력의 정밀도를 불필요하게 낮추지 않으며, 렌더링 및 게임 좌표에 필요한 변환은 사용 측에서 수행한다.
- 두 성분은 X/Y를 담는 단순한 공통 Struct로 표현한다 (B안). MouseButtonEvent의 Position, MouseMoveEvent의 Position / Delta, MouseWheelEvent의 Position / ScrollDelta에 재사용한다. `InputVector2`는 이름 후보이며 범용 수학 연산이나 Math Library는 추가하지 않는다.
- 좌표계, 소수점 보존, 정상 외부 좌표 허용, 비정상 수치 무시 및 Delta 기준점 재설정 등 기존 1.2 / 1.4 정책은 유지한다.
- TextInputEvent의 확정 문자 하나는 `char32_t`로 저장한다. Unicode 유효성 검사는 별도로 수행하며, U+10FFFF 초과 값과 surrogate 범위(U+D800~U+DFFF)는 무시한다. UTF-8 문자열 편집, 렌더링 및 완전한 IME 지원의 범위는 기존 1.3 정책을 유지한다.
- 구체적인 타입명과 필드명, 기존 공개 API의 호환 방식 및 Signature는 후속 설계에서 확정한다. 전체 이벤트의 실제 메모리 크기와 처리 비용은 구현 단계에서 측정한다.

#### 1.5.3.6 이벤트 조회 API 및 Lifetime — 합의 완료 (반환 C안 + Payload 접근 B안)

- 이벤트 컬렉션은 `std::span<const InputEvent>`를 값으로 반환하는 읽기 전용 View로 제공한다 (`GetEvents()` 이름 후보). InputSystem이 원본을 소유하며 조회 시 이벤트 복사나 추가 Heap Allocation을 요구하지 않는다. 공개 API는 특정 컨테이너 타입을 노출하지 않되 연속 메모리를 전제로 한다.
- 기존 1.1.2 및 1.1.6에 따라 BeginFrame의 입력 수집 및 확정 완료 이후 수신 순서대로 조회하며, 해당 프레임 동안 공개된 컬렉션을 변경하지 않는다. 여러 차례 조회하여도 동일한 원본 이벤트를 비소비형으로 제공한다.
- 다음 프레임 시작 또는 InputSystem 종료 시 기존 span과 원본 이벤트 및 Payload에 대한 Pointer / Reference의 사용 가능 기간이 종료된다. span 자체를 보관해도 데이터 수명이 연장되지 않으며 자동 무효화 알림을 보장하지 않는다. 장기 보존은 Game이 필요한 이벤트를 명시적으로 복사하여 소유한다.
- 공개 이후 수신한 신규 Callback 때문에 공개된 이벤트를 변경하거나 미전달 입력을 버리지 않는다. 프레임 외 입력 보존 및 상태 확정의 구체적인 처리 방식은 1.5.4 Input Lifecycle에서 결정한다.
- InputEvent는 `std::variant` 기반 Payload를 내부에 보관하고 `GetIf<T>() const` 형태의 읽기 전용 조회 함수를 제공한다 (이름 후보). 지원되는 Payload 타입과 활성 타입이 일치하면 `const T*`, 일치하지 않으면 `nullptr`을 반환하도록 `std::get_if`를 활용한다. 반환 Pointer도 동일한 Lifetime을 따른다.
- 기존 상태 조회 API는 유지하며 이벤트 조회와 병행할 수 있다. 실제 Signature 및 사용 예시의 최종 합의는 1.5.3.7에서 진행한다.

#### 1.5.3.7 최종 구조 및 Game 사용 예시 — 합의 완료

- `InputVector2`는 double x / y를 가진 단순 Struct로 정의한다.
- `enum class InputAction : uint8_t`의 Press / Release / Repeat를 Keyboard와 Mouse Button에서 공통 사용한다. Mouse Button의 Repeat는 생성하지 않는다.
- `enum class ReleaseReason : uint8_t`는 None / Normal / FocusLost를 사용하며 1.5.3.4의 유효 조합을 유지한다.
- 7개 Payload의 데이터 구조는 다음과 같다. 기존 Key 및 MouseButton 타입을 유지한다.

| Payload | 필드 (타입) |
| --- | --- |
| KeyboardEvent | key (Key), action (InputAction), releaseReason (ReleaseReason) |
| MouseButtonEvent | button (MouseButton), action (InputAction), releaseReason (ReleaseReason), position (InputVector2) |
| MouseMoveEvent | position, delta (InputVector2) |
| MouseWheelEvent | position, scrollDelta (InputVector2) |
| TextInputEvent | codePoint (char32_t) |
| FocusEvent | focused (bool) |
| CursorBoundaryEvent | inside (bool) |

- InputEvent는 ModifierState 및 7종 Payload의 std::variant를 private 멤버로 캡슐화한다. 별도의 EventType Enum 또는 중복 타입 식별자를 추가하지 않는다.
- InputEvent의 공개 조회는 `const ModifierState& GetModifiers() const` 및 `template<typename T> const T* GetIf() const`를 채택한다. 이벤트 내부 참조 및 Pointer는 1.5.3.6 Lifetime을 따른다. Game이 이벤트 값을 복사해 소유할 경우 해당 복사본의 Lifetime은 Game이 관리한다.
- ModifierState의 좌우별 및 통합 조회는 IsLeftCtrl / IsRightCtrl / IsCtrl, IsLeftShift / IsRightShift / IsShift, IsLeftAlt / IsRightAlt / IsAlt, IsLeftSuper / IsRightSuper / IsSuper 형태로 제공한다. 구체적인 Bit 배치는 내부 구현 세부 사항이다.

InputSystem 공개 API 합의:

| 분류 | 함수 | 반환형 |
| --- | --- | --- |
| Keyboard | IsKeyDown(Key), IsKeyPressed(Key), IsKeyReleased(Key) | bool |
| Mouse Button | IsMouseButtonDown(MouseButton), IsMouseButtonPressed(MouseButton), IsMouseButtonReleased(MouseButton) | bool |
| Mouse Position | GetMouseX(), GetMouseY() | double |
| Mouse Position | GetMousePosition() | InputVector2 |
| Mouse Delta | GetMouseDelta() | InputVector2 |
| Mouse Wheel | GetMouseWheel() | InputVector2 |
| Modifier | GetModifiers() | ModifierState |
| Event | GetEvents() | std::span<const InputEvent> |
| Focus | IsFocused() | bool |
| Cursor | IsCursorInside() | bool |
| Cursor | GetCursorMode() | CursorMode (요청 상태) |
| Cursor | GetEffectiveCursorMode() | std::optional<CursorMode> |
| Cursor | SetCursorMode(CursorMode) | bool |
| Overflow | HasEventOverflow() | bool |
| Overflow | GetDroppedEventCount() | size_t |

조회 함수는 const 조회로 제공하고, Application의 GetInput()을 통해 InputSystem 참조에 접근한다. 기존 Application 입력 API는 이번 전환의 호환을 위해 유지하고 위임하되 향후 제거 가능성과 대체 API 안내는 1.5.2를 따른다. CursorMode의 요청 상태와 실제 적용 상태 분리는 1.5.4.5를 따른다. 적용 상태를 알 수 없는 경우 GetEffectiveCursorMode()는 std::nullopt를 반환한다 (1.5.4.6). 내부 이벤트 생성 / 초기화, Callback 및 플랫폼 제어는 1.5.4에서 결정한다. 내부 컨테이너와 용량은 1.5.5에서 결정한다.

Game 사용 예시 (설계 예시이며 실제 구현이 아님):

    auto& input = app.GetInput();

    if (input.IsKeyDown(Key::W))
        MoveForward();

    for (const auto& event : input.GetEvents())
    {
        if (const auto* keyboard = event.GetIf<KeyboardEvent>())
        {
            if (keyboard->action == InputAction::Press &&
                keyboard->key == Key::S &&
                event.GetModifiers().IsCtrl())
                SaveStage();
        }
        else if (const auto* mouse = event.GetIf<MouseButtonEvent>())
        {
            if (mouse->button == MouseButton::Left)
            {
                if (mouse->action == InputAction::Press)
                    BeginDrag(mouse->position);
                else if (mouse->action == InputAction::Release)
                {
                    if (mouse->releaseReason == ReleaseReason::Normal)
                        CompleteDrag(mouse->position);
                    else
                        CancelDrag();
                }
            }
        }
        else if (const auto* move = event.GetIf<MouseMoveEvent>())
        {
            if (isDragging)
                UpdateDrag(move->position);
        }
        else if (const auto* text = event.GetIf<TextInputEvent>())
        {
            textBox.InsertCharacter(text->codePoint);
        }
    }

    auto wheel = input.GetMouseWheel();
    camera.Zoom(wheel.y);

위 예시는 개별 기능의 API 사용법을 설명한다. 실제 Game / UI Routing, 이벤트 소비, 드래그 정책 및 Overflow 발생 시 불완전한 기록에 대한 대응은 기존 책임 경계를 유지한다. 프레임 누적 Delta에는 Mouse Button Press 이전의 이동도 포함될 수 있으므로 순서가 중요한 드래그는 개별 이벤트를 사용한다. TextBox와 Camera는 이후 별도 설계 대상이다.

### 1.5.4 Input Lifecycle — 합의 완료

#### 1.5.4.1 프레임 경계 및 입력 수집 방식 — B안 (합의 완료)

- InputSystem 내부에서 입력 수집 영역(Pending)과 현재 프레임 공개 영역(Published)을 분리한다. Pending은 Callback으로 수신한 입력을 순서대로 처리하며, Published는 Game / UI가 조회하는 확정된 입력 데이터이다. 멀티스레딩을 도입하지 않는다.
- Application의 기존 BeginFrame / EndFrame 호출 방식은 유지한다. BeginFrame에서 이전 Published의 유효 기간 종료 → glfwPollEvents()를 통한 추가 입력 수집 → 현재 프레임 입력 공개 확정 → 기존 DeltaTime 계산 순으로 처리하는 방향을 채택한다. 내부 함수명은 후보이다.
- 이전 프레임 공개 이후 수신하여 아직 공개하지 않은 Pending 입력과 그 프레임별 전환 정보, 누적 이동량 및 Overflow 정보는 BeginFrame에서 제거하지 않는다.
- 공개 시 이벤트뿐 아니라 Down / Pressed / Released, Modifier, Mouse Position / Delta / Wheel, Focus / Cursor Boundary 상태 및 Overflow 정보도 동일한 수집 구간을 기준으로 확정한다. 공개된 입력 데이터는 다음 BeginFrame까지 변경하지 않는다.
- 공개 이후 발생하는 Callback은 Pending에 반영하고 다음 공개 시 전달한다. Pending의 지속 상태(Down 등)는 유지하고, 공개한 구간의 이벤트와 프레임별 전환·누적·Overflow 정보만 다음 수집 구간에 맞춰 초기화한다.
- 1.4.3 Overflow 정책대로 이벤트 기록 실패와 상태 갱신을 분리한다. 1.5.3.6의 span / Pointer / Reference Lifetime 및 비소비형 조회 정책을 유지한다.
- 두 이벤트 저장 영역 간 메모리 교환·재사용 및 실제 컨테이너 / 용량은 1.5.5에서 결정한다. Cursor Mode 제어의 적용 시점 및 요청 상태와 실제 적용 상태는 1.5.4.5에서 별도로 결정한다.

프레임 처리 구조 예시 (내부 함수명은 후보이며 구현 코드가 아님):

    void Application::BeginFrame()
    {
        m_input.BeginFrame();
        glfwPollEvents();
        m_input.PublishFrame();
        // 기존 DeltaTime 계산
    }

#### 1.5.4.2 GLFW Callback 등록 및 책임 분리 — B안 (합의 완료)

- Application이 GLFW Callback을 등록·해제하고 플랫폼 입력을 LWGF 타입으로 변환하여 InputSystem의 비공개 입력 처리 접점으로 전달한다. InputSystem은 GLFW Window를 소유하지 않고 GLFW 타입 및 함수에 직접 의존하지 않는 방향으로 구성한다.
- 등록 대상은 glfwSetKeyCallback, glfwSetMouseButtonCallback, glfwSetCursorPosCallback, glfwSetScrollCallback, glfwSetCharCallback, glfwSetWindowFocusCallback, glfwSetCursorEnterCallback의 7종이다.
- Application의 static 멤버 함수를 Callback으로 사용한다. glfwSetWindowUserPointer로 Application의 주소를 저장하고 glfwGetWindowUserPointer로 해당 객체에 접근한다. User Pointer는 비소유 참조이며 nullptr인 경우 입력 전달을 하지 않는다. 전역변수, Singleton 및 별도 GlfwInputAdapter 클래스는 도입하지 않는다.
- Application은 GLFW Key / Button / Action 변환, 미지원 플랫폼 입력 필터링, 기존 좌측 하단 원점 좌표 변환 및 Callback에서 필요한 플랫폼 정보 수집을 담당한다.
- InputSystem은 유효성 및 상태 전환 검사, 좌우 Key 상태 기반 Modifier 계산, Down / Pressed / Released 갱신, InputEvent 생성, 일반·강제 Release 구분, Pending / Published 및 Overflow 처리를 담당한다. GLFW의 통합 Modifier 값만으로 좌우 상태를 결정하지 않는다.
- Callback 수신 및 상태 처리의 책임을 분리하여 Window 없이 내부 입력 처리를 테스트할 수 있게 한다. 실제 입력 처리 접점의 접근 제어 및 테스트 방식은 1.5.4.6에서 확정한다.
- User Pointer 및 Callback의 초기화·해제 순서와 객체 수명은 1.5.4.3, Focus 처리 순서는 1.5.4.4, Cursor Mode의 플랫폼 제어 연결은 1.5.4.5에서 결정한다.

#### 1.5.4.3 InputSystem 초기화 및 종료 — B안 (합의 완료)

Application의 기존 초기화 순서를 유지하면서 InputSystem 준비 및 플랫폼 연결을 추가한다.

1. GLFW 초기화.
2. Window 생성.
3. OpenGL Context 및 GLAD 초기화.
4. InputSystem 초기화 및 실제 초기 환경 상태 설정.
5. Window User Pointer에 Application 주소 설정.
6. GLFW Callback 7종 등록.
7. Application 초기화 완료 후 Game Loop 시작.

InputSystem이 입력을 수신할 준비를 마친 뒤 Callback을 등록한다.

| 초기 상태 | 정책 |
| --- | --- |
| Keyboard / Mouse Button Down, Pressed, Released | 모두 false |
| Modifier | 모두 비활성 |
| Mouse Position | GLFW에서 조회한 실제 위치를 기존 좌표계로 변환 |
| Mouse Delta / Wheel | X / Y 모두 0 |
| Focus / Cursor Inside | 실제 Window 상태 조회 |
| Cursor Mode | Normal |
| Pending / Published 이벤트 | 비어 있음 |
| Overflow / Dropped Event Count | false / 0 |

- 초기 환경 상태 조회로 Press, Move, Focus Gained 등의 이벤트를 인위적으로 생성하지 않는다. 시작 시 물리적으로 눌려 있는 키나 버튼을 임의 Press로 처리하지 않는다.
- 실제 초기 마우스 위치를 Delta 기준점으로 사용한다. Focus 또는 추적 상태가 유효하지 않으면 최초 유효 위치를 기준점으로 재설정하고 가짜 Delta를 생성하지 않는다.
- GLFW, Window, GLAD 또는 InputSystem 초기화 실패 시 Application 초기화 실패를 반환하고 이미 확보한 Resource를 안전하게 정리한다. 초기화되지 않은 InputSystem의 조회는 기본 상태를 반환한다.
- 초기 저장 공간 확보 실패는 초기화 실패로 처리한다. 정상 실행 중 기록 용량 부족은 기존 Overflow 정책을 유지한다. 구체적인 메모리 확보 및 실행 중 할당 실패 처리 방법은 1.5.5에서 결정한다.

종료 순서:

1. Game Loop 종료 및 새로운 프레임 처리 중단.
2. GLFW Callback 등록 해제.
3. Cursor 제어 해제 및 Window User Pointer 제거.
4. InputSystem 정리 및 공개 이벤트 참조 무효화.
5. Window 제거.
6. GLFW 종료.

- Application이 소유한 Resource를 RAII 원칙에 따라 정리한다. 미초기화, 일부 초기화 실패, 정상 종료 및 중복 정리 호출에서도 안전해야 한다.
- InputSystem의 내부 데이터를 정리하기 전에 플랫폼 입력 전달을 차단한다. 이미 제거한 Window 또는 InputSystem에 접근하지 않는다.
- 구체적인 내부 초기화·정리 함수와 플랫폼 연결 방식은 후속 설계 및 구현에서 결정한다.

#### 1.5.4.4 Focus 전환 및 강제 해제 처리 — B안 (합의 완료)

- Focus 상실 시 GLFW의 후속 Release Callback에 의존하지 않고 InputSystem이 관리 중인 눌림 상태를 직접 해제한다. 기존 1.4.1 및 1.5.3.4 정책에 따라 강제 해제는 Action = Release, ReleaseReason = FocusLost로 표현한다.
- Focus 상실 처리 순서 (Pending 영역):
  1. Focus 상태를 false로 변경한다.
  2. FocusEvent(focused = false)를 기록한다.
  3. Down 상태인 Keyboard Key를 Key Enum 순서로 강제 해제한다.
  4. Down 상태인 Mouse Button을 MouseButton Enum 순서로 강제 해제한다.
  5. Mouse Delta 기준점을 무효화한다.
- 위 순서는 Framework가 생성하는 강제 Release에만 적용하며 실제 수신된 입력을 재정렬하지 않는다. 각 해제 직후의 Modifier 상태를 해당 이벤트에 기록한다. 강제 Mouse Release는 마지막 유효 Mouse Position을 사용한다.
- GLFW가 Focus 상실 이후 전달하는 중복 Release는 무시한다. 이미 Focus가 없는 상태에서 다시 Focus Lost가 전달되더라도 중복 FocusEvent 및 강제 해제를 생성하지 않는다.
- Focus가 없는 동안 Keyboard Press / Repeat / Release, Mouse Button Press / Release, Mouse Move / Wheel 및 Text Input은 무시한다. Focus 전환 및 Cursor Enter / Leave는 별도 상태이므로 정상 처리한다.
- Focus 복구 시 이전 Down 상태를 복원하거나 임의 Press를 생성하지 않는다 (B안). 정상적인 신규 Press부터 Down 상태를 갱신한다. Down 상태가 아닌 Key의 Repeat / Release는 무시한다. Text Input은 Keyboard와 독립적으로 기존 확정 문자 정책을 적용한다.
- 실제 Focus 복구 시 Focus 상태를 갱신하고 복구 이벤트를 기록하며 Mouse Delta 기준점을 재설정한다. 기존에 수신한 정상 이벤트, Pressed / Released 정보 및 누적 이동량을 임의로 제거하지 않는다.
- Focus 전환과 강제 해제는 Pending에서 처리하고 다음 공개 시점에 확정한다. 이미 Published된 이벤트 및 조회 상태는 변경하지 않는다.
- Overflow 발생 시에도 Focus, Down / Released, Modifier 및 Delta 기준점의 상태 갱신을 모두 수행한다. 저장하지 못한 이벤트마다 기존 Overflow 정책에 따라 누락 횟수를 반영한다. Game / UI는 불완전한 이벤트 기록을 완전한 기록으로 가정하지 않는다.
- 자동 일시정지, 드래그 취소 / 완료 등은 Game / UI 책임을 유지한다. Cursor Mode 이동 제한의 해제 및 복구는 1.5.4.5에서 결정한다.
- 실제 Windows / GLFW에서 Focus 전환, 후속 Release, 누른 채 복귀하는 키 및 문자 입력을 검증한다. Window 없는 내부 상태 테스트에서도 강제 해제 순서, Modifier, 중복 방지 및 Overflow를 검증한다.

#### 1.5.4.5 Cursor Boundary 및 Mode 전환 처리 — 합의 완료 (Boundary B안 + 즉시 적용 A안 + 플랫폼 연결 B안)

Cursor Boundary:

- Focus 상태와 Cursor 내부 여부를 독립적으로 관리하며, 실제 Enter / Leave 전환만 CursorBoundaryEvent로 기록한다. 동일 상태의 중복 Callback은 무시한다.
- Window 이탈만으로 Key / Mouse Button을 강제 해제하지 않는다. Focus가 유지되는 동안 플랫폼에서 전달하는 외부 Move / Release를 처리하고 유효한 외부 좌표를 제한하지 않는다.
- 추적이 단절된 경우 재진입 시 Delta 기준점을 재설정한다. 재진입만으로 임의 Press를 생성하지 않는다. Focus가 없으면 1.5.4.4 정책을 우선한다. Windows에서 외부 드래그 및 Release 전달을 검증한다.

Cursor Mode:

- Normal / Hidden / Confined / Disabled의 기존 1.4.2 지원 범위를 유지한다. 기본값은 Normal이며 ESC 자동 해제는 Game 책임이다.
- Game에서 요청한 Mode(Requested)와 Framework가 확인한 적용 상태(Effective)를 분리한다. GetCursorMode()는 Requested Mode를 반환하고, GetEffectiveCursorMode()를 별도 조회 API로 제공한다. 두 조회는 프레임 입력 Snapshot과 달리 현재 제어 상태를 반환한다.
- SetCursorMode()는 Focus가 있을 때 즉시 플랫폼에 적용한다. Focus가 없는 동안에는 유효한 요청만 수락하여 Requested Mode를 갱신하고 실제 적용은 Focus 복구 이후 수행한다. 이때 true는 요청 수락을 의미하며 미래 적용 성공을 보장하지 않는다.
- Focus 상실 시 Requested Mode를 보존하고 일시적으로 Normal을 적용한다. 복구 시 최신 Requested Mode를 다시 적용한다. 내부 제어 판단에는 Published Focus가 아닌 실제 수신한 Focus 상태를 사용한다.
- 이미 해당 Mode가 정상적으로 적용된 경우 불필요한 재적용 및 Delta 기준점 초기화를 하지 않는다. 적용 상태가 미확인 또는 요청과 다른 경우에는 동일 요청이라는 이유만으로 복구 시도를 생략하지 않는다.

좌표 및 프레임 일관성:

- Disabled에서는 GLFW가 제공하는 가상 좌표를 기존 좌측 하단 원점 좌표계로 변환해 사용한다. Window 크기로 제한하지 않으며 물리적인 화면 커서 위치나 UI Hit Test 좌표와 동일하게 취급하지 않는다.
- Mode 전환 및 Focus 복구에 따른 인위적인 좌표 변화는 사용자 Move 이벤트 및 Delta 누적에서 제외한다. 새로운 유효 좌표로 기준점을 재설정하고 기존 정상 이동량 및 이벤트는 보존한다.
- Mode 변경 중 발생한 Callback은 Pending / Published 정책을 따른다. 이미 공개된 입력 Snapshot 및 이벤트는 변경하지 않는다. 동기 Callback과 지연된 플랫폼 좌표 변화의 구체적 구분 및 기준점 재설정 시점은 실제 Windows / GLFW 동작을 검증하여 구현한다.

플랫폼 제어 연결:

- InputSystem은 플랫폼 독립적인 함수 포인터와 비소유 Context Pointer로 Cursor Mode 적용을 요청한다 (B안). Application이 Context로 연결되며 LWGF Mode를 GLFW 값으로 변환하고 실제 glfwSetInputMode 호출 및 오류 확인을 담당한다.
- InputSystem은 GLFW나 Application의 구체적 타입에 직접 의존하지 않는다. 별도 Adapter / 가상 Interface / Singleton은 추가하지 않는다. 테스트에서는 동일 접점에 테스트용 함수를 연결할 수 있다.
- Context 및 함수 연결은 Application의 생명주기와 일치해야 하며 종료 / 초기화 실패 시 안전하게 해제한다. 구체적 내부 Signature 및 접근 제어는 1.5.4.6에서 결정한다.

실패 처리:

| 상황 | 정책 |
| --- | --- |
| 유효한 요청 및 즉시 적용 성공 | true, 요청 / 적용 상태 갱신 |
| Focus가 없는 동안 유효한 요청 수락 | true, 요청 상태만 갱신 |
| 잘못된 Enum / 초기화되지 않음 / 확인된 미지원 모드 | false, 기존 요청 상태 유지 |
| 직접 플랫폼 적용 실패 | false, 기존 요청 상태 유지 및 기존 Mode 복구 시도 |
| Focus 복구 시 적용 실패 | 오류 진단, Normal 복구 시도, 요청 상태 보존 |
| 적용 또는 복구 결과 확인 불가 | 성공으로 간주하지 않고 적용 상태 미확인으로 관리 |

- glfwSetInputMode의 반환값만으로 성공을 판단할 수 없으므로 GLFW 오류 및 가능한 적용 상태 확인을 활용한다. GLFW 설정값 조회만으로 실제 OS의 물리적 커서 제한 성공까지 보장하지 않는다.
- GetEffectiveCursorMode()의 반환형은 1.5.4.6에서 확정한 std::optional<CursorMode>이며, 적용 상태 미확인은 std::nullopt로 표현한다.
- 실패 및 복구 경로에서도 Published 입력 데이터의 Lifetime을 유지하고 가짜 Delta를 방지한다. 실제 Windows에서 Mode 변경, Focus 전환, 외부 드래그, 가상 좌표, 적용 실패 및 복구 경로를 검증한다.

#### 1.5.4.6 내부 입력 처리 및 테스트 접점 — B안 조합 (합의 완료)

- 내부 입력 처리, 초기화 / 종료, 프레임 확정 및 플랫폼 제어 연결 함수는 private으로 유지한다. Application에 friend class 접근을 허용하여 기존 소유 및 생명주기 책임에 필요한 내부 처리를 호출하도록 한다.
- Game에는 기존 합의한 조회 및 Cursor 제어 API만 제공하며 임의 입력 주입을 위한 public API를 추가하지 않는다. friend의 전체 private 접근 권한은 Framework 내부의 정해진 책임 범위에서 사용한다.
- friend class InputSystemTestAccess를 선언하고 해당 접근 클래스의 정의는 테스트 코드에만 둔다. 별도 Window / GLFW / OpenGL 초기화 없이 실제 InputSystem 내부 입력 처리 경로에 테스트 입력을 전달하고 프레임 확정 후 공개 API 결과를 검증한다. 별도 Mock Framework 및 범용 입력 공급자 Interface는 도입하지 않는다.
- Cursor Mode의 플랫폼 제어 테스트는 1.5.4.5의 함수 포인터와 비소유 Context Pointer 접점에 테스트용 함수를 연결해 성공, 실패 및 복구를 재현한다.
- 같은 프레임의 Press / Release, 수신 순서, Modifier, Focus 강제 해제, 프레임 외 입력 보존 및 Overflow 등을 내부 자동 테스트 대상으로 삼는다. 실제 Windows / GLFW Callback, Cursor 제한 및 IME 동작은 별도 실제 환경 검증으로 구분한다. Release에서도 검증이 수행되도록 assert에만 의존하지 않는다. 구체적 테스트 목록 및 완료 기준은 1.5.6에서 확정한다.
- 공개 조회 함수는 `std::optional<CursorMode> GetEffectiveCursorMode() const`를 채택한다. 확인 가능한 플랫폼 적용 상태는 해당 CursorMode 값으로, 확인 불가 상태는 std::nullopt로 표현한다. 물리적 OS 제어 성공을 무조건 보장하는 값은 아니다.
- CursorMode에는 실제 설정 가능한 Normal / Hidden / Confined / Disabled 네 값만 유지한다. Unknown을 설정용 Enum에 추가하지 않는다. 기존 Requested Mode 조회 및 SetCursorMode의 성공 / 실패 정책은 유지한다.
- 구체적인 비공개 함수명과 플랫폼 연결 함수 Signature는 구현 시 기존 책임 경계 및 오류 처리 정책을 유지하여 정한다. 본 합의는 실제 코드 구현 또는 테스트 완료를 의미하지 않는다.

### 1.5.5 Memory Management — 합의 완료

#### 1.5.5.1 이벤트 저장 자료구조 및 메모리 재사용 — C안 (합의 완료)

- Pending / Published 이벤트 저장 영역은 각각 기본 Allocator를 사용하는 std::vector<InputEvent>로 구성한다. 고정 크기 배열이나 매 프레임 전체 이벤트를 복사하는 방식은 채택하지 않는다.
- 이전 Published 참조의 사용 가능 기간이 종료되고 현재 수집 구간의 입력이 확정되는 시점에 두 vector의 swap()으로 내부 저장 공간을 교환한다. 개별 이벤트를 복사하거나 이동하지 않는다.
- swap 이후 새로운 Pending(이전 Published)의 이벤트만 clear()하여 다음 입력 수집을 준비한다. 기존 Capacity를 유지하고 매 프레임 shrink_to_fit()을 호출하지 않는다. 아직 공개하지 않은 Pending 입력을 먼저 제거하지 않는다.
- 공개된 Published 이벤트는 다음 BeginFrame까지 변경하지 않으며 Game에는 기존 std::span<const InputEvent> 조회 API를 제공한다. 이전 참조의 사용 가능 기간은 swap 이후에도 연장되지 않는다.
- 입력 상태, 누적값, Overflow 및 누락 횟수는 이벤트와 같은 수집 구간을 기준으로 공개 확정한다. 지속 상태는 유지하고 프레임별 정보만 다음 수집 구간에 맞춰 초기화한다 (1.5.4.1).
- 별도 Memory Pool, 커스텀 Allocator 및 멀티스레딩은 도입하지 않는다. 기본 용량, 최대 용량, 확장 정책, 할당 실패 처리 및 전체 메모리 비용은 후속 논의에서 결정하고 구현 후 측정한다.

이벤트 저장 공간 교환 예시 (설계 설명이며 실제 구현 코드가 아님):

    m_pendingEvents.swap(m_publishedEvents);
    m_pendingEvents.clear();

#### 1.5.5.2 기본 용량 및 최대 용량 — 용량 C안 + 설정 A안 (합의 완료)

| 항목 | 초기 설계값 |
| --- | --- |
| Initial Event Capacity | 256개 (vector 각각) |
| Maximum Event Count | 4,096개 (수집 구간당 / vector 각각) |
| 설정 방식 | Framework 내부 기본 상수 |

- 초기화 시 Pending / Published 각각에 기본 용량을 reserve한다. 실제 이벤트 객체 256개를 미리 생성하는 것은 아니다.
- 한 입력 수집 구간의 이벤트 저장 개수는 최대 4,096개로 제한하며, 초과 시 기존 1.4.3 Overflow 정책을 적용한다. 실제 vector.capacity()와 저장 개수 제한은 구분한다.
- InputEvent 크기를 48 Bytes로 가정하면 두 영역의 초기 저장 공간은 24 KiB, 최대 이벤트 개수 기준 저장 공간은 384 KiB이다. 이는 실제 측정 결과나 엄격한 Heap 사용량 상한이 아니며 Allocator 오버헤드, 초과 Capacity 및 확장 중 임시 메모리를 제외한 계산값이다.
- 기본값은 내부 상수로 관리하고 이번 범위에는 Game 공개 용량 변경 API를 추가하지 않는다. 실제 게임별 필요성이 확인되면 초기화 설정을 통해 기본 / 최대 용량을 게임별로 조절할 수 있도록 확장 가능성을 유지한다. 공개 API의 구체적인 형태나 실행 중 변경 기능은 이번에 확정하지 않는다.
- 내부 테스트에서는 작은 용량으로 Overflow를 재현할 수 있는 비공개 접점을 고려한다. Game에 임의 입력 또는 테스트용 설정 API를 노출하지 않는다.
- 256 / 4,096은 첫 구현을 위한 합의된 기본값이다. 실제 sizeof(InputEvent), 두 vector의 Capacity, 수신 이벤트 수, 프레임 지연 및 메모리 사용량을 구현 후 측정하고 필요 시 조정한다. 동적 확장 및 할당 실패는 후속 논의에서 결정한다.

#### 1.5.5.3 동적 확장 및 용량 관리 — 확장 C안 + 용량 유지 C안 (합의 완료)

- Pending / Published는 순서대로 이벤트를 뒤에 추가하고 앞에서부터 비소비형으로 조회하는 Frame Event Buffer이다. std::queue의 pop 또는 vector 앞쪽 erase로 개별 이벤트를 제거하지 않는다. 다음 프레임에서 swap 및 clear로 일괄 정리하여 저장 공간을 재사용한다.
- Pending의 Size가 Maximum Event Count에 도달하면 신규 이벤트 기록을 중단한다. 이 제한은 실제 Capacity와 독립적이며 기본값은 4,096개이다.
- Size가 실제 Capacity에 도달하였고 최대 이벤트 개수에 미달하는 경우, 기존 Capacity의 2배와 Maximum Event Count 중 작은 값을 reserve 요청 용량으로 사용한다. 초기 용량은 256개로 확보하므로, 정확히 요청 용량이 할당되는 경우 256 → 512 → 1,024 → 2,048 → 4,096 순서로 확장한다.
- 향후 게임별 초기화 설정에도 동일한 확장 로직을 사용할 수 있도록 한다. 용량 계산 시 정수 Overflow가 발생하지 않도록 최대값 기준으로 안전하게 계산한다.
- 두 vector의 저장 공간은 각자 필요한 시점에 독립적으로 확장한다. Published는 공개 기간 동안 변경하거나 재할당하지 않으며, swap 후 Pending이 된 저장 공간만 입력 수집 중 확장할 수 있다.
- 확장된 Capacity는 InputSystem 종료까지 유지하고 자동 축소 및 매 프레임 shrink_to_fit()을 하지 않는다. 종료 시 저장 공간을 해제한다.
- reserve 요청은 최대 이벤트 개수를 넘지 않게 제한하되 표준 라이브러리의 실제 Capacity 및 Heap 사용량이 정확히 요청값과 같다고 보장하지 않는다. 커스텀 Allocator 및 별도 Memory Pool은 도입하지 않는다. 실제 Capacity 및 확장 비용은 구현 후 측정한다.
- 메모리 할당 실패 시 처리, 누락 수 집계 및 진단 정책은 1.5.5.4에서 확정한다. 이벤트 기록 성공 여부와 관계없이 입력 상태를 갱신하는 기존 1.4.3 정책은 유지한다.

#### 1.5.5.4 메모리 할당 실패 및 Overflow 처리 — 실패 C안 + 원인 B안 + 진단 C안 (합의 완료)

- 최대 이벤트 개수 초과와 실행 중 추가 저장 공간 할당 실패를 모두 Event Overflow로 처리한다. 최대 개수에 정확히 도달한 것만으로는 Overflow가 아니며, 기록 대상인 다음 이벤트를 저장하지 못할 때 발생한다.
- 최초 기록 실패 이후 해당 Pending 수집 구간에서는 추가 이벤트 기록 및 메모리 확장 시도를 중단한다 (C안). 기존 기록을 그대로 보존하여 최초 누락 직전까지의 순서를 유지한다. 이벤트 우선순위별 제거 및 병합을 하지 않는다.
- 기록 성공 여부에 관계없이 Key / Mouse Button의 Down / Pressed / Released, Modifier, Mouse Position / Delta / Wheel, Focus / Cursor 상태를 정상적으로 갱신한다. 강제 Release도 동일한 정책을 적용한다.
- 저장 대상이었으나 기록하지 못한 이벤트마다 Dropped Event Count를 증가시킨다. 무효 입력이나 정책상 무시한 입력, LWGF가 수신하지 못한 플랫폼 입력은 포함하지 않는다. Framework가 생성하는 강제 Release 등 유효한 기록 대상도 누락 시 집계한다.
- 최초 기록 실패 원인은 비공개 EventOverflowReason (None / CapacityLimit / AllocationFailed)으로 구분한다 (B안, 이름 후보). Reason이 None이 아닌지로 Overflow 여부를 판단할 수 있다. Game에는 기존 HasEventOverflow() 및 GetDroppedEventCount()만 제공하고 원인 조회용 공개 API는 추가하지 않는다.
- 실행 중 reserve 등의 메모리 할당 실패(std::bad_alloc)는 입력 수집 경로에서 처리하고 GLFW Callback 밖으로 전파하지 않는다. 기존 vector 요소가 보존되도록 InputEvent의 복사 / 이동 특성과 예외 안전성을 검증한다. 다른 프로그래밍 오류를 일괄적으로 Overflow로 숨기지 않는다.
- 최초 기본 저장 공간 확보 실패는 기존 1.5.4.3에 따라 Application 초기화 실패로 처리한다. 실행 중 입력 기록 실패만으로 프로그램을 종료하지 않되, 시스템 전체의 심각한 메모리 부족에서 정상 실행을 보장하지 않는다.
- 이벤트와 함께 해당 수집 구간의 Overflow 원인 및 누락 횟수를 Published에 확정한다. 공개 후 새 Pending을 준비할 때 Reason 및 누락 횟수를 초기화하고 정상 기록을 재개한다. BeginFrame에서 미공개 Pending의 누락 정보를 제거하지 않는다. 다음 구간에서 용량이 부족하면 확장을 다시 시도한다.
- 진단은 최초 Overflow 발생을 알리고 연속 발생 시 반복 출력을 제한한다 (C안). 이벤트마다 출력하지 않는다. 누락 횟수 및 저장 개수는 수집 구간 확정 시점의 값으로 진단에 사용할 수 있으며, 할당 실패 시 현재 / 요청 Capacity 등 원인 정보를 제공한다. 구체적 반복 제한 간격 및 출력 구현은 구현 단계에서 정한다.
- 별도 Logger System을 도입하지 않고 표준 오류 출력을 사용하며, 할당 실패 진단 자체에서도 불필요한 동적 할당을 피한다. 진단이 상태 갱신 및 기존 기록 보존을 방해하지 않아야 한다.
- 내부 테스트에서는 작은 최대 용량 및 제어 가능한 할당 실패를 통해 최초 누락 이후 기록 중단, 입력 상태 유지, 기존 순서 보존, 누락 횟수, 다음 구간 복구를 검증한다. 구체적 실패 재현 방법 및 검증 기준은 1.5.6 / 구현 단계에서 확정한다. Game / UI는 Overflow된 이벤트 기록을 완전한 입력 이력으로 취급하지 않는다.

#### 1.5.5.5 입력 상태 저장 구조 및 메모리 관리 최종 검토 — B안 (합의 완료)

- Keyboard Key 및 Mouse Button의 개별 상태는 DigitalInputState Struct의 bool down / pressed / released로 독립적으로 저장한다. 기존 Current / Previous 비교만으로 전환을 추론하지 않는다. 같은 수집 구간에 Press와 Release가 모두 발생하면 두 전환 상태가 동시에 true일 수 있다.
- Keyboard 및 Mouse Button 상태는 각각 지원 입력 개수에 해당하는 std::array<DigitalInputState, N>으로 관리한다. 입력 Enum의 Count 및 지원 범위를 기준으로 배열 크기를 정하고 인덱스 접근 전에 유효성을 검사한다. 별도 Bit Flag 압축이나 동적 할당은 도입하지 않는다.
- InputFrameState (내부 이름 후보)에는 Keyboard / Mouse Button 배열, ModifierState, Mouse Position / Delta / Wheel, Focus, Cursor Inside, EventOverflowReason 및 Dropped Event Count를 포함한다.
- InputSystem은 Pending / Published InputFrameState를 각각 보유하고, 별도의 두 std::vector<InputEvent>를 이벤트 저장 영역으로 유지한다.
- 프레임 확정 시 고정 크기의 입력 상태는 값 복사하고 이벤트 저장 공간은 1.5.5.1의 swap 방식으로 교환한다. Published 상태 및 이벤트의 수집 구간은 일치해야 한다. 공개 상태를 다음 BeginFrame까지 변경하지 않는다.
- 공개 이후 새 Pending 수집 구간을 준비할 때 Down, Mouse Position, Modifier, Focus, Cursor Inside는 유지한다. Pressed / Released, Mouse Delta / Wheel, Overflow Reason 및 Dropped Event Count만 초기화한다. Modifier는 좌우 Keyboard Down 상태와 일관되게 관리한다.
- Requested / Effective Cursor Mode, Delta 기준점 및 추적 유효 여부, 플랫폼 제어 함수 / Context Pointer, 초기화 및 진단 상태는 공개 프레임 Snapshot과 분리된 내부 제어 상태로 관리한다. Cursor Mode의 즉시 조회 / 적용 정책은 1.5.4.5를 유지한다.
- 이벤트 기록 실패에도 고정 입력 상태 갱신을 계속한다. 상태 갱신 및 프레임 확정에 추가 Heap Allocation을 요구하지 않는 방향으로 구현한다.
- 고정 상태의 단순성과 가독성을 우선하고 추가적인 메모리 압축 및 커스텀 Allocator / Memory Pool은 도입하지 않는다. 실제 sizeof(InputEvent), sizeof(InputFrameState), vector Capacity, 메모리 및 프레임 비용은 구현 후 측정한다. 1.5.5.2의 초기 256개 / 최대 4,096개 및 향후 게임별 설정 확장 방침은 유지한다.

프레임 확정 예시 (설계 설명이며 실제 구현 코드가 아님):

    m_publishedState = m_pendingState;
    m_pendingEvents.swap(m_publishedEvents);
    m_pendingEvents.clear();
    // Pending의 프레임 한정 상태만 초기화하고 지속 상태 유지.

Memory Management의 주요 구조 및 정책은 합의 완료이며, 실제 크기와 성능은 1.5.6의 검증 및 구현 결과를 통해 확인한다.

### 1.5.6 완료 기준 및 검증 방법 — 합의 완료

#### 1.5.6.1 내부 자동 테스트 — A안 (직접 작성 + CTest, 합의 완료)

- C++ 테스트 코드를 직접 작성하고 CMake / CTest로 실행한다. 초기 범위에서는 GoogleTest, Catch2 및 별도 테스트 / Mock Framework를 추가하지 않는다.
- 테스트 실행 파일은 Game / SampleGame 배포 실행 파일과 분리한다. 1.5.4.6의 InputSystemTestAccess를 이용하여 실제 내부 입력 처리 경로에 결정적인 입력 순서를 전달하고 프레임 확정 후 공개 API 결과를 검증한다. GLFW Window, OpenGL Context 또는 실제 사용자 입력 없이 실행 가능해야 한다.
- 플랫폼 제어 성공 / 실패 / 복구는 기존 함수 포인터 및 Context Pointer 접점에 테스트용 함수를 연결하여 검증한다. 실제 OS 입력 전달 및 Cursor 제한, Windows IME 확정 문자 수신은 1.5.6.2 Manual Test 및 플랫폼 연동 검증으로 구분한다.
- 테스트 프로젝트는 tests/CMakeLists.txt 아래 tests/Unit/ 및 tests/Manual/로 구분한다 (1.5.6.2). 자동 테스트 파일 후보는 tests/Unit/InputSystemTests.cpp, tests/Unit/InputSystemTestAccess.h이다. 정확한 파일명 및 테스트 실행 단위는 구현 단계에서 결정한다.

필수 자동 검증 범위:

| 분류 | 검증 항목 |
| --- | --- |
| Keyboard / Mouse Button | Press / Release / Down, 동일 구간 Press → Release, Press → Release → Press, Repeat에서 Pressed 미발생, 8개 Mouse Button, 잘못된 Key / Mouse Button 값 |
| Event / Modifier | 장치 간 수신 순서, 7종 Payload의 GetIf 일치 / 불일치, 이벤트별 Modifier Snapshot, 좌우 Modifier 독립 상태, 비소비형 반복 조회 |
| Mouse / Unicode | Mouse Position 및 Delta, 수평 / 수직 Wheel 누적, 음수 / Window 외부 좌표, 최초 위치 기준점, 유효한 Unicode, 잘못된 Unicode 및 NaN / Infinity |
| Focus / Cursor | Focus 상실 시 강제 Release, 강제 해제 순서 및 Modifier, 중복 Release 방지, Focus 미보유 일반 입력 차단, 복구 시 임의 Press 방지, Cursor Boundary 독립 처리, Cursor Mode 적용 성공 / 실패 / 복구 |
| Input Lifecycle | Pending / Published 분리, 공개 이후 수신한 입력 보존, 지속 상태 유지, 프레임 한정 상태 초기화, 입력 없는 프레임, 초기화 및 종료 상태 |
| Memory / Overflow | 기본 Capacity 확보, 동적 용량 확장, 최대 이벤트 개수 제한, Overflow 이후 상태 갱신, 누락 수 집계, 할당 실패 재현 및 기존 이벤트 보존, 다음 수집 구간 복구, Swap 및 Capacity 재사용 |

자동 테스트 완료 기준:

- Debug / Release 모두 빌드 및 테스트 실행에 성공하고 필수 검증 항목 전체를 통과한다.
- 동일한 입력에서 동일한 결과를 재현할 수 있으며 사람의 키보드 / 마우스 조작이나 Window 실행이 필요하지 않다.
- 실패 시 실패 항목 및 원인을 확인할 수 있고 테스트 실행 결과에 실패가 반영된다. Release에서 NDEBUG로 제거될 수 있는 assert에만 의존하지 않는다.
- 테스트 코드는 Game 배포 실행 파일에 포함하지 않는다.
- 실제 CMake 빌드 디렉터리에 맞춰 CTest를 실행한다. 예: `ctest --test-dir build -C Debug --output-on-failure`, `ctest --test-dir build -C Release --output-on-failure`.
- 테스트 함수의 구체적 구성, 할당 실패 재현 방법 및 CTest 등록 단위는 구현 단계에서 확정한다. 위 목록은 합의한 검증 계획이며 테스트 작성 또는 통과를 의미하지 않는다.

#### 1.5.6.2 Manual Test 및 플랫폼 연동 검증 — 콘솔 메뉴 방식 (합의 완료)

목적 및 범위:

- SampleGame은 기존 Framework 사용 예제 역할을 유지하고, 신규 기능의 상세 검증은 독립된 Test 프로그램에서 수행한다. SampleGame의 기존 기능 회귀 검증은 별도로 유지한다.
- tests/Unit/은 Window 없는 자동 테스트, tests/Manual/은 실제 Windows / GLFW / Framework 연동 및 사용자 조작을 통한 수동 테스트로 구분한다. 현재 합의한 Input System 검증 범위를 두 방식으로 가능한 한 빠짐없이 검증한다. 결정적 입력, 잘못된 값, Overflow 및 할당 실패 재현 등은 자동 테스트를 우선하며 실제 장치 / OS 동작은 수동 테스트에서 확인한다.
- Test 소스는 GitHub 저장소에 유지하되 Framework Release 배포 패키지 및 완성 Game에는 Test 실행 파일을 포함하지 않는다. SampleGame의 배포 포함 여부는 별도 정책으로 남긴다.
- CMake Option으로 Test 빌드를 선택하며 기본값은 OFF로 한다 (이름 후보: LWGF_BUILD_TESTS). Framework 개발 및 CI의 테스트 빌드에서는 명시적으로 활성화하고 기존 CTest 회귀 검증이 생략되지 않게 한다. 기존 CMake / CI 구성과 통합하는 구체적인 변경은 구현 단계에서 진행한다.

Manual Test 사용 방식:

- 별도의 콘솔 실행 프로그램에서 숫자 메뉴로 검증 항목을 선택하고, 해당 항목의 실행 안내, 입력 상태 / 이벤트 및 관찰 결과를 콘솔 Log로 확인한다. 실제 플랫폼 입력 검증에는 LWGF의 Application / Window 및 공개 InputSystem API를 사용한다. 콘솔은 메뉴와 Log 출력 역할을 담당하고 입력 검증 자체는 Framework Window에서 수행한다.
- 테스트 Window가 활성화된 동안 메뉴 입력 대기로 Game Loop / 이벤트 수집이 차단되지 않아야 한다. Window 종료 또는 테스트 종료 후 Cursor Mode 등 제어 상태를 안전하게 복구하고 메뉴로 돌아가 다른 검증을 실행할 수 있도록 한다.
- 테스트 항목별 검증 절차와 기대 결과를 제공한다. 실제 OS 동작처럼 사람이 판단해야 하는 항목은 확인하지 않고 자동 PASS로 처리하지 않는다. 결과를 통과 / 실패 / 미검증으로 구분할 수 있도록 한다.
- 모든 이벤트를 출력하는 경우와 상태 변화 중심의 출력을 구분하고, 과도한 Mouse Move / Repeat Log가 검증을 방해하지 않도록 한다. 성능 측정은 상세 Log 출력을 비활성화한 별도 조건에서 실시한다.
- 범용 테스트 Editor, GUI 테스트 관리 시스템, 별도 Logger Framework, 실제 Game에 포함되는 테스트용 입력 API는 도입하지 않는다. 이후 Text / Rendering / UI 등 실제 필요가 생길 때 검증 항목을 추가할 수 있는 단순한 메뉴 구조를 유지한다.

필수 수동 검증 범위 (메뉴 이름 및 세부 구성은 구현 시 결정):

| 검증 분류 | 실제 조작 및 기대 결과 |
| --- | --- |
| Keyboard / Repeat | Press / Hold / Release, OS Repeat, 짧은 입력 및 상태 API와 이벤트 일치 확인 |
| Mouse Button | 지원 8개 버튼 중 사용 가능한 장치 입력 확인, Press / Hold / Release, 위치 Snapshot 확인 |
| Mouse Move / Wheel | 좌측 하단 원점 좌표, Delta 방향 및 누적, 수평 / 수직 Wheel 및 소수값 수신 확인 |
| Modifier / Event Ordering | 좌우 Ctrl / Shift / Alt / Super 및 조합 입력, 장치 간 수신 순서와 이벤트별 Modifier 확인 |
| Unicode Text | 영문 / 숫자 / 기호 및 Windows 한글 확정 문자, 수신 Code Point 확인; 전체 IME 조합 / 후보 창 및 한글 렌더링은 기존 제외 범위 유지 |
| Focus / Cursor Boundary | Alt+Tab 및 Window 전환, 강제 Release 순서, 중복 해제 / Stuck 입력 방지, 복구 시 가짜 Press / Delta 방지, 외부 드래그 및 재진입 |
| Cursor Mode | Normal / Hidden / Confined / Disabled 적용 및 전환, 요청 / 적용 상태 조회, Focus 상실 / 복구, 가상 좌표, 전환 시 가짜 Delta 및 안전한 해제 확인 |
| Frame Lifecycle / Overflow | 프레임별 공개 상태 및 이벤트 관찰, 실제 입력량 증가 / 프레임 지연 시 동작 확인; 정확한 용량 경계 및 강제 할당 실패는 자동 테스트로 검증 |
| Application / 회귀 | 초기화, 정상 종료 및 재실행, 기존 SampleGame의 입력 및 기타 기존 기능 회귀 확인 |

완료 기준:

- Debug / Release에서 Test 빌드가 가능하고 콘솔 메뉴로 각 필수 수동 검증을 실행할 수 있다. 테스트 Window에서 실제 입력을 조작하며 상태 / 이벤트 / 기대 결과를 확인할 수 있다.
- 합의한 정책의 자동 및 수동 검증 결과를 기록한다. 장치나 OS 제약으로 미검증인 항목은 명시하고 통과로 간주하지 않는다. 한글 확정 문자 수신이 불가능하거나 불완전하면 1.3 정책대로 최소 IME 선행 필요성을 재검토한다.
- 수동 테스트 종료 후 Window / Cursor 및 Resource가 정상적으로 정리되고 다음 항목을 실행할 수 있어야 한다. 기존 SampleGame은 상세 테스트 코드 없이 사용 예제로 유지하고 별도 회귀 검증을 수행한다.
- Test 비활성 빌드 및 Framework / Game 배포에 Test 실행 파일이 포함되지 않는 것을 확인한다. 본 합의는 검증 프로그램의 구현 및 통과를 의미하지 않는다.

#### 1.5.6.3 MazeRunner 적용 및 회귀 검증 — B안 (호환성 검증 후 필요한 부분만 개선, 합의 완료)

- LWGF Input System 구현 및 Unit / Manual Test 검증 후 MazeRunner의 별도 검증 브랜치에서 검증 대상 LWGF 커밋으로 Submodule을 갱신한다. 기존 안정 버전을 유지하고 갱신 전후 결과를 비교한다.
- 먼저 기존 Game 코드 그대로 Debug / Release 빌드, 자동 테스트 및 실제 Endless Mode 회귀 검증을 수행한다. 이후 확인된 문제 및 실제 사용성 개선에 필요한 부분만 신규 API를 적용하고 재검증한다. 전체 Game 입력 구조를 Event 기반으로 개편하지 않는다.
- 기존 Application 입력 API 유지 목적은 이번 전환의 호환성 검증이다. 영구적인 호환성 보장이 아니며, 동일 역할 API의 중복을 줄이기 위해 향후 기존 위임 API를 제거할 수 있다. 대체 InputSystem API 및 변경 필요성을 문서 / 변경 안내에 명시한다 (1.5.2). 신규 코드에서는 InputSystem 경로를 우선 사용한다. 상태 조회 자체를 Event 방식으로 일괄 대체하지 않는다.
- 기존 Pressed / Released의 의미 변경(같은 수집 구간에 동시에 true 가능)과 Mouse Position Snapshot의 영향을 문서화하고 회귀를 확인한다.
- MazeRunner의 HeldMovementInput, 0.14초 공통 이동 간격, 방향 우선순위 및 재입력 제한은 Game 정책으로 유지한다. Framework의 OS Repeat가 이를 대신하지 않는다.
- 기존 IsClicked의 프레임 최종 Mouse Position 대신 MouseButtonEvent의 Press 당시 위치 활용, 짧은 방향키 입력의 처리, Q + 방향키 입력 순서의 개선은 실제 검증 후 필요한 경우에만 적용한다. 중복 클릭 / 화면 전환 / 아이템 소비 및 Overflow된 이벤트 목록에 의한 잘못된 판단을 방지한다.
- 신규 Puzzle / Editor / Custom Mode 구현 및 Wheel / Delta / Unicode / Cursor 기능의 임시 Game 적용은 이번 범위에서 제외한다. 아직 Game에서 사용하지 않는 입력 기능은 Unit / Manual Test로 검증한다. Game 전용 입력 규칙이나 단축키를 Framework API에 추가하지 않는다.

필수 회귀 검증 범위:

| 분류 | 검증 내용 |
| --- | --- |
| 방향키 이동 | 단일 / 연속 이동, 방향 전환 및 우선순위, 기존 이동 간격, 짧은 입력과 프레임 지연의 영향 |
| Recall / Wall Break / Teleport | Space, Q + 방향키의 양쪽 입력 순서, T 선택 / 확정 / 취소, 중복 소비 및 의도하지 않은 일반 이동 방지 |
| 화면 / 게임 상태 | ESC 일시정지 및 복귀, 카운트다운 / 스테이지 전환 후 재입력 정책, 게임 오버 / 재시작 |
| 마우스 UI | 기존 메뉴, 통계, 랭킹, 결과 화면의 클릭 / Hover 및 화면 전환 |
| Focus | Alt+Tab 등 Focus 상실 / 복구 후 Stuck Input 및 임의 Press 방지 |
| 기존 기능 | Endless Mode 스테이지 진행, 기록 / 통계 저장, Steam 연동, 기존 자동 테스트 |

완료 기준:

- MazeRunner Debug / Release 빌드와 기존 자동 테스트가 성공하며 기존 Endless Mode 및 필수 입력 회귀 검증을 통과한다. 신규 API 적용 부분은 별도로 재검증한다.
- Steam 등 실제 환경 제약으로 검증하지 못한 항목은 미검증 및 사유로 기록하고 통과로 간주하지 않는다.
- LWGF 검증 대상 커밋, MazeRunner 변경 전후 검증 결과, 필요한 Game 변경 및 API 전환 안내를 기록한다. Framework 변경과 Game 변경은 별도 브랜치 / PR로 관리한다. 이번 문서 PR은 실제 Submodule 갱신 또는 Game 코드 변경을 하지 않는다.

#### 1.5.6.4 성능 측정 및 최종 완료 기준 — 측정 B안 + 합격 판단 C안 (합의 완료)

성능 측정:

- Goals.md의 측정 원칙을 유지한다. Windows 작업 관리자 / Performance Monitor 등 외부 도구와 최소한의 테스트용 내부 측정을 병행한다 (B안). 자체 Profiler / Logger System이나 성능 측정 전용 공개 API는 추가하지 않는다.
- 기존 안정 버전과 변경 버전을 동일한 작업 조건에서 비교한다. 실제 측정 대상 커밋, PC / OS / 장치, 빌드 설정, Window 크기, VSync / FPS 제한, 백그라운드 부하, 측정 도구 및 단위를 기록한다. Release를 성능 측정 기준으로 삼고 기능은 Debug / Release 모두 검증한다. 상세 이벤트 Log는 성능 측정 중 비활성화한다.
- 초기 측정 조건은 시나리오당 60초 / 3회 반복을 권장한다. Startup 및 파일 크기는 별도로 측정하며, 반복 결과의 편차에 따라 측정 시간을 조절하고 이유를 기록한다. 비교 전후 동일 조건을 적용한다.
- 측정 항목: Idle / Runtime RAM 및 CPU, GPU, Startup Time, 평균 FPS, Frame Time (Average / P95 / P99 / Max), 실행 파일 및 필수 배포 파일 크기. RAM 지표 종류와 CPU / GPU 측정 범위 등은 동일하게 유지한다. VSync 등으로 차이가 가려지는 경우 같은 조건의 제한 해제 측정을 별도로 수행할 수 있다.
- Input System 내부 확인: sizeof(InputEvent), sizeof(InputFrameState), sizeof(InputSystem), 두 vector의 실제 Capacity, 확장 횟수, 최대 수신 이벤트 개수, Overflow 및 누락 횟수. 테스트 전용 접점을 사용하며 배포 Game에 상세 측정 기능을 강제하지 않는다.

| 시나리오 | 측정 및 검증 대상 |
| --- | --- |
| Idle | Window 실행 후 입력 없이 유지 |
| Normal Input | 일반적인 Keyboard / Mouse 조작 |
| Heavy Input | 지속 Mouse Move 및 복수 입력 |
| Frame Delay / Overflow | 입력량 증가, 프레임 지연, 확장 및 기록 실패 처리 |
| Recovery | 동일 부하 반복 시 확보한 공간 재사용 및 지속적인 메모리 증가 여부 |
| Real Gameplay | MazeRunner 기존 Endless Mode 실제 플레이 |

- 기존 버전에 없는 Overflow 등은 신규 기능 단독 검증으로 구분하며 기존 버전의 미지원 기능을 동일하게 측정했다고 간주하지 않는다.
- 성능 합격 판단은 실제 변화량과 원인 기반으로 수행한다 (C안). 근거 없는 절대 RAM / FPS 기준이나 상대 성능 저하 비율을 미리 고정하지 않는다. 의미 있는 저하가 확인되면 원인 및 영향, 수정 또는 수용 이유를 기록하고 검토한다.
- 초기화 이후 입력이 없는 프레임 및 확보한 용량 내 이벤트 저장에 InputSystem 자체의 반복 Heap Allocation이 없어야 한다. 두 버퍼가 동일 부하에 필요한 용량을 확보한 이후 동일 부하 반복 시 불필요한 재할당 및 지속적인 메모리 증가가 없어야 한다. Capacity 유지 정책에 따라 입력 감소 직후 RAM 감소를 요구하지 않는다.
- 최대 이벤트 개수 제한, Overflow 후 상태 갱신 / 복구, 종료 시 소유 Resource 해제를 검증한다. 실제 Heap 사용량과 Capacity 요청량은 구분한다.
- 변경 전후 측정값, 조건, 편차 및 원인 분석을 GitHub 문서로 남긴다. 기록 위치 후보는 docs/Performance/InputSystem.md이며 세부 파일명은 구현 단계에서 결정한다. 실제 측정 전 수치를 결과로 기록하지 않는다.

Input System 최종 완료 기준 (Definition of Done):

- [ ] Keyboard / Mouse Button 상태 조회, 7종 입력 이벤트 및 순서, Modifier / Repeat / Unicode 확정 문자, Mouse Position / Delta / Wheel, Focus / Cursor Boundary / Cursor Mode, Overflow 및 메모리 할당 실패 정책을 구현하고 검증한다.
- [ ] Application / InputSystem 책임 분리, Pending / Published Snapshot, Event Buffer swap / 재사용, 기본 256개 / 최대 4,096개 및 확장 정책, 공개 API / Lifetime을 준수한다. 불필요한 외부 의존성, 추상화 및 Game 전용 로직을 추가하지 않는다.
- [ ] Debug / Release 빌드, 필수 CTest 전체, 독립 Manual Test, 기존 SampleGame 회귀, MazeRunner Endless Mode 회귀 및 실제 사용성을 검증한다 (1.5.6.1~1.5.6.3).
- [ ] 변경 전후 성능 측정 및 내부 메모리 확인 결과를 기록한다. 의미 있는 저하의 원인을 분석하고 수용 여부를 검토한다. 반복 할당, 누수 및 복구 문제를 검증한다.
- [ ] 테스트 실행 파일을 Framework / Game Release 배포에서 제외한다. 신규 API 사용법, 입력 의미 변경, 기존 중복 API의 향후 제거 가능성 및 대체 경로를 문서화한다.
- [ ] 필수 검증 실패를 해결하고 재검증한다. 장치 / OS / Steam 환경 제약 등으로 수행하지 못한 항목은 미검증 사유 및 후속 확인 필요성을 기록하며 통과로 간주하지 않는다. 필수 항목의 미검증 상태에서는 전체 검증 완료를 선언하지 않는다. 한글 확정 문자 수신 문제는 기존 1.3 정책에 따라 최소 IME 선행 필요성을 검토한다.

위 체크리스트는 구현 및 검증용이며 설계 합의 완료와 구분한다.

구현 진행 순서 (권장, 실제 PR 분할은 구현 시 결정):

1. InputSystem 기본 구조 및 상태 관리, Key / Mouse Button, 기존 API 위임.
2. Event System 및 Frame Lifecycle (Payload, Modifier, Pending / Published, Event Buffer).
3. 확장 입력 (Wheel, Delta, Unicode, 8개 Mouse Button).
4. Focus / Cursor Boundary / Cursor Mode 및 강제 해제.
5. Memory Management / 오류 처리 통합 검증.
6. Unit / Manual Test 및 SampleGame 회귀, 성능 측정, 사용 문서 및 배포 검증.
7. MazeRunner 별도 브랜치에서 Submodule 갱신 및 회귀 검증.

각 단계는 빌드 및 검증 가능한 범위로 나눈다. 자동 테스트는 각 기능과 함께 작성하며 메모리 정책은 Event Buffer 구현 시점부터 적용한다. 단계 구분 때문에 이미 합의된 Lifecycle / Focus 정책을 위반하는 중간 구현을 배포하지 않는다. 구현 전 기존 안정 버전의 측정 기준을 확보한다. 문서 PR 병합 이후 별도 feature 브랜치 / PR로 진행하고 main 직접 변경 및 Release는 별도 판단한다.

## 5. 공통 완료 기준 및 검증 방향

- 기존 C++20 / CMake 유지 및 이번 입력 API 전환의 호환성 검증. 중복 Application 입력 API는 향후 정리 / 제거 가능하며 대체 API와 전환 방법을 안내한다 (1.5.2). Pressed / Released의 의미 변경은 문서화 및 회귀 검증.
- 사용하기 쉬운 Game API, 명확한 Resource Ownership / Lifetime, 불필요한 외부 의존성 최소화.
- 짧은 입력과 동일 프레임 복수 입력 및 장치 간 순서, Repeat, 좌우 Modifier, Wheel / Delta, 8개 Mouse Button 검증.
- Unicode 및 Windows 한글 확정 문자, Focus 전환·강제 해제, 외부 드래그 및 Cursor Mode 전환, Overflow / Invalid Input 검증.
- Window 없는 내부 상태 처리 CTest와 실제 Windows 입력 및 Cursor 동작의 독립 Manual Test를 구분한다. SampleGame은 사용 예제로 유지하며 기존 기능 회귀 검증을 별도로 진행한다.
- Debug / Release 빌드, CTest, 기존 기능 회귀, MazeRunner 적용 가능성 및 기존 Endless Mode 입력 회귀.
- 변경 전후 RAM / CPU / GPU / Frame Time / FPS / 시작 시간 및 가능한 경우 실행 파일·필수 파일 용량 비교. 측정 이전에 성능 목표 수치나 향상 효과를 확정하지 않는다.
- 사용법 및 정책 문서 작성.

## 6. 진행 현황과 후속 관리

Requirement / Policy:

- [x] 1.1 입력 이벤트와 상태 조회 (1.1.1~1.1.6)
- [x] 1.2 마우스 이동 및 휠 (1.2.1~1.2.3)
- [x] 1.3 Unicode 문자 입력 초기 범위
- [x] 1.4 공통 예외 정책 (1.4.1~1.4.4)

Technical Design (6 / 6 합의 완료):

- [x] 1.5.1 Architecture — B안
- [x] 1.5.2 Public API 접근 정책 — B안 (전환 호환성 유지, 향후 중복 API 정리 및 대체 경로 안내)
- [x] 1.5.3 Event Structure — 합의 완료
  - [x] 1.5.3.1 이벤트 데이터 표현 방식 — C안 (`std::variant`)
  - [x] 1.5.3.2 이벤트 종류 및 Payload 구성 — B안 (입력 종류별 7개 Payload)
  - [x] 1.5.3.3 Modifier 표현 방식 — C안 (Bit Flag + 조회 함수, 공통 영역 저장)
  - [x] 1.5.3.4 일반·강제 Release 표현 방식 — B안 (ReleaseReason Enum 분리)
  - [x] 1.5.3.5 좌표 및 Unicode 데이터 타입 — double + X/Y Struct + char32_t
  - [x] 1.5.3.6 이벤트 조회 API 및 Lifetime — span + 프레임 한정 Lifetime + GetIf
  - [x] 1.5.3.7 최종 구조 및 Game 사용 예시
- [x] 1.5.4 Input Lifecycle — 합의 완료
  - [x] 1.5.4.1 프레임 경계 및 입력 수집 방식 — B안 (Pending / Published 분리)
  - [x] 1.5.4.2 GLFW Callback 등록 및 책임 분리 — B안 (Application + static Callback + Window User Pointer)
  - [x] 1.5.4.3 InputSystem 초기화 및 종료 — B안 (실제 초기 환경 상태 조회 및 안전한 Resource 정리)
  - [x] 1.5.4.4 Focus 전환 및 강제 해제 처리 — B안 (InputSystem 직접 해제 + 신규 Press부터 복구)
  - [x] 1.5.4.5 Cursor Boundary 및 Mode 전환 처리 — Boundary B안 + 즉시 적용 A안 + 플랫폼 연결 B안
  - [x] 1.5.4.6 내부 입력 처리 및 테스트 접점 — B안 조합 (private + friend, 테스트 접근 클래스, std::optional)
- [x] 1.5.5 Memory Management — 합의 완료
  - [x] 1.5.5.1 이벤트 저장 자료구조 및 메모리 재사용 — C안 (vector + swap)
  - [x] 1.5.5.2 기본 용량 및 최대 용량 — 용량 C안 (256 / 4,096) + 설정 A안 (내부 기본 상수, 향후 게임별 설정 확장)
  - [x] 1.5.5.3 동적 확장 및 용량 관리 — C안 조합 (2배 확장 + 종료까지 유지)
  - [x] 1.5.5.4 메모리 할당 실패 및 Overflow 처리 — C/B/C안 (수집 구간 기록 중단 + 내부 원인 + 진단 반복 제한)
  - [x] 1.5.5.5 입력 상태 저장 구조 및 메모리 관리 최종 검토 — B안 (DigitalInputState + std::array + InputFrameState 값 복사)
- [x] 1.5.6 완료 기준 및 검증 방법 — 합의 완료
  - [x] 1.5.6.1 내부 자동 테스트 — A안 (직접 작성 + CTest)
  - [x] 1.5.6.2 Manual Test 및 플랫폼 연동 검증 — 콘솔 메뉴 + Log, Unit / Manual 분리, 선택 빌드 및 배포 제외
  - [x] 1.5.6.3 MazeRunner 적용 및 회귀 검증 — B안 (호환성 검증 후 필요한 부분만 개선, 향후 API 전환 안내)
  - [x] 1.5.6.4 성능 측정 및 최종 완료 기준 — B/C안 (외부 도구 + 최소 내부 측정, 결과 / 원인 기반 판단)

Input System의 전체 설계 논의는 완료되었다. 구현 / 검증 진행 상황은 별도의 feature PR 및 1.5.6.4의 완료 체크리스트로 관리한다.

LWGF 2~6은 별도 후속 설계 대상이다. 위 상태는 설계 합의 진행률이며 구현 진행률이 아니다.

## 7. GitHub 및 논의 방식

기존 브랜치 정책: feature/* → develop → main → Tag / GitHub Release. 기획은 docs/framework-expansion-plan 브랜치의 develop 대상 PR에 누적한다. Input System 설계 합의가 완료되었으므로 최종 검토 후 해당 PR을 develop에 병합할 수 있다. 후속 기능 구현은 병합된 develop에서 분기한 별도 feature 브랜치에서 진행한다.

- 각 단계의 Product Goal / Requirement / Policy / Technical Design을 분리한다.
- 이미 합의한 정책을 이유 없이 반복 논의하지 않는다. 기술적 제약, 충돌 또는 누락이 발견되면 근거를 들어 재검토한다.
- 세부 항목별 대안과 장단점, 예외, 사용 예시 및 검증 가능한 완료 기준을 논의하고 사용자 합의 사항만 확정한다.
- 합의한 항목을 동일 문서 및 PR에 후속 커밋으로 반영한다. 변경 파일 및 PR 상태를 다시 확인한다.
- main / develop 직접 수정, 동기화 또는 Merge는 별도 승인 없이 하지 않는다.
- 이번 최초 문서 PR은 문서만 변경한다. 코드 구현, 로컬 빌드, 실제 입력 및 성능 검증은 아직 수행하지 않았다.

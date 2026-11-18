# SageStyle 재정의 범위

`sageremy-ui`의 상세 규격이다. `SageStyle`(Fusion 기반 `QProxyStyle`) · `QPalette` · 앱 폰트를 만들거나 고칠 때 읽는다. 구조 규칙은 `coding-design/references/style.md`, 값은 `design-values.md`. 여기서는 값을 상수 이름으로만 가리킨다.

## 팔레트 역할

`main.cpp`에서 한 번 적용하는 `QPalette`의 역할 대응이다. 표에 없는 역할은 Fusion 기본값을 둔다.

| `QPalette` 역할 | 값 | SageSDI 용도 |
|---|---|---|
| `Window` | `SAGE_COLOR_APP_BACKGROUND` | 앱 배경 · 콘텐츠 영역 |
| `Base` | `SAGE_COLOR_PANEL` | 입력칸 · 표 · 패널 면 |
| `AlternateBase` | `SAGE_COLOR_LIST_ROW_ALT` | 표 교대 행 |
| `WindowText` · `Text` · `ButtonText` | `SAGE_COLOR_TEXT` | 본문 · 표 · Secondary 버튼 글자 |
| `PlaceholderText` | `SAGE_COLOR_TEXT_PLACEHOLDER` | 입력칸 안내 · 빈 값 `—` |
| `Button` | `SAGE_COLOR_PANEL` | Secondary 버튼 면 |
| `Highlight` | `SAGE_COLOR_LIST_ROW_SELECTED` | 표 선택 행 면 |
| `HighlightedText` | `SAGE_COLOR_TEXT` | 표 선택 행 글자 (SageSDI 표는 선택 행 글자색을 바꾸지 않는다 — `SageListCtrl.cpp:331`) |
| `Accent` | `SAGE_COLOR_PRIMARY` | 주요 액션 · 탭 인디케이터 · 진행 막대 |
| `Mid` | `SAGE_COLOR_BORDER` | 구분선 `QFrame::HLine` · `VLine` (메인 창 세로선 · 헤더 하단선) |

`SageSurface`의 변형은 자기 팔레트를 `SageStyle::polish`에서 받고, 자식 위젯이 물려받는다.

| 변형 | `Window` · `Base` | `WindowText` · `Text` | `Mid` (구분선 `QFrame::HLine`) |
|---|---|---|---|
| `Sidebar` | `SAGE_COLOR_SIDEBAR` | `SAGE_COLOR_SIDEBAR_TEXT` | `SAGE_COLOR_SIDEBAR_DIVIDER` |
| `Panel` | `SAGE_COLOR_PANEL` | 앱 팔레트 그대로 | 앱 팔레트 그대로 |
| `DialogBody` | `Window`만 `SAGE_COLOR_PANEL` (다이얼로그 흰 면) | 앱 팔레트 그대로 | `SAGE_COLOR_LIST_GRID` — 다이얼로그 본문 안 구역 구분선 (CAFE24 연결 확인 창 주문 경로, T23) |

`SageLabel`의 변형은 polish에서 폰트와 글자색(`WindowText`)을 받는다 — `Title`(화면 제목 · 팔레트 그대로), `SecondaryCaption`(캡션 · `SAGE_COLOR_SECONDARY_TEXT`), `MutedCaption`(캡션 · `SAGE_COLOR_TEXT_MUTED`), `Section`(섹션 제목 · 면 `SAGE_COLOR_LIST_HEADER` 채움), `FormLabel`(본문 · `SAGE_COLOR_TEXT_MUTED`), `SidebarLogo`(로고 · 면 팔레트 그대로), `Heading`(섹션 제목 · 면 없음, T23 오류 상세 창 몰 이름).

서버 응답 상자 `SageRawTextView`(T23)는 `SageStyle::polish`에서 팔레트 `Base`(상자 면)를 `SAGE_COLOR_APP_BACKGROUND`로 받는다. 테두리는 `QFrame::Box`라 *재정의하는 표준 위젯 요소*의 패널 경계와 같은 1px `SAGE_COLOR_BORDER`다. `QAbstractScrollArea` 파생(`QTextEdit` · `QTableView`)은 기본 그림자가 `Sunken`이라 `setFrameShape(QFrame::Box)`만 하면 frameWidth가 2가 된다 — `setFrameShadow(QFrame::Plain)`을 함께 줘야 1이다(`SageTableView` · `SageRawTextView`, 리뷰 2회차 S1). **글자 글꼴 · 글자색 · 줄 높이 · 안쪽 여백은 위젯이 문서 형식(`QTextCharFormat` · `QTextBlockFormat` · 루트 `QTextFrameFormat`)으로 스스로 정한다** — `QTextEdit`의 글자는 위젯 글꼴 · 팔레트가 아니라 문서 형식을 따르고, 원문(고정폭 · `SAGE_COLOR_TEXT`)과 안내 문구(캡션 12 · `SAGE_COLOR_SECONDARY_TEXT` — 서버 응답이 없음 · 300자 넘음 · 여러 응답 비교 · 해당 없음일 때, `fix/t23-server-response-states`)가 형식이 달라 polish 한 번으로 정할 수 없어서다(리뷰 R4, 2026-11-18)

## 재정의하는 표준 위젯 요소

| 위젯 | `QStyle` 요소 (후보) | 규격 | 변형 |
|---|---|---|---|
| `QPushButton` | `PE_PanelButtonCommand` · `CE_PushButtonLabel` | 높이 `SAGE_BUTTON_HEIGHT`, 테두리 `SAGE_BORDER_THICKNESS`, 글자 Regular. 면 · 테두리 · 글자색은 변형 · 상태별 (아래) | `SageButtonVariant` |
| `QToolButton` (아이콘 단독) | `PE_PanelButtonTool` | 정사각 — 크기는 쓰는 곳의 상수 (캡션 닫기 `SAGE_DLG_CAPTION_BTN_SIZE`). SageSDI 문서의 `SAGE_ICON_BUTTON_SIZE`(32)는 코드에 없다. 아이콘 `SAGE_ICON_SIZE` · 선 `SAGE_ICON_STROKE`, 툴팁 필수. 모양은 `Ghost` 버튼과 같다 (SageSDI 캡션 닫기는 `SAGE_BUTTON_GHOST` — `SageDialogCaptionBar.cpp:27`) | — |
| `QLineEdit` | `PE_PanelLineEdit` · `PE_FrameLineEdit` · `SE_LineEditContents` · `CT_LineEdit` | 높이 `SAGE_EDIT_HEIGHT`. 보통: 면 `SAGE_COLOR_PANEL` · 테두리 `SAGE_EDIT_BORDER_WIDTH` `SAGE_COLOR_BORDER` · 글자 `SAGE_COLOR_TEXT`. 비활성: 면 `SAGE_COLOR_LIST_HEADER` · 글자 `SAGE_COLOR_TEXT_PLACEHOLDER` (`SageEdit.cpp` `CtlColor`). **키보드 포커스: 테두리 `SAGE_COLOR_PRIMARY`** (SageSDI에는 없다 — 사용자 결정 2026-09-28). 오류 테두리가 포커스보다 우선한다. hover는 그리지 않는다. 글자 좌우 여백 `SAGE_DLG_EDIT_TEXT_PAD_X`(다이얼로그, SageSDI 리터럴 4 — `SageLoginDlg.cpp:139`), 세로는 가운데. **읽기 전용**(경로 칸): 면 `SAGE_COLOR_APP_BACKGROUND` · 글자 왼쪽 여백 `SAGE_EDIT_TEXT_LEFT_PAD` (T13 — 경로 칸을 쓰던 `SageWorkflowInputPanel`은 T21 PR7에서 삭제됨) | `SageLineEditVariant` (`Normal` · `Error` — 오류 테두리 `SAGE_COLOR_ERROR` · `Active` — 테두리 `SAGE_COLOR_PRIMARY`, 날짜 팝업의 종료일 칸이 비어 있을 때 (T21, 디자인 `DashboardScreenB3.dc.html` 10-08d :862 `dEndBorder`). 오류가 `Active` · 포커스보다 우선한다) |
| `QComboBox` | `CC_ComboBox` · `CE_ComboBoxLabel` · `CT_ComboBox` · `CE_MenuItem` · `CT_MenuItem` | **입력칸**: 높이 `SAGE_EDIT_HEIGHT`, 면 `SAGE_COLOR_APP_BACKGROUND`, 테두리 `SAGE_EDIT_BORDER_WIDTH` `SAGE_COLOR_BORDER` — 목록이 열리면(`State_On`) `SAGE_COLOR_PRIMARY`. 글자 `SAGE_COLOR_TEXT` · 왼쪽 정렬 · 테두리 + `SAGE_COMBO_FIELD_PAD_X` 뒤에서 시작. 화살표 칸 `SAGE_COMBO_ARROW_BOX_WIDTH` × `SAGE_COMBO_ARROW_BOX_HEIGHT`를 오른쪽 테두리 + `SAGE_COMBO_FIELD_PAD_X` 안쪽 · 세로 가운데에 (`SageComboArrowPainter`, 기간 입력칸과 같은 그림). 앱 전체 콤보 (T21, 디자인 `DashboardScreenB3.dc.html` 10-08d :117 · :121, 사용자 결정 2026-10-08). **목록**: 콤보 바로 아래 · 콤보와 같은 폭(`SH_ComboBox_Popup` 끔), 테두리 `SAGE_COLOR_BUTTON_BORDER`, 항목 `SAGE_COMBO_ITEM_HEIGHT` · 한 번에 최대 `SAGE_COMBO_MAX_VISIBLE_ITEMS`, 글자 목록 역할(13px) · 가운데, 선택 항목 면 `SAGE_COLOR_PRIMARY` · 글자 `SAGE_COLOR_PANEL`, 막힌 항목 글자 `SAGE_COLOR_TEXT_PLACEHOLDER` (`SageComboItemDelegate` → `CE_MenuItem`, T21 디자인 :122 · :124, 사용자 결정 2026-10-08). 스크롤 위치는 Qt 기본 — 열 때 선택 항목이 보이도록(「현재」가 맨 아래 줄), 넘치면 Fusion 스크롤바. 스크롤바 모양도 Qt 기본(폭 · 색 포함) — 답 받음 (2026-10-08f, v3 :52 · 4a 설명 :29 — 4a 그림의 막대는 위치 표시용 근사) (Claude Design 규격 19, 디자인 10-08e v3 :52 · 규격표 3 :533, `sageremy-plan` T21 *결정 기록*) | — |
| `QTabBar` | `CT_TabBarTab` · `CE_TabBarTabShape` · `CE_TabBarTabLabel` · `PE_FrameTabBarBase` | 탭 면은 칠하지 않는다(줄 면이 보인다). 선택 탭: *본문 강조* · `SAGE_COLOR_TEXT` · 아래 인디케이터 `SAGE_TAB_INDICATOR_HEIGHT` `SAGE_COLOR_PRIMARY`. 비선택: 본문 · `SAGE_COLOR_SECONDARY_TEXT`, **마우스를 올리면 `SAGE_COLOR_TEXT`** (SageSDI에는 없다 — 사용자 결정 2026-09-29). 키보드 포커스 표시는 없다. 글자는 인디케이터를 뺀 높이에서 가운데 (`SageTabCtrl.cpp`). 탭 폭 · 줄은 `screens.md` *탭*. 기본 선(`PE_FrameTabBarBase`)은 그리지 않는다 — 줄 아래선이 대신한다 | — |
| `QHeaderView` | `CE_Header` · `CE_HeaderSection` · `CE_HeaderEmptyArea` · `CE_HeaderLabel` · `CT_HeaderSection` | 높이 `SAGE_LIST_HEADER_HEIGHT`, 면 `SAGE_COLOR_LIST_HEADER`, 글자 `SAGE_COLOR_TEXT_MUTED` · 목록 폰트 SemiBold(`ListStrong`) · 말줄임, 세로 구분선 없음. **아래선 `SAGE_BORDER_THICKNESS` `SAGE_COLOR_LIST_HEADER_BORDER`** — 헤더 높이 안의 마지막 줄에 그린다 (앱 전체 표, T21 디자인 `DashboardScreenB3.dc.html` :299 `border-bottom:1px solid #E4DFD7`, 사용자 결정 2026-10-08). 정렬은 model `headerData`의 `Qt::TextAlignmentRole` — 표 model은 모두 셀과 같은 열 정렬을 돌려준다 (몰별 상세 표 `SageMallSalesTableModel`, 주지 않으면 `QHeaderView` 기본 가운데), 세로는 아래선을 뺀 높이에서 가운데. 왼쪽 정렬이면 왼쪽 여백 `SAGE_LIST_CELL_LEFT_PAD`, 오른쪽 정렬이면 오른쪽 여백 `SAGE_LIST_CELL_RIGHT_PAD`, 가운데는 여백 없음 — 섹션 전체 칸 기준이라 `CE_Header`를 직접 그린다 (T21, 디자인 `DashboardScreenB3.dc.html` :299-307, 사용자 결정 2026-10-08). **hover · 눌림 · 포커스 없음** — 헤더는 누를 수 없다 (SageSDI와 같다, T15 사용자 결정 2026-10-01) | — |
| `QProgressBar` (상태 카드) | `CE_ProgressBarGroove` · `CE_ProgressBarContents` | 높이 `SAGE_STATUS_CARD_PROGRESS_HEIGHT`, 트랙 `SAGE_COLOR_LIST_GRID`, 채움 `SAGE_COLOR_PRIMARY` | — |
| `QStatusBar` | `PE_PanelStatusBar` · `PE_FrameStatusBarItem` | 면 `SAGE_COLOR_APP_BACKGROUND` · 위 1px `SAGE_COLOR_BORDER`, 항목 테두리 없음 (`screens.md` *상태 표시줄*, T16) | — |
| `QFrame` (패널 경계 `Box`) | `CE_ShapedFrame` | 1px `SAGE_COLOR_BORDER` | — |
| `QFrame` (구분선 `HLine` · `VLine`) | `CE_ShapedFrame` | 1px `SAGE_BORDER_THICKNESS`, 색 팔레트 `Mid` | — |

표 행 · 사이드바 항목은 스타일이 아니라 delegate가 그린다 (`widgets.md`).

### 버튼 변형 (`SageButtonVariant`)

SageSDI `SageButton.cpp:68-93`의 그리기를 옮긴다. 글자는 모두 Regular다. **hover · 포커스 표시는 그리지 않는다** — SageSDI와 같다 (T09 세 OS 스크린샷을 보고 사용자 결정, 2026-09-28).

| 값 | 면 (보통 / 눌림 / 비활성) | 테두리 (보통 / 비활성) | 글자 (보통 / 비활성) | 용도 |
|---|---|---|---|---|
| `Secondary` (기본) | `SAGE_COLOR_PANEL` / `SAGE_COLOR_APP_BACKGROUND` / `SAGE_COLOR_APP_BACKGROUND` | `SAGE_COLOR_BUTTON_BORDER` / `SAGE_COLOR_BORDER` | `SAGE_COLOR_TEXT` / `SAGE_COLOR_TEXT_PLACEHOLDER` (T21 디자인 `DashboardScreenB3.dc.html` 10-08f :152 · v3 규격 10 :271 글자와 아이콘 #B4ABA0, 사용자 결정 2026-10-08 — 앱 전체) | 파일 · 폴더 선택, 취소, 폴더 열기, 새로고침 |
| `Primary` | `SAGE_COLOR_PRIMARY` / `SAGE_COLOR_PRIMARY_PRESS` / `SAGE_COLOR_BORDER` | 없음 | `SAGE_COLOR_BUTTON_TEXT` / `SAGE_COLOR_BUTTON_TEXT` (T21 디자인 `DashboardScreenB3.dc.html` 10-08d :106 면 #DCD6CD · 글자 #FFFFFF, 사용자 결정 2026-10-08 — 앱 전체) | 실행 · 저장 · 확인 · 메시지 상자 「확인」 — **화면당 1개** |
| `Ghost` | 놓인 면 `SAGE_COLOR_PANEL` / `SAGE_COLOR_LIST_HEADER` / 놓인 면 | 없음 | `SAGE_COLOR_TEXT_MUTED` / `SAGE_COLOR_BORDER` — 위젯 없이 그리는 표 안 버튼은 보통 글자가 옵션 팔레트 `ButtonText`(아래) | 초기화 · 선택 해제, 캡션 닫기(`QToolButton`), 표 안 「폴더 열기」 · 「자세히」(위젯 없음) |
| `Link` (T23) | 놓인 면 / 놓인 면 / 놓인 면 | 없음 | `SAGE_COLOR_PRIMARY` 밑줄 / `SAGE_COLOR_TEXT_PLACEHOLDER` — 글꼴은 위젯 글꼴이 아니라 스타일이 캡션 12 + 밑줄로 그린다(변형을 바꿔도 위젯 글꼴은 그대로라 `setVariant`로 바꿀 수 있다) | 상태 표시줄 「오류 자세히」 — 크기 = 글자 폭 + `SAGE_LINK_BUTTON_PAD_X` × 2, 높이 `SAGE_LINK_BUTTON_HEIGHT` (`SageStyle::linkButtonSize`). 디자인 마크업 `<button>` 높이 22 · 좌우 4 · 12 #9A6B3F 밑줄(T23 Claude Design 8차 규격 26). 키보드 포커스 · 누름(스페이스)은 `QPushButton` 기본, 포커스 표시는 그리지 않는다(버튼 공통) |

- 버튼 아이콘(`SageIconEngine`의 초기화 · 닫기)의 선 색은 `SageIconEngine::strokeColor` 한 곳이 정한다 — 보통 `SAGE_COLOR_TEXT_MUTED`, 비활성 `SAGE_COLOR_TEXT_PLACEHOLDER` (T21, Secondary 비활성 아이콘 #B4ABA0과 같게, 사용자 결정 2026-10-08). 아이콘은 변형을 모르므로 `Ghost` 비활성 아이콘도 이 색이다 — `Ghost` 비활성 글자(`SAGE_COLOR_BORDER`)와 다르다
- **`Secondary` 버튼의 폭** = 테두리 `SAGE_BORDER_THICKNESS` + 여백 `SAGE_BUTTON_PAD_X` + (아이콘이 있으면 아이콘 `SAGE_ICON_SIZE` + 사이 `SAGE_ICON_TEXT_GAP`) + 글자 폭(`QFontMetrics::horizontalAdvance`) + 여백 + 테두리 (`SageStyle::sizeFromContents` `CT_PushButton`, 아이콘 유무 공통 식). 근거: 아이콘 있음 T21 디자인 10-08f :146 · :152 `box-sizing:border-box;padding:0 12px;border:1px;gap:6px`, 아이콘 없음 :48 로그아웃 `box-sizing:border-box;padding:0 12px;border:1px` (사용자 결정 2026-10-08 — 앱 전체). Fusion의 글자 버튼 최소 80은 쓰지 않는다. 최소 폭은 쓰는 곳이 `setMinimumWidth`로 준다 — 새로고침 · 다이얼로그 · 팝업 버튼 `SAGE_LOGIN_DLG_BTN_WIDTH` 96, 상태 카드 「폴더 열기」 `SAGE_STATUS_CARD_ACTION_WIDTH` 80. `SageButton`이 아닌 `QPushButton`도 `Secondary` 식을 받는다. `Primary` · `Ghost`의 폭은 Fusion 계산 그대로다 (디자인의 `Primary` :106 · :137은 여백 없이 `min-width:96px`, `Ghost` 「폴더 열기」 :359는 `padding:0 8px;min-width:80px` — 같은 식이 아니다)
- SageSDI의 `Danger`는 메시지 상자 확인형(예 · 아니오)에서만 쓰였고, 확인형은 호출 0곳이라 옮기지 않는다 (2026-09-28). 확인형의 포커스 링(`SAGE_FOCUS_RING_WIDTH` · `SAGE_COLOR_FOCUS_RING_*`)도 같은 이유로 옮기지 않는다
- `QPushButton` `Ghost`의 면은 **놓인 면(팔레트 `Window`)**을 칠한다 — SageSDI는 `SetSurfaceColor` 값이고, 부르지 않은 「선택 해제」는 흰 사각형이었다. 배경과 같게 하기로 정했다 (T15 사용자 결정 2026-10-01). 아이콘이 있으면 아이콘(`SAGE_ICON_SIZE`) · 6(`SAGE_ICON_TEXT_GAP`) · 글자를 가운데에 묶는다
- `SageButton`이 아닌 버튼은 `QStyleOptionButton::Flat`이면 `Ghost`로 그린다 — 위젯 없이(`widget == nullptr`) 그리는 delegate 안 버튼(`SageMallSalesTableDelegate`의 「폴더 열기」, T21)이 이 경로다. 위젯이 없으면 놓인 면은 **옵션 팔레트 `Window`**이므로 그리는 쪽이 행 배경을 넣는다. 보통 글자색도 **옵션 팔레트 `ButtonText`**를 쓰고 그리는 쪽이 넣는다 — 몰별 상세 표 「폴더 열기」 · 「자세히」는 `SAGE_COLOR_PRIMARY`(#9A6B3F, 디자인 `DashboardScreenB3.dc.html` 표 행 마크업 `color:#9A6B3F`, 사용자 결정 2026-11-18). 위젯이 있는 `SageButton` `Ghost`(지금 쓰는 곳은 쓰지 않는 `SageSelectionBar` 「선택 해제」뿐)는 그대로 `SAGE_COLOR_TEXT_MUTED`라 함께 바뀌지 않는다. 캡션 닫기 `QToolButton`은 이 경로가 아니라 `PE_PanelButtonTool` + 아이콘 색이다
- (`QToolButton` 캡션 닫기) `Ghost`의 "놓인 면"은 SageSDI `SetSurfaceColor` 값이다. 부르지 않으면 `SAGE_COLOR_PANEL`이라 캡션(`SAGE_COLOR_LIST_HEADER`) 위 닫기 버튼은 흰 사각형이 된다 (`SageDialogCaptionBar.cpp` — `SetSurfaceColor` 호출 없음)

## 폰트 적용

- 앱 기본 폰트(본문 14px Regular)는 `main.cpp`에서 `QApplication::setFont`로 한 번 적용한다
- 역할 폰트(제목 · 섹션 · 캡션 · 요약 수치 · 로고)는 **`SageStyle::polish(QWidget*)`가 위젯의 변형을 보고 적용한다.** 화면 · 위젯 코드에서 `setFont`를 부르지 않는다 (`style.md`)
- delegate와 커스텀 위젯의 `paintEvent`는 `ui/style/`의 공용 함수로 역할 폰트를 얻는다 — 역할 → 폰트 대응을 한 곳에 둔다
- **폰트 · 팔레트를 바꾸는 변형(`SageLabel` · `SageSurface`)은 생성자에서 받고 바꾸지 않는다** (`Q_PROPERTY` `CONSTANT`) — polish가 처음 한 번만 돌아도 맞다 (T11 결정). 색만 바꾸는 `SageButton`은 `setVariant` + `update()`

## 미정 — 처음 쓰는 주제에서 사용자가 화면을 보고 정한다

SageSDI에 규격이 없다. 추측으로 채우지 않는다 (SKILL.md *값 출처 원칙*). T08은 사용자 확인 없이 진행해 이 항목을 정하지 않았다 — 그 위젯을 처음 만드는 주제에서 macOS 스크린샷(CI) + Windows 로컬 화면을 사용자에게 보여 주고 정한다 (버튼 · 캡션 T09, 입력칸 T10, 탭 · 콤보 T13, 헤더 · 체크 상자 · 스크롤바 T15 — 이때는 세 OS 스크린샷). CI는 macOS만 돈다 (사용자 결정 2026-11-10).

| 항목 | 상태 |
|---|---|
| hover · focus — 콤보 (입력칸 T10 · 탭 T13 · 표 헤더 · 표 행 T15에서 결정 — 위 표 · `screens.md`) | SageSDI는 hover가 없고, 포커스 표시는 확인형 메시지 상자(옮기지 않음)에만 있다. 버튼(`QPushButton` · `QToolButton`)은 **둘 다 그리지 않는다**로 정했다 (*버튼 변형*, 사용자 결정 2026-09-28) |
| disabled — 콤보 · 탭 · 헤더 | 그 위젯의 주제에서 SageSDI 코드를 먼저 본다. 입력칸은 코드에 있었다 (위 표) |
| 버튼 · 입력칸 · 카드 반경 | 규격 없음. **주의**: SageSDI `RoundRect`는 타원 폭 · 높이를 받는다 — SageBadge는 반지름 상수를 그대로, 다른 곳은 `RADIUS * 2`를 넘긴다. Qt `drawRoundedRect`는 반지름을 받으므로 상수를 그대로 쓰면 배지 모서리가 두 배로 둥글어진다 |
| 표 행 상태 색 (성공 · 실패 행 면 · 배지) | 실패 행 `#FDF6F4`만 문서에 있다. 코드(`SetRowStyle`)에서 확인 |
| 검색 박스 면 · 필 바 선택 상태 | 규격 없음 (T15 · T16) |
| 스크롤바 | 사이드바는 숨김(T11 완료). 표는 **Fusion 기본** (T15 세 OS 스크린샷을 보고 사용자 결정 2026-10-01) |
| 체크 상자 (표 · 선택 바 · 펼친 창) | 표는 SageSDI `SageUiStyle::DrawCheckBox`대로 (T15, `screens.md` *표*). 선택 바 「전체 선택」(SageSDI는 Windows 기본 체크 상자)도 같은 그림 — `PE_IndicatorCheckBox` 14, 글자와 사이 6 (T15 사용자 결정 2026-10-01). hover · 포커스 표시 없음. **계산 기준 펼친 창**(T23)은 `SageCheckBox` `Popup` — 같은 그림을 상자 `SAGE_POPUP_CHECK_BOX_SIZE` 16 · 사이 `SAGE_POPUP_CHECK_TEXT_GAP` 8로 (`SageStyle::checkBoxSize` · `pixelMetric`, 사용자 결정 2026-11-11 A). **막힌(비활성) 상자**는 해제 상자 그대로(테두리 `SAGE_COLOR_BUTTON_BORDER` · 면 `SAGE_COLOR_PANEL`)이고 글자만 `SAGE_COLOR_TEXT_PLACEHOLDER` — `SageCheckBox`의 `Disabled` `WindowText` · `Text`를 `SageStyle::polish`가 넣는다 (사용자 결정 2026-11-11 A) |

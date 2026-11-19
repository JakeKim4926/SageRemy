# 디자인 값 목록

`sageremy-ui`의 상세 규격이다. `ui/style/SageDesignDefine.h`에 둘 값의 **전체 목록**이다. 파일에는 **쓰는 주제에서** 해당 값을 옮긴다 (T08은 팔레트 · 폰트 값부터 — 쓰이지 않는 상수를 미리 넣지 않는다). 스타일 · 위젯 · delegate를 그릴 때 값은 여기서 찾는다.

- 출처: SageSDI `SageSDI/SageDefine.h` — 값 · 줄 번호는 원문 그대로 (2026-09-27, 커밋 `2a6c179`). 분류 근거는 `docs/decisions/sageremy-ui/constants-classification.md`
- 관리 방식: T07에서 처음 한 번만 스크립트로 만들었고, 그 뒤 추가 · 변경(T08 ~ T23)은 이 표에 **직접** 적는다. 생성 스크립트는 저장소에 두지 않는다 — 다시 만들면 직접 적은 값이 사라진다(2026-11-17 확인: 생성 결과 216행, 이 표 345행). 새 값을 넣을 때는 이 표와 `SageDesignDefine.h`를 함께 고친다 (사용자 결정 2026-11-17)
- 이름은 SageSDI 이름을 그대로 쓴다 — 원본과 대조하기 쉽게. 단위는 **96 DPI 기준 논리 픽셀**이다 (SKILL.md *레이아웃 정책*)
- "쓰는 곳"은 SageSDI에서 그 이름을 쓰는 파일 수다. 이 목록에 없는 SageSDI 디자인 상수는 옮기지 않는다 (호출 0곳 · Win32 전용 — 분류표 참고)
- "쓰는 방식" 열: **고정**(그 값 그대로) · **최소값**(글자 폭 — 레이아웃 · `QFontMetrics`가 더 넓힐 수 있다) · 표 열 최소 폭(`QHeaderView`) · 최대값 · 옮기지 않음(값이 효과 없음). 기준은 SKILL.md *레이아웃 정책*

## 색 (41개)

| 이름 | 값 (원문) | hex | 줄 | 쓰는 곳 | 비고 |
|---|---|---|---|---|---|
| `SAGE_COLOR_APP_BACKGROUND` | `RGB(248, 246, 241)` | `#F8F6F1` | 248 | 12 files |  |
| `SAGE_COLOR_PANEL` | `RGB(255, 255, 255)` | `#FFFFFF` | 249 | 23 files | SAGE_COLOR_BUTTON_TEXT · SAGE_COLOR_SIDEBAR_SELECTED_TEXT와 같은 값 RGB(255, 255, 255) |
| `SAGE_COLOR_SIDEBAR` | `RGB(36, 31, 26)` | `#241F1A` | 250 | 4 files |  |
| `SAGE_COLOR_SIDEBAR_TEXT` | `RGB(205, 196, 185)` | `#CDC4B9` | 251 | 3 — SageSidebarTree.cpp, SageUiResources.cpp, SageSidebarPanel.cpp |  |
| `SAGE_COLOR_SIDEBAR_SELECTED` | `RGB(58, 49, 41)` | `#3A3129` | 252 | 1 — SageSidebarTree.cpp |  |
| `SAGE_COLOR_SIDEBAR_CATEGORY` | `RGB(130, 120, 108)` | `#82786C` | 253 | 2 — SageSidebarTree.cpp, SageUiResources.cpp |  |
| `SAGE_COLOR_SIDEBAR_DIVIDER` | `RGB(51, 44, 37)` | `#332C25` | 254 | 2 — SageSidebarPanel.cpp, SageSDIView.cpp |  |
| `SAGE_COLOR_BORDER` | `RGB(220, 214, 205)` | `#DCD6CD` | 255 | 15 files |  |
| `SAGE_COLOR_TEXT` | `RGB(47, 42, 36)` | `#2F2A24` | 256 | 23 files |  |
| `SAGE_COLOR_SECONDARY_TEXT` | `RGB(122, 112, 100)` | `#7A7064` | 257 | 11 files |  |
| `SAGE_COLOR_TEXT_MUTED` | `RGB(110, 101, 91)` | `#6E655B` | 258 | 7 files |  |
| `SAGE_COLOR_PRIMARY` | `RGB(154, 107, 63)` | `#9A6B3F` | 259 | 17 files |  |
| `SAGE_COLOR_PRIMARY_PRESS` | `RGB(118, 80, 42)` | `#76502A` | 260 | 2 — SageButton.cpp, SageListBox.cpp |  |
| `SAGE_COLOR_BUTTON_TEXT` | `RGB(255, 255, 255)` | `#FFFFFF` | 261 | 1 — SageButton.cpp | SAGE_COLOR_PANEL · SAGE_COLOR_SIDEBAR_SELECTED_TEXT와 같은 값 RGB(255, 255, 255) |
| `SAGE_COLOR_BUTTON_BORDER` | `RGB(201, 191, 177)` | `#C9BFB1` | 262 | 4 files |  |
| `SAGE_COLOR_FOCUS_RING_PRIMARY` | `RGB(240, 228, 213)` | `#F0E4D5` | 263 | 1 — SageButton.cpp |  |
| `SAGE_COLOR_FOCUS_RING_NEUTRAL` | `RGB(239, 235, 227)` | `#EFEBE3` | 264 | 1 — SageButton.cpp |  |
| `SAGE_COLOR_DANGER_BORDER` | `RGB(224, 189, 182)` | `#E0BDB6` | 266 | 2 — SageButton.cpp, SageStatusCard.cpp |  |
| `SAGE_COLOR_SUCCESS` | `RGB(95, 127, 95)` | `#5F7F5F` | 267 | 2 — SageStatusCard.cpp, SageUiResources.cpp |  |
| `SAGE_COLOR_WARNING` | `RGB(184, 135, 70)` | `#B88746` | 268 | 4 files |  |
| `SAGE_COLOR_ERROR` | `RGB(184, 92, 74)` | `#B85C4A` | 269 | 6 files |  |
| `SAGE_COLOR_LIST_ROW_ALT` | `RGB(250, 248, 244)` | `#FAF8F4` | 270 | 2 — SageListBox.cpp, SageListCtrl.cpp |  |
| `SAGE_COLOR_LIST_HEADER` | `RGB(242, 238, 231)` | `#F2EEE7` | 271 | 11 files |  |
| `SAGE_COLOR_LIST_GRID` | `RGB(237, 232, 224)` | `#EDE8E0` | 272 | 4 files |  |
| `SAGE_COLOR_LIST_ROW_SELECTED` | `RGB(241, 227, 205)` | `#F1E3CD` | 273 | 2 — SageListBox.cpp, SageListCtrl.cpp |  |
| `SAGE_COLOR_TEXT_PLACEHOLDER` | `RGB(180, 171, 160)` | `#B4ABA0` | 274 | 5 files |  |
| `SAGE_COLOR_INLINE_ERROR_TEXT` | `RGB(156, 68, 51)` | `#9C4433` | 275 | 3 — SageInlineError.cpp, SageStatusCard.cpp, SageWorkflowHistoryPanel.cpp |  |
| `SAGE_COLOR_INLINE_WARN_TEXT` | `RGB(138, 106, 50)` | `#8A6A32` | 276 | 1 — SageInlineError.cpp |  |
| `SAGE_COLOR_INLINE_WARN_BG` | `RGB(251, 245, 238)` | `#FBF5EE` | 277 | 2 — SageInlineError.cpp, SageResultTablePanel.cpp | SAGE_COLOR_STATUS_BG_WARNING과 같은 값 RGB(251, 245, 238) |
| `SAGE_COLOR_INLINE_WARN_BORDER` | `RGB(235, 220, 198)` | `#EBDCC6` | 278 | 2 — SageInlineError.cpp, SageResultTablePanel.cpp |  |
| `SAGE_COLOR_ACCENT_SURFACE` | `RGB(247, 242, 234)` | `#F7F2EA` | 279 | 2 — SageFilterPillBar.cpp, SageUiResources.cpp |  |
| `SAGE_COLOR_STATUS_BG_SUCCESS` | `RGB(234, 244, 234)` | `#EAF4EA` | 280 | 1 — SageUiResources.cpp |  |
| `SAGE_COLOR_STATUS_BG_WARNING` | `RGB(251, 245, 238)` | `#FBF5EE` | 281 | 1 — SageUiResources.cpp | SAGE_COLOR_INLINE_WARN_BG와 같은 값 RGB(251, 245, 238) |
| `SAGE_COLOR_STATUS_BG_ERROR` | `RGB(248, 235, 233)` | `#F8EBE9` | 282 | 2 — SageUiResources.cpp, SageWorkflowHistoryPanel.cpp |  |
| `SAGE_COLOR_STATUS_CARD_BG_SUCCESS` | `RGB(241, 245, 240)` | `#F1F5F0` | 283 | 1 — SageStatusCard.cpp |  |
| `SAGE_COLOR_STATUS_CARD_BORDER_SUCCESS` | `RGB(213, 224, 211)` | `#D5E0D3` | 284 | 1 — SageStatusCard.cpp |  |
| `SAGE_COLOR_STATUS_CARD_TEXT_SUCCESS` | `RGB(65, 96, 63)` | `#41603F` | 285 | 2 — SageStatusCard.cpp, SageWorkflowHistoryPanel.cpp |  |
| `SAGE_COLOR_STATUS_CARD_BG_ERROR` | `RGB(253, 246, 244)` | `#FDF6F4` | 286 | 2 — SageStatusCard.cpp, SageWorkflowHistoryPanel.cpp |  |
| `SAGE_COLOR_BADGE_BG_SUCCESS` | `RGB(238, 244, 238)` | `#EEF4EE` | 287 | 1 — SageWorkflowHistoryPanel.cpp |  |
| `SAGE_COLOR_SIDEBAR_SELECTED_TEXT` | `RGB(255, 255, 255)` | `#FFFFFF` | 288 | 1 — SageSidebarTree.cpp | SAGE_COLOR_PANEL · SAGE_COLOR_BUTTON_TEXT와 같은 값 RGB(255, 255, 255) |
| `SAGE_COLOR_LIST_HEADER_BORDER` | `RGB(228, 223, 215)` | `#E4DFD7` | 289 | 3 — SageBadge.cpp, SageSearchBox.cpp, SageHeaderPanel.cpp |  |

## 폰트 (10개)

크기는 SageSDI `CreatePointFont` 인자(0.1pt 단위)다. SageRemy는 **픽셀 크기**로 지정한다: px = 포인트 × 96 / 72, 반올림 (SKILL.md *폰트*). 서체 이름은 쓰지 않고 패밀리 + 굵기로 찾는다 (T02).

| 이름 | 값 (원문) | SageRemy | 줄 | 쓰는 곳 | 비고 |
|---|---|---|---|---|---|
| `SAGE_TITLE_FONT_POINT_SIZE` | `143` | 14.3pt → **19px** | 150 | 1 — SageUiResources.cpp | 0.1pt 단위(14.3pt). font-probe ROLES title·logo에 같은 값 (측정 도구 전용) |
| `SAGE_CONTROL_FONT_POINT_SIZE` | `105` | 10.5pt → **14px** | 151 | 1 — SageUiResources.cpp | 0.1pt 단위(10.5pt). SAGE_CONTENT_FONT_POINT_SIZE와 같은 값. font-probe ROLES에 같은 값 (측정 도구 전용) |
| `SAGE_CONTENT_FONT_POINT_SIZE` | `105` | 10.5pt → **14px** | 152 | 3 — SageLoginDlg.cpp, SagePasswordChangeDlg.cpp, SageUiResources.cpp | 0.1pt 단위(10.5pt). SAGE_CONTROL_FONT_POINT_SIZE와 같은 값. font-probe ROLES에 같은 값 (측정 도구 전용) |
| `SAGE_HEADER_FONT_POINT_SIZE` | `113` | 11.3pt → **15px** | 153 | 1 — SageUiResources.cpp | 0.1pt 단위(11.3pt). font-probe ROLES에 같은 값 (측정 도구 전용) |
| `SAGE_LIST_FONT_POINT_SIZE` | `98` | 9.8pt → **13px** | 154 | 1 — SageUiResources.cpp | 0.1pt 단위(9.8pt). font-probe ROLES에 같은 값 (측정 도구 전용) |
| `SAGE_CAPTION_FONT_POINT_SIZE` | `90` | 9.0pt → **12px** | 155 | 1 — SageUiResources.cpp | 0.1pt 단위(9.0pt). font-probe ROLES에 같은 값 (측정 도구 전용) |
| `SAGE_SUMMARY_FONT_POINT_SIZE` | `128` | 12.8pt → **17px** | 156 | 1 — SageUiResources.cpp | 0.1pt 단위(12.8pt). font-probe ROLES에 같은 값 (측정 도구 전용) |
| `SAGE_TITLE_FONT_FACE` | `L"Pretendard SemiBold"` | 패밀리 + 굵기 (SKILL.md *폰트*) | 245 | 1 — SageUiResources.cpp | GDI식 이름("패밀리 + 굵기"). Qt는 패밀리 "Pretendard" + QFont::DemiBold (T02). font-probe LEGACY_FACES에 같은 값 (측정 도구 전용) |
| `SAGE_CONTROL_FONT_FACE` | `L"Pretendard"` | 패밀리 + 굵기 (SKILL.md *폰트*) | 246 | 4 files | GDI 패밀리 이름. font-probe SAGE_FONT_PROBE_FAMILY_PRETENDARD("Pretendard") · LEGACY_FACES에 같은 값 (측정 도구 전용) |
| `SAGE_LOGO_FONT_FACE` | `L"Gmarket Sans TTF Bold"` | 패밀리 + 굵기 (SKILL.md *폰트*) | 247 | 1 — SageUiResources.cpp | GDI식 이름. Qt는 "Gmarket Sans TTF" + QFont::Bold (T02). font-probe LEGACY_FACES에 같은 값 (측정 도구 전용) |

## 공통 — 여백 · 컨트롤 · 아이콘 (31개)

| 이름 | 값 (원문) | 쓰는 방식 | 줄 | 쓰는 곳 | 비고 |
|---|---|---|---|---|---|
| `SAGE_MARGIN` | `16` | 고정 | 47 | 4 files |  |
| `SAGE_BUTTON_WIDTH` | `120` | **최소값** (글자 폭) | 48 | 1 — SageWorkflowInputPanel.cpp |  |
| `SAGE_BUTTON_HEIGHT` | `32` | 고정 | 49 | 8 files |  |
| `SAGE_EDIT_HEIGHT` | `32` | 고정 | 50 | 7 files | SAGE_BUTTON_HEIGHT와 같은 값 32 |
| `SAGE_ROW_GAP` | `10` | 고정 | 51 | 4 files |  |
| `SAGE_BORDER_THICKNESS` | `1` | 고정 | 77 | 18 files |  |
| `SAGE_ICON_SIZE` | `15` | 고정 | 99 | 1 — SageButton.cpp |  |
| `SAGE_ICON_ADD_SIZE` | `14` | 고정 | 100 | 1 — SageButton.cpp |  |
| `SAGE_ICON_STROKE` | `2` | 고정 | 101 | 3 — SageButton.cpp, SageMessageBody.cpp, SageUiStyle.cpp |  |
| `SAGE_ICON_ADD_SPAN` | `10` | 고정 | 102 | 1 — SageButton.cpp |  |
| `SAGE_ICON_TEXT_GAP` | `6` | 고정 | 103 | 3 — SageButton.cpp, SageOptionCheck.cpp, SageSelectionBar.cpp |  |
| `SAGE_ICON_SEARCH_RADIUS` | `5` | 고정 | 104 | 1 — SageUiStyle.cpp |  |
| `SAGE_ICON_SEARCH_HANDLE` | `4` | 고정 | 105 | 1 — SageUiStyle.cpp |  |
| `SAGE_ICON_RESET_RADIUS` | `6` | 고정 | 106 | 1 — SageButton.cpp |  |
| `SAGE_ICON_RESET_ARROW` | `3` | 고정 | 107 | 1 — SageButton.cpp |  |
| `SAGE_ICON_CLOSE_SPAN` | `10` | 고정 | 108 | 1 — SageButton.cpp |  |
| `SAGE_ICON_ARROW_HALF_WIDTH` | `4` | 고정 | 109 | 1 — SageButton.cpp |  |
| `SAGE_ICON_ARROW_HALF_HEIGHT` | `2` | 고정 | 110 | 1 — SageButton.cpp |  |
| `SAGE_EDIT_TEXT_TOP_PAD` | `9` | 고정 | 143 | 3 — SageLoginDlg.cpp, SagePasswordChangeDlg.cpp, SageWorkflowInputPanel.cpp | EM_SETRECT 서식 사각형 안쪽 여백 → Qt는 textMargins/스타일로 |
| `SAGE_EDIT_TEXT_LEFT_PAD` | `10` | 고정 | 144 | 2 — SageSearchBox.cpp, SageWorkflowInputPanel.cpp | EM_SETRECT 서식 사각형 안쪽 여백 → Qt는 textMargins/스타일로 |
| `SAGE_BUTTON_VERT_ADJUST` | `2` | 고정 — 결과 표 띠 안의 버튼 배치 오프셋 (T15, `SageResultTablePanel.cpp` — T21 PR7에서 결과 표와 함께 `SageDesignDefine.h`에서 삭제) | 148 | 1 — SageResultTablePanel.cpp | GDI 배치 보정값 — Qt에서 필요 여부 측정 후 판단 |
| `SAGE_BUTTON_TEXT_TOP_OFFSET` | `0` | 옮기지 않음 — 값 0 (글자 위치 보정 없음, T09) | 149 | 1 — SageButton.cpp | GDI 텍스트 위치 보정값(0) — Qt에서 필요 여부 측정 후 판단 |
| `SAGE_ACTION_GAP` | `8` | 고정 | 160 | 2 — SageResultTablePanel.cpp, SageWorkflowInputPanel.cpp |  |
| `SAGE_CONTENT_PAD_X` | `24` | 고정 | 174 | 2 — SageHeaderPanel.cpp, SageWorkspacePanel.cpp |  |
| `SAGE_CONTENT_PAD_Y` | `20` | 고정 | 175 | 1 — SageWorkspacePanel.cpp |  |
| `SAGE_FORM_LABEL_WIDTH` | `64` | **최소값** (글자 폭) | 181 | 1 — SageWorkflowInputPanel.cpp | SAGE_LOGIN_DLG_LABEL_WIDTH와 같은 값 64 |
| `SAGE_EDIT_BORDER_WIDTH` | `1` | 고정 | 206 | 3 — SageSearchBox.cpp, SageWorkflowInputPanel.cpp, SageWorkspacePanel.cpp | SAGE_BORDER_THICKNESS와 같은 값 1 |
| `SAGE_OPTION_CHECK_PADDING` | `8` | 고정 | 239 | 1 — SageOptionCheck.cpp |  |
| `SAGE_INPUT_RESET_WIDTH` | `72` | **최소값** (글자 폭) | 240 | 1 — SageWorkflowInputPanel.cpp |  |
| `SAGE_FOCUS_RING_WIDTH` | `2` | 고정 | 265 | 2 — SageMessageBoxDlg.cpp, SageButton.cpp |  |
| `SAGE_CO_COMPANY_EDIT_MIN_WIDTH` | `80` | **최소값** (글자 폭) | 508 | 1 — SageWorkflowInputPanel.cpp | 이름의 CO_COMPANY는 "법인 순서 데이터 관리" 잔재(주석 줄 506). 실제 용도는 입력 폼 편집칸 최소 폭 |

## 다이얼로그 · 메시지 상자 · 로그인 (22개)

| 이름 | 값 (원문) | 쓰는 방식 | 줄 | 쓰는 곳 | 비고 |
|---|---|---|---|---|---|
| `SAGE_DLG_CAPTION_HEIGHT` | `40` | 고정 | 112 | 2 — SageFramelessDialog.cpp, SageDialogCaptionBar.cpp |  |
| `SAGE_DLG_CAPTION_PAD` | `16` | 고정 | 113 | 1 — SageDialogCaptionBar.cpp |  |
| `SAGE_DLG_CAPTION_BTN_SIZE` | `28` | 고정 | 114 | 1 — SageDialogCaptionBar.cpp |  |
| `SAGE_DLG_CAPTION_BTN_PAD` | `8` | 고정 | 115 | 1 — SageDialogCaptionBar.cpp |  |
| `SAGE_MSGBOX_WIDTH` | `360` | **최소값** (글자 폭) | 119 | 1 — SageMessageBoxDlg.cpp |  |
| `SAGE_MSGBOX_MAX_TEXT_HEIGHT` | `200` | 최대값 | 122 | 1 — SageMessageBody.cpp |  |
| `SAGE_MSGBOX_ICON_SIZE` | `22` | 고정 | 123 | 1 — SageMessageBody.cpp |  |
| `SAGE_MSGBOX_ICON_RADIUS` | `10` | 고정 | 124 | 1 — SageMessageBody.cpp |  |
| `SAGE_MSGBOX_ICON_TEXT_GAP` | `12` | 고정 | 125 | 1 — SageMessageBody.cpp |  |
| `SAGE_MSGBOX_ICON_DOT_SIZE` | `2` | 고정 | 126 | 1 — SageMessageBody.cpp |  |
| `SAGE_MSGBOX_ALERT_STEM_TOP` | `6` | 고정 | 127 | 1 — SageMessageBody.cpp |  |
| `SAGE_MSGBOX_ALERT_STEM_BOTTOM` | `13` | 고정 | 128 | 1 — SageMessageBody.cpp |  |
| `SAGE_MSGBOX_ALERT_DOT_TOP` | `15` | 고정 | 129 | 1 — SageMessageBody.cpp |  |
| `SAGE_MSGBOX_INFO_DOT_TOP` | `5` | 고정 | 130 | 1 — SageMessageBody.cpp |  |
| `SAGE_MSGBOX_INFO_STEM_TOP` | `9` | 고정 | 131 | 1 — SageMessageBody.cpp |  |
| `SAGE_MSGBOX_INFO_STEM_BOTTOM` | `16` | 고정 | 132 | 1 — SageMessageBody.cpp |  |
| `SAGE_LOGIN_BTN_WIDTH` | `68` | **최소값** (글자 폭) | 419 | 1 — SageHeaderPanel.cpp | T21 디자인 `DashboardScreenB3.dc.html` 10-08f :48 로그아웃 `min-width:68px`와 같은 값. 폭 = 최소값과 `Secondary` 폭 식(`style-scope.md` *버튼 변형*) 중 큰 값. **삭제됨 (T21 PR6)** — 헤더 로그인 · 로그아웃 버튼을 빼면서 `SageDesignDefine.h`에서 지웠다 |
| `SAGE_LOGIN_DLG_WIDTH` | `320` | **최소값** (글자 폭) | 421 | 1 — SageLoginDlg.cpp |  |
| `SAGE_PASSWORD_DLG_WIDTH` | `360` | **최소값** (글자 폭) | 422 | 1 — SagePasswordChangeDlg.cpp |  |
| `SAGE_LOGIN_DLG_LABEL_WIDTH` | `64` | **최소값** (글자 폭) | 423 | 1 — SageLoginDlg.cpp | SAGE_FORM_LABEL_WIDTH와 같은 값 64 |
| `SAGE_PASSWORD_DLG_LABEL_WIDTH` | `96` | **최소값** (글자 폭) | 424 | 1 — SagePasswordChangeDlg.cpp |  |
| `SAGE_LOGIN_DLG_BTN_WIDTH` | `96` | **최소값** (글자 폭) | 425 | 3 — SageLoginDlg.cpp, SageMessageBoxDlg.cpp, SagePasswordChangeDlg.cpp | MessageBoxDlg도 씀 (이름은 LOGIN_DLG) |

## 사이드바 (5개)

| 이름 | 값 (원문) | 쓰는 방식 | 줄 | 쓰는 곳 | 비고 |
|---|---|---|---|---|---|
| `SAGE_SIDEBAR_WIDTH` | `220` | 고정 | 157 | 1 — SageSDIView.cpp |  |
| `SAGE_SIDEBAR_PAD_X` | `20` | 고정 | 167 | 2 — SageSidebarTree.cpp, SageSidebarPanel.cpp |  |
| `SAGE_SIDEBAR_CATEGORY_CHAR_EXTRA` | `1` | 고정 | 168 | 1 — SageSidebarTree.cpp | SetTextCharacterExtra 자간(px) → QFont::setLetterSpacing |
| `SAGE_SIDEBAR_TREE_TOP_PAD` | `16` | 고정 | 169 | 1 — SageSidebarPanel.cpp |  |
| `SAGE_SIDEBAR_ITEM_HEIGHT` | `34` | 고정 | 170 | 1 — SageSidebarPanel.cpp |  |

## 헤더 (8개)

| 이름 | 값 (원문) | 쓰는 방식 | 줄 | 쓰는 곳 | 비고 |
|---|---|---|---|---|---|
| `SAGE_BADGE_HEIGHT` | `20` | 고정 | 161 | 1 — SageBadge.cpp | SAGE_LIST_BADGE_HEIGHT와 같은 값 20 |
| `SAGE_BADGE_PAD_X` | `8` | 고정 | 162 | 2 — SageBadge.cpp, SageSummaryBar.cpp | SAGE_LIST_BADGE_PAD_X와 같은 값 8 |
| `SAGE_BADGE_RADIUS` | `4` | 고정 | 163 | 1 — SageSummaryBar.cpp | SAGE_LIST_BADGE_RADIUS와 같은 값 4. 사용처는 SummaryBar뿐 (SageBadge는 안 씀) |
| `SAGE_HEADER_GAP` | `12` | 고정 | 164 | 1 — SageHeaderPanel.cpp | **삭제됨 (T21 PR6)** — 헤더 인증 표시를 빼면서 `SageDesignDefine.h`에서 지웠다 |
| `SAGE_HEADER_TITLE_GAP` | `10` | 고정 | 165 | 1 — SageHeaderPanel.cpp |  |
| `SAGE_HEADER_CATEGORY_WIDTH` | `80` | **최소값** (글자 폭) | 166 | 1 — SageHeaderPanel.cpp |  |
| `SAGE_HEADER_HEIGHT` | `56` | 고정 | 173 | 2 — SageSidebarPanel.cpp, SageSDIView.cpp |  |
| `SAGE_USER_LABEL_WIDTH` | `150` | **최소값** (글자 폭) | 420 | 1 — SageHeaderPanel.cpp | **삭제됨 (T21 PR6)** — 헤더 인증 표시를 빼면서 `SageDesignDefine.h`에서 지웠다 |

## 탭 (2개)

| 이름 | 값 (원문) | 쓰는 방식 | 줄 | 쓰는 곳 | 비고 |
|---|---|---|---|---|---|
| `SAGE_TAB_HEIGHT` | `40` | 고정 | 158 | 2 — SageTabCtrl.cpp, SageWorkspacePanel.cpp |  |
| `SAGE_TAB_INDICATOR_HEIGHT` | `2` | 고정 | 159 | 1 — SageTabCtrl.cpp |  |

## 상태 카드 · 진행 · 카드 (29개)

| 이름 | 값 (원문) | 쓰는 방식 | 줄 | 쓰는 곳 | 비고 |
|---|---|---|---|---|---|
| `SAGE_PROGRESS_TEXT_WIDTH` | `54` | **최소값** (글자 폭) | 52 | 1 — SageStatusCard.cpp |  |
| `SAGE_CARD_HEADER_HEIGHT` | `38` | 고정 | 176 | 1 — SageWorkflowInputPanel.cpp |  |
| `SAGE_CARD_PADDING` | `16` | 고정 | 177 | 3 — SageSectionLabel.cpp, SageStatusCard.cpp, SageWorkflowInputPanel.cpp |  |
| `SAGE_CARD_ROW_GAP` | `12` | 고정 | 178 | 3 — SageStatusCard.cpp, SageWorkflowHistoryPanel.cpp, SageWorkflowInputPanel.cpp |  |
| `SAGE_CARD_GAP` | `16` | 고정 | 179 | 1 — SageWorkflowInputPanel.cpp |  |
| `SAGE_CARD_ACTION_BUTTON_HEIGHT` | `34` | 고정 | 180 | 1 — SageWorkflowInputPanel.cpp |  |
| `SAGE_STATUS_CARD_HEIGHT` | `70` | 고정 | 182 | 1 — SageWorkflowInputPanel.cpp |  |
| `SAGE_STATUS_CARD_DOT_SIZE` | `8` | 고정 | 183 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_DOT_GAP` | `8` | 고정 | 184 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_ICON_SIZE` | `18` | 고정 | 185 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_ICON_GAP` | `12` | 고정 | 186 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_ICON_RADIUS` | `7` | 고정 | 187 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_ICON_THICKNESS` | `2` | 고정 | 188 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_CHECK_START_X` | `-3` | 고정 | 189 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_CHECK_START_Y` | `0` | 고정 | 190 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_CHECK_MID_X` | `-1` | 고정 | 191 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_CHECK_MID_Y` | `3` | 고정 | 192 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_CHECK_END_X` | `3` | 고정 | 193 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_CHECK_END_Y` | `-2` | 고정 | 194 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_ALERT_STEM_TOP` | `-4` | 고정 | 195 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_ALERT_STEM_BOTTOM` | `1` | 고정 | 196 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_ALERT_DOT_TOP` | `3` | 고정 | 197 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_ALERT_DOT_SIZE` | `2` | 고정 | 198 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_PROGRESS_HEIGHT` | `6` | 고정 | 199 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_TITLE_LINE_HEIGHT` | `20` | 고정 | 200 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_DETAIL_LINE_HEIGHT` | `16` | 고정 | 201 | 1 — SageStatusCard.cpp |  |
| `SAGE_STATUS_CARD_ACTION_WIDTH` | `80` | **최소값** (글자 폭) | 202 | 1 — SageStatusCard.cpp | SAGE_STATUS_CARD_ACTION_AREA_WIDTH 계산에도 쓰임 |
| `SAGE_STATUS_CARD_ACTION_GAP` | `12` | 고정 | 203 | 0 | 외부 파일 사용 0곳이지만 SageDefine.h 안에서 SAGE_STATUS_CARD_ACTION_AREA_WIDTH 계산에 쓰임 → 함께 옮김 |
| `SAGE_STATUS_CARD_ACTION_AREA_WIDTH` | `SAGE_STATUS_CARD_ACTION_WIDTH + SAGE_STATUS_CARD_ACTION_GAP` | **최소값** (글자 폭) | 204 | 1 — SageStatusCard.cpp | = 80 + 12 = 92 (두 상수로 계산) |

## 인라인 메시지 (10개)

| 이름 | 값 (원문) | 쓰는 방식 | 줄 | 쓰는 곳 | 비고 |
|---|---|---|---|---|---|
| `SAGE_INLINE_MSG_HEIGHT` | `24` | 고정 | 78 | 2 — SageLoginDlg.cpp, SagePasswordChangeDlg.cpp |  |
| `SAGE_INLINE_MSG_ICON_SIZE` | `14` | 고정 | 79 | 1 — SageInlineError.cpp |  |
| `SAGE_INLINE_MSG_ICON_GAP` | `8` | 고정 | 80 | 1 — SageInlineError.cpp |  |
| `SAGE_INLINE_MSG_BOX_PAD_X` | `10` | 고정 | 81 | 1 — SageInlineError.cpp |  |
| `SAGE_INLINE_MSG_BOX_RADIUS` | `4` | 고정 | 82 | 1 — SageInlineError.cpp |  |
| `SAGE_INLINE_ICON_RADIUS` | `5` | 고정 | 83 | 1 — SageInlineError.cpp |  |
| `SAGE_INLINE_ICON_STEM_TOP` | `4` | 고정 | 84 | 1 — SageInlineError.cpp |  |
| `SAGE_INLINE_ICON_STEM_BOTTOM` | `8` | 고정 | 85 | 1 — SageInlineError.cpp |  |
| `SAGE_INLINE_ICON_DOT_TOP` | `10` | 고정 | 86 | 1 — SageInlineError.cpp |  |
| `SAGE_INLINE_ICON_DOT_SIZE` | `2` | 고정 | 87 | 1 — SageInlineError.cpp |  |

## 표 · 결과 · 요약 · 합계 · 선택 · 검색 · 필 바 (37개)

| 이름 | 값 (원문) | 쓰는 방식 | 줄 | 쓰는 곳 | 비고 |
|---|---|---|---|---|---|
| `SAGE_LIST_ROW_HEIGHT` | `34` | 고정 | 58 | 1 — SageListCtrl.cpp |  |
| `SAGE_LIST_HEADER_HEIGHT` | `36` | 고정 | 59 | 1 — SageHeaderCtrl.cpp |  |
| `SAGE_LIST_CHECK_BOX_SIZE` | `14` | 고정 | 62 | 2 — SageListCtrl.cpp, SageOptionCheck.cpp |  |
| `SAGE_LIST_CHECK_MARK_THICKNESS` | `2` | 고정 | 65 | 1 — SageUiStyle.cpp | 사용처 UiStyle (이름은 LIST) |
| `SAGE_LIST_CHECK_ACCENT_GAP` | `2` | 고정 | 66 | 1 — SageListCtrl.cpp |  |
| `SAGE_LIST_GRID_THICKNESS` | `1` | 고정 | 68 | 2 — SageListBox.cpp, SageListCtrl.cpp |  |
| `SAGE_LIST_CELL_RIGHT_PAD` | `6` | 고정 | 71 | 2 — SageListCtrl.cpp, SageTableTotalBar.cpp |  |
| `SAGE_LIST_CELL_LEFT_PAD` | `6` | 고정 | 72 | 1 — SageTableTotalBar.cpp |  |
| `SAGE_LIST_BADGE_HEIGHT` | `20` | 고정 | 74 | 1 — SageListCtrl.cpp | SAGE_BADGE_HEIGHT와 같은 값 20 |
| `SAGE_LIST_BADGE_PAD_X` | `8` | 고정 | 75 | 1 — SageListCtrl.cpp | SAGE_BADGE_PAD_X와 같은 값 8 |
| `SAGE_LIST_BADGE_RADIUS` | `4` | 고정 | 76 | 1 — SageListCtrl.cpp | SAGE_BADGE_RADIUS와 같은 값 4 |
| `SAGE_RESULT_MIN_HEIGHT` | `160` | 고정 | 140 | 3 — SageResultTablePanel.cpp, SageWorkflowInputPanel.cpp, SageWorkspacePanel.cpp |  |
| `SAGE_SEARCH_ICON_CELL_WIDTH` | `32` | 고정 | 145 | 2 — SageSearchBox.cpp, SageResultTablePanel.cpp |  |
| `SAGE_SEARCH_CRITERIA_CELL_WIDTH` | `92` | **최소값** (글자 폭) | 146 | 2 — SageSearchBox.cpp, SageResultTablePanel.cpp |  |
| `SAGE_SELECTION_ACCENT_WIDTH` | `3` | 고정 | 171 | 1 — SageSidebarTree.cpp | SAGE_LIST_SELECTION_ACCENT_WIDTH(4)와 값이 다름(3) |
| `SAGE_LIST_SELECTION_ACCENT_WIDTH` | `4` | 고정 | 172 | 2 — SageListBox.cpp, SageListCtrl.cpp | SAGE_SELECTION_ACCENT_WIDTH(3)와 값이 다름(4) |
| `SAGE_RESULT_HEADER_HEIGHT` | `26` | 고정 | 207 | 3 — SageResultTablePanel.cpp, SageWorkflowInputPanel.cpp, SageWorkspacePanel.cpp |  |
| `SAGE_PILL_HEIGHT` | `28` | 고정 | 217 | 2 — SageFilterPillBar.cpp, SageWorkflowHistoryPanel.cpp |  |
| `SAGE_PILL_PAD_X` | `12` | 고정 | 218 | 1 — SageFilterPillBar.cpp | 알약 폭 = 글자 폭 + 여백 12 × 2 + 테두리 `SAGE_BORDER_THICKNESS` × 2 (T21 디자인 `DashboardScreenB3.dc.html` 10-08d :55 · :58 `box-sizing:border-box;padding:0 12px;border:1px`, 사용자 결정 2026-10-08) |
| `SAGE_PILL_GAP` | `8` | 고정 | 219 | 1 — SageFilterPillBar.cpp |  |
| `SAGE_PILL_RADIUS` | `14` | 고정 | 220 | 1 — SageFilterPillBar.cpp |  |
| `SAGE_RESULT_FIELD_WIDTH` | `140` | 표 열 최소 폭 | 221 | 1 — SageWorkflowResultTable.cpp | WorkflowResultTable 열 폭 → DistributeColumnWidths(T03 미이관, T15에서 QHeaderView로 대체). 픽셀 폭 필요 여부 T15 확인 |
| `SAGE_RESULT_STATUS_WIDTH` | `110` | 표 열 최소 폭 | 222 | 1 — SageWorkflowResultTable.cpp | 위와 같음 (T15 확인) |
| `SAGE_RESULT_REASON_WIDTH` | `320` | 표 열 최소 폭 | 223 | 1 — SageWorkflowResultTable.cpp | 위와 같음 (T15 확인) |
| `SAGE_RESULT_MIN_VALUE_WIDTH` | `220` | 표 열 최소 폭 | 224 | 1 — SageWorkflowResultTable.cpp | 위와 같음 (T15 확인). stretch 열의 최소 폭 |
| `SAGE_RESULT_FILTER_WIDTH` | `150` | **최소값** (글자 폭) | 225 | 1 — SageResultTablePanel.cpp |  |
| `SAGE_RESULT_FILTER_BOX_PAD` | `4` | 고정 | 226 | 1 — SageResultTablePanel.cpp |  |
| `SAGE_RESULT_FILTER_TOP_LIFT` | `8` | 고정 | 227 | 1 — SageResultTablePanel.cpp |  |
| `SAGE_RESULT_RESET_WIDTH` | `84` | **최소값** (글자 폭) | 230 | 1 — SageResultTablePanel.cpp |  |
| `SAGE_SUMMARY_BAR_HEIGHT` | `32` | 고정 | 231 | 1 — SageResultTablePanel.cpp |  |
| `SAGE_SUMMARY_ITEM_GAP` | `16` | 고정 | 232 | 1 — SageSummaryBar.cpp |  |
| `SAGE_SUMMARY_TEXT_GAP` | `6` | 고정 | 233 | 1 — SageSummaryBar.cpp |  |
| `SAGE_SUMMARY_DIVIDER_HEIGHT` | `16` | 고정 | 234 | 1 — SageSummaryBar.cpp |  |
| `SAGE_TOTAL_BAR_HEIGHT` | `40` | 고정 | 235 | 1 — SageResultTablePanel.cpp |  |
| `SAGE_SELECTION_BAR_GAP` | `12` | 고정 | 236 | 1 — SageSelectionBar.cpp |  |
| `SAGE_SELECTION_CHECK_GLYPH_WIDTH` | `20` | 고정 | 237 | 1 — SageSelectionBar.cpp |  |
| `SAGE_SELECTION_CLEAR_PAD` | `12` | 고정 | 238 | 1 — SageSelectionBar.cpp |  |

## 빈 상태 (11개)

| 이름 | 값 (원문) | 쓰는 방식 | 줄 | 쓰는 곳 | 비고 |
|---|---|---|---|---|---|
| `SAGE_EMPTY_ICON_BOX_SIZE` | `44` | 고정 | 88 | 1 — SageEmptyState.cpp |  |
| `SAGE_EMPTY_ICON_BOX_RADIUS` | `8` | 고정 | 89 | 1 — SageEmptyState.cpp |  |
| `SAGE_EMPTY_ICON_SIZE` | `22` | 고정 | 90 | 1 — SageEmptyState.cpp |  |
| `SAGE_EMPTY_ICON_INSET_X` | `3` | 고정 | 91 | 1 — SageEmptyState.cpp |  |
| `SAGE_EMPTY_ICON_INSET_Y` | `4` | 고정 | 92 | 1 — SageEmptyState.cpp |  |
| `SAGE_EMPTY_ICON_HEADER_OFFSET` | `5` | 고정 | 93 | 1 — SageEmptyState.cpp |  |
| `SAGE_EMPTY_ICON_DIVIDER_OFFSET` | `6` | 고정 | 94 | 1 — SageEmptyState.cpp |  |
| `SAGE_EMPTY_BLOCK_GAP` | `12` | 고정 | 95 | 1 — SageEmptyState.cpp |  |
| `SAGE_EMPTY_TITLE_HEIGHT` | `22` | 고정 | 96 | 1 — SageEmptyState.cpp |  |
| `SAGE_EMPTY_DESC_MAX_WIDTH` | `420` | 최대값 | 97 | 1 — SageEmptyState.cpp |  |
| `SAGE_EMPTY_ACTION_WIDTH` | `110` | **최소값** (글자 폭) | 98 | 1 — SageEmptyState.cpp |  |

## 실행 기록 (5개)

| 이름 | 값 (원문) | 쓰는 방식 | 줄 | 쓰는 곳 | 비고 |
|---|---|---|---|---|---|
| `SAGE_HISTORY_TIME_WIDTH` | `124` | 표 열 최소 폭 | 208 | 1 — SageWorkflowHistoryPanel.cpp | DistributeColumnWidths용 열 폭 — T16에서 QHeaderView로 대체 시 필요 여부 확인 |
| `SAGE_HISTORY_RESULT_WIDTH` | `88` | 표 열 최소 폭 | 209 | 1 — SageWorkflowHistoryPanel.cpp | 위와 같음 (T16 확인) |
| `SAGE_HISTORY_INPUT_WIDTH` | `296` | 표 열 최소 폭 | 210 | 1 — SageWorkflowHistoryPanel.cpp | 위와 같음 (T16 확인) |
| `SAGE_HISTORY_OUTPUT_WIDTH` | `360` | 표 열 최소 폭 | 211 | 1 — SageWorkflowHistoryPanel.cpp | 위와 같음 (T16 확인) |
| `SAGE_HISTORY_REASON_WIDTH` | `208` | 표 열 최소 폭 | 212 | 1 — SageWorkflowHistoryPanel.cpp | 위와 같음 (T16 확인) |

합계: 색 41 · 폰트 10 · 여백 · 크기 160 = **211개** (분류표의 `SageDesignDefine.h` 행 212개에서 T21 PR4에서 삭제한 `SAGE_COMBO_FIELD_INSET` 1개를 뺀 수)

## SageRemy에서 정한 값

SageSDI 상수에 없어 사용자가 정했거나, SageSDI 코드의 리터럴에 이름을 붙인 값이다. 위 합계에 들지 않는다.

| 이름 | 값 | 쓰는 방식 | 정한 곳 |
|---|---|---|---|
| `SAGE_MAIN_WINDOW_WIDTH` | `1440` | 초기 크기 (화면 가용 영역보다 크면 그 안으로) | T21 — Claude Design 규격 1 (v3 :420, 규격표 3). T11의 1280에서 변경 |
| `SAGE_MAIN_WINDOW_HEIGHT` | `860` | 초기 크기 (화면 가용 영역보다 크면 그 안으로) | T21 — Claude Design 규격 1 (v3 :420, 규격표 3). T11의 800에서 변경 |
| `SAGE_MAIN_WINDOW_MIN_WIDTH` | `1229` | 최소 크기 | T21 — Claude Design 규격 1 (v3 :421, 규격표 3), 콘텐츠 폭 960 |
| `SAGE_MAIN_WINDOW_MIN_HEIGHT` | `709` | 최소 크기 | T21 — Claude Design 규격 1 (v3 :421, 규격표 3), 차트 카드 높이 160 |
| `SAGE_TAB_PAD_X` | `16` | 고정 | T13, 사용자 결정 2026-09-28 — 탭 좌우 여백 (SageSDI는 Windows 기본값) |
| `SAGE_DLG_EDIT_TEXT_PAD_X` | `4` | 고정 | T10 — SageSDI 다이얼로그 코드의 리터럴 (`SageLoginDlg.cpp:139`, `SagePasswordChangeDlg.cpp:162`)에 이름을 붙였다 |
| `SAGE_FONT_TENTHS_PER_POINT` · `SAGE_FONT_REFERENCE_DPI` · `SAGE_FONT_POINTS_PER_INCH` | `10.0` · `96.0` · `72.0` | 환산 | T08 — 0.1pt 단위 폰트 크기를 96 DPI 픽셀로 바꾸는 계수 (`SageFontCatalog.cpp`) |
| `SAGE_FONT_FAMILY_PRETENDARD` · `SAGE_FONT_FAMILY_GMARKET` | `"Pretendard"` · `"Gmarket Sans TTF"` | 패밀리 이름 | T08 — `*_FONT_FACE`의 GDI식 이름을 패밀리 + 굵기로 나눈 패밀리 부분 (T02) |
| `SAGE_LIST_CHECK_CELL_WIDTH` | `20` | 고정 | T15 — SageSDI `SAGE_LIST_CHECK_IMAGE_WIDTH`(CImageList 폭)를 체크 칸 폭으로 옮겼다. **삭제됨 (T21 PR7)** — 쓰던 결과 표 delegate와 함께 `SageDesignDefine.h`에서 지웠다 |
| `SAGE_ICON_ARROW_TIP` | `3` | 고정 | T15 — SageSDI 콤보 화살표 코드의 리터럴 `+3`에 이름을 붙였다 (`SageFilterComboBox.cpp`) |
| `SAGE_COLOR_LIST_ROW_HOVER` | `#F8F1E6` | 색 | T15, 사용자 결정 2026-10-01 — 마우스를 올린 행 (후보 A · B · C 중 B) |
| `SAGE_STATUS_BAR_HEIGHT` | `24` | 고정 | T16, 사용자 결정 2026-10-02 — 상태 표시줄 높이 |
| `SAGE_BUTTON_PAD_X` | `12` | 고정 | T21, 사용자 결정 2026-10-08 — `Secondary` 버튼의 테두리 안쪽 좌우 여백, 아이콘 유무 공통 (디자인 `DashboardScreenB3.dc.html` 10-08f :146 · :152 · :48 `padding:0 12px`). 폭 계산은 `style-scope.md` *버튼 변형* |
| `SAGE_COMBO_FIELD_PAD_X` | `10` | 고정 | T21, 사용자 결정 2026-10-08 — 콤보 입력칸 테두리 안쪽 좌우 여백 (디자인 `DashboardScreenB3.dc.html` 10-08d :117 · :121 `padding:0 10px`), 앱 전체 콤보 |
| `SAGE_COMBO_ARROW_BOX_WIDTH` · `SAGE_COMBO_ARROW_BOX_HEIGHT` | `9` · `6` | 고정 | T21 — 콤보 · 기간 입력칸 화살표 칸 (디자인 10-08d :66 · :117 `svg width="9" height="6"`) |
| `SAGE_TIME_POPUP_WIDTH` | `334` | **최소값** (내용이 넓으면 늘어남) | T21 — 「오늘」 시각 팝업. 내용 300(라벨 28 × 2 · 콤보 100 × 2 · 「~」 12 · 간격 8 × 4) + 여백 16 × 2 + 테두리 1 × 2 (Claude Design 규격 19, 디자인 10-08e v3 :59 · 규격표 3 :524 · 마크업 :112 `min-width:334px`, 320에서 변경) |
| `SAGE_HOUR_COMBO_WIDTH` | `100` | **최소값** (글자 폭) | T21 — 「오늘」 시각 콤보. 「현재 14:32」 + 화살표가 들어가는 폭, 시작 · 종료 두 콤보는 둘 중 넓은 폭으로 같게 (`SageHourRangePopup::syncComboWidths`, 디자인 10-08e 규격표 3 :531 · 마크업 :117 · :121, 92에서 변경) |

## T21 매출 대시보드 값

T21(매출 대시보드)에서 Claude Design 디자인을 옮긴 값이다. 위 합계에 들지 않는다. 화면 규격은 `screens.md` *대시보드*.

- 근거의 줄 번호(:NNN)는 디자인 사본 기준이다 — 따로 적지 않으면 2026-10-07 사본 `DashboardScreenB3.dc.html`, 「10-08」 ~ 「10-08f」는 그날 사본이다(`sageremy-plan` T21 주제 파일 *시작 전에* 3). 「규격표 2 · 3」은 `SageRemy Dashboard B v3.dc.html`의 규격표이고, 원문은 T21 주제 파일 *디자인 새 값* · *시리즈*에 있다
- 「PR2」 · 「4차」 · 「PR3」 · 「PR4」 · 「PR5」는 T21 주제 파일 *확인한 사실*의 「… 디자인에서 읽은 값」 항목, 「답 규격 17 · 18 · 19」는 *Claude Design 답*, 「사용자 결정」은 *결정 기록*이다
- 0 · 1 · 2 같은 기하 공통 상수(`SAGE_NO_MARGIN` · `SAGE_CENTER_DIVISOR` · `SAGE_RECT_EDGE_OFFSET` · `SAGE_LAYOUT_STRETCH` · `SAGE_LAYOUT_NO_STRETCH` · `SAGE_GRID_SINGLE_ROW_SPAN` · `SAGE_TABLE_STRIPE_PERIOD` · `SAGE_TABLE_STRIPED_REMAINDER` · `SAGE_NO_MINIMUM_SIZE`)도 `SageDesignDefine.h`에 있지만 디자인 값이 아니다 — 목록은 `coding-rules/references/values-and-platform.md` *숫자 리터럴*
- 몰 연결 확인 창 폭 `SAGE_MALL_CONNECT_DLG_WIDTH`(T22, 480)는 아래 *T23 CAFE24 주문 경로 구역 값*에 적었다 — 최소값이고, 창은 내용 크기로 고정한다 (T23 리뷰 결정 2026-11-17. T22 때는 Claude Design 답 대기라 이 목록에 넣지 않았다)
- `SAGE_TIME_POPUP_WIDTH` · `SAGE_HOUR_COMBO_WIDTH` · `SAGE_COMBO_FIELD_PAD_X` · `SAGE_COMBO_ARROW_BOX_WIDTH` · `SAGE_COMBO_ARROW_BOX_HEIGHT` · `SAGE_BUTTON_PAD_X` · `SAGE_MAIN_WINDOW_*`는 위 *SageRemy에서 정한 값*에 있다

### 색 (9개)

| 이름 | hex | 근거 |
|---|---|---|
| `SAGE_COLOR_SERIES_NAVER` | `#2F2A24` | 스마트스토어 시리즈 — 규격표 2, PR2 :365 `SERIES` |
| `SAGE_COLOR_SERIES_COUPANG` | `#9A6B3F` | 쿠팡 윙 시리즈 — 규격표 2, PR2 :366 |
| `SAGE_COLOR_SERIES_CAFE24` | `#7A7064` | CAFE24 시리즈 — 규격표 2, PR2 :367 |
| `SAGE_COLOR_SERIES_KURLY` | `#5F7F5F` | 마켓컬리 시리즈 — 규격표 2, PR2 :368 |
| `SAGE_COLOR_SERIES_REFRESHING` | `#C9BFB1` | 갱신 중 선 — PR2 :385 `STALE` |
| `SAGE_COLOR_SERIES_INACTIVE` | `#B4ABA0` | 정상 아닌 몰의 마커 — PR2 :385 `OFF`, 답 규격 18 3 |
| `SAGE_COLOR_COMPARE_BAR_REFRESHING` | `#DCD6CD` | 갱신 중 비교 막대 — PR2 :724 `barColor` |
| `SAGE_COLOR_LEGEND_LINE_INACTIVE` | `#DCD6CD` | 정상 아닌 몰의 범례 선 — PR3 10-08c :729, 답 규격 18 3 |
| `SAGE_COLOR_CHART_TOOLTIP_BORDER` | `#C9BFB1` | 차트 툴팁 테두리 — PR3 10-08c :246 |

### 폰트 (3개)

| 이름 | 값 | 근거 |
|---|---|---|
| `SAGE_KPI_FONT_POINT_SIZE` | `165` (16.5pt → **22px**) | 요약 줄 숫자, 역할 `Kpi` = Pretendard SemiBold — 규격표 3, PR2 :160 · :177 `font-weight:600` · :454 `size: 22`. 넘치면 `SAGE_SUMMARY_FONT_POINT_SIZE` 17px (규격표 3 `SAGE_KPI_FALLBACK_FONT`, 사용자 결정 2026-10-07) |
| `SAGE_FONT_FEATURE_TABULAR_NUMBERS` | `"tnum"` | 모든 역할 폰트의 고정폭 숫자 — :20 `font-variant-numeric:tabular-nums`, 사용자 결정 2026-10-08 (SKILL.md *폰트*) |
| `SAGE_FONT_FEATURE_ENABLED` | `1` | 위 OpenType 기능을 켜는 값 (`QFont::setFeature`) |

### 요약 줄 · 몰 마커 (15개)

| 이름 | 값 | 쓰는 방식 | 근거 |
|---|---|---|---|
| `SAGE_KPI_STRIP_HEIGHT` | `96` | 고정 | 요약 줄 (5칸 균등, 칸 구분선 `SAGE_COLOR_LIST_GRID`) — 규격표 3 |
| `SAGE_KPI_LINE_HEIGHT` | `30` | 고정 | 숫자 줄 — 규격표 3 |
| `SAGE_KPI_CAPTION_LINE_HEIGHT` | `16` | 고정 | 라벨 · 증감 줄 — PR2 :158 · :170 `height:16px` |
| `SAGE_KPI_LINE_GAP` | `4` | 고정 | 줄 사이 — PR2 :157 `gap:4px` |
| `SAGE_KPI_VALUE_TOP_OFFSET` | `2` | 고정 | 숫자 줄 위 — PR2 :159 · :176 · :186 `margin-top:2px` |
| `SAGE_KPI_CELL_PAD_X` · `SAGE_KPI_CELL_PAD_Y` | `16` · `12` | 고정 | 칸 여백 — PR2 :157 · :169 `padding:12px 16px` |
| `SAGE_KPI_UNIT_GAP` | `4` | 고정 | 숫자와 단위 사이 — PR2 :159 · :176 `gap:4px` |
| `SAGE_KPI_ITEM_GAP` | `6` | 고정 | 라벨 줄 · 증감 줄 항목 사이 — PR2 :163 · :170 · :180 `gap:6px` |
| `SAGE_MALL_MARKER_BOX_SIZE` | `12` | 고정 | 몰 마커 칸 (요약 줄 · 비교 카드 · 표) — PR2 :171 · :270 · :312 `svg width="12"` |
| `SAGE_MALL_MARKER_TEXT_GAP` | `8` | 고정 | 마커와 몰 이름 사이 — PR2 :269 · :311 `gap:8px` |
| `SAGE_CHART_MARKER_SIZE` | `8` | 고정 | 시리즈 마커 지름 — 규격표 3 |
| `SAGE_MARKER_SQUARE_INSET` · `SAGE_MARKER_TRIANGLE_OUTSET` · `SAGE_MARKER_DIAMOND_OUTSET` | `0.5` · `0.5` · `1.0` | 고정 | ■ ▲ ◆ 마커 크기 보정 — PR2 :491 · :492 · :493 `markerPath`의 `r - 0.5` · `r + 0.5` · `r + 1` |

### 비교 카드 (19개)

| 이름 | 값 | 쓰는 방식 | 근거 |
|---|---|---|---|
| `SAGE_COMPARE_CARD_WIDTH` | `320` | 고정 | 안쪽 폭 — 바깥 322(테두리 1 × 2), 본문 288 = 320 − 16 × 2. 규격표 3, :261 `width:320px` content-box (사용자 결정 2026-10-08) |
| `SAGE_COMPARE_HEADER_GAP` | `8` | 고정 | 카드 제목과 안내 사이 — PR2 :262 `gap:8px` |
| `SAGE_COMPARE_BODY_PAD_Y` | `12` | 고정 | 일반 배치 위아래 여백 (좌우는 `SAGE_CARD_PADDING`) — PR2 :266 `padding:12px 16px` |
| `SAGE_COMPARE_ROW_TITLE_HEIGHT` | `18` | 고정 | 일반 배치 행 제목 줄 — PR2 :269 `height:18px` |
| `SAGE_COMPARE_TITLE_BAR_GAP` | `6` | 고정 | 행 제목 줄과 막대 사이 — PR2 :268 `gap:6px` |
| `SAGE_COMPARE_BAR_HEIGHT` | `10` | 고정 | 비교 막대 — 규격표 3 |
| `SAGE_COMPARE_ROW_GAP` | `8` | 고정 | 일반 배치 행 사이 · 기준선 안내 줄 위. 행 묶음은 세로 가운데, 남는 1px는 위 — 규격표 3, 답 규격 17 추가 1 (10-08c :269) |
| `SAGE_COMPARE_REF_LINE_WIDTH` · `SAGE_COMPARE_REF_OVERHANG` | `1` · `3` | 고정 | 기준선 굵기 · 막대 위아래로 넘치는 길이 — PR2 :278 `width:1px` · `top:-3px;bottom:-3px` |
| `SAGE_COMPARE_REF_LEGEND_HEIGHT` · `SAGE_COMPARE_REF_LEGEND_GAP` | `12` · `6` | 고정 | 기준선 안내 줄의 세로선 표시 높이 · 글자와 사이 — PR2 :288 `height:12px` · `gap:6px` |
| `SAGE_COMPARE_REF_ROW_HEIGHT` | `16` | 고정 | 기준선 안내 줄 (일반 · 한 줄 배치 공통) — 규격표 3, 답 규격 17 3 (10-08b :291 · :321) |
| `SAGE_COMPARE_COMPACT_ROW_HEIGHT` | `20` | 고정 | 한 줄 배치 행. 일반 배치 안쪽 높이가 160(기준선 있으면 184)보다 낮을 때 — 규격표 3, 답 규격 17 5 |
| `SAGE_COMPARE_COMPACT_ROW_GAP` | `4` | 고정 | 한 줄 배치 행 사이 · 기준선 안내 줄 위 — 규격표 3, 답 규격 17 추가 1 (10-08c :296) |
| `SAGE_COMPARE_COMPACT_PAD_V` | `4` | 고정 | 한 줄 배치 위아래 여백 — 규격표 3, 답 규격 17 추가 1 (10-08c :296 `padding:4px 16px`) |
| `SAGE_COMPARE_COMPACT_GAP` | `8` | 고정 | 한 줄 배치 행 안의 마커 · 이름 · 값 · 막대 칸 사이 — 4차 10-08 :296 `gap:8px`, 답 규격 17 4의 막대 칸 식 「− 8 × 3」 |
| `SAGE_COMPARE_NAME_WIDTH` | `84` | 최소값 | 한 줄 배치 몰 이름 칸 — 네 줄 공통 폭 = 가장 긴 이름. 규격표 3, 답 규격 17 6 (10-08b :300 `min-width:84px`) |
| `SAGE_COMPARE_VALUE_WIDTH` | `64` | 최소값 | 한 줄 배치 값 칸 — 네 줄 공통 폭 = 가장 넓은 값(`QFontMetrics`), 오른쪽 정렬, 자르지 않음. 규격표 3, 답 규격 17 4 (104에서 변경) |
| `SAGE_COMPARE_BAR_MIN_WIDTH` | `40` | 최소값 | 한 줄 배치 막대 칸 — 이보다 좁으면 네 줄 모두 막대와 기준선 안내 줄을 숨김. 규격표 3, 답 규격 17 4 · 추가 2 |

### 몰별 상세 표 (8개)

| 이름 | 값 | 쓰는 방식 | 근거 |
|---|---|---|---|
| `SAGE_DASH_RANK_WIDTH` | `56` | 표 열 최소 폭 | 순위 열 — 규격표 3 |
| `SAGE_DASH_MALL_WIDTH` | `160` | 표 열 최소 폭 | 쇼핑몰 열 — 남는 폭을 받음. 규격표 3 |
| `SAGE_DASH_VALUE_WIDTH` | `160` | 표 열 최소 폭 | 값 · 이전 기간 열 — 규격표 3 |
| `SAGE_DASH_SHARE_WIDTH` | `120` | 표 열 최소 폭 | 비중 / 전체 대비 열 — 규격표 3 |
| `SAGE_DASH_DELTA_WIDTH` | `110` | 표 열 최소 폭 | 증감 · 상태 열 — 규격표 3 |
| `SAGE_DASH_TABLE_HEADER_GAP` | `12` | 고정 | 표 제목과 안내 사이 — PR2 :295 `gap:12px` |
| `SAGE_DASH_MESSAGE_GAP` | `8` | 고정 | 오류 · 미연동 안내 칸 안의 항목 사이 — PR2 :316 `gap:8px` |
| `SAGE_DASH_MESSAGE_CAUSE_MAX_WIDTH` | `160` | 최대값 | 오류 · 미연동 안내 칸의 원인 — 넘치면 오른쪽 말줄임, 설명 줄이는 판정도 원인 폭을 「실제 폭과 160 중 작은 값」으로 잡는다(설명 자리 550 − 칸 여백 12(`SAGE_LIST_CELL_LEFT_PAD` + `SAGE_LIST_CELL_RIGHT_PAD`) − 160 − `SAGE_DASH_MESSAGE_GAP` 8 = 370 이상) — T23 Claude Design 7차 답 2026-11-18 — 규격 23 |

### 추이 차트 · 범례 · 툴팁 (42개)

| 이름 | 값 | 쓰는 방식 | 근거 |
|---|---|---|---|
| `SAGE_CHART_MIN_HEIGHT` | `160` | 최소값 | 차트 카드 최소 높이 (제목 줄 38 포함, 그림 영역 120) — 규격표 3 |
| `SAGE_CHART_AXIS_WIDTH` | `64` | 최소값 | Y축 글자 칸 — 규격표 3 |
| `SAGE_CHART_AXIS_LABEL_GAP` | `8` | 고정 | Y축 글자와 격자 사이 — 규격표 3, PR3 10-08c :707 `lx: plotX0 - 8` |
| `SAGE_CHART_LABEL_WIDTH` | `120` | 최소값 | 선 끝 직접 라벨 칸 — 규격표 3 |
| `SAGE_CHART_LABEL_OFFSET` | `16` | 고정 | 선 끝과 라벨 사이 — PR3 10-08c :725 `endX + 16` |
| `SAGE_CHART_LABEL_MIN_GAP` | `16` | 고정 | 선 끝 라벨 사이 최소 간격 — 규격표 3, PR3 10-08c :722 |
| `SAGE_CHART_LEADER_START_OFFSET` · `SAGE_CHART_LEADER_END_OFFSET` | `6` · `12` | 고정 | 끌어낸 선의 시작 · 끝 — PR3 10-08c :725 `endX + 6` · `endX + 12` |
| `SAGE_CHART_LEADER_WIDTH` | `1` | 고정 | 끌어낸 선 굵기 — PR3 10-08c :221 |
| `SAGE_CHART_TEXT_LINE_HEIGHT` | `14` | 고정 | 축 · 라벨 글자 줄 — PR3 10-08c :228 · :231 · :234 `line-height:14px` |
| `SAGE_CHART_TOP_PAD` | `16` | 고정 | 차트 위 여백 — 규격표 3 |
| `SAGE_CHART_X_AXIS_HEIGHT` | `30` | 고정 | X축 날짜 칸 — 규격표 3 |
| `SAGE_CHART_X_TICK_LENGTH` | `4` | 고정 | X축 눈금 — 규격표 3, PR3 10-08c :712 `plotY1 + 4` |
| `SAGE_CHART_X_LABEL_OFFSET` | `8` | 고정 | 그림 영역 아래와 X축 글자 사이 — PR3 10-08c :712 `plotY1 + 8` |
| `SAGE_CHART_X_LABEL_WIDTH` | `80` | 고정 — 눈금 가운데에 두는 글자 칸 (그리기) | PR3 10-08c :231 `width:80px` |
| `SAGE_CHART_LINE_WIDTH` | `2` | 고정 | 시리즈 선 — PR3 10-08c :219 |
| `SAGE_CHART_CAFE24_DASH_LENGTH` · `SAGE_CHART_CAFE24_DASH_GAP` | `6` · `4` | 고정 | CAFE24 파선 — 규격표 2, PR3 10-08c :401 |
| `SAGE_CHART_KURLY_DASH_LENGTH` · `SAGE_CHART_KURLY_DASH_GAP` | `1` · `4` | 고정 | 마켓컬리 점선 — 규격표 2, PR3 10-08c :402 |
| `SAGE_CHART_GRID_THICKNESS` · `SAGE_CHART_GUIDE_WIDTH` | `1` · `1` | 고정 | 격자 · 마우스 안내선 — PR3 10-08c :211 · :217 |
| `SAGE_CHART_HOVER_MARKER_SIZE` | `10` | 고정 | 마우스 올린 점의 마커 (흰 테두리 `SAGE_ICON_STROKE`) — 규격표 3 |
| `SAGE_CHART_HOVER_HIT_PAD` | `12` | 고정 | 그림 영역 좌우로 툴팁이 반응하는 범위 — 규격표 3 |
| `SAGE_CHART_LEGEND_LINE_WIDTH` · `SAGE_CHART_LEGEND_LINE_HEIGHT` | `24` · `12` | 고정 | 범례 선 칸 — PR3 10-08c :203 `svg width="24" height="12"` |
| `SAGE_CHART_LEGEND_LINE_INSET` | `1` | 고정 | 범례 선 칸 안쪽 — PR3 10-08c :203 `M1 6h22` |
| `SAGE_CHART_LEGEND_TEXT_GAP` | `6` | 고정 | 범례 선과 글자 사이 — PR3 10-08c :202 `gap:6px` |
| `SAGE_CHART_LEGEND_GAP` | `16` | 고정 | 범례 항목 사이 — PR3 10-08c :199 `gap:16px`. 제목 글자와 범례 사이는 아래 `SAGE_CHART_LEGEND_TITLE_GAP` |
| `SAGE_CHART_LEGEND_TITLE_GAP` | `24` | 최소값 | 차트 카드 제목 글자 끝과 범례 사이 최소 간격. 제목 줄 왼쪽 여백(제목 indent `SAGE_CARD_PADDING`) + 제목 글자 + 24 + 전체 범례(항목 사이 16 포함 — `SageSalesChartLegend::fullWidth`) + 오른쪽 여백(제목 줄 레이아웃 `SAGE_CARD_PADDING`)이 제목 줄 폭(카드 테두리 안쪽)보다 크면 상태 글자를 뺀 범례로 바꾼다 — Claude Design 답 2026-11-10 b · c (T21 *Claude Design 답 (2026-11-10 범례)*) |
| `SAGE_CHART_EMPTY_GAP` | `8` | 고정 | 빈 차트 줄 사이 — PR3 10-08c :237 `gap:8px` |
| `SAGE_CHART_EMPTY_PROGRESS_TOP` | `4` | 고정 | 빈 차트 진행 막대 위 — PR3 10-08c :241 `margin-top:4px` |
| `SAGE_CHART_EMPTY_PROGRESS_WIDTH` | `160` | 고정 | 빈 차트 진행 막대 (높이 `SAGE_STATUS_CARD_PROGRESS_HEIGHT` 6) — 규격표 3 |
| `SAGE_CHART_TOOLTIP_WIDTH` | `220` | 최소값 | 툴팁 — 규격표 3. 높이 141(테두리 포함)은 줄 높이의 합 (답 규격 18 5) |
| `SAGE_CHART_TOOLTIP_PADDING` | `= SAGE_CARD_ROW_GAP` (12) | 고정 | 툴팁 여백 — 규격표 3, PR3 10-08c :246 |
| `SAGE_CHART_TOOLTIP_TITLE_HEIGHT` | `18` | 고정 | 툴팁 날짜 줄 — 규격표 3 |
| `SAGE_CHART_TOOLTIP_ROW_HEIGHT` | `20` | 고정 | 툴팁 몰 줄 — 규격표 3 |
| `SAGE_CHART_TOOLTIP_DIVIDER_GAP` | `8` | 고정 | 구분선 위아래 — 규격표 3, PR3 10-08c :251 |
| `SAGE_CHART_TOOLTIP_ITEM_GAP` | `8` | 고정 | 툴팁 줄 안 칸 사이 — PR3 10-08c :247 · :253 `gap:8px` |
| `SAGE_CHART_TOOLTIP_OFFSET` | `12` | 고정 | 안내선과 툴팁 사이 — 규격표 3 |
| `SAGE_CHART_TOOLTIP_LIFT` | `8` | 고정 | 툴팁을 위로 올림 — 규격표 3, PR3 10-08c :746 `plotY0 - 8` |
| `SAGE_CHART_TOOLTIP_EDGE_INSET` | `4` | 고정 | 툴팁이 차트 안쪽에 남기는 여백 — PR3 10-08c :742 · :743 |

### 기간 줄 · 팝업 · 달력 · 콤보 목록 (28개)

| 이름 | 값 | 쓰는 방식 | 근거 |
|---|---|---|---|
| `SAGE_PERIOD_FIELD_GAP` | `12` | 고정 | 알약 줄 · 기간 입력칸 · 캡션 사이 — 규격표 3, PR4 10-08d :51 `gap:12px` |
| `SAGE_DASH_TOOL_ROW_GAP` | `= SAGE_PERIOD_FIELD_GAP` (12) | 고정 | 도구 줄 칸 사이 (기간 줄 · 동기화 문구 · 새로고침) — PR5 10-08f :51 `height:32px;gap:12px` |
| `SAGE_PERIOD_FIELD_PAD_X` | `10` | 고정 | 기간 입력칸 안쪽 좌우 여백 — PR4 10-08d :64 `padding:0 10px` |
| `SAGE_PERIOD_FIELD_ARROW_GAP` | `8` | 고정 | 기간 입력칸 글자와 화살표 사이 — PR4 10-08d :64 `gap:8px` |
| `SAGE_POPUP_OFFSET` | `4` | 고정 | 입력칸 아래 끝과 팝업 위 끝 사이 — 규격표 3, PR4 10-08d :70 `top:36px` |
| `SAGE_POPUP_PADDING` | `16` | 고정 | 날짜 · 시각 팝업 여백 — PR4 10-08d :71 · :95 · :103 · :113 |
| `SAGE_POPUP_FIELD_GAP` | `8` | 고정 | 날짜 팝업 날짜 줄 간격 — PR4 10-08d :95 |
| `SAGE_POPUP_BUTTON_GAP` | `10` | 고정 | 날짜 팝업 아래 줄(안내 · 버튼) 간격 — PR4 10-08d :103 |
| `SAGE_POPUP_LABEL_WIDTH` | `28` | 최소값 | 「시작」 「종료」 라벨 (날짜 · 시각 팝업 공통) — 규격표 3, 답 규격 19 3 (10-08e v3 :54) |
| `SAGE_POPUP_RANGE_MARK_WIDTH` | `16` | 최소값 | 날짜 팝업 「~」 칸 — PR4 10-08d :98 |
| `SAGE_DATE_POPUP_WIDTH` | `560` | 고정 | 「직접 지정」 팝업 (테두리 포함, 높이는 내용대로) — 규격표 3 |
| `SAGE_DATE_FIELD_WIDTH` | `100` | 최소값 | 팝업의 읽기 전용 날짜 칸 — 규격표 3, PR4 10-08d :97 |
| `SAGE_TIME_POPUP_ROW_GAP` | `12` | 고정 | 「오늘」 시각 팝업 줄 사이 — PR4 10-08d :113 |
| `SAGE_TIME_POPUP_RANGE_MARK_WIDTH` | `12` | 최소값 | 시각 팝업 「~」 칸 — PR4 10-08d :118 |
| `SAGE_CAL_CELL_WIDTH` · `SAGE_CAL_CELL_HEIGHT` | `36` · `32` | 고정 | 달력 날짜 칸 — 규격표 3, PR4 10-08d :86 · :88 |
| `SAGE_CAL_WEEKDAY_HEIGHT` | `24` | 고정 | 달력 요일 줄 — 규격표 3, PR4 10-08d :83 |
| `SAGE_CAL_HEADER_HEIGHT` | `32` | 고정 | 달력 월 제목 줄 (화살표 버튼은 `SAGE_DLG_CAPTION_BTN_SIZE` 28) — 규격표 3, PR4 10-08d :74 · :75 |
| `SAGE_CAL_MONTH_GAP` | `24` | 고정 | 두 달 사이 — 규격표 3, PR4 10-08d :71 |
| `SAGE_CAL_ARROW_WIDTH` · `SAGE_CAL_ARROW_HEIGHT` | `8` · `12` | 고정 | 월 이동 꺾쇠 칸 — PR4 10-08d :76 |
| `SAGE_CAL_ARROW_NEAR_X` · `SAGE_CAL_ARROW_FAR_X` | `1.5` · `6.5` | 고정 | 꺾쇠 꼭짓점 x — PR4 10-08d :76 `M6.5 1L1.5 6l5 5` |
| `SAGE_CAL_ARROW_TOP_Y` · `SAGE_CAL_ARROW_MIDDLE_Y` · `SAGE_CAL_ARROW_BOTTOM_Y` | `1.0` · `6.0` · `11.0` | 고정 | 꺾쇠 꼭짓점 y — 같은 경로 |
| `SAGE_COMBO_ITEM_HEIGHT` | `28` | 고정 | 콤보 목록 항목 (앱 전체) — 규격표 3, PR4 10-08d :124 |
| `SAGE_COMBO_MAX_VISIBLE_ITEMS` | `7` | 최대값 | 콤보 목록에 한 번에 보이는 항목 수 — 넘치면 Qt 기본 스크롤바. 규격표 3, 답 규격 19 1 |

## T23 총매출 기준 전환 값

T23 PR3(계산 기준 버튼 · 펼친 창)에서 Claude Design 5차 디자인을 옮긴 값이다. 위 합계에 들지 않는다. 화면 규격은 `screens.md` *헤더*의 「계산 기준 버튼」 · *대시보드*의 「계산 기준 펼친 창」 행.

- 근거의 줄 번호는 저장소 밖 사본 `D:\ClaudeWork\SageRemy\design\2026-11-10\` 기준이다 — 「11-10 v3 :NNN」은 `SageRemy Dashboard B v3.dc.html`(5차 절 :20 ~ :75, 규격 21 :62 ~ :70, 규격표 :651 · :652), 「11-10 :NNN」은 `DashboardScreenB3.dc.html`(헤더 제목 줄 마크업 :40 ~ :70, 지표별 적용 스크립트 :930 ~ :942)
- 버튼 높이 — 규격표 `SAGE_BASIS_BUTTON_HEIGHT` 32(11-10 v3 :651)는 「기간 입력칸과 같은 모양」이라 기간 입력칸 `SagePeriodField`를 그대로 쓰고, 높이는 그 위젯의 `SAGE_EDIT_HEIGHT` 32를 따른다. 따로 상수를 두지 않는다
- 펼친 창의 좌우 여백 16은 날짜 · 시각 팝업과 같은 `SAGE_POPUP_PADDING`, 버튼과 펼친 창 사이 4는 `SAGE_POPUP_OFFSET`, 테두리색은 `SAGE_COLOR_BUTTON_BORDER`, 막힌 칸 글자색은 `SAGE_COLOR_TEXT_PLACEHOLDER`, 설명 글자색은 `SAGE_COLOR_SECONDARY_TEXT`(`SageLabel` `SecondaryCaption`)를 쓴다

| 이름 | 값 | 쓰는 방식 | 근거 |
|---|---|---|---|
| `SAGE_HEADER_BASIS_GAP` | `16` | 고정 | 헤더 「매출 분석」 칸과 계산 기준 버튼 사이 — 11-10 v3 :64 「「매출 분석」 칸(최소 80) 오른쪽 16」 · 11-10 :42 `gap:10px` + :46 `margin-left:6px` |
| `SAGE_POPUP_CHECK_BOX_SIZE` | `16` | 고정 | 펼친 창 체크 상자 (`SageCheckBox` `Popup`) — 11-10 v3 :66 「체크박스 16」 · 11-10 :56 `width:16px;height:16px`. 표의 14(`SAGE_LIST_CHECK_BOX_SIZE`)와 나눔 (사용자 결정 2026-11-11 A) |
| `SAGE_POPUP_CHECK_TEXT_GAP` | `8` | 고정 | 펼친 창 체크 상자와 글자 사이 — 11-10 v3 :66 「16 + 8 + 글 14」 · 11-10 :55 `gap:8px` |
| `SAGE_BASIS_POPUP_WIDTH` | `300` | **최소값** (설명이 넓으면 늘어남) | 계산 기준 펼친 창 폭 (테두리 포함) — 규격표 11-10 v3 :652 「최소값 · 5차」 · 11-10 :52 `width:300px;box-sizing:border-box` |
| `SAGE_BASIS_POPUP_PAD_TOP` · `SAGE_BASIS_POPUP_PAD_BOTTOM` | `8` · `12` | 고정 | 펼친 창 여백 위 · 아래 (좌우는 `SAGE_POPUP_PADDING` 16) — 11-10 v3 :66 · 11-10 :52 `padding:8px 16px 12px` |
| `SAGE_BASIS_OPTION_HEIGHT` | `32` | 고정 | 체크 상자 칸 줄 — 11-10 v3 :66 「글 14(줄 32)」 · 11-10 :55 `height:32px` |
| `SAGE_BASIS_NOTE_HEIGHT` | `16` | 고정 | 설명 줄 (캡션 12) — 11-10 v3 :66 「설명 12(줄 16」 · 11-10 :59 `line-height:16px` |
| `SAGE_BASIS_NOTE_INDENT` | `= SAGE_POPUP_CHECK_BOX_SIZE + SAGE_POPUP_CHECK_TEXT_GAP` (24) | 고정 | 설명 왼쪽 들여 씀 — 11-10 v3 :66 「왼쪽 24 들여 씀」 · 11-10 :59 `padding-left:24px` |
| `SAGE_BASIS_OPTION_GAP` | `8` | 고정 | 칸 사이 — 11-10 v3 :66 「칸 사이 8」 · 11-10 :52 `gap:8px` |
| `SAGE_BASIS_UNDEDUCTED_NOTE_GAP` | `4` | 고정 | 「취소 · 반품 차감」 설명 줄과 로켓그로스 안내 줄 사이 — T23 Claude Design 답 2026-11-17 — 로켓그로스 6차 규격 23 · 24 (「설명 아래 4 띄우고 안내」). 안내 줄 위 안쪽 여백으로 넣어 안내 줄이 숨으면 함께 사라진다 |
| `SAGE_BASIS_UNDEDUCTED_NOTE_LINE_COUNT` | `2` | 고정 | 로켓그로스 안내 줄 줄 수 — 같은 답(규격 24). 안내 줄 높이 = `SAGE_BASIS_UNDEDUCTED_NOTE_GAP` + `SAGE_BASIS_NOTE_HEIGHT` × 2 = 36, 펼친 창 126 → 162, 안쪽 폭 242 — Claude Design 재답 2026-11-17이 「242 · 126 → 162가 맞다(처음 답 244 · 약 164는 테두리 1px을 빼먹은 셈)」로 확정. 줄 간격은 칸 높이 36 고정 + 글꼴 줄 간격(Pretendard 12px 약 14 ~ 15, 줄 높이 16을 위한 별도 그리기 위젯은 만들지 않음 — 같은 재답), 글은 칸 위쪽 맞춤(`Qt::AlignTop`, 남는 공간은 아래). 줄 바꾸는 위치는 문구에 줄바꿈 문자로 「…알 수 없어」 / 「결제 금액 그대로 넣습니다」에 고정 — 「…없어 결제」는 글꼴 파일 기준 약 248로 242를 넘어 환경(힌팅 · 배율)에 따라 「결제」가 줄을 오갈 수 있어서(같은 재답, 첫 줄 약 224). 글자색 · 들여 씀은 위 설명 줄과 같은 `SAGE_COLOR_SECONDARY_TEXT`(#7A7064, `SecondaryCaption`) · `SAGE_BASIS_NOTE_INDENT` 24 |


## T23 CAFE24 주문 경로 구역 값

CAFE24 연결 확인 창(`SageMallConnectionDlg`)의 주문 경로 구역 값이다 — 구분선 · 라벨 「주문 경로」는 창이, 오른쪽 열(자사몰 줄 · 소제목 · 체크 3개 · 설명 · 안내 줄)은 `SageOrderPlacePanel`이 그린다. 표의 값 근거는 모두 「T23 Claude Design 답 2026-11-17 — CAFE24 주문 경로 구역」(사용자 전달)이고, 창 크기 정책(아래 둘째 줄)만 근거가 다르다. 위 합계에 들지 않는다.

- 구분선 두께는 `SAGE_LIST_GRID_THICKNESS`(1), 색은 `SAGE_COLOR_LIST_GRID`(#EDE8E0) — 다른 구분선과 같은 `QFrame::HLine`을 `SageStyle`이 팔레트 `Mid`로 그리고, 색은 감싼 `SageSurface` `DialogBody` 변형이 정한다 (`style-scope.md` *팔레트 역할*). 라벨 「주문 경로」는 입력칸 라벨과 같은 `SageLabel` `FormLabel` · 최소 폭 `SAGE_PASSWORD_DLG_LABEL_WIDTH`, 체크 상자는 `SageCheckBox` `List`(상자 `SAGE_LIST_CHECK_BOX_SIZE` 14 · 사이 6), 구역 → 버튼 줄은 기존 `SAGE_ROW_GAP`
- 창 크기 — 폭 `SAGE_MALL_CONNECT_DLG_WIDTH` 480은 **최소값**이고, 창은 내용 크기(`sizeHint`)로 `setFixedSize`한다. 안내 줄이 보이고 숨을 때 다시 맞춘다. 근거: 기존 CAFE24 창이 인증 안내 줄 때문에 이미 499px(offscreen 측정)이다 — 글자 폭은 최소값 규칙(SKILL.md *레이아웃 정책*). 창 위치는 Qt 기본 처리에 맡기고 창이 스스로 옮기지 않는다

| 이름 | 값 | 쓰는 방식 | 근거 |
|---|---|---|---|
| `SAGE_ORDER_PLACE_DIVIDER_GAP` | `16` | 고정 | 구분선 위 · 아래 |
| `SAGE_ORDER_PLACE_LEAD_HEIGHT` | `20` | 고정 | 「자사몰 주문은 항상 넣습니다」(본문 14) 줄 · 라벨 「주문 경로」 줄 |
| `SAGE_ORDER_PLACE_NOTE_HEIGHT` | `16` | 고정 | 캡션(`SecondaryCaption`) 줄 — 자사몰 설명 · 소제목 · 항목 설명 · 안내 줄. 안내 줄 높이 16은 디자인 답의 높이 식 「(+8+16)」의 16 |
| `SAGE_ORDER_PLACE_GROUP_GAP` | `12` | 고정 | 자사몰 → 소제목 「마켓플러스로 들어온 주문」 |
| `SAGE_ORDER_PLACE_TITLE_GAP` | `4` | 고정 | 소제목 아래 |
| `SAGE_ORDER_PLACE_OPTION_HEIGHT` | `24` | 고정 | 체크 상자 줄 |
| `SAGE_ORDER_PLACE_NOTE_INDENT` | `= SAGE_SELECTION_CHECK_GLYPH_WIDTH` (20) | 고정 | 항목 설명 왼쪽 들여 씀 = 상자 14 + 사이 6 |
| `SAGE_ORDER_PLACE_OPTION_GAP` | `8` | 고정 | 항목 사이 |
| `SAGE_ORDER_PLACE_HINT_GAP` | `8` | 고정 | 마지막 항목 → 안내 줄 — 디자인 답의 높이 식 「(+8+16)」의 8 (안내 줄이 숨으면 함께 빠짐) |

## T23 연결 확인 창 저장 값 미리 채우기 값

연결 확인 창(`SageMallConnectionDlg`)이 저장된 연동 정보로 칸을 채울 때 더하는 안내 줄 · CAFE24 인증 줄의 값이다. 근거는 모두 「T23 Claude Design 답 2026-11-18 — 연결 확인 저장 값」(사용자 전달, 그림 없음 — 글이 규격, `feature/t23-connection-check-saved-values`)이다.

- 이미 있는 값을 그대로 쓰는 곳: 안내 줄 글 12px #7A7064 = `SageLabel` `SecondaryCaption`(`SAGE_COLOR_SECONDARY_TEXT`) · 채운 값 글자색 #2F2A24 = 입력칸 그대로(`SAGE_COLOR_TEXT`) · 인증 상태 글 12 #6E655B = `SageLabel` `MutedCaption`(`SAGE_COLOR_TEXT_MUTED`) · 「다시 인증」 = `SageButton` `Ghost` · 라벨 「인증」 = 입력칸 라벨과 같은 `FormLabel` · 최소 폭 `SAGE_PASSWORD_DLG_LABEL_WIDTH`
- 인증 줄(상태 글 + 「다시 인증」)의 높이는 그 자리 입력칸과 같은 `SAGE_EDIT_HEIGHT`(32) — 디자인 「칸 위치가 바뀌지 않도록」. 상태 글과 버튼 사이 간격은 버튼 줄과 같은 `SAGE_ROW_GAP`(10)이고 그 사이는 늘어나는 빈칸이라 글이 버튼에 닿을 때만 쓰인다(디자인 답에 값 없음 — 구현 때 기존 값). 「다시 인증」 폭은 `SageStyle`이 `Ghost`에 정하는 기본 크기(디자인 답에 값 없음)
- 가림 칸 「••••••••」 8자는 화면 값이 아니라 `SageDefine.h`의 `SAGE_MALL_CONNECT_SAVED_SECRET_MASK_CHAR`(U+2022) · `SAGE_MALL_CONNECT_SAVED_SECRET_MASK_LENGTH`(8)에 둔다 — 칸은 비밀번호 표시라 글자 모양은 `SageStyle`의 비밀번호 문자다

| 이름 | 값 | 쓰는 방식 | 근거 |
|---|---|---|---|
| `SAGE_MALL_CONNECT_SAVED_NOTE_HEIGHT` | `20` | 고정 | 입력칸 격자 위 안내 줄 「저장된 연동 정보로 채웠습니다 · 마지막 확인 MM.dd HH:mm」 — 「줄 높이 20」 |
| `SAGE_MALL_CONNECT_SAVED_NOTE_GAP` | `12` | 고정 | 안내 줄 아래 → 첫 입력칸 — 「아래 간격 12」 |
| `SAGE_MALL_CONNECT_HINT_LINE_HEIGHT` | `18` | 고정 | 인증 안내 줄(`SageWrappedText` `Hint`, 12px · `SAGE_COLOR_SECONDARY_TEXT`) 한 줄 — Claude Design 답 2026-11-18 2차 「줄 높이 18」 |
| `SAGE_MALL_CONNECT_HINT_PAD_Y` | `3` | 고정 | 인증 안내 줄 위아래 여백 — 같은 답 「위아래 여백 3 → 한 줄 24 · 두 줄 42 · 세 줄 60」 |

## T23 오류 상세 창 · 들어가는 곳 값

대시보드 「오류 상세」 창(`SageMallErrorDetailDlg`)과 그 창을 여는 곳(상세 표 오류 행 「자세히」 · 상태 표시줄 「오류 자세히」)의 값이다. 근거는 모두 T23 Claude Design 8차 규격 25 · 26과 9차 「세부 (9차, 8e)」(저장소 밖 사본 `D:\ClaudeWork\SageRemy\scratch\design9\project\` — 「v3」 = `SageRemy Dashboard B v3.dc.html`, 「마크업」 = `DashboardScreenB3.dc.html`의 오류 상세 창 · 표 행 · 상태 표시줄 마크업)이다. 위 합계에 들지 않는다. 화면 규격은 `screens.md` *오류 상세 창*.

- 이미 있는 값을 그대로 쓰는 곳: 목록 면 `SAGE_COLOR_LIST_ROW_ALT`(#FAF8F4) · 목록 오른쪽 선 · 아래 줄 위 선 `SAGE_COLOR_LIST_GRID`(#EDE8E0) · 고른 줄 면 `SAGE_COLOR_LIST_HEADER`(#F2EEE7) · 고른 줄 왼쪽 막대 `SAGE_SELECTION_ACCENT_WIDTH` 3 `SAGE_COLOR_PRIMARY` · 오류 종류 글자 `SAGE_COLOR_ERROR`(#B85C4A) · 마커 칸 `SAGE_MALL_MARKER_BOX_SIZE` 12 · 마커와 이름 사이 `SAGE_MALL_MARKER_TEXT_GAP` 8 · 마커 지름 `SAGE_CHART_MARKER_SIZE` 8(마크업 `markerPath(…, 6, 6, 4)`) · 라벨 · 「발생」 글자 `SAGE_COLOR_SECONDARY_TEXT`(#7A7064, `SageLabel` `SecondaryCaption`) · 세부 · 요청 · 마지막 성공 글자 `SAGE_COLOR_TEXT_MUTED`(#6E655B) · 서버 응답 상자 면 `SAGE_COLOR_APP_BACKGROUND`(#F8F6F1) · 테두리 `SAGE_COLOR_BORDER`(#DCD6CD) · 버튼 최소 폭 `SAGE_LOGIN_DLG_BTN_WIDTH` 96 · 버튼 높이 `SAGE_BUTTON_HEIGHT` 32 · 「자세히」 최소 폭 `SAGE_STATUS_CARD_ACTION_WIDTH` 80(「폴더 열기」와 같은 자리 · 모양) · 「자세히」 · 「폴더 열기」 글자 `SAGE_COLOR_PRIMARY`(#9A6B3F — 마크업 `color:#9A6B3F`, 사용자 결정 2026-11-18. `Ghost` 위젯 버튼의 #6E655B는 그대로) · 오류 배지 `SageBadge`(요약 칸 배지와 같다 — 규격 25. 마크업의 `border-radius:10px`는 따르지 않는다) · 캡션 바 `SageDialogCaptionBar`(연결 확인 창과 같은 캡션 바 — 규격 25. 그림의 높이 36 · 제목 13 대신 `SAGE_DLG_CAPTION_HEIGHT` 40 · *본문 강조* 14, 사용자 결정 2026-11-18) · 창 테두리 · 그림자는 다른 프레임리스 창과 같다(1px `SAGE_COLOR_BORDER`, 그림자 없음 — 마크업의 #C9BFB1 · 그림자는 따르지 않음, 사용자 결정 2026-11-18)
- 「오류 내용 복사」 뒤 「복사했습니다」를 보이는 시간 2초는 화면 값이 아니라 `SageDefine.h`의 `SAGE_ERROR_DETAIL_COPIED_FEEDBACK_MS`(2000)에 둔다

| 이름 | 값 | 쓰는 방식 | 근거 |
|---|---|---|---|
| `SAGE_ERROR_DETAIL_DLG_WIDTH` · `SAGE_ERROR_DETAIL_DLG_HEIGHT` | `640` · `440` | 고정 | 창 크기 — v3 규격 25 「640 × 440 고정」 · 마크업 `width:640px;height:440px` |
| `SAGE_ERROR_DETAIL_LIST_WIDTH` | `176` | 고정 (오른쪽 선 포함, 몰 이름은 말줄임 — 사이드바 폭과 같은 방식) | 왼쪽 목록 — v3 규격 25 「왼쪽 목록 (176)」 · 마크업 `width:176px;box-sizing:border-box;border-right:1px` |
| `SAGE_ERROR_DETAIL_LIST_PAD_Y` | `8` | 고정 | 목록 위아래 여백 — v3 「위아래 여백 8」 · 마크업 `padding:8px 0` |
| `SAGE_ERROR_DETAIL_ITEM_HEIGHT` | `48` | 고정 | 목록 줄 — v3 「줄 48」 |
| `SAGE_ERROR_DETAIL_ITEM_PAD_LEFT` · `SAGE_ERROR_DETAIL_ITEM_PAD_RIGHT` | `16` · `12` | 고정 | 목록 줄 안쪽 왼쪽(고른 줄 막대 3 포함) · 오른쪽 — 마크업 `border-left:3px` + `padding:0 12px 0 13px` |
| `SAGE_ERROR_DETAIL_NAME_LINE_HEIGHT` | `18` | 고정 | 목록 몰 짧은 이름 줄(본문 14, 고른 줄은 *본문 강조*) — v3 「몰 이름 14(줄 18)」 · 마크업 `line-height:18px` |
| `SAGE_ERROR_DETAIL_ITEM_LINE_GAP` | `2` | 고정 | 목록 이름 줄과 오류 종류 줄 사이 — 마크업 `gap:2px` |
| `SAGE_ERROR_DETAIL_KIND_LINE_HEIGHT` | `16` | 고정 | 목록 오류 종류 줄(캡션 12) — 마크업 `font-size:12px;line-height:16px` |
| `SAGE_ERROR_DETAIL_PAD_X` · `SAGE_ERROR_DETAIL_PAD_Y` | `20` · `16` | 고정 | 오른쪽 상세 여백 좌우 · 위아래 — v3 「여백 위아래 16 · 좌우 20」 · 마크업 `padding:16px 20px`. 11차 배치(design11 v3 「세부가 길 때 — 배치」 「제목 줄 위 16 · 좌우 20, 스크롤 덩어리 좌우 20 · 아래 16」 · 마크업 오른쪽 상세 `padding-top:16px`, 제목 줄 `padding:0 20px`, 스크롤 덩어리 `padding:0 20px 16px`)부터는 제목 줄의 위 · 좌우와 스크롤 덩어리 안쪽의 좌우 · 아래에 나눠 쓴다 — 스크롤 영역 자체는 패널 좌우 끝까지라 스크롤바가 여백 밖에 선다 |
| `SAGE_ERROR_DETAIL_BLOCK_GAP` | `12` | 고정 | 제목 줄 · 항목 표 · 서버 응답 사이 — v3 「덩어리 사이 12」 · 마크업 `gap:12px`. 11차부터 제목 줄과 스크롤 덩어리 사이, 덩어리 안 항목 표와 서버 응답 사이 (design11 마크업 오른쪽 상세 · 스크롤 덩어리 둘 다 `gap:12px`) |
| `SAGE_ERROR_DETAIL_TITLE_HEIGHT` | `24` | 고정 | 제목 줄(몰 이름 15 SemiBold · 오류 배지 · 「발생 MM.dd HH:mm」) — v3 「제목 줄 24」 |
| `SAGE_ERROR_DETAIL_TITLE_GAP` | `8` | 고정 | 제목 줄 안 몰 이름 · 배지 · 「발생」 사이 — 마크업 `gap:8px` |
| `SAGE_ERROR_DETAIL_LABEL_WIDTH` | `72` | **최소값** (글자 폭) | 항목 표 라벨 열 — v3 「라벨 72」 · 마크업 `grid-template-columns:72px` |
| `SAGE_ERROR_DETAIL_ROW_GAP` | `6` | 고정 | 항목 표 줄 사이 — v3 「줄 사이 6」 · 마크업 `row-gap:6px` |
| `SAGE_ERROR_DETAIL_CAUSE_LINE_HEIGHT` | `20` | 고정 | 「원인」 라벨 · 짧은 원인(본문 14 `SAGE_COLOR_TEXT`) 줄 — 마크업 원인 `line-height:20px` |
| `SAGE_ERROR_DETAIL_CAUSE_MAX_LINES` | `2` | 최대값 | 짧은 원인 줄 수 — v3 「두 줄까지 줄바꿈」. 넘치면 둘째 줄 끝을 말줄임(가정 — CSS line-clamp와 같은 뜻으로 읽었다, 디자인에 넘칠 때 처리 없음) |
| `SAGE_ERROR_DETAIL_LINE_HEIGHT` | `18` | 고정 | 세부 · 요청(고정폭 12) · 마지막 성공(캡션 12) · 그 라벨 줄 — 9차 「값 고정폭 글꼴 12 · 줄 18」 · 마크업 표 `font-size:12px;line-height:18px` |
| `SAGE_ERROR_DETAIL_SERVER_LABEL_HEIGHT` | `16` | 고정 | 「서버 응답」 라벨 줄 — 마크업 `font-size:12px;line-height:16px` |
| `SAGE_ERROR_DETAIL_SERVER_GAP` | `6` | 고정 | 「서버 응답」 라벨과 상자 사이 — v3 「아래 6에」 · 마크업 `gap:6px` |
| `SAGE_RAW_TEXT_PAD_X` · `SAGE_RAW_TEXT_PAD_Y` | `10` · `8` | 고정 | 서버 응답 상자 안쪽 여백 좌우 · 위아래 (`SageRawTextView`) — v3 「여백 8 / 10」 · 마크업 `padding:8px 10px` |
| `SAGE_RAW_TEXT_LINE_HEIGHT` | `= SAGE_ERROR_DETAIL_LINE_HEIGHT` (18) | 고정 | 서버 응답 상자 줄 — v3 「고정폭 글꼴 12 · 줄 18」 |
| `SAGE_RAW_TEXT_MIN_HEIGHT` | `72` | 최소값 (높이 — 내용 높이만큼 늘어나고 남는 높이를 채운다) | 서버 응답 상자 최소 높이 — 11차 「세부가 길 때 — 배치」 「최소 72」 · 마크업(design11) 서버 응답 상자 `min-height:72px` (`fix/t23-server-response-states`) |
| `SAGE_ERROR_DETAIL_FOOTER_HEIGHT` | `56` | 고정 | 아래 줄(안내 · 「오류 내용 복사」 · 「닫기」) — v3 「아래 줄 56」 |
| `SAGE_ERROR_DETAIL_FOOTER_PAD_X` | `16` | 고정 | 아래 줄 좌우 여백 — 마크업 `padding:0 16px` |
| `SAGE_ERROR_DETAIL_FOOTER_GAP` | `8` | 고정 | 아래 줄 안내 · 버튼 사이 — v3 「사이 8」 · 마크업 `gap:8px` |
| `SAGE_STATUS_LINK_GAP` | `12` | 고정 | 상태 표시줄 글과 「오류 자세히」 사이 — 마크업 상태 표시줄 `gap:12px` |
| `SAGE_LINK_BUTTON_PAD_X` | `4` | 고정 | `SageButton` `Link` 좌우 여백(「오류 자세히」) — 마크업 `padding:0 4px` |
| `SAGE_LINK_BUTTON_HEIGHT` | `22` | 고정 | 「오류 자세히」 높이(캡션 12 `SAGE_COLOR_PRIMARY` 밑줄) — 마크업 `height:22px;font-size:12px;color:#9A6B3F;text-decoration:underline` |
| `SAGE_FONT_FAMILY_MENLO` · `SAGE_FONT_FAMILY_CONSOLAS` · `SAGE_FONT_FAMILY_D2CODING` | `"Menlo"` · `"Consolas"` · `"D2Coding"` | 패밀리 이름 (OS 글꼴, 앱에 넣지 않음) | 고정폭 역할 `Mono`(SKILL.md *폰트*) — 마크업 서버 응답 `serverFont` `Menlo, Consolas, "D2Coding", monospace` · 세부 · 요청 `Menlo, Consolas, monospace`(D2Coding은 사용자 결정 2026-11-18) |

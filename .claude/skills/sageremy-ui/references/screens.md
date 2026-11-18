# 화면별 규격

`sageremy-ui`의 상세 규격이다. 화면 · 다이얼로그를 만들 때 읽는다. 값은 `design-values.md`의 상수 이름으로 가리킨다 — "쓰는 방식"(고정 · 최소값 · 표 열 최소 폭 · 최대값)도 그 파일에 있다. 패널 구성은 `coding-design/references/ui-composition.md`.

## 메인 창

| 항목 | 규격 |
|---|---|
| 구성 | 왼쪽 사이드바 · 1px 세로 구분선 `SAGE_COLOR_BORDER` (`SageSDIView.cpp` `OnDraw`) · 오른쪽에 헤더 → 대시보드 `SageDashboardPanel` (`ui-composition.md` *화면 클래스 구성*. 탭 줄 · 작업 영역은 T21 PR7에서 삭제) |
| 배경 | `QPalette::Window` (`SAGE_COLOR_APP_BACKGROUND`) |
| 초기 · 최소 크기 | SageSDI에 없다 (`CMainFrame`은 제목만 바꾸고 `OnGetMinMaxInfo`도 없다). T21 Claude Design 규격 1(v3 :420 · :421)을 따른다 — 초기 `SAGE_MAIN_WINDOW_WIDTH` × `SAGE_MAIN_WINDOW_HEIGHT` (1440 × 860 클라이언트. 띄운 직후 `frameGeometry()`(제목줄 · 창 틀 포함)가 `QScreen::availableGeometry()`를 넘으면 넘친 만큼 클라이언트를 줄이고 가운데에 둔다 — 최소 크기 아래로는 줄이지 않음, 그래도 넘치는 쪽은 위 · 왼쪽 끝에 맞춰 제목줄을 화면 안에 둔다(8차 2026-10-09b), `SageMainWindow::fitToAvailableScreen` · `fittedClientGeometry`, v3 규격 20 2026-10-09a), 최소 `SAGE_MAIN_WINDOW_MIN_WIDTH` × `SAGE_MAIN_WINDOW_MIN_HEIGHT` (1229 × 709, `setMinimumSize`). 이전 규격(T11 초기 1280 × 800, T16 최소 크기 없음 — 레이아웃이 정함)을 바꿨다 |
| 상태 표시줄 | 창 맨 아래 전체 폭, 높이 `SAGE_STATUS_BAR_HEIGHT` 24, 면 `SAGE_COLOR_APP_BACKGROUND` · 위 1px `SAGE_COLOR_BORDER`, 크기 조절 손잡이 없음. 메시지는 `SageElidedLabel` `Hint`(본문 · `SAGE_COLOR_SECONDARY_TEXT`), 좌우 여백 `SAGE_CONTENT_PAD_X` 24 (Qt가 항목 앞에 두는 2 · 뒤에 두는 0을 빼서 맞춘다 — `SAGE_QT_STATUS_BAR_ITEM_OFFSET` · `SAGE_QT_STATUS_BAR_ITEM_RIGHT_OFFSET`, 런타임 측정, v3 :392 `padding:0 24px` 2026-10-09a). 넘치면 오른쪽 말줄임(`Qt::ElideRight`), 잘렸을 때만 전체 문장을 툴팁으로 보인다 (v3 규격 20). 키보드 표시기 없음. **SageSDI는 Windows 기본 상태 표시줄이라 규격이 없다** — 세 OS 스크린샷을 보고 사용자 결정 (T16, 2026-10-02). 글과 「오류 자세히」는 상태 표시줄 패널 `SageStatusBarPanel`이 들고 컨트롤러 signal을 스스로 받는다(창은 패널을 넣고 그 signal을 대시보드 패널에 잇기만 한다). **「오류 자세히」 (T23)**: 오른쪽 끝, 글과 사이 `SAGE_STATUS_LINK_GAP` 12, `SageButton` `Link`(캡션 12 · `SAGE_COLOR_PRIMARY` 밑줄, 디자인 마크업 `<button>`) · 좌우 `SAGE_LINK_BUTTON_PAD_X` 4 · 높이 `SAGE_LINK_BUTTON_HEIGHT` 22, 키보드로 포커스 · 스페이스로 누를 수 있다. 받는 중이 아니고 연동 오류 · 로켓그로스 오류 몰이 있을 때만 보인다. 상태 글만 말줄임하고 「오류 자세히」는 글이 잘려도 늘 보인다. 누르면 첫 오류 몰(몰 순서)을 고른 채 *오류 상세 창*을 연다 (Claude Design 8차 규격 26) |
| 창 제목 | `SAGE_UI_MAIN_WINDOW_TITLE` (이미 있음) |

## 사이드바 (T11)

SageSDI `SageSidebarPanel.cpp` · `SageSidebarTree.cpp`에서 옮긴다 (2026-09-28 코드 확인).

| 항목 | 규격 |
|---|---|
| 폭 | `SAGE_SIDEBAR_WIDTH` 고정 |
| 면 | `SAGE_COLOR_SIDEBAR` — `SageSurface`(`Sidebar`)의 팔레트 (`style-scope.md` *변형 위젯의 polish*) |
| 앱 제목 | 높이 `SAGE_HEADER_HEIGHT`, 왼쪽 여백 `SAGE_SIDEBAR_PAD_X`, 세로 가운데, 폰트 *로고* 역할, 글자 `SAGE_COLOR_SIDEBAR_TEXT`. 표시 이름 `SAGE_UI_APP_TITLE` (앱 식별 정보, `MIGRATION_PLAN.md` 결정 기록) |
| 제목 아래 선 | 1px `SAGE_COLOR_SIDEBAR_DIVIDER`, 제목 바로 아래 (y = `SAGE_HEADER_HEIGHT`) |
| 트리 위치 | 위 `SAGE_HEADER_HEIGHT + SAGE_SIDEBAR_TREE_TOP_PAD`, 아래 여백 `SAGE_MARGIN`, 좌우 여백 없음(행은 전체 폭) |
| 항목 | 높이 `SAGE_SIDEBAR_ITEM_HEIGHT`, 글자 왼쪽 `SAGE_SIDEBAR_PAD_X` — 분류 · 업무 모두 같은 들여쓰기(들여쓰기 없음) |
| 분류(그룹) 줄 | 캡션 폰트, `SAGE_COLOR_SIDEBAR_CATEGORY`, 자간 `SAGE_SIDEBAR_CATEGORY_CHAR_EXTRA`. 선택 표시 없음, 선택되지 않는다 (SageSDI는 선택만 되고 표시가 없어 업무 선택 표시가 사라졌다 — 선택을 막아 업무 표시를 유지한다) |
| 업무 · 동작 줄 | 보통: 본문 폰트 · `SAGE_COLOR_SIDEBAR_TEXT`. 선택: 면 `SAGE_COLOR_SIDEBAR_SELECTED` + 왼쪽 바 `SAGE_SELECTION_ACCENT_WIDTH` `SAGE_COLOR_PRIMARY`, *본문 강조* 폰트 · `SAGE_COLOR_SIDEBAR_SELECTED_TEXT` |
| 스크롤바 | 숨김 (SageSDI `TVS_NOSCROLL`) |
| 그리기 | 트리 항목은 `SageSidebarDelegate` (`widgets.md`) |

## 헤더 (T12)

SageSDI `SageHeaderPanel.cpp` · `SageBadge.cpp` · `SageSDIView.cpp`에서 옮긴다 (2026-09-28 코드 확인).

| 항목 | 규격 |
|---|---|
| 높이 · 하단선 | 줄 `SAGE_HEADER_HEIGHT` + 아래 1px `SAGE_COLOR_BORDER` (사이드바 제목 아래 선과 같은 높이). 면 `SAGE_COLOR_PANEL` — `SageSurface`(`Panel`) |
| 좌우 여백 | `SAGE_CONTENT_PAD_X` |
| 배치 | 왼쪽: 제목 → `SAGE_HEADER_TITLE_GAP` → 분류 → `SAGE_HEADER_BASIS_GAP` → 계산 기준 버튼, 세로 가운데. 오른쪽은 비워 둔다 (T21 PR6 — 아래 *인증 표시*, 버튼은 T23 — 11-10 :42 `gap:10px` + :46 `margin-left:6px`) |
| 제목 | *화면 제목* 폰트 · `SAGE_COLOR_TEXT`, 글은 사이드바에서 고른 지표 이름(`SageSalesFormatter::metricLabel`, `SageHeaderPanel::showMetric`). 폭은 레이아웃이 정한다 (글자 수로 계산하지 않는다) |
| 분류 | 캡션 폰트 · `SAGE_COLOR_SECONDARY_TEXT`, 글은 `SAGE_UI_SALES_ANALYSIS`. 폭 `SAGE_HEADER_CATEGORY_WIDTH`는 **최소값** |
| 계산 기준 버튼 (T23) | 기간 입력칸 `SagePeriodField`를 그대로 쓴다 — 높이 `SAGE_EDIT_HEIGHT`, 좌우 `SAGE_PERIOD_FIELD_PAD_X`, 글자와 ▾ 사이 `SAGE_PERIOD_FIELD_ARROW_GAP`, 테두리 `SAGE_COLOR_BORDER`(펼친 창이 열린 동안 `SAGE_COLOR_PRIMARY`), 글자 본문 14 (11-10 v3 :65). 글은 `SageSalesFormatter::salesBasisLabel` — 총매출 「{취소·반품 차감 \| 취소·반품 포함} · {배송비 포함 \| 배송비 제외}」, 상품결제단가 · 구매전환율은 앞 글만(가운뎃점 앞뒤 공백 없음, 11-10 :933 · :941). 방문고객수에서는 숨긴다(두 판정 `SageSalesSummary::isRefundDeductibleMetric` · `isShippingFeeIncludableMetric`이 모두 거짓). 누르면 *대시보드*의 「계산 기준 펼친 창」을 버튼 왼쪽 아래 `SAGE_POPUP_OFFSET`에 연다(11-10 :52 `top:36px;left:0`). 헤더는 시작 때 컨트롤러 값을 받고(`setSalesBasis`), 바뀌면 `salesBasisChanged` → 창이 `SageDashboardController::setSalesBasis`에 연결. `SageHeaderPanel::basisField` · `basisPopup` 접근자는 테스트용이다 (`SageSalesPeriodBar`의 `periodField` · 팝업 접근자와 같다) |
| 인증 표시 | **뺐음 (T21 PR6, 사용자 결정 2026-11-09)** — 사용자 라벨 · 역할 배지 · 로그인/로그아웃 버튼과 그 전용 값(`SAGE_HEADER_GAP` · `SAGE_USER_LABEL_WIDTH` · `SAGE_LOGIN_BTN_WIDTH` · `SAGE_UI_LOGIN_BTN` · `SAGE_UI_LOGOUT_BTN` · `SAGE_UI_ROLE_*`)을 지우고 헤더 오른쪽을 비웠다. 로그인 창 · 인증 코드는 쓰는 곳 없이 남아 있다(*로그인 · 비밀번호 변경*). 다시 붙일 때 이전 규격은 `docs/plans/done/T12-header.md`와 이 절의 git 이력에 있다 |

## 대시보드 (T21)

`SageDashboardPanel` — 헤더 아래 콘텐츠 영역 전체. 디자인 기준은 Claude Design `SageRemy Dashboard B v3.dc.html` · `DashboardScreenB3.dc.html`(B안)이고, 사본 · 줄 번호와 결정 이력은 `sageremy-plan` T21 주제 파일(*결정 기록* · *Claude Design 답* · *디자인에서 옮길 것*)에 있다. 값의 근거는 `design-values.md` *T21 매출 대시보드 값*. 위젯 목록은 `widgets.md` *T21 · T22에서 만든 위젯 · 공용 조각*.

| 항목 | 규격 |
|---|---|
| 배치 (1440 × 860) | 여백 `SAGE_CONTENT_PAD_Y` · `SAGE_CONTENT_PAD_X`, 위에서부터 도구 줄 → 요약 줄 → 차트 줄(추이 차트 카드 + 비교 카드) → 몰별 상세 표, 줄 사이 `SAGE_CARD_GAP`. 차트 줄 칸 사이도 `SAGE_CARD_GAP`. 남는 높이는 차트 줄이 받는다. 탭 줄은 없다. 최소 창(1229 × 709)에서 차트 · 비교 카드 높이 161(그림 영역 121, 답 규격 18 4) |
| 헤더 | *헤더* 절 — 제목은 고른 지표 이름 |
| 도구 줄 | 높이 `SAGE_EDIT_HEIGHT`, 칸 사이 `SAGE_DASH_TOOL_ROW_GAP`. 왼쪽부터 기간 줄(남는 폭) · 동기화 문구 · 새로고침 버튼 |
| 기간 줄 | `SageSalesPeriodBar` — 알약 `SageFilterPillBar`(오늘 · 최근 7일 · 최근 30일 · 직접 지정, 알약 폭 = 글자 + `SAGE_PILL_PAD_X` × 2 + 테두리 × 2) → 기간 입력칸 → 캡션, 사이 `SAGE_PERIOD_FIELD_GAP`. 기간 입력칸 `SagePeriodField`는 「오늘」 · 「직접 지정」에서만 보인다 — 「00:00 ~ 현재 14:32」 · 「2026.09.23 ~ 2026.10.06」, 좌우 여백 `SAGE_PERIOD_FIELD_PAD_X`, 글자와 화살표 사이 `SAGE_PERIOD_FIELD_ARROW_GAP`, 팝업이 열리면 테두리 `SAGE_COLOR_PRIMARY`. 캡션은 `SageElidedLabel` `SecondaryCaption` — 넘치면 오른쪽 말줄임, 잘렸을 때만 전체 문장 툴팁(사용자 승인 2026-11-10) |
| 「직접 지정」 날짜 팝업 | `SageDateRangePopup` — 입력칸 아래 `SAGE_POPUP_OFFSET`, 폭 `SAGE_DATE_POPUP_WIDTH`(테두리 포함, 높이는 내용대로), 테두리 `SAGE_COLOR_BUTTON_BORDER`, 여백 `SAGE_POPUP_PADDING`, 창 오른쪽을 넘으면 입력칸 오른쪽 끝에 맞춘다. 두 달 나란히(오른쪽 = 종료일의 달, 사이 `SAGE_CAL_MONTH_GAP`, 달 폭 = (안쪽 폭 − 사이) ÷ 2), 월 제목 줄 `SAGE_CAL_HEADER_HEIGHT` · 요일 줄 `SAGE_CAL_WEEKDAY_HEIGHT` · 날짜 칸 `SAGE_CAL_CELL_WIDTH` × `SAGE_CAL_CELL_HEIGHT`. 아래로 시작 · 종료 날짜 칸(읽기 전용, 종료일 전에는 종료 칸 `SageLineEdit` `Active`) · 안내 · 확인 · 취소. 고르기: 첫 클릭 시작일 · 두 번째 종료일(앞이면 서로 바꿈) · 세 번째 새로 시작, 시작일만 고르면 「시작일 + 1년 − 1일」 뒤와 「시작일 − 1년 + 1일」 앞 · 미래를 막는다(`SAGE_COLOR_TEXT_PLACEHOLDER`). 오늘 기준 10년 전 해의 1월 1일(`SAGE_CUSTOM_PERIOD_HISTORY_YEARS`) 앞은 늘 막고, 이전 달 버튼은 왼쪽 달이 그 달이면 멈춘다(화살표 `SAGE_COLOR_BORDER`, 다음 달 버튼과 같음 — 사용자 결정 2026-11-10). 왼쪽 달은 하한의 달보다 앞서지 않는다 — 종료일(시작일만 있으면 시작일)이 하한의 달이면 왼쪽 = 하한의 달 · 오른쪽 = 그다음 달로 연다(사용자 결정 2026-11-10, 근거: 같은 날 Claude Design 답 · 2차 규격 「9. 기간 · 시간 설정 팝업」). 종료일 전이거나 기간이 `SageSalesPeriodRange::isCustomRangeAllowed`에 맞지 않으면 확인 비활성. Esc · 바깥 클릭 = 취소(직전 알약 · 직전 기간, 다시 받지 않음), Enter = 확인. 「직접 지정」 알약을 누르면 저절로 열리고 직전 기간이 미리 선택된다 |
| 「오늘」 시각 팝업 | `SageHourRangePopup` — 폭 `SAGE_TIME_POPUP_WIDTH`(최소값), 줄 사이 `SAGE_TIME_POPUP_ROW_GAP`, 라벨 `SAGE_POPUP_LABEL_WIDTH`, 시작 · 종료 콤보 같은 폭(`SAGE_HOUR_COMBO_WIDTH` 이상), 「~」 `SAGE_TIME_POPUP_RANGE_MARK_WIDTH`. 시작 목록 00:00 ~ 23:00, 종료 목록 01:00 ~ 23:00 + 「현재 hh:mm」(현재 시 바로 뒤, 0시대면 맨 앞, 정각이면 「hh:00」과 둘 다), 현재 시 뒤 · 시작 이하 시각은 막힘. 시작을 종료 이후로 바꾸면 종료 = 시작 + 1시간(현재보다 늦으면 「현재」). 콤보 목록은 *QComboBox*(`style-scope.md`) — 항목 `SAGE_COMBO_ITEM_HEIGHT`, 최대 `SAGE_COMBO_MAX_VISIBLE_ITEMS`, 스크롤 위치 · 스크롤바는 Qt 기본 (답 규격 19) |
| 계산 기준 펼친 창 (T23) | `SageSalesBasisPopup` — 폭 `SAGE_BASIS_POPUP_WIDTH`(최소값, 테두리 포함 · 높이는 내용대로 126 · 로켓그로스 안내 줄이 보이면 162), 테두리 1px `SAGE_COLOR_BUTTON_BORDER` · 그림자 없음, 여백 위 `SAGE_BASIS_POPUP_PAD_TOP` · 좌우 `SAGE_POPUP_PADDING` · 아래 `SAGE_BASIS_POPUP_PAD_BOTTOM`. 칸마다 체크 상자(`SageCheckBox` `Popup`, 16) + `SAGE_POPUP_CHECK_TEXT_GAP` + 글(본문 14, 줄 `SAGE_BASIS_OPTION_HEIGHT`), 아래 설명(`SageLabel` `SecondaryCaption`, 줄 `SAGE_BASIS_NOTE_HEIGHT`, 왼쪽 `SAGE_BASIS_NOTE_INDENT`), 칸 사이 `SAGE_BASIS_OPTION_GAP`. 칸: 「취소 · 반품 차감」(설명 「끄면 취소 · 반품된 주문도 매출에 넣습니다」, 그 아래 `SAGE_BASIS_UNDEDUCTED_NOTE_GAP` 띄우고 안내 「쿠팡 로켓그로스 주문은 취소 · 반품을 알 수 없어」 / 「결제 금액 그대로 넣습니다」(줄바꿈 위치를 문구에 고정 — `design-values.md` `SAGE_BASIS_UNDEDUCTED_NOTE_LINE_COUNT` 행) — 설명과 같은 `SecondaryCaption` · 들여 씀 · 칸 위쪽 맞춤, 칸 높이 `SAGE_BASIS_NOTE_HEIGHT` × `SAGE_BASIS_UNDEDUCTED_NOTE_LINE_COUNT`, 경고색 없음. 취소 · 반품을 다 뺄 수 없는 몰이 있을 때만 보인다 — 컨트롤러 `SageDashboardController`가 요청을 시작할 때 몰 소스 `ISageMallSalesSource::canDeductAllRefunds`로 묻고, 그 결과 `hasRefundUndeductibleMall`이 바뀔 때만 `refundUndeductibleMallChanged(bool)`를 낸다. 창은 그 signal을 헤더 slot `SageHeaderPanel::setRefundUndeductedNoteVisible`에 연결하고 처음 값을 한 번 넘긴다(상태 글 `statusTextChanged` · 계산 기준 `setSalesBasis`와 같은 방식). 펼친 창을 열 때 적용, 쿠팡이 미연동이거나 데모면 숨김. 「취소 · 반품 차감」을 꺼도 그대로 둔다 — T23 Claude Design 답 2026-11-17 — 로켓그로스 6차 규격 23 · 24) · 「배송비 포함」(설명 `SageSalesFormatter::shippingFeeBasisNote` — 총매출 「결제 금액에 배송비를 더합니다」, 상품결제단가 「상품결제단가는 늘 배송비를 빼고 계산합니다」, 그 밖 「{지표}에는 적용되지 않습니다」). 지표에 적용되지 않는 칸(`SageSalesSummary::isRefundDeductibleMetric` · `isShippingFeeIncludableMetric`)은 막힘 — 체크 해제로 그리고 글 `SAGE_COLOR_TEXT_PLACEHOLDER`, 상자는 해제 상자 그대로(사용자 결정 2026-11-11 A). 누르는 즉시 다시 계산(`SageDashboardController::setSalesBasis` — 받은 데이터로, 다시 요청하지 않음), 확인 버튼 없음, 바깥 클릭 · Esc로 닫힘. 값은 지표를 바꿔도 그대로이고 `sageremy.ini` `[sales_basis]`의 `refund_deducted` · `shipping_fee_included`에 기억한다(없으면 차감 켬 · 배송비 끔). 여는 버튼은 *헤더*의 「계산 기준 버튼」 (Claude Design 5차 규격 21, 11-10 v3 :62 ~ :70) |
| 팝업 공통 | 팝업이 열린 채 다른 알약을 누르면 팝업만 닫고 취소한다(기간은 그대로) — 바깥 클릭과 같다 (답 규격 19 5) |
| 동기화 문구 | `SageLabel` `SecondaryCaption`. 받는 중 「처음 데이터를 받는 중…」 · 「기간 변경 — 다시 받는 중…」 · 「동기화 중…」, 끝나면 「마지막 동기화 yyyy.MM.dd hh:mm」, 받은 적 없으면 「마지막 동기화 없음」, 연동된 몰 0곳이면 「연동된 쇼핑몰 없음」 (답 규격 20 2) |
| 새로고침 버튼 | `SageButton` `Secondary` + 초기화 아이콘(`SAGE_ICON_RESET_*`), 최소 폭 `SAGE_LOGIN_DLG_BTN_WIDTH`, 폭 식은 `style-scope.md` *버튼 변형*. 받는 중에는 비활성 「새로고침 중」(글자 · 아이콘 `SAGE_COLOR_TEXT_PLACEHOLDER`), 연동 0곳이어도 켜 둔다. 새로고침 때 「오늘」의 「현재」 끝은 지금 시각으로 옮긴다(정각 종료는 그대로). 날짜가 바뀌었으면 「오늘」은 00:00 ~ 현재로, 최근 7 · 30일은 새 날 기준으로 다시 잡고 기간 변경처럼 값을 비우고 다시 받는다. 직접 지정은 범위가 그대로라 같은 날 새로고침과 같다 (사용자 결정 2026-10-08 · 2026-10-09, 답 규격 20) |
| 요약 줄 | `SageSalesKpiStrip` — 높이 `SAGE_KPI_STRIP_HEIGHT`, 합계 + 몰 4 = 5칸 균등, 칸 구분선 `SAGE_COLOR_LIST_GRID`, 칸 여백 `SAGE_KPI_CELL_PAD_Y` · `SAGE_KPI_CELL_PAD_X`. 칸 = 라벨 줄 · 숫자 줄(`SAGE_KPI_LINE_HEIGHT`, *요약 줄 숫자* 22px — 넘치면 *요약 수치* 17px, 그래도 잘리면 사용자에게 묻는다) · 증감 줄(*캡션 강조*, ▲ `SAGE_COLOR_TEXT` · ▼ `SAGE_COLOR_ERROR`), 몰 칸은 상태 배지(`SageMallStateStyle::badgeVariant`). 배지가 있는 몰 칸의 원인 줄(증감 줄 자리)은 짧은 원인만 보이고 넘치면 오른쪽 말줄임, 짧은 원인이 잘렸을 때만 마우스를 올리면 짧은 원인 전체를 툴팁으로 보인다(서버 응답 · 세부 · 요청은 넣지 않는다) — 원인 줄 자리에서만, 연동 오류 · 로켓그로스 오류일 때만(`SageSalesKpiStrip::toolTipAt`, T23 Claude Design 9차 — 규격 26. 7차 규격 23의 「전체 원인 툴팁」을 바꿈). 금액 · 인원은 전체 자리. 갱신 중 값 `SAGE_COLOR_SECONDARY_TEXT` + 「갱신 중」, 처음 받기는 배지만, 정상 0곳은 「—」 + 「정상 쇼핑몰 없음」. **합계 칸 제목 (T23)**: 「{합계 \| 전체} · n곳」(더할 수 있는 지표면 합계) 뒤 괄호에 합계에서 빠진 몰(데이터 없는 몰)을 적고, 라벨 폭(칸 폭 − `SAGE_KPI_CELL_PAD_X` × 2 — 합계 칸은 마커 · 태그가 없다)에 들어가는 첫 모양을 쓴다 — ① 이름 「합계 · 1곳 (스마트스토어 · 쿠팡 윙 · 마켓컬리 제외)」 → ② 상태별 개수 「합계 · 1곳 (1곳 미연동 · 2곳 미제공)」 → ③ 개수만 「합계 · 1곳 (3곳 제외)」 → ④ 괄호 생략 「합계 · 1곳」, ④도 넘치면 오른쪽 말줄임. ②의 순서는 `SAGE_SALES_EXCLUDED_STATE_ORDER`(미연동 → 미제공 → 불러오는 중 → 연동 오류 → 범위 없음), 상태 글은 배지와 같은 `SageSalesFormatter::mallStateLabel`, 0곳인 상태는 뺀다. 오류는 배지 글자대로 따로 센다 — 「1곳 연동 오류 · 1곳 로켓그로스 오류」, 순서 `SAGE_MALL_ERROR_KIND_ORDER`(연동 오류 → 로켓그로스 오류), 「오류」로 묶지 않는다(`SageMallSalesBoard::noDataErrorMallCount`, T23 Claude Design 답 2026-11-17 — 로켓그로스 6차 규격 23 · 24). 후보는 core `SageSalesFormatter::totalLabelForms`(상태별 개수 `SageMallSalesBoard::noDataMallCount`)가 만들고, 고르기는 요약 줄이 그릴 때 `QFontMetrics`로 한다 — 창 크기가 바뀌면 다시 고른다. 제외 몰이 없거나 데이터 몰이 0곳이면 머리글만. 칸 안쪽 폭은 디자인 201(1440 창) · 158(최소 창) = floor((contentW − 6) ÷ 5) − 32(`DashboardScreenB3.dc.html` 11-10 :737 `cellInner`, contentW 1171 · 960)이고, 앱은 Qt 레이아웃이 요약 줄 안쪽 (contentW − 2)를 5칸에 늘림 비율대로 나눌 때 칸마다 누적 몫을 반올림해 합계 칸이 234 · 192가 되어 안쪽 202 · 160이다 — 합계 칸이 몫보다 1px 더 받는 것은 이 두 창 폭의 나머지 때문이고 늘 그렇지는 않다. 후보 글자 폭 ① 약 236 · ② 약 167 · ③ 약 98은 Claude Design의 추정이고(11-10 v3 :77, `labelW` :515), 앱은 `QFontMetrics`로 잰 실제 폭으로 판단한다(Windows offscreen 실측 ① 231 · ② 166 · ③ 97 · ④ 46). 라벨 폭 · 후보 폭은 `SageSalesKpiStripTest::totalLabelMatchesDesignAtWindowWidths`의 고정값 · 로그가 출처다. 디자인 그림 5d(1440 창) = ② · 5e(최소 창) = ③. 몰별 상세 표 안내는 줄이지 않고 이름 그대로 쓴다 (Claude Design 5차 규격 22 — 11-10 v3 :75 · :76 · :78, `DashboardScreenB3.dc.html` 11-10 :737 `cellInner` · :747 ~ :756 · `labelW` :515) |
| 추이 차트 카드 | `SageSalesTrendCard`(제목 줄 `SAGE_CARD_HEADER_HEIGHT`, 제목 줄 오른쪽에 범례) + `SageSalesTrendChart` — 최소 높이 `SAGE_CHART_MIN_HEIGHT`. 그림 영역 = 왼쪽 Y축 칸(`SAGE_CHART_AXIS_WIDTH` 이상) · 위 `SAGE_CHART_TOP_PAD` · 아래 X축 `SAGE_CHART_X_AXIS_HEIGHT` · 오른쪽 선 끝 라벨 칸(`SAGE_CHART_LABEL_WIDTH` 이상, 라벨이 겹치면 `SAGE_CHART_LABEL_MIN_GAP`만큼 벌리고 끌어낸 선). 몰 4곳을 같은 축에, 시리즈 색 · 선 · 마커는 아래 *시리즈*. X축: 「오늘」은 시간대별, 그 밖은 일별. 마커는 7칸 이하면 모든 점, 아니면 끝점만. Y축 눈금은 금액만 억/만 단위, 전환율 %. 정상 아닌 몰: 마커 `SAGE_COLOR_SERIES_INACTIVE` · 범례 선 `SAGE_COLOR_LEGEND_LINE_INACTIVE`. 갱신 중 선 `SAGE_COLOR_SERIES_REFRESHING`. 빈 상태(처음 받기 · 정상 0곳 · 빈 범위)는 축 없이 가운데 안내만 — 처음 받기는 「데이터를 받는 중입니다 · n / m곳 완료」 + 진행 막대 `SAGE_CHART_EMPTY_PROGRESS_WIDTH` × `SAGE_STATUS_CARD_PROGRESS_HEIGHT`. 모든 값 0이면 눈금 「0」 하나 (답 규격 18) |
| 차트 범례 | `SageSalesChartLegend` — 제목 줄 오른쪽(오른쪽 여백 `SAGE_CARD_PADDING`). 항목 = 선 칸 `SAGE_CHART_LEGEND_LINE_WIDTH` × `SAGE_CHART_LEGEND_LINE_HEIGHT`(가운데 마커) + `SAGE_CHART_LEGEND_TEXT_GAP` + 글자(캡션), 항목 사이 `SAGE_CHART_LEGEND_GAP`. **전체 모양**: 정상 = 몰 이름, 갱신 중 = 「몰 이름 · 갱신 중」, 그 밖 = 「몰 이름 · 상태」. **줄인 모양**: 제목 indent + 제목 글자 + `SAGE_CHART_LEGEND_TITLE_GAP` + 전체 범례 폭 + 오른쪽 여백이 제목 줄 폭(카드 테두리 안쪽)보다 크면 4개 항목 모두 상태 글자(「갱신 중」 포함)를 빼고 모양 · 이름만 — 섞지 않는다. 같으면 전체 모양. 카드 폭 · 상태 · 제목이 바뀔 때 다시 고른다. 선 · 마커 · 글자색은 두 모양이 같다. 줄인 모양에서 상태 글자가 빠진 항목(정상이 아닌 항목 — 갱신 중 포함)에 마우스를 올리면 「몰 이름 · 상태」 툴팁(Qt 기본 `QToolTip` 모양 — 차트 툴팁 `SageSalesChartTooltip`과 다르다). 줄인 모양의 정상 항목 · 항목 사이, 전체 모양은 툴팁 없음. 범례 accessible name은 두 모양 모두 모든 항목의 「몰 이름 · 상태」(정상은 이름)를 「, 」(`SAGE_SALES_LEGEND_ACCESSIBLE_SEPARATOR`)로 이은 글 (Claude Design 답 2026-11-10, 툴팁 · accessible name 방식은 사용자 결정 2026-11-10) |
| 차트 툴팁 | `SageSalesChartTooltip` — 마우스에서 가장 가까운 점에 세로 안내선 1px `SAGE_COLOR_TEXT_MUTED` · 마커 `SAGE_CHART_HOVER_MARKER_SIZE` + 흰 테두리 `SAGE_ICON_STROKE`. 툴팁은 안내선 오른쪽 `SAGE_CHART_TOOLTIP_OFFSET`(넘치면 왼쪽), 폭 `SAGE_CHART_TOOLTIP_WIDTH` 이상, 높이 141(테두리 포함), 테두리 `SAGE_COLOR_CHART_TOOLTIP_BORDER`. 몰은 값 큰 순서, 정상 아닌 몰은 맨 아래에 상태 글자. 카드 밖 · 창 안으로 넘쳐도 된다 — 최상위 창의 자식 위젯(`coding-design/references/ui-composition.md` 소유 규칙 예외) |
| 비교 카드 | `SageMallCompareCard` — 안쪽 폭 `SAGE_COMPARE_CARD_WIDTH`(바깥 322), 제목 줄 「쇼핑몰 비교」 + 「{기간} · {합계 \| 기간 평균} · 단위 {원 \| 명 \| %}」. 몰 4곳을 순위대로 막대 + 기준선(전체 값, 위아래 `SAGE_COMPARE_REF_OVERHANG` 넘침) + 기준선 안내 줄. 행 값은 전체 자리 · 단위 없음. **일반 배치**: 행 = 제목 줄 · 막대, 행 사이 `SAGE_COMPARE_ROW_GAP` 고정, 묶음은 세로 가운데(남는 1px는 위). **한 줄 배치**: 일반 배치 안쪽 높이가 160(기준선 있으면 184)보다 낮을 때 — 행 `SAGE_COMPARE_COMPACT_ROW_HEIGHT`, 행 사이 `SAGE_COMPARE_COMPACT_ROW_GAP`, 위아래 여백 `SAGE_COMPARE_COMPACT_PAD_V`, 이름 칸 · 값 칸은 네 줄 공통 폭(`SAGE_COMPARE_NAME_WIDTH` · `SAGE_COMPARE_VALUE_WIDTH` 이상), 막대 칸이 `SAGE_COMPARE_BAR_MIN_WIDTH`보다 좁으면 네 줄 모두 막대와 기준선 안내 줄을 숨긴다. 갱신 중 막대 `SAGE_COLOR_COMPARE_BAR_REFRESHING`, 처음 받기 「—」 (답 규격 17) |
| 몰별 상세 표 | `SageMallSalesTablePanel` — `SageTitledCard`(제목 「쇼핑몰별 상세」 + 안내, 사이 `SAGE_DASH_TABLE_HEADER_GAP`) 안에 `SageTableView` + 합계 줄 `SageTableTotalBar`. 높이 251 = 테두리 2 + 제목 줄 38 + 헤더 36 + 행 34 × 4 + 합계 줄 40 − 1 — 합계 줄 위 선이 마지막 행 아래선과 겹친다(`setFooterLineOverlap`). 열: 순위 `SAGE_DASH_RANK_WIDTH` · 쇼핑몰 `SAGE_DASH_MALL_WIDTH`(남는 폭) · 값 `SAGE_DASH_VALUE_WIDTH` · 비중(더할 수 있는 지표 — `SageSalesSummary::isAdditiveMetric`) / 전체 대비(그 밖) `SAGE_DASH_SHARE_WIDTH` · 이전 기간 `SAGE_DASH_VALUE_WIDTH` · 증감 · 상태 `SAGE_DASH_DELTA_WIDTH`. 헤더 · 합계 줄 SemiBold. 연동 오류 · 미연동 행은 값 ~ 증감 네 열을 합친 안내 칸(원인 — 짧은 원인 한 줄, 최대 폭 `SAGE_DASH_MESSAGE_CAUSE_MAX_WIDTH` 160 · 넘치면 오른쪽 말줄임(`SageMallSalesTableDelegate::elidedCause`), 짧은 원인이 160에서 잘렸을 때만 마우스를 올리면 짧은 원인 전체를 툴팁으로 — 후보는 model `Qt::ToolTipRole`(오류 행만, 짧은 원인), 잘렸는지는 delegate가 그릴 때와 같은 폭으로 판단(`SageMallSalesTableDelegate::causeToolTip` · `helpEvent`), 서버 응답 · 세부 · 요청은 넣지 않는다, 아래 *몰 상태*, 규격 26 — + 마지막 성공 / `.ini` 실제 경로 가운데 말줄임 + 「폴더 열기」 `Ghost` → 그 폴더를 연다). 연동 오류 · 로켓그로스 오류 행은 「폴더 열기」와 같은 자리 · 모양의 `Ghost` 「자세히」(최소 `SAGE_STATUS_CARD_ACTION_WIDTH` 80)를 두고, 누르면 그 몰을 고른 채 *오류 상세 창*을 연다 — delegate signal `errorDetailRequested(몰)` → 표 패널 `errorDetailRequested` → 대시보드 패널 `SageDashboardPanel::showErrorDetail` (T23 Claude Design 8차 규격 26). 로켓그로스 오류 행은 원인(SemiBold 빨강, 짧은 원인) 뒤 설명을 사유부터 쓰고, 원인 폭을 「실제 폭과 160 중 작은 값」으로 잡아 남은 폭에 들어가는 첫 모양을 고른다 — 안내 칸 550이면 설명 자리는 550 − 칸 여백 12 − 160 − `SAGE_DASH_MESSAGE_GAP` 8 − 「자세히」(8 + 80) = 282 이상 (T23 Claude Design 8차 규격 26. 7차 규격 23의 370은 「자세히」 전) — ① 「로켓그로스 주문을 받지 못해 쿠팡 전체를 뺐습니다 · 마지막 성공 {MM.dd HH:mm} · 새로고침하면 다시 요청합니다」 ② 「… 뺐습니다 · 마지막 성공 {시각}」 ③ 「로켓그로스 주문을 받지 못해 쿠팡 전체를 뺐습니다」 ④ ③의 오른쪽 말줄임, 마지막 성공이 없으면 ① 「… 뺐습니다 · 새로고침하면 다시 요청합니다」 ② 「… 뺐습니다」(넘치면 오른쪽 말줄임 — ②는 가정: 규격 26의 마지막 단계 「사유만」을 마지막 성공이 없을 때도 적용). 연동 오류 행(시각이 앞)은 ① 「마지막 성공 {MM.dd HH:mm} · 새로고침하면 다시 요청합니다」 ② 「마지막 성공 {시각}」, 마지막 성공이 없으면 「새로고침하면 다시 요청합니다」 — 빠진 내용은 오류 상세 창에 있다(규격 26). 후보는 model(`SageMallSalesRole::DetailForms`)이 만들고 고르기는 delegate(`SageMallSalesTableDelegate::elidedDetail`)가 `QFontMetrics`로 한다 (T23 Claude Design 답 2026-11-17 — 로켓그로스 6차 규격 23 · 24, 8차 규격 26). 제목 줄 안내 끝에 「쿠팡 로켓그로스 몫은 취소 · 반품 차감 전 금액」을 「 · 」로 잇는다(다른 안내가 없으면 그것만) — 「취소 · 반품 차감」이 켜져 있고(그 지표에 적용될 때) 취소 · 반품을 다 뺄 수 없는 몰(`SageMallSalesStatusDto::m_canDeductAllRefunds`)에 데이터가 있을 때만. 쿠팡이 빠졌거나(연동 오류 · 로켓그로스 오류 · 미연동) 데모면 숨김 (`SageMallSalesTableModel::noteText`, 같은 답). 행 선택 없음, 마우스 올림 색만. 합계 줄은 정상 0곳이면 「합계 · 0곳」 |
| 상태 표시줄 문구 | 모양은 *메인 창*의 상태 표시줄. 분모 = 연동된 몰 수(미연동만 뺌), 분자 = 마지막 요청이 성공한 몰. 받는 중 「{처음 데이터를 받는 중 \| 기간을 바꿔 다시 받는 중 \| 동기화 중} — n / m곳 완료」, 끝나면 「동기화 완료 n / m곳 · 날짜 시각」 + 오류가 1곳이면 「 · {몰} {연동 오류 \| 로켓그로스 오류} — {짧은 원인}」, 2곳 이상이면 「 · {n}곳 오류 ({몰} {오류 종류} · {몰} {오류 종류} · …)」(몰 순서대로, 원인은 넣지 않는다 — `SAGE_UI_SALES_SYNC_ERRORS_FORMAT` · `SAGE_UI_SALES_SYNC_ERROR_MALL_FORMAT`). 서버 응답 · 세부 · 요청은 어느 쪽에도 넣지 않는다. 상태 글자는 `SageSalesFormatter::mallErrorLabel`, 조립은 `SageDashboardController::errorStatusText` — 아래 *몰 상태*. 한 줄 전체를 보이고 넘치면 *메인 창*의 상태 표시줄대로 오른쪽 말줄임 · 잘렸을 때 툴팁 (T23 Claude Design 9차 — 규격 26. 7차 규격 23의 「짧은 원인 · 서버 응답: …」을 바꿈) + 미연동 몰마다 「 · {몰} 미연동 — sageremy.ini에 연동 정보 필요」. 연동 0곳이면 「연동된 쇼핑몰 없음 — sageremy.ini에 연동 정보 필요」, 「오늘」 빈 범위면 「오늘 hh:00 ~ hh:00 · 범위가 비어 있어 요청하지 않음」 — 우선순위 연동 0곳 → 빈 범위 → 몰별 상태 (답 규격 20) |
| 몰 상태 | 미연동(`.ini`에 연동 정보 없음, 요청 안 함) → 범위 없음(「오늘」 빈 범위) → 미제공(그 몰 API에 지표 없음 — 한 번 응답을 받은 뒤에만 안다) → 연동 오류 · 불러오는 중 · 갱신 중 · 정상 순서로 판정한다 (`SageDashboardController::displayState`, 답 규격 20). 배지 변형은 `widgets.md`의 `SageBadge` 행. 오류는 상태 하나(`SageMallSalesState::Error`)에 오류 종류(`SageMallErrorKind`)를 따로 싣는다 — 쿠팡 발주서는 받았지만 로켓그로스 주문을 받지 못하면 쿠팡 전체를 빼고 「로켓그로스 오류」, 그 밖은 「연동 오류」. 글자가 나오는 곳(요약 줄 배지 · 범례 · 비교 카드 · 상세 표 상태 열 · 상태 표시줄 · 차트 툴팁 · 합계 칸 제목)이 모두 같고 색 · 배지 모양은 연동 오류와 같은 빨강 `SAGE_COLOR_ERROR` (T23 Claude Design 답 2026-11-17 — 로켓그로스 6차 규격 23 · 24). **원인 · 세부 · 요청 · 서버 응답 네 값을 따로 들고 다닌다** — 몰 소스는 실패를 `SageMallFetchErrorDto`(종류 · 짧은 원인 「인증 만료 (HTTP 401)」 · 세부 — 「Key=… Value=…」 · 「Mall=…」 · 「OrderId=…」 같은 진단 값 · 요청 — 쿠팡 발주서 · 로켓그로스의 「발주서 status=… createdAtFrom=… · N쪽」 · 서버 응답 — HTTP 실패 · 토큰 응답에 `access_token`이 없을 때 · 응답을 읽을 수 없을 때의 본문 앞 300자, 키 · 토큰 · 서명 값은 「****」로 가림 — `coding-design/references/threads-and-db.md` *실패 출력*)로 돌려주고, 컨트롤러가 상태 DTO(`SageMallSalesStatusDto::m_errorCause` · `m_errorDetail` · `m_errorRequest` · `m_errorServerResponse`)에 따로 싣는다. 세부는 문자열을 나중에 잘라 만들지 않고 원인을 만드는 자리에서 원인 문구와 따로 담는다(T23 Claude Design 9차). 합친 문자열을 「 · 」에서 잘라내지 않는다 — 서버 응답 안에 「 · 」가 섞일 수 있다. 보이는 곳: 상세 표 안내 칸 · 요약 줄 원인 줄 · 비교 카드 상태 글 · 상태 표시줄(오류 1곳일 때) = 짧은 원인만, 상세 표 · 요약 줄은 짧은 원인이 잘렸을 때만 짧은 원인 전체를 툴팁으로(규격 26). 세부 · 요청 · 서버 응답은 대시보드 화면에 보이지 않고 아래 *오류 상세 창*(규격 25)에만 보인다. 연결 확인 창 = 지금처럼 여러 줄(「짧은 원인 세부」 + 빈 줄 + 「서버 응답: …」, `SageMallHttp::detailMessage`), 연결 확인 창 · 측정 파일 · 로그의 한 줄 글은 원인 + 공백 + 세부(`mallErrorLine`)로 이어 이전과 같은 글이다. 짧은 원인에 남은 줄바꿈(CAFE24 「연동 정보를 저장하지 못했습니다.」 + 빈 줄 + 「사유: …」)만 컨트롤러가 `statuses()` · `statusText()`로 내보낼 때 `SageSalesFormatter::singleLineCause`로 한 줄로 바꾼다(줄마다 앞뒤 · 연속 공백 정리 후 「 · 」로 이음) — 화면 클래스는 따로 바꾸지 않는다. 세부 · 요청 · 서버 응답은 줄바꿈 · 공백까지 원문 그대로 둔다(규격 25 「원문 그대로, 줄바꿈 유지」, `coding-design/references/threads-and-db.md` *실패 출력*, 리뷰 3회차 R1). **원인은 어디서나 평문으로 보인다** — 상태 표시줄 `SageElidedLabel`은 `Qt::PlainText`, 툴팁(상세 표 `Qt::ToolTipRole` · 요약 줄 원인 줄 · 상태 표시줄)은 글을 HTML 이스케이프해 `SAGE_TOOL_TIP_PLAIN_TEXT_FORMAT`(`<p style='white-space:pre'>%1</p>`)으로 감싼다. Qt 툴팁은 HTML처럼 보이는 글을 리치 텍스트로 그리고, 리치 텍스트 툴팁은 `white-space:pre`가 없으면 자동 줄바꿈한다(Qt `QToolTip` 문서) (리뷰 R1, `fix/t23-error-cause-split`). 툴팁 글은 짧은 원인이나 상태 표시줄 글뿐이다 — 서버 응답(최대 300자)은 툴팁에 넣지 않는다 (리뷰 2회차: 서버 응답까지 넣은 툴팁이 2121 ~ 7003px로 화면 밖으로 나갔다. 실측 — Pretendard 14px에서 72자 글이 566px). 차트 툴팁의 상태 줄은 상태 글자만 보여 원인이 없다 (T23 Claude Design 7차 답 2026-11-18 — 규격 23. 그 전에는 「서버 응답」까지 한 문자열로 이어 한 줄로 보였다 — 사용자 결정 2026-11-17 D4, `fix/t23-mall-response-guards`) |

### 시리즈

| 몰 | 색 | 선 · 마커 |
|---|---|---|
| 스마트스토어 | `SAGE_COLOR_SERIES_NAVER` | 실선 `SAGE_CHART_LINE_WIDTH` · ● |
| 쿠팡 윙 | `SAGE_COLOR_SERIES_COUPANG` | 실선 · ■ |
| CAFE24 | `SAGE_COLOR_SERIES_CAFE24` | 파선 `SAGE_CHART_CAFE24_DASH_LENGTH` / `SAGE_CHART_CAFE24_DASH_GAP` · ▲ |
| 마켓컬리 | `SAGE_COLOR_SERIES_KURLY` | 점선 `SAGE_CHART_KURLY_DASH_LENGTH` / `SAGE_CHART_KURLY_DASH_GAP` · ◆ |

색 · 선 · 마커는 `SageSeriesMarker` 한 곳이 정한다 — 요약 줄 · 비교 카드 · 범례 · 툴팁 · 표가 같은 모양을 쓴다.

## 오류 상세 창 (T23)

대시보드 `SageMallErrorDetailDlg`(`SageFramelessDlg` 기반, `ui/dialogs/`). 디자인은 Claude Design 8차 규격 25 · 26과 9차 「세부 (9차, 8e)」(사본 `D:\ClaudeWork\SageRemy\scratch\design9\project\`), 값은 `design-values.md` *T23 오류 상세 창 · 들어가는 곳 값*. 여는 곳은 *대시보드*의 몰별 상세 표 「자세히」(그 몰을 고름)와 *메인 창* 상태 표시줄 「오류 자세히」(첫 오류 몰을 고름) — 둘 다 대시보드 패널 `SageDashboardPanel::showErrorDetail(몰)`이 연다. 컨트롤러의 오류 몰 목록(`SageDashboardController::errorStatuses` — 상태가 `SageMallSalesState::Error`인 몰, 몰 순서)을 연 시점에 사본으로 받는다 — 창이 열린 동안 새로고침으로 상태가 바뀌어도 창은 연 시점의 내용을 보인다(모달, 디자인에 없는 동작이라 메인 세션 지시대로).

| 항목 | 규격 |
|---|---|
| 창 | `SAGE_ERROR_DETAIL_DLG_WIDTH` × `SAGE_ERROR_DETAIL_DLG_HEIGHT` 고정(`setFixedSize`) 모달, 위치는 Qt 기본(부모 창 가운데). 캡션 바는 연결 확인 창과 같은 `SageDialogCaptionBar` — 제목 「오류 상세 · n곳」(`SAGE_UI_ERROR_DETAIL_TITLE_FORMAT`, n = 오류 몰 수). 디자인 그림의 캡션 높이 36 · 제목 13은 따르지 않고 기존 캡션 바(`SAGE_DLG_CAPTION_HEIGHT` 40 · *본문 강조* 14)를 쓴다 — 규격 25 「연결 확인 창과 같은 사용자 정의 캡션 바」. Esc · 「닫기」 · 캡션 X로 닫힌다. 「닫기」가 기본 버튼(Enter) |
| 왼쪽 목록 | `SageMallErrorList`(`widgets.md`) — 폭 `SAGE_ERROR_DETAIL_LIST_WIDTH`(오른쪽 선 1px `SAGE_COLOR_LIST_GRID` 포함), 면 `SAGE_COLOR_LIST_ROW_ALT`, 위아래 여백 `SAGE_ERROR_DETAIL_LIST_PAD_Y`. 오류 몰만 몰 순서대로, 1곳이어도 둔다. 줄 `SAGE_ERROR_DETAIL_ITEM_HEIGHT` = 왼쪽 `SAGE_ERROR_DETAIL_ITEM_PAD_LEFT` + 마커(`SageSeriesMarker`, 칸 `SAGE_MALL_MARKER_BOX_SIZE` · 지름 `SAGE_CHART_MARKER_SIZE` · 시리즈 색) + `SAGE_MALL_MARKER_TEXT_GAP` + 글 묶음(몰 짧은 이름 본문 14 · 줄 `SAGE_ERROR_DETAIL_NAME_LINE_HEIGHT` / 사이 `SAGE_ERROR_DETAIL_ITEM_LINE_GAP` / 오류 종류 캡션 12 `SAGE_COLOR_ERROR` · 줄 `SAGE_ERROR_DETAIL_KIND_LINE_HEIGHT`, 세로 가운데) + 오른쪽 `SAGE_ERROR_DETAIL_ITEM_PAD_RIGHT`, 이름은 넘치면 오른쪽 말줄임. 고른 줄 = 면 `SAGE_COLOR_LIST_HEADER` + 왼쪽 막대 `SAGE_SELECTION_ACCENT_WIDTH` `SAGE_COLOR_PRIMARY` + 이름 *본문 강조*(사이드바 선택과 같은 모양). 누르거나 키보드 포커스를 받은 채 위 · 아래 키로 고른다(목록 끝에서는 멈춤). hover · 포커스 표시 없음 |
| 오른쪽 상세 | `SageMallErrorDetailPanel`(`ui/panels/`) — 여백 위아래 `SAGE_ERROR_DETAIL_PAD_Y` · 좌우 `SAGE_ERROR_DETAIL_PAD_X`, 덩어리 사이 `SAGE_ERROR_DETAIL_BLOCK_GAP`. ① 제목 줄(높이 `SAGE_ERROR_DETAIL_TITLE_HEIGHT`, 사이 `SAGE_ERROR_DETAIL_TITLE_GAP`): 몰 이름(`SageSalesFormatter::mallName`, `SageLabel` `Heading` 15 SemiBold) + 오류 배지(`SageBadge`, 요약 칸 배지와 같음 — 글은 `mallStateLabel`) + 오른쪽 「발생 MM.dd HH:mm」(`SecondaryCaption`, 시각이 없으면 숨김). ② 항목 표: 라벨 열 `SAGE_ERROR_DETAIL_LABEL_WIDTH` 이상(`SecondaryCaption`), 줄 사이 `SAGE_ERROR_DETAIL_ROW_GAP` — 「원인」 짧은 원인(`SageWrappedText` `Cause` — 본문 14 · 줄 `SAGE_ERROR_DETAIL_CAUSE_LINE_HEIGHT` · 최대 `SAGE_ERROR_DETAIL_CAUSE_MAX_LINES`줄) → 「세부」(`Code` — 고정폭 12 · 줄 `SAGE_ERROR_DETAIL_LINE_HEIGHT` · `SAGE_COLOR_TEXT_MUTED` · 띄어쓰기에서 줄바꿈, 긴 값은 어디서든, 줄 수 제한 없음) → 「요청」(쿠팡 발주서 · 로켓그로스만, 세부와 같은 모양) → 「마지막 성공」(`MutedCaption` · 줄 18). 없는 항목은 줄째 뺀다(라벨 · 값을 숨기고 그 줄 사이도 없음). ③ 「서버 응답」 라벨(`SecondaryCaption`, 줄 `SAGE_ERROR_DETAIL_SERVER_LABEL_HEIGHT`) 아래 `SAGE_ERROR_DETAIL_SERVER_GAP`에 남은 높이를 다 쓰는 `SageRawTextView`(`widgets.md`) — 원문 그대로 · 줄바꿈 유지 · 넘치면 세로 스크롤 · 글을 골라 복사. 비었으면 「서버가 응답 내용을 보내지 않았습니다.」(`SAGE_UI_ERROR_DETAIL_NO_SERVER_RESPONSE` 한 곳 — 문구를 사용자에게 다시 확인 중) 본문 14 `SAGE_COLOR_SECONDARY_TEXT`. 세부가 늘어나면 서버 응답 상자가 준다. 단 상자는 최소 높이(`QTextEdit` 최소 크기 72, 실측)에서 멈추고, 그보다 넘치면 세부 줄이 잘린다 — 실측(Windows offscreen, 2026-11-18): 세부 2줄이면 상자 111 · 세부 36(다 보임), 세부 5줄부터 상자 72에서 멈추고 세부 칸이 75(약 4줄)로 눌려 나머지 줄이 안 보인다(10 · 14 · 20줄 모두 같음). 디자인 마크업도 항목 표가 `flex:none`이라 같은 경우 상자가 0까지 줄어드는 배치라, 처리 방법은 디자인 확인 대기. 확인 테스트 `SageMallErrorDetailDlgTest::longDetailShrinksServerResponseBox` |
| 아래 줄 | 높이 `SAGE_ERROR_DETAIL_FOOTER_HEIGHT`, 위 1px `SAGE_COLOR_LIST_GRID`(`QFrame::HLine`을 `SageSurface` `DialogBody`가 감싼다), 좌우 `SAGE_ERROR_DETAIL_FOOTER_PAD_X`, 사이 `SAGE_ERROR_DETAIL_FOOTER_GAP`. 왼쪽 안내 「문의할 때 「오류 내용 복사」로 복사한 내용을 붙여 보내 주세요.」(`SageElidedLabel` `SecondaryCaption`, 넘치면 말줄임), 오른쪽 `Secondary` 「오류 내용 복사」 · `Primary` 「닫기」(각 최소 `SAGE_LOGIN_DLG_BTN_WIDTH`). 복사하면 버튼 글이 `SAGE_ERROR_DETAIL_COPIED_FEEDBACK_MS`(2초) 동안 「복사했습니다」 |
| 복사 글 | 고른 몰과 상관없이 오류 몰 전부를 일반 글로 클립보드에 — 조립은 core `SageSalesFormatter::errorReportText`. 디자인 `copyText` 코드대로 덩어리를 빈 줄(「

」)로 잇는다: 「SageRemy 오류 상세 · yyyy.MM.dd HH:mm · 버전 x.y.z」(앱 이름 `SAGE_UI_APP_TITLE`, 시각은 디자인 copyText의 `syncTime`대로 컨트롤러의 마지막 동기화 시각 — `SageDashboardController::errorReportTime`, `SageSalesFormatter::dateTimeLabel`. 처음 받는 중에 실패한 몰의 표 「자세히」로 열면 아직 동기화 시각이 없어 컨트롤러 시계의 지금(`currentDateTime`, 테스트는 `setFixedNow`)을 쓴다(디자인은 받는 중에 상태 표시줄 링크만 숨기고 표 「자세히」는 늘 둔다). 다시 받는 중에 열면 직전 동기화 시각이다, 버전 `QCoreApplication::applicationVersion()`) / 「기간: {기간 줄 캡션}」(`SageSalesFormatter::periodCaption` — 디자인 `rangeText`) / 몰마다 「[{몰 이름}] {오류 종류}」 · 「원인: …」 · 「세부: …」(있으면) · 「요청: …」(있으면) · 「마지막 성공: MM.dd HH:mm」(있으면 — 디자인은 늘 있음) · 「서버 응답:」 · 원문(없으면 「(없음)」)을 줄바꿈으로. 키 · 토큰 · 서명 값은 몰 소스가 이미 「****」로 가린 값이다 |
| 발생 시각 | 그 몰 받기가 실패로 끝나 컨트롤러가 결과를 받은 시각(`SageMallSalesStatusDto::m_errorTime` — 컨트롤러가 `applyFetchResult` · 주문 경로 변경 실패 때 기록, 다시 요청하면 지움). 표기는 마지막 성공과 같은 `SageSalesFormatter::shortDateTimeLabel`(MM.dd HH:mm) |

## 탭 (T13)

워크플로 작업 영역(`SageWorkspacePanel` — 탭 줄 · 입력 · 결과 · 실행 기록 패널)은 **삭제됨 (T21 PR7)**. 탭 모양은 `SageStyle`이 그리므로 규격만 남긴다 — 지금 `QTabBar`를 쓰는 화면은 없다.

| 항목 | 규격 |
|---|---|
| 탭 | `QTabBar` — 그리기는 `style-scope.md`. 높이 `SAGE_TAB_HEIGHT`(아래 1px `SAGE_COLOR_BORDER` 포함). **모든 탭 같은 폭** = 가장 긴 라벨을 *본문 강조*로 잰 폭 + 좌우 `SAGE_TAB_PAD_X` (SageSDI `TCS_FIXEDWIDTH`, 여백은 사용자 결정 2026-09-28). 선택이 바뀌어도 폭이 흔들리지 않는다 |
| 인디케이터 | 선택 탭 아래 `SAGE_TAB_INDICATOR_HEIGHT` `SAGE_COLOR_PRIMARY`. SageSDI는 줄 아래선 위에 겹쳐 그리지만, SageRemy는 아래선이 별도 위젯이라 인디케이터가 아래선 바로 위에 온다 (1px 차이) |

## 입력 패널 (T13)

**삭제됨 (T21 PR7)** — `SageWorkflowInputPanel`과 그 전용 값(`SAGE_FORM_LABEL_WIDTH` · `SAGE_BUTTON_WIDTH` · `SAGE_CO_COMPANY_EDIT_MIN_WIDTH` · `SAGE_ACTION_GAP` · `SAGE_CARD_ACTION_BUTTON_HEIGHT` · `SAGE_INPUT_RESET_WIDTH`)을 지웠다. 파일 드롭(`SageFileDropFilter`)도 함께 지웠다.

## 상태 카드 (T14)

`SageStatusCard` — **쓰는 곳 없음 — 재사용 후보로 남김 (2026-11-09)**. 이 카드를 쓰던 실행 흐름(입력 패널 · 작업 영역)은 삭제됨 (T21 PR7).

| 항목 | 규격 |
|---|---|
| 카드 | `SageStatusCard` — 높이 `SAGE_STATUS_CARD_HEIGHT` 고정 |
| 상태 4개 | 대기 · 처리 중 · 완료 · 실패 — 면 · 테두리 · 점 · 아이콘 · 글자색은 `docs/decisions/sageremy-ui/sagesdi-ui-analysis.md` §4.7과 `design-values.md` *상태 카드* |
| 줄 높이 | 제목 `SAGE_STATUS_CARD_TITLE_LINE_HEIGHT` · 상세 `SAGE_STATUS_CARD_DETAIL_LINE_HEIGHT` · 진행 막대 `SAGE_STATUS_CARD_PROGRESS_HEIGHT` |
| 액션 칸 | 「폴더 열기」 — `SAGE_STATUS_CARD_ACTION_WIDTH`는 최소값. 진행률 `%` 글자 칸 `SAGE_PROGRESS_TEXT_WIDTH`도 최소값 |
| 저장 경로 | 넘치면 말줄임 (`widgets.md` *경로 말줄임*) |

## 표 (T15 · T16)

결과 표(`SageResultTablePanel`) · 실행 기록(`SageWorkflowHistoryPanel`)은 **삭제됨 (T21 PR7)** — 결과 · 기록 열 폭(`SAGE_RESULT_*_WIDTH` · `SAGE_HISTORY_*_WIDTH`), 선택 행 왼쪽 바(`SAGE_LIST_SELECTION_ACCENT_WIDTH`), 표 최소 높이(`SAGE_RESULT_MIN_HEIGHT`)도 지웠다. 아래는 남은 표(`SageTableView` — 지금은 몰별 상세 표 `SageMallSalesTablePanel`)와 남긴 위젯의 규격이다.

| 항목 | 규격 |
|---|---|
| 행 | 높이 `SAGE_LIST_ROW_HEIGHT` 고정, 가로선 `SAGE_LIST_GRID_THICKNESS` `SAGE_COLOR_LIST_GRID`, 셀 여백 `SAGE_LIST_CELL_LEFT_PAD` · `SAGE_LIST_CELL_RIGHT_PAD`. 두 줄 셀 없음 |
| 헤더 | `style-scope.md` *QHeaderView* |
| 마우스를 올린 행 | 행 전체 면 `SAGE_COLOR_LIST_ROW_HOVER` (`#F8F1E6` — 흰색과 선택 행 색의 중간). **SageSDI에는 없다** — T15 세 OS 스크린샷과 후보 3개를 보고 사용자 결정 (2026-10-01) |
| 열 폭 | 고정 열은 정의 폭, 늘어나는 열은 남는 폭 — 정의 폭보다 작아지면 모든 열을 정의 폭으로 두고 가로 스크롤 (SageSDI와 같다, `coding-design/references/model-view.md` 예외, 사용자 결정 2026-10-01, `SageTableView::setColumnSpecs`) |
| 늘어나는 열이 둘 이상 | 정의 폭 비율로 나누고 마지막 늘어나는 열이 나머지를 받는다 (`DistributeColumnWidths` 그대로) |
| 배지 열 | 높이 `SAGE_LIST_BADGE_HEIGHT`, 좌우 여백 `SAGE_LIST_BADGE_PAD_X`, 반경 `SAGE_LIST_BADGE_RADIUS`, 캡션 폰트 |
| 합계 줄 | `SageTableTotalBar` — `SAGE_TOTAL_BAR_HEIGHT`. 흰 박스 금지, 폭은 표 폭을 따른다 |
| 요약 · 선택 바 | `SageSummaryBar` · `SageSelectionBar` — `SAGE_SUMMARY_*` · `SAGE_SELECTION_*`. 흰 박스 금지, 폭은 표 폭을 따른다. **쓰는 곳 없음 — 재사용 후보로 남김 (2026-11-09)** |
| 검색 · 필 바 | `SageSearchBox` — `SAGE_SEARCH_*` · `SAGE_RESULT_FILTER_*` (**쓰는 곳 없음 — 재사용 후보로 남김 (2026-11-09)**), `SageFilterPillBar` — `SAGE_PILL_*` |
| 빈 상태 | `SageEmptyState` — `SAGE_EMPTY_*`. 설명 폭 `SAGE_EMPTY_DESC_MAX_WIDTH`는 최대값. **쓰는 곳 없음 — 재사용 후보로 남김 (2026-11-09)** |

## 프레임리스 다이얼로그 · 메시지 상자 (T09)

| 항목 | 규격 |
|---|---|
| 캡션 | 높이 `SAGE_DLG_CAPTION_HEIGHT`, 좌우 여백 `SAGE_DLG_CAPTION_PAD`, 닫기 버튼 `SAGE_DLG_CAPTION_BTN_SIZE` · 오른쪽 여백 `SAGE_DLG_CAPTION_BTN_PAD`, 면 `SAGE_COLOR_LIST_HEADER`, 아래 1px `SAGE_COLOR_BORDER`, 제목 *본문 강조* `SAGE_COLOR_TEXT` 말줄임 |
| 면 | `SAGE_COLOR_PANEL` (`SageMessageBoxDlg.cpp:62`) |
| 테두리 | 1px `SAGE_COLOR_BORDER`. SageSDI는 `WS_BORDER`라 색을 Windows가 정한다 — 상수가 없어 이 값을 쓴다 |
| 메시지 상자 폭 | `SAGE_MSGBOX_WIDTH`는 최소값 |
| 본문 | 최대 높이 `SAGE_MSGBOX_MAX_TEXT_HEIGHT`(최대값), 넘치면 자른다 — 말줄임 없음 (사용자 결정 2026-09-28: 쓰는 안내문이 모두 이 높이 안에 든다). 폭 `SAGE_MSGBOX_WIDTH`에서 줄을 바꾼다 |
| 아이콘 | `SAGE_MSGBOX_ICON_SIZE` · `SAGE_MSGBOX_ICON_RADIUS`, 본문과 간격 `SAGE_MSGBOX_ICON_TEXT_GAP`, 선 `SAGE_ICON_STROKE` |
| 종류 · 제목 | 정보 「알림」 · 경고 「경고」 · 오류 「오류」. 아이콘 없음 · 확인형(예 · 아니오)은 호출 0곳이라 옮기지 않는다 |
| 배치 | 여백 `SAGE_MARGIN` — 캡션 아래 · 본문 아래 · 버튼 아래 · 좌우. 본문 높이는 아이콘 크기 이상, 한 줄이면 아이콘과 세로 가운데 |
| 버튼 | 「확인」 1개 `Primary`, 오른쪽 정렬, 폭 `SAGE_LOGIN_DLG_BTN_WIDTH`는 최소값 · 높이 `SAGE_BUTTON_HEIGHT`. Enter = 확인, Esc · 닫기 = 취소 |

## 로그인 · 비밀번호 변경 (T10)

**쓰는 곳 없음 — 남김 (T21 PR6, 사용자 결정 2026-11-09).** `SageLoginDlg` · `SagePasswordChangeDlg`와 그 테스트는 그대로 있지만 여는 곳(헤더 로그인 버튼 · 사이드바 「비밀번호 변경」)을 뺐다. 다시 붙일 때 이 규격을 그대로 쓴다.

SageSDI `SageLoginDlg.cpp` · `SagePasswordChangeDlg.cpp` · `SageInlineError.cpp` · `SageEdit.cpp`에서 옮긴다 (2026-09-28 코드 확인).

| 항목 | 규격 |
|---|---|
| 창 폭 | `SAGE_LOGIN_DLG_WIDTH` · `SAGE_PASSWORD_DLG_WIDTH`는 최소값. 면 `SAGE_COLOR_PANEL` (프레임리스 기반) |
| 배치 | 여백 `SAGE_MARGIN`. 입력 줄 사이 `SAGE_ROW_GAP`, 마지막 입력칸 바로 아래 인라인 오류 줄(간격 없음), 비밀번호 변경은 그 아래 안내 줄(간격 없음), 그 아래 `SAGE_ROW_GAP` 뒤 버튼 줄 |
| 라벨 열 | `SAGE_LOGIN_DLG_LABEL_WIDTH` · `SAGE_PASSWORD_DLG_LABEL_WIDTH`는 최소값, 가장 긴 라벨(「새 비밀번호 확인」 등)에 맞춘다. 라벨과 입력칸 사이 `SAGE_ROW_GAP`. 라벨은 `SageLabel` `FormLabel`(본문 폰트 · `SAGE_COLOR_TEXT_MUTED`), 세로 가운데 |
| 입력칸 | `SageLineEdit` — 비밀번호는 `QLineEdit::Password`. 새 비밀번호 · 확인은 최대 `SAGE_USER_PW_MAX_LEN`자 |
| 인라인 오류 | `SageInlineMessage` — 입력칸 열에 맞춰 높이 `SAGE_INLINE_MSG_HEIGHT` 자리를 **항상 비워 둔다** (SageSDI는 고정 배치, 메시지가 없으면 빈 줄). 아이콘 `SAGE_INLINE_MSG_ICON_SIZE`(원 반지름 `SAGE_INLINE_ICON_RADIUS` · 선 `SAGE_BORDER_THICKNESS` · 줄기 `SAGE_INLINE_ICON_STEM_TOP`~`BOTTOM` · 점 `SAGE_INLINE_ICON_DOT_TOP` · `SAGE_INLINE_ICON_DOT_SIZE`, 색 `SAGE_COLOR_ERROR`), 아이콘과 글자 사이 `SAGE_INLINE_MSG_ICON_GAP`, 캡션 폰트 `SAGE_COLOR_INLINE_ERROR_TEXT`, 한 줄 말줄임 |
| 안내 (비밀번호 변경) | `SAGE_UI_CHANGE_PW_HINT`, `SageLabel` `SecondaryCaption`, 높이 `SAGE_INLINE_MSG_HEIGHT` |
| 버튼 | 「로그인」 · 「변경」 `Primary`, 「취소」 `Secondary`. 오른쪽 정렬, 사이 `SAGE_ROW_GAP`, 폭 `SAGE_LOGIN_DLG_BTN_WIDTH`는 최소값. Enter = 기본 버튼, Esc · 닫기 = 취소 |

## 몰 연결 확인 창 (T22)

사이드바 「기타」에서 여는 `SageMallConnectionDlg`(`SageFramelessDlg` 기반). 입력칸 배치는 T22 코드 그대로다(창 전체 배치의 Claude Design 답은 받지 않았다). 크기는 폭 `SAGE_MALL_CONNECT_DLG_WIDTH`(480)를 **최소값**으로 두고 내용 크기로 고정한다(`setFixedSize`) — 기존 CAFE24 창이 인증 안내 줄 때문에 이미 499px였다. 위치는 Qt 기본 처리이고 창이 스스로 옮기지 않는다 (`feature/t23-cafe24-order-place-setting` 2026-11-17).

**CAFE24 주문 경로 구역** (Claude Design 답 2026-11-17, 사용자 전달) — `SageDashboardController::orderPlaceSetting`이 값을 줄 때(CAFE24 창)만 만든다. 순서: 입력칸 → 오류 줄 → 인증 안내 줄 → 구분선(1px `SAGE_COLOR_LIST_GRID`, 본문 여백 안 전체 폭, 위아래 `SAGE_ORDER_PLACE_DIVIDER_GAP` — `QFrame::HLine`을 `SageSurface` `DialogBody`가 감싼다) → 2열 그리드의 왼쪽 라벨 「주문 경로」 + 오른쪽 열 `SageOrderPlacePanel` → 기존 간격 `SAGE_ROW_GAP` → 버튼 줄. 오른쪽 열은 자사몰 줄(본문 「자사몰 주문은 항상 넣습니다」 + 캡션 「PC · 모바일웹 · 모바일앱 · 네이버페이 결제」, 체크 없음) → 소제목 「마켓플러스로 들어온 주문」 → 체크 3개(`SageCheckBox` List, 각 아래 캡션 설명 · 들여쓰기 = 체크 글리프 폭): 「스마트스토어」 · 「쿠팡」(네이버 · 쿠팡 연동 여부로 「…칸에서 이미 받고 있어 켜면 두 번 셉니다」 / 「…따로 연동하지 않았다면 켜도 됩니다」), 「그 밖의 마켓」(「11번가 · G마켓 · 옥션 · 인터파크 · SageRemy가 따로 받지 않는 곳」 — 디자인 원문의 「등」은 뺐다, 문서에 없는 경로는 자사몰이라). 값은 `design-values.md`의 주문 경로 구역 행. 안내 줄 「창을 닫으면 받아 둔 CAFE24 매출을 지우고 새 기준으로 다시 받습니다」(캡션, 빨강 아님)은 CAFE24가 연동돼 있고 마지막 성공 시각이 있으며 체크가 처음 값과 다를 때만 보이고, 보일 때 창이 24 커진다(DEBT [2026-11-17] 안내 줄 판단 가정). 닫기 · X · Esc 어떻게 닫아도 메인 창이 `orderPlaces()`를 컨트롤러 `changeOrderPlaces`에 넘긴다. 스크린샷 `docs/screenshots/T23/6a ~ 6c`

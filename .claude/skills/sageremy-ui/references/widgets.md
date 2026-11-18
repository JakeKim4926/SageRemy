# 위젯 · 변형 · delegate

`sageremy-ui`의 상세 규격이다. 위젯 · delegate를 만들 때 읽는다. SageSDI `app/ui/drawing/` 25종의 조사 원문(줄 번호 · 상태별 색 · 사용처)은 `docs/decisions/sageremy-ui/controls-classification.md`.

## 분류 기준

`coding-design/references/style.md`를 따른다.
- **기본 위젯 + `SageStyle`** — Qt 위젯이 하는 일이면 모양만 `SageStyle`이 바꾼다. 변형이 필요하면 **변형 속성만 가진 얇은 서브클래스**(`paintEvent` 없음)
- **커스텀 위젯** — Qt에 없는 요소. `ui/widgets/`에 `Sage*` 위젯, 자기 `paintEvent`
- **delegate** — view 안의 항목 그리기. `ui/widgets/`에 `Sage*Delegate`
- **옮기지 않음** — SageSDI에서 사용처 0, 또는 MFC · GDI 때문에만 있던 것

## SageSDI 컨트롤 25종

| SageSDI | 분류 | SageRemy | 변형 enum | 주제 |
|---|---|---|---|---|
| `SageButton` | 기본 위젯 + SageStyle | `SageButton : QPushButton` (아이콘 단독은 `QToolButton`) | `SageButtonVariant { Secondary, Primary, Ghost, Link }` (`Link`는 T23 상태 표시줄 「오류 자세히」 — `style-scope.md` *버튼 변형*) (`Danger`는 호출 0곳 — `style-scope.md`) | T08 · T09 · T10 · T12 ~ T16 |
| `SageEdit` | 기본 위젯 + SageStyle | `SageLineEdit : QLineEdit` | `SageLineEditVariant { Normal, Error, Active }` — 색만 바꾸므로 `setVariant` + `update()`. `Active`는 T21 날짜 팝업 종료일 칸(디자인 10-08d :862 `dEndBorder`) | T10 · T13 · T21 |
| `SageLabel` | 기본 위젯 + SageStyle | `SageLabel : QLabel` | `SageLabelVariant { Title, SecondaryCaption, MutedCaption, Section, TableTitle, FormLabel, Hint, SidebarLogo, Heading }` — 값은 쓰는 주제에서 추가 (T11: `SidebarLogo`, T12: `Title` · `SecondaryCaption` · `MutedCaption`, T10: `FormLabel`, T13: `Section`, T15: `TableTitle` · `Hint`, T23 오류 상세: `Heading` — 섹션 제목 폰트(15 SemiBold) · 면 없음(오류 상세 창 몰 이름)) | T10 ~ T13 · T15 · T23 |
| `SageSectionLabel` | 기본 위젯 + SageStyle | `SageLabel` (`Section`) | 위 enum의 `Section` | T13 · T15 |
| `SageTabCtrl` | 기본 위젯 + SageStyle | `QTabBar` + `QStackedWidget` | — | T13 |
| `SageHeaderCtrl` | 기본 위젯 + SageStyle | `QHeaderView` | — | T15 · T16 |
| `SageFilterComboBox` | 기본 위젯 + SageStyle | `QComboBox` | 필드 색 차이를 변형으로 둘지 T15에서 | T15 |
| `SageMessageBody` | 기본 위젯 + SageStyle | `QLabel` ×2 (아이콘 · 본문) + `SageStyle::standardIcon` | — | T09 |
| `SageSelectionBar` | 기본 위젯 + SageStyle | `SageSelectionBar` — `QCheckBox` + `QLabel` + `QPushButton` 조합 패널. **쓰는 곳 없음 — 재사용 후보로 남김(사용자 결정 2026-11-09 · 2026-11-10)** | — | T15 |
| `SageBadge` | 커스텀 위젯 | `SageBadge` | `SageBadgeVariant { Neutral, Loading, Error, Unlinked, NotProvided, EmptyRange }` — 값은 쓰는 주제에서 추가 (T12: `Neutral`, T21: 몰 상태 — `Unlinked` · `NotProvided` · `EmptyRange`(「범위 없음」, 디자인 10-08e :431 `BADGES.empty`)는 면 #FFFFFF · 테두리 #DCD6CD · 글자 #6E655B로 같은 색). 몰 상태 → 변형은 `SageMallStateStyle::badgeVariant` | T12 · T15 · T21 |
| `SageDialogCaptionBar` | 커스텀 위젯 | `SageDialogCaptionBar` | — | T09 |
| `SageInlineError` | 커스텀 위젯 | `SageInlineMessage` | `SageInlineMessageVariant { Error }` (경고는 사용처 0) | T10 |
| `SageStatusCard` | 커스텀 위젯 | `SageStatusCard` (진행 막대는 `QProgressBar`). **쓰는 곳 없음 — 재사용 후보로 남김(사용자 결정 2026-11-09 · 2026-11-10)** — 상태 카드 문구 `SAGE_UI_STATUS_CARD_IDLE` · `SAGE_UI_STATUS_CARD_RUNNING`(`SageDefine.h`, 워크플로 때의 문구)도 같다. 앱 코드에서 쓰는 곳 0, 이 카드의 테스트 `SageStatusCardTest`만 쓴다 | `SageStatusCardVariant { Idle, Running, Completed, Failed }` | T14 |
| `SageSummaryBar` | 커스텀 위젯 | `SageSummaryBar` — 항목 `SageResultSummaryItem`은 `SageSummaryBar.h`. **쓰는 곳 없음 — 재사용 후보로 남김(사용자 결정 2026-11-09 · 2026-11-10)** | — (항목 단위 강조 · 배지) | T15 |
| `SageTableTotalBar` | 커스텀 위젯 | `SageTableTotalBar` — model이 주는 칸 `SageResultTotalCell` · 역할 `SageResultTotalRole` · 정렬 `SageColumnAlign`은 `ui/models/SageResultTotalCell.h` (T21 PR7에서 `core/workflow`에서 옮김) | — | T15 |
| `SageSearchBox` | 커스텀 위젯 | `SageSearchBox` (`QComboBox` + `QLineEdit` 조합) — 검색 기준 `SageSearchCriteria`는 `SageSearchBox.h`. **쓰는 곳 없음 — 재사용 후보로 남김(사용자 결정 2026-11-09 · 2026-11-10)** | — | T15 |
| `SageFilterPillBar` | 커스텀 위젯 | `SageFilterPillBar` | — (선택은 상태) | T16 |
| `SageEmptyState` | 커스텀 위젯 | `SageEmptyState`. **쓰는 곳 없음 — 재사용 후보로 남김(사용자 결정 2026-11-09 · 2026-11-10)** | — | T16 |
| `SageListCtrl` | delegate | `SageTableView` + model/proxy + `QHeaderView` + 표마다 delegate (지금은 `SageMallSalesTableDelegate`). 결과 · 기록 표 delegate `SageResultTableDelegate`는 삭제됨 (T21 PR7) | — (model role) | T15 · T16 |
| (SageSDI 선택 막대의 「N건 중 N건 선택됨」 글자 그리기) | 커스텀 위젯 | `SageSelectionCountLabel`. **쓰는 곳 없음 — 재사용 후보로 남김(사용자 결정 2026-11-09 · 2026-11-10)** | — (글자 조각마다 색이 다르다) | T15 |
| (상태 표시줄 · 캡션의 한 줄 문장 말줄임) | 기본 위젯 + SageStyle | `SageElidedLabel : SageLabel` — `setText`로 전체 문장을 받아 폭에 맞춰 오른쪽 말줄임(`Qt::ElideRight`, `indent`를 뺀 폭), `resizeEvent`에서 다시 말줄임, 잘렸을 때만 전체 문장 툴팁. 가로 크기 정책 `Ignored`(글 길이가 창 최소 폭을 늘리지 않게). `text()`는 보이는 글, 전체 문장은 `fullText()`. 글은 평문(`Qt::PlainText`), 툴팁은 HTML 이스케이프해 `SAGE_TOOL_TIP_PLAIN_TEXT_FORMAT`으로 감싼다 — 태그가 글자 그대로 보인다(`screens.md` *몰 상태*, `fix/t23-error-cause-split`). 쓰는 곳: 상태 표시줄(`SageStatusBarPanel` `Hint` — T23 오류 상세 전에는 `SageMainWindow`가 직접 들었다, T21 규격 20 — 몰 오류는 컨트롤러가 오류 1곳이면 「몰 종류 — 짧은 원인」, 2곳 이상이면 「n곳 오류 (몰 종류 · …)」 한 줄로 만들어 준다 — 서버 응답은 넣지 않는다, 규격 26, `screens.md` *상태 표시줄 문구* · *몰 상태*) · 기간 줄 캡션(`SageSalesPeriodBar` `SecondaryCaption`, T21 PR8 — 그 전에는 기간 줄이 `eventFilter`로 직접 말줄임하고 툴팁이 없었다, 사용자 승인 2026-11-10) | 위 `SageLabel` enum 그대로 | T21 |
| (체크 상자) | 기본 위젯 + SageStyle | `QCheckBox` — 상자 `SAGE_LIST_CHECK_BOX_SIZE` 14 · 글자 사이 6 (`style-scope.md` *미정*의 체크 상자 행). 크기가 다른 곳만 `SageCheckBox : QCheckBox`(변형 속성만, `paintEvent` 없음) — `Popup`은 상자 `SAGE_POPUP_CHECK_BOX_SIZE` 16 · 사이 `SAGE_POPUP_CHECK_TEXT_GAP` 8. 쓰는 곳: 계산 기준 펼친 창(T23, 사용자 결정 2026-11-11 A) | `SageCheckBoxVariant { List, Popup }` — 폰트 · 팔레트를 바꾸지 않고 크기만 바꾸지만 `SageLabel`처럼 생성자에서 받는다(`CONSTANT`). `List`는 기본 `QCheckBox`와 같다 | T15 · T23 |
| (표의 공통 설정) | 기본 위젯 + SageStyle | `SageTableView : QTableView` — 테두리 · 행 높이 · 헤더 · 선택 · 행 hover · 열 폭 규칙 (`model-view.md` 예외) · 합계 줄 위 선과 마지막 행 아래선 겹침(`setFooterLineOverlap` — 마지막 행 높이 −1 · 아래선 생략, 헤더 + 행 수의 높이는 `contentHeightForRows`, T21 — 모델의 리셋 · 행 추가 · 삭제 · 정렬(`layoutChanged`) 때 마지막 행 높이를 다시 맞춤). 모델을 바꾸면(`setModel`, `nullptr` 포함) 예전 모델에 이은 자기 연결만 끊는다 — 예전 모델의 리셋 · 행 변화에 hover · 행 높이가 반응하지 않게, `QTableView`가 이은 연결은 그대로 둔다. 누른 칸과 다른 칸에서 마우스를 놓으면 누른 칸 delegate의 `editorEvent`에 놓기를 넘긴다 — delegate가 눌림 상태를 풀 수 있게(몰별 상세 표 「폴더 열기」, T21 PR2 리뷰 S1, `mouseReleaseEvent`). delegate는 표마다 설치한다 — 결과 표 delegate를 기본으로 넣던 것은 T21 PR7에서 뺐다 | — | T15 · T16 |
| `SageSidebarTree` | delegate | `QTreeView` + `SageSidebarDelegate` | — | T11 |
| (SageSDI의 패널 `OnEraseBkgnd` 면 칠하기) | 기본 위젯 + SageStyle | `SageSurface : QWidget` | `SageSurfaceVariant { Sidebar, Panel, DialogBody }` — `Panel`은 흰 면(헤더 · 탭 줄), `DialogBody`는 다이얼로그 흰 면 위 구분선을 `SAGE_COLOR_LIST_GRID`로 (T23) | T11 · T12 · T13 |
| `SageUiResources` | 공용 자원 | 앱 폰트 · 역할 폰트 · `QPalette` · `SageDesignDefine.h` | — | T08 |
| `SageUiStyle` | 공용 자원 | `SageStyle` 요소 그리기 + `ui/style/` 공용 조각 | — | T08 |
| `SageComboBox` | 옮기지 않음 | — | — | 사용처 0 |
| `SageListBox` | 옮기지 않음 | — | — | 사용처 0 (근거 화면 삭제) |
| `SageOptionCheck` | 옮기지 않음 | — | — | 사용처 0 (`SageResultTablePanel.h`가 include만) |

행 수 30 (SageSDI 25종 + 패널 면 `SageSurface` + SageRemy에서 나눈 `SageSelectionCountLabel` · `SageTableView` · `SageElidedLabel` · `SageCheckBox`). 이름(`SageButton` · `SageLineEdit` 등)은 후보다 — 착수 주제에서 `coding-rules/references/naming.md`로 확정한다.

## T21 · T22 · T23에서 만든 위젯 · 공용 조각

SageSDI 25종에 대응하지 않고 매출 대시보드(T21 · T23)에서 새로 만든 것이다. 규격은 `screens.md` *대시보드*, 값은 `design-values.md` *T21 매출 대시보드 값*. 다이얼로그(`SageFramelessDlg` 기반 — 메시지 상자 · 로그인 · 비밀번호 변경 · 몰 연결 확인 `SageMallConnectionDlg`(T22))는 위젯이 아니므로 이 목록에 두지 않고 `screens.md`에서 다룬다.

### 위젯 · delegate (`ui/widgets/`)

| 이름 | 분류 | 하는 일 | 쓰는 곳 |
|---|---|---|---|
| `SageTitledCard : QFrame` | 기본 위젯 조합 | 제목 줄 카드 — 제목 `SageLabel` `Section`(높이 `SAGE_CARD_HEADER_HEIGHT` − 테두리) · 안내 `SageLabel` `SecondaryCaption` · 제목 아래선 `QFrame` + 본문. `setTitle` · `titleSpareWidth`(제목 줄 폭 − 제목 indent − 제목 글자 − 오른쪽 여백, 범례 모양 판정용 — 2026-11-10) · `setNote` · `addTitleWidget`(제목 줄 오른쪽에 위젯 — 범례, PR3) · `addBodyWidget` · `bodyRect` (PR2) | `SageSalesTrendCard` · `SageMallCompareCard` · `SageMallSalesTablePanel` |
| `SageSalesKpiStrip` | 커스텀 위젯 | 요약 줄 5칸(합계 + 몰 4) — 라벨(합계 칸은 칸 폭에 들어가는 첫 줄인 모양, T23 — `screens.md` *요약 줄*) · 숫자(넘치면 요약 수치 17px) · 증감을 그리고, 칸마다 상태 `SageBadge`를 자식으로 둔다 (PR2). 오류 몰 칸의 원인 줄은 짧은 원인이 칸 폭에서 잘렸을 때만 마우스를 올리면 짧은 원인 전체를 툴팁으로 — `event`의 `QEvent::ToolTip`, `toolTipAt`(테스트용 공개, 범례 `SageSalesChartLegend`와 같은 방식, T23 Claude Design 9차 — 규격 26) | `SageDashboardPanel` |
| `SageMallCompareCard : SageTitledCard` | 커스텀 위젯 | 「쇼핑몰 비교」 막대 · 기준선 · 상태 글자. 일반 · 한 줄 배치 판정과 항목 위치(`isCompactLayout` · `itemRects` · `compactNameWidth` · `compactValueWidth` · `compactBarWidth` · `canShowCompactBars` · `hasReferenceLegend`) (PR2, 디자인 4차) | `SageDashboardPanel` |
| `SageSalesTrendCard : SageTitledCard` | 기본 위젯 조합 | 추이 차트 카드 — 제목(`setTitle`) · 범례(`addTitleWidget`) · 차트 (PR3). 카드 폭 · 상태 · 제목이 바뀌면 범례 전체 / 줄인 모양을 고른다(`updateLegendMode`, 2026-11-10) | `SageDashboardPanel` |
| `SageSalesTrendChart` | 커스텀 위젯 | 몰 4곳 추이 차트를 `QPainter`로 그린다(Qt Charts 안 씀) — 축 눈금 · 선 · 마커 · 선 끝 라벨 · 빈 상태 · 마우스 올린 칸. 눈금 · 선은 보관 그림(`rebuildPaintCache`)에 그려 두고 붙인다 (PR3, PR5 후속 3) | `SageSalesTrendCard` |
| `SageSalesChartLegend` | 커스텀 위젯 | 범례 — 항목 `SageSalesLegendItem`(몰 · 이름 · 글 · 선 색 · 마커 색 · 글자색, 같은 헤더) (PR3). 전체 / 줄인 모양(`setCompact` · `fullWidth` · `texts`), 줄인 모양에서 상태 글자가 빠진 항목의 툴팁(`event`의 `QEvent::ToolTip` · `toolTipAt`, 정상 항목은 없음 — 사용자 결정 2026-11-10), accessible name (2026-11-10) | `SageSalesTrendCard` |
| `SageSalesChartTooltip` | 커스텀 위젯 | 차트 툴팁 — 최상위 창(`window()`)의 자식으로 차트 위에 겹쳐 그린다(`Qt::ToolTip` 창 아님, `coding-design/references/ui-composition.md` 소유 규칙 예외) (PR3) | `SageSalesTrendChart` |
| `SageMallSalesTableDelegate : QStyledItemDelegate` | delegate | 몰별 상세 표 칸 — 몰 마커 · 값 · 증감 색 · 상태 배지, 오류 · 미연동 안내 칸(값 ~ 증감 네 열 합침 — 원인은 model이 받은 짧은 원인 한 줄을 최대 폭 `SAGE_DASH_MESSAGE_CAUSE_MAX_WIDTH` 160에서 오른쪽 말줄임(`elidedCause`), 짧은 원인이 160에서 잘렸을 때만 짧은 원인 전체를 툴팁으로 — 후보는 model `Qt::ToolTipRole`, 잘렸는지는 `causeToolTip`이 판단하고 `helpEvent`가 보인다(규격 26) — `screens.md` *몰 상태*, 설명은 model이 준 후보(`SageMallSalesRole::DetailForms`) 중 원인 뒤 남은 폭에 들어가는 첫 모양, 없으면 마지막 후보 말줄임, T23 로켓그로스 오류 · Claude Design 7차 답 2026-11-18 — 규격 23), 「폴더 열기」 버튼(`editorEvent` → signal `openFolderRequested`) (PR2) · 연동 오류 · 로켓그로스 오류 행의 「자세히」 버튼(같은 자리 · 모양 — `Ghost`, 두 버튼 모두 글자 `SAGE_COLOR_PRIMARY`(옵션 팔레트 `ButtonText`, 사용자 결정 2026-11-18), 최소 `SAGE_STATUS_CARD_ACTION_WIDTH` 80, `editorEvent` → signal `errorDetailRequested(몰)`, T23 Claude Design 8차 규격 26). 두 버튼은 model 역할 `HasFolderAction` · `HasErrorDetailAction`으로 고르고 그리기 · 누르기는 같은 함수가 한다 | `SageMallSalesTablePanel` |
| `SageSalesPeriodBar` | 기본 위젯 조합 | 기간 줄 — 알약 `SageFilterPillBar` + 기간 입력칸 `SagePeriodField` + 캡션 `SageElidedLabel`, 두 팝업을 부모로 소유하고 위치만 정한다. 밖으로는 signal `periodChanged`만 낸다 — `pillBar` · `periodField` · `dateRangePopup` · `hourRangePopup` 접근자는 테스트용 (PR4) | `SageDashboardPanel` |
| `SagePeriodField` | 커스텀 위젯 | 기간 입력칸 — 글 · 화살표(`SageComboArrowPainter`), 팝업이 열리면 테두리 `SAGE_COLOR_PRIMARY`(`setPopupOpen`), signal `clicked` (PR4) | `SageSalesPeriodBar` · `SageHeaderPanel`(계산 기준 버튼, T23) |
| `SageDateRangePopup` | 기본 위젯 조합 (`Qt::Popup` 창) | 「직접 지정」 날짜 팝업 — 달력 · 시작 · 종료 날짜 칸(`SageLineEdit`, 종료일 전 `Active`) · 안내 · 확인 · 취소. signal `draftRangeChanged` · `rangeAccepted` · `canceled` (PR4) | `SageSalesPeriodBar` |
| `SageDateRangeCalendar` | 커스텀 위젯 | 두 달 달력 — 날짜 칸 · 막힌 날짜 · 월 이동 꺾쇠 그리기, 첫 · 두 번째 · 세 번째 클릭 고르기 (PR4) | `SageDateRangePopup` |
| `SageHourRangePopup` | 기본 위젯 조합 (`Qt::Popup` 창) | 「오늘」 시각 팝업 — 시작 · 종료 `QComboBox`(같은 폭 `syncComboWidths`), signal `rangeAccepted(시작, 종료, 종료가 현재인지)` · `canceled` (PR4) | `SageSalesPeriodBar` |
| `SageSalesBasisPopup` | 기본 위젯 조합 (`Qt::Popup` 창) | 계산 기준 펼친 창 — 체크 상자 `SageCheckBox` `Popup` 2칸(취소 · 반품 차감 · 배송비 포함) + 설명 `SageLabel` `SecondaryCaption`. `openBasis(지표, 전환 값)`이 지표에 적용되지 않는 칸을 막고 체크 해제로 둔다(`SageSalesSummary::isRefundDeductibleMetric` · `isShippingFeeIncludableMetric`, 배송비 칸 설명 `SageSalesFormatter::shippingFeeBasisNote`). 셋째 인자로 「취소 · 반품 차감」 설명 아래 로켓그로스 안내 줄(두 줄, `SecondaryCaption`)을 보이거나 숨긴다(T23 로켓그로스). 누르는 즉시 signal `basisChanged`, 바깥 클릭 · Esc로 닫히면 `closed`. 확인 버튼 없음 (T23 PR3) | `SageHeaderPanel` |
| `SageMallErrorList` | 커스텀 위젯 | 오류 상세 창 왼쪽 목록 — 연동 오류 · 로켓그로스 오류 몰을 몰 순서대로 줄 `SAGE_ERROR_DETAIL_ITEM_HEIGHT` 48에 그린다(마커 · 몰 짧은 이름 · 오류 종류). 면 · 오른쪽 선 · 고른 줄(면 + 왼쪽 막대 + 이름 *본문 강조* — 사이드바 선택과 같은 모양)을 스스로 그리고, 누르거나 키보드 포커스(`Qt::StrongFocus`)를 받은 채 위 · 아래 키를 누르면 고른 몰이 바뀌어 signal `currentMallChanged`(디자인 목록 줄이 `<button>`, 사용자 결정 2026-11-18, 포커스 표시는 버튼 공통 규칙대로 없음). `itemRect`는 테스트용 (T23 Claude Design 8차 규격 25) | `SageMallErrorDetailDlg` |
| `SageWrappedText` | 커스텀 위젯 | 줄 높이를 고정해 줄바꿈하는 글 — `QLabel`은 줄 높이를 정할 수 없고 긴 단어를 어디서든 끊지 못해 만들었다. 변형 `SageWrappedTextVariant { Cause, Code }`(생성자에서 받음, `CONSTANT`): `Cause` = 본문 14 · `SAGE_COLOR_TEXT` · 줄 20 · 최대 2줄(넘치면 둘째 줄 끝 말줄임), `Code` = 고정폭(`Mono`) 12 · `SAGE_COLOR_TEXT_MUTED` · 줄 18 · 줄 수 제한 없음, `Hint` = 캡션 12 · `SAGE_COLOR_SECONDARY_TEXT` · 줄 `SAGE_MALL_CONNECT_HINT_LINE_HEIGHT` 18 · 위아래 `SAGE_MALL_CONNECT_HINT_PAD_Y` 3 · 띄어쓰기에서만 줄바꿈(`QTextOption::WordWrap`) · 말줄임 없음(연결 확인 창 인증 안내 줄, T23). `Cause` · `Code`는 띄어쓰기에서 줄바꿈, 긴 값은 어디서든(`QTextOption::WrapAtWordBoundaryOrAnywhere`), 글 안의 줄바꿈은 그대로. 높이는 폭에 따라(`heightForWidth`). `lines`는 테스트용 (T23 Claude Design 8차 규격 25 · 9차 「세부」) | `SageMallErrorDetailPanel` |
| `SageRawTextView : QTextEdit` | 기본 위젯 + SageStyle — 상자 면은 `SageStyle` polish, 글꼴 · 글자색 · 줄 높이 · 안쪽 여백은 위젯이 문서 형식으로 정한다(원문과 안내 문구의 형식이 달라 polish로 정할 수 없다 — `style-scope.md`, 리뷰 R4) | 서버 응답 상자 — 읽기 전용, 원문 그대로 · 줄바꿈 유지 · 띄어쓰기에서 줄바꿈하고 띄어쓰기 없는 긴 값은 어디서든 접는다(`QTextOption::WrapAtWordBoundaryOrAnywhere` — 11차 「Qt: … 줄바꿈 WrapAtWordBoundaryOrAnywhere」, 마크업은 `word-break:break-all`이지만 11차 글의 Qt 지시를 따랐다), 글을 골라 복사 가능. **자기 스크롤바가 없다**(가로 · 세로 `ScrollBarAlwaysOff`) — 높이는 폭에 따라 `heightForWidth`(문서 높이 + 테두리 — 같은 형식을 넣은 측정용 문서로 잰다), 최소 `SAGE_RAW_TEXT_MIN_HEIGHT` 72, 넘치는 내용은 부모 스크롤 덩어리가 스크롤한다(11차). 원문은 고정폭 12 · `SAGE_COLOR_TEXT`(`setRawText`), 안내 문구는 *캡션*(Pretendard Regular 12) · `SAGE_COLOR_SECONDARY_TEXT`(`setNoteText`, 10차 「본문 글꼴 12 · 줄 18 · #7A7064」 — 이전의 본문 14에서 바뀜), 어느 쪽인지 `isShowingNoteText`. 줄 `SAGE_RAW_TEXT_LINE_HEIGHT` 18 · 안쪽 여백 `SAGE_RAW_TEXT_PAD_X` · `SAGE_RAW_TEXT_PAD_Y`, 테두리 1px `SAGE_COLOR_BORDER`(`QFrame::Box` + `QFrame::Plain` — Sunken이 남으면 frameWidth 2, `style-scope.md`). 면 `SAGE_COLOR_APP_BACKGROUND`는 `SageStyle::polish`가 팔레트 `Base`로 넣는다. 디자인은 `QPlainTextEdit`라 적었지만 `QTextEdit`로 만들었다 — 실측(Windows offscreen, 2026-11-18): `QPlainTextEdit`에 같은 문단 형식(`QTextBlockFormat::setLineHeight(18, FixedHeight)`)을 넣어도 형식은 블록에 남지만 줄 간격은 글꼴 자연 높이 14 그대로였고(줄 y 0 · 14 · 28 · 42), `QTextEdit`는 줄 간격이 18이었다(줄 y 4.39 · 22.39 · 40.39 · 58.39, 문서 높이 = 여백 + 18 × 줄 수). 단 `QTextEdit`의 `FixedHeight`는 기준선을 줄 칸의 4/5(18 × 0.8 = 14.4) 자리에 두어 글자가 칸 아래로 붙는다(첫 글자 위 8 + 4.39). 디자인 CSS `line-height:18px`는 글자 상자를 칸 가운데에 두므로(위아래 (18 − 글자 높이) ÷ 2), 루트 프레임의 위 · 아래 여백을 그 차이만큼 옮겨(합 16 유지) CSS와 같게 둔다 — `SageRawTextView::centeredBaselineShift`, Qt 배치 비율은 `SAGE_QT_FIXED_LINE_BASELINE_RATIO`(0.8, 실측) — Qt 소스 `qtextdocumentlayout.cpp` `getLineHeightParams`의 FixedHeight 식 `lineAdjustment = ascent + max(leading, 0) − lineHeight × 4/5`와 같다(리뷰 S1). 보정 식도 leading을 넣어 `(18 − 글자 높이) ÷ 2 + ascent − (18 × 0.8 − max(leading, 0))`이다(글자 높이 = ascent + descent, CSS 글자 상자). 실측: 본문 Pretendard 14는 ascent 13 · descent 3 · leading 1이라 leading을 빼면 빈 문구가 1px 내려간다(첫 줄 글자 위 9.39 → 기대 9). 고정폭(offscreen에서는 Gmarket으로 대체)은 leading 0. `blockBoundingRect`의 높이는 마지막 줄을 자연 높이로 세어(14 · 176) 줄 간격 확인에 쓰지 않는다. 확인 테스트 `SageRawTextViewTest`(줄 간격 18 · 문서 높이 · 첫 줄 글자 위 = 8 + (18 − 글자 높이) ÷ 2 · 띄어쓰기 줄바꿈 · 안내 문구 캡션 12 · `heightForWidth` = 문서 높이 + 테두리이고 자기 스크롤 범위 0) (T23 Claude Design 8차 규격 25 · 10차 · 11차) | `SageMallErrorDetailPanel` |
| `SageComboItemDelegate : QAbstractItemDelegate` | delegate | 콤보 목록 항목을 `SageStyle` `CE_MenuItem`으로 그린다 — `SageStyle::polish`가 모든 `QComboBox`에 넣는다(`SH_ComboBox_Popup`을 끄면 Qt가 메뉴형 delegate 대신 `QComboBoxDelegate`를 쓰므로 — `style-scope.md`의 `QComboBox` 행) (PR4) | 앱 전체 콤보 |

### 공용 그리기 조각 (`ui/style/`)

위젯이 아니다 — 정적 함수만 가진 클래스로, 여러 위젯 · delegate가 같은 모양을 그리게 한다 (`coding-design/references/style.md` *스타일 규칙* — 공유 그리기 조각은 `ui/style/`, 호출은 위젯과 `SageStyle`만).

| 이름 | 하는 일 | 쓰는 곳 |
|---|---|---|
| `SageTableRowPainter` | 표 행 면(줄무늬 · 마우스 올림, `rowColor` · `isHoveredRow`) · 행 아래 가로선(`paintGridLine`) · 마지막 행 아래선을 그릴지(`hasBottomLine` — `SageTableView::setFooterLineOverlap`) (PR2) | `SageMallSalesTableDelegate` |
| `SageBadgePainter` | 배지 폭(`badgeWidth`) · 그리기(`paint` — 면 · 테두리 · 글자 `SageBadgeColors`) (PR2) | `SageBadge` · `SageMallSalesTableDelegate` |
| `SageMallStateStyle` | 몰 상태 → `SageBadge` 변형(`badgeVariant`) (PR2) | `SageSalesKpiStrip` · `SageMallSalesTableDelegate` |
| `SageSeriesMarker` | 몰 시리즈 색(`seriesColor`) · 선 펜(`seriesPen` — 실선 · CAFE24 파선 6/4 · 마켓컬리 점선 1/4, PR3) · 마커 ● ■ ▲ ◆(`paint` — 테두리 펜 인자로 마우스 올린 점의 흰 테두리, PR3) · 마커가 닿는 거리(`reach`) (PR2) | `SageSalesKpiStrip` · `SageMallCompareCard` · `SageSalesTrendCard` · `SageSalesTrendChart` · `SageSalesChartLegend` · `SageSalesChartTooltip` · `SageMallSalesTableDelegate` |
| `SageComboArrowPainter` | 콤보 · 기간 입력칸의 아래 화살표(`SAGE_COMBO_ARROW_BOX_WIDTH` × `SAGE_COMBO_ARROW_BOX_HEIGHT`) (PR4) | `SageStyle`(콤보) · `SagePeriodField` |

### 옮기지 않는 경로 (SageSDI 사용처 0)

- `SageButton` 아이콘 `SEARCH` · `ADD` · `MOVE_UP` · `MOVE_DOWN` — 쓰는 것은 `RESET` · `CLOSE`뿐
- `SageEmptyState::SetAction` — 빈 상태의 동작 버튼은 한 번도 표시되지 않았다
- `SageSectionLabel::SetHintText`, enum 값 `SAGE_INLINE_WARNING`(`SageInlineError.h`) · `SAGE_LIST_FIRST_COLUMN_RIGHT`(`SageListCtrl.h`)

## 이관할 때 조용히 바뀌는 것

| 지점 | SageSDI | SageRemy에서 할 일 |
|---|---|---|
| hover · 포커스 표시 | hover 없음, 포커스 표시는 일부 버튼에만 | Fusion은 그린다 — 규격은 그 위젯을 처음 만드는 주제에서 사용자와 정한다 (`style-scope.md` *미정*) |
| 모서리 반경 | `RoundRect`는 타원 폭 · 높이 — 배지는 상수 그대로, 나머지는 `RADIUS * 2` | `drawRoundedRect`는 반지름 — 배지만 절반으로 |
| 흐린 글자색 | 셀 문자열 비교로 정한다 (`"—"`, `"미리보기 (저장 없음)"`) | model role로 — 문자열 비교를 옮기지 않는다 (T15) |
| 요약 바 폭 부족 | 넘치는 항목부터 말없이 버린다, 배지는 첫 항목에만 | 동작을 그대로 옮길지 T15에서 확인 |
| 경로 말줄임 | `DT_PATH_ELLIPSIS` — 마지막 `\` 뒤(파일 이름)를 최대한 남긴다 | 파일 이름을 통째로 남기고 앞 폴더 부분만 `Qt::ElideMiddle` (`SageStatusCard::elidedPath`, T14). 파일 이름만으로 넘치면 전체 가운데 줄임 |
| 메시지 본문 | 200px(`SAGE_MSGBOX_MAX_TEXT_HEIGHT`)에서 자르고 말줄임 | 최대값으로 옮기고 말줄임은 하지 않는다 (T09, 사용자 결정) |
| 검색창 Enter · 자식 알림 | 부모 `PreTranslateMessage` · `OnCommand`가 중계 | 위젯이 의미 있는 signal을 낸다 — 중계 금지 (`ui-composition.md`) |
| Ctrl+A 전체 선택 | `SageHandleEditSelectAll` | `QLineEdit` 기본 (macOS Cmd+A) — 옮기지 않는다 |
| SemiBold 선택 | 별도 서체 이름 `"Pretendard SemiBold"` | 패밀리 + 굵기 (SKILL.md *폰트*) |
| 콤보 화살표 좌표 | 코드에 박힌 ±4 · −2 · +3 | 상수로 (`SAGE_ICON_ARROW_*`) |
| 캡션 닫기 버튼 면 | `SetSurfaceColor`를 부르지 않아 `SAGE_COLOR_PANEL` — 캡션 위 흰 사각형 (코드 확인 2026-09-28) | 코드대로 옮기고 스크린샷으로 사용자가 SageSDI 화면과 대조 (T09) |

# 화면 구성

`coding-design`의 상세 규칙이다. 창 · 패널 · 다이얼로그를 만들거나 나눌 때, 지표 · 몰 연결 확인을 추가할 때 읽는다.

## MainWindow 비대화 방지 (CRITICAL)

`SageMainWindow`는 이 프로젝트에서 가장 커지기 쉬운 파일이다.
기능이 지표 · 몰 단위로 늘어나는데 그 분기가 전부 창으로 모이면 창 하나가 프로젝트 전체를 삼킨다.

### 금지

**지표 · 몰 종류를 조건으로 하는 `if` / `switch`를 창과 패널에 추가하지 않는다.**

```cpp
// 금지 — 지표가 늘어날 때마다 창을 수정하게 된다
if (metric == SageSalesMetric::Visitors) {
    ...
}
```

같은 조건 분기가 이미 다른 함수에 있다면, 그것은 확장점이 없다는 신호다.

### 대신

종류별 동작은 창 밖의 한 곳이 답하고, 화면은 그 답을 받아 보여 주기만 한다.

- 지표: `core/dashboard/`의 `SageSalesFormatter` — 이름(`metricLabel`) · 단위(`metricUnit`) · 값 표기(`formatValue` 등)
- 몰 연결 확인: 몰마다 `ISageMallConnectionChecker` 구현(`infra/mall/`) — 창 제목(`title`) · 입력 칸(`fields` — 비밀 칸 · 인증 코드 칸 · 인증 키 칸 표시) · 인증 단계(`hasAuthorizationStep`) · 창을 열 때 채울 저장 값(`savedConnection` — 칸 값, 비밀 칸은 저장 여부만 · 확인 시각 · 인증 유효 / 만료, T23) · 확인(`check` — 빈 비밀 칸은 저장 값). 창은 몰로 checker를 찾아(`SageMainWindow::findMallConnectionChecker`) `main.cpp`가 넘긴 몰 요청 풀과 함께 `SageMallConnectionDlg`에 넘기기만 한다 (`threads-and-db.md` *몰 요청 풀*)

**사이드바 트리는 `SageSidebarModel`이 core의 목록으로 만든다** — 지표는 `SAGE_SALES_METRICS`, 연결 확인 몰은 `SAGE_MALL_CONNECTION_CHECK_MALLS`(`core/dashboard/SageDashboardDefine.h`). 지표나 연결 확인 몰을 추가할 때 사이드바 패널 · 창 코드를 고치지 않는다.

**판단 기준: 지표 · 연결 확인 몰을 하나 추가할 때 아래 *완료 기준 D*의 목록 밖을 고치지 않아도 되는가.**
창 · 패널 · 사이드바 패널을 함께 고쳐야 한다면 확장점 설계가 잘못된 것이다.

(조립 목록 수정까지 없애려면 자동 등록 구조가 필요한데, C++에서는 정적 초기화 순서와
링커의 미참조 오브젝트 제거 때문에 함정이 많다. `main.cpp`의 조립 목록 1곳은 허용한다.)

---

## ui 계층 구성 (CRITICAL)

**금지 규칙만으로는 창이 커지는 것을 막지 못한다.** "종류 분기를 넣지 마라"를 지켜도
위젯 소유 · signal 연결 · 레이아웃 · 실행 조정 · 상태 보관이 전부 합법적으로 창에 쌓인다.
그래서 **무엇이 독립 클래스여야 하는지**를 아래에 규정한다.

### 화면 클래스 구성

```
SageMainWindow                          조립과 최상위 배치만
  ├ SageSidebarPanel                    지표 선택 · 몰 연결 확인
  ├ SageHeaderPanel                     제목(지표) · 분류 · 계산 기준 버튼과 펼친 창 (T23)
  ├ SageDashboardPanel                  기간 줄 · 새로고침 · 요약 줄 · 추이 차트 · 비교 카드 · 오류 상세 창 열기(T23)
  │    └ SageMallSalesTablePanel        몰별 상세 표 + 합계 줄
  └ 상태 표시줄 SageStatusBarPanel      상태 글(SageElidedLabel) + 「오류 자세히」(T23)

SageMallErrorDetailDlg                  오류 상세 창(T23) — 목록 SageMallErrorList + 상세 SageMallErrorDetailPanel + 복사 · 닫기

  새 화면 영역 패널은 여기에 형제로 추가한다.

SageDashboardController                 몰별 받기 · 취소 · 상태 문구, 백그라운드 작업 수명, 주문 경로 변경(T23)
```

새 화면 영역이 필요하면 **창에 넣지 않고 패널을 추가한다.**

### 탭은 패널 단위로 나눈다 (CRITICAL)

**탭 전환은 `QStackedWidget`의 현재 패널을 바꾸는 것이다.**
한 위젯이 여러 탭의 위젯을 함께 들고 `setVisible` 행렬로 켜고 끄지 않는다.

가시성과 배치가 서로 다른 조건으로 갈리면 "보이는데 배치되지 않은 위젯"이 만들어진다.
패널이 탭 단위이면 **패널이 숨을 때 자식 전부가 함께 숨고, 보일 때 자기 레이아웃이 적용된다.**

**한 위젯이 두 탭에서 다른 역할을 겸하게 두지 않는다.** 겸하면 소유자를 정할 수 없다.
역할이 둘이면 **인스턴스를 둘로 만든다**.

**`QDockWidget`은 쓰지 않는다.** 필요한 것은 자유 배치가 아니라 반복 업무의 예측 가능한 화면이다.
도킹 상태 저장·플로팅은 요청된 적 없는 기능이다.

### 소유 규칙 (위반 금지)

1. **업무 위젯은 그 영역 패널이 소유한다** (Qt 부모 = 패널). 창은 최상위 패널만 소유한다
2. **위젯의 signal 연결은 그 위젯을 소유한 패널이 한다.** 창에 **중계 slot**(패널 대신 받아 넘기는 slot)을 만들지 않는다. 패널은 밖으로 **의미 있는 signal**만 낸다 (`runRequested(inputPath)`이지 `runButtonClicked()`가 아니다)
3. **레이아웃은 패널이 자기 `QLayout`으로 정한다.** 부모는 패널을 자기 레이아웃에 넣기만 한다. **자식 위젯의 좌표·크기를 코드로 지정하지 않는다** (`move` / `resize` / `setGeometry` 금지). 최소·최대 크기 제약은 허용하되 값은 디자인 값에서 가져온다 — 높이의 `setFixedHeight`, 글자가 없는 칸(선 · 사이드바)의 `setFixedWidth`가 여기에 든다. 글자가 들어가는 폭은 최소값만 준다 (`sageremy-ui` *레이아웃 정책*)
4. **실행 상태와 화면 상태는 컨트롤러 또는 패널이 보관한다.** 창 멤버로 두지 않는다

예외 (사용자 결정 2026-10-08, T21 PR3): 카드 밖 · 창 안으로 겹쳐 그리는 차트 툴팁(`SageSalesChartTooltip`)은 최상위 창(`window()`)의 자식으로 만들고, 띄우는 위젯(`SageSalesTrendChart`)이 `move`로 위치를 정한다 — 규칙 1 · 3의 예외. `Qt::ToolTip` 창은 쓰지 않는다. 띄우는 위젯이 처음 마우스를 받을 때 만들어 `QPointer`로 들고, 띄우는 위젯의 `destroyed`에 툴팁 `deleteLater`를 연결하며, 툴팁은 `Qt::WA_TransparentForMouseEvents`로 마우스를 받지 않는다

예외 (2026-10-08, T21 PR4): 입력칸 아래에 여는 `Qt::Popup` 최상위 창(`SageDateRangePopup` · `SageHourRangePopup`, T23 계산 기준 펼친 창 `SageSalesBasisPopup`)은 여는 위젯(`SageSalesPeriodBar`, 계산 기준 펼친 창은 `SageHeaderPanel`)이 부모로 소유하고(규칙 1 그대로), 화면 좌표 위치만 `move`로 정한다 — 규칙 3의 예외. 별도 창이라 레이아웃에 넣을 수 없고 Qt 자신도 같은 방식으로 띄운다(`QComboBox` 목록 · `QMenu::popup`). 크기는 팝업이 자기 레이아웃으로 정한다

### 창의 역할은 네 가지뿐이다

- 최상위 패널 생성
- 최상위 레이아웃 배치
- 활성 업무 패널 교체
- 앱 수준 연결 (패널 signal ↔ 컨트롤러)

기간 선택 · 받기 진행 · 표의 **세부 구현은 창 밖에 있어야 한다.**

### 화면 클래스 작성 형태

모든 패널 · 다이얼로그 · 창의 생성자는 **`createWidgets()` → `createLayout()` → `connectSignals()`** 순서로 구성한다.
위젯이 아직 없는 화면 클래스는 빈 함수를 만들지 않는다 (CLAUDE.md 2). 첫 위젯을 추가할 때 이 형태로 만든다.
선언 순서는 `coding-rules/references/api-shape.md`의 *선언 순서*를 따른다.

```cpp
SageSamplePanel::SageSamplePanel(QWidget* parent)
    : QWidget(parent)
{
    createWidgets();
    createLayout();
    connectSignals();
}

void SageSamplePanel::createWidgets()
{
    m_inputEdit = new QLineEdit(this);
    m_runButton = new QPushButton(SAGE_UI_RUN_BUTTON, this);
}

void SageSamplePanel::createLayout()
{
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->addWidget(m_inputEdit);
    layout->addWidget(m_runButton);
}

void SageSamplePanel::connectSignals()
{
    connect(m_runButton, &QPushButton::clicked, this, &SageSamplePanel::onRunButtonClicked);
}

void SageSamplePanel::onRunButtonClicked()
{
    if (m_isRunning) {
        return;
    }
    emit runRequested(m_inputEdit->text());
}
```

**분리는 패널 단위 수직으로 한다.** 한 패널의 위젯 · 레이아웃 · signal 연결을 **한 번에** 만든다.
축을 나눠 만들면 "위젯은 패널이 갖는데 연결은 창에" 같은 중간 상태가 생기고, 그때 만든 중계 slot을 다음 단계에서 다시 지우게 된다.

### 완료 기준은 책임이다 (CRITICAL)

**목표는 줄 수를 줄이는 것이 아니라 한 클래스가 여러 책임을 지지 않게 하는 것이다.**
줄 수·멤버 수를 목표로 삼으면 짐을 패널 하나로 옮겨 창만 얇아지는 통과가 가능하다.
지표는 통과하고 과중화된 클래스는 이름만 바뀐 채 옆으로 옮겨간다.

아래 다섯을 **모든 화면 클래스에 적용한다.** 창만의 기준이 아니다.
새로 만드는 패널도 만든 직후 같은 기준으로 점검한다.

**A. 이 파일이 열리는 이유가 하나인가**
클래스마다 "무엇이 바뀌면 이 파일을 고치는가"를 나열한다. 둘 이상이면 그 수만큼의 책임이 있다.
`SageMainWindow`의 이유는 **화면 조립이 바뀔 때** 하나여야 한다.
지표 · 몰이 늘어서 · 표 열이 바뀌어서 · 집계식이 바뀌어서 열린다면 아직 남아 있다.

**B. 무엇을 알아야 하는가**
창은 **지표 · 몰 종류 · SQL · 그리는 방법 · 좌표를 몰라야 한다.**
측정: 지표 · 몰 종류별 분기(`switch (metric)` 등), `paintEvent`, `setPalette` / `setFont`, `move` / `resize` / `setGeometry` 호출이 남아 있으면 지식이 새어 있다.
예외 (사용자 결정 2026-10-03): 창 생성자가 **자기 자신의** 초기 크기를 디자인 값으로 정하는 `resize(SAGE_MAIN_WINDOW_WIDTH, SAGE_MAIN_WINDOW_HEIGHT)`는 허용한다. 자식의 좌표 · 크기는 여전히 금지다. 띄운 직후 **자기 자신의** 창 틀이 화면 가용 영역을 넘을 때 줄이고 가운데에 두는(남는 공간이 없으면 위 · 왼쪽 끝) `SageMainWindow::fitToAvailableScreen`의 `setGeometry`도 같은 예외다 (T21 2026-10-09a 규격 20, 사용자 승인 2026-10-09).
(`infra` include는 CMake가 막으므로 측정할 필요가 없다.)

**C. 위젯 · 연결 · 레이아웃이 한 클래스에 함께 있는가**
셋 중 하나라도 다른 클래스에 있으면 분리가 덜 된 것이다. 중계 slot이 그 증거다.

**D. 하나 추가할 때 고칠 지점이 몇 곳인가**
- 이미 있는 몰(`SageMall`)에 연결 확인 1곳 추가 = 아래뿐 (창 · 사이드바 패널 · `SageMallConnectionDlg`는 수정 없음)
  1. `infra/mall/`에 `ISageMallConnectionChecker` 구현 파일 1쌍과 `SageRemy/infra/CMakeLists.txt` 소스 목록 (`file(GLOB)` 금지 — `cmake-targets.md`)
  2. `SAGE_MALL_CONNECTION_CHECK_MALLS`(`core/dashboard/SageDashboardDefine.h`)에 그 몰
  3. 사이드바 문구 `SAGE_UI_MALL_CONNECT_<몰>_MENU`(`SageDefine.h`)와 그것을 고르는 `SageSidebarModel::mallConnectionLabel`의 분기 1개
  4. `main.cpp` 조립 목록에 checker 1개
  5. 창을 열 때 미리 채울 칸의 ini 키 `SAGE_MALL_CONNECTION_FIELD_KEYS`(`infra/mall/SageMallDefine.h`)에 그 몰 한 줄(미리 채움용). 비밀 키면 `SAGE_MALL_SECRET_CREDENTIAL_KEYS`에도 — 저장 값 읽기는 이 집합의 키 값을 칸 순서와 상관없이 돌려주지 않는다
- 이미 있는 몰(`SageMall`)에 실제 몰 소스 1곳 추가 = 아래뿐 (창 · 컨트롤러 · 몰 소스 라우터 `SageMallSalesSourceRouter` · 저장 소스 · 설정 저장소는 수정 없음, T23 PR6)
  1. `infra/mall/`에 `ISageMallHourlySalesSource` 구현 파일 1쌍(`fetchHourlySales` — 요청의 끝 시각 `m_until`까지 날마다 24칸. 「오늘」 · 비교 · 일별 칸은 저장 소스가 맡는다, T23 PR7 · 방문자를 줄 수 있는지 `canProvideVisitors`(T23 PR9) · 취소 · 반품을 다 뺄 수 있는지 `canDeductAllRefunds` — 거짓이면 계산 기준 펼친 창 · 표 제목에 미차감 안내가 보인다, `feature/t23-coupang-rocket-growth`)과 `SageRemy/infra/CMakeLists.txt` 소스 목록
  2. 몰별 필수 키 표 `SAGE_MALL_REQUIRED_CREDENTIAL_KEYS`(`infra/mall/SageMallDefine.h`)에 그 몰 한 줄 — 연동 여부 `isLinked`와 라우터가 함께 쓴다
  3. `main.cpp` — 몰 소스 1개와 그것을 감싼 저장 소스 `SageStoredMallSalesSource` 1개, 라우터 목록에 {몰 → 저장 소스} 1개
- 지표 1종 추가 = 아래뿐 (창 · 사이드바 패널 · `SageSidebarModel` · 대시보드 패널 · 차트 · 카드 위젯은 수정 없음 — 사이드바 항목은 `SAGE_SALES_METRICS`에서 만들어지고, 화면은 이름 · 표기를 `SageSalesFormatter`에, 지표 성격을 `SageSalesSummary`에 묻는다. 2026-11-09 코드에서 센 목록)
  1. `core/dashboard/SageDashboardDefine.h` — `SageSalesMetric`에 값 1개, `SAGE_SALES_METRICS`에 그 값(사이드바 순서), 화면 이름 `SAGE_UI_METRIC_<지표>`
  2. `SageSalesFormatter`(`core/dashboard/`) — `metricLabel`의 case 1개, 계산 기준 펼친 창의 배송비 칸 설명 `shippingFeeBasisNote`(상품결제단가만 「늘 배송비를 빼고 계산」, 그 밖에 배송비를 쓰지 않는 지표는 「{지표}에는 적용되지 않습니다」 — 문구가 다르면 비교 추가), 원 단위가 아니면 `metricUnit`(새 단위면 `SageSalesUnit` 값과 `unitLabel`도). 소수 · %p로 표기하는 비율 지표면 `formatValue` · `formatNumber` · `formatDifference` · `formatDelta` · `deltaDirection` · `formatAxisTick`의 `ConversionRate` 비교, 축을 만 · 억으로 줄이는 금액 지표면 `formatAxisTick`의 `Revenue` · `AverageOrderValue` 비교
  3. `SageSalesSummary`(`core/dashboard/`) — `calculateMetric`의 계산식 — 총매출 기준 전환 `SageSalesBasis`(취소 · 반품 차감 · 배송비 포함)를 어떻게 따르는지는 `isRefundDeductibleMetric` · `isShippingFeeIncludableMetric`가 정한다(계산식과 펼친 창의 막힘이 함께 쓴다, T23). 비율 지표면 `calculateChange` · `addEntries`(전체 대비 차이)의 `ConversionRate` 비교, 몰 값을 더할 수 있는 지표면 `isAdditiveMetric`, 방문자 수가 필요한 지표면 `isVisitorsMetric`
  4. `SageMallSalesTableModel`(`ui/models/`) — `noteText`(총매출만 원 단위 안내)와 `messageDetail`의 미제공 문구(방문고객수 · 그 밖) 비교
  - 원자료 `SageSalesBinDto`(방문자 · 상품주문 수 · 취소/반품 상품주문 수 · 상품 결제액 · 취소/반품 상품액 · 배송비, T23)로 계산할 수 없는 지표면 DTO와 데이터 소스(`infra/mall/SageDemoMallSalesSource`)까지 고쳐야 한다 — 이 목록 밖이다
- 화면 영역 1개 추가 = 패널 1개 + 창의 레이아웃 1줄

**E. 중계 slot 0개**
창이 패널 대신 받아 넘기는 slot을 두지 않는다.

**`SageDashboardController`** (`ui/dashboard/`)
- `QObject`. 몰별 받기 상태 보관, 백그라운드 작업 시작 · 완료 · 취소 조정 — 작업은 `main.cpp`가 넘긴 몰 요청 풀에서 돌린다 (`threads-and-db.md` *몰 요청 풀*)
- 지표와 총매출 기준 전환 `SageSalesBasis`를 들고, 바뀌면 받은 데이터로 다시 계산하도록 `stateChanged`를 낸다(다시 요청하지 않음). 전환 값은 시작할 때 `ISageMallSettingsRepository::salesBasis`로 읽고(작은 ini 조회 — `threads-and-db.md` 예외), 바뀌면 백그라운드에서 `saveSalesBasis`로 저장한다 — 방식은 `threads-and-db.md` *결과 전달 구조*의 「결과를 받지 않는 저장」 (T23)
- **위젯 API 호출 금지** (`setText` / `setModel` 류)
- 상태 변화와 상태 문구는 **signal로 내보낸다** — `stateChanged`는 `SageDashboardPanel`이 자기 slot에서, `statusTextChanged`는 상태 표시줄 패널 `SageStatusBarPanel`이 받는다(T23 — 그 전에는 창의 상태 표시줄 라벨). 상태 표시줄 패널은 `stateChanged`도 받아 「오류 자세히」를 보이거나 숨기고, 누르면 `errorDetailRequested(몰)`을 낸다 — 창은 그 signal을 `SageDashboardPanel::showErrorDetail`에 잇기만 한다(앱 수준 연결). 오류 상세 창은 대시보드 패널이 연다 — 기간 줄 캡션(`SageSalesPeriodBar`가 아는 기간 종류)이 복사 글에 필요해서다

### 증상 지표 (목표가 아니다)

아래 수치는 넘어야 할 선이 아니라 **A~E를 통과했는데도 값이 크면 아직 못 본 책임이 있다**는
역방향 점검 도구다. 수치를 맞추려고 코드를 옮기지 않는다.

| 지표 | 참고값 |
|---|---|
| 창의 업무 위젯 멤버 | 0개 |
| 창 · 패널의 지표 · 몰 종류 분기 | 0곳 |
| 중계 slot | 0개 |

줄 수 · 연결 수 참고값은 Qt 코드가 생긴 뒤 실측해서 정한다.

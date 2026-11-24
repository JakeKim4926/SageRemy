---
name: coding-design
description: >
  SageRemy(C++20/Qt 6 Widgets/SQLite)에서 무엇을 어디에 만들지 결정할 때 반드시 확인하는 구조 설계 skill.
  파일 배치, 계층 분리, 의존 방향, CMake 타깃, 클래스 분할, 확장점 설계, 화면 구성, 스레드 구조를 다룬다.
  IMPORTANT: Claude가 새 파일이나 새 클래스를 만들거나 구조를 변경하는 모든 경우에 반드시 이 skill을 먼저 호출해야 한다. 사용자가 명시적으로 요청하지 않아도 자동으로 트리거된다.
  트리거 조건: 새 파일 생성, 새 클래스 생성, 파일 이동, 폴더 구조 변경, 계층 분리, 리팩토링, 지표 추가, 몰 연결 확인 추가, 화면 추가, 클래스 분할, CMakeLists.txt 수정.
  "폴더 구조", "파일 배치", "파일 위치", "어디에 만들", "어디에 추가", "어디에 두", "구조 변경", "구조 개선", "리팩토링", "계층", "의존", "분리", "분할", "새 클래스", "새 파일", "만들어줘", "추가해줘", "CMake", "CMakeLists", "타깃", "target_link_libraries", "지표 추가", "몰 연결 확인 추가", "화면 추가", "패널", "위젯" 등이 언급되면 이 skill을 트리거한다.
  CRITICAL: 파일을 생성하기 전에 이 skill로 배치를 먼저 확정한다. 배치가 정해진 뒤 코드를 작성할 때는 coding-rules를 함께 따른다.
---

# SageRemy 구조 설계 규칙

이 skill은 **무엇을 어디에 만들지**를 다룬다.
배치가 정해진 뒤 **그 자리에 코드를 어떻게 쓸지**는 `coding-rules`를 따른다.

## 이 규칙이 지키는 목표

프로젝트 목표는 `CLAUDE.md`의 *프로젝트 목표*에, 배경과 결정 이력은 `docs/decisions/MIGRATION_PLAN.md`에 있다.
이 문서의 구조 규칙은 세 목표를 구조 수준에서 지키기 위한 것이다.

- **세 OS에서 같은 코드** — 계층마다 CMake 타깃을 두고, OS 차이는 `CMakePresets.json`에만 둔다
- **디자인 자유도** — 모양은 `SageStyle` 한 곳이 그리고, 화면은 그리는 방법을 모른다
- **품질 = 일관성 · 유지보수** — 지표 · 몰 연결 확인을 하나 추가할 때 창 · 패널을 고치지 않고, 계층 규칙은 빌드가 강제한다

규칙끼리 부딪히거나 문서에 없는 판단이 필요하면 이 목표에 비추어 정하고, 정한 내용은 이 문서에 반영한다.

---

## 프로젝트 전제

| 항목 | 사실 |
|------|------|
| UI 프레임워크 | Qt 6 Widgets |
| 스타일 | 커스텀 `QStyle` (Fusion 기반 `QProxyStyle`) + `QPalette` — QSS 없음 |
| 빌드 | CMake — 계층마다 타깃 하나 |
| 대상 OS | Windows · macOS · Linux — **코드는 하나, 세팅만 다르다** |
| 저장소 | SQLite — QtSql `QSQLITE` 드라이버 |
| 비동기 | `QtConcurrent::run` + `QFutureWatcher` |
| 웹 UI / QML / 플러그인 / 다국어 | **없음** |

이 프로젝트에 존재하지 않는 개념(MFC Doc/View, Win32 메시지, QML, 도킹 프레임워크)을 전제로 한 구조 판단은 하지 않는다.

---

## 폴더 구조 (엄격 적용)

**CRITICAL: 신규 파일은 반드시 아래 구조에 맞는 위치에 배치한다. 임의 위치에 생성하지 않는다.**

```
SageRemy/                                 ← 저장소 루트
├── CMakeLists.txt                      ← 최상위 (project() · 앱 식별 정보 SAGE_* 변수 · 하위 디렉터리 추가 · enable_testing(), T17)
├── CMakePresets.json                   ← OS별 세팅 — OS는 코드가 아니라 여기서 갈린다
├── CLAUDE.md
├── sageremy.ini.example                ← 쇼핑몰 설정 예시 (주석 없음, T21 · `demo_state` 없음 — 처음엔 네 곳 모두 미연동, 데모는 ini에 직접 적은 몰만, T23 PR5). 실제 파일은 AppDataLocation/sageremy.ini — 없으면 처음 실행 때 이 내용으로 만든다 (실행 파일 리소스 :/settings)
├── docs/
│   ├── DEBT_LOG.md
│   ├── RELEASE_NOTES.md
│   ├── decisions/                      ← PR_LOG.md, MIGRATION_PLAN.md, sageremy-ui/ (UI 규격 분류표, T07)
│   ├── plans/done/                     ← 끝난 계획 주제 파일 (이력, sageremy-plan)
│   └── screenshots/<주제 ID>/          ← UI 확인 스크린샷 (git-workflow)
├── tests/                              ← Qt Test. 소스 계층 구조를 따라간다. 계층이 함께 쓰는 도우미는 이 폴더 바로 아래 (SageTestTimeZone.h — 프로세스 시간대 바꾸기, `fix/t23-period-kst`)
│   ├── core/
│   ├── infra/
│   └── ui/                             ← 화면 없이(offscreen) 검증할 수 있는 스타일 · 폰트 · 다이얼로그 키 동작 · 그린 색
├── tools/                              ← 앱이 아닌 개발 도구 (측정 등). SAGE_BUILD_TOOLS=ON일 때만 빌드
│   ├── font-probe/                     ← 도구 1개 = 폴더 1개
│   ├── dialog-capture/                 ← CI 스크린샷 · 끌어서 이동 확인 (Python, screenshots 워크플로)
│   ├── app-icon/                       ← 앱 아이콘 생성 (Python + Pillow → resources/icons)
│   └── rule-check/                     ← 코딩 규칙 기계 검사 (Python 표준 라이브러리, CI static-analysis)
│
└── SageRemy/                             ← 소스 루트
    ├── CMakeLists.txt                  ← 실행 파일 타깃 + 하위 타깃 추가
    ├── main.cpp                        ← 조립 지점 (모든 계층을 아는 유일한 파일)
    │
    ├── define/                         ← sage_define (헤더 전용)
    │   └── SageDefine.h
    │
    ├── common/                         ← sage_common 타깃 폴더 — 아직 없음 (2026-11-10 코드 확인)
    │   └── common/                     ← include 접두사
    │
    ├── core/                           ← sage_core 타깃 폴더
    │   └── core/
    │       ├── auth/                   ← 인증 (세션 · 사용자 서비스 · 저장소 · 해시 경계 인터페이스, T05) — 쓰는 곳 없음, 남김 (T21 PR6, 사용자 결정 2026-11-09)
    │       └── dashboard/              ← 매출 대시보드 — 몰 · 지표 · 기간 타입, 기간 계산 · 집계 · 표기, KST 시간대 `kstTimeZone` · 지금 시각 `currentKstDateTime`(SageDashboardDefine.h — infra · ui가 함께 씀, `fix/t23-period-kst`), 데이터 소스 · 설정 경계 인터페이스 (T21), 몰 API 연결 확인 경계 인터페이스 ISageMallConnectionChecker (T22 · 창이 열 때 채울 저장 값 `savedConnection` — SageMallSavedConnectionDto, `feature/t23-connection-check-saved-values`), 총매출 기준 전환 SageSalesBasis (T23), CAFE24 주문 경로 설정 SageCafe24OrderPlaces · 저장 매출 지우기 경계 ISageMallSalesStore (T23), 몰 받기 오류 종류 SageMallErrorKind(연동 오류 · 로켓그로스 오류 — 상태 DTO · 상태 글에 실림) · 몰 받기 실패 출력 SageMallFetchErrorDto(종류 · 짧은 원인 · 세부 · 요청 · 서버 응답 — 매출 소스 경계 `fetchMallSales` · infra `fetchHourlySales`의 실패 출력, `fix/t23-error-cause-split`) · 취소 · 반품을 다 뺄 수 있는지 `ISageMallSalesSource::canDeductAllRefunds` (`feature/t23-coupang-rocket-growth`) · 「오늘 ~ 현재」의 방문고객수 · 구매전환율 값 · 증감을 다 지난 시간(현재 시 정각)까지 자를지 `SageSalesComparisonScope`(판정 `SageSalesPeriodRange::visitorComparisonScope` · `SageSalesSummary::metricComparisonScope`, 자르기는 `SageSalesSummary` — 받은 칸 목록의 마지막 칸(진행 중인 칸)을 빼고, 새로고침 중 남은 옛 값도 같은 규칙, 차트 시리즈는 자르지 않음, `fix/t23-today-visitor-comparison`)
    │
    ├── infra/                          ← sage_infra 타깃 폴더
    │   └── infra/
    │       ├── SageInfraLog.h · .cpp   ← infra 계층 로그 카테고리 선언 (coding-rules api-shape.md *로그*, `fix/t23-mall-response-guards`)
    │       ├── db/                     ← QtSql 연결 스코프 · DB 오류의 원인 · 세부 SageDbErrorDto(`fix/t23-error-cause-split`) · 저장소가 함께 쓰는 쿼리 준비 · 실행(SageDbQuery, T23 PR5) · 스키마 초기화(`main.cpp`가 앱 시작 때 준비, T23 PR5) · Sage*Repository — 매출 저장소 SageMallSalesRepository(몰 · 날짜 · 시간 칸, T23 PR5), SageUserRepository · SageUser 스키마는 쓰는 곳 없이 남김 (T21 PR6)
    │       ├── file/                   ← (아직 없음 — 도입 시 생성)
    │       ├── auth/                   ← 비밀번호 해시 구현 (ISagePasswordHasher, T05) — 쓰는 곳 없음, 남김 (T21 PR6)
    │       ├── mall/                   ← 쇼핑몰 설정 sageremy.ini (QSettings — 몰 섹션과 총매출 기준 전환 `[sales_basis]`, T23 · 몰 섹션의 연동 정보(키 · CAFE24 refresh token, 평문) — 연결 확인 checker가 연결이 확인되면(측정 전) 저장, `SageMallSettingsRepository`에만 있음, T23 PR5) · 데모 매출 데이터 소스 (T21), 몰별 API 연결 확인 checker · 동기 HTTP(SageMallHttp) · bcrypt(네이버 서명) (T22), 연결 성공 뒤 몰별 API 측정(Sage*ApiProbe) · 측정 파일(SageMallProbeReport) · 몰별 요청 간격(SageMallRequestLimiter, `main.cpp` 소유) · 429 재시도(SageMallHttp) (T23) · GET 일시 오류(5xx · 네트워크 · 끊긴 본문 · 시간 초과) 한 번 재시도 — 재시도 차례가 멈춤이면 처음 응답, 재시도도 오류 폭주 집계에 듦(SageMallHttp, `fix/t23-mall-response-guards`), 저장 소스 SageStoredMallSalesSource(저장된 날은 DB, 빠진 날 · 최근 7일만 몰에 요청 · 「오늘」과 어제 비교 · 끝 시각(지금 − 5초) · 일별 칸, T23 PR7 · 방문자를 줄 수 있는 몰이면 방문자가 NULL로 저장된 날도 다시 요청, T23 PR9) · 그것이 감싸는 실제 몰 소스 인터페이스 ISageMallHourlySalesSource(`fetchHourlySales` — 끝 시각까지 날마다 24칸, T23 PR7 · 방문자를 줄 수 있는지 `canProvideVisitors` — CAFE24만 참, T23 PR9 · 취소 · 반품을 다 뺄 수 있는지 `canDeductAllRefunds` — 쿠팡만 거짓, `feature/t23-coupang-rocket-growth`) · 요청 SageHourlySalesRequest(날짜 범위 · 받을 끝 시각 · 그날 창 끝 `dayWindowEnd` — 그날 끝과 받을 끝 시각 중 이른 쪽, 몰 소스가 함께 씀, T23 PR7 · 0인 24칸 날 `emptySalesDay` · 그 목록 `emptySalesDays` · 날짜의 목록 순번 `salesDayIndex` — 네이버 · 쿠팡 · CAFE24 소스가 함께 씀, T23 PR8 · `refactor/empty-sales-days`) · 일 DTO SageSalesDayDto(저장소와 함께 씀) (T23 PR5), 네이버 주문 소스 SageNaverMallSalesSource(ISageMallHourlySalesSource 구현 — 조건형 상품주문 조회를 결제일 24시간 창 · 페이지별로 받아 시간 칸으로 합산, 방문자 미제공) (T23 PR6), 쿠팡 주문 소스 SageCoupangMallSalesSource(ISageMallHourlySalesSource 구현 — 발주서를 하루 앞으로 넓힌 31일 이하 묶음 · 상태 6개 · nextToken 페이지로 받아 paidAt(KST) 시간 칸으로 합산, 방문자 미제공) (T23 PR7) · 로켓그로스 주문(rg/orders)을 결제일 29일 덩어리 · 종료일 + 1 · nextToken 페이지로 더 받아 paidAt(KST) 시간 칸에 더함, orderId + vendorItemId로 한 번만, 로켓그로스 전용 요청 간격 제한기(1300ms, `main.cpp` 소유)로 보냄, 받지 못하면 쿠팡 전체를 로켓그로스 오류로 끝냄, 취소 · 반품을 다 뺄 수 없음(`canDeductAllRefunds` 거짓) (`feature/t23-coupang-rocket-growth`), CAFE24 access token 공급 SageCafe24AccessTokenSource(유효시간 동안 기억, refresh token 재발급은 한 번에 하나 · 받자마자 ini에 저장 — 몰 소스가 씀, T23 PR8), 몰 받기 오류의 원인 · 세부 담기 SageMallErrorDetail.h(앱 안 오류 `mallAppError` · 받은 응답 값 오류 `mallResponseValueError` — 모두 서버 응답 상태를 정해 만든다, `fix/t23-server-response-states` · `appendMallErrorDetail` · `mallErrorLine` — 몰 소스 · 설정 저장소 · 연결 확인이 함께 씀, 잇기 자체는 core `SageSalesFormatter::joinedErrorText`, `fix/t23-error-cause-split`), 서버 응답 미리보기 · 키 · 토큰 가리기(`SageMallHttp::serverResponsePreview` · `maskedSecrets`, `fix/t23-error-cause-split`) · 서버 응답 상태 정하기(`SageMallHttp::responseError` · `setServerResponse` · `resolveResponseValueError`, `fix/t23-server-response-states`), 몰 응답 값 표기 SageMallJsonValue.h(오류 문구의 `Value=값 (JSON 형)` — 쿠팡 · CAFE24 소스 · 쿠팡 연결 확인이 함께 씀, JSON 값이 정수인지 `isMallJsonWholeNumber` — 쿠팡 · CAFE24 소스, JSON 형 이름 `mallJsonTypeName` — CAFE24 측정도 씀, `fix/t23-mall-response-guards`), 데이터 확인 기록 SageMallDataCheckLog(몰 응답에서 읽을 수 있지만 예상과 다른 값을 받은 그대로 쓰고 AppDataLocation `logs/data-check.log`에 한 줄씩 남김 — 1 MB 넘으면 `.1`로, `main.cpp` 소유 · 네이버 · 쿠팡 · CAFE24 몰 소스가 씀, 응답을 읽는 정적 함수가 모으는 SageMallDataCheckNoteDto, `fix/t23-show-received-values`), CAFE24 주문 소스 SageCafe24MallSalesSource(ISageMallHourlySalesSource 구현 — 결제일 기준 주문을 31일 이하 묶음 · limit 1000 · offset 페이지로 받아 주문경로가 스마트스토어 · 쿠팡이 아닌 주문을 payment_date(KST) 시간 칸으로 합산, 교환 원래 줄 제외 (T23 PR8 · 실기 2026-11-17) · 묶음마다 `orders/count`를 먼저 받아 받은 order_id(중복 제거)가 적으면 받은 것 그대로 + 데이터 확인 기록, 입금전(N00 · N02) 품주는 그대로 세고 기록 (`fix/t23-show-received-values` · `fix/t23-mall-response-guards`) · 날마다 시간별 방문자를 Analytics `visitors/view`로 받음, 방문자 요청이 실패하면(403 · 5xx · 응답 형식 등) 방문자만 미제공 + 경고 로그, 단 그 요청의 토큰 재발급이 refresh token 저장 실패 · 인증 만료(`invalid_grant`)면 받기 전체 실패 (T23 PR9 · 실기 2026-11-17 · `fix/t23-mall-response-guards`)), 몰 소스 라우터 SageMallSalesSourceRouter(`main.cpp`가 컨트롤러에 넘기는 몰 소스 — 몰마다 `demo_state`가 있으면 데모, 아니면 조립된 실제 소스(저장 소스로 감쌈)와 필수 키가 있으면 그 소스, 나머지는 미연동. 데모와 키가 둘 다 있으면 데모 우선) · 몰별 필수 키 표 SAGE_MALL_REQUIRED_CREDENTIAL_KEYS(`isLinked` = `demo_state` 또는 필수 키, 라우터와 같은 판정 `hasRequiredCredentials`) (T23 PR6)
    │       ├── office/                 ← (문서 처리 도입 시 생성)
    │       └── platform/               ← (승인된 OS 전용 코드만. 승인 시 생성)
    │
    ├── ui/                             ← sage_ui 타깃 폴더
    │   └── ui/
    │       ├── SageUiLog.h · .cpp      ← ui 계층 로그 카테고리 선언 (coding-rules api-shape.md *로그*, T21)
    │       ├── window/                 ← SageMainWindow
    │       ├── panels/                 ← Sage*Panel
    │       ├── dialogs/                ← Sage*Dlg
    │       ├── widgets/                ← 커스텀 위젯 · delegate
    │       ├── models/                 ← item model · model과 위젯이 함께 쓰는 표시 타입 (SageResultTotalCell.h — 표 합계 줄, T21 PR7)
    │       ├── style/                  ← SageStyle · 팔레트 · SageDesignDefine.h · 여러 위젯이 함께 쓰는 그리기 조각 (SageTableRowPainter 등, T21 — sageremy-ui widgets.md)
    │       └── dashboard/              ← SageDashboardController — 매출 대시보드 몰별 받기 · 취소 · 상태 문구 (T21), CAFE24 주문 경로 변경(지우고 다시 받기, T23)
    │
    ├── resources/                      ← 폰트 · 아이콘 · 폰트 라이선스 (실행 파일 타깃에 등록)
    └── packaging/                      ← OS별 배포 틀 (windows/ 버전 리소스, linux/ .desktop, T18 설치 설정) — CMake가 configure_file로 채운다
```

`core/core/`처럼 폴더가 겹치는 이유는 `references/cmake-targets.md`에 있다.

---

## 계층 의존 방향 (위반 금지)

```
ui  ──→  core  ←──  infra
 │         │          │
 └────→ common ←──────┘

main.cpp — 모든 계층을 조립한다
```

- **`ui`는 `core`를 호출한다.** `infra`를 모른다.
- **`core`는 아무것도 호출하지 않는다.** `infra`가 필요하면 `core`가 정의한 경계 인터페이스를 통해 주입받는다.
- **`infra`는 `core`의 경계 인터페이스를 구현한다.**
- `common`은 어떤 계층에도 의존하지 않는다.
- **`main.cpp`만** 모든 계층을 안다. `infra` 구현체를 만들어 `core`에 주입하고, 그 결과를 `ui`에 넘긴다.

이 방향을 CMake 타깃이 강제하는 방식과 경계 인터페이스 규칙은 `references/cmake-targets.md`에 있다.

---

## 상황별 요약

### 파일 · 클래스를 추가할 때
1. *배치 결정 순서*로 계층과 폴더를 정한다
2. 그 계층 타깃의 `CMakeLists.txt` 소스 목록에 등록한다 → `references/cmake-targets.md`
3. core가 infra 기능을 써야 하면 core에 경계 인터페이스를 둔다 → `references/cmake-targets.md`
4. 화면(창 · 패널 · 다이얼로그)이면 → `references/ui-composition.md`
5. 표를 보여주면 → `references/model-view.md`
6. 모양을 바꾸거나 커스텀 위젯을 그리면 → `references/style.md`
7. 백그라운드 작업 · DB 접근 · 앱 공통 객체가 필요하면 → `references/threads-and-db.md`
8. core · infra 클래스면 `tests/`의 같은 계층 경로에 테스트를 추가한다. ui는 화면 없이(offscreen) 검증할 수 있는 것만 테스트한다 — 스타일 · 폰트, 다이얼로그의 키 동작 · 크기, `grab()`으로 뜬 그림의 색
9. 지표 · 몰 연결 확인을 추가하면 `references/ui-composition.md` 완료 기준 D의 목록만 고친다. 그 밖에 고칠 곳이 생기면 확장점이 없다는 신호다

### 구조를 수정할 때
1. `target_link_libraries`를 바꿔야 할 것 같으면 **멈추고 승인을 받는다** — 배치가 잘못됐다는 신호다
2. 한 클래스의 책임이 늘어나면 완료 기준 A~E로 점검한다 → `references/ui-composition.md`
3. 패널을 나눌 때는 위젯 · 레이아웃 · 연결을 한 번에 옮긴다 → `references/ui-composition.md`
4. core · infra 클래스의 동작이 바뀌면 대응 테스트를 고친다

### 파일을 옮길 때
`references/cmake-targets.md`의 *파일 이동 시* 체크리스트를 따른다.

### 파일 · 클래스를 삭제할 때
1. 그 계층 타깃의 `CMakeLists.txt` 소스 목록에서 지운다
2. `tests/`의 대응 테스트를 지운다
3. 그 파일을 include하던 곳이 남지 않았는지 확인한다
4. 경계 인터페이스의 마지막 구현을 지우면, 인터페이스와 `main.cpp`의 조립 코드도 함께 지운다
5. 코드 안의 참조(상수 · `connect` 등) 정리는 `coding-rules`의 *코드를 삭제할 때*를 따른다

---

## 배치 원칙

1. **`core/`** — `Qt::Core`만 쓴다. 업무 규칙, 업무 흐름(대시보드 기간 계산 · 집계 · 표기), DTO, 경계 인터페이스만 배치한다.
2. **`infra/`** — SQLite, 파일 시스템, 외부 프로세스, (도입 시) 문서 처리. 외부 의존을 여기서 끝낸다.
3. **`ui/`** — 위젯, 창, 다이얼로그, model, delegate, 스타일. SQL 실행, 파일 파싱, 문서 생성 금지.
4. **`common/`** — 도메인을 모르는 순수 유틸리티만. Qt가 이미 제공하는 기능은 여기에 만들지 않는다.
5. **`define/`** — `SageDefine.h` 하나. 모든 계층이 공유하는 상수와 `enum class`.
6. **신규 파일 생성 시** — 위 구조에서 속할 폴더를 먼저 확정한 후 생성한다.

### 배치 결정 순서

새 코드를 어디에 둘지 판단할 때 아래 순서로 묻는다.

1. `QWidget` · `QDialog` · item model · delegate를 상속하거나 화면을 다루는가 → `ui/`
2. SQLite / 파일 시스템 / 외부 프로세스 / 외부 라이브러리를 직접 부르는가 → `infra/`
3. 업무 규칙이나 업무 흐름인가 → `core/`
4. 위 어디에도 속하지 않고 도메인을 모르는 순수 유틸리티인가 → `common/`

2번과 3번이 동시에 해당하면 **둘로 쪼갠다.** 흐름은 `core`, 외부 호출은 `infra`로 나누고
`core`가 경계 인터페이스를 정의한다.

---

## 계층별 책임

### Window / Panel / Dialog (`ui/`)
역할: 사용자 입력 수집, 상태 표시, 위젯 배치, signal 연결

직접 해서는 안 되는 것: SQL 실행, 파일 파싱, 문서 생성, 장시간 동기 작업

### Model / Delegate (`ui/models/`, `ui/widgets/`)
역할: `core`의 데이터를 표시 형태로 바꾼다. **model은 데이터 변환만, 그리기는 delegate가 한다.**

### Service (`core/`)
역할: 업무 흐름 조합, 검증, 실행 단위 관리

### Repository (`infra/db/`)
역할: QtSql로 쿼리 실행, 행 매핑. **SQL 문자열과 QtSql 타입은 Repository 밖으로 나가지 않는다.**
연결은 주입받은 연결 설정으로 작업 안에서 열고 닫는다 (`references/threads-and-db.md`).

### Exporter / Converter (`infra/office/`, 도입 시)
역할: 문서 포맷 세부 처리, 외부 라이브러리 의존 캡슐화

---

## 파일 / 모듈 작성 원칙

- 하나의 클래스는 하나의 주된 책임만 가진다
- 파일 하나에 과도하게 많은 클래스를 넣지 않는다
- `Helper`, `Utils`, `Manager`, `Mgr` 같은 모호한 이름은 쓰지 않는다
- 계층이 서로의 세부 구현을 직접 물지 않도록 한다
- 구현체가 하나뿐인 인터페이스는 만들지 않는다 (경계 인터페이스는 예외 — `references/cmake-targets.md`)

---

## 상세 규칙 파일

| 파일 | 읽을 때 | 담긴 것 |
|---|---|---|
| `references/cmake-targets.md` | 파일을 추가 · 이동 · 삭제할 때, `CMakeLists.txt`를 만질 때, core가 infra 기능을 쓸 때 | include 루트를 가두는 이유 · 타깃 표 · 경계 인터페이스 · 신규 파일 절차 · 이동 체크리스트 · 빌드 정의 |
| `references/ui-composition.md` | 창 · 패널 · 다이얼로그를 만들거나 나눌 때, 지표 · 몰 연결 확인을 추가할 때 | 창 비대화 방지 · 종류별 동작이 답하는 곳 · 화면 클래스 구성 · 탭 · 소유 규칙 · 작성 형태 · 완료 기준 A~E |
| `references/style.md` | 모양을 바꾸거나 커스텀 위젯 · delegate를 그릴 때 | 화면이 그리기를 모르게 하는 구조 · `SageStyle` 스타일 규칙 |
| `references/model-view.md` | 표를 보여줄 때 | model · proxy · header · delegate 책임 분담 |
| `references/threads-and-db.md` | 백그라운드 작업 · DB 접근 · 앱 공통 객체가 필요할 때 | 스레드 역할 · 결과 전달 구조 · DB 연결 · 전역 상태 |

---

## 구조 판단 기준

문서에 없는 세부 판단이 필요할 때는 아래 기준을 따른다.

1. `core`에 `Qt::Gui` / `Qt::Widgets` 의존이 새지 않는가
2. `ui`가 `infra`를 모르는가
3. 지표 · 몰 연결 확인을 하나 추가할 때 `references/ui-composition.md` 완료 기준 D의 목록으로 끝나는가
4. `SageMainWindow`를 수정하지 않고 기능을 추가할 수 있는가
5. 지금 만드는 추상화에 실제 사례가 둘 이상 있는가 (경계 인터페이스는 예외)
6. 클래스 하나가 하나의 책임만 갖는가
7. **위젯 · 연결 · 레이아웃이 같은 클래스에 함께 있는가**
8. **화면 영역을 하나 추가할 때 창을 고쳐야 하는가** (레이아웃 1줄 외에 고칠 것이 있으면 배치가 잘못된 것이다)
9. 세 OS에서 같은 코드로 동작하는가
10. `target_link_libraries`를 바꾸지 않고 해결되는가
11. 표 데이터가 model 한 곳에만 있는가
12. 모양을 바꾸는 코드가 `SageStyle`과 `SageDesignDefine.h` 밖에 없는가

배치를 확정한 뒤 코드를 작성할 때는 **`coding-rules`**(네이밍, 타입, 반환 규약, 소유권 규약, 하드코딩 금지)를 함께 따른다.

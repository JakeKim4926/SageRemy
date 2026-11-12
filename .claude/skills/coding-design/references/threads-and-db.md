# 스레드 · DB 연결 · 전역 상태

`coding-design`의 상세 규칙이다. 백그라운드 작업 · DB 접근 · 앱 공통 객체가 필요할 때 읽는다. 스레드 금지 사항은 `coding-rules/references/ownership-and-threads.md`에 있다.

## 스레드 구조

### UI 스레드가 담당하는 것
- Qt 이벤트 루프
- 사용자 입력 처리
- 위젯 생성 / 배치 / 그리기
- 화면 갱신

### 백그라운드가 담당하는 것
- DB 조회
- 파일 읽기/쓰기
- 문서 처리
- 데이터 파싱 및 변환

예외 (T21 사용자 결정 2026-10-08): 작은 설정 파일 조회(`QSettings` ini — 요청을 시작할 때 몰 연동 여부, `SageDashboardController::requestAll`의 `isLinked`)는 UI 스레드에서 해도 된다.

### 결과 전달 구조

```
UI 스레드 — SageDashboardController
   │  QtConcurrent::run(&몰 요청 풀, 요청 값)
   ▼
백그라운드
   │  DB / 파일 / 문서 처리 — 위젯·UI 객체 접근 없음
   ▼
결과 값  QFuture<T>
   │  QFutureWatcher<T>::finished  (UI 스레드에서 발생)
   ▼
컨트롤러가 결과 값을 읽고 signal 방출 → 패널 slot에서 화면 갱신
```

- 요청과 결과는 **값**으로 주고받는다. 포인터를 스레드 너머로 넘기지 않는다
  - 예외 (사용자 결정 2026-10-03): `main.cpp`가 소유하고 앱 수명 동안 살아 있는 **서비스 · 데이터 소스의 참조**는 람다로 캡처해 넘길 수 있다 (`[&salesSource = m_salesSource, request]` — `SageDashboardController`). 아래 *종료 대기*가 수명을 보장한다. `QObject` · 위젯 · DB 연결은 이 예외에 들지 않는다
- 예외 (사용자 결정 2026-10-03): **모달 다이얼로그 안에서만 쓰는 짧은 작업**(로그인 · 비밀번호 변경의 인증)은 다이얼로그가 `QtConcurrent::run`과 자기를 부모로 둔 `QFutureWatcher`로 직접 돌린다. 컨트롤러를 따로 두지 않는다. 값만 주고받는 규칙은 같다. 몰 연결 확인 창(`SageMallConnectionDlg`)도 같은 방식이지만 아래 *몰 요청 풀*에서 `QPromise`로 돌리고, 닫힐 때(`done`) 확인을 취소한다
- `QFutureWatcher`는 컨트롤러가 부모로 소유한다. 컨트롤러가 먼저 파괴되면 결과는 버려진다 — 수신 창 생존을 따로 검증하지 않는다
- 진행률은 `QPromise<T>`로 보고하고 `QFutureWatcher::progressValueChanged`로 받는다
- **결과를 받지 않는 저장**(화면 설정 값을 ini에 쓰기 — `SageDashboardController::saveSalesBasis`, T23)은 `QFutureWatcher` 없이 앞 저장 뒤에 `QFuture::then(&몰 요청 풀, …)`(Qt 문서 「function will be scheduled on pool」)로 이어 순서대로 쓴다 — 앞 저장이 끝났으면 `QtConcurrent::run(&몰 요청 풀, …)`으로 새로 시작한다. 작업은 값과 앱 수명 참조(위 예외)만 잡고 `this`를 잡지 않는다. 이어진 작업은 앞 작업이 끝날 때 몰 요청 풀에 들어가므로, 이벤트 루프가 끝난 뒤에도 아래 *종료 대기*(몰 요청 풀의 `waitForDone`)가 마지막 저장까지 기다린다
- 백그라운드 작업이 쓰는 서비스는 앱 수명 동안 살아 있어야 한다. **`main.cpp`는 이벤트 루프가 끝난 뒤, 서비스를 파괴하기 전에 실행 중인 백그라운드 작업이 끝나기를 기다린다** — `dashboardController.cancelRequests()` 뒤 몰 요청 풀의 `waitForDone()`

### 몰 요청 풀

사용자 결정 2026-11-11 (T23 PR4).

- 몰 받기(`SageDashboardController::requestMall`) · 연결 확인(`SageMallConnectionDlg`) · 전환 값 저장(`saveSalesBasis`)은 전역 스레드 풀이 아니라 **`main.cpp`가 만든 전용 `QThreadPool` 하나**에서 돈다. `main.cpp`가 `SageDashboardController`와 `SageMainWindow`(→ `SageMallConnectionDlg`)에 참조로 넘긴다
- 크기 = 몰 4곳 동시 받기(`SAGE_MALLS` 개수) + 연결 확인 1(`SAGE_MALL_REQUEST_POOL_CONNECTION_CHECK_THREADS`) + 저장 1(`SAGE_MALL_REQUEST_POOL_SALES_BASIS_SAVE_THREADS`, `SageDefine.h`). 합은 `main.cpp`가 `setMaxThreadCount`에서 낸다 — `SAGE_MALLS`는 동적 초기화 상수라 다른 상수의 초기값으로 쓰지 않는다 (`coding-rules/references/values-and-platform.md`)
- **취소는 HTTP 요청까지 끊는다.** 몰 HTTP(`SageMallHttp::get` · `postForm`)는 취소 확인 함수(`std::function<bool()>` — 작업의 `QPromise::isCanceled`)를 받아, 보내기 전과 기다리는 동안 `SAGE_MALL_CANCEL_POLL_MS`마다 확인하고 취소되면 `QNetworkReply::abort`한다. 취소된 결과는 `SageMallHttpReply::m_isCanceled`로 실패와 구분되고, 취소된 작업의 결과는 버려진다(문구 없음). 몰 소스(`ISageMallSalesSource::fetchMallSales`) · 연결 확인(`ISageMallConnectionChecker::check`)은 받은 취소 확인 함수를 HTTP에 넘긴다 — 데모 소스는 HTTP 없이 같은 주기로 대기를 끊는다(응답 대기는 `SageMallHttp::waitForInterval`)
- 연결 확인 뒤 측정(`Sage*ApiProbe::run`)은 요청 사이 간격을 따로 기다리지 않고 아래 *몰별 요청 간격*에 맡긴다. 취소되면 남은 단계를 건너뛰어 완료 여부 `false`를 돌려준다. checker는 그때 측정 파일을 저장하지 않는다
- **연동 정보 저장** (T23 PR5) — checker는 연결 확인 요청(네이버 토큰 · 주문 조회, 쿠팡 발주서 조회, CAFE24 토큰 · 주문 수 조회)이 성공한 직후, **측정(`Sage*ApiProbe::run`) 전에** 같은 작업 안(몰 요청 풀 스레드)에서 입력 칸 값을 `sageremy.ini`의 그 몰 섹션에 평문으로 쓴다(`SageMallSettingsRepository::saveCredentials` — CAFE24는 토큰 응답의 refresh token · 만료 시각도, 받을 때마다 덮어씀. 사용자 결정 2026-11-12). 측정 중 창을 닫아 취소돼도 저장은 이미 끝나 한 번 쓰면 폐기되는 CAFE24 refresh token을 잃지 않는다(창은 취소된 결과를 버려 알림 없음, 리뷰 R2). 연결 실패 · 연결 확인 전 취소면 쓰지 않는다. 토큰 응답에 `refresh_token` · `refresh_token_expires_at`이 없거나 문자열이 아니면 빈 값으로 덮어쓰고 저장 성공으로 둔다 (구현 때 정함, T23 PR5). 읽기 · 쓰기(`credential` · `saveCredentials`)는 infra만 쓰므로 core 경계 인터페이스 `ISageMallSettingsRepository`에 두지 않고 구체 클래스에만 둔다 — infra 전용 `demoState`와 같다. checker는 `main.cpp`가 소유한 `SageMallSettingsRepository`를 생성자 참조로 받는다(위 앱 수명 서비스 예외). 저장 결과는 `SageMallCredentialsSaveDto`로 창에 돌려주고, 실패하면 창이 연결 · 측정 문구 뒤에 빈 줄(`SAGE_UI_MESSAGE_PARAGRAPH_BREAK`)로 나눈 문단 「연동 정보를 저장하지 못했습니다.」 + 사유를 붙인다 — 측정 파일 저장 실패 사유와 섞이지 않게 (사용자 결정 2026-11-12). 쓸 때마다 `QSettings` 객체를 새로 만들어, 같은 파일에 쓰는 마지막 성공 시각 · 전환 값 저장과 겹쳐도 된다 — Qt 문서 「This guarantee stands even when the QSettings objects refer to the same files on disk」(https://doc.qt.io/qt-6/qsettings.html)
- 취소하는 곳: 컨트롤러는 기간 변경 · 새로고침 · 종료 때 `cancelRequests`(watcher `cancel`), 연결 확인 창은 닫힐 때(`done`) watcher `cancel`. 결과가 없는 future(`isResultReadyAt`가 거짓)는 쓰지 않는다
- 저장 소스(`SageStoredMallSalesSource`, T23 PR5)는 몰 받기 작업 안에서 그대로 돈다 — DB 읽기 · 쓰기와 감싼 몰 소스 요청이 같은 몰 요청 풀 스레드에서 일어나고, 풀 크기는 바뀌지 않는다. 받은 취소 확인 함수를 감싼 소스에 넘긴다. 취소되어도 끝까지 받은 구간은 저장하므로(아래 *매출 저장*), 종료 때 몰 요청 풀의 `waitForDone`이 그 저장까지 기다린다
- 몰 소스(네이버 `SageNaverMallSalesSource`, T23 PR6)는 몰 받기 작업 안(몰 요청 풀 스레드)에서 동기 HTTP로 돈다 — `fetchMallSales` · `fetchHourlySales`를 부를 때마다 토큰을 새로 받고(캐시 안 함, 사용자 결정 2026-11-12) 날마다 페이지를 차례로 받는다. 키는 그때마다 `SageMallSettingsRepository::credential`로 ini에서 읽고, 없으면 미연동 오류로 끝난다
- 로그인 · 비밀번호 변경의 해시 작업(쓰는 곳 없이 남긴 코드)은 전역 풀 그대로다

### 몰별 요청 간격 · 429

사용자 결정 2026-11-11 (T23 PR4).

- **몰별 요청 간격** — 같은 몰의 요청은 몰 받기 · 연결 확인 · 측정이 여러 스레드에서 함께 보내도 앞 요청과 몰별 간격 이상 떨어져 나간다. 간격은 `SAGE_MALL_REQUEST_INTERVALS_MS`(네이버 `SAGE_NAVER_REQUEST_INTERVAL_MS` 500 · 쿠팡 `SAGE_COUPANG_REQUEST_INTERVAL_MS` 250 · CAFE24 `SAGE_CAFE24_REQUEST_INTERVAL_MS` 500, PR1 측정 값을 공용으로 올림 — `infra/mall/SageMallDefine.h`). 표에 없는 몰은 기다리지 않는다
- 간격은 **`SageMallRequestLimiter`**(`infra/mall`)가 지킨다. 몰마다 다음 차례 시각(`QDeadlineTimer`)을 `QMutex` 안에서 예약만 하고, 기다리기는 잠금 밖에서 `SageMallHttp::waitForDeadline`으로 `SAGE_MALL_CANCEL_POLL_MS`마다 취소를 확인하며 한다. 취소되면 바로 끝나고, 예약한 차례는 돌려받지 않는다
  - 소유 · 수명: 상태(예약 시각)를 가진 앱 공통 객체라 *전역 상태* 규칙대로 **`main.cpp`가 몰 요청 풀보다 먼저 만들어 소유**하고(풀 · 작업보다 늦게 파괴), checker 생성자에 참조로 넘긴다. checker는 측정(`Sage*ApiProbe::run`)에 넘긴다. 앞으로의 몰 소스(PR6 ~ PR8)도 생성자로 받는다
- **HTTP 경로가 처리한다** — `SageMallHttp::get` · `postForm`이 몰과 제한을 받아 보내기 전에 차례를 기다리고, 아래 429 재시도도 그 안에서 한다. 호출하는 쪽(checker · 측정 · 몰 소스)은 간격 · 재시도를 따로 다루지 않는다
  - 요청은 값이 아니라 **만드는 함수**(`std::function<QNetworkRequest()>`, `postForm`은 본문을 만드는 `std::function<QByteArray()>`도)로 넘긴다. 차례가 온 뒤 보낼 때마다 새로 만들어, 다시 보낼 때도 서명 시각(쿠팡 signed-date · 네이버 토큰 timestamp)이 새로 찍힌다 (사용자 결정 2026-11-11). 서명이 없는 요청도 같은 경로다
- **429 — 사용자 결정 A** — 응답이 429이면 서버가 알려 준 대기 시간(초)이 있을 때만 그 시간을 기다린 뒤 **한 번** 다시 보낸다(다시 보낼 때도 요청 간격을 지난다). 대기 시간은 `Retry-After` · CAFE24 `X-Cafe24-Call-Remain` · `X-Cafe24-Time-Remain`(둘 다 「재개까지 초」) 헤더의 0 이상 정수(초)이고, 여럿 있으면 가장 긴 것을 쓴다. 0초는 「바로 풀림」으로 보고 다시 보낸다 — 다른 헤더가 더 길면 긴 쪽이 이긴다 (세 헤더 · 긴 쪽 · 0초, 사용자 결정 2026-11-11 — CAFE24는 차단 중에 부르면 차단이 길어진다). 음수는 잘못된 값이라 대기 시간이 없는 것으로 본다 (구현 때 정함, T23 PR4). 대기 시간이 없거나(헤더 없음 · 숫자가 아님 · 음수 — `Retry-After`의 날짜 형식 포함) `SAGE_MALL_CONNECTION_TIMEOUT_MS`(15초)보다 길면 다시 보내지 않고, 다시 보낸 요청도 429면 그대로 실패로 끝낸다 — 문구는 기존 실패 경로(`SageMallHttp::failureMessage`, 「연결 실패 (HTTP 429)」). 재시도 대기도 취소를 받는다
  - 판단은 응답만 받는 순수 함수 `SageMallHttp::retryDecision`(429 여부 · 대기 ms · 재시도 여부)에 있고, 표로 테스트한다
  - 쿠팡 「5초에 오류 20건 → 10분 멈춤」은 쿠팡 소스(PR7)에서 정한다

### DB 연결

**DB 연결은 연 스레드에서만 쓸 수 있다** (Qt 공식 제약). `QtConcurrent`는 스레드 풀의 임의 스레드에서 작업을 돌리므로:

- 작업마다 **고유한 연결 이름**으로 연결을 열고, 작업이 끝나면 닫는다 — `infra/db/`의 RAII 연결 스코프가 이 순서를 보장한다
- 연결을 스레드 사이에서 공유하거나, 멤버로 보관해 다음 작업에서 재사용하지 않는다
- 스키마 준비(생성 · 마이그레이션)는 `main.cpp`가 이벤트 루프 시작 전에 수행한다 — `SageSchemaInitializer`, DB 파일은 `AppDataLocation/sageremy.db`(`SageDbConfig::buildDefaultConfig`). 준비하지 못하면 시작 실패 창을 띄우고 끝낸다 (T23 PR5)
- 스키마 버전은 SQLite `PRAGMA user_version`으로 표시한다 — 지금 `SAGE_DB_SCHEMA_VERSION` = 1(`SageUser` + `SageMallSalesHour`). 준비는 없는 테이블만 만들고(`CREATE TABLE IF NOT EXISTS`) 지금 버전이 `SAGE_DB_SCHEMA_VERSION`보다 낮을 때만 버전을 쓴다 — 더 높은 버전(다음 앱이 만든 DB)은 막지 않고 그대로 둔다(리뷰 2회차 R1). 그래서 `SageUser`만 있던 버전 0 DB도 그대로 1이 된다. 다음 스키마 변경은 버전을 올리고 이전 버전에서 옮기는 단계를 준비에 더한다 (리뷰 제안 S2, T23 PR5)

### 매출 저장

T23 PR5. 사용자 결정은 날짜를 적고, 구현 때 정한 것은 「구현 때 정함」으로 적는다.

- **저장 단위** — 몰 · 날짜 · 시각(1시간 칸)마다 `SageSalesBinDto`의 값 6개. 테이블 `SageMallSalesHour`, 키 (`mall` = 몰 섹션 이름 `mallSectionName`, `sales_date` = ISO 날짜, `sales_hour` = 0 ~ 23). 시간 단위 저장은 승인된 PR5 계획(2026-11-12)이다. 방문자를 주지 않는 몰(`m_isVisitorsProvided` 거짓)은 `visitors`를 NULL로 쓰고, 읽을 때 NULL이 있는 날은 방문자 미제공 · 0으로 돌려준다 (구현 때 정함, T23 PR5). 저장소는 `SageMallSalesRepository`(`infra/db`) — 날짜 범위 읽기와 날짜 단위 바꿔 쓰기(트랜잭션)만 하고, SQL · QtSql 타입은 밖으로 내지 않는다
- **저장 소스** — `SageStoredMallSalesSource`(`infra/mall`)가 `ISageMallSalesSource`를 구현해 실제 몰 소스(`ISageMallHourlySalesSource` — `ISageMallSalesSource` + 날짜 범위의 시간 칸 받기 `fetchHourlySales`)를 감싼다. 이 인터페이스 · 요청 `SageHourlySalesRequest` · 일 DTO `SageSalesDayDto`는 `infra/mall`에 둔다 — 쓰는 쪽(저장 소스 · 저장소)과 구현하는 쪽(몰 소스 PR6 ~ PR8)이 모두 infra라 core 경계가 아니다(`cmake-targets.md` *계층 경계 인터페이스*), 몰 소스가 여럿으로 계획되어 구현보다 먼저 인터페이스를 둔다 (`cmake-targets.md` *계층 경계 인터페이스*의 예외, 사용자 결정 2026-11-12)
  - **`fetchHourlySales` 계약** — 요청한 날마다 `SageSalesDayDto` 하나에 시간 칸 정확히 `SAGE_SALES_HOURS_PER_DAY`(24)개(0시부터)를 돌려준다. 응답에 주문이 없는 날도 0인 24칸으로 채운다. 저장소 `saveDays`는 24칸이 아닌 날이 하나라도 있으면 아무것도 쓰지 않고 실패(`SAGE_DB_ERROR_HOUR_BIN_COUNT`)를 돌려주고, 스키마도 `sales_hour BETWEEN 0 AND 23` CHECK로 막는다 (리뷰 제안 S3, T23 PR5)
  - 일 단위 구간: 요청 기간 + 비교 기간의 날짜 가운데 **저장되지 않은 날과 최근 `SAGE_SALES_REFUND_CHANGEABLE_RECENT_DAYS`(7)일(오늘 포함)** 만 받는다 — 취소 · 반품이 나중에 바뀌므로 최근 7일은 매번 다시 받는다 (사용자 결정 2026-11-12). 받을 날을 연속 구간으로 묶어 **구간마다 `fetchHourlySales` 한 번** (구현 때 정함, T23 PR5). 일 값은 시간 칸 24개의 합이다
  - 받은 날 가운데 **오늘보다 앞선 날만 저장**한다 — 오늘은 아직 끝나지 않아 시간 칸이 덜 찼다 (사용자 결정 2026-11-12)
  - 긴 기간을 받다가 실패 · 취소되면 **끝까지 받은 구간은 저장하고 실패 · 취소된 구간만 버린다**. 결과는 그대로 실패 · 취소로 돌려준다(화면에는 실패). 저장도 실패하면 저장 오류를 돌려준다 (사용자 결정 2026-11-12, 리뷰 제안 S1)
  - 「오늘」(시간 단위 구간)은 저장 없이 감싼 소스의 `fetchMallSales`에 그대로 넘긴다 — 오늘 · 어제가 늘 다시 받는 범위이고, 비교의 「어제 같은 시각」은 시간 칸보다 잘게 잘라야 하기 때문이다 (구현 때 정함, T23 PR5)
  - 과거 데이터는 사용자가 고른 기간(+ 비교 기간)만 받아 저장한다. 처음 연동 때 미리 받지 않는다 (사용자 결정 2026-11-12)
- **데모 소스는 감싸지 않는다** — 데모 값이 실제 저장소에 쌓이면 실제 몰로 바꾼 뒤에도 7일보다 오래된 날은 데모 값이 그대로 그려진다. `SageDemoMallSalesSource`는 `ISageMallSalesSource`만 구현한다 (구현 때 정함, T23 PR5)

### 전역 상태

**전역 인스턴스와 싱글턴을 두지 않는다** (함수 안 `static` 인스턴스 포함).
- 예외: 바뀌지 않는 값을 미리 만들어 두는 **함수 안 `static thread_local const`**(예: 상수 패턴으로 만든 `QRegularExpression` — clazy `use-static-qregularexpression`)는 허용한다. `thread_local`로 스레드마다 하나씩 둔다 — Qt 문서는 `QRegularExpression`에 「All functions in this class are reentrant.」라고만 적어(https://doc.qt.io/qt-6/qregularexpression.html), 스레드마다 다른 객체를 쓰는 것은 안전하지만 같은 객체를 여러 스레드가 함께 쓰는 것은 보장하지 않는다. 몰 연결 확인처럼 `QtConcurrent` 작업 스레드에서 불리는 함수도 그대로 쓸 수 있다. 이름은 지역 변수처럼 camelCase다 (`coding-rules/references/naming.md`). 서비스 · 세션 · 설정처럼 상태나 의존성을 가진 객체는 이 예외가 아니다 (사용자 결정 2026-11-10)

DB 연결 설정(경로 · 옵션), 서비스, 인증 세션 같은 앱 공통 객체는 **`main.cpp`가 소유하고 생성자 인자로 주입한다.**
DB **연결** 자체는 스레드에 묶이므로 주입하지 않는다 — 연결 설정을 주입받은 Repository가 작업 안에서 연다.
필요한 객체를 전역에서 꺼내 쓰지 않는다 — 생성자 목록이 그 클래스의 의존성 목록이다.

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

예외 (T21 사용자 결정 2026-10-08): 작은 설정 파일 조회(`QSettings` ini — 요청을 시작할 때 몰 연동 여부, `SageDashboardController::requestAll`의 `isLinked` — `demo_state`와 필수 키를 읽는다, T23 PR6)는 UI 스레드에서 해도 된다.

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
  - **API 주소** — checker와 측정(`Sage*ApiProbe::run`)도 매출 소스처럼 주소를 받는다: 네이버 · 쿠팡은 생성자 첫 인자 `host`(쿠팡 서명 요청 `signedRequest(host, …)`도), CAFE24는 `buildApiUrl` · `buildAnalyticsApiUrl` 함수. 앱(`main.cpp`)은 `SAGE_NAVER_API_HOST` · `SAGE_COUPANG_API_HOST` · `SageCafe24ConnectionChecker::apiUrl` · `SageCafe24MallSalesSource::analyticsApiUrl`을 넘기고, 테스트는 로컬 서버 주소를 넘긴다 (`test/connection-check-cancel` 2026-11-17)
- **연동 정보 저장** (T23 PR5) — checker는 연결 확인 요청(네이버 토큰 · 주문 조회, 쿠팡 발주서 조회, CAFE24 토큰 · 주문 수 조회)이 성공한 직후, **측정(`Sage*ApiProbe::run`) 전에** 같은 작업 안(몰 요청 풀 스레드)에서 입력 칸 값을 `sageremy.ini`의 그 몰 섹션에 평문으로 쓴다(`SageMallSettingsRepository::saveCredentials` — CAFE24는 토큰 응답의 refresh token · 만료 시각도, 받을 때마다 덮어씀. 사용자 결정 2026-11-12). 측정 중 창을 닫아 취소돼도 저장은 이미 끝나 한 번 쓰면 폐기되는 CAFE24 refresh token을 잃지 않는다(창은 취소된 결과를 버려 알림 없음, 리뷰 R2). 연결 실패 · 연결 확인 전 취소면 쓰지 않는다. 토큰 응답에 `refresh_token`이 없거나 빈 값 · 문자열이 아니면 그 몰 섹션에 아무것도 쓰지 않고 저장 실패(「토큰 응답에 refresh_token 값이 없습니다.」)로 알린다 — 저장돼 있던 refresh token을 빈 값으로 덮어쓰지 않고, 그 refresh token과 짝이 아닌 새 키도 쓰지 않는다. `refresh_token_expires_at`만 없거나 빈 값 · 문자열이 아니면 그 키만 쓰지 않아 저장돼 있던 만료 시각이 남는다 (사용자 결정 2026-11-12 T23 PR8 결정 4 — PR5의 「빈 값으로 덮어쓰고 성공」을 바꿈. 만료 시각을 남기는 쪽은 구현 때 정함). 판단은 `SageCafe24ConnectionChecker::refreshTokenCredentials` 한 곳이고 아래 *CAFE24 토큰*의 재발급 응답도 같은 함수로 읽는다. 읽기 · 쓰기(`credential` · `saveCredentials`)는 infra만 쓰므로 core 경계 인터페이스 `ISageMallSettingsRepository`에 두지 않고 구체 클래스에만 둔다 — infra 전용 `demoState`와 같다. checker는 `main.cpp`가 소유한 `SageMallSettingsRepository`를 생성자 참조로 받는다(위 앱 수명 서비스 예외). 저장 결과는 `SageMallCredentialsSaveDto`로 창에 돌려주고, 실패하면 창이 연결 · 측정 문구 뒤에 빈 줄(`SAGE_UI_MESSAGE_PARAGRAPH_BREAK`)로 나눈 문단 「연동 정보를 저장하지 못했습니다.」 + 사유를 붙인다 — 측정 파일 저장 실패 사유와 섞이지 않게 (사용자 결정 2026-11-12). 쓸 때마다 `QSettings` 객체를 새로 만들어, 같은 파일에 쓰는 마지막 성공 시각 · 전환 값 저장과 겹쳐도 된다 — Qt 문서 「This guarantee stands even when the QSettings objects refer to the same files on disk」(https://doc.qt.io/qt-6/qsettings.html)
- 취소하는 곳: 컨트롤러는 기간 변경 · 새로고침 · 종료 때 `cancelRequests`(watcher `cancel`), 연결 확인 창은 닫힐 때(`done`) watcher `cancel`. 결과가 없는 future(`isResultReadyAt`가 거짓)는 쓰지 않는다
- 저장 소스(`SageStoredMallSalesSource`, T23 PR5)는 몰 받기 작업 안에서 그대로 돈다 — DB 읽기 · 쓰기와 감싼 몰 소스 요청이 같은 몰 요청 풀 스레드에서 일어나고, 풀 크기는 바뀌지 않는다. 받은 취소 확인 함수를 감싼 소스에 넘긴다. 취소되어도 끝까지 받은 구간은 저장하므로(아래 *매출 저장*), 종료 때 몰 요청 풀의 `waitForDone`이 그 저장까지 기다린다
- 몰 소스(네이버 `SageNaverMallSalesSource`, T23 PR6)는 몰 받기 작업 안(몰 요청 풀 스레드)에서 동기 HTTP로 돈다 — 받은 access token을 유효시간 동안 기억해 다시 쓰고 날마다 페이지를 차례로 받는다 — 「오늘」은 저장 소스가 어제 · 오늘을 따로 부르지만 토큰 요청은 한 번이다 (토큰 기억, 사용자 결정 2026-11-12 — PR6의 「부를 때마다 새로」를 바꿈, T23 PR7). 키는 그때마다 `SageMallSettingsRepository::credential`로 ini에서 읽고, 없으면 미연동 오류로 끝난다
  - 기억은 const `fetchHourlySales`가 여러 몰 요청 풀 스레드에서 불려도 되게 `mutable` 멤버(토큰 · 그 토큰을 받은 키 client_id · client_secret · 만료 `QDeadlineTimer`)를 `mutable QMutex` 안에서만 읽고 쓴다. HTTP는 잠금 밖에서 보낸다 — 두 스레드가 함께 비어 있음을 보면 둘 다 받고 나중 것이 남는다
  - 만료 = 받은 때 + 토큰 응답 `expires_in`(초) − 여유 `SAGE_NAVER_ACCESS_TOKEN_EXPIRY_MARGIN_SECONDS`(60초 — 구현 때 정함, T23 PR7 — 네이버 문서 근거 없음), 시계는 단조 시계(`QDeadlineTimer`, 몰별 요청 간격과 같음)라 생성자에 시계를 받지 않는다. `expires_in`이 없거나 정수가 아니거나(문자열 · 소수 포함) 여유 이하이면 기억하지 않고 그 호출에만 쓴다 (구현 때 정함, T23 PR7 — 네이버 문서 근거 없음) — 판단은 순수 함수 `SageNaverMallSalesSource::accessTokenReuseMs`. 읽은 키가 기억할 때의 키와 다르면(연결 확인으로 새 키 저장) 기억한 토큰을 쓰지 않는다
  - 기억한 토큰으로 보낸 주문 요청이 401이면 그 토큰이 아직 기억에 있을 때만 지우고(다른 스레드가 이미 새로 받았으면 그대로) 새 토큰을 받아 그 요청만 한 번 다시 보낸다. 새로 받은 토큰의 401은 다시 보내지 않고 실패로 끝난다 (구현 때 정함, T23 PR7 — 네이버 문서 근거 없음)
  - 연결 확인 · 측정(`SageNaverConnectionChecker`)은 기억과 상관없이 늘 새 토큰을 받는다
- 몰 소스(쿠팡 `SageCoupangMallSalesSource`, T23 PR7)도 몰 받기 작업 안에서 동기 HTTP로 돈다 — 토큰 없이 요청마다 HMAC 서명을 새로 찍는다(연결 확인과 같은 `SageCoupangConnectionChecker::signedRequest`를 요청 만드는 함수 안에서 불러 다시 보낼 때도 새 서명). 키(`vendor_id` · `access_key` · `secret_key`)는 그때마다 ini에서 읽고, 없으면 미연동 오류로 끝난다
  - 발주서 조회는 요청 날짜를 **하루 앞으로 넓힌** [첫날 − 1, 끝날]을 `createdAtTo − createdAtFrom` 30일 이하 묶음(`SAGE_COUPANG_CREATED_AT_MAX_SPAN_DAYS`)으로 나눠, 묶음마다 상태 6개(`SAGE_COUPANG_ORDER_STATUSES`) × `nextToken` 페이지(`maxPerPage` 50)로 받는다 — `createdAt`이 주문 · 결제 시각 중 어느 기준인지 문서에 없어 전날 만들어져 다음 날 결제된 주문을 잡기 위해서다 (사용자 승인 계획 2026-11-12). 끝날은 받을 끝 시각의 KST 날짜보다 늦지 않게 자른다 — 자정 직후 「오늘」처럼 그 날짜가 첫날보다 앞이면 요청하지 않고 0인 24칸이다
  - 행은 `paidAt`(KST)이 요청한 날 안이고 그날 창 끝 이하일 때만 그 날 · 시 칸에 더하고, 밖이면 **오류가 아니라 건너뛴다** — 일부러 넓혀 받았기 때문이다(네이버는 창 밖 결제 시각이 오류). `shipmentBoxId`(숫자 · 문자열을 같은 키로)로 한 호출 안의 중복을 뺀다 — 상태가 바뀌는 사이 두 상태 목록에 나올 수 있다
- **CAFE24 토큰** (T23 PR8) — CAFE24 몰 소스 `SageCafe24MallSalesSource`(아래)는 access token을 `SageCafe24AccessTokenSource`(`infra/mall`)에서 받는다. 토큰 요청은 2시간에 15회까지라(넘으면 앱 일시 차단, 조사 문서 2-3) 받은 토큰을 유효시간 동안 기억해 다시 쓰고, 없거나 지났으면 ini의 refresh token으로 재발급한다(`grant_type=refresh_token`, Basic 인증 — 연결 확인과 같은 `SageCafe24ConnectionChecker::basicAuthorizedRequest`). 키(`mall_id` · `client_id` · `client_secret`)와 refresh token은 그때마다 ini에서 읽고, 없으면 미연동 오류(`SAGE_MALL_ERROR_UNLINKED`)로 끝난다. 연결 확인 · 측정은 이 소스를 쓰지 않는다(인증 코드로 늘 새 토큰)
  - **재발급은 한 번에 하나** — CAFE24 refresh token은 한 번 쓰면 폐기되므로(공식 문서 `oauth/retoken`) 두 스레드가 같은 refresh token으로 재발급하면 늦은 쪽이 폐기된 토큰을 보낸다. 그래서 기억 확인과 재발급 전체를 `mutable QMutex` 하나(이 소스만 쓰는 잠금) 안에서 한다 — 잠금을 잡은 채 HTTP를 보내고, 기다리던 스레드는 잠금을 얻은 뒤 기억을 다시 보므로 앞 스레드가 받은 토큰을 그대로 쓴다(네이버는 잠금 밖에서 보낸다 — 그쪽은 재발급이 아니라 새 발급이라 겹쳐도 된다). 사용자 결정 2026-11-12 (PR8 계획)
  - **보낸 재발급은 취소로 끊지 않는다** — 취소 확인 함수는 요청을 만들기 전(제한기 차례를 기다리는 동안)까지만 받는다. 본문을 만든 뒤에는 무시해 응답까지 받는다 — 서버가 refresh token을 이미 썼는데 응답을 버리면 새 refresh token을 잃어 다시 인증해야 하기 때문이다. 그래서 그 요청 하나(제한 시간 `SAGE_MALL_CONNECTION_TIMEOUT_MS`, 429면 15초 이하 재시도까지)만큼 취소 · 종료가 늦어질 수 있다 (구현 때 정함, T23 PR8)
  - **즉시 저장** — 응답의 새 refresh token(· 만료 시각)을 받자마자 `saveCredentials`로 쓴다. 단 쓰기 직전에 ini의 refresh token이 이번 재발급에 보낸 값과 같을 때만 쓴다 — 다르면(그사이 연결 확인이 새 인증을 저장함) 쓰지 않고, 받은 access token은 이번 받기에 쓰고 기억한다(`storedRefreshToken`, DEBT [2026-11-12] 해결). 읽기와 쓰기 사이의 아주 짧은 구간은 남는다(설정 저장소에 비교 후 쓰기 잠금이 없음). 응답 읽기는 연결 확인과 같은 `refreshTokenCredentials`(위 *연동 정보 저장* — `refresh_token`이 없으면 오류이고 아무것도 쓰지 않는다, 만료 시각만 없으면 그 키만 쓰지 않는다)
  - **저장 실패** (사용자 결정 2026-11-12 PR8 결정 3) — 그 몰 받기를 「연동 정보를 저장하지 못했습니다.」 + 사유(`SAGE_UI_MALL_CONNECT_CREDENTIALS_SAVE_FAILED`)로 끝낸다. 옛 refresh token은 이미 폐기됐으므로 새 refresh token을 메모리에 두고(받은 access token도 기억한다), 다음 호출은 재발급 전에 그것을 다시 저장해 본다 — 저장되면 기억한 access token을 그대로 쓰고(토큰 요청 없음), 또 실패하면 같은 오류로 끝난다. 그래서 ini를 쓸 수 없는 동안 새로고침해도 토큰 요청 한도를 쓰지 않는다. 메모리의 refresh token은 키가 바뀌었거나 ini의 refresh token이 그것이 대신한 값도 그것 자신도 아니면(연결 확인이 새로 저장함) 버린다 — ini에서 그것 자신이 읽혀도 다시 저장해 본다. Qt `QSettings`는 저장(sync)에 실패한 값을 프로세스 안 캐시에 남기는데, 설정 저장소는 실패하면 바꾸기 전 값을 다시 써서 캐시를 디스크와 맞춘다(`SageMallSettingsRepository::writeValues`, `fix/settings-save-failure-cache` 2026-11-17) — 그래서 저장 실패 뒤 `credential`은 옛(이미 폐기된) refresh token을 돌려주고, 새 refresh token은 이 메모리에만 남으므로 이 우회가 꼭 필요하다. 「ini에서 그것 자신이 읽힘」은 다른 프로세스가 파일을 쓸 때 정도에만 생긴다. 앱을 끄면 메모리 것은 사라진다 (구현 때 정함, T23 PR8)
  - **유효시간** = 응답 `expires_at − issued_at` − 여유 `SAGE_CAFE24_ACCESS_TOKEN_EXPIRY_MARGIN_SECONDS`(60초 — 네이버와 같은 값, 몰별 상수. 계획 가정). 문서 예시 값에 시간대가 없어 두 값을 같은 형식으로 읽어 차이만 쓴다 — 둘 다 시간대가 없으면 PC 시간대의 일광 절약 시간에 흔들리지 않게 UTC로 읽는다. 둘 중 하나라도 못 읽거나, 하나만 시간대가 있거나, 여유 이하이면 기억하지 않고 그 호출에만 쓴다. 판단은 순수 함수 `accessTokenReuseMs`. 기억은 받은 키 셋이 같을 때만 쓴다
  - **오류** — 400이고 본문 `error`가 `invalid_grant`(refresh token 만료 · 이미 씀)이면 「CAFE24 인증이 만료되었습니다. 연결 확인 창에서 다시 인증하세요.」(`SAGE_UI_MALL_CONNECT_CAFE24_AUTH_EXPIRED`, 사용자 결정 2026-11-12 PR8 결정 5 — 판단은 `isInvalidGrant`), 그 밖의 실패는 `SageMallHttp::failureMessage`, 차례를 기다리다 취소되면 `SAGE_MALL_ERROR_CANCELED`
  - 몰 소스가 기억한 토큰으로 보낸 요청이 401이면 `renewAccessToken(거절된 토큰)`이 그 토큰이 아직 기억에 있을 때만 지우고(다른 스레드가 이미 새로 받았으면 그대로) 같은 잠금 안에서 다시 받는다 — 네이버 401 처리와 같은 방식 (구현 때 정함, T23 PR8)
  - 호스트는 생성자가 받는 API 주소 함수(`buildApiUrl` — 몰 ID · 경로 → URL, 실패 문구)로 정한다. 앱은 `SageCafe24ConnectionChecker::apiUrl`(쇼핑몰 ID 검사 + `https://{mall_id}.cafe24api.com`)을 넘기고, 테스트는 로컬 주소를 돌려주는 함수를 넘긴다 (구현 때 정함, T23 PR8)
- 몰 소스(CAFE24 `SageCafe24MallSalesSource`, T23 PR8)도 몰 받기 작업 안에서 동기 HTTP로 돈다. 생성자는 API 주소 함수(토큰 소스와 같은 `buildApiUrl` — 앱은 `SageCafe24ConnectionChecker::apiUrl`) · Analytics 주소 함수(`buildAnalyticsApiUrl` — 앱은 `SageCafe24MallSalesSource::analyticsApiUrl`, https `ca-api.cafe24data.com`. 테스트가 로컬 서버로 바꾼다, T23 PR9) · 몰별 요청 간격 · 위 토큰 소스(모두 `main.cpp` 소유)만 받는다 — 키와 쇼핑몰 ID는 토큰 소스가 ini에서 읽어 토큰(`SageCafe24AccessToken::m_mallId`)과 함께 돌려주므로 설정 저장소를 따로 받지 않는다 (구현 때 정함, T23 PR8). 키가 없으면 토큰 소스의 미연동 오류로 끝난다
  - 주문 목록(`GET /api/v2/admin/orders`)을 결제일 기준(`date_type=pay_date`)으로 요청 날짜 [첫날, 끝날]을 `end_date − start_date` 30일 이하 묶음(`SAGE_CAFE24_PAYMENT_DATE_MAX_SPAN_DAYS` — 공식 문서 「한 호출에 3개월 이상 검색 불가」보다 짧게)으로 나눠, 묶음마다 `embed=items` · `limit` 1000 · `offset` 페이지로 받는다. 받은 주문 수가 1000보다 적으면 그 묶음의 끝이다(문서에 다음 페이지 표시가 없다 — 계획 가정). 다음 `offset`이 문서 최대 15000을 넘어야 하면 받지 않고 「CAFE24 주문이 너무 많아 한 조회 구간에서 다 받을 수 없습니다.」 오류로 끝낸다. `shop_no`는 보내지 않는다(문서 기본 1 — 멀티쇼핑몰은 대표 쇼핑몰만, 구현 때 정함). 끝날은 받을 끝 시각의 KST 날짜보다 늦지 않게 자르고, 자정 직후처럼 그 날짜가 첫날보다 앞이면 토큰도 받지 않고 0인 24칸이다
  - 주문은 `payment_date`(시간대 필수 — 없거나 못 읽으면 오류)를 KST로 바꿔 요청한 날 안이고 그날 창 끝 이하일 때만 그 날 · 시 칸에 더하고, 밖이면 건너뛴다(쿠팡과 같다 — 결제일로 조회하므로 원래 없어야 하지만 창 끝 뒤 결제는 정상으로 온다). 주문경로 `order_place_id`가 스마트스토어(`shopn`) · 쿠팡(`coupang`)이면 건너뛴다(`SAGE_CAFE24_DUPLICATE_ORDER_PLACE_IDS`) — 마켓플러스 주문연동으로 들어온 그 마켓 주문은 네이버 · 쿠팡 소스와 두 번 세지 않게(CAFE24 개발자센터 공지 186). 그 밖의 경로(자사몰 `cafe24` · `mobile` · `mobile_d` · 네이버페이 `NCHECKOUT` · 다른 마켓 · 값 없음)는 센다. `market_id`로는 거르지 않는다 — 실기 응답에서 네이버페이 자사몰 주문의 `market_id`가 `NCHECKOUT`이었다(사용자 결정 2026-11-17 ③, PR8 결정 1을 바꿈). `order_id`로 한 호출 안의 중복을 뺀다 — `offset` 페이지를 받는 사이 새 결제가 끼면 같은 주문이 다음 페이지에 다시 나올 수 있다 (구현 때 정함, T23 PR8)
  - 품주 `order_status`가 E로 시작(교환 원래 줄, `SAGE_CAFE24_EXCHANGE_STATUS_PREFIX`)이면 금액 · 클레임을 읽기 전에 건너뛴다 — 교환상품은 `N01` 새 줄로 오므로 원래 줄까지 세면 두 번이다(사용자 결정 2026-11-17 ②). 그 밖의 품주 한 줄 = 상품주문 1, 결제액 += 품주 `payment_amount`. `payment_amount`가 null · 빈 글자 · 없음이면(쇼핑몰이 「할인금액 자동계산」을 쓰지 않으면 null — CAFE24 API 문서) `(product_price + option_price) × quantity − additional_discount_price − coupon_discount_price − app_item_discount_amount`로 계산한다 — `product_price`는 필수, 옵션 · 할인 칸이 비면 0, 계산한 값이 0보다 작으면 오류(배송비와 같은 원칙, 사용자 결정 2026-11-17 R4). `claim_quantity`가 null · 빈 글자 · 없음이면 취소 · 반품 완료 상태는 수량 전체, 그 밖은 0(`SAGE_CAFE24_NO_CLAIM_QUANTITY`) — 실기 응답에서 취소 완료 줄이 null이었다(사용자 결정 2026-11-17 ①). 품주 `order_status`가 취소 · 반품 완료(C40 ~ C43 · R40 ~ R43, `SAGE_CAFE24_REFUND_COMPLETED_STATUSES`)일 때만 취소/반품액 += 결제액 × `claim_quantity` / `quantity`, `claim_quantity` ≥ `quantity`이면 취소/반품 상품주문 1(쿠팡 「전량일 때」와 같은 판정, 사용자 결정 2026-11-12 PR8 결정 2). 배송비 = 주문의 `initial_order_amount.shipping_fee − shipping_fee_discount_amount − coupon_shipping_fee_amount`를 주문마다 한 번 — 0보다 작으면 오류다(필드 뜻을 잘못 본 신호라 0으로 두지 않는다, 구현 때 정함). 금액은 문자열(「5000.00」)만 받고, 숫자로 못 바꾸거나 필드가 없으면 오류 — 쿠팡 · 네이버와 같은 원칙이다
  - **방문자** (T23 PR9) — 주문을 다 받은 뒤 주문과 같은 묶음(`paymentDateRanges`)의 **날마다 한 번** Analytics `GET /visitors/view`를 `mall_id`(토큰의 쇼핑몰 ID) · `shop_no=1` · `start_date` = `end_date` = 그날 · `format_type=hour` · `device_type=total` · `limit` 1000(`SAGE_CAFE24_VISITORS_LIMIT`, 문서 최대)으로 받는다(`fetchVisitorDay`) — 실기 응답 항목에 날짜가 없어(측정 2026-11-16) 날짜는 요청한 날로 정한다. 하루는 24칸이라 페이지를 넘기지 않는다(사용자 결정 2026-11-17 R1). 같은 토큰 · 같은 몰 제한기를 쓰고, 기억한 토큰의 401이면 주문과 같이 `renewAccessToken`으로 한 번 다시 보낸다(요청 · 재발급은 `requestPage` 한 곳). 하루 방문자는 시간별 값의 합이다 — 한 방문이 두 시간에 걸치면 양쪽에 세어 조금 많을 수 있다(가정, 사용자 결정 2026-11-12 PR9 결정 2)
    - 응답 읽기(`addVisitors(body, 날짜, days, outError)` — 실기 측정으로 확인: 최상위 키 `view` 하나, 항목 `first_visit_count` · `hour` · `re_visit_count` · `visit_count`): 최상위 JSON 객체에서 값이 배열인 키가 **정확히 하나**면 그 배열을 쓰고, 없거나 둘 이상이거나 객체가 아니면 오류. 항목마다 `hour`(숫자 또는 숫자 문자열, 0 ~ 23) · `visit_count`(숫자 또는 숫자 문자열, 0 이상)를 읽어 요청한 날 · 시 칸의 `m_visitors`에 넣는다(없는 시간은 0, 항목의 날짜는 보지 않음). 읽을 수 없으면 오류, 같은 시가 두 번 나오면 오류. 요청한 날이 요청 날짜 목록 안이면 그날 `m_isVisitorsProvided` 참. 측정(`SageCafe24ApiProbe`)의 배열 키 판정(첫 배열 키)과는 규칙이 달라 공용으로 두지 않았다 (구현 때 정함)
    - 403(문서: scope 권한 없음 — 애널리틱스 미이용도 403인지는 미확인)이면 그 실행의 모든 날을 방문자 미제공(`m_isVisitorsProvided` 거짓, 방문자 0)으로 두고 매출은 그대로 돌려준다 — 앞 날에서 받은 방문자도 버린다. 남은 날은 요청하지 않는다. 그 밖의 실패(새 토큰의 401 · 429 · 5xx · 네트워크 · 응답 형식)는 그 몰 받기 실패다 (사용자 결정 2026-11-12 PR9 결정 1). 자정 직후처럼 묶음이 없으면 방문자도 요청하지 않아 미제공이다
    - 「오늘」 비교의 현재 시 방문자는 오늘은 지금까지, 어제는 한 시간 전체다 — 방문자는 시 단위로만 받아 어제 칸을 같은 분 · 초에서 자를 수 없다(매출은 두 날이 같은 시:분:초에서 끝남, 아래 *매출 저장*). 그래서 매 시 초반에 방문고객수 증감 · 구매전환율 비교가 어제 쪽으로 기운다. 지금대로 둔다 (사용자 결정 2026-11-12, 가정, 리뷰 R2)
- 로그인 · 비밀번호 변경의 해시 작업(쓰는 곳 없이 남긴 코드)은 전역 풀 그대로다

### 몰별 요청 간격 · 429

사용자 결정 2026-11-11 (T23 PR4).

- **몰별 요청 간격** — 같은 몰의 요청은 몰 받기 · 연결 확인 · 측정이 여러 스레드에서 함께 보내도 앞 요청과 몰별 간격 이상 떨어져 나간다. 간격은 `SAGE_MALL_REQUEST_INTERVALS_MS`(네이버 `SAGE_NAVER_REQUEST_INTERVAL_MS` 500 · 쿠팡 `SAGE_COUPANG_REQUEST_INTERVAL_MS` 250 · CAFE24 `SAGE_CAFE24_REQUEST_INTERVAL_MS` 500, PR1 측정 값을 공용으로 올림 — `infra/mall/SageMallDefine.h`). 표에 없는 몰은 기다리지 않는다
- 간격은 **`SageMallRequestLimiter`**(`infra/mall`)가 지킨다. 몰마다 다음 차례 시각(`QDeadlineTimer`)을 `QMutex` 안에서 예약만 하고, 기다리기는 잠금 밖에서 `SageMallHttp::waitForDeadline`으로 `SAGE_MALL_CANCEL_POLL_MS`마다 취소를 확인하며 한다. 취소되면 바로 끝나고, 예약한 차례는 돌려받지 않는다
  - **429 멈춤** (DEBT_LOG [2026-11-12] 반영, 사용자 결정 2026-11-12 — 네이버 대시보드 받기와 연결 확인이 같은 제한기로 동시에 돌 수 있게 되어) — `holdTurnsUntil(몰, 시각)`이 그 몰의 다음 차례와 **멈춤 끝 시각**을 따로 그 시각 뒤로 미룬다(`QMutex` 안에서 각각 지금 값과 그 시각 중 늦은 쪽 — 이미 더 뒤면 앞당기지 않는다). 그 뒤 차례를 잡는 요청은 어느 스레드든 `waitForTurn`에서 결과 셋(`SageMallTurnResult` — 차례 옴 `Ready` · 취소 `Canceled` · 멈춤 `Held`) 가운데 하나를 받는다
    - **미루기 전에 이미 잡아 둔 차례** (DEBT_LOG [2026-11-12] 잡아 둔 차례 반영, T23 PR7 — 방식은 구현 때 정함) — `waitForTurn`은 예약한 차례까지 기다린 뒤 `QMutex` 안에서 그 몰의 멈춤 끝 시각이 아직 지나지 않았는지(`isHeld`) 다시 본다. 지났으면 `Ready`, 남았으면 차례를 다시 예약한다(`reserveTurn` — 아래 15초 규칙대로 멈춤이 15초 넘게 남았으면 `Held`, 아니면 같은 대기열에서 요청 간격을 지켜 다시 기다리고 또 확인). 확인과 다시 예약은 잠금을 따로 잡는다 — 그사이 멈춤이 끝나면 다시 예약한 차례가 바로 오거나 간격만큼 기다릴 뿐 멈춤을 지나 나가지는 않는다. 기다리는 동안 취소는 지금처럼 받는다
    - **15초 넘는 멈춤은 기다리지 않는다** (사용자 결정 2026-11-12, 리뷰 3회차 S2 — 대기 시간이 비정상적으로 크면(`Retry-After: 86400`) 그 몰의 요청이 앱을 다시 켤 때까지 「받는 중」으로 남았다) — `waitForTurn`은 차례를 예약하기 전에(`QMutex` 안에서) 그 몰의 멈춤이 `SAGE_MALL_RETRY_WAIT_MAX_MS`(= `SAGE_MALL_CONNECTION_TIMEOUT_MS`, 15초 — 아래 429 재시도 상한과 같은 상수)보다 길게 남았으면 예약하지 않고 바로 `Held`와 남은 ms(`outHoldRemainingMs`)를 돌려준다. 15초 이하면 예약하고 그 시각까지 취소를 받으며 기다린다
  - 소유 · 수명: 상태(예약 시각)를 가진 앱 공통 객체라 *전역 상태* 규칙대로 **`main.cpp`가 몰 요청 풀보다 먼저 만들어 소유**하고(풀 · 작업보다 늦게 파괴), checker 생성자에 참조로 넘긴다. checker는 측정(`Sage*ApiProbe::run`)에 넘긴다. 앞으로의 몰 소스(PR6 ~ PR8)도 생성자로 받는다
- **HTTP 경로가 처리한다** — `SageMallHttp::get` · `postForm`이 몰과 제한을 받아 보내기 전에 차례를 기다리고, 아래 429 재시도도 그 안에서 한다. 호출하는 쪽(checker · 측정 · 몰 소스)은 간격 · 재시도를 따로 다루지 않는다
  - 요청은 값이 아니라 **만드는 함수**(`std::function<QNetworkRequest()>`, `postForm`은 본문을 만드는 `std::function<QByteArray()>`도)로 넘긴다. 차례가 온 뒤 보낼 때마다 새로 만들어, 다시 보낼 때도 서명 시각(쿠팡 signed-date · 네이버 토큰 timestamp)이 새로 찍힌다 (사용자 결정 2026-11-11). 서명이 없는 요청도 같은 경로다
- **429 — 사용자 결정 A** — 응답이 429이고 서버가 알려 준 대기 시간(초)이 있으면, 먼저 제한기에서 그 몰을 「지금 + 대기 시간」까지 미룬다(위 *429 멈춤* — 다시 보내든 않든, 같은 몰의 다른 요청도 그때까지 나가지 않는다). 그리고 대기 시간이 `SAGE_MALL_RETRY_WAIT_MAX_MS`(15초) 이하일 때만 **한 번** 다시 보낸다 — 따로 기다리지 않고 제한기 차례(미룬 시각 뒤, 요청 간격도 지난다)를 기다려 보내므로 대기는 제한기 한 곳에서만 일어난다. 대기 시간은 `Retry-After` · CAFE24 `X-Cafe24-Call-Remain` · `X-Cafe24-Time-Remain`(둘 다 「재개까지 초」) 헤더의 0 이상 정수(초)이고, 여럿 있으면 가장 긴 것을 쓴다. 0초는 「바로 풀림」으로 보고 다시 보낸다 — 다른 헤더가 더 길면 긴 쪽이 이긴다 (세 헤더 · 긴 쪽 · 0초, 사용자 결정 2026-11-11 — CAFE24는 차단 중에 부르면 차단이 길어진다). 음수는 잘못된 값이라 대기 시간이 없는 것으로 본다 (구현 때 정함, T23 PR4). 대기 시간이 없으면(헤더 없음 · 숫자가 아님 · 음수 — `Retry-After`의 날짜 형식 포함) 미루지도 다시 보내지도 않는다. 15초보다 길면 미루기만 하고 다시 보내지 않는다. 다시 보낸 요청도 429면 그대로 실패로 끝낸다(대기 시간이 있으면 그만큼 다시 미룬다) (구현 때 정함, T23 PR6) — 문구는 기존 실패 경로(`SageMallHttp::failureMessage`, 「연결 실패 (HTTP 429)」). 재시도 대기(제한기 차례 대기)도 취소를 받는다
  - **멈춤이 15초 넘게 남은 동안의 요청** (사용자 결정 2026-11-12, 리뷰 3회차 S2) — 제한기가 `Held`를 돌려주면 `SageMallHttp::get` · `postForm`은 요청을 보내지 않고 남은 ms를 `SageMallHttpReply::m_rateLimitHoldRemainingMs`에 담은 실패 응답을 바로 돌려준다(상태 `SAGE_HTTP_STATUS_NONE`, 취소 아님). `failureMessage`는 그 응답에 「요청 제한으로 %1초 뒤에 다시 요청할 수 있습니다.」(`SAGE_UI_MALL_CONNECT_RATE_LIMIT_HELD`, 초는 올림)를 내고 서버 응답 미리보기는 붙이지 않는다 — 보낸 요청이 없다. 몰 소스 · 연결 확인은 지금처럼 `failureMessage`를 쓰므로 이 문구가 그대로 보인다. 다시 보내는 경로(대기 15초 이하)는 멈춤도 15초 이하라 기다려서 보낸다
  - 판단은 응답만 받는 순수 함수 `SageMallHttp::retryDecision`(429 여부 · 대기 ms · 재시도 여부)에 있고, 표로 테스트한다
- **오류 폭주 멈춤** (T23 PR7) — 제한기는 생성자로 몰별 오류 멈춤 규칙 표 `SAGE_MALL_ERROR_HOLD_RULES`(`SageMallErrorHoldRule` — 넘으면 멈추는 오류 수 · 창 · 멈춤 길이, `infra/mall/SageMallDefine.h`)를 받는다 — 간격 표와 같은 방식이라 테스트가 짧은 규칙을 넣을 수 있다. 지금은 쿠팡만 「5초(`SAGE_COUPANG_ERROR_HOLD_WINDOW_MS`) 안에 오류가 20건(`SAGE_COUPANG_ERROR_HOLD_ALLOWED_ERROR_COUNT`)을 넘으면 10분(`SAGE_COUPANG_ERROR_HOLD_MS`) 멈춤」이다 — 조사 문서 `docs/research/MALL_SALES_API_RESEARCH.md` 2-2 *요청 제한 · 운영*(짧은 시간에 오류가 많으면 IP 차단 403, 5초에 오류 20건이 넘으면 10분 멈춤 권장) 근거. 「넘으면」대로 21건째에서 멈춘다. 표에 없는 몰(네이버 · CAFE24)은 기록하지 않고 멈추지 않는다
  - **「오류」 정의는 가정이다** (사용자 승인 계획 2026-11-12 — 조사 문서에 「오류」가 무엇인지 적혀 있지 않다) — 2xx가 아닌 응답과 네트워크 오류(상태 없음 — 제한 시간 초과 포함). 취소된 요청과 `Held`로 보내지 않은 요청은 세지 않는다. `SageMallHttp`가 보낸 요청마다(429 재시도 포함) 응답을 받은 뒤 `recordError`로 기록한다
  - `recordError`는 `QMutex` 안에서 창이 지난 기록을 지우고 새 기록(창 끝 시각 `QDeadlineTimer`)을 더한 뒤, 창 안 기록 수가 기준을 넘으면 429 멈춤과 같은 경로로 그 몰의 다음 차례와 멈춤 끝 시각을 「지금 + 멈춤 길이」 뒤로 미룬다(이미 더 뒤면 그대로). 10분은 15초보다 길어 그 뒤 요청은 위 *멈춤이 15초 넘게 남은 동안의 요청*대로 보내지 않고 「요청 제한으로 %1초 뒤에 다시 요청할 수 있습니다.」로 바로 실패한다. 멈춘 뒤에도 기록을 비우지 않아, 이미 나가 있던 요청이 창 안에서 오류로 돌아오면 멈춤 끝이 그 시각 + 멈춤 길이로 늘어난다 (구현 때 정함, T23 PR7)
  - 쿠팡 요청 간격이 250ms(초당 4회)이고 제한기가 같은 몰 요청을 간격 이상 떨어뜨리므로, 「5초 안에 오류 21건」은 응답 시각이 몰릴 때만 생긴다 — 이 멈춤은 안전망이다 (리뷰 S1, T23 PR7)

### DB 연결

**DB 연결은 연 스레드에서만 쓸 수 있다** (Qt 공식 제약). `QtConcurrent`는 스레드 풀의 임의 스레드에서 작업을 돌리므로:

- 작업마다 **고유한 연결 이름**으로 연결을 열고, 작업이 끝나면 닫는다 — `infra/db/`의 RAII 연결 스코프가 이 순서를 보장한다
- 연결을 스레드 사이에서 공유하거나, 멤버로 보관해 다음 작업에서 재사용하지 않는다
- 스키마 준비(생성 · 마이그레이션)는 `main.cpp`가 이벤트 루프 시작 전에 수행한다 — `SageSchemaInitializer`, DB 파일은 `AppDataLocation/sageremy.db`(`SageDbConfig::buildDefaultConfig`). 준비하지 못하면 시작 실패 창을 띄우고 끝낸다 (T23 PR5)
- 스키마 버전은 SQLite `PRAGMA user_version`으로 표시한다 — 지금 `SAGE_DB_SCHEMA_VERSION` = 1(`SageUser` + `SageMallSalesHour`). 준비는 없는 테이블만 만들고(`CREATE TABLE IF NOT EXISTS`) 지금 버전이 `SAGE_DB_SCHEMA_VERSION`보다 낮을 때만 버전을 쓴다 — 더 높은 버전(다음 앱이 만든 DB)이면 표를 만들기 전에 버전을 먼저 읽고 아무것도 바꾸지 않은 채 「매출 기록 파일을 더 새 버전의 SageRemy가 만들었습니다」 오류로 끝나고, `main.cpp`가 시작 실패 창을 띄운 뒤 종료한다(`fix/db-reject-newer-schema`, 사용자 결정 2026-11-17 — 리뷰 2회차 R1의 「막지 않음」을 바꿈). 그래서 `SageUser`만 있던 버전 0 DB도 그대로 1이 된다. 다음 스키마 변경은 버전을 올리고 이전 버전에서 옮기는 단계를 준비에 더한다 (리뷰 제안 S2, T23 PR5)

### 매출 저장

T23 PR5. 사용자 결정은 날짜를 적고, 구현 때 정한 것은 「구현 때 정함」으로 적는다.

- **저장 단위** — 몰 · 날짜 · 시각(1시간 칸)마다 `SageSalesBinDto`의 값 6개. 테이블 `SageMallSalesHour`, 키 (`mall` = 몰 섹션 이름 `mallSectionName`, `sales_date` = ISO 날짜, `sales_hour` = 0 ~ 23). 시간 단위 저장은 승인된 PR5 계획(2026-11-12)이다. 방문자를 주지 않는 몰(`m_isVisitorsProvided` 거짓)은 `visitors`를 NULL로 쓰고, 읽을 때 NULL이 있는 날은 방문자 미제공 · 0으로 돌려준다 (구현 때 정함, T23 PR5). 저장소는 `SageMallSalesRepository`(`infra/db`) — 날짜 범위 읽기와 날짜 단위 바꿔 쓰기(트랜잭션)만 하고, SQL · QtSql 타입은 밖으로 내지 않는다
- **저장 소스** — `SageStoredMallSalesSource`(`infra/mall`)가 `ISageMallSalesSource`를 구현해 실제 몰 소스(`ISageMallHourlySalesSource` — 날짜 범위의 시간 칸 받기 `fetchHourlySales`, `ISageMallSalesSource`를 상속하지 않는다, T23 PR7 · 방문자를 줄 수 있는지 `canProvideVisitors`, T23 PR9)를 감싼다. 「오늘」 처리 · 끝 시각 · 일별 칸은 저장 소스 한 곳에 있고, 몰 소스는 「받을 끝 시각까지 날마다 24칸」만 구현한다 (사용자 결정 2026-11-12, T23 PR7). 이 인터페이스 · 요청 `SageHourlySalesRequest` · 일 DTO `SageSalesDayDto`는 `infra/mall`에 둔다 — 쓰는 쪽(저장 소스 · 저장소)과 구현하는 쪽(몰 소스 PR6 ~ PR8)이 모두 infra라 core 경계가 아니다(`cmake-targets.md` *계층 경계 인터페이스*), 몰 소스가 여럿으로 계획되어 구현보다 먼저 인터페이스를 둔다 (`cmake-targets.md` *계층 경계 인터페이스*의 예외, 사용자 결정 2026-11-12)
  - **`fetchHourlySales` 계약** — 요청한 날마다 `SageSalesDayDto` 하나에 시간 칸 정확히 `SAGE_SALES_HOURS_PER_DAY`(24)개(0시부터)를 돌려준다. 응답에 주문이 없는 날도 0인 24칸으로 채운다. 저장소 `saveDays`는 24칸이 아닌 날이 하나라도 있으면 아무것도 쓰지 않고 실패(`SAGE_DB_ERROR_HOUR_BIN_COUNT`)를 돌려주고, 스키마도 `sales_hour BETWEEN 0 AND 23` CHECK로 막는다 (리뷰 제안 S3, T23 PR5)
    - 저장 소스는 `fetchHourlySales`를 부를 때마다(일 단위 구간 · 「오늘」의 어제와 오늘 하루) 받은 날이 요청한 첫날부터 끝날까지 하루씩 순서대로 모두 있는지(`SAGE_MALL_ERROR_RUN_DATES` — 날이 모자라거나 남거나 날짜가 다름), 그 날마다 24칸인지(`SAGE_MALL_ERROR_DAY_HOUR_BIN_COUNT`) 검사해 맞지 않으면 오류로 끝낸다. 검사에 걸린 구간은 받지 못한 구간으로 보아 아래 실패 · 취소 때의 규칙대로 버리고(뒤 구간은 요청하지 않는다), 앞서 끝까지 받은 구간은 저장한다 (리뷰 2회차 R1 · 제안 S3, 구현 때 정함, T23 PR7)
  - **받을 끝 시각** `SageHourlySalesRequest::m_until` (T23 PR7) — 몰 소스는 날마다 창 끝을 「그날 끝」과 이 시각 중 이른 쪽으로 둔다. 저장 소스가 현재 시각에서 `SAGE_MALL_SALES_END_MARGIN_SECONDS`(5초 — 네이버 #10 권장 값을 몰 공통으로, `infra/mall/SageMallDefine.h`)를 뺀 시각을 담는다 — 일 단위 구간도 같은 값이라 오늘이 든 구간은 오늘이 이 시각에서 끝난다. 자정 직후처럼 이 시각이 그날 시작보다 앞이면 그날은 요청하지 않고 0인 24칸이다
    - `m_until`이 무효(`QDateTime::isValid` 거짓)면 몰 소스는 아무것도 요청하지 않고 오류(`SAGE_MALL_ERROR_UNTIL_INVALID`)로 끝낸다 — 0인 칸으로 채우지 않는다. 모든 몰 소스(네이버 · 쿠팡 · CAFE24)가 같은 검사를 한다 (리뷰 2회차 R1, 구현 때 정함, T23 PR7)
  - 일 단위 구간: 요청 기간 + 비교 기간의 날짜 가운데 **저장되지 않은 날과 최근 `SAGE_SALES_REFUND_CHANGEABLE_RECENT_DAYS`(7)일(오늘 포함)** 만 받는다 — 취소 · 반품이 나중에 바뀌므로 최근 7일은 매번 다시 받는다 (사용자 결정 2026-11-12). 받을 날을 연속 구간으로 묶어 **구간마다 `fetchHourlySales` 한 번** (구현 때 정함, T23 PR5). 일 값은 시간 칸 24개의 합이다
  - **방문자 NULL 날 다시 받기** (T23 PR9) — 몰 소스가 방문자를 줄 수 있으면(`ISageMallHourlySalesSource::canProvideVisitors` — 지금은 CAFE24만 참, 네이버 · 쿠팡 거짓), 위 구간을 다 받은 뒤 요청 날짜(비교 기간 포함) 가운데 저장된 날이 방문자 미제공(`visitors` NULL)이고 이번에 받지 않은 날을 연속 구간으로 묶어 다시 받는다 — 7일 창 밖이어도, 받을 날이 하나도 없어도(고른 기간이 모두 저장돼 있음) 받는다. 받은 날의 날짜 · 24칸 검사와 끝까지 받은 구간 저장 규칙은 위와 같다. 방문자를 줄 수 없는 몰(네이버 · 쿠팡)은 다시 받지 않는다 (사용자 결정 2026-11-12 PR9 결정 3 → 방문자를 줄 수 있는 몰이면 저장된 기간도 다시 받음, 사용자 결정 2026-11-12, 리뷰 R1). CAFE24가 403(애널리틱스 미이용 등)이면 NULL로 저장된 기간을 고를 때마다 다시 받는다 — 사용자가 받아들인 대가다(CAFE24는 한 달에 요청 몇 번, 사용자 결정 2026-11-12)
  - 받은 날 가운데 **오늘보다 앞선 날만 저장**한다 — 오늘은 아직 끝나지 않아 시간 칸이 덜 찼다 (사용자 결정 2026-11-12)
  - 긴 기간을 받다가 실패 · 취소되면 **끝까지 받은 구간은 저장하고 실패 · 취소된 구간만 버린다**. 결과는 그대로 실패 · 취소로 돌려준다(화면에는 실패). 저장도 실패하면 저장 오류를 돌려준다 (사용자 결정 2026-11-12, 리뷰 제안 S1)
  - 「오늘」(시간 단위 구간)은 저장하지 않는다 — 오늘 · 어제가 늘 다시 받는 범위이고, 비교의 「어제 같은 시각」은 시간 칸보다 잘게 잘라야 하기 때문이다 (구현 때 정함, T23 PR5). 저장 소스가 어제 · 오늘을 하루씩 `fetchHourlySales`로 받는다(어제 먼저). 오늘의 끝 시각은 위 *받을 끝 시각*이고, 끝이 「지금」이면 어제의 끝 시각은 그것을 KST에서 하루 앞으로 옮긴 시각(두 날이 같은 시:분:초에서 끝남, PR6 결정), 끝 시각을 고른 시간 범위면 오늘과 같은 값이다. 받은 24칸은 데모 소스와 같은 칸 개수 규칙(끝이 「지금」이면 끝 시각의 시까지, 아니면 끝 시각 앞 시까지)으로 자른다 (T23 PR7)
  - 과거 데이터는 사용자가 고른 기간(+ 비교 기간)만 받아 저장한다. 처음 연동 때 미리 받지 않는다 (사용자 결정 2026-11-12)
- **데모 소스는 감싸지 않는다** — 데모 값이 실제 저장소에 쌓이면 실제 몰로 바꾼 뒤에도 7일보다 오래된 날은 데모 값이 그대로 그려진다. `SageDemoMallSalesSource`는 `ISageMallSalesSource`만 구현한다 (구현 때 정함, T23 PR5)
- **조립 — 몰 소스 라우터** (T23 PR6) — `main.cpp`가 매출 저장소 `SageMallSalesRepository` → 몰 소스(네이버 `SageNaverMallSalesSource` · 쿠팡 `SageCoupangMallSalesSource`, T23 PR7 · CAFE24 토큰 소스 `SageCafe24AccessTokenSource` → `SageCafe24MallSalesSource`, T23 PR8) → 몰마다 저장 소스 → 몰 소스 라우터 `SageMallSalesSourceRouter`(데모 소스 · {몰 → 저장 소스} 목록 · 설정 저장소, 모두 비소유 참조) 순서로 만들어 컨트롤러에 넘긴다. 모두 몰 요청 풀보다 먼저 만들어 풀의 `waitForDone` 뒤에 파괴된다(위 *종료 대기*). 라우터는 몰마다 고른다 — `demo_state`가 있으면 데모 소스(데모와 키가 둘 다 있으면 데모 우선, 사용자 결정 2026-11-12), 아니면 그 몰의 실제 소스가 조립돼 있고 필수 키가 모두 있으면 그 소스, 나머지는 미연동 오류(`SAGE_MALL_ERROR_UNLINKED`)
  - 「필수 키가 모두 있음」은 `SageMallSettingsRepository::hasRequiredCredentials` 한 곳이 판정한다 — 몰별 필수 키 표 `SAGE_MALL_REQUIRED_CREDENTIAL_KEYS`(`infra/mall/SageMallDefine.h`, 지금은 네이버 `client_id` · `client_secret`, 쿠팡 `vendor_id` · `access_key` · `secret_key` — T23 PR7, CAFE24 `mall_id` · `client_id` · `client_secret` · `refresh_token` — T23 PR8)의 키가 ini에 모두 있고 비어 있지 않음. 연동 여부 `isLinked`(= `demo_state` 또는 필수 키)와 라우터가 같은 함수를 쓴다. 표에 없는 몰(마켓컬리)은 키가 저장돼 있어도 미연동이다
  - 몰 4곳 받기가 같은 `sageremy.db`에 동시에 쓰는 경우는 `SageMallSalesRepositoryTest::saveDaysFromFourMallsAtOnceSavesEveryDay`(스레드 4개가 시작을 맞춰 31일씩 `saveDays`)가 확인한다 — 연결마다 busy timeout(`SAGE_DB_BUSY_TIMEOUT_MS`) 안에 기다린다

### 전역 상태

**전역 인스턴스와 싱글턴을 두지 않는다** (함수 안 `static` 인스턴스 포함).
- 예외: 바뀌지 않는 값을 미리 만들어 두는 **함수 안 `static thread_local const`**(예: 상수 패턴으로 만든 `QRegularExpression` — clazy `use-static-qregularexpression`)는 허용한다. `thread_local`로 스레드마다 하나씩 둔다 — Qt 문서는 `QRegularExpression`에 「All functions in this class are reentrant.」라고만 적어(https://doc.qt.io/qt-6/qregularexpression.html), 스레드마다 다른 객체를 쓰는 것은 안전하지만 같은 객체를 여러 스레드가 함께 쓰는 것은 보장하지 않는다. 몰 연결 확인처럼 `QtConcurrent` 작업 스레드에서 불리는 함수도 그대로 쓸 수 있다. 이름은 지역 변수처럼 camelCase다 (`coding-rules/references/naming.md`). 서비스 · 세션 · 설정처럼 상태나 의존성을 가진 객체는 이 예외가 아니다 (사용자 결정 2026-11-10)

DB 연결 설정(경로 · 옵션), 서비스, 인증 세션 같은 앱 공통 객체는 **`main.cpp`가 소유하고 생성자 인자로 주입한다.**
DB **연결** 자체는 스레드에 묶이므로 주입하지 않는다 — 연결 설정을 주입받은 Repository가 작업 안에서 연다.
필요한 객체를 전역에서 꺼내 쓰지 않는다 — 생성자 목록이 그 클래스의 의존성 목록이다.

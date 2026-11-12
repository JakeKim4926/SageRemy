# T23 — 실제 매출 데이터 연동 (네이버 · 쿠팡 · CAFE24)

> 이 파일은 구현 지시서다. 위에서부터 순서대로 읽고 따른다.

## 목표
대시보드가 데모 데이터 대신 네이버 스마트스토어 · 쿠팡 윙 · CAFE24의 실제 주문 데이터로 총매출 · 상품결제단가 · 구매전환율 · 방문고객수를 보여 준다. 받은 값은 로컬에 저장해 긴 기간도 빠르게 다시 그린다. 총매출 기준(취소 · 반품 차감, 배송비 포함)은 화면에서 바꿔 볼 수 있다.

## 시작 전에
1. 선행 주제: 없음. 다만 **PR1(실기 측정)은 T22 실기 확인(고객 PC 방문)보다 먼저 끝낸다** — 네이버 · 쿠팡은 등록 IP에서만 응답해 실제 응답은 고객 PC에서만 받을 수 있다. 방문 한 번에 T22 연결 확인과 이 주제의 미확인 값 측정을 함께 한다
2. 스킬: `coding-rules` · `coding-design` · `sageremy-ui` · `git-workflow` · `code-review-expert` · `debt-log-guard`
   - 이 주제의 조사 · 결정 근거: `docs/research/MALL_SALES_API_RESEARCH.md` (몰별 API 사실 · 출처, 4절 결정, 4-1 · 4-2 Claude Design 답, 5절 실기 확인 목록). **PR마다 해당 몰 절을 먼저 읽는다**
   - 보낸 문의 · 회신 원문: `docs/research/MALL_API_INQUIRY_DRAFTS.md`
3. 결정 대기 — 해당 PR 착수 때 사용자에게 확정받는다 (선택지와 권장안을 함께)
   - **PR1** 측정 기능의 형태 — 확정 (*결정 기록* 「PR1 측정 형태」, 사용자 결정 2026-11-11). 새 화면 없음
   - **PR5** 다시 받을 일수 · 과거 받기 방식 · 연동 정보 경로 · 데모 소스 — 확정 (*결정 기록* 「PR5 결정」, 사용자 결정 2026-11-12)
   - **PR7** 쿠팡 로켓그로스 포함 여부 — 고객이 쓰는지 실기 때 확인 (조사 문서 결정 6)
   - **PR8** CAFE24 개발자센터 문의 답 — 개발 중 앱으로 운영 몰을 계속 써도 되는지, 지금 Redirect URI 방식이 정책에 맞는지, Analytics API(방문자) 사용 조건. 답이 오기 전에는 주문 소스만 만들고 방문자는 「미제공」으로 둔다
4. 재확인할 사실 — 몰별 PR 착수 때 조사 문서의 주소 · 필드 · 제한 값을 공식 문서로 다시 본다 (쿠팡 포털은 `developers.coupang.com`, CAFE24 API 명세는 `apidocs.cafe24.com`으로 옮겨졌다. 네이버 공식 문서는 자동 접근이 막혀 GitHub `commerce-api-naver/commerce-api`를 근거로 했다)

## 결정 기록
날짜를 따로 적지 않은 항목은 사용자 결정 2026-11-10. 근거와 선택지는 조사 문서 4절.
- **방문고객수 · 구매전환율** — CAFE24만 받는다. 네이버(통계 API 2026-07-01 종료) · 쿠팡(공개 API 없음)은 「미제공」. 네이버 통계 API가 다시 열리면 붙인다
- **총매출 기준 시각은 결제일**. 취소 · 반품 차감 여부와 배송비 포함 여부를 화면에서 각각 바꾼다
- **주문수는 상품주문 단위**. 「취소 · 반품 차감」을 켜면 취소 · 반품된 상품주문을 주문수에서도 뺀다
- **지표별 적용** — 총매출: 두 전환 모두 / 상품결제단가: 취소 · 반품만(배송비는 늘 뺀다) / 구매전환율: 취소 · 반품만 / 방문고객수: 없음 → 버튼 숨김
- **처음 값** — 취소 · 반품 차감 켬, 배송비 포함 끔. 마지막 값을 `sageremy.ini`에 기억
- **비교 기간도 같은 기준으로** 다시 계산한다 (▲▼ 증감이 같은 기준끼리)
- **로컬 저장은 SQLite**, 오늘과 최근 며칠만 다시 받는다
- **키 · 토큰은 `sageremy.ini`에 평문** — PC에 접근할 수 있는 사람은 키를 볼 수 있다. 구현 때 DEBT_LOG에 위험으로 남긴다. CAFE24 refresh token은 쓸 때마다 바뀌므로 받자마자 덮어쓴다
- **마켓컬리는 대시보드에 남기고 「미연동」** (요약 줄 5칸 유지)
- **전환 UI** — Claude Design 답(조사 문서 4-1 · 4-2, 그림 5a ~ 5e, 규격 21 · 22). 헤더 제목 줄의 펼침 버튼 + 체크박스 2개, 「확인」 없음. 합계 칸 제목은 ①이름 → ②상태별 개수(미연동 → 미제공 순) → ③개수만 → ④괄호 생략 → 말줄임. 제공 몰 1곳일 때도 비중 줄은 둔다. 5a ~ 5e 밖 기존 그림은 마켓컬리 연동 상태 그대로
- **PR1 측정 형태** — 연결 확인 창에서 연결이 되면 같은 토큰으로 측정 요청을 이어서 보낸다(자동 측정, 한 번의 호출). 결과는 바탕화면 (사용자 결정 2026-11-11 — ini 폴더는 맥에서 찾기 어렵고, 실행 파일 폴더는 앱 묶음 · Program Files라 쓸 수 없음)에 `mall-probe-{몰 섹션 이름}-{yyyyMMdd-HHmmss}.txt`(UTF-8)로 저장하고, 성공 알림에 파일 이름을 적는다. CAFE24 Analytics · 매출 리포트 API는 재지 않는다. 측정 기능은 방문 뒤에도 남긴다 (사용자 결정 2026-11-11)
- **작업 순서 — 코드 먼저, 방문은 마지막 한 번** — PR2 ~ PR8을 공식 문서 근거로 먼저 만들고, 마지막에 고객 PC 방문 한 번으로 PR1 측정 · 세 몰 실제 테스트를 함께 한다. 방문 전 준비(TLS)도 그 방문 직전에 한다. 몰 소스의 미확인 값(페이지 크기 최대값 · 과거 조회 한도 · 필드 이름 등)은 방문 때 맞춘다 (사용자 결정 2026-11-11)
- **PR2 결정** — 취소 · 반품 때 환불되는 배송비는 따로 다루지 않는다(배송비는 차감 대상 아님, 결제된 배송비를 그대로 더함). 데모 소스의 취소/반품액 · 취소 상품주문 수 · 배송비는 0 — 데모 숫자는 전환과 상관없이 지금 그대로 (사용자 결정 2026-11-11)
- **PR5 결정** — 최근 7일(오늘 포함)은 매번 다시 받는다. 과거 데이터는 사용자가 고른 기간(+ 비교 기간) 중 저장되지 않은 날만 받는다 — 처음 연동 때 미리 받지 않음. 오늘은 저장하지 않는다(덜 찬 날이 7일 창을 지나 굳지 않게). 받다가 실패 · 취소되면 끝까지 받은 구간은 저장하고 그 구간만 버린다. 키 · 토큰은 연결 확인 창에서 연결이 되면 `sageremy.ini`에 저장한다(T22 「입력 값은 저장하지 않는다」를 바꿈). 데모는 ini에 `demo_state`를 직접 적은 몰만 — 자동 생성 ini에는 넣지 않는다 (사용자 결정 2026-11-12)
- **PR6 결정** — 데모(`demo_state`)와 키가 둘 다 있으면 데모 우선. 끝이 「지금」인 오늘의 어제 비교는 오늘 창 끝(지금 − 5초)을 하루 앞으로 옮긴 시각까지(두 날이 같은 시:분:초에서 끝남). 취소/반품 상품주문은 `initialPaymentAmount > 0 && remainPaymentAmount == 0`. 착불 배송비는 더하지 않는다. 토큰은 호출마다 새로 받는다(→ PR7에서 유효시간 동안 기억으로 바꿈, 사용자 결정 2026-11-12). 네이버 주문 소스 테스트는 로컬 `QTcpServer`를 띄우려고 `Qt::Network`를 링크한다(테스트 링크 예외) (사용자 결정 2026-11-12). 429에 대기 시간이 오면 제한기가 그 몰을 그 시각까지 멈추고(같은 몰의 다른 요청도 기다림), 멈춤이 15초 넘게 남았으면 기다리지 않고 「요청 제한으로 %1초 뒤에 다시 요청할 수 있습니다.」로 바로 실패한다 — `feature/t23-mall-source-assembly`에서 처리 (사용자 결정 2026-11-12, DEBT [2026-11-12] 429 항목 해결)
- **PR7 공통부 결정** — 「오늘」 처리(어제 · 오늘 받기, 시간 칸 자르기, 어제 끝 = 오늘 끝을 하루 앞으로)와 받을 끝 시각(지금 − 5초, `SAGE_MALL_SALES_END_MARGIN_SECONDS`)은 저장 소스 `SageStoredMallSalesSource`가 맡고, 몰 소스는 `ISageMallHourlySalesSource::fetchHourlySales`(그 끝 시각까지 날마다 24칸)만 구현한다. 저장 소스는 받은 날짜 · 24칸을 검사하고, 모든 몰 소스는 끝 시각이 없으면 요청 없이 오류로 끝낸다. 네이버 access token은 유효시간 동안 기억한다 (사용자 결정 2026-11-12 — 공통부 자리 A · 토큰 기억, 결정 1 ~ 4는 PR7 계획 승인)
- **PR8 결정** — CAFE24는 `market_id`가 `self`인 주문만 센다(연동된 마켓 주문은 네이버 · 쿠팡 소스와 두 번 세지 않게). 취소 · 반품은 완료 상태(C40 ~ C43 · R40 ~ R43)만 차감, 일부 수량 클레임은 `claim_quantity / quantity` 비율. 바뀐 refresh token을 저장하지 못하면 그 몰의 받기를 오류로 끝낸다. 연결 확인 토큰 응답에 `refresh_token`이 없으면 저장 실패로 알리고 저장된 값을 덮어쓰지 않는다. refresh token 만료(`invalid_grant`) 문구 「CAFE24 인증이 만료되었습니다. 연결 확인 창에서 다시 인증하세요.」. 토큰 공급 테스트(`SageCafe24AccessTokenSourceTest`)도 Qt::Network 테스트 링크 예외에 넣는다 (사용자 결정 2026-11-12)

## SageSDI에서 옮길 것
없음. SageSDI에 없는 기능이다.

## 옮기지 않는 것
없음.

## 함정
- **쿠팡 발주서는 상태(`status`)마다 따로 부른다** — 값 하나만 받는다(6종). 한 행은 배송번호 단위라 상품주문은 `orderItems`로 센다. 일 단위 조회는 31일, 분 단위 조회는 24시간까지. 결제 후 목록에 보이기까지 약 10분
- **쿠팡 반품 · 취소 목록에는 환불 금액이 없다** — 발주서 단가로 다시 계산한다. 로켓그로스 주문은 발주서에 안 잡힌다(별도 API, 분당 50회)
- **쿠팡 v5 금액은 `{currencyCode, units, nanos}` 객체**다
- **네이버 조건형 조회는 24시간 창** — 1년이면 최소 365회, 내 스토어 애플리케이션은 모든 API 2 RPS 고정. 끝 판단은 받은 건수가 아니라 `pagination.hasNext`. 주문서 단위 금액(`order.generalPaymentAmount` 등)은 다른 판매자 상품까지 합친 값이라 쓰지 않는다 — 상품주문 단위 `remainPaymentAmount` · `initialPaymentAmount`
- **CAFE24 요청 제한 기준이 문서끼리 다르다** — 개발가이드는 쇼핑몰 ID 기준 leaky bucket 40 · 초당 2, API 명세는 Access Token마다. 응답 헤더(`X-Api-Call-Limit` · `X-Cafe24-Call-Usage` · `X-Cafe24-Call-Remain`)로 판단한다. 토큰 요청은 2시간에 15회까지 — 넘으면 앱이 일시 차단된다
- **CAFE24 주문 조회는 한 호출 3개월 미만**, `offset` 최대 15000. `orders/count`의 `end_date`는 날짜 형식이라 시간 단위 구간이 되는지 미확인
- **CAFE24 OAuth `state`는 요청마다 임의 값으로 바꾸고 응답과 비교한다** (지금 연결 확인 창은 고정값 `sageremy`). 대표 운영자 계정이 아니면 `access_denied`
- **429 · 차단 대응** — 쿠팡은 짧은 시간에 오류가 많으면 IP가 막힌다(5초에 오류 20건이 넘으면 10분 멈춤 권장). CAFE24는 Remain 시간 전에 다시 부르면 차단이 길어진다. 재시도는 몰별 규칙으로
- **세 몰 집계 기준을 섞지 않는다** — CAFE24 Analytics의 매출(`sales/times`)은 결제완료 기준 · 마켓 주문 제외라 Admin 주문 합산과 다르다. 매출은 주문 API로만 만든다
- **실제 응답은 고객 PC에서만 받을 수 있다** — 몰별 소스는 공식 문서의 응답 형식으로 만든 테스트 데이터로 검증하고, 실기에서 맞춘다. 테스트 데이터가 문서 예시를 근거로 했다는 것은 *확인한 사실*에 테스트 함수 이름과 함께 적는다(테스트 안 주석 금지 — `coding-rules`, PR5 리뷰 R5)

## 작업
PR마다 브랜치 하나. 순서는 아래와 같다 — PR2 ~ PR5는 몰 소스(PR6 ~ PR8)가 쓰는 바탕이라 먼저 한다.
- [x] PR1 실기 측정 — 조사 문서 5절의 미확인 값을 고객 PC에서 재서 기록하는 기능 (과거 조회 한도, 응답 필드 이름, 페이지 크기 최대값, 토큰 유효시간, CAFE24 토큰 scopes로 받은 권한 확인 등)
  - [x] `feature/t23-mall-api-probe` — 로컬 검증(Windows Debug 빌드 경고 0, ctest 49개 통과, `check_rules.py` 위반 0), 리뷰 5회차 통과(Blocker 0 · Major 0 · Minor 0), develop 로컬 squash merge (2026-11-11, push 안 함). 리뷰 뒤 DEBT 후보였던 KST 시간대 중복 · T22 쿼리 상수 중복 · 반나절 구간 테스트 · clang-format도 같은 브랜치에서 고쳤다. 남긴 것은 DEBT_LOG [2026-11-11] 가정 항목
- [x] PR2 데이터 구조 · 계산 — 구간 값을 최초 결제액 · 취소/반품액 · 배송비 · 상품주문 수 · 취소/반품 상품주문 수 · 방문자로 나눈다. 지표 계산이 두 전환 값을 따르고, 비교 기간도 같은 기준으로. 데모 소스와 테스트를 맞춘다
  - [x] `feature/t23-sales-basis` — `SageSalesBinDto` 필드 5개로 나눔, 전환 타입 `SageSalesBasis`(처음 값 차감 켬 · 배송비 끔), `SageSalesSummary`가 전환을 받음. 로컬 검증(Windows Debug 빌드 경고 0, ctest 49개 통과, `check_rules.py` 위반 0), 리뷰 2회차 통과(Blocker 0 · Major 0 · Minor 0, 1회차 제안 S1 · S3 반영), develop 로컬 squash merge (2026-11-11, push 안 함)
- [x] PR3 전환 UI — 헤더 펼침 버튼 · 펼친 창 · 지표별 막힘 · 숨김 · ini 기억, 합계 칸 제목 ① ~ ④ 규칙. 착수 전에 Claude Design 5차 그림 사본을 떠서 값을 대조한다 (사본은 저장소 밖 `D:\ClaudeWork\SageRemy\design\`). 지표별로 어떤 전환이 적용되는지는 지금 `SageSalesSummary::calculateMetric` 식 안에만 있다 — 체크박스 막힘 · 숨김에도 필요하므로 `isAdditiveMetric`처럼 판정 함수로 꺼내 계산과 화면이 함께 쓴다 (PR2 리뷰 제안 S4). 브랜치 둘로 나눈다(사용자 승인 2026-11-11)
  - [x] `feature/t23-basis-toggle` — 헤더 계산 기준 버튼(`SagePeriodField` 재사용) · 펼친 창 `SageSalesBasisPopup` · 16 체크박스 `SageCheckBox` · 지표별 막힘 · 숨김(판정 함수 `isRefundDeductibleMetric` · `isShippingFeeIncludableMetric`) · 컨트롤러 다시 계산 · ini `[sales_basis]` 기억. 디자인 사본 `D:\ClaudeWork\SageRemy\design\2026-11-10\`(Claude Design 5차, claude.ai로 옮긴 프로젝트에서 받음). 사용자 결정(2026-11-11): 체크박스 16 · 막힌 칸은 해제 상자 그대로(글자 색으로만), 헤더 테스트를 새 규격으로 고침, 체크 표시는 기존 그림을 16으로 키운 모양 확인. 로컬 검증(빌드 경고 0, ctest 50개 통과, `check_rules.py` 위반 0), 리뷰 2회차 통과(1회차 Minor 6 · 2회차 Minor 1 반영), 스크린샷 `docs/screenshots/T23/` 5a ~ 5d, develop 로컬 squash merge (2026-11-11, push 안 함)
  - [x] `feature/t23-total-cell-title` — 요약 줄 합계 칸 제목 ① ~ ④ (규격 22, 5d · 5e). 후보는 core `SageSalesFormatter::totalLabelForms`(상태별 개수 `SageMallSalesBoard::noDataMallCount`), 고르기는 `SageSalesKpiStrip`이 그릴 때 `QFontMetrics`로. 최소 창 테스트는 결과(③)가 아니라 「들어가는 첫 후보」 규칙을 검사(사용자 결정 2026-11-11 — OS 글자 폭 차이 대비). Windows 실측 ② 166 > 최소 창 라벨 폭 160 → ③, 1440 창 202 → ②. macOS에서 ②/③ 경계는 빌드 확인 때 테스트 로그로 본다. 로컬 검증(빌드 경고 0, ctest 50개 통과, `check_rules.py` 위반 0), 리뷰 3회차 통과(1회차 반려 Major 1 · Minor 1, 2회차 Minor 2, 3회차 0 — 모두 반영), 스크린샷 `docs/screenshots/T23/` 5d · 5e(visitorsNa), develop 로컬 squash merge (2026-11-11, push 안 함)
- [x] PR4 요청 기반 — `main.cpp` 소유 몰 요청 풀(크기 6 = 몰 4곳 + 연결 확인 1 + 저장 1), 요청 취소(`QNetworkReply::abort`), 몰별 요청 간격 · 429. 연결 확인 · 전환 값 저장도 그 풀로 옮긴다 (사용자 결정 2026-11-11 — 컨트롤러 소유에서 바꿈. 429는 서버가 알려 준 대기 시간이 15초 이하일 때만 한 번 기다렸다 다시 보내고, 아니면 그 몰을 연동 오류로 끝낸다). 브랜치 둘로 나눈다
  - [x] `feature/t23-request-pool` — 전용 풀 · HTTP 취소(`SAGE_MALL_CANCEL_POLL_MS`) · 연결 확인 창 닫기 취소 · 측정 간격 대기 취소(취소된 측정 파일은 저장 안 함), `SageMallHttpTest`에 `Qt::Network` 링크(사용자 승인 2026-11-11). 로컬 검증(빌드 경고 0, ctest 51개 통과, `check_rules.py` 위반 0), 리뷰 2회차 통과(1회차 Minor 4 반영), DEBT_LOG [2026-10-08] 전역 스레드 풀 항목 해결, develop 로컬 squash merge (2026-11-11, push 안 함)
  - [x] `feature/t23-request-rate-limit` — 몰별 요청 간격 `SageMallRequestLimiter`(`main.cpp` 소유, 네이버 · CAFE24 500ms · 쿠팡 250ms — PR1 측정 값을 공용 `SAGE_*_REQUEST_INTERVAL_MS`로), `SageMallHttp` get · postForm이 차례 · 429 재시도를 한 곳에서 처리. 429는 Retry-After · X-Cafe24-Call-Remain · X-Cafe24-Time-Remain 중 가장 긴 대기가 15초 이하면 한 번 다시(0초는 바로), 다시 보낼 때 요청을 새로 만들어 서명 시각을 새로 찍음(사용자 결정 2026-11-11). 쿠팡 「5초에 오류 20건 → 10분 멈춤」은 PR7. 로컬 검증(빌드 경고 0, ctest 52개 통과, `check_rules.py` 위반 0), 리뷰 3회차 통과(1회차 반려 Major 1 · Minor 3, 2회차 Minor 1, 모두 반영), DEBT_LOG [2026-11-12] 429 대기 · 제한기 항목, develop 로컬 squash merge (2026-11-12, push 안 함)
- [x] PR5 저장 — SQLite 저장소(몰 · 날짜 · 시간 구간), 다시 받을 범위, 키 · 토큰 ini 저장, ini 자동 생성 내용 다시 정하기 (DEBT_LOG [2026-10-09] ini 자동 생성 항목). 브랜치 둘로 나눈다
  - [x] `feature/t23-sales-store` — SQLite 매출 저장소 `SageMallSalesRepository`(`SageMallSalesHour` — 몰 · 날짜 · 시각, 스키마 버전 1, 0 ~ 23시 CHECK) · 공용 쿼리 `SageDbQuery`, 저장 소스 `SageStoredMallSalesSource`(저장된 날은 DB, 빠진 날 · 최근 7일만 요청, 오늘 저장 안 함, 끝까지 받은 구간은 저장), infra 인터페이스 `ISageMallHourlySalesSource`(같은 계층 인터페이스 예외, 사용자 결정 2026-11-12 — 몰 소스가 날마다 24칸을 돌려준다), 앱 시작 때 DB 준비 · verify-package의 sageremy.db 확인. 데모 소스는 감싸지 않음 — 저장 소스 조립은 PR6. 로컬 검증(빌드 경고 0, ctest 55개 통과, `check_rules.py` 위반 0), 리뷰 3회차 통과(1회차 반려 Major 1 · Minor 5, 2회차 Minor 3, 3회차 Minor 1 — 상한을 넘겨 고침, 사용자 결정), develop 로컬 squash merge (2026-11-12, push 안 함)
  - [x] `feature/t23-mall-credentials` — 연결이 확인되면 측정 전에 몰별 키 · CAFE24 refresh token(· 만료 시각)을 sageremy.ini 몰 섹션에 평문 저장(구체 설정 저장소 `SageMallSettingsRepository::credential` · `saveCredentials`, core 인터페이스에는 넣지 않음), 저장 실패는 결과 알림에 빈 줄로 나눈 문단(사용자 결정 2026-11-12), 처음 만드는 ini는 `demo_state` 없이 미연동으로 시작(DEBT [2026-10-09] 해결) — 데모는 수동만. 평문 저장 위험 · CAFE24 토큰 응답 형식은 DEBT_LOG [2026-11-12]. 로컬 검증(빌드 경고 0, ctest 55개 통과, `check_rules.py` 위반 0), 리뷰 2회차 통과(1회차 반려 Major 2 · Minor 3, 모두 반영), develop 로컬 squash merge (2026-11-12, push 안 함)
- [x] PR6 네이버 주문 소스 — `ISageMallHourlySalesSource`를 구현하고, `main.cpp`에서 몰 소스를 `SageStoredMallSalesSource`로 감싸 조립한다(데모 몰은 감싸지 않음). 몰 4곳 동시 DB 쓰기 확인(DEBT [2026-11-12]). 브랜치 둘로 나눈다 (사용자 승인 2026-11-12)
  - [x] `feature/t23-naver-orders` — 네이버 주문 소스 `SageNaverMallSalesSource`(조건형 상품주문 조회를 결제일 24시간 창 · 페이지별로 받아 시간 칸 매출로 합산, 어제 비교는 조회 `to`를 오늘 창 끝을 하루 앞으로 옮긴 시각으로, 토큰은 호출마다 새로 — 연결 확인과 같은 `SageNaverConnectionChecker::requestAccessToken`, 방문자 미제공), 테스트 `Qt::Network` 링크 · 로컬 서버 도구 `tests/infra/mall/SageTestMallServer.h`(사용자 결정 2026-11-12). 응답 · 금액 · 결제 시각이 예상과 다르면 0이나 다른 날로 두지 않고 오류로 끝냄(리뷰 반영, 확인한 사실). 로컬 검증(빌드 경고 0, ctest 56개 통과, `check_rules.py` 위반 0), 리뷰 3회차 통과(1회차 Minor 4, 2회차 0 — 제안 S1-a · S1-b는 사용자 결정으로 고침, 3회차 0), 가정은 DEBT_LOG [2026-11-12] 네이버 주문 응답 항목, develop 로컬 squash merge (2026-11-12, push 안 함)
  - [x] `feature/t23-mall-source-assembly` — 몰별 소스 고르기(라우터) · isLinked(`demo_state` 또는 필수 키) · `main.cpp`에서 저장 소스로 감싸 조립 · 몰 4곳 동시 `saveDays` 확인(DEBT [2026-11-12]). 몰 소스 라우터 `SageMallSalesSourceRouter`(데모 우선 → 조립된 실제 소스 + 필수 키 → 미연동), 필수 키 표 `SAGE_MALL_REQUIRED_CREDENTIAL_KEYS`(네이버만) · `hasRequiredCredentials`, 데모 지연은 데모 몰만 셈, 연결 확인 가이드에 데모 우선 안내. 계획 밖에서 사용자 결정으로 더함: 429 멈춤을 제한기에 반영(84aa50c) · 15초 넘는 멈춤은 바로 실패(2134ff2) · 측정 파일에 멈춤 문구(d67efce). 로컬 검증(빌드 경고 0, ctest 57개 통과, `check_rules.py` 위반 0, clang-format 통과), 리뷰 5회차 통과(1회차 Minor 1 포맷, 2회차 0, 3회차 Minor 2 문서, 4회차 Minor 2, 5회차 0 — 3회차부터 사용자 결정으로 상한 넘김), DEBT [2026-11-12] 동시 쓰기 · 429 항목 해결, develop 로컬 squash merge (2026-11-12, push 안 함)
- [x] PR7 쿠팡 주문 소스 (로켓그로스는 결정 대기에 따라 — 방문 전에 고객에게 쓰는지 미리 묻는다, 사용자 결정 2026-11-12). 브랜치 셋으로 나눈다 (사용자 승인 2026-11-12)
  - [x] `refactor/t23-mall-source-common` — 「오늘」 처리 · 받을 끝 시각을 저장 소스로 옮기고 `ISageMallHourlySalesSource`는 `fetchHourlySales`만(요청에 `m_until`), 저장 소스가 받은 날짜 · 24칸을 검사(「오늘」 · 일 단위 모두), 몰 소스는 끝 시각이 없으면 오류. 계획 밖에서 사용자 결정으로 더함: 네이버 access token 기억(`expires_in` − 60초, 401이면 한 번 다시 — PR6 결정 변경). 로컬 검증(빌드 경고 0, ctest 57개 통과, `check_rules.py` 위반 0, clang-format 통과), 리뷰 4회차 통과(1회차 Minor 4, 2회차 Minor 4, 3회차 반려 Major 1 — 테스트 Qt::Sql 링크를 사용자 결정으로 빼고 DB 파일 읽기 전용으로 저장 실패를 만듦, 4회차 0 — 3회차부터 상한 넘김), develop 로컬 squash merge (2026-11-12, push 안 함)
  - [x] `feature/t23-limiter-hold` — 차례를 기다린 뒤 그사이 걸린 429 멈춤이 있으면 다시 예약(DEBT [2026-11-12] 잡아 둔 차례), 쿠팡 「5초에 오류 20건 → 10분 멈춤」(몰별 표, 지금은 쿠팡만, 멈추면 「요청 제한으로 N초 뒤…」 실패). 「오류」 = 2xx 아닌 응답 · 네트워크 오류(취소 · Held 제외, 가정), 2xx 판정은 `SageMallHttp::isSuccessStatus` 하나로(측정 보고서와 공용). 로컬 검증(빌드 경고 0, ctest 57개 통과, `check_rules.py` 위반 0, clang-format 통과, 시간 테스트 3회 반복), 리뷰 2회차 통과(1회차 Minor 3 — 오류 경계 테스트 · 2xx 판정 중복 · 문서, 모두 반영), DEBT [2026-11-12] 잡아 둔 차례 해결 · 오류 정의 가정 DEBT, develop 로컬 squash merge (2026-11-12, push 안 함)
  - [x] `feature/t23-coupang-orders` — 쿠팡 발주서(31일 이하 묶음 × 상태 6개 × nextToken)로 날마다 24칸, 조회 날짜를 하루 앞으로 넓혀 받고 `paidAt`(KST)으로 넣음, `shipmentBoxId` 중복 제거, 결제액 = `orderPrice − discountPrice`, 취소/반품액 = 결제액 × (`cancelCount` + `holdCountForCancel`) / `shippingCount`, 반품완료로 목록에서 사라진 건은 다루지 않음(DEBT), 필수 키 표 · main.cpp 조립 (사용자 결정 2026-11-12 — 결정 2 · 3). `SageCoupangMallSalesSource`, 그날 창 끝은 요청 계약의 `dayWindowEnd` 하나로(네이버와 공용), 취소 수량 > 주문 수량 · `shipmentBoxId` 없음은 오류, 테스트 Qt::Network 예외를 「몰 주문 조회 테스트(`Sage*MallSalesSourceTest`)」로 넓힘(사용자 결정 2026-11-12), 서명 값까지 다시 계산해 확인. 로컬 검증(빌드 경고 0, ctest 58개 통과, `check_rules.py` 위반 0, clang-format 통과), 리뷰 2회차 통과(1회차 Minor 4 — 중복 · 오류 원칙 · 기록 · DEBT, 모두 반영), 가정 · 반품완료 누락은 DEBT_LOG [2026-11-12] 쿠팡 항목, develop 로컬 squash merge (2026-11-12, push 안 함)
- [ ] PR8 CAFE24 주문 소스 (방문자는 문의 답 뒤 — 답 전에는 「미제공」. 방문자를 받게 되면 방문자가 NULL로 저장된 날을 다시 받는 경로를 함께 둔다 — 7일보다 오래된 날은 다시 받지 않기 때문, PR5 리뷰 제안). CAFE24는 토큰 요청이 2시간에 15회까지라(넘으면 앱 일시 차단) access token을 유효시간 동안 재사용해야 한다 — 「오늘」 한 번에 `fetchHourlySales`를 두 번 부르므로 호출마다 받으면 새로고침 7번쯤에 한도에 닿는다 (`refactor/t23-mall-source-common` 리뷰 1회차 의견). 브랜치 둘로 나눈다 (사용자 승인 2026-11-12)
  - [x] `feature/t23-cafe24-token` — CAFE24 access token 공급 `SageCafe24AccessTokenSource`(refresh token으로 재발급, 뮤텍스로 한 번에 하나, 유효시간 = `expires_at − issued_at − 60초` 동안 기억, 새 refresh token을 받자마자 저장 · 실패하면 메모리에 두고 다음 호출에서 다시 저장, 보낸 재발급은 취소로 끊지 않음, `invalid_grant`면 다시 인증 문구), 연결 확인은 refresh_token 없는 응답을 저장 실패로. 흔들리던 PR7 제한기 테스트 순서도 고정(38fa63f). 로컬 검증(빌드 경고 0, ctest 59개 3회 반복 통과, `check_rules.py` 위반 0, clang-format 통과), 리뷰 2회차 통과(1회차 Minor 2 — DEBT 기록, 2회차 0), develop 로컬 squash merge (2026-11-12, push 안 함)
  - [ ] `feature/t23-cafe24-orders` — CAFE24 결제일 기준 주문(31일 이하 묶음, `date_type=pay_date`, `embed=items`, limit 1000 · offset 페이지)으로 날마다 24칸, `market_id = self`만, 품주 한 줄 = 상품주문, 결제액 = 품주 `payment_amount`, 배송비 = 주문의 `shipping_fee − shipping_fee_discount_amount − coupon_shipping_fee_amount`, 필수 키 표 · main.cpp 조립, 연결 확인 가이드에 14일 재인증 안내
- [ ] 방문 전 준비 — 배포 결과물(macOS .dmg · Windows)에 TLS 플러그인이 들어가는지 확인 (DEBT_LOG [2026-11-06] TLS 항목)
- [ ] 실기 확인 — 고객 PC에서 PR1 측정 결과를 받아 조사 문서 5절 · 이 파일 *확인한 사실*에 적고, 몰 소스를 맞춘다. 세 몰 실제 값이 대시보드에 나오는지 확인

## 완료 기준
- 고객 PC에서 세 몰 모두 「정상」이고, 총매출 · 주문수가 각 판매자 센터 화면의 같은 기간 값과 맞는다 (맞지 않으면 차이와 원인을 *확인한 사실*에 적는다)
- 방문고객수 · 구매전환율은 네이버 · 쿠팡 「미제공」, CAFE24는 문의 답에 따라 값 또는 「미제공」
- 전환 4조합 × 지표 4개의 계산이 테스트로 고정되어 있다 (비교 기간 포함)
- 저장된 기간을 다시 고르면 API 요청 없이 그려진다 (요청 수를 세는 테스트)
- 로컬 Windows Debug 빌드 경고 0, ctest 전부 통과, `check_rules.py` 위반 0 — PR마다
- 리뷰 Blocker 0 · Major 0 — PR마다 (남긴 항목은 DEBT 번호)
- DEBT_LOG의 이 주제 항목 3개(TLS 플러그인 · 전역 스레드 풀 · ini 자동 생성)가 해결되어 있다
- 조사 문서 5절의 미확인 값이 모두 실측 값 또는 「확인 불가 — 이유」로 채워져 있다

## 범위 밖
- 마켓컬리 연동 — 공개 Open API 확인 전. 대시보드에는 「미연동」으로 남긴다. 필요해지면 새 주제
- 키 · 토큰 암호화 저장(OS 키 저장소) — 평문 ini로 결정(2026-11-10). 다시 정하면 새 주제
- 네이버 방문자 — 통계 API 리뉴얼 일정 미정. 다시 열리면 새 주제
- 정산 기준 매출(네이버 정산 API · 쿠팡 매출내역) — 결제일 기준 대시보드와 날짜가 어긋나 쓰지 않는다
- Linux 확인 — 검증 대상이 아니다 (사용자 결정 2026-11-10)

## 확인한 사실
몰 API 사실은 `docs/research/MALL_SALES_API_RESEARCH.md`에 출처와 함께 있다. 여기에는 구현 · 실기 중 새로 확인한 것만 적는다.
- 쿠팡 발주서 날짜를 T22 연결 확인은 `yyyy-MM-dd`, PR1 측정은 `yyyy-MM-dd+09:00`으로 보낸다. 어느 쪽을 쓸지는 PR7에서 측정 결과로 정한다 (DEBT_LOG [2026-11-11] 가정 항목)
- 네이버 조건형 조회의 `page`는 1부터 센다 — 담당자 답의 응답 예시 `"pagination": {"page": 1, "size": 300, "hasNext": true}`와 「page를 순차적으로 증가」 (#3614, 2026-11-12 확인, PR6 `SAGE_NAVER_ORDERS_FIRST_PAGE`)
- 네이버 `shippingFeeType`의 착불 값은 문자열 「착불」, 응답 경로는 `data.contents[n].content.productOrder` (#3641, 2026-11-12 확인). 결제 시각 필드 `content.order.paymentDate`는 #3641에도 없어 **가정**으로 둔다 — 실기 때 PR1 측정의 상품주문 필드 이름으로 맞춘다
- `SageNaverMallSalesSourceTest`의 테스트 데이터 근거 (PR6)
  - `addProductOrdersCountsPackageShippingFeeOnce` · `addProductOrdersSkipsShippingFeeOfPackageSeenOnEarlierPage` — 배송비 식 · 같은 `packageNumber` 한 번 (#3641). 결제 시각 필드는 가정
  - `addProductOrdersSkipsCollectOnDeliveryShippingFee` — `shippingFeeType` 「착불」 (#3641, 결정 4)
  - `addProductOrdersDeductsPartialRefundWithoutCountingOrder` · `addProductOrdersCountsFullyRefundedOrder` — `initialPaymentAmount` · `remainPaymentAmount` (#3641 · #1058 · #3022, 결정 3)
  - `addProductOrdersPutsOrderInKstPaymentHour` · `addProductOrdersFailsWhenPaymentDateCannotBeRead` — 결제 시각 `content.order.paymentDate`(+09:00) **가정**
  - `addProductOrdersFailsWhenPaymentDateHasNoOffset` · `addProductOrdersFailsWhenPaymentDateIsOutsideWindow` · `addProductOrdersAcceptsPaymentDateOnWindowEdges` — 결제 시각 문자열에 시간대 오프셋이 없거나(PC 로컬 시각으로 읽힌다) 그 요청의 창 `[from, to]`(경계 포함) 밖이면 그날 그 시 칸에 더하지 않고 「결제 시각을 읽을 수 없습니다」 오류(`Value=` 원문)로 끝낸다. 결제 시각 필드가 가정이라 실기에서 다른 시각을 읽으면 다른 날 매출이 저장 소스를 거쳐 굳을 수 있기 때문 — 창 밖 행을 걸러 버리지 않고 오류다 (구현 때 정함, PR6 리뷰 2회차 제안 S1-a)
  - `addProductOrdersFailsWhenBodyIsNotJson` — 응답 형식만 본다 (근거 문서 없음, 구현 때 정함)
  - `addProductOrdersFailsWhenDataIsMissing` — 응답에 `data` 객체 · `data.contents` 배열 · `data.pagination` 객체 중 하나라도 없으면 그날을 0인 24칸으로 두지 않고 「네이버 주문 응답을 읽을 수 없습니다」 오류로 끝낸다. 저장 소스가 7일 지난 날을 다시 받지 않아 형식이 다른 응답 하나가 「매출 0인 날」로 굳을 수 있기 때문 — 결제 시각을 못 읽으면 오류인 것과 같은 원칙. `contents`가 빈 배열이면 주문 0건으로 정상 (구현 때 정함, PR6 리뷰 R3)
  - `addProductOrdersCountsShippingFeeOfEachOrderWithoutPackageNumber` — `packageNumber`가 빈 상품주문은 묶음으로 보지 않고 상품주문마다 배송비를 더한다 (구현 때 정함, PR6 리뷰 R3)
  - `addProductOrdersFailsWhenAmountIsNotNumber` · `addProductOrdersReadsNoShippingFeeFieldsOfCollectOnDeliveryOrder` — `initialPaymentAmount` · `remainPaymentAmount` · 배송비 세 필드(`deliveryFeeAmount` · `sectionDeliveryFee` · `deliveryDiscountAmount`)가 숫자가 아니거나 없으면 0으로 두지 않고 오류. 착불이면 배송비 필드를 읽지 않는다. 배송비 필드가 착불 밖에서도 빠질 수 있는지는 확인 못 함 — 실기 때 맞춘다 (구현 때 정함, PR6 리뷰 제안 S2). 오류 문구는 필드 이름과 읽은 값을 함께 `Key=필드 Value=값`으로 보인다 — 값이 없거나 null이면 결제 시각 오류처럼 빈 값 (구현 때 정함, PR6 리뷰 2회차 제안 S1-b)
  - `ordersQueryAsksPaymentWindowPage` — `from` · `to` +09:00 밀리초 표기 · `rangeType=PAYED_DATETIME` (#3614 · #2182 · #3272), `pageSize=300`은 #3614 예시 값 **가정**(최대값 미확인), `page`는 1부터 (#3614)
  - `dayWindowEndIsUntilForToday` · `dayWindowEndIsDayEndForPastDay` · `dayWindowEndIsBeforeDayStartRightAfterMidnight` — 끝 시각은 현재보다 약 5초 전 (#10 — PR7부터 저장 소스가 `SAGE_MALL_SALES_END_MARGIN_SECONDS`로 빼서 요청의 `m_until`로 준다, `SageStoredMallSalesSourceTest::dayRangeRequestsUntilFiveSecondsBeforeNow`), 하루 창 23:59:59.999 (#3614 요청 예시). 창 끝이 그날 시작보다 앞이면(자정 직후) 요청하지 않고 0인 24칸 (구현 때 정함)
  - `fetchHourlySalesRequestsPagesUntilHasNextIsFalse` — 받은 건수가 아니라 `pagination.hasNext`로 끝 판단, 빈 페이지에도 hasNext가 참일 수 있음 (#3614)
  - `fetchHourlySalesReportsHttpFailure` · `fetchHourlySalesEndsWhenCanceled` · `fetchHourlySalesFailsWithoutKeys` — 기존 HTTP 실패 · 취소 · 미연동 문구 (근거 문서 없음)
  - `fetchHourlySalesAsksUntilAsLastDayWindowEnd`와 `SageStoredMallSalesSourceTest`(PR7에서 옮김, 가짜 몰 소스)의 `todayRangeKeepsHoursUpToCurrentHour` · `todayHoursRangeKeepsWholeHoursBeforeEndHour` · `todayRangeRequestsPreviousDayUntilSameTimeOneDayEarlier` · `todayHoursRangeRequestsPreviousDayWithSameUntil` · `todayRangeRightAfterMidnightRequestsUntilBeforeToday` · `dayRangeRequestsUntilFiveSecondsBeforeNow` — 데모 소스의 칸 개수 규칙 · 결정 2(끝이 「지금」이면 어제는 오늘 창 끝(지금 − 5초)을 하루 앞으로 옮긴 시각까지만 받는다 — 그 시각을 조회 `to`로 주고, 서버는 `to`와 같은 시각의 결제를 포함한다고 본다. 오늘과 같은 시:분:초에서 끝남. 끝 시각을 고른 시간 범위는 자르지 않음), 응답 데이터는 위 가정과 같음
- 쿠팡 발주서 목록 조회(일단위 페이징) 공식 문서 (developers.coupang.com, 2026-11-12 메인 세션이 브라우저로 읽음): `createdAtFrom` · `createdAtTo`는 「"yyyy-mm-dd%2B09:00" 형태」, 「최대 31일까지 조회 가능」(오류 문구 「endTime-startTime range should less than31.」), `status` 필수 · 값 하나(6종), `nextToken`(첫 페이지 없음, 마지막 페이지면 빈 값), `maxPerPage` 「페이지당 최대 50개」. 금액은 `{currencyCode, units, nanos}`(nanos는 10^-9), `orderPrice` = `salesPrice` × `shippingCount`, `discountPrice` = 즉시할인 + 다운로드쿠폰 + 쿠팡지원할인(예시에서 null), `remotePrice` 예시에서 null, 「발주 가능 수량 = shippingCount − (holdCountForCancel + cancelCount)」, 「반품완료건은 발주서 목록에서 조회 불가」. `createdAt`이 주문 · 결제 시각 중 어느 기준인지는 문서에 없다(미확인) — 그래서 PR7 날짜 형식은 T22 `yyyy-MM-dd`가 아니라 문서 형식 `yyyy-MM-dd+09:00`(PR1 측정과 같음)으로 정했다
- `SageCoupangMallSalesSourceTest`의 테스트 데이터 근거 (PR7) — 발주서 · 행 · `orderItems` 모양과 필드 이름은 위 공식 문서 예시를 따른다
  - `addOrderSheetsSumsOrderItemsOfDocsShapedOrderSheet` · `addOrderSheetsAddsNanosToUnits` — 결제액 = `orderPrice − discountPrice`(사용자 결정 2 — 2026-11-12), `discountPrice` null은 0(문서 예시가 null), 금액 = `units` + `nanos` / 10^9 (문서), `paidAt` 마이크로초 · 시간대 포함(문서)
  - `addOrderSheetsAddsRemotePriceToShippingFee` — 배송비 = 행의 `shippingPrice` + `remotePrice`, `remotePrice` null은 0 (문서 예시가 null, 계획)
  - `addOrderSheetsDeductsCanceledQuantity` — 취소/반품액 = 결제액 × (`cancelCount` + `holdCountForCancel`) / `shippingCount`, 취소 수량이 `shippingCount` 이상이면 취소/반품 상품주문 1 (문서의 발주 가능 수량 식 · 결정 2). `holdCountForCancel`(취소되어 환불 예정)도 취소로 세는 것은 **가정** (사용자 승인 계획 2026-11-12)
  - `addOrderSheetsCountsShipmentBoxOnce` · `addOrderSheetsSkipsShipmentBoxSeenOnEarlierPage` — 한 행 = `shipmentBoxId`(조사 문서 2-2), 상태마다 따로 부르므로 상태가 바뀌는 사이 두 목록에 같은 행이 나올 수 있다고 보고 한 호출 안에서 한 번만 센다. 문서 필드 표는 number, 예시는 문자열이라 둘 다 같은 키로 다룬다 (계획)
  - `addOrderSheetsFailsWhenShipmentBoxIdIsMissing` — 그날 창 안의 행에 `shipmentBoxId`가 없거나 null · 빈 값이면 더하지 않고 오류(`Key=shipmentBoxId Value=`)로 끝낸다. 행의 식별자가 없는 이상한 응답이고, 중복 제거를 건너뛰면 두 상태 목록에 나온 같은 행을 두 번 더하기 때문 — 네이버 빈 `packageNumber`(묶음이 없는 정상 값)와 다르다 (PR7 리뷰 R2)
  - `addOrderSheetsPutsOrderSheetInKstPaidHour` · `addOrderSheetsSkipsPaidAtOutsideRequestedDays` · `addOrderSheetsSkipsPaidAtAfterUntil` — `paidAt`을 KST로 바꿔 요청한 날 안이고 그날 창 끝(그날 끝과 받을 끝 시각 중 이른 쪽, 경계 포함) 이하인 행만 더하고, 밖이면 **건너뛴다**. 조회 날짜를 하루 앞으로 넓혀 받으므로(`createdAt` 기준 미확인) 범위 밖 행이 정상으로 온다 — 네이버는 결제일로 조회해 창 밖 결제 시각이 오류인 것과 다르다 (계획)
  - `addOrderSheetsFailsWhenPaidAtCannotBeRead` — `paidAt`에 시간대 오프셋이 없거나 읽을 수 없으면 오류(`Value=` 원문). 네이버와 같은 원칙 (계획)
  - `addOrderSheetsFailsWhenAmountCannotBeRead` — `orderPrice` · `shippingPrice`가 없거나 null이거나 객체가 아니면, 또는 `units` · `nanos`가 숫자가 아니거나 없으면 오류(`Key=필드[.units|.nanos] Value=값`). `shippingPrice` null을 오류로 둔 것은 **가정**(예시에 늘 객체가 있음, 실기에서 맞춤 — 계획). `discountPrice` · `remotePrice`는 null · 없음만 0이고 객체가 아니면 오류. `nanos`가 없으면 오류로 둔 것은 구현 때 정함
  - `addOrderSheetsFailsWhenCountCannotBeRead` — `shippingCount`가 1보다 작거나 숫자가 아니면 오류 (계획). `cancelCount` · `holdCountForCancel`이 없거나 음수 · 숫자가 아니면 오류로 둔 것은 구현 때 정함 — 문서 필드이고, 없을 때 0으로 두면 취소가 빠진 매출이 7일 뒤 굳을 수 있어서
  - `addOrderSheetsFailsWhenCanceledCountExceedsShippingCount` — 취소 수량(`cancelCount` + `holdCountForCancel`)이 `shippingCount`보다 크면 더하지 않고 오류(`Key=cancelCount+holdCountForCancel Value=취소 수량 shippingCount=값`)로 끝낸다. 그대로 계산하면 취소/반품액이 결제액보다 커져 순매출이 음수가 되기 때문 — 문서의 발주 가능 수량 식이 0 아래로 내려갈 수 없다고 본다 (PR7 리뷰 R2)
  - `addOrderSheetsFailsWhenOrderItemsIsMissing` — `orderItems`가 배열이 아니면 오류(`ShipmentBoxId=`), 빈 배열은 배송비만 더한다 (구현 때 정함)
  - `addOrderSheetsFailsWhenDataIsMissing` · `addOrderSheetsAcceptsEmptyData` · `addOrderSheetsReadsNextToken` — 응답이 JSON 객체가 아니거나 `data` 배열이 없으면 오류, 빈 배열은 주문 0건으로 정상(문서 「결과가 없을 때 빈 리스트」), `nextToken`이 빈 값이면 마지막 페이지(문서)
  - `ordersQueryAsksCreatedDayRangeStatusAndPageSize` · `ordersQueryAddsNextToken` — `+09:00`의 `+`는 `%2B`로 보낸다(문서 형식), `:`은 `%3A`로 보낸다(문서 예시 `yyyy-mm-dd%2B09:00`와 다름 — PR1 측정 · `SageMallHttp::formBody`와 같게, 구현 때 정함), `maxPerPage=50`(문서 최대, 계획), `nextToken`은 첫 페이지에 없음(문서)
  - `createdDateRangesStartOneDayBeforeFirstPaidDate` · `createdDateRangesSplitIntoThirtyOneDays` · `createdDateRangesAreEmptyWhenLastIsBeforeFirst` — 조회를 하루 앞으로 넓힘(계획), 묶음은 `createdAtTo − createdAtFrom` 30일 이하(31일 달력 날)로 문서의 31일 제한을 안전한 쪽으로 지킨다 (계획)
  - `fetchHourlySalesFailsWithoutKeys` · `fetchHourlySalesFailsWithoutUntil` · `fetchHourlySalesReturnsEmptyDayWithoutRequestRightAfterMidnight` — 기존 미연동 · 끝 시각 없음 문구, 받을 끝 시각의 KST 날짜가 첫날보다 앞이면 요청 없이 0인 24칸 (`fetchHourlySales` 계약, 근거 문서 없음)
  - `fetchHourlySalesRequestsStatusesAndNextTokenPagesInOrder` — 상태 6개를 차례로, 상태마다 `nextToken`이 빈 값이 될 때까지 페이지를 받는다 (상태 값 · `nextToken` 규칙은 문서, 상태 순서는 `SAGE_COUPANG_ORDER_STATUSES` — 계획)
  - `fetchHourlySalesSplitsLongRangeIntoCreatedDateRanges` — 하루 앞으로 넓힌 기간을 30일 이하 묶음으로 나눠 묶음마다 상태 6개를 받는다 (문서의 31일 제한 · 위 `createdDateRanges*`와 같은 계획)
  - `fetchHourlySalesSignsEachRequest` — 요청마다 연결 확인과 같은 `SageCoupangConnectionChecker::signedRequest`로 서명하고, 서버가 받은 요청 줄의 path · query와 헤더의 signed-date로 `authorization`을 다시 계산해 서명 값까지 같은지 본다 — 서명한 쿼리와 보낸 쿼리가 어긋나는 회귀를 잡는다 (연결 확인 서명 · PR7 리뷰 제안 S1)
  - `fetchHourlySalesReportsHttpFailure` · `fetchHourlySalesEndsWhenCanceled` — 기존 HTTP 실패 · 취소 문구, 다음 페이지 요청에서 실패 · 취소되면 받은 날 없이 끝난다 (근거 문서 없음)
- CAFE24 액세스 토큰 재발급 공식 문서 (developers.cafe24.com `app/front/app/develop/oauth/retoken`, 2026-11-12 메인 세션이 브라우저로 읽음): `POST https://{mall_id}.cafe24api.com/api/v2/oauth/token`, `application/x-www-form-urlencoded`, `Authorization: Basic base64(client_id:client_secret)`, 본문 `grant_type=refresh_token` · `refresh_token`. 응답 `access_token` · `expires_at`(발급 2시간 뒤) · `refresh_token` · `refresh_token_expires_at`(발급 14일 뒤) · `issued_at` 등 — 「ISO_8601 포맷(yyyy-mm-ddThh:mm:ss.sssZ)」이라 적혀 있지만 예시 값 `"expires_at": "2018-01-08T19:15:21.981"` · `"issued_at": "2018-01-08T17:15:22.083"`에는 시간대가 없다(예시에 `refresh_token_expires_at` 없음). 「한 번 사용된 리프레시 토큰은 폐기」, 「리프레시 토큰까지 전부 만료된 경우에는 인증 코드 요청 단계부터 다시」. 오류 본문 `{"error", "error_description"}` — `invalid_grant` 400(잘못되거나 만료 · 이미 쓴 refresh_token), `invalid_request` 400, `unsupported_grant_type` 400, `invalid_client` 401
- `SageCafe24ConnectionCheckerTest`의 테스트 데이터 근거 (PR8)
  - `saveCredentialsFailsWithoutRefreshTokenAndKeepsStoredValues` — 토큰 응답에 `refresh_token`이 없거나 빈 값 · null · 숫자이거나 JSON이 아니면 저장 실패(「토큰 응답에 refresh_token 값이 없습니다.」)이고 저장돼 있던 키 · refresh token · 만료 시각이 그대로 남는다 (결정 4). 응답 필드 이름은 위 공식 문서
  - `saveCredentialsKeepsStoredExpiryWhenResponseHasNone` — `refresh_token_expires_at`만 없거나 빈 값 · 숫자이면 refresh token은 덮어쓰고 만료 시각은 남는다 (결정 4의 같은 원칙 — 구현 때 정함). 예시 응답에 이 필드가 빠져 있어서다
- `SageCafe24AccessTokenSourceTest`의 테스트 데이터 근거 (PR8)
  - `accessTokenReuseMsIsLifetimeLessOneMinute` — 「docs example without zone」은 위 재발급 문서의 예시 값 그대로(`expires_at − issued_at` = 7,199,898ms − 여유 60초). 「utc」 · 「kst offset」은 문서 설명의 ISO 8601 형식(시간대 있음)을 가정해 만든 값 — 실제 응답에 시간대가 붙는지는 실기 때 확인한다. 여유 60초는 계획 가정(네이버와 같은 값)
  - `accessTokenReuseMsIsEmptyWhenTimesCannotBeUsed` — 시각이 없거나 · 문자열이 아니거나 · 읽을 수 없거나 · 하나만 시간대가 있거나 · 유효시간이 여유 이하(60초 · 음수)이면 기억하지 않는다 (계획 — 「둘 중 하나라도 못 읽으면 기억하지 않는다」, 하나만 시간대인 경우는 구현 때 정함)
  - `isInvalidGrantReadsErrorOfBadRequest` — 오류 코드 · 상태는 위 재발급 문서의 오류 표(`invalid_grant` · `invalid_request` · `unsupported_grant_type` 400, `invalid_client` 401)와 오류 본문 `{"error", "error_description"}`. `error_description` 문구는 만든 값
  - `accessTokenFailsWithoutKeys` · `accessTokenFailsWithoutRefreshToken` · `accessTokenReportsBadMallIdBeforeRequest` · `accessTokenEndsWhenCanceledBeforeRequest` — 기존 미연동 · 쇼핑몰 ID · 취소 문구, 요청 전에 끝나면 ini의 refresh token이 그대로다 (근거 문서 없음)
  - 로컬 서버 시나리오는 로컬 `QTcpServer`(`SageTestMallServer.h`)로 재발급 응답을 흉내 낸다 — 이 테스트의 `Qt::Network` 링크 예외는 사용자 결정 2026-11-12(`coding-design/references/cmake-targets.md`). 주소는 생성자의 API 주소 함수로 로컬 주소를 넘기고, 제한기는 빈 간격 · 빈 오류 규칙 표다
  - `accessTokenReusesRenewedTokenWithoutSecondRenewal` · `accessTokenSavesRenewedRefreshTokenRightAway` · `renewAccessTokenRenewsRejectedToken` · `renewAccessTokenUsesTokenAlreadyRenewedByOtherCall` — 요청 `POST /api/v2/oauth/token`, `Authorization: Basic base64(client_id:client_secret)`, `application/x-www-form-urlencoded` 본문 `grant_type=refresh_token&refresh_token=`(ini의 옛 값)은 위 재발급 문서. 응답 필드 `access_token` · `expires_at` · `refresh_token` · `refresh_token_expires_at` · `issued_at`과 시각 값 `2018-01-08T17:15:22.083` → `2018-01-08T19:15:21.981`(시간대 없음)은 문서 예시. `refresh_token_expires_at`은 예시에 없어 14일 뒤(문서 설명)로 만든 값, 토큰 문자열은 만든 값. 「다른 스레드가 이미 새로 받았으면 그것을 쓴다」는 같은 스레드에서 거절된 옛 토큰으로 `renewAccessToken`을 두 번 불러 흉내 낸다 (설계 — `coding-design/references/threads-and-db.md` *CAFE24 토큰*)
  - `accessTokenRenewsOnceForConcurrentCalls` — 두 풀 스레드를 세마포어로 함께 출발시켜도 재발급 요청은 1번이고 둘 다 같은 토큰이다. 문서 「한 번 사용된 리프레시 토큰은 폐기」 때문에 정한 「재발급은 한 번에 하나」(설계)
  - `accessTokenRenewsWithRenewedRefreshTokenAfterLifetime` — `expires_at − issued_at`을 61초로 만든 값(문서 예시처럼 시간대 없음)이라 여유 60초를 빼면 1초 동안 기억한다. 바로 다시 부르면 기억한 토큰, 2초 기다린 뒤 부르면 바뀐 refresh token으로 재발급 — 경계 양쪽에 1초 여유 (구현 때 정함)
  - `accessTokenReportsExpiredAuthorizationOnInvalidGrant` — `invalid_grant` 400과 오류 본문 `{"error", "error_description"}`은 문서 오류 표, `error_description` 문구는 만든 값. 문구는 PR8 결정 5
  - `accessTokenReportsSaveFailureAndSavesKeptRefreshTokenOnNextCall` — ini를 읽기 전용으로 바꿔 저장을 실패시킨다(저장 소스 테스트와 같은 `QFile::setPermissions`, `cleanup`에서 되돌림). ini 확인은 `credential`이 아니라 **파일 내용**으로 한다 — Qt `QSettings`는 저장(sync)에 실패한 값을 프로세스 안 캐시에 남겨 같은 파일을 여는 다음 `QSettings`가 그 값을 읽는다(디스크는 `refresh_token=refresh-1`인데 `credential`은 `refresh-2`, 2026-11-12 이 테스트로 확인). 그 캐시는 파일을 쓸 수 있게 되면 다음 `QSettings`가 열릴 때 디스크에 쓴다. 읽기 전용인 채 다시 부르면 같은 저장 실패 오류이고 토큰 요청이 없다(설계 「또 실패하면 같은 오류」) — 처음에는 캐시의 새 refresh token이 「대신한 값과 다르다」로 보여 메모리 값을 버리고 오류 없이 성공했다(이 테스트로 드러나 `fix` 커밋으로 고침)
  - `accessTokenFailsWhenResponseHasNoRefreshTokenAndKeepsStoredValue` — 응답에 `refresh_token`이 없으면 오류이고 ini의 refresh token · 만료 시각이 그대로다 (결정 4). 응답 시각은 문서 예시
  - `accessTokenSavesRenewalWhenCanceledAfterSending` — 서버가 연결을 받은 뒤(본문을 만든 뒤) 취소를 켜고 취소 확인 주기(`SAGE_MALL_CANCEL_POLL_MS`) 4번만큼 응답을 미뤄도 응답을 받아 새 refresh token을 저장한다 — 설계 「보낸 재발급은 취소로 끊지 않는다」

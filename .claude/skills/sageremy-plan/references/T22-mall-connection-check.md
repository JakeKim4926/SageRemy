# T22 — 쇼핑몰 API 연결 확인 창 (네이버 · 쿠팡 · CAFE24)

> 이 파일은 구현 지시서다. 위에서부터 순서대로 읽고 따른다.

## 목표
사이드바 「기타」에서 몰을 골라 판매자 키를 넣으면, 그 몰의 Open API에 실제로 연결되는지(토큰 · 주문 1건 조회) 확인해 알려 주는 창을 만든다. 고객이 판매자 센터 설정(IP · 권한 · 키)을 마쳤는지 확인하는 용도다.

## 시작 전에
1. 선행 주제 없음. T21 PR6 ~ PR8보다 먼저 끝낸다 (사용자 결정 2026-11-05)
2. 스킬: `coding-rules` · `coding-design` · `sageremy-ui` · `git-workflow` · `code-review-expert`
3. 결정 대기
   - 연결 확인 창 폭 · 배치 — Claude Design 답 대기 (사용자 결정 2026-11-06). 지금 값 `SAGE_MALL_CONNECT_DLG_WIDTH = 480`과 배치를 그대로 두고, `design-values.md` · `screens.md`에는 답을 받은 뒤 적는다. 스크린샷도 답을 받은 뒤
4. 재확인할 사실 — 몰 API 주소 · 서명 형식은 *확인한 사실*의 값과 같은지 각 몰 공식 문서로 다시 본다 (실기 확인 전)

## 결정 기록
- **범위는 연결 확인까지** (사용자 결정 2026-11-05). 실제 매출 데이터 받기 · `.ini` 연동 항목 · 키 저장은 하지 않는다 → *범위 밖*
- ~~**입력 값은 저장하지 않는다.** 창을 닫으면 사라진다~~ → T23 PR5(2026-11-12)에서 바뀜: 연결이 되면 저장
- **브랜치 이름** `feature/t22-coupang-connection-check` → `feature/t22-mall-connection-check` (네이버 · CAFE24가 함께 들어가 범위에 맞춤, 사용자 결정 2026-11-05, push 전이라 로컬에서만 바꿈)
- **CI 없음** — GitHub Actions는 사용자가 빌드 확인을 지시할 때만 쓴다 (사용자 결정 2026-11-05). push도 Actions를 돌리므로 develop 반영은 로컬 squash merge까지
- ~~**사이드바 「기타」 순서** — 비밀번호 변경 → 네이버 연결 확인 → 쿠팡 연결 확인 → CAFE24 연결 확인 (사용자 결정 2026-11-06)~~ → T21 PR6(2026-11-09)에서 바뀜: 「기타」는 네이버 → 쿠팡 → CAFE24, 고정 테스트 `SageSidebarPanelTest::mallConnectionRequestsAndRestores` · `SageMainWindowTest::mallConnectionOpensCheckerDialog`
- **연결 확인 창 폭 480 · 배치는 Claude Design에 규격 요청 중** — 답이 오기 전까지 지금 값 · 배치를 그대로 둔다 (사용자 결정 2026-11-06, *시작 전에* 3)
- ~~**연결 확인 메뉴는 로그인 없이 열린다** — `SageSidebarPanelTest::mallConnectionWhileLoggedOutRequestsAndRestores` · `SageMainWindowTest::mallConnectionOpensWithoutLogin`으로 고정 (사용자 결정 2026-11-06)~~ → T21 PR6(2026-11-09)에서 바뀜: 로그인 상태 구분이 앱에서 빠져 연결 확인 메뉴는 늘 열린다, 고정 테스트 `SageSidebarPanelTest::mallConnectionRequestsAndRestores` · `SageMainWindowTest::mallConnectionOpensCheckerDialog`
- **bcrypt cost는 4 ~ 12만 받는다** — 밖이면 `SageBcrypt::hash`가 false → 「Client Secret 형식이 올바르지 않습니다」. 상수 `SAGE_BCRYPT_MAX_COST` (사용자 결정 2026-11-06). 접두사는 `$2a$` · `$2b$` · `$2y$`와 cost 뒤 `$`만 받는다 (`SAGE_BCRYPT_SETTING_PREFIX_PATTERN`, 재리뷰 R5)
- **bcrypt 직접 구현 확정** — `docs/decisions/MIGRATION_PLAN.md` 결정 기록 2026-11-06 (사용자 결정 2026-11-06)
- **메뉴 · 창 제목의 몰 이름은 지금 글 그대로** — 몰별 상수 `SAGE_UI_MALL_CONNECT_*_MENU` · `*_TITLE`을 유지하고 몰 이름 상수(`SAGE_UI_MALL_*_NAME`)를 `arg`로 쓰지 않는다 (사용자 결정 2026-11-06, 리뷰 M2 · R10)
- **새 문구 3개 확정** — `SAGE_UI_MALL_CONNECT_BAD_MALL_ID` 「쇼핑몰 ID는 영문 · 숫자 · 하이픈(-)만 쓸 수 있습니다.」 · `SAGE_UI_MALL_CONNECT_BROWSER_FAILED` 「브라우저를 열 수 없습니다.」 · `SAGE_UI_MALL_CONNECT_NO_ACCESS_TOKEN` 「토큰 응답에 %1 값이 없습니다.」 (사용자 결정 2026-11-06)

## SageSDI에서 옮길 것
없음. SageSDI에 없는 새 기능이다.

## 옮기지 않는 것
없음.

## 함정
- **네이버 Client Secret은 bcrypt salt다** — 서명은 `bcrypt(clientId + "_" + timestamp, salt = clientSecret)`을 Base64로. Qt에 bcrypt가 없어 `infra/mall/SageBcrypt`로 직접 구현했다 (Blowfish 표 `SageBlowfishTables.h`)
- **쿠팡 서명 시각은 UTC `yyMMdd'T'HHmmss'Z'`** — PC 시계가 틀리면 거절된다 (가이드에 안내)
- **CAFE24 인증 코드는 1분만 유효** — 사용자가 브라우저 주소 전체를 붙여 넣으면 앱이 `code`를 꺼낸다
- 네이버 · 쿠팡은 **등록한 IP에서만** 응답한다. 403 응답 본문 전체(미리보기로 자르기 전)에 앞뒤가 영문자가 아닌 `IP`가 있으면 IP 미등록으로 안내한다 (`SAGE_HTTP_IP_WORD_PATTERN`)
- **CAFE24 쇼핑몰 ID는 주소의 호스트 이름이 된다** — 영문 · 숫자 · 하이픈 한 칸만 받고(`SAGE_CAFE24_MALL_ID_PATTERN`), 주소는 `QUrl::setHost`로 조립한다
- 연결 확인은 `QtConcurrent::run`에서 동기 HTTP(`QEventLoop`)로 돈다 — 창이 멈추지 않게. 풀은 T23 PR4(2026-11-11)부터 `main.cpp` 소유 몰 요청 풀이고, 창을 닫으면 진행 중인 확인이 취소된다 → `coding-design/references/threads-and-db.md` *몰 요청 풀*

## 작업
- [x] PR1 `feature/t22-mall-connection-check` — 쿠팡 연결 확인 창(02074de), 네이버 · CAFE24 추가 + 세 몰 공용 창(1b92aeb), 사용자 가이드 `docs/guides/MALL_CONNECTION_CHECK.md`, 이 주제 파일
  - [x] 리뷰 지적 수정 (2026-11-06) — B1 ~ B3 · M1 · M2 · M4 · R8 ~ R18 (메뉴 · 창 제목 문구는 지금 글 유지로 결정)
  - [x] 재리뷰 Minor 수정 (2026-11-06) — R1 ~ R5, 제안 S4 · S6 (S5 · S7은 DEBT_LOG)
  - [x] 로컬 검증 (2026-11-06, 재리뷰 수정 뒤) — Windows Debug 빌드 경고 0, ctest 58개 통과, `check_rules.py` 위반 0, `auto` · `delete` 0건
  - [x] 리뷰 — `code-review-expert`로 diff 전체. 1회차 반려(Blocker 3 · Major 4 · Minor 11) → 재리뷰 통과(Blocker 0 · Major 0 · Minor 5, 모두 고침)
  - [x] develop 로컬 squash merge · PR_LOG · DEBT_LOG — 2026-11-09 (push 안 함, 사용자가 빌드 확인을 지시할 때)
- [ ] 실기 확인 — 고객 PC에서 세 몰 모두 「연결되었습니다.」 (가이드의 체크리스트)

## 완료 기준
- 사이드바 「기타」에 「네이버 연결 확인」 · 「쿠팡 연결 확인」 · 「CAFE24 연결 확인」 세 항목이 있고, 각각 그 몰의 창을 연다
- 로컬 Windows Debug 빌드 경고 0, ctest 전부 통과, `check_rules.py` 위반 0
- `SageBcryptTest`가 알려진 bcrypt 벡터와 같은 값을 낸다
- 리뷰 Blocker 0 · Major 0 (남긴 항목은 DEBT 번호)
- 실기에서 세 몰 「연결되었습니다.」 — 고객 확인 전까지 미완료로 둔다

## 범위 밖
- 실제 매출 데이터 받기 · 몰별 `.ini` 연동 항목 · 키 저장 · 전용 스레드 풀 — T23 실제 매출 데이터 연동 (2026-11-11 추가). DEBT_LOG [2026-10-09] 임시구현 · 스레드 풀 항목이 T23을 가리킨다. 고객 실기 확인 방문은 T23 PR1(실기 측정)과 함께 한다
- 마켓컬리 연결 확인 — 공개 Open API 확인 전. 필요해지면 새 주제
- Linux 확인 — 검증 대상이 아니다(사용자 결정 2026-11-10 — CI는 macOS만), 미검증. macOS는 CI 빌드 · ctest 통과(build run 42741684299, `fix/t21-macos-pixel-tests` 1306a6d) — 실기 연결 확인은 위 *완료 기준*

## 확인한 사실
- 쿠팡: `https://api-gateway.coupang.com` + `/v2/providers/openapi/apis/api/v5/vendors/{업체코드}/ordersheets`, 질의 `createdAtFrom=어제&createdAtTo=어제&status=ACCEPT&maxPerPage=1`, 헤더 `CEA algorithm=HmacSHA256, access-key=…, signed-date=…, signature=…` (`SageMallDefine.h`)
- 네이버: `https://api.commerce.naver.com/external` + 토큰 `/v1/oauth2/token`(`grant_type=client_credentials&type=SELF`), 확인 `/v1/pay-order/seller/product-orders?from=어제T00:00:00.000+09:00&rangeType=PAYED_DATETIME&pageSize=1`
- CAFE24: 호스트 `{쇼핑몰ID}.cafe24api.com`(https) + `/api/v2/oauth/authorize` · `/api/v2/oauth/token` · `/api/v2/admin/orders/count?start_date=어제&end_date=어제`, 스코프 `mall.read_order`(→ T23 PR9에서 `mall.read_order mall.read_analytics`(공백 구분)), state `sageremy`
- 요청 제한 시간 15000ms(`SAGE_MALL_CONNECTION_TIMEOUT_MS`), 실패 알림에 서버 응답 앞 300자(`SAGE_MALL_CONNECTION_BODY_PREVIEW`)
- 브랜치 diff: 46파일, +2220 / -20 (develop 6c2d005 기준, 재리뷰 수정 뒤 2026-11-06)

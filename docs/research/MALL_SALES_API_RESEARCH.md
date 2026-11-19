# 쇼핑몰 실제 매출 데이터 연동 조사 (네이버 · 쿠팡 · CAFE24)

> 조사일 2026-11-10. 실제 API 연동 주제를 정하기 전의 사전 조사다. 구현 방법은 확정하지 않았다.
> 각 사실에는 출처를 붙였다. 공식 문서로 확인하지 못한 값은 **미확인**, 계산 · 판단은 **가정** · **판단**으로 적었다.

## 0. 대시보드가 몰마다 받아야 하는 값

`ISageMallSalesSource::fetchMallSales`가 몰 하나 · 기간 하나에 대해 `SageMallSalesDto`를 채운다 (`SageRemy/core/core/dashboard/`).

| 항목 | 지금 코드 | 실제 API에서 필요한 것 |
|---|---|---|
| 구간 값 | `SageSalesBinDto` — `m_visitors` · `m_orders` · `m_revenue` (T23 PR2에서 나눔 → `coding-design/references/ui-composition.md` D) | 방문자수 · 주문수 · 매출 |
| 계산 지표 | 총매출, 방문고객수, 상품결제단가(매출 ÷ 주문), 구매전환율(주문 ÷ 방문) | 방문자가 없으면 방문고객수 · 구매전환율은 「미제공」 |
| 구간 단위 | 「오늘」 0시 ~ 현재 **시간 24칸**, 최근 7 · 30일 · 직접 지정(최대 365일, 10년 전 1월 1일부터) **일 단위** | 시간 단위 · 일 단위 집계 |
| 비교 | `m_previousBins` — 같은 길이의 직전 기간 | 요청량이 두 배 |
| 상태 | 정상 · 연동 오류 · 미연동 · 미제공(`m_isVisitorsProvided`) · 범위 없음 | 미제공을 실제로 쓰게 된다 |

마켓컬리는 이번 조사 범위 밖이다 (공개 Open API 확인 전, T22 *범위 밖*과 같음).

---

## 1. 결론 — 지표별 가능 여부

| 지표 · 조건 | 네이버 스마트스토어 | 쿠팡 윙 | CAFE24 |
|---|---|---|---|
| 주문수 | **가능** | **가능** | **가능** |
| 총매출 | **조건부** — 금액 정의 필요 | **조건부** — 금액 정의 · 환불 금액 직접 계산 | **가능** — 주문 목록 합산 (리포트 API는 승인 필요) |
| 상품결제단가 | 가능 (계산) | 가능 (계산) | 가능 (계산) |
| 방문고객수 | **불가** — 통계 API 2026-07-01 종료 | **불가** — 공개 API 없음 | **조건부** — Analytics API, 사용 조건 미확인 |
| 구매전환율 | **불가** | **불가** | **조건부** (방문자 받으면) |
| 시간 단위 (오늘 24칸) | **조건부** — 1시간 창 조회 또는 결제 시각으로 묶기 (필드명 미확인) | **가능** — `paidAt`으로 묶기 | **조건부** — 주문 목록을 시각으로 묶기 |
| 일 단위 (7 · 30 · 365일) | **가능** — 24시간 창씩 | **가능** — 31일 창 × 상태 6종 | **가능** — 3개월 창 |
| 과거 10년 | **미확인** | **미확인** | **미확인** |

**한 줄 요약:** 세 몰 모두 주문 API로 **주문수 · 총매출 · 상품결제단가**는 시간 · 일 단위로 만들 수 있다. **방문고객수 · 구매전환율은 CAFE24만 조건부로 되고, 네이버 · 쿠팡은 「미제공」**이다. 과거 조회 한도는 세 몰 모두 문서에 없어 실제 키로 재야 한다.

---

## 2. 몰별 상세

### 2-1. 네이버 스마트스토어 (커머스API)

공식 문서(`apicenter.commerce.naver.com`)는 자동 접근이 막혀 직접 읽지 못했다. 공식 기술지원 저장소 `github.com/commerce-api-naver/commerce-api`의 공지 · FAQ · 담당자 답변을 근거로 했다. 아래 `#번호`는 `https://github.com/commerce-api-naver/commerce-api/discussions/{번호}`다.

**주문 조회**
- 조건형 상품주문 조회 `GET /v1/pay-order/seller/product-orders` — `from` ~ `to` **최대 24시간**, 넘으면 오류 코드 4000 (#2380, #1875)
  - `rangeType`: `PAYED_DATETIME`(결제) · `ORDERED_DATETIME` · `PURCHASE_DECIDED_DATETIME` · `CLAIM_COMPLETED_DATETIME` · `DISPATCHED_DATETIME` 확인, 전체 목록 미확인 (#3272, #3614, #3440)
  - 페이징 `page` · `pageSize`, 끝 판단은 **`pagination.hasNext`** — 탈퇴 회원 주문이 빠져 pageSize보다 적게 와도 끝이 아닐 수 있다. 예시 값 `pageSize=300`, 최대값 미확인 (#3614)
  - 주문일이 `from`으로부터 180일 이내인 주문만 대상 (#1875)
  - 시각은 KST `+09:00` 표기, 값을 직접 URL 인코딩하면 이중 인코딩 오류 (#2182)
  - 조회 끝 시각은 현재보다 약 5초 전으로 권장 (#10)
- 변경 상품주문 조회 `GET .../product-orders/last-changed-statuses` — 마지막 상태 변경 시각 기준, 최대 24시간, ID만 반환. 결제일 기준 집계에는 맞지 않는다 (#684, #10)
- 과거 몇 년까지 조회되는지 — **미확인**

**금액 필드** (#3641, #1058, #3022)
- 상품주문 단위: `initialProductAmount = (unitPrice + optionPrice) × initialQuantity`, `initialPaymentAmount = initialProductAmount − initialProductDiscountAmount`
- **`remainPaymentAmount`** — 할인 · 취소 · 반품 완료를 반영한 조회 시점 잔액. 판매자별 결제액은 이 값을 쓰라는 공식 답변
- 배송비 `deliveryFeeAmount + sectionDeliveryFee − deliveryDiscountAmount`, 같은 `packageNumber`에서 한 번만
- **주의:** `order.generalPaymentAmount` 등 주문서 단위 금액은 다른 판매자 상품까지 합친 값이라 쓰면 안 된다
- 응답의 결제 시각 필드명 — **미확인**

**방문자 · 통계** — **불가**
- 「API데이터솔루션(통계)」(매출 · 방문자 통계 23개 API)이 **2026-07-01 종료**, v2.82.0(2026-07-08)에서 제거 (#3604, #3905, #3633)
- 리뉴얼 예정이라고만 했고 일정 미정 (2026-10-21 답변, #3910). 비즈어드바이저 데이터도 커머스API에서 제공하지 않음 (#3895)

**정산 API** — `GET /v1/pay-settle/settle/daily`는 정산예정일 기준 · 하루 한 번 집계 (#2788, #3960). 결제 시점 매출과 날짜가 어긋나고 시간 단위가 없어 **대시보드 대안이 아니다**

**요청 제한 · 운영** (#6, #2291, #780, #3238)
- 「내 스토어 애플리케이션」은 **모든 API 2 RPS 고정**, 초과 시 429 `GW.RATE_LIMIT`, 남은 양은 헤더 `GNCP-GW-RateLimit-Remaining`. 플랫폼 혼잡 시 2 RPS 이하에서도 429 가능 (#3922)
- IP: 애플리케이션당 **IPv4 최대 3개**, IPv6 미지원, 미등록 시 403 `GW.IP_NOT_ALLOWED`
- 내 스토어 애플리케이션은 `type=SELF`, 스토어 1개. `SELLER`는 솔루션 애플리케이션 전용
- 내 스토어 애플리케이션은 **연 2회 통합매니저 인증**을 기한 안에 해야 계속 쓸 수 있다 (#3238)
- 인증 정보를 제3자와 공유하면 약관 위반 소지 (#3208)
- 토큰 유효시간은 발급 응답의 값을 따르라는 공식 안내 (#8). 「3시간」은 개인 블로그에만 있어 미확인

### 2-2. 쿠팡 윙 (Open API)

공식 포털이 `developers.coupangcorp.com` → **`developers.coupang.com`** 으로 바뀌었다 (옛 포털 2026-10-31 운영 종료). 출처는 모두 `https://developers.coupang.com/ko/...`.

**주문 조회 — 발주서 목록** `GET /v2/providers/openapi/apis/api/v5/vendors/{vendorId}/ordersheets`
- 일 단위 조회: `yyyy-mm-dd+09:00`, **최대 31일**(넘으면 400), `maxPerPage` 최대 50, `nextToken` 페이징 (`api/shipments/po-list-query-paging-by-day`)
- 분 단위 조회 `searchType=timeFrame`: **24시간 이내**, 페이지 개수 제한 없음, 타임아웃이 나면 **약 10분 창으로 나눠** 조회 권장 (`api/shipments/po-list-query-by-minute`, `faq/timeout-errors-occur`)
- **`status`는 필수 · 값 하나** — ACCEPT · INSTRUCT · DEPARTURE · DELIVERING · FINAL_DELIVERY · NONE_TRACKING. **상태마다 따로 불러야 한다.** 취소 상태 값은 없고 반품완료 건은 목록에 안 나온다
- 결제 후 목록 반영까지 보통 약 10분 (`faq/i-cannot-find-the-order-that-i-just-created`)
- 한 행 = 배송번호(`shipmentBoxId`). 분리배송이면 주문 하나가 여러 행 → **주문수는 `orderId`로 중복 제거**
- `createdAtFrom/To`가 `orderedAt` · `paidAt` 중 어느 기준인지 — **미확인**
- 과거 조회 범위 — **미확인**

**금액 · 시각 필드** (v5는 금액이 `{currencyCode, units, nanos}` 객체)
- `salesPrice`(1개 가격), `orderPrice = salesPrice × shippingCount`(할인 전), `discountPrice`(즉시할인 + 다운로드쿠폰 + 쿠팡지원할인), 배송비는 박스 단위 `shippingPrice` · `remotePrice`
- `orderedAt` · `paidAt` — 마이크로초 · 시간대 포함 → **시간 단위로 묶을 수 있다**
- 취소: 발주서 안 `cancelCount` · `holdCountForCancel` · `canceled`. 반품 · 취소 목록 `GET .../api/v6/vendors/{vendorId}/returnRequests`(접수일 기준 최대 31일)는 수량만 있고 **환불 금액 필드가 없다** → 단가로 다시 계산 (`api/returns/return-cancellation-request-list-query`)

**매출내역 · 지급내역**
- `GET .../api/v1/revenue-history` — **매출인식일**(구매확정 또는 배송완료 + 7일) 기준, 31일씩, **전일까지만**. 오늘 · 최근 며칠 · 시간 단위가 안 되어 **총매출 대안이 아니다** (`api/settlement/sales-detail-query`)
- `settlement-histories` — 매출인식월 단위, 대시보드에 쓸 수 없다

**방문자 · 전환율** — **불가.** 공식 API 묶음 12개(상품 · 카테고리 · 브랜드 · 배송/주문 · 반품 · 교환 · 프로모션 · 물류 · 고객문의 · 정산 · CGF · Rocket Growth)에 통계 API가 없다 (`/ko/api`). WING 「비즈니스 인사이트」 · 광고 리포트의 공개 API 근거 없음

**요청 제한 · 운영**
- **판매자ID당 초당 5회** 이상이면 429, 수 분 ~ 수십 분 뒤 풀림. 2026-03-17부터 일부 API가 초당 10 → 5회. 임계 90%에서 `X-CAG-Warnings` 헤더 (`notices/introduction-of-open-api-rate-limit-policy`, `notices/optimization-and-adjustment-of-open-api-rate-limiteffective-march-17th2026`)
- 짧은 시간에 오류가 많으면 IP 차단 403 「Sorry! Access denied」 — 5초에 오류 20건이 넘으면 10분 멈춤 권장
- 키: 판매자ID당 1개, 「자체개발」은 **IP 최대 10개**, **유효기간 180일**(만료 14일 전부터 재발급, 재발급하면 기존 키 즉시 무효), 테스트 환경 없음 (`getting-started/issue-open-api-keynew`, `faq/how-many-days-is-the-key-valid-for-openapi`)
- 주문이 많으면 `X-EXTENDED-TIMEOUT` 헤더(예: 90000) 권장
- **로켓그로스 주문은 발주서에 안 잡힌다** — 별도 `GET /v2/providers/rg_open_api/apis/api/v1/vendors/{vendorId}/rg/orders`(결제일 `yyyymmdd`, 최대 30일, **분당 50회**, 「출고일 이후 주문 지원」 — 미출고 주문 누락 가능, 해석 미확인). 로켓배송(공급사)은 이 Open API에 없음(미확인)

### 2-3. CAFE24 (Admin API · Analytics API)

Admin API 문서가 **`apidocs.cafe24.com`** 으로 옮겨졌다 (최신 버전 2026-09-01).

**주문** (`docs/admin/get-orders`, `docs/admin/get-orders-count`)
- 한 호출 **3개월 이상 불가** (목록 · count 같음)
- `start_date`는 date-time, `end_date`는 **date** → count로 시간 구간을 끊을 수 있는지 **미확인**
- `date_type`: 기본 order_date, pay_date · cancel_date · purchaseconfirmation_date 등
- `limit` 1 ~ 1000, `offset` 0 ~ 15000 → 한 구간에서 닿는 주문 최대 약 16,000건, 넘으면 구간을 쪼갠다
- 금액: `initial_order_amount`(최초) · `actual_order_amount`(현재) 객체 — order_price_amount · shipping_fee · coupon_discount_price · payment_amount 등
- 상태: `paid` T/F/M, `canceled` T/F/M, `order_status` N00 입금전 · N10 ~ N50 정상 · C* 취소 · R* 반품 · E* 교환
- 과거 조회 범위 — **미확인**

**매출 리포트** — 스코프 `mall.read_salesreport`
- `/reports/hourlysales`(collection_date · collection_hour · order_count · actual_order_amount · refund_amount · sales), `/financials/dailysales`, `/financials/monthlysales`, `/reports/salesvolume`, `/reports/productsales`
- hourlysales · dailysales · monthlysales는 **「특정 클라이언트만 사용가능, 카페24 개발센터로 문의」** — 승인 필요. 기간 제한 미확인

**방문자 — Analytics API** (API 명세 `developers.cafe24.com/docs/ko/api/cafe24data/`, 가이드 `developers.cafe24.com/resources/front/cafe24dataapi/*`)
- 호스트 `ca-api.cafe24data.com`, 스코프 `mall.read_analytics`(읽기만)
- **앱 등록 · OAuth는 Admin API와 같다** — 같은 개발자 어드민 「ADD PRODUCT」, 같은 `{mall_id}.cafe24api.com/api/v2/oauth/authorize` · `/token`, 토큰 2시간 · refresh 14일 (`cafe24dataapi/create`, `cafe24dataapi/oauth/oauthcode`, `cafe24dataapi/oauth/token`). 가이드에 **유료 · 별도 신청 안내는 없다.** 다만 지금 앱의 「권한관리」에서 `mall.read_analytics`를 고를 수 있는지는 개발자 어드민에서 확인해야 한다 — **미확인**
  - **회신 2026-11-12로 확인** — 기존 앱에 `mall.read_analytics` 권한을 설정하고 쇼핑몰 운영자가 동의하면 쓸 수 있다(Analytics 전용 앱 불필요). **쇼핑몰이 카페24 애널리틱스 서비스를 이용 중이어야 한다** — 이용 요금은 쇼핑몰 서비스 플랜에 따름 (`MALL_API_INQUIRY_DRAFTS.md` 2-1의 3)
- 모든 요청에 `mall_id` · `shop_no` · `start_date` · `end_date` 필수 (`cafe24dataapi/guide/searchapi`)
- `visitors/view` — `format_type=day|hour`, visit_count · first_visit_count · re_visit_count, 기본 시간대 Asia/Seoul. **시간 · 일 단위 모두 제공**
- **문서끼리 다른 값**
  - 페이지 크기: 가이드 「limit는 100으로 고정」(`guide/searchapi`) vs API 명세 50 ~ 1000
  - 요청 제한: 가이드 「1분에 최대 40회」, 같은 IP에서 같은 API 동시 40회 이상이면 429, 헤더 `X-Api-Call-Limit`(`guide/operation`) vs API 명세 Token Bucket 40 · 초당 2
  - 인증 헤더: 가이드 예시 `Authorization: Basic {access_token}`(`guide/operation`) — Admin API는 `Bearer`
  - **회신 2026-11-12로 확인** — limit은 API 문서대로 기본 100 · 최소 50 · 최대 1000, 호출 제한은 토큰 버킷 40 · 초당 2 보충, 인증 헤더는 `Authorization: Bearer {access_token}`. 오래된 가이드의 「100 고정」 · 「분당 40회」 · Basic 예시보다 현재 API 문서와 OAuth 가이드를 따른다 (`MALL_API_INQUIRY_DRAFTS.md` 2-1의 3)
- 과거 조회 기간 · 한 번에 조회할 수 있는 기간 — **미확인** (회신 2026-11-12: 공개 수치 없음, 수집된 데이터 범위 안에서 구간을 나눠 조회하라는 안내 — 실기 측정으로 잰다)
- Analytics 매출(`sales/times`)은 결제완료 기준 · 마켓 주문 제외라 Admin 주문 합산과 숫자가 맞지 않는다 → 섞어 쓰지 않는다

**OAuth** (개발가이드 `developers.cafe24.com/app/front/app/develop/oauth/*`)
- access token **2시간**, 한 쇼핑몰에 동시에 최대 15개(넘으면 가장 오래된 것 폐기). **토큰 요청은 2시간에 최대 15회** — 넘으면 클라이언트가 일시 차단 (`oauth/token`)
- refresh token **14일**, **한 번 쓰면 폐기**되고 새 refresh token이 함께 온다 → 받을 때마다 즉시 저장. 14일 안에 재발급을 이어 가면 브라우저 인증 없이 계속 쓸 수 있다. 둘 다 만료되면 인증 코드 요청부터 다시 (`oauth/retoken`)
- 토큰 요청은 `Authorization: Basic base64(client_id:client_secret)` (`oauth/token`). 「Native app의 경우 PKCE 사용 권장」(`code_challenge` · `code_verifier`) 안내가 있다 (`oauth/oauthcode`) — 앱 유형에 Native가 있는지, PKCE면 client_secret이 빠지는지는 **미확인**
- `state`는 응답 값과 비교 검증 필수 (`oauth/oauthcode`). 지금 연결 확인 창은 고정값 `sageremy` — 실제 연동 때 요청마다 임의 값으로 바꾼다
- 대표 운영자 계정이 아니면 `access_denied` — 고객에게 대표 운영자로 로그인하라고 안내해야 한다 (`oauth/oauthcode`)
- **Redirect URI 정책** (`createapps`, `oauth/put`, `oauth/process`)
  - https · 도메인만(IP 불가), 최대 10개 · 150byte
  - 「실제 앱이 서비스되는 서버의 도메인이어야」, 「앱 서비스가 아닌 임의의 도메인이나 IP를 입력하는 경우 … 민사상 손해배상 청구」, 「통제되지 않은 환경 … 인증코드 유출 시 즉시 사용차단」
  - 지금 연결 확인 창은 **고객 자기 쇼핑몰 주소**를 Redirect URI로 등록하고 주소창을 붙여 넣는다 (`docs/guides/MALL_CONNECTION_CHECK.md` 3-1). 남의 도메인은 아니지만 「앱이 서비스되는 서버」도 아니다 — **정책에 맞는지 문의 필요**

**요청 제한** (`app/develop/api/operation`)
- leaky bucket — **쇼핑몰 ID 기준** 1개 쇼핑몰 · 1개 API · 최대 40회, 초당 2회씩 줄어든다. 헤더 `X-Api-Call-Limit: 8/40`. 넘으면 429
- 같은 IP에서 쇼핑몰 ID 기준 초당 10회 이상은 비정상 패턴으로 본다
- 사용량 제한도 함께 — 헤더 `X-Cafe24-Call-Usage` · `X-Cafe24-Time-Usage`(%), 100%를 넘으면 `X-Cafe24-Call-Remain` · `X-Cafe24-Time-Remain`(재개까지 초). 차단 중 계속 부르면 더 길어진다 → Remain이 지날 때까지 멈춘다
- 앞서 본 API 명세(`apidocs.cafe24.com/docs/guide/api-quota`)는 「Access Token마다」 · 「10분 3,000회 · 처리시간 600초」라고 적어 기준이 다르다 — 헤더 값으로 판단한다
- 조회 도움 — `fields`로 필요한 필드만, 콤마로 여러 값 동시 조회 최대 100개 (`api/searchapi`)

**앱 운영 정책** (`createapps`, `launch/test`, `launch/examine`)
- 앱은 하나로 여러 쇼핑몰에 서비스해야 한다. 같은 앱을 여러 개 등록해 몰별로 쓰면 영업정지
- 「카페24에서 공식적으로 가이드하지 않거나 임의의 방법으로 앱을 등록하여 사용하는 경우 안내없이 삭제」, 「일정 기간 사용하지 않은 경우 … 임의 삭제」
- 테스트는 「반드시 실제 운영하고 있지 않은 쇼핑몰」에서 — 운영 몰에서 테스트하다 장애가 나면 카페24가 중재하지 않는다. 심사 전 개발 중 앱은 **최대 5개 몰**에 설치
- 심사는 카페24 스토어 **판매용** 절차로 적혀 있다(판매정보 관리에서 요청, 서버 보안 · SSL 기준). 판매하지 않는 자사 전용 앱이 운영 몰에서 심사 없이 계속 써도 되는지 — **미확인, 문의 필요**
  - **회신 2026-11-12로 확인** — 자사 쇼핑몰에서만 쓰는 앱은 판매 · 공개 심사 없이 「제작중」 상태로 그 쇼핑몰에 설치해 쓸 수 있다. 운영자의 OAuth 동의는 필요하고, 일부 접근제한 API는 별도 이용 승인이 필요하다 (`MALL_API_INQUIRY_DRAFTS.md` 2-1의 1)
- Data Bridge(웹훅)는 「24시간 가동되는 고정 엔드포인트」가 필요해 데스크톱 앱에는 맞지 않는다 (`app/front/cafe24bridge`)
- `shop_no`(멀티쇼핑몰, 쇼핑몰 ID당 최대 6개, 기본 1), API 버전 헤더 `X-Cafe24-Api-Version`(버전마다 최대 1년 지원)

---

## 3. 요청량 추정 (365일 + 직전 365일, 몰 하나)

모두 **가정**한 계산이다 (하루 주문 100건 가정).

| 몰 | 계산 | 요청 수 | 걸리는 시간 |
|---|---|---|---|
| 네이버 | 24시간 창 730개 × 1페이지 이상 | 최소 730회 | 2 RPS로 약 6분 이상 |
| 쿠팡 | 31일 창 24개 × 상태 6종 + 페이지(50건씩) + 취소 조회 | 약 1,700회 | 초당 2 ~ 3회로 10 ~ 15분 |
| CAFE24 | 3개월 창 10개, 1000건씩 | 약 75 ~ 80회 (방문자 +1 ~ 2회) | 1분 이내 |

**판단:** 매번 1년치를 새로 받으면 쿠팡 · 네이버는 수 분 ~ 15분이 걸린다. 받은 과거 구간을 **로컬(SQLite)에 저장**하고 최근 구간만 다시 받는 구조가 사실상 필요하다. 취소 · 반품은 나중에 바뀌므로 「최근 며칠은 다시 받는다」는 기준을 정해야 한다.

---

## 4. 결정 (사용자 결정 2026-11-10)

| # | 항목 | 결정 | 따라오는 것 |
|---|---|---|---|
| 1 | 방문고객수 · 구매전환율 | **CAFE24만 받는다.** 네이버 · 쿠팡은 「미제공」 상태로 둔다 | 화면 변경 없음. 네이버 통계 API가 다시 열리면 붙인다 |
| 2 | 총매출 기준 | 기준 시각은 **결제일**. **취소 · 반품 차감 여부와 배송비 포함 여부를 화면에서 각각 바꿔 볼 수 있게** 한다. UI는 Claude Design 답을 받음 → 4-1 (그림은 아직) | 몰마다 최초 결제액 · 취소/반품액 · 배송비를 따로 받아 저장해야 한다 — `SageSalesBinDto`의 `m_revenue` 하나로는 부족 |
| 3 | 주문수 단위 | **상품주문 단위** (한 번 결제에 상품 3개면 3건). **「취소 · 반품 차감」을 켜면 취소 · 반품된 상품주문을 주문수에서도 뺀다** | 쿠팡은 발주서의 `orderItems` 줄, CAFE24는 주문의 품목 줄을 센다. 상품결제단가도 상품주문 1건 기준. 차감 전환이 주문수를 바꾸므로 상품결제단가 · 구매전환율도 전환에 따라 달라진다 — 몰마다 취소 · 반품 상품주문 수를 따로 저장한다 |
| 4 | 로컬 저장 | **SQLite에 저장**하고 오늘과 최근 며칠만 다시 받는다 | 다시 받을 일수는 주제 시작 때 정한다 (2의 취소 · 반품 차감 때문에 필요) |
| 5 | 키 · 토큰 저장 | **`sageremy.ini`에 평문** | PC에 접근할 수 있는 사람은 키를 볼 수 있다 — 구현 때 DEBT_LOG에 위험으로 남긴다. CAFE24 refresh token은 재발급할 때마다 바로 덮어쓴다 |
| 6 | 쿠팡 로켓그로스 | **포함한다** (2026-11-17 확정 — 고객 Wing 판매분석에 로켓그로스 매출이 있음, `feature/t23-coupang-rocket-growth`) | 처음에는 「고객에게 사용 여부를 확인한 뒤」였으나 확인하지 않은 채 넘어갔다. 로켓그로스 주문 API는 취소 · 반품을 주지 않아 결제 금액 그대로 넣는다 |
| 7 | CAFE24 리포트 · Analytics 문의 | **문의한다** (사용자가 직접) | 1 때문에 Analytics 사용 조건 확인은 필수. hourlysales 승인이 나면 매출 집계를 리포트 API로 바꿀 수 있다 |
| 8 | DEBT_LOG 연동 항목 | DEBT_LOG의 *후속* 기록대로 실제 API 연결 주제에서 다룬다 | `sageremy.ini` 자동 생성 데모 상태 · 전용 `QThreadPool` · 요청 취소 |

### 4-1. Claude Design 답 — 총매출 기준 전환 (2026-11-10, 그림은 아직 없음)

상담 요청은 `MALL_API_INQUIRY_DRAFTS.md` 1. 답의 값 가운데 기존 상수와 같은 것은 상수 이름을 함께 적었다.

| 항목 | 답 |
|---|---|
| 컨트롤 | **체크박스 2개가 든 펼침 버튼.** 체크박스를 도구 줄에 늘어놓으면 약 200px가 필요한데, 최소 창 「직접 지정」에서 도구 줄에 남는 폭이 약 165px라 접어 둔다 (두 값 모두 Claude Design 계산, 앱에서 재지 않음). 누르면 바로 다시 계산, 「확인」 없음 |
| 위치 | 도구 줄이 아니라 **헤더 제목 줄** — 「매출 분석」 · 지표 이름 바로 오른쪽, 간격 16 (새 값. 지금 `SAGE_HEADER_TITLE_GAP` = 10). 최소 창 제목 줄 남는 폭 약 460px (Claude Design 계산) |
| 버튼 | 높이 32(`SAGE_EDIT_HEIGHT`), 글자 14, 오른쪽 ▾ — 기간 입력칸 `SagePeriodField`와 같은 모양 |
| 펼친 창 | 버튼 왼쪽 아래 4(`SAGE_POPUP_OFFSET`), 테두리 `#C9BFB1`(= `SAGE_COLOR_BUTTON_BORDER`, 날짜 팝업과 같음), 그림자 없음. 체크박스 16, 줄 높이 32, 줄마다 아래에 12px 설명 한 줄. 바깥 클릭 · Esc로 닫힘 |
| 문구 | 「취소 · 반품 차감」 — 설명 「끄면 취소 · 반품된 주문도 매출에 넣습니다」 / 「배송비 포함」 — 설명 「결제 금액에 배송비를 더합니다」. 버튼 글은 두 상태를 모두 — 예 「취소·반품 차감 · 배송비 제외」 · 「취소·반품 포함 · 배송비 포함」(네 조합 길이가 같아 폭이 흔들리지 않음) |
| 다른 지표 | 적용되지 않는 칸은 펼친 창에서 막고 버튼 글에서 뺀다. 하나도 적용되지 않으면(방문고객수) 버튼을 숨긴다. 값은 지표를 바꿔도 기억 |
| 기준 표기 | 버튼 글이 늘 보이므로 따로 적지 않는다. **비교 기간도 같은 기준으로 다시 계산**해 ▲▼ 증감이 같은 기준끼리 비교되게 한다 |
| 미제공 표기 | 「미제공」 배지 · 「API에 해당 지표 없음」 · 붉은색 안 씀은 그대로. 합계 칸 제목이 안 들어가면 줄인다 (아래 결정) |

**지표별 적용 — 확정 (사용자 결정 2026-11-10, Claude Design 가정 표 그대로)**

| 지표 | 취소 · 반품 차감 | 배송비 포함 |
|---|---|---|
| 총매출 | 적용 | 적용 |
| 상품결제단가 | 적용 (금액 · 주문 수 모두) | **적용 안 함** — 늘 배송비 뺀 상품 금액 ÷ 상품주문 수 |
| 구매전환율 | 적용 (주문 수) | 해당 없음 |
| 방문고객수 | 해당 없음 | 해당 없음 → 버튼 숨김 |

**그 밖의 결정 (사용자 결정 2026-11-10)**
- 처음 값 — 취소 · 반품 차감 **켬**, 배송비 포함 **끔**. 마지막에 고른 값을 `sageremy.ini`에 기억한다
- 합계 칸 제목 — 칸에 안 들어가면 「합계 · 1곳 (2곳 미제공)」처럼 줄이는 규칙을 받는다
- 제공 몰이 1곳일 때 「비중 100.0%」 줄 빼기 — **받지 않는다** (지금 표기 유지)
- 마켓컬리 — **대시보드에 남기고 「미연동」으로 표시**한다 (4곳 · 요약 줄 5칸 유지). Claude Design은 3곳(4칸)으로 폭을 계산했으므로 5칸 기준으로 다시 받아야 한다

### 4-2. Claude Design 답 5차 — 그림 5a ~ 5e, 규격 21 · 22 (2026-11-10)

Claude Design 프로젝트 맨 위 묶음 「5차」. Claude Design도 화면에서 직접 열어 확인하지 않았다고 했고, **이쪽도 그림을 아직 보지 않았다** — 구현 주제를 시작할 때 사본을 떠서 값을 대조한다.

**합계 칸 제목** — 몰 칸 안쪽 폭 최소 창 158 · 1440 창 201 (Claude Design 계산). 아래 순서로 써 보고 칸에 들어가는 첫 모양을 쓴다

| 순서 | 모양 | 폭 (Claude Design 계산) |
|---|---|---|
| ① 이름 | 「합계 · 1곳 (스마트스토어 · 쿠팡 윙 · 마켓컬리 제외)」 | 약 236 |
| ② 상태별 개수 | 「합계 · 1곳 (1곳 미연동 · 2곳 미제공)」 | 약 167 |
| ③ 개수만 | 「합계 · 1곳 (3곳 제외)」 | 약 98 |
| ④ 괄호 생략 | 「합계 · 1곳」 | 약 45 |

- 방문고객수(CAFE24만 제공)는 1440 창에서 ②(5d), 최소 창에서 ③(5e)
- ④도 넘치면 오른쪽 말줄임 (몰 4곳이면 여기까지 가지 않는다)
- ②의 상태 순서는 **미연동 → 미제공** — 상태 판정 순서(`SageDashboardController::displayState`)와 같다 (사용자 결정 2026-11-10)
- 몰마다 빠진 이유는 옆 칸 배지에 늘 보인다

**상세 표 안내 문장** — 지금처럼 이름을 그대로 쓴다. 예 「스마트스토어 · 쿠팡 윙 · 마켓컬리 제외 — 합계 · 비중 · 순위는 1곳 기준」(약 330). 최소 창에서 쓸 수 있는 폭 약 845라 줄이지 않는다 (Claude Design 계산)

**그림**
- 5a 총매출 — 펼친 창, 두 칸 모두 켬, 버튼 글 「취소·반품 차감 · 배송비 포함」
- 5b 상품결제단가 — 배송비 칸 막힘, 설명 「상품결제단가는 늘 배송비를 빼고 계산합니다」, 버튼 글 「취소·반품 차감」
- 5c 구매전환율 — 닫힌 버튼 「취소·반품 차감」
- 5d · 5e 방문고객수 — 버튼 숨김, 각각 1440 창 · 최소 창 합계 칸
- 체크박스를 누르면 요약 줄 · 차트 · 비교 카드 · 표를 바로 다시 계산한다

**기존 그림(5a ~ 5e 밖)** — 마켓컬리가 연동된 상태로 그려진 채 **그대로 둔다** (사용자 결정 2026-11-10). 미연동 표시는 기존 미연동 상태 그림과 5d · 5e가 기준

### 결정 전 선택지 (기록)

1. **방문고객수 · 구매전환율 처리** — 네이버 · 쿠팡은 받을 수 없다. 두 몰은 「미제공」으로 두고 CAFE24만 방문자를 받을지, 아니면 이 두 지표를 대시보드에서 뺄지
2. **총매출 정의** — 세 몰을 같은 기준으로 맞춘다. 기준 시각(결제일 권장 — 네이버 `PAYED_DATETIME` · 쿠팡 `paidAt` · CAFE24 `date_type=pay_date`), 배송비 포함 여부, 취소 · 반품 차감 여부(조회 시점 잔액 vs 최초 결제액)
3. **주문수 정의** — 주문번호 단위 vs 상품주문 단위 (네이버는 상품주문, 쿠팡은 배송번호 행이라 `orderId` 중복 제거 필요)
4. **로컬 저장(캐시) 도입 여부와 범위** — 위 요청량 때문에 필요하다고 판단. 다시 받을 최근 기간
5. **키 · 토큰 저장** — T22는 「입력 값을 저장하지 않는다」였다. 실제 연동은 저장이 필수다 (CAFE24 refresh token은 2시간마다 바뀌고, 쿠팡 키는 180일마다 바뀐다). `sageremy.ini` 평문인지 OS 키 저장소(macOS 키체인 등)인지
6. **쿠팡 로켓그로스 주문 포함 여부** — 별도 API, 분당 50회
7. **CAFE24 리포트 · Analytics API 사용 문의** — 카페24 개발센터에 `mall.read_salesreport`(hourlysales 등) 승인과 Analytics 사용 조건을 문의할지. 승인되면 요청량 · 계산이 크게 줄어든다
8. **DEBT_LOG 연동 항목** — 「실제 API 연결 주제」를 가리키는 두 항목을 함께 다룬다: `sageremy.ini` 자동 생성 시 데모 4곳 정상(위험도 중), 전용 `QThreadPool` · 요청 취소(위험도 중)

## 5. 실제 키로 확인할 것 (연결 확인 창 · 실기)

문서로 확정하지 못해 실제 응답으로 재야 하는 값이다.

| 몰 | 확인할 것 |
|---|---|
| 네이버 | 과거 조회 한도(1년 · 10년 전 결제일), `pageSize` 최대값, 응답의 결제 시각 필드명, 토큰 `expires_in` |
| 쿠팡 | 과거 조회 한도, `createdAtFrom/To`의 기준 시각, **고객이 로켓그로스를 쓰는지** (결정 6) |
| CAFE24 | 과거 조회 한도, `orders/count`의 시간 단위 구간 가능 여부, 개발자 어드민 「권한관리」에 `mall.read_analytics`가 있는지, Analytics `visitors/view` 호출 가능 여부 · 실제 limit · 인증 헤더(Bearer / Basic) |
| 공통 | 고객 PC 공인 IP가 고정인지 (네이버 IP 3개 · 쿠팡 10개 제한) |

## 6. 운영상 위험 (고객에게 미리 알릴 것)

- **IP 고정 필요** — 네이버 · 쿠팡은 등록 IP에서만 응답한다. 유동 IP면 대시보드가 「연동 오류」로 바뀐다
- **정기 갱신** — 쿠팡 키 180일, 네이버 연 2회 통합매니저 인증, CAFE24는 2주 넘게 안 쓰면 재인증
- **데이터 반영 지연** — 쿠팡 결제 후 약 10분, 네이버 조회 끝 시각 5초 전 권장
- **네이버 통계 API 리뉴얼 미정** — 다시 열리면 방문자수를 붙일 수 있다

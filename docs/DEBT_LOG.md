# 기술부채 로그 (DEBT_LOG)

이번 작업 범위 밖이라 남겨둔 위험 요소를 기록한다. 즉시 해결이 아니라 추적이 목적이다.
해결한 항목은 `## 해결됨` 섹션으로 옮긴다.

## 열린 항목

### [2026-11-24] 구조불일치 — 데이터 확인 기록 정리 거리 — 안 쓰게 된 상수 · Combined 상태, 방문자 실패 때 남는 기록, 줄바꿈 든 값, shownValue 중복
- 위치: SageRemy/infra/infra/mall/SageMallDefine.h (SAGE_MALL_ERROR_KEY_DETAIL_FORMAT · SAGE_MALL_ERROR_KEY_VALUE_FIELD_DETAIL_FORMAT · SAGE_CAFE24_ERROR_VISITORS_HOUR_DETAIL_FORMAT), core SageMallServerResponseState::Combined, SageCafe24MallSalesSource.cpp (fetchVisitors · shownValue), SageCoupangMallSalesSource.cpp (shownValue), SageMallDataCheckLog.cpp
- 설명: 고객 CAFE24 멈춤을 급히 고치느라 리뷰 Minor를 미뤘다(R1 · R2 · R4 · R6, S1). 방문자를 받다 중간에 실패하면 화면은 방문자 미제공인데 그 전 날의 방문자 기록은 「받은 그대로」로 남는다. 서버 문자열에 줄바꿈 · 「 | 」가 있으면 기록 한 줄 형식이 깨진다
- 위험도: 낮음
- 후속: 다음 브랜치에서 상수 · Combined 정리, 방문자 기록은 성공할 때만 합치기, 기록 전 줄바꿈을 공백으로, shownValue를 SageMallJsonValue.h로

### [2026-11-24] 가정 — CAFE24 취소 완료인데 claim_quantity 0인 품주를 받은 그대로(차감 0) 센다
- 위치: SageRemy/infra/infra/mall/SageCafe24MallSalesSource.cpp (readClaimQuantity · addItem)
- 설명: 사용자 지시(2026-11-24 「걍 온대로 보여줘」)대로 claim 0을 따른다. 상태는 취소 완료라 결제액이 0이 아니면 취소된 줄이 매출 · 주문 수에 들어간다. 지난 실제 응답에서는 이런 줄의 결제액이 0.00이었다(T23 측정). 상품주문 수에는 1로 들어간다
- 위험도: 중
- 후속: 고객 data-check.log의 해당 줄과 결제액을 보고 「상태 기준 전량 차감」으로 바꿀지 정한다

### [2026-11-24] 구조불일치 — CAFE24 offset 15000 한도는 아직 받기를 멈춘다
- 위치: SageRemy/infra/infra/mall/SageCafe24MallSalesSource.cpp (fetchRangePages)
- 설명: 「주문 수보다 적게 받음」은 이제 기록만 하는데, 한 조회 구간에 주문이 15000건을 넘으면 같은 「다 받지 못함」인데도 멈춘다(리뷰 R5)
- 위험도: 낮음
- 후속: 한도에 닿는 일이 생기면 구간을 더 잘게 나누거나 받은 만큼 보이고 기록하게 바꾼다

### [2026-11-18] 임시구현 — 「오늘」 방문자 비교가 새로고침 중 잠깐 맞지 않는다
- 위치: SageRemy/core/core/dashboard/SageSalesSummary.cpp (`comparedBins` — 받은 칸 목록의 마지막 칸을 뺌)
- 설명: 시작 시 안(00시대 또는 정한 시작 시)에서 받은 1칸 데이터가 남은 채 다음 시 이후 새로고침하면 새 값이 올 때까지 방문자가 0으로 보이고, 새로고침 중에는 캡션 · 열 이름이 새 시각(예: 15:00)을 말하지만 남은 값은 옛 데이터의 다 지난 시간(14:00까지)이다. 둘 다 「갱신 중」 회색으로 보이는 동안뿐이다 (리뷰 1 · 2회차)
- 위험도: 낮음
- 후속: 새로고침 중 문구를 남은 값의 시각으로 맞출지 디자인에 묻는다

### [2026-11-18] 검증누락 — 프로세스 시간대를 바꾸는 테스트를 macOS · Linux에서 돌리지 않았다
- 위치: tests/SageTestTimeZone.h (`qputenv("TZ")`, UTC0 · PST8PDT), 이를 쓰는 테스트 6개
- 설명: Windows에서는 기본 · UTC0 · PST8PDT 세 시간대로 ctest 66/66을 확인했다. 테스트는 행마다 1월 지역 오프셋을 먼저 비교해, TZ가 먹지 않으면 실패로 드러나게 했다
- 위험도: 낮음
- 후속: macOS CI를 돌릴 때 이 테스트들이 통과하는지 확인한다

### [2026-11-18] 가정 — 쿠팡 발주서 createdAt 기준과 로켓그로스 출고일 조건을 실기로 확인하지 않았다
- 위치: SageRemy/infra/infra/mall/SageCoupangMallSalesSource.cpp (발주서 조회를 결제일 하루 앞으로만 넓힘, 로켓그로스 paidDate 조회)
- 설명: 발주서 createdAt이 주문 시각 기준이면 주문 이틀 뒤 결제(무통장 입금 등)가 빠질 수 있다. 로켓그로스가 출고 전 주문을 내주지 않으면 오늘 · 어제 값이 작게 나오고 7일 다시 받기로 나중에 채워진다
- 위험도: 중
- 후속: 새 빌드를 고객에게 보낸 뒤 판매자 센터 기간별 숫자와 대조한다

### [2026-11-18] 구조불일치 — 연결 확인 창(SageMallConnectionDlg)이 인증 줄 상태까지 맡아 커졌다
- 위치: SageRemy/ui/ui/dialogs/SageMallConnectionDlg.cpp (약 520줄 — 미리 채움 · 가림 칸 · 인증 줄 유효 / 만료 / 키 변경 / 거절 뒤 다시 읽기 · 성공 뒤 다시 그리기 · 안내 줄 문구 고르기)
- 설명: 기존 「인증 단계」 책임의 연장이라 이번에는 나누지 않았다(리뷰 1회차 S4). 상태가 더 늘면 SageOrderPlacePanel처럼 인증 줄 패널로 나눌 후보
- 위험도: 낮음
- 후속: T23을 끝낼 때 sageremy-plan 「책임 재측정」에서 인증 줄 패널 분리를 검토한다

### [2026-11-18] 검증누락 — 연결 확인 창 안내 줄 줄 수를 macOS 글꼴로 재지 않았다
- 위치: SageRemy/ui/ui/dialogs/SageMallConnectionDlg.cpp (안내 줄 최대 3줄, 창 폭 480)
- 설명: Windows offscreen 실측: 만료 문구 2줄, 키 변경 문구 3줄(디자인 계산은 2줄, 상한 3줄에 걸림). macOS Pretendard 폭이 넓으면 키 변경 문구가 4줄이 될 수 있고, 말줄임이 없어 창 높이만 늘어난다
- 위험도: 낮음
- 후속: macOS 빌드에서 `docs/screenshots/T23/11e`와 같은 상태를 캡처해 3줄 이하인지 확인하고, 넘으면 디자인에 문구 줄이기를 묻는다

### [2026-11-18] 기존부채 — Windows GDI 글꼴 엔진에서 앱 글꼴 등록이 「패밀리가 다릅니다」로 실패할 수 있다
- 위치: SageRemy/ui/ui/style/SageFontRegistry.cpp (`applicationFontFamilies` 대조), SageRemy/main.cpp (`SAGE_QPA_PLATFORM_ARGUMENTS` = `windows:fontengine=gdi`)
- 설명: 오류 상세 창 고정폭 글꼴을 재려고 만든 측정 프로그램을 `-platform windows:fontengine=gdi`로 띄우니 `registerApplicationFonts`가 「Path=:/fonts/PretendardSemiBold.ttf, Expected=Pretendard, Actual=Pretendard SemiBold」로 실패했다(GDI는 굵기별 옛 패밀리 이름을 돌려줌). 앱도 같은 등록 코드와 같은 엔진 인자를 쓰므로 Windows에서 시작 때 글꼴 오류로 멈출 수 있다. 실제 앱 실행으로는 확인하지 않았다. macOS(고객) · offscreen 테스트는 해당 없음
- 위험도: 높음
- 후속: 실제 Windows 앱 실행으로 확인하고, 실패하면 GDI의 굵기별 패밀리 이름도 받게 고친다

### [2026-11-18] 검증누락 — 오류 상세 창 고정폭 글꼴(Menlo · Consolas · D2Coding)을 macOS · Linux 실제 화면에서 보지 않았다
- 위치: SageRemy/ui/ui/style/SageFontCatalog.cpp (`makeMonospaceFont`), SageRawTextView.cpp (FixedHeight 줄 18 · 기준선 보정 — Qt 배치의 4/5 비율에 기댐)
- 설명: Windows는 측정 프로그램으로 확인했다 — Consolas 12px, 한글은 맑은 고딕 12px로 대체. offscreen 캡처(`docs/screenshots/T23/9b`)의 요청 줄 한글은 캡처 환경이 고른 다른 글꼴(Ami R)이라 실제 화면보다 작다. Menlo의 한글 대체 · Linux 대체 고정폭 · 기준선 보정은 실기로 보지 않았다
- 위험도: 중
- 후속: macOS 빌드를 돌릴 때 오류 상세 창을 캡처해 확인한다

### [2026-11-18] 검증누락 — 측정 파일의 서버 응답 미리보기는 키 · 토큰 값을 가리지 않는다
- 위치: SageRemy/infra/infra/mall/SageMallProbeReport.cpp (`addReply` — 2xx가 아닌 응답 본문 앞 300자), SageCafe24ApiProbe.cpp (`addVisitorsReply` — 403 본문)
- 설명: 대시보드 오류의 서버 응답은 이제 `SageMallHttp::maskedSecrets`로 가리지만, 고객이 보내 주는 측정 파일은 범위 밖이라 그대로다. 토큰 응답 본문은 측정 파일에 넘기지 않으므로, 실리는 경우는 주문 · 방문자 API 오류 본문이 키나 토큰을 되돌려 보낼 때뿐이다(서버가 그러는지는 확인하지 않음)
- 위험도: 중
- 후속: 측정 파일의 본문 미리보기도 `serverResponsePreview`(가린 뒤 자르기)를 거치게 한다

### [2026-11-18] 가정 — 서버 응답 가리기가 비정상 본문 두 모양을 놓친다
- 위치: SageRemy/infra/infra/mall/SageMallDefine.h (가리기 JSON 패턴), SageMallHttp.cpp (`maskedSecrets`)
- 설명: 값 안에 백슬래시 뒤 줄바꿈이 그대로 든 본문, 문자열 안에 한 번 더 인코딩된 JSON(`"msg":"{\"access_token\":…}"`)은 가려지지 않는다. JSON 숫자 값 · 접두어 붙은 키 · XML도 대상 밖이다. 서버가 이런 본문을 보내는지는 확인하지 않았다 (리뷰 4회차 제안)
- 위험도: 낮음
- 후속: 실기 오류 본문에서 이런 모양이 보이면 패턴을 넓힌다

### [2026-11-18] 가정 — 「네트워크 오류: %1」의 Qt 오류 글에 `key=value` 꼬리표가 섞이지 않는다고 본다
- 위치: SageRemy/infra/infra/mall/SageMallHttp.cpp (`failureError` — 상태 없는 실패의 `reply.m_networkError`)
- 설명: 대시보드로 가는 원인에 `[A-Za-z]+=` 꼬리표가 없어야 한다는 규칙을 테스트로 고정했지만, 연결 거부 · 호스트 없음 · SSL 같은 Qt 오류 글은 Qt가 만들어 이 경로를 덮지 않는다
- 위험도: 낮음
- 후속: 실기 네트워크 오류 글에 `=`가 보이면 세부로 옮긴다

### [2026-11-18] 중복로직 — 툴팁 평문 감싸기 식이 세 곳에 있다
- 위치: SageRemy/ui/ui/models/SageMallSalesTableModel.cpp · ui/widgets/SageSalesKpiStrip.cpp · ui/widgets/SageElidedLabel.cpp (`SAGE_TOOL_TIP_PLAIN_TEXT_FORMAT.arg(x.toHtmlEscaped())`)
- 설명: 툴팁 형식이 바뀌면 세 곳을 함께 고쳐야 한다 (리뷰 2 · 3회차 제안 S1)
- 위험도: 낮음
- 후속: ui에 함수 하나로 모은다

### [2026-11-18] 가정 — CAFE24 주문 수 조회(orders/count)와 주문 목록이 같은 주문을 센다는 것을 실기에서 확인하지 않았다
- 위치: SageRemy/infra/infra/mall/SageCafe24MallSalesSource.cpp (결제일 덩어리마다 count 대조)
- 설명: 받은 주문 수(중복 제거)가 count보다 적으면 그 실행을 오류로 멈춘다. 삭제 주문 · 다른 쇼핑몰 · 상태 때문에 한쪽에만 세어지는 주문이 있으면 CAFE24 받기가 매번 「Expected · Received」 오류로 멈춘다. 공식 문서로는 date_type=pay_date 지원까지만 확인했다
- 위험도: 높음
- 후속: 고객 PC 연결 확인 측정 파일의 「orders/count와 orders 1쪽」 줄이 「같음」인지 확인. 「다름」이면 대조 규칙을 고친다

### [2026-11-18] 가정 — CAFE24 결제일 조회에 입금전 상태(N00 · N02) 품주가 오지 않는다는 것을 실기에서 확인하지 않았다
- 위치: SageRemy/infra/infra/mall/SageCafe24MallSalesSource.cpp (`SAGE_CAFE24_BEFORE_PAYMENT_STATUSES` → 오류)
- 설명: 사용자 결정으로 결제일 조회에 N00 · N02가 나오면 오류로 멈춘다. 실제로 섞여 오면(문서에 N02가 「주문접수중」 · 「입금전 - 카드결제대기」 두 뜻으로 적혀 있음) 그 주문이 든 기간의 CAFE24 받기가 상태가 바뀔 때까지 계속 실패한다
- 위험도: 중
- 후속: 측정 파일의 「결제 전 상태 · 입금전취소 품주 줄」 수로 확인하고, 0이 아니면 처리 규칙을 다시 정한다

### [2026-11-18] 기존부채 — 계산 기준 설정([sales_basis])의 불리언을 느슨하게 읽는다
- 위치: SageRemy/infra/infra/mall/SageMallSettingsRepository.cpp (`salesBasis` — QVariant::toBool)
- 설명: ini를 손으로 고쳐 `refund_deducted=no`처럼 쓰면 Qt가 참으로 읽는다(빈 값 · "0" · "false"만 거짓). 주문 경로 설정은 이번에 엄격하게 바꿨지만 계산 기준은 범위 밖이라 두었다
- 위험도: 낮음
- 후속: 계산 기준도 true/false/1/0만 받게 한다

### [2026-11-18] 가정 — GET 일시 오류 재시도가 쿠팡 오류 폭주 집계를 빨리 채운다
- 위치: SageRemy/infra/infra/mall/SageMallHttp.cpp (재시도도 오류 1건으로 셈)
- 설명: 5xx · 네트워크 오류를 한 번 다시 보내고 그 실패도 오류로 세므로, 쿠팡 「오류 폭주 멈춤」 규칙에 닿는 속도가 두 배가 된다
- 위험도: 낮음
- 후속: 실기에서 일시 오류가 잦으면 재시도 실패를 집계에서 뺄지 정한다

### [2026-11-17] 가정 — 쿠팡 로켓그로스 요청의 X-MARKET 헤더 · 종료일 포함 여부 · 미래 날짜 수용을 실기에서 확인하지 않았다
- 위치: SageRemy/infra/infra/mall/SageCoupangMallSalesSource.cpp (로켓그로스 덩어리 · 질의), SageCoupangConnectionChecker::rocketGrowthRequest
- 설명: `X-MARKET: KR` 헤더는 공식 문서에 없고 비공식 공개 사례(github kyw1984-code/hoonpro PR #115)를 근거로 붙였다(사용자 승인 2026-11-17, 서명에 헤더가 안 들어가 서명엔 영향 없음). Qt가 헤더 이름을 「X-Market」으로 바꿔 보낸다 — HTTP 헤더 이름은 대소문자를 가리지 않지만 쿠팡 게이트웨이가 받는지는 모른다. 종료일이 포함되지 않을 수 있어 덩어리마다 paidDateTo를 하루 넉넉히(오늘을 받을 때는 내일 날짜) 보낸다 — 서버가 미래 날짜를 거부하면 오늘이 든 모든 기간에서 쿠팡 전체가 「로켓그로스 오류」로 빠진다(반쪽 숫자 대신 빠지는 쪽). 문서의 「Order API는 [출고일] 이후의 주문을 지원합니다」 뜻도 모른다 — 미출고 주문이 늦게 잡힐 수 있으나 최근 7일은 다시 받는다
- 위험도: 중
- 후속: 고객 PC에서 쿠팡 연결 확인을 한 번 돌려 측정 파일의 로켓그로스 세 줄(같은 날 · 어제~오늘 · 오늘~내일)의 응답 코드와 paidAt 날짜별 건수로 확인하고 맞춘다

### [2026-11-17] 임시구현 — 쿠팡 로켓그로스 주문의 취소 · 반품을 빼지 못한다
- 위치: SageRemy/infra/infra/mall/SageCoupangMallSalesSource.cpp (`canDeductAllRefunds` false), 계산 기준 펼친 창 · 상세 표 제목 안내
- 설명: 로켓그로스 주문 API는 결제된 주문만 주고 취소 · 반품 정보가 없다(공식 문서). 그래서 「취소 · 반품 차감」을 켜도 로켓그로스 몫은 결제 금액 그대로 들어가고, 화면에 그 사실을 안내한다(Claude Design 6차 규격 23 · 24). 반품 · 취소 목록 API에 로켓그로스 건이 나오는지는 모른다
- 위험도: 중
- 후속: 측정 파일의 반품 · 취소 줄과 로켓그로스 주문번호 겹침 수로 로켓그로스 취소가 그 API에 나오는지 확인하고, 나오면 빼는 쪽으로 바꾼다. 안 나오면 쿠팡 셀러지원에 문의

### [2026-11-17] 가정 — 로켓그로스 주문이 판매자배송 발주서에도 함께 잡히거나, 한 주문 안에서 같은 옵션 ID가 두 줄로 오면 금액이 어긋난다
- 위치: SageRemy/infra/infra/mall/SageCoupangMallSalesSource.cpp (발주서 + 로켓그로스 합산, 중복 키 orderId/vendorItemId)
- 설명: 발주서와 로켓그로스는 따로 더한다 — 같은 주문이 양쪽에 나오면 두 번 센다. 로켓그로스 중복 제거 키는 「주문번호 + 옵션 ID」라, 한 주문에 같은 옵션 ID가 두 줄로 오면 하나만 센다. 둘 다 공식 문서로 확인하지 못했다
- 위험도: 중
- 후속: 측정 파일의 「로켓그로스 · 발주서 주문번호 겹침」 수와 「한 응답 안 중복 키 수」로 확인한다

### [2026-11-17] 구조불일치 — 로켓그로스 안내 문구에 「쿠팡」이 박혀 있고 판정은 몰을 가리지 않는 기능 표시로 한다
- 위치: SageRemy/core/core/dashboard/SageDashboardDefine.h (`SAGE_UI_SALES_ROCKET_GROWTH_EXCLUDED` · `SAGE_UI_SALES_TABLE_NOTE_REFUND_UNDEDUCTED` · `SAGE_UI_SALES_BASIS_REFUND_UNDEDUCTED_NOTE`)
- 설명: 보이고 숨기는 판정은 `canDeductAllRefunds`(몰 무관)인데 문구는 Claude Design 답대로 「쿠팡 로켓그로스」를 쓴다. 다른 몰이 false가 되면 문구가 틀린다
- 위험도: 낮음
- 후속: 다른 몰이 취소 · 반품을 다 못 빼게 되면 문구를 몰별로 받게 바꾼다

### [2026-11-17] 가정 — 로켓그로스 · 판매자배송 요청 간격 장치가 오류 기록 · 멈춤을 따로 센다
- 위치: SageRemy/main.cpp (로켓그로스 전용 SageMallRequestLimiter, `SAGE_MALL_ERROR_HOLD_RULES` 공유)
- 설명: 1300ms 간격에서는 「5초에 오류 20건 초과」 멈춤 규칙이 사실상 걸리지 않고, 쿠팡 오류 수가 두 장치에 나뉘어 IP 단위 보호가 약해진다(리뷰 1회차 S1)
- 위험도: 낮음
- 후속: 쿠팡이 IP 단위 차단을 하는 것이 확인되면 장치 키를 「몰 + API」로 바꿔 한 장치에서 센다

### [2026-11-17] 검증누락 — 매출 기록 파일 이전의 남은 경계(다른 버전 앱 동시 시작 · 경쟁 테스트의 잘못된 통과)
- 위치: SageRemy/infra/infra/db/SageSchemaInitializer.cpp (BEGIN IMMEDIATE 안 다시 읽기), tests/infra/db/SageSchemaInitializerTest.cpp `prepareKeepsSalesWhenOtherStartMarkedVersionTwoFirst`
- 설명: 다시 읽은 버전이 2보다 크면 지우지 않고 커밋해 시작한다(첫 읽기의 「더 새 버전이면 시작 멈춤」과 달리) — 버전이 다른 두 앱이 같은 파일로 동시에 시작할 때만. 경쟁 테스트는 1초 잠금에 기대 CI가 몹시 바쁘면 다시 읽기 경로를 안 거치고 통과할 수 있다(실패 쪽 흔들림은 없음). BEGIN IMMEDIATE와 DEFERRED의 차이는 테스트로 구분되지 않는다(리뷰 3회차 S1 · S2, 리뷰 상한으로 남김)
- 위험도: 낮음
- 후속: 다음에 스키마 이전을 손볼 때 다시 읽은 버전 > 2를 시작 멈춤으로 맞추고 테스트에 COMMIT 순서 확인을 더한다

### [2026-11-17] 가정 — 주문 경로 안내 줄을 「받아 둔 매출이 있을 때」 대신 ini 값으로 판단한다
- 위치: SageRemy/ui/ui/dashboard/SageDashboardController.cpp `orderPlaceSetting` (`m_hasFetchedSales`), SageRemy/ui/ui/panels/SageOrderPlacePanel.cpp
- 설명: Claude Design 답은 안내 줄 「창을 닫으면 받아 둔 CAFE24 매출을 지우고 새 기준으로 다시 받습니다」를 받아 둔 매출이 있을 때만 보이라고 했다. UI 스레드에서 DB를 읽지 않는 규칙(threads-and-db.md) 때문에 「CAFE24 연동 && ini의 마지막 성공 시각 있음」으로 대신했다. 그래서 「오늘」만 받아 DB에 저장된 날이 없거나, 고객이 `sageremy.db`를 지운 뒤 아직 받지 않았을 때도 안내 줄이 보인다(그때도 닫으면 실제로 다시 받으므로 동작 안내로는 맞다). 데모 상태에서도 보일 수 있다
- 위험도: 낮음 — 문구가 조금 앞서 나올 뿐 데이터는 같다
- 후속: 저장된 날 수를 컨트롤러가 받기 결과로 함께 알게 되면 그 값으로 바꾼다

### [2026-11-17] 가정 — 설정 저장 실패 되돌리기의 남은 한계(손으로 고친 값 덮어쓰기 · 드문 스레드 경쟁)
- 위치: SageRemy/infra/infra/mall/SageMallSettingsRepository.cpp `writeValues`
- 설명: 되돌린 키는 Qt `QSettings`의 같은 파일 공유 캐시에 「바꾼 값」으로 남아, 파일을 쓸 수 있게 된 뒤 처음 열리는 `QSettings`가 그 값(=원래 값)을 파일에 다시 쓴다 — 그 사이 사용자가 ini의 같은 키를 손으로 고쳤다면 원래 값으로 덮인다. 또 이전 값 읽기 · 쓰기 · 되돌리기가 한 잠금 안에 있지 않아, 두 스레드가 같은 키(CAFE24 `refresh_token`을 토큰 소스와 연결 확인이 동시에, 같은 몰 `last_success`)를 저장하다 둘 다 실패하면 캐시가 디스크와 어긋날 수 있다. 파일을 쓸 수 없는 상황까지 겹쳐야 하고, 고치기 전보다 나빠지지 않았다(리뷰 1회차 분석 — Qt 소스는 직접 보지 못함)
- 위험도: 낮음
- 후속: 같은 키 저장이 겹치는 경로가 늘면 설정 저장소에 파일 단위 잠금을 둔다

### [2026-11-17] 검증누락 — CI(macOS) 없이 반영한 브랜치 (2026-11-16 이후)
- 위치: `fix/t23-coupang-check-date` · `fix/t23-cafe24-real-response`(앞 세 커밋은 작업 브랜치 임시 CI 43822816138 · 43825740559에서 macOS 빌드 · 테스트 통과, 뒤 커밋은 미실행) · `fix/t23-cafe24-token-overwrite` · `fix/naver-token-expiry-overflow` · `fix/db-reject-newer-schema` · `refactor/empty-sales-days` · `fix/naver-reuse-duration-name` · `refactor/period-bar-renew` · `refactor/table-view-overlap` · `fix/settings-save-failure-cache` · `test/connection-check-cancel` · `feature/t23-cafe24-order-place-setting` · `fix/table-view-model-connections` · `test/mall-test-http-helpers` · `test/mall-test-shared-helpers` · `test/mall-test-more-helpers` · `feature/t23-coupang-rocket-growth` · `fix/t23-mall-response-guards` · `fix/t23-error-cause-split` · `feature/t23-error-detail-dialog` · `fix/t23-server-response-states` · `feature/t23-connection-check-saved-values` · `fix/t23-period-kst` · `fix/t23-today-visitor-comparison` · `fix/t23-show-received-values` — `fix/t23-macos-deployment-target`은 작업 브랜치 CI 43807896681 통과
- 설명: push와 CI는 사용자가 지시할 때만 한다(사용자 지시 2026-11-17 「push도 하지마」). 위 브랜치는 Windows 로컬 검증(전체 빌드 경고 0 · ctest 전체 · `check_rules.py` · clang-format · 바뀐 cpp clang-tidy)과 리뷰만으로 로컬 develop에 반영했다. clazy · macOS 빌드 · 정적 분석 job은 돌지 않았다
- 위험도: 낮음 ~ 중 — macOS 컴파일러 경고 · clazy 위반이 다음 CI에서 드러날 수 있다
- 후속: 다음 push · CI 지시 때 develop HEAD의 macOS CI가 모두 통과하면 해결로 옮긴다. 결과물 저장 공간(artifact quota)이 차 있으니 그 전에 정리가 필요하다

### [2026-11-17] 가정 — CAFE24 품주 금액 계산식은 공개 자료의 해석이고 주문 전체 할인을 빼지 않는다
- 위치: SageRemy/infra/infra/mall/SageCafe24MallSalesSource.cpp `readItemPaymentAmount`
- 설명: 품주 `payment_amount`가 비면 `(판매가 + 옵션가) × 수량 − 추가할인 − 쿠폰할인 − 앱할인`으로 계산한다. 판매가가 개당 값 · 할인 칸이 줄 전체 값이라는 해석은 API 문서 설명과 운영 중인 집계(linkmerce)를 근거로 했고 고객 쇼핑몰 숫자와 대조하지 않았다. 「전체 금액 기준」 쇼핑몰은 주문 전체에 붙은 쿠폰 · 회원 할인이 품주 칸에 없을 수 있어 CAFE24 매출이 약간 많게 잡힐 수 있다
- 위험도: 중
- 후속: 고객에게 같은 기간 CAFE24 관리자 매출을 받아 대조하고, 차이가 크면 주문 단위 할인(`initial_order_amount`의 할인 칸)을 품주에 나눠 빼는 방식을 검토한다

### [2026-11-17] 가정 — 「할인금액 자동계산」 쇼핑몰은 취소 줄 · 교환상품 줄이 결제금액 "0.00"으로 올 수 있다
- 위치: SageRemy/infra/infra/mall/SageCafe24MallSalesSource.cpp `readItemPaymentAmount` (값이 있으면 그대로 씀)
- 설명: 공개 실제 응답에서 취소 완료 줄의 `payment_amount`가 "0.00"이었다. 이 값을 그대로 쓰면 「취소 · 반품 차감」을 끈 총매출에서 그 취소액이 빠진다. 교환상품 줄(`N01`)이 "0.00"으로 오면 교환 건 매출이 0이 된다(미확인). 고객 쇼핑몰은 자동계산을 쓰지 않아(결제금액 null) 지금은 해당되지 않는다
- 위험도: 중
- 후속: 자동계산을 쓰는 쇼핑몰이 생기면 그 응답으로 취소 · 교환 줄 금액을 확인하고, 필요하면 결제금액이 있어도 취소 줄은 판매가로 계산한다

### [2026-11-17] 가정 — 교환 신청만 된 줄(E00)은 교환상품 줄이 생기기 전까지 매출에서 빠진다
- 위치: SageRemy/infra/infra/mall/SageCafe24MallSalesSource.cpp `addItem` (`SAGE_CAFE24_EXCHANGE_STATUS_PREFIX`)
- 설명: 교환 원래 줄(E…)은 모두 뺀다(사용자 결정 2026-11-17 ②). 교환상품 줄 `N01`은 「교환접수」 때 생기므로, 신청(E00) · 접수 거부(E11) 상태 동안은 그 품주가 어디에도 세어지지 않는다(미확인 — 교환 실제 응답을 보지 못했다)
- 위험도: 낮음
- 후속: 교환 주문이 있는 기간을 관리자 화면과 대조해 차이가 나면 E00 · E11 원래 줄을 세는 방식을 검토한다

### [2026-11-17] 검증누락 — 계산한 품주 금액이 음수면 그 실행의 CAFE24 매출 전체가 연동 오류가 된다
- 위치: SageRemy/infra/infra/mall/SageCafe24MallSalesSource.cpp `readItemPaymentAmount` (`SAGE_CAFE24_ERROR_ITEM_PAYMENT_AMOUNT`)
- 설명: 판매가 · 할인으로 계산한 값이 0보다 작으면 필드 뜻을 잘못 본 신호로 보고 오류로 멈춘다(사용자 결정 2026-11-17 R4, 배송비와 같은 원칙). 실기 응답에서 생기는지는 모른다
- 위험도: 낮음
- 후속: 실기에서 이 오류가 나면 문구의 값으로 원인 품주를 찾아 계산식을 고친다

### [2026-11-17] 성능 — CAFE24 방문자를 날마다 한 번 요청해 긴 기간을 처음 받을 때 오래 걸린다
- 위치: SageRemy/infra/infra/mall/SageCafe24MallSalesSource.cpp `fetchVisitors` · `fetchVisitorDay`
- 설명: 실기 응답에 날짜가 없어 하루씩 요청한다. 저장되지 않은 1년을 고르면 방문자 요청만 365번이고 CAFE24 요청 간격 500ms 기준 약 3분이 더 걸린다(계산값, 실측 아님). 방문자가 NULL로 저장된 날을 다시 받을 때도 같다
- 위험도: 낮음
- 후속: 실기에서 체감되면 `format_type=day` 요청이 날짜를 주는지 확인해 긴 기간은 일 단위로 받는 방식을 검토한다

### [2026-11-13] 가정 — CAFE24 애널리틱스 미이용 · 과거 조회 한도 · 당일 반영 때의 방문자 응답을 모른다
- 위치: SageRemy/infra/infra/mall/SageCafe24MallSalesSource.cpp (403 처리 · 방문자 페이지 받기), SageStoredMallSalesSource.cpp (방문자를 줄 수 있는 몰의 NULL 날 다시 받기)
- 설명: 애널리틱스를 쓰지 않는 몰이 403이 아닌 오류를 주면 긴 기간 매출까지 실패한다. 조회 한도 밖 과거 날짜나 당일 실시간 반영 여부도 모른다(측정은 1 · 365 · 1095 · 3650일 전만 잼). 200 빈 배열이면 방문자 0을 「제공」으로 저장하고, 7일 밖 날은 다시 받지 않는다. 403이 이어지면 방문자가 NULL인 날이 있는 기간을 고를 때마다 주문까지 다시 받는다(사용자가 받아들인 대가, 2026-11-12)
- 위험도: 중
- 후속: 고객 PC 실기에서 애널리틱스 이용 여부 · 측정 파일의 과거 날짜 결과를 보고 403 처리 · 빈 배열 처리를 맞춘다
- 경과: [2026-11-17] 고객 쇼핑몰은 애널리틱스를 쓴다(200). 과거 한도 — 1095일 전은 빈 배열(200 → 방문자 0을 「제공」으로 저장), 3650일 전은 **400** 「date 범위를 초과하였습니다.」라 403이 아니어서 그 기간을 고르면 CAFE24 매출까지 연동 오류가 된다(아주 오래된 기간만)
- 경과: [2026-11-18] `fix/t23-mall-response-guards` — 방문자 요청이 어떤 이유로 실패해도(403 · 400 · 5xx · 형식 등) 매출은 그대로 내고 그 실행의 방문자만 미제공으로 둔다(사용자 결정). 3650일 전 400도 이제 매출을 가리지 않는다. 단 방문자 경로의 토큰 재발급이 저장 실패 · 인증 만료로 끝나면 CAFE24 받기 전체 실패

### [2026-11-13] 가정 — 「오늘」 비교에서 현재 시 방문자는 오늘은 지금까지, 어제는 한 시간 전체다
- 위치: SageRemy/infra/infra/mall/SageStoredMallSalesSource.cpp (「오늘」 시간 칸 자르기), SageCafe24MallSalesSource.cpp (방문자 시 단위)
- 설명: 주문은 어제를 지금과 같은 시:분:초에서 자르지만 방문자는 시 단위라 자르지 않는다. 그래서 매 시 초반에 방문고객수 증감 · 구매전환율 비교가 어제 쪽으로 기운다. 지금대로 두기로 했다(사용자 결정 2026-11-12, `feature/t23-cafe24-visitors` 리뷰 1회차 R2)
- 위험도: 낮음
- 후속: 실기에서 고객이 비교를 헷갈려 하면 현재 시 방문자를 두 날 모두 빼는 방식을 다시 검토한다

### [2026-11-12] 임시구현 — CAFE24 Redirect URI를 쇼핑몰 주소로 두고 인증 코드를 손으로 복사한다
- 위치: SageRemy/infra/infra/mall/SageCafe24ConnectionChecker.cpp (`authorizationUrl` · `authorizationCode`), docs/guides/MALL_CONNECTION_CHECK.md 3-1 · 3-2
- 설명: CAFE24 회신(2026-11-12, docs/research/MALL_API_INQUIRY_DRAFTS.md 2-1)은 이 방식을 「권장하지 않음」이라고 답했고, 귀사가 관리하는 HTTPS 콜백 주소와 서버에서 시크릿 · 토큰을 관리하라고 했다. 정책에는 「통제되지 않은 환경에서 인증 코드가 유출되면 즉시 사용 차단」 조항이 있다. client_secret과 토큰은 PC의 sageremy.ini에 있다. 금지는 아니어서 지금 방식을 유지한다(사용자 결정 2026-11-12)
- 위험도: 중
- 후속: 필요해지면 자체 HTTPS 콜백 · 토큰 서버를 새 주제로 만든다

### [2026-11-12] 가정 — CAFE24 주문 · 품주 필드 해석과 페이지 끝 판단을 실기에서 확인하지 않았다
- 위치: SageRemy/infra/infra/mall/SageCafe24MallSalesSource.cpp (집계 · offset 페이지 · 요청 헤더), SageMallDefine.h (`SAGE_CAFE24_ORDERS_*`)
- 설명: 품주 `payment_amount`를 수량을 포함한 줄 전체 금액(쿠폰 할인 뒤)으로 보고 적립금 · 예치금은 빼지 않는다. 배송비 세 필드(`shipping_fee` · `shipping_fee_discount_amount` · `coupon_shipping_fee_amount`)는 서로 겹치지 않는다고 본다. 페이지 끝은 「받은 건수 < limit(1000)」으로 판단한다 — 서버가 한 번에 1000건보다 적게 잘라 주면(문서 「요청제한 100건」 표기의 뜻이 미확인) 첫 페이지 뒤 주문이 조용히 빠진다. 완료 상태인데 `claim_quantity`가 0이면 차감이 0이라 매출이 많게 잡힌다. `shop_no`를 보내지 않아 멀티쇼핑몰이면 대표 쇼핑몰(1)만 받는다. `X-Cafe24-Api-Version`을 보내지 않아 응답 형식은 앱에 설정된 버전을 따른다 (`feature/t23-cafe24-orders` 리뷰 1회차 R4)
- 위험도: 중
- 후속: 고객 PC PR1 측정 파일(주문 필드 이름 · 건수)과 CAFE24 관리자 화면의 같은 기간 값으로 확인해 T23 확인한 사실에 적고 맞춘다
- 경과: [2026-11-17] 실기로 바뀐 것 — 품주 `payment_amount`는 「할인금액 자동계산」을 안 쓰는 쇼핑몰에서 null이라 판매가 · 할인 칸으로 계산하고, 완료 상태의 `claim_quantity` null은 수량 전체로 보고, `market_id` 대신 주문경로로 스마트스토어 · 쿠팡만 거른다(`fix/t23-cafe24-real-response`). 「완료 상태인데 `claim_quantity`가 0」은 여전히 차감 0. 남은 것: 페이지 끝 판단 · `shop_no` · API 버전 헤더, 관리자 화면 숫자 대조
- 경과: [2026-11-18] `fix/t23-mall-response-guards` — 완료 상태인데 `claim_quantity`가 0이면 이제 오류로 멈춘다(사용자 결정). 페이지 잘림은 결제일 덩어리마다 `orders/count`(date_type=pay_date)와 받은 주문 수를 대조해 「받은 수 < count」면 오류로 잡는다 — 두 API가 같은 주문을 센다는 가정은 [2026-11-18] 새 항목. 상태 코드는 공식 문서 55개 허용 목록 밖이면 오류, 입금전취소 C47~C49 제외, 빈 items · 음수 금액 · 소수 수량은 오류

### [2026-11-12] 임시구현 — CAFE24 재발급 요청을 보낸 뒤 응답을 잃으면 다시 인증해야 한다
- 위치: SageRemy/infra/infra/mall/SageCafe24AccessTokenSource.cpp (재발급 요청)
- 설명: refresh token은 한 번 쓰면 폐기된다. 요청을 보낸 뒤 네트워크 오류나 제한 시간 초과(`SAGE_MALL_CONNECTION_TIMEOUT_MS`)로 응답을 잃으면 이미 폐기된 옛 refresh token만 남아, 다음 받기가 「CAFE24 인증이 만료되었습니다」로 끝나고 연결 확인 창에서 다시 인증해야 한다. 보낸 요청은 취소로 끊지 않지만(응답을 받아 저장), 응답 자체를 잃는 경우는 앱이 막을 수 없다
- 위험도: 중
- 후속: 고객 PC 실기에서 빈도를 보고, 필요하면 안내 문구(연결 확인 가이드)를 더한다

### [2026-11-12] 임시구현 — 쿠팡 반품완료로 발주서 목록에서 사라진 주문은 결제액 · 취소액에서 함께 빠진다
- 위치: SageRemy/infra/infra/mall/SageCoupangMallSalesSource.cpp (발주서 목록만 조회)
- 설명: 쿠팡 문서 「반품완료건은 발주서 목록에서 조회 불가」. 반품 · 취소 목록 API에는 금액이 없어, 발주서만 쓰기로 했다(사용자 결정 2026-11-12, PR7 결정 3). 반품이 끝난 주문은 결제액과 취소/반품액 양쪽에서 빠지므로 처음 값인 「차감 켬」 총매출은 맞고, 「차감 끔」 총매출 · 상품주문 수와 취소 건수는 작게 나온다. 부분 반품일 때 행이 통째로 사라지는지는 미확인
- 위험도: 중
- 후속: 고객 PC 실기 때 판매자 센터 값과 비교해 얼마나 빠지는지 보고, 필요하면 반품 · 취소 목록(접수일 기준) + 발주서 단건 조회로 사라진 주문의 결제액 · 결제 시각을 되살린다

### [2026-11-12] 가정 — 쿠팡 발주서의 조회 기준과 필드 해석을 실기에서 확인하지 않았다
- 위치: SageRemy/infra/infra/mall/SageCoupangMallSalesSource.cpp (`createdDateRanges` · `addOrderSheets` · `addOrderItem`), SageMallDefine.h (`SAGE_COUPANG_ORDERS_PAGE_SIZE` 등)
- 설명: `createdAt` 조회 기준(주문 · 결제)이 문서에 없어 조회 날짜를 하루만 앞으로 넓혀 받는다 — 이틀 이상 늦게 결제된 주문은 빠질 수 있다. `holdCountForCancel`(환불 예정 수량)도 취소로 센다. `shippingPrice`가 null이면 0이 아니라 오류로 본다(문서 예시에 늘 객체). 페이지 크기 50(문서 최대). 전량 취소된 건이 상태 6개 목록에 남는지 미확인. 결제액에서 쿠팡 지원 할인(`coupangDiscount`)까지 뺀다(PR7 결정 2) — 판매자 정산 금액과 다를 수 있다. 형식이 다르면 대부분 오류로 끝나 「연동 오류」로 보인다
- 위험도: 중
- 후속: 고객 PC PR1 측정 파일(발주서 「창 안」 여부 · 필드 이름)과 판매자 센터 값으로 확인해 T23 확인한 사실에 적고 맞춘다

### [2026-11-12] 가정 — 쿠팡 오류 폭주 멈춤의 「오류」 정의와 기준을 실기에서 확인하지 않았다
- 위치: SageRemy/infra/infra/mall/SageMallHttp.cpp `isErrorReply` · `sendInTurn`, SageRemy/infra/infra/mall/SageMallRequestLimiter.cpp `recordError`, SageMallDefine.h `SAGE_COUPANG_ERROR_HOLD_*` · `SAGE_MALL_ERROR_HOLD_RULES`
- 설명: 쿠팡은 「짧은 시간에 오류가 많으면 IP 차단 403 — 5초에 오류 20건이 넘으면 10분 멈춤 권장」이라고만 안내한다. 「오류」는 2xx가 아닌 응답과 네트워크 오류로 보고 취소 · 보내지 않은 요청(Held)은 세지 않는다고 가정했다(사용자 승인 계획 2026-11-12). 쿠팡이 실제로 막는 기준이 같은지는 모른다. 멈춘 뒤에도 오류 기록을 비우지 않아, 이미 나가 있던 요청이 창 안에서 오류로 돌아오면 멈춤이 그 시각 + 10분으로 늘어난다(구현 때 정함). 쿠팡 요청 간격이 250ms라 이 멈춤은 응답이 몰릴 때만 걸리는 안전망이다
- 위험도: 낮음
- 후속: 고객 PC 실기에서 쿠팡 403 「Sorry! Access denied」가 나오는지 보고 「오류」 정의 · 기준을 조정한다

### [2026-11-12] 가정 — 네이버 access token 기억 규칙을 문서 근거 없이 정했고, `expires_in`이 아주 크면 계산이 넘친다
- 위치: SageRemy/infra/infra/mall/SageNaverMallSalesSource.cpp (`accessTokenReuseMs` · `renewAccessToken`), SageMallDefine.h `SAGE_NAVER_ACCESS_TOKEN_EXPIRY_MARGIN_SECONDS`
- 설명: 토큰을 기억하는 것은 사용자 결정(2026-11-12)이지만, 만료 60초 전부터 새로 받기 · `expires_in`이 정수일 때만 기억 · 기억한 토큰으로 401이면 한 번만 다시 보내기는 네이버 문서 근거 없이 구현 때 정했다. `expires_in`이 비정상적으로 큰 정수면 `seconds − 60s`와 밀리초 변환에서 부호 있는 정수가 넘칠 수 있다(정의되지 않은 동작) — 상한 값을 추측해야 해서 두지 않았다 (`refactor/t23-mall-source-common` 리뷰 2회차 제안)
- 위험도: 낮음 — 네이버 토큰 유효시간은 시간 단위로 알려져 있어(미확인) 넘칠 값과는 거리가 멀다
- 후속: 고객 PC 측정 파일의 `expires_in`으로 실제 값을 확인해 T23 확인한 사실에 적고, 기억 규칙(여유 60초 · 정수일 때만 · 401이면 한 번)의 근거를 확인한다
- 경과: [2026-11-17] 넘침은 해소 — `fix/naver-token-expiry-overflow`에서 여유 이하이거나 밀리초로 바꾸면 qint64를 넘는 값은 기억하지 않는다(상한 숫자를 추측하지 않고 `std::chrono::milliseconds::max()`로). 아주 큰 값(9.007e18ms)에서도 QDeadlineTimer가 만료로 잘못 보지 않음을 테스트로 확인. 남은 것: 기억 규칙의 근거(측정 파일)
### [2026-11-12] 가정 — 네이버 주문 응답의 결제 시각 필드 · pageSize · 조회 경계를 실기에서 확인하지 않았다
- 위치: SageRemy/infra/infra/mall/SageNaverMallSalesSource.cpp (`addProductOrders` · `readPaidAt` · `fetchDay`), SageMallDefine.h (결제 시각 키 · `SAGE_NAVER_ORDERS_PAGE_SIZE`), SageRemy/infra/infra/mall/SageStoredMallSalesSource.cpp `previousDayUntil`(어제 비교 끝 — T23 PR7에서 옮김)
- 설명: 결제 시각 필드 `content.order.paymentDate`(+09:00)는 GitHub discussions에도 없어 가정했다. pageSize 300은 #3614 예시 값이고 최대값은 미확인이다. 서버가 `to` 경계 시각을 포함한다고 보고 어제 비교 창 끝을 정했다. 착불이 아닌 상품주문에서 배송비 세 필드가 빠질 수 있는지도 미확인이다. 형식이 다르면 조용히 틀리지 않고 결제 시각 · 금액 · 응답 오류로 끝나 네이버가 「연동 오류」로 보인다. 다만 창 밖 결제 시각도 「결제 시각을 읽을 수 없습니다」 문구로 나와, 형식 문제와 범위 문제를 Value 원문만으로 구분해야 한다(리뷰 3회차 제안). 같은 묶음배송(`packageNumber`)이 결제일 두 날에 걸치지 않는다고도 가정했다 — 「오늘」 보기는 T23 PR7부터 어제 · 오늘을 따로 받아 묶음 중복 제거가 날 사이에 공유되지 않는다. 가정이 틀리면 어제 배송비가 「오늘」 보기와 일 단위 보기에서 달라질 수 있다 (`refactor/t23-mall-source-common` 리뷰 1회차 R3)
- 위험도: 중
- 후속: 고객 PC 측정 파일(상품주문 필드 이름 · pageSize 300/1000 건수)로 확인해 T23 확인한 사실에 적고 상수를 맞춘다. 창 밖 오류가 실제로 나면 요청 창 From · To를 보이는 전용 문구로 나눈다

### [2026-11-12] 임시구현 — 몰 키 · CAFE24 refresh token을 sageremy.ini에 평문으로 저장한다
- 위치: SageRemy/infra/infra/mall/SageMallSettingsRepository.cpp `saveCredentials`, Sage{Naver,Coupang,Cafe24}ConnectionChecker `saveCredentials`, docs/guides/MALL_CONNECTION_CHECK.md 안내
- 설명: Client Secret · Secret Key · CAFE24 refresh token이 AppDataLocation의 sageremy.ini에 평문으로 남는다. 이 PC를 쓸 수 있는 사람은 읽을 수 있다(사용자 결정 2026-11-10 · 11-12로 받아들인 위험). macOS 파일 권한이 다른 OS 사용자에게도 읽기 가능한지는 확인하지 않았다
- 위험도: 높음
- 후속: OS 키 저장소 또는 암호화 저장을 새 주제로 검토(T23 범위 밖). 그 전에 파일 권한을 실측한다

### [2026-11-12] 가정 — 최근 7일 창 밖에서 생긴 취소 · 반품은 저장된 값에 반영되지 않는다
- 위치: SageRemy/infra/infra/mall/SageStoredMallSalesSource.cpp `dueRuns` (다시 받을 범위 = 오늘 포함 최근 `SAGE_SALES_REFUND_CHANGEABLE_RECENT_DAYS` 7일)
- 설명: 저장된 날은 최근 7일 안에서만 다시 받는다(사용자 결정 2026-11-12). 받은 시각을 저장하지 않으므로, 8일 이상 지난 날에 생긴 취소 · 반품이나 앱을 7일 넘게 열지 않은 사이의 변경은 그 날의 저장 값에 들어가지 않고 다시 받을 경로(전체 다시 받기 등)도 없다
- 위험도: 중 — 총매출 · 상품결제단가 · 구매전환율이 실제보다 클 수 있다(차감 켬일 때)
- 후속: 고객 PC 실기 확인 때 몰별로 늦은 취소 · 반품이 얼마나 되는지 보고 창 길이 · 날짜별 받은 시각 저장 · 다시 받기 경로를 정한다

### [2026-11-11] 가정 — 실기 측정 요청의 형식 일부를 공식 문서로 확인하지 못했다
- 위치: SageRemy/infra/infra/mall/SageCoupangApiProbe.cpp (로켓그로스 질의 · 발주서 createdAt), SageRemy/infra/infra/mall/SageCafe24ApiProbe.cpp (`halfDayRange` — 반나절 end_date), SageRemy/infra/infra/mall/SageCoupangMallSalesSource.cpp (`ordersQuery` — T23 PR7)
- 설명: 쿠팡 로켓그로스 질의 이름 paidDateFrom · paidDateTo(yyyyMMdd)는 공식 문서(403)로 확인하지 못해 조사 문서 2-2를 근거로 정했다. 쿠팡 발주서 날짜에 +09:00을 붙인 형식(T22 연결 확인은 붙이지 않음)과 CAFE24 orders/count의 시각 포함 end_date를 서버가 받는지, 쿠팡 시각에 시간대가 없을 때 KST로 읽는 것도 실기 전에는 알 수 없다. 앱이 만드는 문자열은 테스트로 고정했지만 서버가 받는지는 별개다. 틀리면 측정 파일에 4xx로 남고 연결 성공은 그대로다 T23 PR7 쿠팡 주문 소스도 발주서 날짜를 `+09:00`(공식 문서 형식)으로 보내되 `:`까지 `%3A`로 인코딩한다(문서 예시 `yyyy-mm-dd%2B09:00`는 `:` 그대로) — 서버가 이 인코딩을 받는지는 실기 전에는 모른다
- 위험도: 낮음
- 후속: 고객 PC 측정 파일로 확인해 T23 확인한 사실에 적고, PR7 · PR8에서 쓸 형식을 정한다
- 경과: [2026-11-17] 로켓그로스 질의 이름 paidDateFrom · paidDateTo(yyyymmdd)는 쿠팡 공식 문서(developers.coupang.com)로 확인했다. 남은 것(종료일 포함 여부 · 미래 날짜 수용 · X-MARKET)은 [2026-11-17] 로켓그로스 가정 항목으로 옮김
- 경과: [2026-11-17] 고객 실기(2026-11-16) — CAFE24 orders/count의 시각 포함 조회가 동작(반나절 19 · 하루 38). 쿠팡 발주서 `+09:00`(`%2B09%3A00`)은 매출 소스가 30일 매출을 받아 동작 확인, T22 연결 확인의 날짜만 보내는 형식은 400으로 거부돼 고침(`fix/t23-coupang-check-date`). 남은 것: 쿠팡 로켓그로스 질의(쿠팡 측정 파일)

### [2026-11-10] 검증누락 — Linux에서 테스트 3건이 실패한 채 Linux를 검증 대상에서 뺐다
- 위치: tests/ui/style/SageStyleTest.cpp:124 (`disabledPrimaryButtonDrawsWhiteText`) · :159 (`disabledSecondaryButtonDrawsPlaceholderTextAndIcon`), tests/ui/widgets/SageSalesTrendChartTest.cpp:547 (`noNormalMallShowsEmptyMessage`) — 줄 번호는 develop 9f3a679 기준
- 설명: develop 9f3a679의 build run 42734849636에서 linux-x64-debug · linux-x64-release 모두 같은 3건이 실패했다 (로그 `D:/ClaudeWork/SageRemy/logs/ci-9f3a679/build-failed.log`). ① 비활성 Primary 버튼 글자의 가장 밝은 점이 #f4f6f8(기대 #ffffff) ② 비활성 Secondary 버튼 글자 · 아이콘의 가장 어두운 점이 #bebcba(기대 #b4aba0) ③ 정상 몰이 없을 때 차트 영역에 색 (237, 232, 224)이 남는다. 원인은 조사하지 않았다. 같은 날 Linux는 검증 대상에서 빠졌다(사용자 결정 2026-11-10 — CI는 macOS만, Linux는 정적 분석 job에서 컴파일만)
- 위험도: 낮음 — 2026-11-10부터 Linux는 검증 대상에서 빠졌다(코드는 세 OS 공통 규칙 그대로). Linux를 다시 대상에 넣으면 이 3건이 바로 실패한다
- 후속: Linux를 다시 검증하기로 하면 이 3건에서 시작한다 — 글자 합성(Linux 글자 엔진의 안티에일리어싱)인지 그리기 차이인지 실패 이미지로 가른다 (`docs/decisions/MIGRATION_PLAN.md` 전역 리스크 6)

### [2026-11-09] 구조불일치 — 쓰는 곳 없음 — 사용자 결정으로 남김(2026-11-09): 인증 · DB 코드와 로그인 · 비밀번호 변경 창
- 위치: SageRemy/core/core/auth/ (전체), SageRemy/infra/infra/auth/ (전체), SageRemy/infra/infra/db/SageUserRepository.* · `SageSchemaInitializer`의 SageUser 스키마 (infra/db의 나머지는 T23 PR5부터 매출 저장에 쓰인다), SageRemy/ui/ui/dialogs/SageLoginDlg.* · SagePasswordChangeDlg.*, SageDefine.h의 `SAGE_UI_LOGIN_*` · `SAGE_UI_CHANGE_PW_*` · `SAGE_USER_PW_*` · `SAGE_DEFAULT_ADMIN_ID` · `SAGE_INITIAL_PW_*` · `SAGE_UI_INITIAL_ADMIN_PW_FORMAT`, SageDesignDefine.h의 `SAGE_LOGIN_DLG_*` · `SAGE_PASSWORD_DLG_*`, 테스트 tests/core/auth · tests/infra/auth · tests/infra/db · tests/ui/dialogs/SageLoginDlgTest · SagePasswordChangeDlgTest · tests/ui/SageTestAuth.h
- 설명: T21 PR6에서 로그인 화면과 기능만 뺐다 — 헤더 인증 표시 · 사이드바 「비밀번호 변경」 · 메인 창 인증 slot · `main.cpp`의 DB 준비와 인증 조립을 연결에서 끊었다. 위 코드는 「나중에 다시 넣을 수도 있으니」 지우지 않고 남겨(사용자 결정 2026-11-09), 빌드 · 단위 테스트만 되고 앱에서 쓰는 곳은 0곳이다. 쓰는 곳 0곳인 코드는 지운다는 규칙(`coding-rules` *코드를 삭제할 때*)의 예외다. 다시 붙일 때 확인할 것: 헤더(`SageHeaderPanel` 오른쪽 — 지운 `SAGE_HEADER_GAP` · `SAGE_USER_LABEL_WIDTH` · `SAGE_LOGIN_BTN_WIDTH` · `SAGE_UI_LOGIN_BTN` · `SAGE_UI_LOGOUT_BTN` · `SAGE_UI_ROLE_*`는 다시 만들어야 함, 이전 규격은 `docs/plans/done/T12-header.md`) · 사이드바(「기타」 비밀번호 변경 · `SageSidebarRole::LoginRequired` · 로그아웃 경고 `SAGE_UI_LOGIN_REQUIRED`) · `main.cpp` 조립(DB 준비 · 기본 관리자 · 처음 비밀번호 알림 · 세션 → 메인 창 인자), 조립 수준 흐름 테스트(지운 `tests/app/SageLoginFlowTest`), 캡처 도구(`tools/dialog-capture/capture.py`의 로그인 단계), 배포 결과물 확인(`.github/workflows/build.yml` `verify-package` — PR6에서 `sageremy.db` 대신 `sageremy.ini`를 보게 바꿨다. 예전 DB 확인은 결과물의 `qsqlite` 플러그인 동작도 함께 보았으므로 DB를 다시 쓰면 DB 확인을 되살린다 → T23 PR5 `feature/t23-sales-store`에서 `sageremy.db` 확인을 되살렸다, CI 미실행). T23 PR5(2026-11-12)부터 앱은 시작 때 DB를 다시 준비한다(매출 저장) — 이때 쓰지 않는 SageUser 빈 테이블도 함께 만든다. 배포된 뒤 이 테이블을 지우려면 스키마 버전 2의 옮기기 단계가 필요하다
- 위험도: 낮음 — 화면 동작에는 영향이 없다. 다만 남긴 코드가 계속 빌드 · 테스트 시간과 규칙 점검(T20) 대상에 들고, 다시 붙일 때 그사이 바뀐 화면 구조(헤더 · 사이드바)와 맞춰야 한다
- 후속: 로그인을 다시 넣기로 하면 위 「다시 붙일 때 확인할 것」대로 연결과 흐름 테스트를 되살리고, 넣지 않기로 확정하면 위 코드 · 테스트 · 상수와 스킬 문서를 함께 지운다(`Qt::Sql`은 T23 PR5부터 매출 저장이 쓰므로 남긴다, `Qt::Network`의 `QPasswordDigestor` 쓰임만 빠짐 — 몰 HTTP가 Qt::Network를 쓴다)

### [2026-11-10] 중복로직 — 화면 캡처 도구가 앱의 색 · 레이아웃 · 사이드바 순서 · 데모 값을 다시 적어 둔다
- 위치: tools/dialog-capture/capture.py:12-29 (`SIDEBAR_COLOR` · `CAPTION_COLOR` · `SIDEBAR_WIDTH` · `HEADER_HEIGHT` · `SIDEBAR_TREE_TOP_PAD` · `SIDEBAR_ITEM_HEIGHT` · `SIDEBAR_GROUP_HEADER_ROWS` · `SALES_METRIC_COUNT` · `MALL_CONNECTION_CHECK_MALLS` · `CAPTION_HEIGHT` · `CAPTION_BOTTOM_LINE` · `DEMO_MALL_COUNT` · `DEMO_RESPONSE_DELAY_MS` · `DEMO_RESPONSE_STEP_MS`) ↔ SageRemy/ui/ui/style/SageDesignDefine.h, SageRemy/core/core/dashboard/SageDashboardDefine.h(`SAGE_SALES_METRICS` · `SAGE_MALL_CONNECTION_CHECK_MALLS` · `SAGE_MALLS`), SageRemy/infra/infra/mall/SageMallDefine.h(데모 지연), sageremy.ini.example
- 설명: Python 도구가 C++ 상수를 읽을 길이 없어 값을 옮겨 적었다(`chore/t21-capture-tool-dashboard` 리뷰 R1). 이전 도구도 캡션 색 · 높이를 같은 방식으로 적어 두었다. 헤더를 구문 분석하는 방식은 지나치다고 보고 쓰지 않았다
- 위험도: 낮음 — 앱 값이 바뀌어도 앱은 그대로이고, 도구가 엉뚱한 자리를 누르거나 창을 못 찾아 CI 스크린샷 결과만 틀어진다
- 후속: 사이드바(폭 · 제목 높이 · 위 여백 · 행 높이 · 지표 수 · 「기타」 항목 순서) · 대화상자 캡션(색 · 높이) · 데모 설정(몰 수 · 지연)을 바꾸는 브랜치에서 capture.py도 함께 고친다

### [2026-11-06] 가정 — IP 미등록 판정이 대문자 「IP」만 찾는다
- 위치: SageRemy/infra/infra/mall/SageMallDefine.h `SAGE_HTTP_IP_WORD_PATTERN`, SageRemy/infra/infra/mall/SageMallHttp.cpp `failureMessage`
- 설명: 네이버 · 쿠팡의 403 응답 본문이 IP를 대문자로 쓴다고 가정했다. 실제 응답 본문은 받아 보지 않았다. 소문자(`ip`)로 오면 IP 미등록 대신 「권한이 없습니다」로 안내한다 (재리뷰 S7)
- 위험도: 낮음 — 안내 문구만 달라지고 서버 응답 앞부분은 함께 보인다
- 후속: 고객 실기 확인(T22)에서 IP를 등록하지 않은 상태의 403 본문을 받아 보고, 필요하면 대소문자 무시 또는 몰별 오류 코드로 바꾼다

### [2026-11-06] 검증누락 — 배포 결과물에 TLS 플러그인이 들어가 HTTPS 연결 확인이 되는지 확인하지 않았다
- 위치: SageRemy/packaging/CMakeLists.txt (`qt_generate_deploy_app_script`), SageRemy/infra/infra/mall/SageMallHttp.cpp (`QNetworkAccessManager`)
- 설명: T22 몰 연결 확인은 세 몰 API에 HTTPS로 요청한다. Qt 6의 HTTPS는 `tls` 플러그인(Windows `qschannelbackend` · `qopensslbackend`, macOS `qsecuretransportbackend` 등)이 실행 파일 옆에 있어야 된다. 로컬 빌드 폴더에서 테스트를 돌렸지만, 네트워크 테스트는 없고(실제 요청은 하지 않음) 설치 · 패키징 결과물(`cmake --install`, .dmg · .zip · tar.gz)에 `tls` 플러그인이 들어가는지 보지 않았다. 빠지면 연결 확인이 「네트워크 오류: TLS initialization failed」 같은 문구로 실패한다
- 위험도: 중 — 고객 실기 확인(T22 완료 기준)에서 바로 드러나지만, 원인이 판매자 설정 문제로 오해될 수 있다
- 후속: macOS 결과물(CI)의 번들 `PlugIns/tls`와 Windows 로컬 결과물의 `plugins/tls`를 확인하고, 결과물로 연결 확인 창에서 실제 요청 한 번(키가 틀려도 HTTP 401이 오면 TLS는 된 것)을 해 본다 — T23 *방문 전 준비* 줄에서 한다 (2026-11-11)
- 경과: [2026-11-13] macOS .dmg 앱 번들 `PlugIns/tls`에 `libqsecuretransportbackend` · `libqopensslbackend` · `libqcertonlybackend`가 들어 있음을 CI로 확인(`ci/t23-verify-tls`, 실행 43348989036). 남은 것: 결과물로 실제 HTTPS 요청 한 번(방문 때 연결 확인 창) · Windows 결과물 확인
- 경과: [2026-11-17] 고객 맥북(2026-11-16)에서 .dmg 결과물로 세 몰 HTTPS 요청 성공(네이버 토큰 · 쿠팡 발주서 · CAFE24 토큰 · Analytics). macOS는 해결 — 남은 것: Windows 결과물

### [2026-10-09] 검증누락 — 차트 보관 그림(눈금 · 선 겹)을 소수 배율(125% · 150%)과 배율 2(macOS 레티나)에서 확인하지 않았다
- 위치: SageRemy/ui/ui/widgets/SageSalesTrendChart.cpp `rebuildPaintCache` · `hasCurrentPaintCache` · `paintEvent`
- 설명: 눈금 · 선을 위젯 크기 × devicePixelRatio 크기의 QPixmap에 그려 두고 paint 때 붙인다. 배율이 바뀌면 paint 때 pixmap 배율과 비교해 다시 만든다. 픽셀 비교는 배율 1(offscreen · Windows gdi)에서만 했다. 소수 배율에서는 크기 × 배율이 반올림되고 위젯 위치가 기기 픽셀 기준 소수가 될 수 있어, 붙인 그림이 직접 그린 그림과 어긋나거나 흐려질 수 있다(문제가 있다고 확인한 것이 아니라 미검증). 배율이 바뀌는 경로(창을 다른 배율 모니터로 옮김)도 실제로 시험하지 않았다
- 위험도: 중
- 후속: QT_SCALE_FACTOR 1.25 · 1.5 · 2로 offscreen 비교 테스트를 더하거나, Windows 125% · 150% 화면과 macOS 레티나에서 차트를 화면 대조한다 (`fix/t21-chart-hover-cache` 리뷰 R4)

### [2026-10-09] 검증누락 — 창을 띄운 직후 창 틀 맞춤(fitToAvailableScreen)을 macOS · Linux(X11 · Wayland)에서 확인하지 않았다
- 위치: SageRemy/ui/ui/window/SageMainWindow.cpp `fitToAvailableScreen` · SageRemy/main.cpp (`show()` 직후 호출)
- 설명: `show()` 직후 `frameGeometry()`가 실제 창 틀을 반영한다는 가정으로 틀 두께를 `frameGeometry()`와 `geometry()`의 차이로 잰다. Windows에서만 확인했다. X11은 창 관리자가 틀을 늦게 붙여 `show()` 직후에는 틀 두께가 0으로 잡힐 수 있고, Wayland는 앱이 정한 창 위치를 무시할 수 있어 가운데 배치가 듣지 않을 수 있다
- 위험도: 중
- 후속: macOS 실제 PC(Mac mini)에서 1440 × 860보다 작은 화면으로 띄워 제목줄까지 가용 영역 안에 드는지 확인한다. Linux(X11 · Wayland)는 (Linux는 2026-11-10부터 검증 대상이 아니다 — 다시 대상에 넣을 때 한다)

### [2026-10-08] 중복로직 — 디자인 데모 생성식이 테스트 헤더와 infra 두 곳
- 위치: tests/ui/SageTestDashboardSales.h:35-141 · SageRemy/infra/infra/mall/SageDemoMallSalesSource.cpp
- 설명: 디자인 `rng(seed)` 난수 · 요일 효과 · 시간대 가중치로 데모 매출을 만드는 식이 ui 테스트 헤더와 `SageDemoMallSalesSource`에 따로 있다. ui 테스트는 `sage_infra`를 링크하지 않고(ui는 infra를 모른다), 디자인 고정일(2026-10-07) 숫자와 대조하는 용도라 그대로 두었다 (T21 PR3 리뷰 R6)
- 위험도: 낮음 — 두 식은 각자 디자인 숫자와 대조한다(infra는 `tests/infra/mall`). 한쪽 식만 바꾸면 ui 테스트의 입력이 앱 데모 화면과 어긋난다
- 후속: 데모 생성식을 바꿀 때 두 곳을 함께 고친다. 공용 위치(예: 테스트 전용 헬퍼 타깃)가 생기면 하나로 합친다

### [2026-10-03] 임시구현 — Windows 글자 엔진을 Qt의 예전 엔진(GDI)으로 바꿨다
- 위치: CMakePresets.json (`SAGE_QPA_PLATFORM_ARGUMENTS`), SageRemy/main.cpp, SageRemy/define/SageAppInfo.h.in
- 설명: SageSDI와 같은 글자 모양을 위해 `windows:fontengine=gdi`를 쓴다 (사용자 결정). Qt 6.8부터 기본은 DirectWrite이고, GDI 엔진은 컬러 이모지 글꼴을 그리지 못한다. 앞으로 Qt 버전에서 GDI 엔진이 빠지거나 바뀌면 앱이 기본 엔진으로 돌아간다
- 위험도: 낮음 — 지금 앱은 이모지를 쓰지 않는다. Qt를 올릴 때 확인할 항목이다
- 후속: Qt 버전을 올릴 때 GDI 엔진이 남아 있는지 · 같은 모양인지 SageSDI 화면과 다시 대조한다. 고해상도(125% · 150%) 화면에서는 재지 않았다 — 실제 PC에서 확인한다

### [2026-10-02] 검증누락 — 배포 결과물로 대시보드 · 몰 연결 확인을 해 보지 않았다
- 위치: .github/workflows/build.yml (`verify-package`), SageRemy/packaging/CMakeLists.txt
- 설명: Qt가 없는 새 러너에서 macOS 결과물이 실행되고 설정 파일(`sageremy.ini`)이 만들어지는 것까지만 CI로 확인한다 (2026-11-10부터 CI는 macOS만 — Windows · Linux 결과물은 CI가 만들지 않는다, 사용자 결정). T21 PR6(`refactor/t21-remove-login`)부터 앱이 시작 때 DB를 열지 않아 확인 대상을 `sageremy.db`에서 `sageremy.ini`(`SageMallSettingsRepository::writeExampleFileIfMissing`, 같은 `AppDataLocation`)로 바꿨다 — T23 PR5(2026-11-12)부터 앱이 다시 DB를 준비해 `sageremy.db` 확인도 되살렸다(CI 미실행) — 바꾼 확인은 `verify-macos-arm64-release`로 통과했다(build run 42741684299, `fix/t21-macos-pixel-tests` 1306a6d — `sageremy.ini` 생성 확인). 대시보드(데모 매출 받기) · 몰 연결 확인 창은 결과물로 해 보지 않았다 (로그인 창은 T21 PR6에서 앱에서 빠짐, 샘플 업무 · 파일 선택 창은 T21 PR7에서 삭제됨). Linux tar.gz는 시스템 라이브러리(`libopengl0 libegl1 libxcb-cursor0 libxkbcommon-x11-0 libxcb-icccm4 libxcb-keysyms1 libxcb-shape0`)가 있어야 실행된다 — 배포 안내에 아직 적지 않았다
- 위험도: 중 — 배포 직전 확인이다
- 후속: macOS 실제 PC(Mac mini)에 CI 결과물을, Windows에는 로컬에서 만든 결과물을 풀어 대시보드 · 몰 연결 확인까지 해 본다. Linux 시스템 라이브러리 목록을 배포 안내에 적는 일은 (Linux는 2026-11-10부터 검증 대상이 아니다 — 다시 대상에 넣을 때 한다)
- 경과: [2026-11-17] 고객 맥북(2026-11-16)에서 .dmg 결과물로 대시보드 · 세 몰 연결 확인을 함. macOS는 해결 — 남은 것: Windows 결과물

### [2026-10-01] 검증누락 — 남긴 위젯 5개에 쓰는 곳 · 직접 테스트가 없다
- 위치: SageRemy/ui/ui/widgets/SageSearchBox.cpp · SageSummaryBar.cpp · SageSelectionBar.cpp · SageSelectionCountLabel.cpp · SageEmptyState.cpp
- 설명: 남긴 위젯 5개(SageSearchBox · SageSummaryBar · SageSelectionBar · SageSelectionCountLabel · SageEmptyState) — 쓰는 곳 · 직접 테스트 없음(사용자 결정 2026-11-09로 남김). 이 위젯들을 쓰던 결과 표 · 작업 영역 패널과 그 오프스크린 테스트가 T21 PR7(`refactor/t21-remove-workflow`)에서 삭제되어 지금은 빌드만 된다. 처음 기록(입력 표 · 검색 · 선택 막대 · 요약 · 합계를 실제 업무로 확인하지 않음)을 T21 PR7에서 바꿔 썼다 — 합계 줄(`SageTableTotalBar`)은 몰별 상세 표가 쓰고 `SageMallSalesTablePanelTest`가 본다
- 위험도: 중 — 다시 쓸 때 모양 · 동작 차이가 한꺼번에 드러날 수 있다
- 후속: 재사용 주제에서 테스트와 화면 확인(macOS 스크린샷(CI) + Windows 로컬)

### [2026-10-01] 검증누락 — 표에서 마우스가 나갈 때 hover 행이 풀리는지 확인하지 않았다
- 위치: SageRemy/ui/ui/widgets/SageTableView.cpp (`viewportEvent`의 `QEvent::Leave`)
- 설명: 오프스크린 테스트에서는 viewport `Leave` 이벤트를 만들 수 없어 hover 해제를 테스트하지 않았다. 행이 바뀔 때(리셋 · 행 추가 · 삭제 — `setModel`)의 해제는 코드로만 넣었다
- 위험도: 낮음 — 틀리면 마우스가 표 밖으로 나가도 마지막 행이 옅게 남는다
- 후속: 실제 화면에서 몰별 상세 표에 행이 있을 때 마우스를 넣었다 빼 본다

### [2026-09-28] 검증누락 — Linux에서 캡션 끌어서 이동이 요청한 거리만큼 움직이는지 확인하지 못했다
- 위치: SageRemy/ui/ui/widgets/SageDialogCaptionBar.cpp (`startSystemMove`), tools/dialog-capture/capture.py
- 설명: CI(Xvfb + openbox + pyautogui)에서 (150, 100)을 끌면 창이 (600, 340) 움직여 화면 끝으로 밀려난다 (실행 36372865888 · 36373636749, 두 번 같음). Windows · macOS는 같은 스크립트로 정확히 (150, 100) 움직였다. 앱 문제인지 가짜 창 관리자 · 가짜 입력 문제인지 가르지 못했다. Wayland는 CI 환경이 없어 재지 않았다
- 위험도: 중 — Linux 사용자가 다이얼로그를 옮길 때 창이 튈 수 있다
- 후속: 실제 Linux 데스크톱(X11 · Wayland 각각)에서 메시지 상자를 끌어 본다. 튀면 `startSystemMove`의 X11 경로를 조사한다 (Linux는 2026-11-10부터 검증 대상이 아니다 — 다시 대상에 넣을 때 한다)

### [2026-09-27] 임시구현 — CI가 매 실행마다 clazy를 소스에서 빌드한다
- 위치: .github/workflows/build.yml (Build clazy 단계)
- 설명: Ubuntu apt의 clazy 1.11은 GCC 14 헤더를 파싱하지 못해 v1.17.1을 LLVM 22로 매번 빌드한다. 정적 분석 job이 약 2분 30초 길어진다.
- 위험도: 낮음 — 결과는 맞고 시간만 든다
- 후속: 빌드 결과를 캐시하거나, 배포판에 LLVM 22 기반 clazy가 나오면 apt로 되돌린다

### [2026-09-23] 임시구현 — CI가 정식 릴리스가 아닌 aqtinstall 커밋을 쓴다
- 위치: .github/workflows/build.yml (AQT_SOURCE)
- 설명: Qt 6.11의 새 Windows 저장소 구조를 aqtinstall 3.3.0이 지원하지 않아 main 커밋 076e165(PR #1000 포함)로 고정했다. 정식 릴리스가 아니다.
- 위험도: 중 — 고정 커밋이라 갑자기 깨지진 않지만, 릴리스 전 코드라 검증 범위가 좁다
- 후속: aqtinstall 3.4.0 이상이 릴리스되면 aqtsource를 지우고 aqtversion으로 되돌린다

## 해결됨

### [2026-11-18] 가정 — 「오늘」의 CAFE24 방문자 비교가 진행 중인 시간 칸에서 어제 쪽에 유리하다
- 위치: SageRemy/infra/infra/mall/SageCafe24MallSalesSource.cpp (`addVisitors` — 방문자는 1시간 단위, 끝 시각으로 자르지 않음)
- 설명: 14:05에 보면 어제 14시 칸은 60분, 오늘은 5분이 들어가 방문고객수 · 구매전환율 증감이 낮게 나온다. 매출 비교는 맞다
- 위험도: 중
- 후속: Claude Design에 비교 방식을 묻는 중 — 답대로 고친다
- 해결: [2026-11-18] `fix/t23-today-visitor-comparison` — Claude Design 13차 규격 27대로 「오늘 ~ 현재」의 방문고객수 · 구매전환율은 값 · 증감을 오늘 · 어제 모두 받은 칸의 진행 중인 마지막 칸을 빼고 비교한다. 문구 「방문자는 14:00까지 비교 · 1시간 단위」 · 「14:00까지 · 어제 대비」 · 「어제 ~14:00」, 다 지난 시간이 없으면 증감 회색 「—」 · 「01:00부터 비교」(사용자 결정 4건). 캡처 `docs/screenshots/T23/12a` ~ `12d`

### [2026-11-18] 구조불일치 — 응답 200의 값 형식 오류는 서버 응답이 빈 값이라 다음 창에서 「서버가 응답 내용을 보내지 않았습니다.」로 보인다
- 위치: SageRemy/infra/infra/mall/Sage*MallSalesSource.cpp (값 형식 오류 — 세부만 담음), Claude Design 8차 규격 25 빈 응답 문구
- 설명: 서버는 응답을 보냈지만 값 하나가 틀린 경우(예: 「CAFE24 품주 상태를 알 수 없습니다.」)에도 서버 응답 칸이 비어, 디자인의 빈 응답 문구가 사실과 다르게 읽힌다 (리뷰 3회차 S5)
- 위험도: 중
- 후속: 다음 브랜치 `feature/t23-error-detail-dialog`에서 빈 값 문구의 뜻(보내지 않음 / 담지 않음)을 디자인에 확인하고 정한다
- 해결: [2026-11-18] `fix/t23-server-response-states` — 서버 응답을 다섯 상태(원문 / 없음 / 300자 넘음(크기) / 여러 응답 비교 / 해당 없음)로 담고, 값 형식 오류는 응답이 300자 이하면 원문, 넘으면 「300자가 넘어(412 KB) 담지 않았습니다」, CAFE24 주문 수 대조는 「여러 응답을 합쳐 비교한 결과라…」, 앱 안 오류는 「서버와 관계없이 SageRemy 안에서 난 오류입니다」로 보인다(Claude Design 10 · 11 · 12차). 캡처 `docs/screenshots/T23/10a` ~ `10d`

### [2026-11-18] 가정 — 오류 상세 창에서 세부가 5줄 이상이면 세부 칸이 잘린다
- 위치: SageRemy/ui/ui/panels/SageMallErrorDetailPanel.cpp (창 640 × 440 고정, 서버 응답 상자 최소 높이 72)
- 설명: Windows offscreen 실측: 세부 2줄이면 다 보이고 상자 111, 세부 5줄 이상이면 상자가 72에서 멈추고 세부가 약 4줄에서 잘린다. 디자인 마크업도 같은 경우 넘친다. 「오류 내용 복사」에는 원문 전체가 들어간다(테스트 고정)
- 위험도: 중
- 후속: Claude Design에 긴 세부 배치를 묻는 중 — 답대로 고친다
- 해결: [2026-11-18] `fix/t23-server-response-states` — Claude Design 11 · 12차대로 오른쪽 상세의 제목 줄만 고정하고 나머지를 한 덩어리로 세로 스크롤한다. 서버 응답 상자는 자기 스크롤 없이 내용 높이(최소 72)라 세부 · 서버 응답이 잘리지 않는다. 몰을 바꾸거나 창을 다시 열면 맨 위. 테스트 `longDetailScrolls…` · `switchingBetweenLongAndShortMall…` · `choosingAnotherMallScrollsDetailBackToTop`, 캡처 `docs/screenshots/T23/10d`

### [2026-11-18] 검증누락 — 실제 오류 원인(서버 응답 포함)이 길어 상세 표의 로켓그로스 오류 설명이 잘린다
- 위치: SageRemy/ui/ui/widgets/SageMallSalesTableDelegate.cpp (원인 · 설명 한 칸), Claude Design 6차 규격 23
- 설명: 원인 문구를 한 줄로 잇게 고친 뒤 실제 HTTP 실패 문구로 캡처하니, 원인 「인증 만료 (HTTP 401) · 서버 응답: …」이 칸 폭을 거의 다 써서 디자인이 「사유를 맨 앞에」로 정한 설명이 「로켓그로스 주문을 …」으로 잘렸다. 디자인 답의 폭 계산은 짧은 원인을 전제로 했다
- 위험도: 중
- 후속: Claude Design에 표시 규칙(원인 첫 부분만 · 원인 최대 폭 · 그대로)을 묻는 중 — 답대로 고친다
- 해결: [2026-11-18] `fix/t23-error-cause-split` — Claude Design 7 · 8 · 9차대로 오류를 원인 · 세부 · 요청 · 서버 응답으로 나눠 담고, 상세 표 원인 칸은 짧은 원인만 최대 160에서 말줄임(잘렸을 때만 짧은 원인 툴팁)으로 바꿨다. 캡처 `docs/screenshots/T23/8a` · `8b` — 로켓그로스 설명 「로켓그로스 주문을 받지 못해 쿠팡 전체를 뺐습니다 · 마지막 성공 …」이 다 보인다

### [2026-11-06] 검증누락 — 연결 확인 창(SageMallConnectionDlg)을 화면 없이(offscreen) 시험하지 않았다
- 위치: SageRemy/ui/ui/dialogs/SageMallConnectionDlg.cpp (`onAuthorizeButtonClicked` · `onCheckButtonClicked` · `onCheckWatcherFinished` — T23 PR1에서 더한 측정 파일 저장 · 저장 실패 문구 조합 포함), tests/ui/dialogs/ (테스트 없음)
- 설명: 빈 칸 · 인증 코드 칸 제외 검사, 인라인 오류(쇼핑몰 ID · 브라우저 열기 실패), 확인 중 버튼 끄기, true면 「연결되었습니다.」 · false면 오류 문구를 띄우는 흐름을 테스트하지 않았다. checker 쪽(infra)과 사이드바 · 메인 창에서 창이 열리는 것까지만 시험했다 (재리뷰 S5)
- 위험도: 낮음 — 창 코드가 짧고 checker는 시험했다
- 후속: 연결 확인 창 폭 · 배치를 Claude Design 답으로 고칠 때 `SageMallConnectionDlgTest`를 가짜 checker로 만들어 위 흐름을 시험한다
- 결정: [2026-11-12] 일부 해소 — T23 PR5 `feature/t23-mall-credentials`에서 `SageMallConnectionDlgTest`에 연결 성공 문구 테스트 3개(`connectedMessageHasNoCredentialsNoteWhenSaved` · `connectedMessageTellsCredentialsSaveFailure` · `connectedMessageKeepsProbeAndCredentialsFailuresApart`)가 생겼다. 빈 칸 검사 · 인라인 오류 · 확인 중 버튼 끄기는 아직 테스트가 없다
- 해결: [2026-11-17] `feature/t23-cafe24-order-place-setting` — `SageMallConnectionDlgTest`에 빈 칸 검사(인증 코드 칸 제외 포함) · 인라인 오류(인증 주소 오류) · 확인 중 버튼 끄기 테스트를 더했다. 주문 경로 구역은 창 테스트와 `SageOrderPlacePanelTest`

### [2026-09-28] 임시구현 — design-values.md 생성 스크립트와 입력 분류표가 저장소 밖(임시 폴더)에 있다
- 위치: .claude/skills/sageremy-ui/references/design-values.md (생성물), 생성 스크립트 gen_design_values.py · t07-constants.md (`D:\ClaudeWork\SageQt\scratch\29665854-ab1b-4256-8f1f-688b9eeceb19\`)
- 설명: T07부터 design-values.md를 스크립트로 생성해 왔는데, 스크립트와 입력 분류표가 세션 임시 폴더에만 있다. 임시 폴더가 지워지면 표를 다시 생성할 수 없고, 손으로 고치면 생성 규칙과 어긋난다
- 위험도: 중 — 다음 규격 수정 때 생성 경로를 잃을 수 있다
- 후속: 스크립트와 분류표를 tools/design-values/로 옮기거나, 생성을 그만두고 표를 직접 관리하는 쪽으로 정한다 (사용자 확인)
- 해결: [2026-11-17] `docs/design-values-hand-managed` — 생성을 그만두고 표를 직접 관리하기로 확정(사용자 결정 2026-11-17). 근거: 스크립트를 다시 돌리면 216행이 나오고 지금 표는 345행 · 상수 131개가 달라, 생성기로 쓰면 T08 이후 직접 적은 값이 지워진다. 표 머리말에 관리 방식을 적음. 처음 계획(`tools/`로 옮김)은 이 확인 뒤 바뀜

### [2026-11-10] 검증누락 — 직접 지정 달력 10년 하한의 화면 기록 없음
- 위치: SageRemy/ui/ui/widgets/SageDateRangeCalendar.cpp (`isDateBlocked` · `canShowPreviousMonth` · `paintEvent`)
- 설명: `fix/custom-period-ten-year-floor` · `fix/custom-period-floor-month`에서 하한 앞 날짜 막힘, 종료일이 하한의 달이면 왼쪽 달을 하한의 달로 여는 배치, 이전 달 꺾쇠 막힘(`SAGE_COLOR_BORDER`, 사용자 결정 2026-11-10)을 넣었으나 Windows 로컬 화면을 남기지 않았다. 동작은 `SageSalesPeriodBarTest`(`datesBeforeTenYearsAreBlocked` · `previousMonthStopsAtEarliestMonth`)로만 확인했고, 꺾쇠 색 픽셀 테스트는 다음 달 · 이전 달 모두 없다. 주제 ID가 없는 단독 수정이라 `docs/screenshots/` 저장 폴더가 정해지지 않았다
- 위험도: 낮음 — 그리기는 기존 `paintChevron` · 막힌 날짜 색을 그대로 쓴다
- 후속: 다음 UI 확인 때 「직접 지정」 팝업(왼쪽 달 = 하한의 달)을 캡처하고 저장 폴더를 사용자에게 묻는다
- 해결: [2026-11-17] `docs/calendar-floor-screenshot` — Windows 로컬 offscreen으로 기간 줄 + 「직접 지정」 팝업을 그려 `docs/screenshots/T21/3g_1440x560_custom_floor_navigated.png`(하한 2016년 1월까지 이동, 이전 달 꺾쇠 막힘) · `3h_1440x560_custom_floor_reopened.png`(종료일이 하한의 달이면 왼쪽 달 = 하한의 달)로 남김 (기준 시각 2026-11-17 10:00 고정, 저장 폴더는 사용자 결정 2026-11-17). 캡처 프로그램은 저장소 밖 `D:\ClaudeWork\SageRemy\scratchloor-capture`. 꺾쇠 색 픽셀 테스트는 여전히 없다(위험도 낮음)

### [2026-11-11] 검증누락 — 연결 확인이 측정 중 취소되면 측정 파일을 저장하지 않는 분기에 단위 테스트가 없다
- 위치: SageRemy/infra/infra/mall/SageNaverConnectionChecker.cpp · SageCoupangConnectionChecker.cpp · SageCafe24ConnectionChecker.cpp `check` (측정 run이 false면 저장하지 않고 취소 문구로 끝남), 같은 함수의 「연결 성공 → 연동 정보 저장 → 측정」 경로 (T23 PR5 `feature/t23-mall-credentials`)
- 설명: 이 분기는 토큰 · 확인 요청이 실제 몰에서 성공해야 닿는다. 몰 주소가 상수라 로컬 서버로 돌릴 수 없어 코드 리뷰로만 확인했다. 그 앞의 측정 run이 취소되면 false를 돌려준다는 것은 측정 테스트 3개(`runSkipsRemainingStepsWhenCanceled`)가, 요청 전 취소는 checker 테스트 3개(`checkReportsCancelWithoutRequest`)가 확인한다. 연결이 되면 측정 전에 연동 정보를 저장하는 경로도 같은 이유로 테스트가 없다 — 저장소 읽기 · 쓰기는 `SageMallSettingsRepositoryTest`가, 저장 실패 문구는 `SageMallConnectionDlgTest`가 확인한다
- 위험도: 낮음 — 취소된 결과는 창이 버리므로 화면에 나오지 않는다. 틀리면 일부만 찬 측정 파일이 바탕화면에 남는다
- 후속: 몰 소스(T23 PR6 ~ PR8)에서 요청 주소를 바꿔 넣을 수 있게 만들 때 로컬 서버로 이 분기를 시험한다
- 해결: [2026-11-17] `test/connection-check-cancel` — checker · 측정이 API 주소를 생성자 · 인자로 받게 해(앱은 실제 주소) 로컬 서버로 시험한다. 세 몰마다 `checkSavesCredentialsAndProbeFileWhenConnected`(연결 성공 → 측정 전 연동 정보 저장 → 측정 파일 저장) · `checkReportsCancelDuringProbeWithoutProbeFile`(측정 중 취소 → 취소 오류 · 측정 파일 없음 · 연동 정보는 저장됨)

### [2026-11-12] 기존부채 — QSettings가 저장에 실패한 값을 프로그램 안 캐시에 남긴다
- 위치: SageRemy/infra/infra/mall/SageMallSettingsRepository.cpp (`saveCredentials` · `credential` · `hasRequiredCredentials` · `saveLastSuccess` 등 QSettings 쓰기 전반)
- 설명: Qt `QSettings`는 sync에 실패한 값도 같은 프로세스의 캐시에 남겨, 다음 읽기가 디스크에 없는 값을 돌려준다(T23 PR8 토큰 테스트에서 실측). 예를 들어 연결 확인의 연동 정보 저장이 실패해도 같은 실행 동안에는 그 몰이 연동된 것처럼 보이고 키를 읽는다. CAFE24 토큰 소스는 이 동작을 피하도록 고쳤지만(4315044), 설정 저장소 전체는 그대로다
- 위험도: 중
- 후속: 저장 실패 때 캐시를 되돌리는 방법(실패한 키를 되돌려 쓰기, 새 `QSettings`로 디스크 값을 다시 읽어 비교 등)을 찾아 설정 저장소에서 한 번에 막는다
- 해결: [2026-11-17] `fix/settings-save-failure-cache` — 세 저장 함수를 `writeValues`로 모으고 sync가 실패하면 바꾼 키를 이전 값으로 되돌리고 원래 없던 키는 지운다. 테스트 `failedSaveKeepsReadsEqualToFile`(되돌리기가 없으면 실패). 남은 한계는 [2026-11-17] 「설정 저장 실패 되돌리기의 남은 한계」 항목

### [2026-10-08] 패턴불일치 — SageTableView 겹침 설정의 상수 뜻 · 함수 이름 · 갱신 신호
- 위치: SageRemy/ui/ui/widgets/SageTableView.h:30 · SageTableView.cpp:63-81
- 설명: `fix/t21-kpi-table-design-match` 리뷰 3회차(상한)에서 남긴 Minor. ① `rowCount > SAGE_FIRST_INDEX`가 개수를 인덱스 상수와 비교한다 ② `rowAreaHeight`는 헤더 높이까지 더하는데 이름은 행 영역만 말한다 ③ 겹침 행 높이를 `modelReset` · `rowsInserted` · `rowsRemoved`에서만 다시 맞춘다 — 정렬 proxy 표가 이 설정을 켜면 `layoutChanged` 때 마지막이 아닌 행이 33이 될 수 있다
- 위험도: 낮음 — 동작은 지금 맞다. 겹침을 쓰는 표는 reset만 하는 쇼핑몰 표 하나다
- 후속: 다음에 SageTableView를 고칠 때 ①은 개수 0 상수로, ②는 헤더 포함이 드러나는 이름(예: `contentHeightForRows`)으로 바꾸고 호출부 · 테스트 · widgets.md를 함께 고친다. ③은 정렬하는 표가 겹침을 켤 때 `layoutChanged`도 연결한다. T21 PR7(`refactor/t21-remove-workflow`, 2026-11-09)에서 SageTableView를 고쳤지만(지운 결과 표 delegate · `setRowSeparator` 삭제) 삭제만 하는 PR이라 범위 밖으로 두었다 — 그다음 SageTableView 변경 때 한다
- 해결: [2026-11-17] `refactor/table-view-overlap` — ① 행 수를 개수 0 상수 `SAGE_MODEL_CHILD_COUNT_NONE`(coding-rules 정의를 「표가 보일 행 수 0」까지 넓힘)과 비교 ② `rowAreaHeight` → `contentHeightForRows` ③ `layoutChanged`(정렬)에도 마지막 행 높이를 다시 맞춤 — 테스트 `footerLineOverlapFollowsSortedRows`(연결을 빼면 실패 확인)

### [2026-10-09] 구조불일치 — SageSalesPeriodBar::renewRangeToNow가 상태를 바꾸면서 「마지막 날이 바뀌었는지」를 bool로 돌려준다
- 위치: SageRemy/ui/ui/widgets/SageSalesPeriodBar.h:34 · SageSalesPeriodBar.cpp:72, 호출부 SageRemy/ui/ui/panels/SageDashboardPanel.cpp:41-49 (줄 번호 develop 8970ea9 기준)
- 설명: `feature/t21-dashboard-screen` 리뷰 3회차(상한)에서 남긴 Minor. coding-rules api-shape.md *반환 규약*은 상태 변경 함수를 void로, bool을 실패 가능 함수의 성공 여부로 쓴다. 이 함수의 true는 실패가 아니라 「날짜가 바뀜」이라 호출부 `!renewRangeToNow()`가 실패 검사처럼 읽힌다
- 위험도: 낮음 — 동작은 맞고 테스트가 있다(refreshOnNextDayClearsValuesAndRefetches)
- 후속: 다음에 기간 줄을 고칠 때 void로 되돌리고, 패널이 호출 전후 `periodRange().lastDate()`를 비교해 changePeriod/refresh를 고른다. 테스트의 반환값 확인도 lastDate 비교로 바꾼다
- 결정: [2026-11-10] T21 범위 밖으로 남김(사용자 결정 2026-11-10) — T21 PR8에서 고치지 않고 위 후속대로 다음에 기간 줄을 고칠 때 한다. 지금 호출부는 `!renewRangeToNow()`가 아니라 `const bool isDateChanged = m_periodBar->renewRangeToNow();`로 받아 `if (isDateChanged)`로 쓴다 — 반환값이 「실패」가 아니라 「날짜가 바뀜」이라는 점은 같다
- 해결: [2026-11-17] `refactor/period-bar-renew` — `renewRangeToNow`를 void로, 패널이 호출 전후 `periodRange().lastDate()`를 비교해 `changePeriod` · `refresh`를 고른다. 테스트도 반환값 대신 마지막 날로 확인. 이력 문서(`docs/plans/done/T21-sales-dashboard.md` :135 · PR_LOG)의 bool 반환 설명은 고치지 않음

### [2026-11-12] 중복로직 — 「0인 24칸 날」 만들기가 네이버 소스와 매출 저장소에 따로 있다
- 위치: SageRemy/infra/infra/mall/SageNaverMallSalesSource.cpp `fetchDay`, SageRemy/infra/infra/db/SageMallSalesRepository.cpp (빈 날 만들기)
- 설명: 쿠팡 · CAFE24는 T23 PR8에서 `SageHourlySalesRequest.h`의 `emptySalesDays`로 모았지만, 네이버 소스와 매출 저장소는 같은 일을 직접 한다 (`feature/t23-cafe24-orders` 리뷰 2회차 제안)
- 위험도: 낮음
- 후속: 다음에 그 코드를 고칠 때 `emptySalesDays`를 쓰게 한다
- 해결: [2026-11-17] `refactor/empty-sales-days` — 하루짜리 `emptySalesDay`를 두고 네이버 `fetchDay` · `emptySalesDays`가 함께 쓴다. 매출 저장소 `emptyDay`는 방문자를 「제공됨」으로 시작해 NULL이면 끄는 다른 뜻이라 일부러 남김(리뷰 1회차 판단)

### [2026-11-12] 가정 — 스키마 버전이 앱보다 높은 DB를 열어도 막지 않는다
- 위치: SageRemy/infra/infra/db/SageSchemaInitializer.cpp `prepare` (`PRAGMA user_version`, `SAGE_DB_SCHEMA_VERSION` 1)
- 설명: 지금 버전보다 낮으면 1로 올리고, 높으면 그대로 둔다(낮추지 않음). 더 새 앱이 바꾼 스키마를 낮은 버전 앱이 그대로 읽고 쓴다
- 위험도: 낮음 — 지금 버전 2는 없다. 앱을 낮은 버전으로 되돌려 설치한 PC에서만 생긴다
- 후속: 다음 스키마 변경(버전 2) 때 높은 버전 DB를 막을지와 옮기기 단계를 함께 정한다
- 해결: [2026-11-17] `fix/db-reject-newer-schema` — 버전을 먼저 읽고 앱보다 높으면 표 · 버전을 바꾸지 않고 오류로 끝나며 시작 실패 창을 띄운다(사용자 결정 2026-11-17 「시작 멈추고 안내」). 테스트 `prepareRejectsHigherSchemaVersionWithoutChanging`

### [2026-11-12] 구조불일치 — 연결 확인과 CAFE24 토큰 재발급이 겹치면 연결 확인이 저장한 refresh token을 덮어쓸 수 있다
- 위치: SageRemy/infra/infra/mall/SageCafe24AccessTokenSource.cpp (재발급 뒤 저장), SageCafe24ConnectionChecker.cpp `saveCredentials`
- 설명: 대시보드 받기가 옛 refresh token으로 재발급하는 동안 연결 확인이 인증 코드로 새 refresh token을 저장하면, 재발급 결과가 그 값을 덮어쓴다. 두 refresh token이 모두 유효하다는 가정에 기댄다(미확인). 그 사이 쇼핑몰 ID가 바뀌었다면 키와 짝이 맞지 않는 refresh token이 남는다 (`feature/t23-cafe24-token` 리뷰 1회차)
- 위험도: 낮음
- 후속: 저장 직전에 ini의 refresh token이 재발급에 보낸 값과 같은지 다시 보고, 다르면 덮어쓰지 않는다
- 해결: [2026-11-17] `fix/t23-cafe24-token-overwrite` — 저장 직전에 ini의 refresh token이 재발급에 보낸 값과 같을 때만 쓴다. 다르면(연결 확인이 새로 저장함, 쇼핑몰 ID가 바뀐 경우 포함) 쓰지 않는다. 테스트 `accessTokenKeepsRefreshTokenSavedDuringRenewal`(고치기 전 코드에서 실패). 남는 것: ini 읽기와 쓰기 사이의 아주 짧은 구간(설정 저장소에 비교 후 쓰기 잠금이 없음) — 위험도 낮음

### [2026-11-13] 가정 — CAFE24 방문자 응답 형식을 실기에서 확인하지 않았다
- 위치: SageRemy/infra/infra/mall/SageCafe24MallSalesSource.cpp (`addVisitors` · 방문자 페이지 받기)
- 설명: Analytics `visitors/view` 응답을 감싸는 배열 키가 하나뿐이고, 항목마다 `date`(yyyy-MM-dd) · `hour`(0 ~ 23) · `visit_count`가 있으며, `format_type=hour` · `device_type=total`이면 날 · 시마다 한 행이 온다고 가정했다(문서 예시가 보이지 않음). 형식이 다르면 403이 아닌 오류라 결정 1에 따라 CAFE24 매출까지 「연동 오류」로 가려진다
- 위험도: 높음
- 후속: 고객 PC 측정 파일의 방문자 단계(배열 키 · 필드 · hour 범위와 형)로 확인해 T23 확인한 사실에 적고 맞춘다
- 해결: [2026-11-17] 고객 실기 측정(2026-11-16)으로 확인 — 최상위 키 `view` 하나, 항목 `first_visit_count` · `hour`(number 0 ~ 23) · `re_visit_count` · `visit_count`이고 **`date`는 없다**. `fix/t23-cafe24-real-response`에서 방문자를 날마다 한 번 요청하고 날짜는 요청한 날로 정함(페이지 · offset 가드 삭제)

### [2026-11-12] 검증누락 — CAFE24 측정의 방문자 요청 흐름을 테스트하지 않았다
- 위치: SageRemy/infra/infra/mall/SageCafe24ApiProbe.cpp `run` · `probeVisitors`
- 설명: 측정 테스트(`SageCafe24ApiProbeTest`)는 Qt::Network 테스트 링크 예외 밖이라 순수 함수(질의 · 측정 줄)만 테스트했다. 403에서 방문자 단계를 멈추는 처리, 과거 날짜 반복, Analytics 호스트가 CAFE24 제한기(500ms)를 함께 쓰는 점은 실행으로 확인하지 않았다. Analytics API의 429에는 기존 재시도 판단 헤더가 없어 기다리지 않고 실패로 끝난다 — T23 PR9 `feature/t23-cafe24-visitors`부터는 새로고침마다 Analytics를 부르므로 429면 CAFE24 받기 전체가 실패한다(요청 간격 500ms가 Analytics 보충 속도 초당 2회와 같아 가능성은 낮음)
- 위험도: 낮음
- 후속: 고객 PC 측정 파일로 방문자 단계가 끝까지 기록되는지 확인한다
- 해결: [2026-11-17] 고객 실기 측정 파일(2026-11-16 15:47 · 16:34 두 번)에 방문자 단계가 1 · 365 · 1095 · 3650일 전까지 끝까지 기록됨(3650일 전은 400 「date 범위를 초과」로 기록하고 다음 단계로 감). 429는 나오지 않았다(X-RateLimit-Remaining 38 ~ 39)

### [2026-11-12] 검증누락 — 앱 권한에 접속통계가 없을 때 analytics 권한을 요청하면 CAFE24가 어떻게 응답하는지 모른다
- 위치: SageRemy/infra/infra/mall/SageMallDefine.h `SAGE_CAFE24_SCOPES`, SageCafe24ConnectionChecker.cpp `authorizationUrl`
- 설명: T23 PR9부터 인증 요청이 늘 `mall.read_order mall.read_analytics`를 요청한다. 앱 권한관리에 접속통계 읽기가 없거나 켜지 않은 채 인증하면 인증 자체가 실패해 주문 연결 확인까지 막힐 수 있다(문서로 미확인). 현장 가이드는 이 경우 「멈춤 규칙」으로 맞췄다 (`feature/t23-cafe24-analytics-scope` 리뷰 1회차 R1)
- 위험도: 중
- 후속: 방문 전에 개발자 계정의 제작중 앱 권한관리에서 `mall.read_analytics`가 보이는지 확인한다. 막히는 것이 확인되면 주문만 받는 인증 경로를 만들지 정한다
- 해결: [2026-11-17] 고객 앱 권한관리에 「접속통계(Analytics) 읽기」가 있었고(캡처 2026-11-16), 인증 · 토큰 `scopes`에 `mall.read_order, mall.read_analytics`가 확인됨. 권한이 없는 앱의 동작은 여전히 모르지만, 현장 가이드(설명서 3-3)가 권한을 켜게 하므로 열어 둘 이유가 없다

### [2026-11-12] 검증누락 — `main.cpp` 몰 소스 조립을 앱 실행으로 확인하지 않았다
- 위치: SageRemy/main.cpp (몰 매출 저장소 → 네이버 주문 소스 → 저장 소스 → 몰 소스 라우터 → 대시보드 컨트롤러)
- 설명: 라우터 · isLinked · 저장 소스 · 네이버 소스는 단위 테스트가 있지만 조립 자체는 컴파일로만 확인했다. 앱 실행 확인은 이 PC의 실제 `sageremy.ini`를 고쳐야 해서 하지 않았다(사용자 결정 2026-11-12)
- 위험도: 낮음
- 후속: T23 *방문 전 준비* 때 결과물로 세 경우를 본다 — 키 · 데모 없음 → 네 곳 모두 미연동, `demo_state`를 적은 몰 → 데모, 네이버 가짜 키 둘 → 네이버 연동 오류(토큰 실패)
- 경과: [2026-11-12] T23 PR7 · PR8에서 쿠팡(쿠팡 주문 소스 → 저장 소스)과 CAFE24(토큰 소스 → 주문 소스 → 저장 소스)도 같은 라우터에 조립했다 — 이것도 실행으로 확인하지 않았다. 방문 전 준비 때 세 몰 모두 가짜 키 → 각 몰 연동 오류(네이버 토큰 실패 · 쿠팡 401 · CAFE24 재발급 실패)까지 본다
- 해결: [2026-11-17] 고객 맥북 실기(2026-11-16)에서 결과물 앱으로 네이버 · 쿠팡 실제 매출, CAFE24 연동 오류 문구, 마켓컬리 미연동, 예전 ini의 `demo_state`로 데모가 보이는 것까지 확인 — 라우터 · 저장 소스 · 세 몰 소스 조립이 동작한다

### [2026-11-12] 가정 — CAFE24 토큰 응답의 refresh_token · refresh_token_expires_at 이름과 형식을 실기에서 확인하지 않았다
- 위치: SageRemy/infra/infra/mall/SageCafe24ConnectionChecker.cpp `saveCredentials`, SageMallDefine.h `SAGE_CAFE24_KEY_REFRESH_TOKEN*`
- 설명: OAuth 표준 이름과 PR1 측정 키 목록 이름으로 정했다. 응답에 없거나 문자열이 아니면 빈 값으로 덮어쓰고 성공으로 둔다(구현 때 정함). 그래서 형식이 틀리면 저장돼 있던 refresh token이 알림 없이 지워진다
- 위험도: 중
- 후속: 고객 PC 측정 파일로 확인해 T23 확인한 사실에 적고, PR8에서 빈 값을 저장 실패로 볼지 정한다
- 경과: [2026-11-12] T23 PR8 `feature/t23-cafe24-token` — 필드 이름 `refresh_token` · `refresh_token_expires_at`은 공식 문서(developers.cafe24.com 「액세스 토큰 재발급」)로 확인했다. 빈 값 처리는 「저장 실패로 알리고 저장된 값을 덮어쓰지 않음」으로 바뀌었다(8d2c721, 사용자 결정 2026-11-12) — 알림 없이 지워지는 위험은 없어졌다. 위치에 `SageCafe24ConnectionChecker::refreshTokenCredentials` · `SageCafe24AccessTokenSource`를 더한다. 남은 가정: 문서 예시 응답에 `refresh_token_expires_at`이 없고 시각에 시간대가 없어, 실제 응답에 이 값이 오는지와 형식은 실기 전에는 모른다(없으면 그 키만 저장하지 않음). 위험도는 낮음으로 본다
- 해결: [2026-11-17] 고객 실기 측정 파일 — `refresh_token_expires_at` `2026-11-30T15:47:11.000`(14일 뒤, 시간대 없는 밀리초 형식)이 왔고, 재발급 뒤 다음 실행까지 refresh token이 저장 · 사용됨

### [2026-11-12] 가정 — CAFE24 토큰 시각의 시간대 해석과 유효시간 여유 60초
- 위치: SageRemy/infra/infra/mall/SageCafe24AccessTokenSource.cpp (`accessTokenReuseMs` · 시간대 없는 시각 읽기), SageMallDefine.h `SAGE_CAFE24_ACCESS_TOKEN_EXPIRY_MARGIN_SECONDS`
- 설명: 문서는 「ISO_8601(yyyy-mm-ddThh:mm:ss.sssZ)」라고 하지만 예시 `expires_at` · `issued_at`에는 시간대가 없다. 시간대가 없으면 둘 다 UTC로 읽어 차이(유효시간)만 쓴다. PC가 일광 절약 시간을 쓰는 지역이면 경계 시각에서 어긋날 수 있다(한국은 해당 없음, 어긋나도 401 재발급 경로가 처리). 여유 60초는 문서 근거 없이 정했다(네이버와 같은 값)
- 위험도: 낮음
- 후속: 고객 PC PR1 측정 파일의 토큰 응답(`expires_at` · `issued_at` 형식)으로 확인해 T23 확인한 사실에 적는다
- 해결: [2026-11-17] 고객 실기 측정 파일 — `expires_at` `2026-11-16T17:47:11.000`(시간대 없음, 발급 2시간 뒤)으로 가정한 형식과 같다. 두 시각 모두 UTC로 읽어 차이만 쓰는 계산이 맞다. 여유 60초는 근거 없이 정한 값 그대로지만 401 재발급 경로가 있어 위험이 없다

### [2026-11-10] 검증누락 — CI(macOS) 없이 반영한 브랜치
- 위치: `docs/t21-close` · `docs/t20-branch-removed` · `fix/custom-period-ten-year-floor` · `fix/custom-period-floor-month` · `docs/t23-real-sales-data-plan` · `feature/t23-mall-api-probe` · `feature/t23-sales-basis` · `feature/t23-basis-toggle` · `feature/t23-total-cell-title` · `feature/t23-request-pool` · `feature/t23-request-rate-limit` · `feature/t23-sales-store` · `feature/t23-mall-credentials` · `feature/t23-naver-orders` · `feature/t23-mall-source-assembly` · `refactor/t23-mall-source-common` · `feature/t23-limiter-hold` · `feature/t23-coupang-orders` · `feature/t23-cafe24-token` · `feature/t23-cafe24-orders` · `feature/t23-cafe24-analytics-scope` · `feature/t23-cafe24-visitors`
- 설명: push와 CI는 사용자가 빌드 확인을 지시할 때만 한다(사용자 결정 2026-11-10). 지시 없이 로컬 검증(Windows 빌드 · ctest · `check_rules.py`)만으로 develop에 반영한 브랜치를 위치에 덧붙인다. 이전 목록은 해결됨 [2026-10-08] 항목(93c10b8에서 macOS CI로 확인)
- 위험도: 낮음 ~ 중 — 브랜치마다 다르다. macOS 컴파일러 경고 · 픽셀 차이 · clazy 위반이 다음 빌드 확인 때 드러날 수 있다
- 후속: 다음 빌드 확인 지시 때 develop HEAD의 macOS CI가 모두 통과하면 위치를 비우고 그 run 번호를 경과로 적는다
- 해결: [2026-11-13] develop `5a2f8b9`의 macOS CI 43348989036이 모두 통과(debug · release 빌드 · 테스트, 정적 분석 전체, 패키지 실행 확인). 그 전 두 번의 실패(43336391631 — 합계 칸 제목 macOS 말줄임 · 테스트 clang-tidy, 43341181528 — 대시보드 테스트 macOS debug SIGBUS · 테스트 clazy)는 `fix/t23-macos-ci` · `test/t23-macos-ci-2`로 고침

### [2026-11-12] 검증누락 — 테스트의 지역 QRegularExpression이 CI clazy에 걸릴 수 있다
- 위치: tests/infra/mall/SageCoupangMallSalesSourceTest.cpp (`fetchHourlySalesSignsEachRequest`의 지역 `QRegularExpression` 둘), tests/infra/mall/SageCoupangConnectionCheckerTest.cpp:84 (임시 객체)
- 설명: CI 정적 분석은 테스트 .cpp까지 clazy level1을 `-Werror`로 돌린다. 상수 패턴의 지역 비-static `QRegularExpression`을 `match`에 쓰면 `use-static-qregularexpression`에 걸릴 수 있다 — 로컬에서 clazy를 돌릴 수 없어 확인하지 못한 가정이다 (`feature/t23-coupang-orders` 리뷰 2회차 제안)
- 위험도: 낮음
- 후속: 다음 빌드 확인 때 clazy 결과를 보고 걸리면 `static thread_local const`로 바꾼다
- 해결: [2026-11-13] `test/t23-macos-ci-2` — CI 43341181528 clazy가 실제로 3곳을 지적해 `static thread_local const QRegularExpression`으로 바꿈. 다음 CI로 확인

### [2026-11-12] 구조불일치 — 429 멈춤 전에 이미 잡아 둔 차례는 멈춤을 지나 나간다
- 위치: SageRemy/infra/infra/mall/SageMallRequestLimiter.cpp `waitForTurn` · `reserveTurn` · `holdTurnsUntil`
- 설명: 차례는 뮤텍스 안에서 예약하고 잠금 밖에서 기다린다. 429로 몰을 멈추기 전에 다른 스레드가 이미 예약해 기다리던 차례는 미뤄지지 않아, 그 몰을 동시에 부르는 경로마다(지금 네이버는 대시보드 받기 · 연결 확인) 차단 중에 요청이 최대 1건 나갈 수 있다. 그 요청이 다시 429와 대기 시간을 받으면 멈춤을 max로 다시 미루므로 연쇄로 늘지는 않는다 (`feature/t23-mall-source-assembly` 리뷰 3회차 제안)
- 위험도: 낮음 — 차단 중 호출로 차단이 길어지는 CAFE24는 아직 조립 전(PR8)
- 후속: PR7(쿠팡 10분 멈춤) · PR8(CAFE24) 전에 `waitForTurn`이 예약한 차례까지 기다린 뒤 뮤텍스 안에서 그 뒤에 걸린 멈춤이 있는지 다시 보고, 있으면 다시 예약해 기다리게 한다
- 경과: [2026-11-12] T23 PR8 `feature/t23-cafe24-token`(38fa63f) — `reservedTurnEndsHeldWhenHoldOverLimitIsPlacedWhileWaiting`이 시간 여유(남은 멈춤이 15초 기준을 수십 ms로만 넘음)로 흔들려, 두 테스트의 「예약 → 멈춤 → 확인」 순서를 세마포어로 고정하고 15초 넘는 멈춤을 대기 한도만큼 늘렸다(제품 코드 변경 없음)
- 해결: [2026-11-12] `feature/t23-limiter-hold`(d9a903e) — `SageMallRequestLimiter::waitForTurn`이 예약한 차례까지 기다린 뒤 뮤텍스 안에서 그사이 걸린 멈춤을 다시 보고, 남은 멈춤이 15초를 넘으면 Held, 아니면 같은 대기열로 다시 예약해 기다린다(다시 확인 방식은 구현 때 정함). 테스트 `reservedTurnComesAfterHoldPlacedWhileWaiting` · `reservedTurnEndsHeldWhenHoldOverLimitIsPlacedWhileWaiting` (리뷰 2회차 통과)

### [2026-11-12] 검증누락 — 몰 4곳이 같은 DB 파일에 동시에 쓰는 경우를 시험하지 않았다
- 위치: SageRemy/infra/infra/db/SageMallSalesRepository.cpp `saveDays`, SageRemy/infra/infra/db/SageDbConnection.cpp (busy timeout `SAGE_DB_BUSY_TIMEOUT_MS` 5000)
- 설명: 몰 4곳 받기 작업이 각자 연결을 열고 같은 `sageremy.db`에 쓰기 트랜잭션을 동시에 열 수 있다. 연결을 따로 여는 것은 시험했지만, 쓰기가 겹칠 때 busy timeout 안에 끝나는지는 시험하지 않았다. 저장 소스는 앱에 아직 조립되지 않아(T23 PR6) 실행으로도 보지 못했다
- 위험도: 중 — 겹친 쓰기가 5초를 넘기면 그 몰의 저장이 실패해 다음에 다시 받는다(값은 그대로 그려짐)
- 후속: T23 PR6에서 저장 소스를 조립할 때 동시 saveDays 테스트를 넣거나 실행으로 확인한다
- 해결: [2026-11-12] `feature/t23-mall-source-assembly` — `SageMallSalesRepositoryTest::saveDaysFromFourMallsAtOnceSavesEveryDay`(스레드 4개가 시작을 맞춰 몰마다 31일 × 24칸을 같은 DB 파일에 동시에 저장 → 모두 성공, 저장 값 대조)를 넣었고 3번 반복 실행 모두 통과했다. 저장 소스는 같은 브랜치에서 `main.cpp`에 조립됐다

### [2026-11-12] 구조불일치 — 429 대기가 요청 간격 제한기에 반영되지 않는다
- 위치: SageRemy/infra/infra/mall/SageMallHttp.cpp `sendWithRetry`, SageRemy/infra/infra/mall/SageMallRequestLimiter.cpp `reserveTurn`
- 설명: 429를 받으면 그 요청을 보낸 스레드만 기다리고, 제한기의 몰별 다음 차례는 그대로다. 같은 몰을 다른 스레드가 동시에 부르면 CAFE24 차단 중에 요청이 나가 차단이 길어질 수 있다. 지금은 몰 소스가 데모(HTTP 없음)이고 연결 확인 · 측정이 한 스레드에서 차례로 돌아 같은 몰 동시 요청 경로가 없다 (`feature/t23-request-rate-limit` 리뷰 1회차 제안)
- 위험도: 중
- 후속: 실제 몰 소스(T23 PR6 ~ PR8)가 연결 확인과 겹쳐 돌기 시작할 때, 쿠팡 「오류 20건 → 10분 멈춤」(PR7)과 함께 제한기에 몰별 멈춤 시각을 두는 안을 검토
- 해결: [2026-11-12] `feature/t23-mall-source-assembly`(84aa50c · 2134ff2, 사용자 결정 2026-11-12) — 429에 대기 시간이 오면 `SageMallRequestLimiter::holdTurnsUntil`이 그 몰의 다음 차례와 멈춤 끝 시각을 미뤄 같은 몰의 다른 요청도 그때까지 기다린다. 멈춤이 15초(`SAGE_MALL_RETRY_WAIT_MAX_MS`) 넘게 남았으면 기다리지 않고 「요청 제한으로 %1초 뒤에 다시 요청할 수 있습니다.」로 바로 실패한다. 다시 보내는 규칙(15초 이하만 한 번)은 그대로. 미루기 전에 이미 잡아 둔 차례는 새 항목으로 남김 (리뷰 5회차 통과)

### [2026-10-09] 임시구현 — ini 자동 생성 내용이 데모(demo_state=normal)라 실제 API 연동 때 다시 정해야 한다
- 위치: SageRemy/infra/infra/mall/SageMallSettingsRepository.cpp `writeExampleFileIfMissing` · SageRemy/main.cpp (저장소 조립 직후 호출) · sageremy.ini.example
- 설명: 고객 맥 데모 배포를 위해 `sageremy.ini`가 없으면 예시 파일 내용(4곳 모두 `demo_state=normal`)으로 만든다(사용자 결정 2026-10-09). 실제 API를 연결하면 연동 키가 없는데도 데모가 켜져 4곳이 정상으로 보이는 문제가 된다
- 위험도: 중
- 후속: T23 PR5(실제 API 연결 주제)에서 자동 생성 내용(또는 생성 여부)을 다시 정하고, 예시 파일 · 테스트 `missingFileIsCreatedFromExample`를 함께 고친다
- 해결: [2026-11-12] `feature/t23-mall-credentials`(052bbd6) — 처음 만드는 sageremy.ini(예시 파일)에서 `demo_state`를 빼 네 곳 모두 미연동으로 시작한다. 예시 파일은 몰 섹션과 `last_success=`만 두고, 데모는 ini에 `demo_state`를 직접 적은 몰만 켠다(사용자 결정 2026-11-12). 테스트 `missingFileIsCreatedFromExample`을 새 내용에 맞게 고쳤다 (리뷰 2회차 통과)

### [2026-10-08] 임시구현 — 대시보드 몰 요청이 전역 스레드 풀을 임시로 쓰고, 데모 「불러오는 중」 몰은 취소될 때까지 스레드를 잡는다
- 위치: SageRemy/ui/ui/dashboard/SageDashboardController.cpp `requestMall`(`QtConcurrent::run` — `QThreadPool::globalInstance()`), SageRemy/infra/infra/mall/SageDemoMallSalesSource.cpp `fetchMallSales` · `waitForCancel`, tests/ui/dashboard/SageDashboardControllerTest.cpp `initTestCase`, (T22) SageRemy/ui/ui/dialogs/SageMallConnectionDlg.cpp `onCheckButtonClicked` · SageRemy/infra/infra/mall/SageMallHttp.cpp `sendAndWait` · SageRemy/main.cpp `QThreadPool::globalInstance()->waitForDone()`, (T23 PR3) SageRemy/ui/ui/dashboard/SageDashboardController.cpp `saveSalesBasis`(전환 값 저장 — 전역 풀 `QtConcurrent::run` · `QFuture::then(QtFuture::Launch::Async)`)
- 설명: 몰 4곳 요청이 로그인 · 비밀번호 변경의 해시 작업(`SageLoginDlg` · `SagePasswordChangeDlg`)과 같은 전역 풀에서 돈다. 데모 `loading` 상태 몰은 취소될 때까지 작업이 끝나지 않아 스레드 하나를 계속 잡는다. 풀 크기가 1 ~ 2인 환경(코어가 적은 PC · 가상 머신)에서는 다른 몰 요청이나 해시 작업이 그 스레드가 풀릴 때까지 시작하지 못한다. 테스트는 `setMaxThreadCount(8)`로 피했다 (T21 PR5 리뷰 R5). T22 몰 연결 확인도 같은 전역 풀에서 동기 HTTP(`QEventLoop` 대기)로 돌고 취소할 수 없다 — 요청 중 창을 닫아도 작업은 끝까지 돌고, 앱을 끄면 `main.cpp`의 `waitForDone()`이 그 작업을 기다린다. 요청 제한 시간이 15초(`SAGE_MALL_CONNECTION_TIMEOUT_MS`)이고 네이버 · CAFE24는 토큰 · 확인 두 번 요청하므로 종료가 최대 약 30초 늦어질 수 있다 (`feature/t22-mall-connection-check` 리뷰 R12). T23 PR1(2026-11-11)부터는 연결 확인이 성공하면 같은 작업에서 몰 API 측정 요청이 이어진다 — 요청마다 간격과 제한 시간 15초가 붙어 앱 종료 대기가 최대 약 2분까지 늘 수 있다(계산값, 실측 아님). 측정 중 창을 닫고 다시 열어 확인하면 측정이 겹쳐 429가 섞일 수 있다
- 위험도: 중 — 지금은 데모뿐이지만, 실제 API에서 응답이 늦는 몰이 있으면 같은 막힘이 생긴다
- 후속: T23 PR4(실제 API 연결 주제)에서 컨트롤러가 소유한 `QThreadPool`을 두고 `QtConcurrent::run(&m_threadPool, …)`으로 돌린다. 종료 대기(`main.cpp`의 `QThreadPool::globalInstance()->waitForDone()`)도 그 풀로 바꾼다. 연결 확인도 그 풀로 옮기고, 창을 닫거나 앱을 끌 때 진행 중인 요청을 끊을 수 있게(`QNetworkReply::abort` 등) 한다. 전환 값 저장(`saveSalesBasis`)도 같은 풀로 옮긴다 — 저장만 전역 풀에 남으면 종료 때 마지막 전환 값 저장을 기다리지 않는다 (`feature/t23-basis-toggle` 리뷰 R5)
- 해결: [2026-11-11] `feature/t23-request-pool` — `main.cpp` 소유 몰 요청 풀(크기 6 = 몰 4곳 + 연결 확인 1 + 저장 1, 사용자 결정 2026-11-11 — 컨트롤러 소유에서 바꿈)로 몰 받기 · 연결 확인 · 전환 값 저장(`run` · `then`)을 옮기고, 종료 대기도 그 풀의 `waitForDone`으로 바꿨다. HTTP 요청(`SageMallHttp` — `QNetworkReply::abort`)과 측정 간격 대기(`SageMallHttp::waitForInterval`)는 취소 확인 주기 `SAGE_MALL_CANCEL_POLL_MS`(50ms)마다 끊기고, 연결 확인 창은 닫힐 때 진행 중인 확인을 취소한다. 데모 「불러오는 중」 몰은 여전히 취소될 때까지 스레드를 잡지만 전용 풀의 몰 몫 안이다. 로그인 · 비밀번호 창의 해시 작업(쓰는 곳 없는 코드)만 전역 풀에 남는다 (리뷰 2회차 통과)

### [2026-10-08] 검증누락 — GitHub Actions 사용량 소진으로 3-OS CI(macOS · Linux 빌드 · ctest, CI clang-tidy compile db · clazy, 스크린샷) 미실행 — 2026-11-10 범위 축소(macOS · 정적 분석)
- 위치: develop ff44626 · 58f1c31 · 0a06b80, 그리고 T21 PR3 이후 브랜치 — `feature/t21-dashboard-chart` · `test/t21-chart-design-answers` · `feature/t21-period-picker` · `fix/t21-today-range-design` · `fix/t21-empty-range-text` · `feature/t21-dashboard-screen` · `fix/t21-screen-design-answers` · `fix/t21-window-fit-top` · `fix/t21-chart-hover-cache` · `feature/t21-demo-ini-first-run` · `feature/t22-mall-connection-check` · `refactor/t21-remove-workflow` · `refactor/t21-remove-login` · `refactor/t21-unregister-pretendard-bold` · `refactor/t21-period-caption-elided-label` · `refactor/t21-rename-open-folder-text` · `chore/t21-capture-tool-dashboard` · `chore/ci-macos-only` · `fix/clazy-errors` · `docs/t21-dashboard-close` · `fix/t21-chart-legend-compact`
- 설명: GitHub Actions 사용량이 소진되어 위 커밋 · 브랜치를 CI 없이 로컬 검증(Windows MSVC 빌드 · ctest, VS 번들 clang-format · clang-tidy 22.1.3 수동 플래그, `check_rules.py`)만으로 develop에 반영한다 (사용자 결정 2026-10-08). macOS · Linux 빌드와 ctest, CI의 compile_commands.json 기반 clang-tidy · clazy, CI 스크린샷은 돌지 않았다. 이후 CI 없이 반영하는 브랜치는 새 항목을 만들지 않고 이 항목의 위치에 브랜치 이름만 덧붙인다
- 위험도: 중 — Windows 밖 컴파일러 경고(CI에서는 에러) · 플랫폼 차이 · clazy 검사 위반이 develop에 쌓여 있을 수 있다
- 경과: [2026-11-10] develop 9f3a679에서 CI를 다시 돌렸다 — build run 42734849636(Windows 통과, macOS 테스트 2종 실패, Linux 테스트 실패 3건, clazy 38건), screenshots run 42734849534(세 OS 성공). macOS 실패는 `fix/t21-macos-pixel-tests`, clazy는 `fix/clazy-errors`에서 고친다. Linux는 검증 대상에서 빠졌다(사용자 결정 2026-11-10 — CI는 macOS만, Linux는 정적 분석 job에서 컴파일만) — 실패 3건은 [2026-11-10] Linux 테스트 실패 항목으로 옮겼다. 이 항목의 범위는 macOS 빌드 · ctest · 스크린샷과 정적 분석으로 줄었다
- 후속: 위 두 브랜치가 develop에 반영된 뒤 사용자가 빌드 확인을 지시하면 develop HEAD로 macOS CI(build · screenshots)와 static-analysis를 돌리고, 모든 job이 통과하면 해결로 옮긴다. 그 전까지 CI 없이 반영하는 브랜치는 위 *설명*대로 이 항목의 위치에 이름을 덧붙인다
- 해결: [2026-11-10] 사용자 빌드 확인 지시로 develop 93c10b8를 push — build run 42771427917(macOS debug · release 빌드 · ctest 45/45, verify-macos-arm64-release, static-analysis clang-tidy · clazy · 규칙 grep 모두 통과), screenshots run 42771427852(macOS — 대시보드 · 연결 확인 창 · 끌어 이동 · Esc 모두 통과), font-metrics run 42771428354 통과. 위 위치의 커밋 · 브랜치는 모두 이 develop에 들어 있어 macOS로 확인됨. Windows는 각 브랜치 로컬 검증, Linux는 검증 대상 아님(사용자 결정 2026-11-10). 앞으로 CI 없이 반영하는 브랜치는 [2026-11-10] 「CI 없이 반영한 브랜치」 항목에 적는다

### [2026-11-10] 검증누락 — 최소 창에서 차트 카드 범례가 길면 제목과 겹치고 끝이 잘린다
- 위치: SageRemy/ui/ui/widgets/SageSalesTrendCard.cpp · SageSalesChartLegend.cpp (차트 카드 제목 줄의 범례), 캡처 `docs/screenshots/T21/legend_1229x709_today_aov_loading.png` · `legend_1229x709_today_aov_error.png`
- 설명: 1229 × 709에서 차트 카드 폭 622일 때, 4곳 모두 「불러오는 중」이면 범례가 제목 글자 위로 59 ~ 124px 겹치고(범례 폭 578 < sizeHint 594) 「마켓컬리 · 불러오는」에서 잘린다. 「연동 오류」 · 「범위 없음」도 모든 지표에서 겹친다. 1440에서는 겹치지 않고, 계산상 창 폭 1369 이상이면 최악 조합도 겹치지 않는다. 디자인에는 최소 창 · 긴 상태 범례 그림이 없다 (T21 PR3 리뷰 S2, PR8 스크린샷으로 확인)
- 위험도: 중 — 최소 창에서 몰 요청이 늦거나 실패하면 차트 제목을 읽을 수 없다
- 후속: Claude Design에 규격 요청(사용자 결정 2026-11-10) — 답을 받으면 새 브랜치로 고치고 같은 조합을 다시 캡처한다
- 해결: [2026-11-10] `fix/t21-chart-legend-compact` — Claude Design 답(2026-11-10)대로 제목 + 24 + 전체 범례 + 좌우 여백이 제목 줄 폭보다 크면 4개 항목 모두 상태 글자를 뺀 범례로 바꾸고, 빠진 상태는 그 항목의 툴팁(정상 항목은 툴팁 없음 — 사용자 결정 2026-11-10) · 범례 accessible name에 넣었다 (T21 주제 파일 *Claude Design 답 (2026-11-10 범례)*). 확인 = 테스트(`SageSalesTrendCardTest` 범례 7건 — 622 카드 폭 「불러오는 중」 · 「연동 오류」에서 줄인 범례 · 간격 24 이상 · 잘리지 않음, 833 카드 폭에서 전체 범례, 경계, `QEvent::ToolTip` 경로) + 같은 조합 재캡처 완료(c89639d — `docs/screenshots/T21/legend_1229x709_today_aov_loading.png` · `legend_1229x709_today_aov_error.png` · `legend_card_only_hour_aov_loading.png`. 1229 × 709 「불러오는 중」 · 「연동 오류」 모두 범례 폭 346 = sizeHint(줄인 범례), 제목 글자 끝과 범례 사이 108, 오른쪽 여백 17. 측정 로그 `D:\ClaudeWork\SageRemy\logs\t21-pr8\capture-run.log`의 범례 측정 15줄 모두 범례 폭 = sizeHint)

### [2026-11-09] 검증누락 — 화면 캡처 도구를 지금 앱에 맞게 다시 짰지만 돌려 보지 않았다 (2026-11-10 다시 짬)
- 위치: tools/dialog-capture/capture.py, .github/workflows/screenshots.yml
- 설명: T21 PR6 · PR7에서 시작 때 뜨던 처음 관리자 비밀번호 알림 창과 작업 영역 탭이 없어져 도구 단계가 앱과 맞지 않았다. 2026-11-10 `chore/t21-capture-tool-dashboard`에서 지금 앱 순서로 다시 짰다 — 1 대시보드(사이드바 색 띠 `SAGE_COLOR_SIDEBAR`로 메인 창 확인, 데모 응답을 모두 차례로 받을 때의 합 4.5초를 기다린 뒤 화면이 1초 동안 그대로일 때까지), 2 사이드바 「기타」의 쿠팡 연결 확인(위치는 사이드바 레이아웃 상수와 항목 순서로 계산)을 눌러 연결 확인 창, 3 캡션 끌어 이동(`moved`), 4 Esc 닫기(`closedByEscape`). 캡션 면 색 #F2EEE7은 대시보드 표 헤더 · 카드 제목 · 합계 줄 면(`SAGE_COLOR_LIST_HEADER`)과 같고 합계 줄은 색 면 높이도 캡션과 같아(39줄), 창을 열기 전 대시보드 화면에 이미 있던 띠(열 · 위 · 길이)를 빼고 찾는다. 이 도구는 CI에서만 돌고 GitHub Actions 사용량이 없어 세 OS 어디서도 돌려 보지 않았다 — 로컬은 실제 마우스 · 키를 움직이므로 문법 확인(`py_compile`)만 했다. 확인하지 못한 가정: Qt 논리 픽셀 × scale = 화면 픽셀, macOS에서 앞에 있지 않은 창의 첫 클릭이 항목 선택까지 전달됨, 연결 확인 창 캡션이 대시보드의 같은 색 띠와 정확히 같은 줄 · 열에 겹치지 않음, macOS 캡처에서 어두운 사이드바 색(#241F1A)이 ±3 안으로 맞음(T09에서 확인한 것은 밝은 캡션 색뿐). 도구에 다시 적어 둔 앱 값은 아래 [2026-11-10] 중복로직 항목
- 위험도: 낮음 — 앱 코드에는 영향이 없다. 스크린샷 job이 지금 앱에서 어떤 결과를 내는지는 아직 모른다
- 후속: T21 PR8 마감 CI(screenshots.yml)에서 세 OS의 `<prefix>-result.json`과 PNG를 확인한다. 실패하면 그 단계 PNG와 결과 JSON의 좌표로 원인을 본다
- 해결: [2026-11-10] develop 9f3a679의 screenshots run 42734849534가 세 OS 모두 성공했다 — 캡처 도구의 네 단계(대시보드 · 연결 확인 창 · 캡션 끌어 이동 · Esc 닫기)가 모두 통과해, 위 확인하지 못한 가정에 걸려 실패한 단계가 없었다. 이후 screenshots 워크플로는 macOS에서만 돈다(사용자 결정 2026-11-10). 도구에 다시 적어 둔 앱 값은 [2026-11-10] 중복로직 항목이 계속 맡는다

### [2026-09-27] 검증누락 — Windows CI의 Qt 새 설치가 간헐적으로 실패한다
- 위치: .github/workflows/build.yml (Install Qt, aqtinstall 076e165 + py7zr 1.1.3)
- 설명: 캐시가 없을 때 aqtinstall이 py7zr Bad7zFile로 실패한 적이 있다 (실행 36318817652 windows-x64-debug). 같은 조건의 release job은 성공했다. 캐시는 브랜치 범위라 새 브랜치의 첫 실행은 항상 새로 설치한다.
- 위험도: 중 — 코드와 무관한 실패가 머지 전 검증을 막을 수 있다
- 재발: [2026-09-28] screenshots 워크플로 windows job에서 같은 오류 (실행 36329540896, 재실행으로 통과)
- 재발: [2026-09-28] screenshots windows job 세 번째 (실행 36402551588, 재실행으로 통과) — 모두 캐시 없는 새 브랜치 첫 실행
- 재발: [2026-10-02] build windows-x64-debug, 새 브랜치 첫 실행 (실행 36985807635, 오류 `Specified path is bad: lib/cmake/Qt6BuildInternals/...` exit 254, 재실행으로 통과)
- 후속: 두 번 나왔다 — py7zr 버전 고정이나 재시도를 검토한다. aqtinstall 정식 릴리스 전환(기존 DEBT)과 함께 본다
- 해결: [2026-11-10] 대상 삭제 — CI에서 Windows job을 뺐다(`chore/ci-macos-only`, 사용자 결정 2026-11-10 — CI는 macOS만). Windows는 로컬 빌드 · ctest로 확인한다. Windows job을 다시 두면 이 항목을 다시 연다

### [2026-11-09] 패턴불일치 — 쓰는 곳이 없어진 PretendardBold 폰트 파일이 아직 등록되어 있다
- 위치: SageRemy/CMakeLists.txt:27 (`SAGE_FONT_RESOURCES`), SageRemy/ui/ui/style/SageStyleDefine.h:27 (`SAGE_FONT_FILES`), .claude/skills/sageremy-ui/SKILL.md 폰트 표 「표 셀 · 목록」 행의 「(선택 · 강조는 SemiBold · Bold)」와 「등록하는 폰트 파일은 쓰이는 4개다」
- 설명: T21 PR7에서 워크플로 결과 표 delegate와 함께 `SageFontRole::ListBold`를 지워, 제품 코드에서 Pretendard를 `QFont::Bold`로 쓰는 곳이 0곳이 됐다 (`git grep -nE "QFont::Bold|setBold"` — Gmarket 로고 하나뿐). 그런데 `PretendardBold.ttf`는 계속 리소스에 넣고 등록하며, 스킬 문서도 Bold를 쓰는 것처럼 적혀 있다. 쓰는 곳 0곳인 폰트는 등록하지 않는다는 선례(GmarketSansTTFLight · Medium)와 어긋난다 (`refactor/t21-remove-workflow` 3회차 리뷰 R1, 리뷰 회차 상한으로 기록)
- 위험도: 낮음 — 실행 파일 크기와 등록 시간만 조금 늘고 화면은 같다. 다만 등록을 빼면 Bold를 요청하는 곳(테스트 `SageStyleTest.cpp:211`의 `setBold(true)` 등)이 Qt 합성 굵기로 그려질 수 있어 화면 확인이 필요하다
- 후속: T21 PR8 스킬 동기화 때 등록 해제(ttf 파일은 저장소에 남김) · 문서 두 줄 정정을 하고, 빌드 · ctest · 화면 대조로 확인한다
- 해결: [2026-11-10] 등록 해제(T21 PR8, `refactor/t21-unregister-pretendard-bold`) — `SAGE_FONT_RESOURCES` · `SAGE_FONT_FILES`에서 `PretendardBold.ttf`를 뺐고 ttf 파일은 저장소에 남겼다. sageremy-ui SKILL.md 폰트 표 · 등록 파일 문장을 3개로 고쳤다. 확인 방법: `SageFontRegistryTest::catalogRolesResolveToRegisteredFontFiles` — 모든 역할 폰트(Logo 포함)가 의도한 패밀리로 잡히고, 실제 잡힌 파일의 OS/2 `usWeightClass`가 역할 굵기(400 · 600 · 700)와 같다(다른 굵기 파일 · 다른 글꼴로 잡히지 않음 — 엔진 합성 굵기 여부는 이 값으로 알 수 없다). 검증: Windows Debug 경고 0 · ctest 45/45 · SageFontRegistryTest 14/14 · SageMallSalesTablePanelTest 12/12. `SageMallSalesTablePanelTest`의 `isSemiBoldInk` 700 기준(:87-106)은 이제 진짜 Bold 파일이 아니라 「SemiBold 파일 + 엔진 합성 굵기」로 그려진다(추정 — Windows에서는 600 · 700 차이가 남아 통과). 앱이 Pretendard 700을 요청하면 그려질 모양과 같으므로 「헤더 · 합계를 다시 Bold로」 회귀는 계속 잡는다. macOS · Linux는 확인하지 않았다(합성하지 않는 엔진이면 600 = 700이 되어 이 테스트가 실패한다 — CI 다시 돌 때 확인, [2026-10-08] CI 미실행 항목). `SageStyleTest.cpp:211`의 `setBold(true)`는 앱 폰트를 등록하지 않는 테스트의 기본 폰트를 굵게 해 글자색 픽셀을 얻는 것이라 이 등록과 무관하다
- 확인: [2026-11-10] macOS 확인됨 — develop 9f3a679 build run 42734849636에서 예상대로 `isSemiBoldInk`가 실패했고, 진단 run 42739191548에서 600 · 700 기준 잉크가 같았다(헤더 「쇼핑몰」 23159 · 23159, 합계 줄 27703 · 27703 — CoreText는 합성 굵기를 얹지 않음). `fix/t21-macos-pixel-tests`에서 판정을 `<=`로 고쳐 build run 42741684299에서 통과했다. Bold 회귀(헤더 · 합계를 다시 Bold로)는 Windows에서만 잡힌다 — macOS는 Bold 파일이 없어 600 · 700이 같은 그림이라 놓칠 회귀가 없다

### [2026-10-02] 검증누락 — 샘플 업무 전 구간(입력 → 실행 → 결과 → 기록)을 사람이 세 OS에서 실행해 보지 않았다
- 위치: SageRemy/ui/ui/panels/SageWorkspacePanel.cpp, SageWorkflowHistoryPanel.cpp, SageRemy/ui/ui/window/SageMainWindow.cpp
- 설명: T16 완료 기준의 "세 OS에서 샘플 업무 전 구간 동작 (Mac mini 포함, 확인 표)"은 세 OS CI의 오프스크린 테스트(`SageWorkspacePanelTest` — 실행 · 결과 표 · 상태 카드 · 기록 · 상태 문자열)로만 확인했다. CI 스크린샷은 실행 전 화면(입력 · 결과 · 기록 탭)뿐이다 — 파일 선택 창을 CI에서 조작할 수 없어 실제 실행 후 화면은 없다. Mac mini가 아직 없다
- 위험도: 중 — UI 이관의 마지막 확인이다. 실제 실행 후 결과 표 · 기록 표 · 상태 표시줄을 사람이 보지 않았다
- 후속: Mac mini 준비 뒤 세 OS에서 샘플 업무를 한 번씩 실행하고 확인 표(사이드바 → 입력 → 실행 → 결과 → 기록 · 상태 표시줄)를 채운다. 파일 끌어 놓기 · 선택 창 확인(2026-09-29 항목)과 함께 한다
- 해결: [2026-11-09] 대상 삭제(T21 PR7, `refactor/t21-remove-workflow`) — 샘플 업무 · 작업 영역 · 실행 기록 패널을 지웠다. 남은 화면(로그인 · 대시보드 · 몰 연결 확인)의 배포 결과물 확인은 2026-10-02 「배포 결과물로 대시보드 · 몰 연결 확인을 해 보지 않았다」 항목이 맡는다

### [2026-10-02] 가정 — 실행 기록의 파일별 행(`files` 배열) 위치를 `payload.files`로 가정했다
- 위치: SageRemy/core/core/workflow/SageWorkflowHistory.cpp
- 설명: SageSDI는 응답 JSON 문자열에서 `"files"`를 처음 찾는 곳을 썼다. 이 배열을 내는 핸들러가 두 앱 모두 없어 실제 위치를 확인할 수 없었다
- 위험도: 낮음 — 지금 업무에는 영향이 없다. `files`를 내는 업무를 붙이면 기록이 파일별로 나뉘지 않을 수 있다
- 후속: 파일별 결과를 내는 업무를 추가하는 주제에서 응답 형식을 정하고 `SageWorkflowHistoryTest`를 맞춘다
- 해결: [2026-11-09] 대상 삭제(T21 PR7, `refactor/t21-remove-workflow`) — `core/workflow` 전체(`SageWorkflowHistory` 포함)와 `SageWorkflowHistoryTest`를 지웠다

### [2026-09-29] 검증누락 — 실제 OS 파일 끌어 놓기와 파일 · 폴더 선택 창을 사람이 확인하지 않았다
- 위치: SageRemy/ui/ui/window/SageFileDropFilter.cpp, SageRemy/ui/ui/panels/SageWorkflowInputPanel.cpp
- 설명: 드롭은 Qt 드래그 이벤트를 위젯에 보내는 테스트로만 확인했다 (탐색기 · Finder · 파일 관리자에서 실제로 끌어 놓지 않았다). `QFileDialog` 파일 · 폴더 선택 창은 CI에서 띄워 조작할 수 없어 확인하지 않았다 (macOS 시트 여부 포함)
- 위험도: 중 — 입력 경로를 넣는 두 경로라 동작하지 않으면 업무를 시작할 수 없다
- 후속: 세 OS 실제 화면에서 창의 세 곳에 파일을 끌어 놓고, 파일 · 폴더 선택 창을 한 번씩 띄운다 (Mac mini 준비 뒤 macOS)
- 해결: [2026-11-09] 대상 삭제(T21 PR7, `refactor/t21-remove-workflow`) — `SageFileDropFilter` · `SageWorkflowInputPanel`을 지웠다. 앱에 파일 끌어 놓기 · `QFileDialog`가 남지 않았다

### [2026-10-02] 임시구현 — 앱 아이콘이 없다 (고해상도 원본 대기)
- 위치: SageRemy/packaging/ (windows `SageRemy.rc.in` · linux `SageRemy.desktop.in`), SageRemy/CMakeLists.txt (macOS `.icns`)
- 설명: SageSDI 아이콘은 32×32 한 장뿐이라 macOS(최대 1024) · Linux(256)에 부족하다. 사용자가 고해상도 원본을 주기로 했다 (T17 결정). 그전까지 세 OS 모두 기본 아이콘이다
- 위험도: 중 — 배포 전에 반드시 채워야 한다
- 후속: 원본(1024 PNG 또는 SVG)을 받으면 `.ico`(16~256) · `.icns` · Linux PNG를 만들고 rc · `Info.plist` · `.desktop` · 창 아이콘에 연결한다. T18 착수 전에 확인한다
- 해결: [2026-10-02] T18 — 원본 구성을 1024로 다시 그렸다 (`tools/app-icon/make_app_icon.py`, 사용자 선택). 진짜 고해상도 원본을 찾으면 같은 스크립트 자리를 바꾼다

### [2026-09-27] 검증누락 — Linux 실제 화면(X11 · Wayland)에서 폰트 메트릭을 재지 않았다
- 위치: .github/workflows/font-metrics.yml (Linux는 offscreen만)
- 해결: [2026-09-28] T08 — font-metrics에 Linux xcb(Xvfb) 행을 추가했다. xcb 값이 offscreen과 모두 같다 (실행 36329540869). Wayland는 재지 않았다 — 러너에 Wayland 컴포지터가 없다
- 설명: Windows · macOS는 실제 플랫폼을 쟀지만 Linux 러너에는 디스플레이가 없어 offscreen만 쟀다. Windows에서는 offscreen의 영문 · 숫자 폭이 실제보다 최대 12.5% 넓었다.
- 위험도: 낮음 — Linux offscreen 값이 macOS 실제(픽셀 지정)와 99개 모두 같아 큰 차이는 없을 것으로 보이지만 확인하지 않았다
- 후속: T08 화면 확인 때 Linux(WSLg 등) 실제 플랫폼에서 측정 도구를 한 번 돌린다

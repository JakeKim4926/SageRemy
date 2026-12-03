# PR 작업 로그

PR을 생성하거나 머지할 때마다 아래 형식으로 기록한다. 형식은 `git-workflow` 스킬을 따른다.

```markdown
## [yyyy-mm-dd] 브랜치명
- **목적**: 무엇을 위한 작업인지
- **변경 내용**: 주요 작업 요약
- **PR 링크**: (있으면)
- **규칙 점검**: Blocker n · Major n · Minor n (남긴 항목은 DEBT 번호) / 코드 변경 없음
- **결과**: merged / closed / pending
```

---

## [2026-11-24] fix/t23-show-received-values
- **목적**: 고객 맥 v1.1에서 CAFE24 「취소 완료인데 클레임 수량 0」 주문 하나로 CAFE24 받기 전체가 멈춘 문제. 사용자 지시 「니 멋대로 멈추게 하지마 걍 온대로 보여줘 일단은. 걍 어따가 로그로 남기던가」
- **변경 내용**: 네이버 · 쿠팡 · CAFE24 응답의 읽을 수 있는 예상 밖 값은 받은 그대로 쓰고 AppDataLocation/logs/data-check.log에 기록(KST · 몰 · 대상 · 문구 · 값, 1 MB에서 .1로, 키 · 토큰 안 씀), 멈춤은 필드 없음 · 형 깨짐 · HTTP 실패 · 쿠팡 결과 code 실패 · offset 한도만. v1.2 버전 · 릴리스 노트
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 6 (리뷰 1회 — 고객 상황이 급해 Minor는 DEBT [2026-11-24] 3건으로 미룸). 로컬 경고 0 · ctest 67/67 · 반복 12/12 · tidy 0 · format 0 · rule-check 0
- **결과**: merged (develop, 2026-11-24)

## [2026-11-19] fix/t23-macos-ci
- **목적**: develop push 뒤 macOS CI(run 44442339244 · 44442344408)에서 난 실패 두 가지를 고친다 — clazy range-loop-detach 4곳(테스트), SageSalesBasisPopupTest::refundUndeductedNoteSitsBelowRefundNoteInTwoLines(macOS에서 「두 줄 높이 <= 줄 간격 x 2」 실패, 줄마다 폭 검사는 통과)
- **변경 내용**: 테스트만 — 임시 Qt 목록을 const 지역 변수 · std::as_const로, 기준 팝업 안내는 「글자 높이 <= 칸 높이」로 확인하고 실패하면 줄 간격 · 글꼴 높이 · leading을 출력
- **PR 링크**: 없음
- **규칙 점검**: 테스트 코드만 바뀌어 리뷰 생략(사용자 요청으로 dmg 우선). 로컬 빌드 경고 0 · ctest 66/66 · clang-tidy 0 · clang-format 0 · rule-check 0, macOS 결과는 다음 CI 실행으로 확인
- **결과**: merged (develop, 2026-11-19)

## [2026-11-18] fix/t23-today-visitor-comparison
- **목적**: 「오늘」에서 CAFE24 방문자가 1시간 단위라 진행 중인 시간 칸이 덜 차 방문고객수 · 구매전환율 증감이 늘 낮게 나오던 것을 고친다 (기간 점검 결과, 사용자 지시 「둘 다 진행」, Claude Design 13차 규격 27)
- **변경 내용**: core SageSalesPeriodRange::visitorComparisonScope(WholeRange · CompletedHours · NoCompletedHour) · firstHourEndTime(optional), SageSalesSummary가 범위를 늘 받고 CompletedHours면 받은 칸의 진행 중인 마지막 칸을 빼고 값 · 어제 · 비중 · 순위 계산(차트 시리즈는 그대로), 문구 「방문자는 14:00까지 비교 · 1시간 단위」 · 「14:00까지 · 어제 대비」 · 「어제 ~14:00」, 다 지난 시간이 없으면 증감 「—」(연한 회색, SageSalesDeltaDirection::NotCompared) · 「(시작 시+1):00부터 비교」, 23시 시작은 「어제 같은 시간 대비」. 캡처 `docs/screenshots/T23/12a` ~ `12d`
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 2회 — 1회차 통과 Minor 2: 새로고침 중 자르기 · optional / 2회차 통과 Minor 1: 화면 문서 표현 — 메인 세션이 고치고 rule-check 확인). 첫 테스트 실패 2건(옛 기대값 · 테스트 데이터가 월 1칸) 원인 확인 후 수정. 사용자 결정 4건(부터 비교 일반화 · 「—」 회색 · 00시대 문구 유지 · 23시 경계). DEBT 해결 1 · 새 1
- **결과**: merged (develop, 2026-11-18, 로컬 — push 안 함)

## [2026-11-18] fix/t23-period-kst
- **목적**: 기간 점검에서 PC 시간대가 KST가 아니면 「오늘」 · 기간 값이 틀리는 문제(예: PC UTC, KST 12:00에 「오늘」 → 0~3시 칸만)를 고친다 (사용자 지시 2026-11-18 「둘 다 진행」)
- **변경 내용**: core `SAGE_KST_OFFSET_SECONDS` · `kstTimeZone()` · `currentKstDateTime()`(infra 정의 삭제), 기간 줄 · 컨트롤러 · 저장 소스 · 데모 · 연결 확인 3종 · main을 KST로, 날짜 · 시각 표기를 SageSalesFormatter(`dateTimeLabel` · `shortDateTimeLabel` · `kstDateTimeText`) 한 곳으로, ini 시각은 `+09:00`으로 쓰고 오프셋 없는 옛 값은 PC 지역 시각을 거치지 않고 KST로 읽음(일광 절약 시간 틈 대비). 테스트 `SageTestTimeZone.h`(UTC0 · PST8PDT)로 6개 테스트 고정, ctest를 세 시간대에서 66/66
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 2회 — 1회차 통과 Minor 2: 일광 절약 시간 틈 · include / 2회차 통과 지적 없음, 제안 1 문서 반영). 새 DEBT [2026-11-18] 3건(시간대 테스트 macOS 미검증, CAFE24 방문자 비교, 쿠팡 기준 실기 미확인)
- **결과**: merged (develop, 2026-11-18, 로컬 — push 안 함)

## [2026-11-18] feature/t23-connection-check-saved-values
- **목적**: 고객이 새 버전마다 연결 확인에서 키를 다시 넣고 CAFE24 인증 코드를 다시 받아야 하던 것(연결 확인 창이 늘 빈 칸)을 없앤다 (사용자 지시 2026-11-18 「둘 다 진행」, Claude Design 글 답 2회)
- **변경 내용**: core 경계 savedConnection()(SageMallSavedConnectionDto — 비밀 칸은 저장 여부만), 확인 성공 때 Redirect URI · 확인 시각 저장, 안 건드린 비밀 칸은 빈 값 → checker가 ini 값으로 채움(비밀 키 집합으로 값 비움), CAFE24 저장 refresh token 확인(401이면 한 번 재발급), 서버 거절 토큰은 rejected_refresh_token_sha256로 표시하고 다시 요청하지 않음(새 토큰 저장 시 저절로 풀림), 창: 안내 줄 · 가림 8자 · 인증 줄(인증됨 · 날짜 / 만료 / 키 변경 / 거절 뒤 펼침 · 포커스) · 안내 줄 띄어쓰기 줄바꿈 최대 3줄 · 창 폭 480 · 성공하고 저장됐을 때만 다시 그리기, 고객 안내문(앱을 바꾼 뒤 연결 확인 불필요, 미리 채움, Redirect URI 처음 한 번). 캡처 `docs/screenshots/T23/11a` ~ `11f`
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 3회 — 1회차 통과 Minor 5: 칸 · 키 순서 짝 · 성공 뒤 상태 · 문서 · 안내문 · 경쟁 테스트 / 2회차 통과 Minor 3: 저장 실패 뒤 다시 그리기 · 문서 지칭 · 커밋 02bf8be에 비밀 값 비우기 · 해시 저장 · 거절 시 요청 없음 세 목적 / 3회차 통과 Minor 1: 화면 문서 한 줄 — 메인 세션이 고치고 rule-check 확인). 사용자 결정: 키체인 저장 안 함, 디자인 그림 대신 캡처. 새 DEBT [2026-11-18] 2건
- **결과**: merged (develop, 2026-11-18, 로컬 — push 안 함)

## [2026-11-18] fix/t23-server-response-states
- **목적**: 오류 상세 창의 서버 응답 상자가 비었을 때 사실과 다른 문구(「서버가 응답 내용을 보내지 않았습니다.」)가 나오고, 세부가 5줄 이상이면 잘리던 것을 고친다 (Claude Design 10 · 11 · 12차, 사용자 승인 2026-11-18)
- **변경 내용**: 서버 응답 상태 다섯 가지 SageMallServerResponseState { Raw, Missing, TooLong, Combined, NotApplicable } + 받은 바이트 수를 오류 DTO · 상태 DTO에, 오류를 만드는 자리마다 상태를 고르지 않으면 컴파일되지 않게(mallAppError · mallResponseValueError · mallCombinedResponsesError · responseError), 값 오류 응답이 300자 이하면 원문(가린 뒤 길이로 판단), 넘으면 300자 넘음 + 크기, CAFE24 주문 수 대조는 여러 응답 비교, 앱 안 오류는 해당 없음. 상자 문구 · 복사 글 12차대로, 크기 B · KB(쉼표 묶음) · MB 소수 1자리, 오른쪽 상세 제목 줄 고정 + 한 덩어리 스크롤(서버 응답 상자는 내용 높이 · 최소 72), 몰을 바꾸면 맨 위, 상자 테두리 1px(Plain). 캡처 `docs/screenshots/T23/10a` ~ `10d`
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 4회 — 1회차 통과 Minor 2: 테두리 2px · 몰 바꿀 때 배치 테스트 / 2회차 통과 지적 없음 / 디자인 12차 반영 뒤 3회차 통과 Minor 3: 쉼표 · 쿠팡 다음 쪽 반복 분류(사용자 결정) · 문서 용어 / 4회차 통과 지적 없음). DEBT 해결 2건(빈 응답 문구 · 긴 세부 잘림)
- **결과**: merged (develop, 2026-11-18, 로컬 — push 안 함)

## [2026-11-18] feature/t23-error-detail-dialog
- **목적**: 서버 응답 원문 · 진단 세부를 툴팁 대신 「오류 상세」 창에서 보이고, 고객이 캡처 대신 「오류 내용 복사」로 보낼 수 있게 한다 (Claude Design 8차 규격 25 · 26, 9차 세부 줄, 사용자 승인 계획 2026-11-18)
- **변경 내용**: 오류 상세 창(SageMallErrorDetailDlg — 오류 몰 목록 SageMallErrorList(키보드 위 · 아래), 상세 SageMallErrorDetailPanel(원인 두 줄 · 세부 · 요청 · 마지막 성공 · 서버 응답 SageRawTextView 원문 · 줄 18), 복사 글 core SageSalesFormatter::errorReportText, 복사 2초 표시), 실패 시각 m_errorTime · errorStatuses · errorReportTime, 상세 표 「자세히」(설명 줄임 규격 26), 상태 표시줄을 SageStatusBarPanel로 옮기고 「오류 자세히」(SageButton Link 변형), 고정폭 글꼴 역할 Mono, 표 「자세히」 · 「폴더 열기」 #9A6B3F(위젯 Ghost는 그대로). 사용자 결정: 캡션 바 40 · 14, 테두리 · 그림자는 다른 창과 같게, 복사 글에서 마지막 성공 없으면 줄째 뺌, 목록 키보드, D2Coding. 캡처 `docs/screenshots/T23/9a` ~ `9d`
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 3회 — 1회차 통과 Minor 7 / 2회차 통과 Minor 2: 문서 분류 용어 · 커밋 하나에 두 목적(9e61917 — 기준선 보정 수정과 SageRawTextView 분류 문서 정리, 이 기록과 squash 메시지에 나눠 적음) / 3회차 통과 지적 없음). 첫 테스트에서 줄 높이 테스트 실패 → 원인 실측(마지막 줄을 글꼴 높이로 셈 · 기준선 4/5) 후 가운데 맞춤 보정. 새 DEBT [2026-11-18] 3건
- **결과**: merged (develop, 2026-11-18, 로컬 — push 안 함)

## [2026-11-18] fix/t23-error-cause-split
- **목적**: 몰 받기 오류의 긴 원인 · 서버 응답이 상세 표 설명을 가리고 툴팁이 화면 밖으로 나가던 것을, Claude Design 7 · 8 · 9차 규격대로 오류를 나눠 담아 고친다. 다음 브랜치의 오류 상세 창이 쓸 원문을 그대로 전달한다 (사용자 결정 2026-11-18 — 「8차대로 따로 두기」, 긴 원인은 디자인에 묻기 → 9차 세부 줄)
- **변경 내용**: `SageMallFetchErrorDto {종류, 원인, 세부, 요청, 서버 응답}`을 몰 · 저장 소스 경계와 상태 DTO까지. 진단 꼬리표(Key= 39개 · Mall= · File= · Date= · OrderId= · DB 오류)는 원인을 만드는 자리에서 세부로, Body= 7개는 서버 응답으로, 쿠팡 요청 정보는 요청으로. 원인 + 세부 잇기는 core `SageSalesFormatter::joinedErrorText` 한 곳(연결 확인 창 · 앱 시작 실패 창 · 로그 글은 이전과 같음). 서버 응답은 키 · 토큰 · 서명 값을 「****」로 가린 뒤 300자로 자름(끊긴 값 포함). invalid_grant · refresh_token 없음에도 서버 응답. 세부 · 요청 · 서버 응답은 원문 그대로(줄바꿈 유지). 표 원인 칸 짧은 원인 최대 160 · 잘렸을 때만 툴팁(delegate `helpEvent`), 요약 줄도 같음, 상태 표시줄 1곳 「몰 종류 — 원인」 · 2곳 이상 「n곳 오류 (…)」. 캡처 `docs/screenshots/T23/8a` ~ `8c`(실제 창에서 툴팁이 잘린 원인에만 뜨는 것도 확인)
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 4회 — 1회차 통과 Minor 4 / 2회차 반려 Major 1 · Minor 1: 서버 응답 툴팁이 화면 밖 — 실측 후 디자인 8차로 다시 설계 / 3회차 반려 Major 1 · Minor 2: 상태 DTO 원문 한 줄화 · 문서 누락 · invalid_grant 응답 / 4회차(사용자 결정으로 상한 넘김) 반려 Major 1 · Minor 1: 문서 두 줄 — 메인 세션이 고치고 rule-check 확인, 코드 변경 없음). 새 DEBT [2026-11-18] 5건, 해결 1건
- **결과**: merged (develop, 2026-11-18, 로컬 — push 안 함)

## [2026-11-18] fix/t23-mall-response-guards
- **목적**: 쿠팡 · CAFE24 응답 처리 전수 감사(독립 검토 2개)에서 나온 빈틈 — 형식은 맞는데 값이 이상하면 틀린 숫자를 조용히 내던 경로 — 를 막는다 (사용자 지시 2026-11-17 「확실하게 … 빠짐없이」, 결정 「권장대로」 두 번)
- **변경 내용**: 쿠팡 — 로켓그로스 paidAt 정수 · 범위, 음수 금액 · nanos · 결제액 · 소수 수량 · KRW 아닌 통화 · nextToken 형식 · 순환 · 원소 객체 아님 · 본문 code 실패 → 오류, 연결 확인이 200+오류 본문을 성공으로 보지 않음, 오류에 행 · 요청 표기. CAFE24 — 금액 · 할인 음수 · 소수 수량 · 공식 상태 코드 55개 밖 · 입금전(N00 · N02) · 완료인데 클레임 0 · 빈 품주 → 오류, 입금전취소 C47~C49 제외, 결제일 덩어리마다 orders/count 대조, 방문자 실패는 매출 유지 · 방문자 미제공(재발급 저장 실패 · 인증 만료 · refresh_token 없음은 받기 실패), ini 주문 경로 불리언 엄격, 오류에 OrderId · ItemCode · JSON 형. 공통 — 일반 요청 400은 「요청을 서버가 거부했습니다」, 끊긴 본문 · 시간 초과 구분, GET 5xx · 네트워크 1회 재시도, 대시보드 한 줄 자리의 원인 줄바꿈을 「 · 」로. 측정 — 로켓그로스 0 수량 · 0 금액 줄, CAFE24 금액 차이 · 모르는 주문 경로 · 할인 줄 · 토큰 필드 이름 · 주문 수 vs 목록 · 결제 전 품주 줄
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 1 (리뷰 3회 — 1회차 반려 Major 3 · Minor 6: 원인 문구 빈 줄, count 가정, 입금전 처리 / 2회차 통과 Minor 4 / 3회차 통과 Minor 1: 테스트 줄 하나 — 상한에 닿아 메인 세션이 더하고 빌드 · ctest 61 · tidy · format · check_rules 다시 확인). 실제 실패 문구 캡처로 한 줄 표시 확인 — 상세 표 로켓그로스 설명이 잘리는 것은 Claude Design 문의 중. 새 DEBT [2026-11-18] 5건 · 경과 2건
- **결과**: merged (develop, 2026-11-18, 로컬 — push 안 함)

## [2026-11-17] feature/t23-coupang-rocket-growth
- **목적**: 쿠팡 매출에서 로켓그로스 주문이 통째로 빠지던 것을 고친다 — 고객 Wing 판매분석 11.09 ~ 11.15 6,786,530원 vs SageRemy 1,002,510원 (사용자 지시 2026-11-17, 화면은 Claude Design 6차 규격 23 · 24)
- **변경 내용**: 쿠팡 소스에 로켓그로스 주문 API(29일 덩어리 · 종료일 +1 · KST · until · 중복 키 · X-MARKET, 전용 요청 간격 1300ms) — 발주서 실패 = 연동 오류, 로켓그로스만 실패 = 쿠팡 전체 「로켓그로스 오류」. 몰 소스 경계에 오류 종류 `SageMallErrorKind` · `canDeductAllRefunds`, 상태 글자 일곱 곳 · 합계 칸 제목 종류별 개수 · 표 안내 줄 세 모양(QFontMetrics) · 계산 기준 펼친 창과 상세 표 제목의 미차감 안내. 측정: 로켓그로스 필드 이름 · 소스와 같은 모양 요청 3개 · paidAt 날짜별 건수 · 중복 키 · 발주서 겹침, 반품 · 취소 timeFrame 7일 5요청 + 하루 1요청. 매출 기록 파일 스키마 1 → 2: BEGIN IMMEDIATE 안에서 버전 다시 읽기 → 버전 쓰기 → 쿠팡 · CAFE24 저장 매출 삭제(사용자 결정 「자동으로 지움」, 실패 시 롤백 — 테스트로 증명). 스크린샷 `docs/screenshots/T23/7a ~ 7d`
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 3회 — 1회차 반려 Major 1 · Minor 6: 창 중계 slot, 측정 요청 모양 · 제한기, 이름, 설계 문서, 디자인 값 확인 / 2회차 통과 Minor 1: 측정 문구 원천 / 3회차 통과 0). 디자인 값 세 곳(펼친 창 폭 242 · 높이 162 · 두 줄 간격)은 Claude Design 재답으로 구현대로 확정, 같은 재답에 따라 안내 줄 위쪽 맞춤 · 줄바꿈 위치를 「없어」 뒤로 고정. 새 DEBT [2026-11-17] 6건
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-17] test/mall-test-more-helpers
- **목적**: `test/mall-test-shared-helpers`의 「범위 밖 남은 중복 · 사용자 확인 대기」 해소 (사용자 결정 2026-11-17 「이것도 정리」)
- **변경 내용**: `requestLines`(2)는 `SageTestMallServer.h`, `withValue` · `requestedDays`(각 2)는 `SageTestMallSales.h`, 측정 테스트의 `makeReport`(3) · `SAGE_TEST_CANCELED_PROBE_LIMIT_MS`(3)는 새 `SageTestMallProbe.h`(측정 테스트는 `Qt::Network`를 링크하지 않음), `writeIni`(3) · 파일 권한 상수(3 · 2)는 새 `SageTestMallFile.h`(ini와 DB 파일 모두에 씀)로 — 복사본 20개 제거, 값 · 동작 같음. 취소 시점 상수(`SAGE_TEST_CANCEL_AFTER_MS` · `SAGE_TEST_CANCELED_WAIT_LIMIT_MS`)는 HTTP 테스트에서 간격 길이로도 써서 뜻이 달라 남김, 입력 데이터 상수(client secret · 토큰 본문 · 요청 수)는 테스트 데이터라 남김
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 1회 통과). 보고만: `SageMallSettingsRepositoryTest` `readIni`의 `<QIODevice>` include 누락(기존). 남은 비슷한 코드: 테스트 클래스 멤버 `iniPath` ×3, 몰 값만 다른 `hourlyRequest` ×3
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-17] test/mall-test-shared-helpers
- **목적**: `test/mall-test-http-helpers` 리뷰가 찾은 남은 몰 테스트 도우미 중복 정리 (사용자 결정 2026-11-17 「이것도 정리」)
- **변경 내용**: CAFE24 `localApiUrl`(3) · `localAnalyticsApiUrl`(2)과 쓰지 않는 주소 `http://127.0.0.1:1`(7곳, 공용 상수 `SAGE_TEST_UNUSED_HOST`)을 `SageTestMallServer.h`로, `notCanceled`(6) · `kstDateTime`(3) · `testUntil`(3) · `pastUntil`(2)을 새 `tests/infra/mall/SageTestMallSales.h`로 모음 — 복사본 22개 제거, 결과 주소 · 시각 같음. 서버와 무관한 도우미는 `Qt::Network`를 링크하지 않는 라우터 · 저장 소스 테스트도 쓰므로 헤더를 나눔. CMake 긴 줄은 같은 파일의 여러 줄 형식으로
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 1 (리뷰 1회 통과 — R1 CMake `qt_add_executable` 네 줄 120자 초과 → 메인 세션이 줄만 나누고 구성 · 빌드 · ctest 61 · check_rules 다시 확인). 범위 밖 남은 중복(`makeReport` ×3, `writeIni` ×3, `withValue` · `requestedDays` · `requestLines` ×2, 테스트 상수 몇 개)은 사용자 확인 대기
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-17] test/mall-test-http-helpers
- **목적**: `test/connection-check-cancel` 리뷰 S1(기술부채 후보, 기록 전) 「테스트 도우미 `okResponse` · `localHost` 중복」 해소 (사용자 결정 2026-11-17 「둘 다 지금 해결」 · 승인 계획 브랜치 2)
- **변경 내용**: 몰 테스트 7개 파일의 `httpResponse`(4) · `okResponse`(7) · `localHost`(4) 복사본 15개를 `tests/infra/mall/SageTestMallServer.h`의 inline 함수로 모음 — 응답 바이트 같음(연결 확인 테스트 3곳의 직접 조립 포함)
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 1회 통과). 범위 밖 남은 중복(CAFE24 `localApiUrl` 3 · `localAnalyticsApiUrl` 2, `notCanceled` 6 · `kstDateTime` 3 · `testUntil` 3 등)은 사용자 확인 대기
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-17] fix/table-view-model-connections
- **목적**: `refactor/table-view-overlap` 리뷰 제안(기술부채 후보, 기록 전) 「`SageTableView::setModel`이 예전 모델과의 연결을 끊지 않는다」 해소 (사용자 결정 2026-11-17 「둘 다 지금 해결」 · 승인 계획 브랜치 1)
- **변경 내용**: `setModel`이 이은 연결 7개를 `QList<QMetaObject::Connection>`에 두고 다음 `setModel`(nullptr 포함) 때 그 연결만 끊는다 — QTableView가 이은 연결은 그대로. 테스트 `replacedModelNoLongerClearsHoveredRow` · `clearedModelNoLongerClearsHoveredRow`(고치기 전 실패 확인). sageremy-ui widgets.md 한 문장
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 1 (리뷰 1회 통과 — R1 브랜치 접두사 `refactor/`와 커밋 타입 `fix` 불일치 → 로컬 브랜치 이름을 `fix/`로 바꿈). 같은 파일의 남은 `-1` 리터럴(`viewportEvent` · `applyColumnWidths`)은 기존 위반이라 보고만 함
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-17] feature/t23-cafe24-order-place-setting
- **목적**: CAFE24 매출에 넣을 마켓플러스 주문 경로를 사용자가 고른다 — 네이버 · 쿠팡과 두 번 세지 않으면서 다른 마켓 주문은 빠뜨리지 않게 (사용자 요청 2026-11-17, 승인 계획 13번, 디자인은 Claude Design 답 2026-11-17)
- **변경 내용**: core `SageCafe24OrderPlaces` · `SageCafe24OrderPlaceSettingDto` · 경계 `ISageMallSalesStore`, 설정 저장소 `[cafe24_order_places]`(기본 끔 · 끔 · 켬), CAFE24 매출 소스가 받을 때마다 설정대로 거름(모르는 경로는 자사몰), 매출 저장소 `deleteStoredSales`. 컨트롤러 `orderPlaceSetting` · `changeOrderPlaces` — 바뀌면 CAFE24 받기(이미 취소된 것 포함)가 모두 끝난 뒤 지우기 → 저장 → 다시 받기(`QtFuture::whenAll` + `then`, 사용자 결정 「기다렸다 진행」). 연결 확인 창에 구분선 · 「주문 경로」 라벨 · 새 패널 `SageOrderPlacePanel`, 창 크기 내용 고정. `SageSurface` `DialogBody` 변형, `SAGE_NO_MINIMUM_SIZE`. 테스트: 설정 · 거르기(설정 조합 20행) · 설정 파일 읽기 · 삭제 · 컨트롤러 경합(취소된 받기 뒤 지우기, 종료, 변경 중 새로고침 · 기간 변경, 실패 경로) · 창 · 패널, 연결 확인 창의 기존 DEBT 테스트. 스크린샷 `docs/screenshots/T23/6a ~ 6c`
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 1 (리뷰 3회 — 1회차 반려 Major 2 · Minor 5: 창 자기 move 삭제, 패널 분리, 상태 문구, 경합 · 설정 읽기 테스트, 근거 표기, 구분선 방식 / 2회차 통과 Minor 1: 최소 크기 상수 / 3회차 통과 Minor 1: 값을 돌려주는 함수 이름 — 상한에 닿아 메인 세션이 이름만 바꾸고 빌드 · ctest 61 · clang-tidy · clang-format · check_rules 다시 확인). 새 DEBT [2026-11-17] 안내 줄 판단 가정
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-17] docs/design-values-hand-managed
- **목적**: DEBT [2026-09-28] 「design-values.md 생성 스크립트와 입력 분류표가 저장소 밖에 있다」 해소 (사용자 승인 계획 2026-11-17 ④ — 처음 결정 「tools/로 옮김」은 확인 결과를 보고 「직접 관리로 확정」으로 바뀜)
- **변경 내용**: sageremy-ui `design-values.md` 머리말에 관리 방식(T07 처음만 생성, 이후 직접 · 스크립트는 저장소에 두지 않음 · 표와 `SageDesignDefine.h`를 함께 고침). 확인: 저장소 밖 스크립트를 임시 출력으로 돌리면 216행, 지금 표 345행, 상수 131개 다름
- **PR 링크**: 없음
- **규칙 점검**: 문서만 변경
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-17] docs/calendar-floor-screenshot
- **목적**: DEBT [2026-11-10] 「직접 지정 달력 10년 하한의 화면 기록 없음」 해소 (사용자 승인 계획 2026-11-17 ④, 저장 폴더 `docs/screenshots/T21/` 사용자 결정)
- **변경 내용**: 스크린샷 2장 — `3g_1440x560_custom_floor_navigated.png` · `3h_1440x560_custom_floor_reopened.png`. Windows 로컬 offscreen에서 기간 줄 위젯과 팝업을 그린 합성 그림(저장소 밖 캡처 프로그램 `scratch/floor-capture`, T21 캡처 프로그램과 같은 방식)
- **PR 링크**: 없음
- **규칙 점검**: 코드 변경 없음 (그림을 메인 세션이 직접 보고 의도대로인지 확인 — 하한 2016-01, 이전 달 꺾쇠 막힘, 다시 열 때 왼쪽 달 = 하한의 달)
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-17] test/connection-check-cancel
- **목적**: DEBT [2026-11-11] 「연결 확인이 측정 중 취소되면 측정 파일을 저장하지 않는 분기에 단위 테스트가 없다」 해소 (사용자 승인 계획 2026-11-17 ③)
- **변경 내용**: 세 checker와 측정이 API 주소를 생성자 · 인자로 받음(네이버 · 쿠팡 `host`, CAFE24 `buildApiUrl` · `buildAnalyticsApiUrl`), `main.cpp`는 실제 값. 쿠팡 `signedRequest(host, …)`로 쿠팡 매출 소스의 `setUrl` 덮어쓰기 제거. 몰마다 연결 성공 · 측정 중 취소 테스트, 세 checker 테스트에 `Qt::Network` 테스트 링크 예외(cmake-targets.md) · `QTEST_GUILESS_MAIN`. threads-and-db.md 주소 설명
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 1 (리뷰 1회차 통과 — R1 `apiHost` → `host` 이름 통일 반영 뒤 빌드 · 테스트 · tidy 다시 돌림. 제안 S1 테스트 도우미 `okResponse` · `localHost` 중복은 새 DEBT 후보로 사용자 확인 대기, S3 구현 중 한 번 난 네이버 소스 테스트 즉시 종료는 메인 세션 재실행 두 번에서 재현되지 않음). 구현은 구현 에이전트, 검증은 메인 세션이 다시 돌림
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-17] fix/settings-save-failure-cache
- **목적**: DEBT [2026-11-12] 「QSettings가 저장에 실패한 값을 프로그램 안 캐시에 남긴다」 해소 (사용자 승인 계획 2026-11-17 ③)
- **변경 내용**: `SageMallSettingsRepository`의 `saveCredentials` · `saveSalesBasis` · `saveLastSuccess`를 `writeValues`로 모으고, sync 실패 때 이전 값으로 되돌리고 없던 키는 지움. 테스트 `failedSaveKeepsReadsEqualToFile`(쓸 수 없는 동안 읽기 · 파일 내용). coding-design · T23의 캐시 설명 갱신
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 2 (리뷰 1회차 통과 — R1 `<QFileDevice>` · 읽기 전용 상수, R2 남은 한계 기록 · 문서 반영, 제안: 권한을 되돌리기 전에 읽고 파일 내용 확인 반영). 남은 한계는 DEBT [2026-11-17] 새 항목
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-17] refactor/table-view-overlap
- **목적**: DEBT [2026-10-08] 「SageTableView 겹침 설정의 상수 뜻 · 함수 이름 · 갱신 신호」 해소 (사용자 승인 계획 2026-11-17 ②)
- **변경 내용**: 행 수를 개수 0 상수와 비교, `rowAreaHeight` → `contentHeightForRows`(호출부 · 테스트 · sageremy-ui widgets.md), `layoutChanged`에도 `onModelRowsChanged`. 테스트 `footerLineOverlapFollowsSortedRows`
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 1 (리뷰 1회차 통과 — R1 상수 정의를 coding-rules에서 넓힘. 제안 S1 `setModel`이 이전 모델 연결을 끊지 않는 기존 동작은 새 DEBT 후보로 사용자 확인 대기, S2 hover 해제 불필요 확인)
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-17] refactor/period-bar-renew
- **목적**: DEBT [2026-10-09] 「renewRangeToNow가 상태를 바꾸면서 마지막 날이 바뀌었는지를 bool로 돌려준다」 해소 (사용자 승인 계획 2026-11-17 ②)
- **변경 내용**: `SageSalesPeriodBar::renewRangeToNow` void, `SageDashboardPanel::onRefreshButtonClicked`가 호출 전후 마지막 날을 비교. 테스트는 마지막 날로 확인
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 1 (리뷰 1회차 통과 — R1 마지막 날 확인 2곳 반영 뒤 포맷 · 테스트 · clang-tidy 다시 돌림)
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-17] fix/naver-reuse-duration-name
- **목적**: `fix/naver-token-expiry-overflow`에서 리뷰 제안(S2)으로 붙인 `constexpr`이 clang-tidy 이름 규칙(`ConstexprVariableCase: UPPER_CASE` · 접두사 `SAGE_`)에 걸림 — 제안 반영 뒤 clang-tidy를 다시 돌리지 않아 놓쳤고, 다음 브랜치 점검에서 발견
- **변경 내용**: `SageNaverMallSalesSource::accessTokenReuseMs`의 `largestReuseDuration`을 리뷰 전처럼 `const`로 되돌림(동작 같음)
- **PR 링크**: 없음
- **규칙 점검**: 리뷰 에이전트 없이 메인 세션 점검 — 리뷰를 거친 이전 상태로 한 줄 되돌림. clang-tidy 오류 0, 네이버 소스 테스트 통과. DEBT_LOG [2026-11-17] 「CI(macOS) 없이 반영한 브랜치」에 덧붙임
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-17] refactor/empty-sales-days
- **목적**: DEBT [2026-11-12] 「「0인 24칸 날」 만들기가 네이버 소스와 매출 저장소에 따로 있다」 정리 (사용자 승인 계획 2026-11-17 ②)
- **변경 내용**: `SageHourlySalesRequest.h`에 하루짜리 `emptySalesDay`, `emptySalesDays`와 네이버 `fetchDay`가 함께 씀(동작 변화 없음). 매출 저장소 `emptyDay`는 방문자 시작값의 뜻이 달라 남김. coding-design 폴더 구조도
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 1 (리뷰 1회차 통과 — R1 스킬 문서 반영). 오늘 반영한 브랜치를 DEBT_LOG [2026-11-17] 「CI(macOS) 없이 반영한 브랜치」에 적음
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-17] fix/db-reject-newer-schema
- **목적**: DEBT [2026-11-12] 「스키마 버전이 앱보다 높은 DB를 열어도 막지 않는다」 해소 (사용자 결정 2026-11-17 결정 1 「시작 멈추고 안내」)
- **변경 내용**: `SageSchemaInitializer::prepare`가 버전을 먼저 읽고 앱 스키마 버전보다 높으면 표 · 버전을 바꾸지 않고 `SAGE_DB_ERROR_NEWER_SCHEMA` 오류 — `main.cpp`의 기존 시작 실패 창으로 안내 후 종료. 테스트 `prepareRejectsHigherSchemaVersionWithoutChanging`(문구 · 버전 그대로 · 표 없음)
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 1 (리뷰 1회차 통과 — R1 문구 「다시 실행하세요」 · SchemaVersion 이름, 제안 S1 표 없음 확인 반영, S2 경로 구분자는 DB 오류 전체를 함께 맞출 일이라 남김)
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-17] fix/naver-token-expiry-overflow
- **목적**: DEBT [2026-11-12] 네이버 토큰 기억 항목의 「`expires_in`이 아주 크면 계산이 넘친다」 해소 (사용자 승인 계획 2026-11-17 ②)
- **변경 내용**: `SageNaverMallSalesSource::accessTokenReuseMs`가 여유 이하 값은 빼기 전에 거르고, 밀리초로 바꾸면 qint64를 넘는 값은 기억하지 않음(`constexpr` 상한 = `milliseconds::max()`를 초로). 테스트: JSON 정수 최대 · 밀리초 한계 초과 · 가장 작은 음수, 아주 큰 유효시간에서도 다음 호출이 토큰을 다시 씀
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 1회차 통과 — 제안 S2 `constexpr` 반영, S1 상한 경계 행은 2^53을 넘어 JSON 정밀도를 확인하지 못해 넣지 않음). DEBT 항목은 경과만 적고 열어 둠(기억 규칙 근거)
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-17] fix/t23-cafe24-token-overwrite
- **목적**: DEBT [2026-11-12] 「연결 확인과 CAFE24 토큰 재발급이 겹치면 연결 확인이 저장한 refresh token을 덮어쓸 수 있다」 해소 (사용자 승인 계획 2026-11-17 ②)
- **변경 내용**: `SageCafe24AccessTokenSource::requestAccessToken`이 재발급 응답을 저장하기 직전에 ini의 refresh token이 보낸 값과 같을 때만 쓴다(`storedRefreshToken`으로 읽기를 모음, `isSaveFailed`). 테스트 `accessTokenKeepsRefreshTokenSavedDuringRenewal`(재발급 중 저장 · 다음 호출의 재사용)
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 2 (리뷰 1회차 통과 — R1 설계 문서 · T23 동기화, R2 남은 짧은 경쟁 구간 기록은 이 docs 커밋. 제안 S1 테스트 보강 · S2 이름 · S3 읽기 모음 · S4 테스트 위치 · 도우미 반영)
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-17] fix/t23-cafe24-real-response
- **목적**: 고객 실기(2026-11-16)에서 CAFE24가 연동 오류 — 「품주 금액을 읽을 수 없습니다. Key=payment_amount」(최근 7일) → 수정 뒤 「품주의 수량을 읽을 수 없습니다. Key=claim_quantity」(최근 30일). 실제 응답 · 공식 문서 · 공개 응답 예 · 운영 중인 집계로 근거를 모아 규칙을 맞춤 (사용자 결정 2026-11-16 B1, 2026-11-17 ① ② ③ · R1 · R4)
- **변경 내용**: 품주 결제금액이 null · 빈 글자 · 없음이면 `(판매가 + 옵션가) × 수량 − 할인 3칸`(빈 옵션 · 할인 0, 판매가 필수, 0보다 작으면 오류). 클레임 수량이 비면 완료 상태는 수량 전체 · 그 밖 0. 교환 원래 줄(E…) 제외. 주문경로 `order_place_id`가 `shopn` · `coupang`인 주문만 제외(`market_id`로 거르지 않음). 방문자는 날마다 한 번 요청하고 날짜는 요청한 날(페이지 · offset 가드 삭제). 상수 `SAGE_CAFE24_VISITORS_LIMIT`. 테스트(실제 응답 모양 · 경로 8가지 · 교환 · 빈 클레임 5가지 · "0.00" 취소 줄 · 음수 계산 · 둘째 날 취소), coding-design · T23 · DEBT_LOG
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 2회차 — 1회차 통과 Minor 7 · 제안 2: R1 · R4 사용자 결정, R2 · R3 · R5 · R7 · S1 반영, R6 문서는 이 docs 커밋, 2회차 통과 Minor 1(문서)은 이 docs 커밋 · 제안 S1 상수 이름 반영). 남긴 항목은 DEBT_LOG [2026-11-17] 다섯 건
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-17] fix/t23-coupang-check-date
- **목적**: 고객 실기(2026-11-16)에서 쿠팡 연결 확인이 `{"code":400,"message":"startTime/endTime not valid, please follow format(ISO standard): yyyy-MM-dd+0X:00."}`로 실패 — 키 · 서명 · IP는 통과했고 날짜 형식만 거부됨 (사용자 승인 2026-11-16)
- **변경 내용**: `SageCoupangConnectionChecker::ordersQuery`가 매출 소스 · 측정과 같은 KST 자정 + `SAGE_COUPANG_CREATED_AT_DATE_FORMAT`(`yyyy-MM-dd+09:00`)으로 보냄. 테스트 기대값 수정
- **PR 링크**: 없음
- **규칙 점검**: 리뷰 에이전트 없이 메인 세션 점검(바뀐 테스트 1개 · `check_rules.py`, 사용자 지시 「테스트도 과하게 하지 말고」 2026-11-16). 이후 CAFE24 브랜치 검증(전체 ctest 60개)에 함께 포함됨. 고객 맥에서 새 .dmg로 쿠팡 연결 · 30일 매출 정상 확인(2026-11-16)
- **결과**: merged (develop, 2026-11-17, 로컬 — push 안 함)

## [2026-11-16] fix/t23-macos-deployment-target
- **목적**: macOS CI(macos-15 러너)에서 만든 .dmg가 고객 맥(macOS 14 이하)에서 「이 버전의 macOS에서는 응용 프로그램을 사용할 수 없습니다」 — 실행 파일 LC_BUILD_VERSION minos 15.0, Info.plist LSMinimumSystemVersion 빈 값(직접 풀어 확인) (사용자 승인 2026-11-16 「13으로 고치기」)
- **변경 내용**: `CMakePresets.json` macos-arm64에 `CMAKE_OSX_DEPLOYMENT_TARGET` 13.0(Qt 6.11 라이브러리 minos와 같음). `build.yml` 앱 정보 확인에서 Info.plist · 실행 파일 minos가 프리셋 값과 다르면 실패. 결과물 21개 Mach-O 모두 13.0 확인
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 2 (리뷰 1회차 통과 — R1 awk `exit`의 SIGPIPE 반영, R2 CI 확인은 작업 브랜치 CI 실행 43807896681로 확인). 결과물 저장 용량(artifact quota)이 차서 .dmg는 작업 브랜치 전용 임시 단계(비공개 초안 릴리스)로 받고 그 단계는 develop에 넣지 않음
- **결과**: merged (develop, 2026-11-16, 로컬 — push 안 함)

## [2026-11-13] test/t23-macos-ci-2
- **목적**: T23 두 번째 macOS CI(실행 43341181528) 실패 수정 — debug 테스트 충돌 · clazy, 테스트 코드만 (사용자 승인 2026-11-13, 리뷰 1회차 뒤 범위 확대 승인)
- **변경 내용**: 취소 뒤 바로 끝나거나 요청만 띄우고 끝나는 테스트가 지역 가짜 소스 · 설정이 사라지기 전에 풀을 기다리게 함 — `SageDashboardControllerTest` 4곳 · `SageDashboardPanelTest` 4곳 · `SageMainWindowTest` 1곳에 `waitForDone(5000)`. clazy: 정규식 3곳 `static thread_local const`, `SageMallProbeReportTest` 임시 목록 `last()` 8곳 `constLast()`. 앱은 `main.cpp`가 이벤트 루프 뒤 `cancelRequests()` · `waitForDone()`을 불러 바꿀 것 없음
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 2회차 — 1회차 반려 Major 2(같은 원인의 메인 창 · 패널 테스트) · Minor 2(`static thread_local`, 브랜치 · 커밋 타입 test), 모두 반영. DEBT [2026-11-12] 지역 QRegularExpression 항목 해결)
- **결과**: merged (develop, 2026-11-13)

## [2026-11-13] fix/t23-macos-ci
- **목적**: T23 push 뒤 첫 macOS CI(실행 43336391631) 실패 수정 — 테스트 1개 · clang-tidy 9건 (사용자 승인 2026-11-13)
- **변경 내용**: `SageSalesKpiStrip::fittedLabel`이 정수 폭으로 들어가는 후보를 찾으면 그대로 돌려주고, 어느 후보도 안 들어갈 때만 마지막 후보를 말줄임(맥에서 소수 폭 `elidedText`가 다시 자르던 문제). 테스트 3개 파일 `qint64(x)` → `static_cast<qint64>(x)`, `SageStoredMallSalesSourceTest::cleanup` const
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 3 (리뷰 1회차 통과 — R1 커밋 분리 · R2 늦게 바뀐 네이버 테스트 재빌드 · 재검증 반영, R3 clazy 등 CI에서 못 돈 정적 분석은 이번 push의 CI로 확인)
- **결과**: merged (develop, 2026-11-13)

## [2026-11-13] ci/t23-verify-tls
- **목적**: T23 방문 전 준비 — macOS 패키지(.dmg)에 HTTPS용 TLS 플러그인이 들어가는지 CI에서 확인 (DEBT_LOG [2026-11-06] TLS 항목, 사용자 지시 2026-11-13 「확인을 넣고 push」)
- **변경 내용**: `build.yml` verify-package의 macOS 분기에서 `SageRemy.app/Contents/PlugIns/tls`의 `.dylib`를 출력하고 하나도 없으면 실패. 실제 HTTPS 요청은 하지 않는다(키 없이 앱만 띄움)
- **PR 링크**: 없음
- **규칙 점검**: CI 설정만 변경, 리뷰 에이전트 없이 메인 세션 점검(YAML 파싱 확인). 결과는 push 뒤 macOS CI로 확인
- **결과**: merged (develop, 2026-11-13)

## [2026-11-13] feature/t23-cafe24-visitors
- **목적**: T23 PR9 두 번째 브랜치 — CAFE24 방문고객수 · 구매전환율을 대시보드에 보임 (사용자 결정 2026-11-12: 403이면 매출만 · 방문자 미제공, 하루 = 시간별 합, 방문자를 줄 수 있는 몰은 NULL 저장 날도 다시 받음, 「오늘」 현재 시 방문자 기울기는 지금대로)
- **변경 내용**: `SageCafe24MallSalesSource`가 주문 뒤 같은 31일 묶음으로 Analytics `visitors/view?mall_id&shop_no=1&start_date&end_date&format_type=hour&device_type=total&limit=1000&offset`(Bearer, 같은 토큰, 401이면 한 번 재발급)을 받아 시간 칸 `m_visitors`, 응답은 배열 키가 정확히 하나 · `date` yyyy-MM-dd · `hour` 0 ~ 23 · 중복 오류, 403이면 그 실행의 방문자 미제공. Analytics 주소 함수 `analyticsApiUrl`(측정도 사용), 요청 경로 일반화(`sendRequest` · `requestPage`). `ISageMallHourlySalesSource::canProvideVisitors`(CAFE24만 참), 저장 소스가 그 몰이면 고른 기간의 NULL 방문자 날을 다시 받음(`runsOfDates`). 테스트(방문자 응답 · 질의 · 로컬 서버 주문 + 방문자 · 403 · 401 · 취소 · 저장 소스 다시 받기), threads-and-db · 폴더 구조도 · 연결 확인 가이드 · T23
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 2회차 — 1회차 통과 Minor 3(저장된 지난 기간 NULL 날 · 「오늘」 현재 시 기울기 — 사용자 결정, Analytics 주소 중복) + 제안 테스트 보강 반영, 2회차 Minor 1(완료 기준 예외 표기)은 반영 기록에서 고침. 남긴 항목은 DEBT_LOG [2026-11-13] CAFE24 방문자 응답 형식 · 미이용 · 과거 한도 · 「오늘」 현재 시 가정, 측정 방문자 흐름 항목 429 문장 갱신)
- **결과**: merged (develop, 2026-11-13, push 안 함)

## [2026-11-12] feature/t23-cafe24-analytics-scope
- **목적**: T23 PR9 첫 브랜치 — CAFE24 문의 회신을 기록하고, 방문자(Analytics) 권한을 받으며 실기에서 방문자 응답 형식을 잴 수 있게 함 (사용자 결정 2026-11-12: Redirect URI 지금 방식 유지 · 방문 전에 방문자를 붙임)
- **변경 내용**: 문의 회신 원문 · 정리(MALL_API_INQUIRY_DRAFTS.md 2-1). 연결 확인 인증 scope를 `SAGE_CAFE24_SCOPES`(`mall.read_order mall.read_analytics`, 공백 구분 — 공식 OAuth 문서)로. CAFE24 측정에 Analytics `visitors/view`(hour, device_type total, shop_no=1, limit 50) 단계 — 응답 최상위 키 · 배열 키 · 건수 · 필드 이름 · hour 범위와 JSON 형 · `X-RateLimit-*` 헤더 · 과거 날짜, 403이면 방문자 단계만 끝냄. `SAGE_MALL_RATE_LIMIT_HEADERS`에 X-RateLimit-* 추가(429 판단 목록은 그대로). 현장 · 연결 확인 가이드(접속통계 권한 · 애널리틱스 이용 확인 · 없으면 멈춤 규칙 · 오류 화면 캡처 · 다시 인증), T23 PR9 결정 · 작업 목록 · 확인한 사실, 조사 문서 2-3 미확인 갱신, T22 scope 줄
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 1 (리뷰 2회차 — 1회차 반려 Major 2(가이드가 항상 요청하는 analytics scope와 어긋남 · visitors 질의 shop_no 없음) · Minor 2(결정 표기 · 주제 목록), 모두 반영. 2회차 Minor 1은 커밋 하나에 두 목적 — squash로 남지 않아 그대로. 남긴 항목은 DEBT_LOG [2026-11-12] Redirect URI · analytics scope 인증 · 측정 방문자 흐름 미테스트)
- **결과**: merged (develop, 2026-11-12, push 안 함)

## [2026-11-12] feature/t23-cafe24-orders
- **목적**: T23 PR8 두 번째 브랜치 — CAFE24 결제일 기준 주문(조회만)으로 날마다 시간 24칸 매출을 만들어 키가 저장된 CAFE24도 대시보드에 실제 값으로 보임 (사용자 결정 2026-11-12: market_id self만, 완료 상태만 차감, 방문자 미제공)
- **변경 내용**: infra/mall `SageCafe24MallSalesSource`(31일 이하 묶음, `date_type=pay_date` · `embed=items` · limit 1000 · offset 페이지(받은 건수 < limit이면 끝, 15000 넘으면 오류), Bearer · 기억한 토큰 401이면 한 번 다시, `payment_date`(KST)로 그날 · 창 끝 이하만, `order_id` 중복 제거, 품주 한 줄 = 상품주문 · 결제액 = 품주 `payment_amount`, 완료 상태(C40 ~ C43 · R40 ~ R43)만 claim 비율로 차감, 배송비 = shipping_fee − 할인 두 가지, 예상과 다른 응답은 오류). 필수 키 표 CAFE24 · `main.cpp` 조립(토큰 소스 → 주문 소스 → 저장 소스 → 라우터). 빈 날 · 날 순번을 `SageHourlySalesRequest.h` 공용 함수로, 필드 경로 형식 `SAGE_MALL_FIELD_PATH_FORMAT` 하나로. 테스트(응답 합산 · 쿼리 · 묶음 · 로컬 서버 페이지 · 401 · 실패 · 취소 · offset 한도), 연결 확인 가이드(CAFE24 실제 값 · 14일 재인증), 폴더 구조도 · threads-and-db · T23 확인한 사실
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 2회차 — 1회차 통과 Minor 4(threads-and-db 한 줄 손상 · 라우터 테스트 약화 · 날짜 함수 중복 · DEBT) + 제안 S1 반영, 2회차 0. 남긴 항목은 DEBT_LOG [2026-11-12] CAFE24 주문 가정 · 빈 날 만들기 중복, 앱 실행 확인 항목에 경과)
- **결과**: merged (develop, 2026-11-12, push 안 함)

## [2026-11-12] feature/t23-cafe24-token
- **목적**: T23 PR8 첫 브랜치 — CAFE24 access token을 refresh token으로 받아 유효시간 동안 다시 쓰고, 바뀐 refresh token을 즉시 저장 (토큰 요청 2시간 15회 제한 · refresh token 한 번 쓰면 폐기, 사용자 결정 2026-11-12: 저장 실패는 오류, refresh_token 없는 응답은 저장 실패, 만료 문구, 토큰 테스트 링크 예외)
- **변경 내용**: infra/mall `SageCafe24AccessTokenSource`(뮤텍스로 재발급 한 번에 하나 · 잠금 뒤 다시 확인, 유효시간 = expires_at − issued_at − 60초, 새 refresh token · 만료 시각 즉시 저장, 저장 실패 때 메모리에 두고 다음 호출에서 다시 저장, 보낸 재발급은 취소로 끊지 않음, `invalid_grant` → `SAGE_UI_MALL_CONNECT_CAFE24_AUTH_EXPIRED`, `renewAccessToken`). 연결 확인: `refreshTokenCredentials` · `basicAuthorizedRequest`, refresh_token 없으면 저장 실패 · 덮어쓰지 않음. QSettings 캐시 때문에 메모리 refresh token을 버리던 버그 수정. 흔들리던 PR7 `SageMallRequestLimiterTest` 순서를 세마포어로 고정(38fa63f). 테스트(순수 함수 · 로컬 서버 10개), cmake-targets.md 토큰 테스트 예외, threads-and-db *CAFE24 토큰*, T23 확인한 사실
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 2회차 — 1회차 통과 Minor 2(DEBT 기록 — 기존 CAFE24 토큰 응답 항목 갱신, 남긴 위험 4건), 2회차(제한기 테스트 수정) 0. 남긴 항목은 DEBT_LOG [2026-11-12] QSettings 캐시 · 재발급 덮어쓰기 · 응답 잃음 · 토큰 시각 가정)
- **결과**: merged (develop, 2026-11-12, push 안 함)

## [2026-11-12] feature/t23-coupang-orders
- **목적**: T23 PR7 세 번째 브랜치 — 쿠팡 발주서(조회만)로 날마다 시간 24칸 매출을 만들어 키가 저장된 쿠팡도 대시보드에 실제 값으로 보임 (사용자 결정 2026-11-12: 결제액 = orderPrice − discountPrice, 반품완료 건 안 다룸, 로켓그로스 안 함, 테스트 Qt::Network 예외 확대)
- **변경 내용**: infra/mall `SageCoupangMallSalesSource`(31일 이하 묶음 × 상태 6개 × nextToken, 조회 날짜를 하루 앞으로 넓혀 받고 `paidAt`(KST)으로 그날 · 창 끝 이하만, `shipmentBoxId` 중복 제거, 배송비 = shippingPrice + remotePrice, 취소/반품액 = 결제액 × (cancelCount + holdCountForCancel) / shippingCount, 예상과 다른 응답은 오류), 서명은 연결 확인과 같은 `signedRequest`, 필수 키 표 쿠팡 한 줄 · `main.cpp` 조립. 그날 창 끝 `dayWindowEnd`를 `SageHourlySalesRequest.h` 하나로(네이버와 공용). 테스트(응답 합산 · 쿼리 · 묶음 · 로컬 서버로 상태 순서 · 페이지 · 서명 값 · 실패 · 취소), cmake-targets.md 테스트 예외를 「몰 주문 조회 테스트」로, 연결 확인 가이드 · 폴더 구조도 · threads-and-db · T23 확인한 사실
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 2회차 — 1회차 통과 Minor 4(dayWindowEnd 중복 · 오류 원칙 불일치 · 확인한 사실 기록 · DEBT) + 제안 S1(서명 값 비교) 반영. 남긴 항목은 DEBT_LOG [2026-11-12] 반품완료 누락 · 쿠팡 발주서 가정 · 테스트 clazy, [2026-11-11] 측정 형식 가정에 덧붙임)
- **결과**: merged (develop, 2026-11-12, push 안 함)

## [2026-11-12] feature/t23-limiter-hold
- **목적**: T23 PR7 두 번째 브랜치 — 제한기 멈춤 마무리: 잡아 둔 차례가 429 멈춤을 지나 나가지 않게 하고(DEBT 해결), 쿠팡 오류 폭주 때 10분 멈춤 (사용자 승인 계획 2026-11-12)
- **변경 내용**: `SageMallRequestLimiter::waitForTurn`이 차례를 기다린 뒤 멈춤을 다시 확인(15초 넘으면 Held, 아니면 다시 예약). 몰별 오류 멈춤 규칙 `SageMallErrorHoldRule` · `SAGE_MALL_ERROR_HOLD_RULES`(쿠팡만 — 5초 안 21건째 → 10분), `recordError`, 제한기 생성자가 규칙 표를 받음(`main.cpp`). `SageMallHttp`가 보낸 요청이 2xx가 아니거나 네트워크 오류면 기록(취소 · Held 제외), 2xx 판정을 `SageMallHttp::isSuccessStatus`로 모아 측정 보고서도 씀. 테스트(다시 예약 · 15초 넘는 멈춤 · 20/21건 경계 · 창 밖 제외 · 규칙 없는 몰 · HTTP 오류 멈춤 · 오류 정의 경계 3개), 기존 테스트 생성자 수정, threads-and-db.md
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 2회차 — 1회차 통과 Minor 3(오류 정의 경계 테스트 · 2xx 판정 중복 · 멈춘 뒤 기록 문서) + 제안 S1 반영. 남긴 항목은 DEBT_LOG [2026-11-12] 쿠팡 오류 멈춤 가정)
- **결과**: merged (develop, 2026-11-12, push 안 함)

## [2026-11-12] refactor/t23-mall-source-common
- **목적**: T23 PR7 첫 브랜치 — 쿠팡 · CAFE24 소스가 「날마다 24칸 받기」만 구현하도록 몰 소스 공통부를 저장 소스로 모음 (사용자 결정 2026-11-12: 공통부 자리 A)
- **변경 내용**: 「오늘」 처리(어제 · 오늘 받기, 시간 칸 자르기, 어제 끝 = 오늘 끝을 하루 앞으로)와 받을 끝 시각(지금 − 5초, `SAGE_MALL_SALES_END_MARGIN_SECONDS`)을 `SageStoredMallSalesSource`로, `ISageMallHourlySalesSource`는 `fetchHourlySales`만(요청에 `m_until`), 네이버 소스의 `fetchMallSales` · 일 단위 경로 · 중복 `dayBins` 삭제. 저장 소스가 받은 날짜 · 24칸을 검사(`SAGE_MALL_ERROR_RUN_DATES` · `SAGE_MALL_ERROR_DAY_HOUR_BIN_COUNT`), 몰 소스는 끝 시각이 없으면 오류(`SAGE_MALL_ERROR_UNTIL_INVALID`). **토큰 기억(PR6 결정 변경, 사용자 결정 2026-11-12)**: 「오늘」이 두 번 부르면서 늘어난 토큰 요청을 막으려고 네이버 access token을 `expires_in` − 60초 동안 기억, 키가 바뀌거나 401이면 새로 받음. 테스트(저장 소스로 옮긴 「오늘」 테스트 · 날짜 검사 · 토큰 기억 · 읽기 전용 DB로 저장 실패), threads-and-db · ui-composition D · 폴더 구조도
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 4회차 — 1회차 통과 Minor 4(계약 검사 · 주제 파일 · 묶음 가정 · 토큰 2번 → 사용자 결정으로 토큰 기억), 2회차 통과 Minor 4(문서 · 출처 · 범위 · PR6 문장) + 제안 S3(일 단위 검사) 반영, 3회차 반려 Major 1(테스트 Qt::Sql 링크 — 사용자 결정으로 빼고 DB 파일 읽기 전용으로) · Minor 1, 4회차 0 — 3회차부터 상한 넘김. 남긴 항목은 DEBT_LOG [2026-11-12] 토큰 기억 규칙 가정 · 네이버 응답 가정에 묶음 가정 덧붙임)
- **결과**: merged (develop, 2026-11-12, push 안 함)

## [2026-11-12] feature/t23-mall-source-assembly
- **목적**: T23 PR6 두 번째 브랜치 — 키가 저장된 네이버는 실제 값(저장 소스로 감쌈), `demo_state`를 적은 몰은 데모, 나머지는 미연동으로 대시보드에 조립 (사용자 결정 2026-11-12: 데모 우선, 429 멈춤을 이 브랜치에서 처리, 15초 넘는 멈춤은 바로 실패, 앱 실행 확인은 DEBT)
- **변경 내용**: infra/mall `SageMallSalesSourceRouter`, `SageMallSettingsRepository::hasRequiredCredentials` · `isLinked` = demo_state 또는 필수 키(`SAGE_MALL_REQUIRED_CREDENTIAL_KEYS`, 네이버만), `main.cpp` 조립(매출 저장소 → 네이버 주문 소스 → 저장 소스 → 라우터 → 컨트롤러), 데모 응답 지연은 데모 몰만 셈. 429: `SageMallRequestLimiter::holdTurnsUntil` · 몰별 멈춤 끝 시각 · `SageMallTurnResult`, 멈춤이 15초 넘게 남으면 보내지 않고 `SAGE_UI_MALL_CONNECT_RATE_LIMIT_HELD` 실패, 측정 파일도 같은 문구. 테스트(라우터 · isLinked 표 · 몰 4곳 동시 saveDays · 데모 지연 · 제한기 멈춤 · HTTP 멈춤/즉시 실패 · 측정 파일), threads-and-db · ui-composition D · 폴더 구조도, 연결 확인 가이드(네이버 실제 값 · demo_state 우선 안내)
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 5회차 — 1회차 Minor 1 clang-format, 2회차 0, 3회차 Minor 2 문서 · 제안 S2(15초 넘는 멈춤) 사용자 결정으로 고침, 4회차 Minor 2(측정 파일 멈춤 표기 · DEBT 정리), 5회차 0 — 3회차부터 사용자 결정으로 상한 넘김. 첫 테스트 실패 1회(테스트 리터럴 안 실제 줄바꿈 · PR5 isLinked 기대값) 고침. 남긴 항목은 DEBT_LOG [2026-11-12] 이미 잡아 둔 차례 · 앱 실행 확인)
- **결과**: merged (develop, 2026-11-12, push 안 함)

## [2026-11-12] feature/t23-naver-orders
- **목적**: T23 PR6 첫 브랜치 — 네이버 커머스API 조건형 상품주문 조회(결제일 기준)로 날마다 시간 24칸 매출(상품 결제액 · 취소/반품액 · 배송비 · 상품주문 수 · 취소/반품 상품주문 수, 방문자 미제공)을 만드는 주문 소스 (사용자 결정 2026-11-12: 데모 우선 · 어제 비교는 오늘 창 끝과 같은 시각까지 · 취소/반품은 initial > 0 && remain == 0 · 착불 제외 · 토큰은 호출마다 · 테스트 Qt::Network 링크)
- **변경 내용**: infra/mall `SageNaverMallSalesSource`(ISageMallHourlySalesSource — 하루씩 24시간 창, page 1부터 hasNext까지, 오늘 창 끝 지금 − 5초, 「오늘」은 시간 칸으로 자르고 어제는 조회 `to`를 오늘 창 끝을 하루 앞으로 옮긴 시각으로, 배송비는 packageNumber당 한 번). 응답 · 금액 · 결제 시각(오프셋 없음 · 창 밖)이 예상과 다르면 오류로 끝냄. 공용화: 토큰 요청 `SageNaverConnectionChecker::requestAccessToken(host, …)`, 하루 합계 `daySum`(`SageSalesDayDto.h`), 테스트 로컬 서버 도구 `tests/infra/mall/SageTestMallServer.h`. 테스트 `SageNaverMallSalesSourceTest`(순수 함수 · 로컬 서버), cmake-targets.md 예외 · coding-design 문서, T23 결정 기록 · 확인한 사실. 앱 조립은 `feature/t23-mall-source-assembly`
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 3회차 — 1회차 통과 Minor 4 · 제안 3 모두 반영, 2회차 0 — 제안 S1-a · S1-b는 사용자 결정으로 고침, 3회차 0. 남긴 항목은 DEBT_LOG [2026-11-12] 네이버 주문 응답 가정)
- **결과**: merged (develop, 2026-11-12, push 안 함)

## [2026-11-12] feature/t23-mall-credentials
- **목적**: T23 PR5 두 번째 브랜치 — 연결 확인이 되면 몰 키 · CAFE24 refresh token을 sageremy.ini에 저장해 몰 소스(PR6 ~ PR8)가 쓰게 하고, 처음 만드는 ini는 미연동으로 시작 (사용자 결정 2026-11-12: 연결 확인 창에서 저장 · 데모는 수동만 · 저장 실패는 빈 줄로 나눈 문단, DEBT_LOG [2026-10-09] ini 자동 생성 항목 해결)
- **변경 내용**: `SageMallSettingsRepository::credential` · `saveCredentials`(구체 저장소에만 — core 경계 인터페이스에서 뺌, 키 상수 `SAGE_MALL_KEY_*` · `SAGE_CAFE24_KEY_REFRESH_TOKEN*`), 세 checker가 구체 저장소를 받아 연결이 확인되면 측정 전에 저장(측정 중 창을 닫아도 refresh token을 버리지 않음)하고 `SageMallCredentialsSaveDto`로 결과를 돌려줌, 연결 확인 창이 저장 실패 문구 `SAGE_UI_MALL_CONNECT_CREDENTIALS_SAVE_FAILED`를 문단 구분 `SAGE_UI_MESSAGE_PARAGRAPH_BREAK`로 붙임. `sageremy.ini.example`에서 `demo_state`를 뺌. 테스트(저장소 읽기 · 쓰기 · 예시 파일, 연결 성공 문구 3개), T22 결정 · 연결 확인 가이드 · coding-design(threads-and-db · 폴더 구조도)
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 2회차 — 1회차 반려 Major 2 · Minor 3, 모두 반영. R5는 T23 함정 문장으로 반영. 남긴 항목은 DEBT_LOG [2026-11-12] 평문 저장 · CAFE24 토큰 응답 형식)
- **결과**: merged (develop, 2026-11-12, push 안 함)

## [2026-11-12] feature/t23-sales-store
- **목적**: T23 PR5 첫 브랜치 — 몰에서 받은 구간 값을 SQLite에 저장해 이미 받은 날은 다시 요청하지 않고 최근 7일만 다시 받음 (조사 문서 3절 요청량, 사용자 결정 2026-11-12: 최근 7일 · 고른 기간만 · 오늘 저장 안 함 · 끝까지 받은 구간 저장)
- **변경 내용**: infra/db `SageMallSalesRepository`(테이블 `SageMallSalesHour` — PRIMARY KEY 몰 · 날짜 · 시각, 값 6개, 방문자 미제공은 NULL, 0 ~ 23시 CHECK, 24칸 검사, 트랜잭션) · 공용 쿼리 `SageDbQuery`(SageUserRepository도 씀) · 스키마 버전 `PRAGMA user_version` 1(낮을 때만 씀). infra/mall `ISageMallHourlySalesSource`(같은 계층 인터페이스 예외 — cmake-targets.md, 사용자 결정) · `SageHourlySalesRequest` · `SageSalesDayDto`, 저장 소스 `SageStoredMallSalesSource`(빠진 날 · 최근 7일을 연속 구간으로 요청, 오늘 구간은 그대로 넘김). `main.cpp`가 시작 때 DB 준비, verify-package가 sageremy.db 확인(CI 미실행). 테스트(저장소 · 스키마 · SageDbQuery · 저장 소스 — 저장된 기간은 요청 0, 롤백 트리거), coding-design 문서
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 3회차 Minor 1을 상한을 넘겨 고침 — 사용자 결정. 1회차 반려 Major 1 · Minor 5, 2회차 Minor 3, 모두 반영. 남긴 항목은 DEBT_LOG [2026-11-12] 7일 창 · 동시 쓰기 · 스키마 버전)
- **결과**: merged (develop, 2026-11-12, push 안 함)

## [2026-11-12] feature/t23-request-rate-limit
- **목적**: T23 PR4 두 번째 브랜치 — 몰별 요청 간격을 지키고 429(요청 제한)를 정해진 규칙으로 처리 (사용자 결정 2026-11-11: 서버가 알려 준 대기가 15초 이하일 때만 한 번 다시, Time-Remain 포함 · 가장 긴 대기, 다시 보낼 때 다시 서명)
- **변경 내용**: `SageMallRequestLimiter`(infra/mall, `main.cpp` 지역 객체 · checker · 측정에 주입 — 잠금 안에서 차례 예약, 잠금 밖에서 취소를 받으며 대기), 요청 간격 공용 상수 `SAGE_{NAVER,COUPANG,CAFE24}_REQUEST_INTERVAL_MS`. `SageMallHttp` get · postForm이 요청 · 본문을 만드는 함수와 몰 · 제한기 · 취소를 받아 차례 → 보냄 → `retryDecision`(429 판단 순수 함수) → 대기 → 다시 만들어 한 번 더. 측정의 간격 대기 제거, 네이버 토큰 본문 `buildTokenRequestBody`. 테스트(제한기 · 429 판단 표 · 로컬 서버 재시도 · postForm 재시도 · 재시도도 간격을 다시 지킴), threads-and-db.md 요청 간격 · 429
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 3회차 — 1회차 반려 Major 1 · Minor 3, 2회차 Minor 1, 모두 반영. 남긴 항목은 DEBT_LOG [2026-11-12] 429 대기 · 제한기)
- **결과**: merged (develop, 2026-11-12, push 안 함)

## [2026-11-11] feature/t23-request-pool
- **목적**: T23 PR4 첫 브랜치 — 몰 요청을 전역 스레드 풀 대신 전용 풀에서 돌리고, 취소되면 진행 중인 HTTP 요청까지 끊음 (DEBT_LOG [2026-10-08] 전역 스레드 풀 항목 해결, 사용자 결정 2026-11-11: `main.cpp` 소유 · 크기 6)
- **변경 내용**: `main.cpp`가 몰 요청 풀(몰 4곳 + 연결 확인 1 + 저장 1)을 만들어 `SageDashboardController` · `SageMainWindow` → `SageMallConnectionDlg`에 넘기고 종료 때 그 풀을 기다림. 몰 받기 · 연결 확인 · 전환 값 저장(`run` · `then(&pool)`)이 그 풀을 씀. `SageMallHttp` get · postForm이 취소 확인 함수를 받아 `SAGE_MALL_CANCEL_POLL_MS`마다 확인 · `abort`(`m_isCanceled`), `SageMallHttp::waitForInterval`(측정 간격 · 데모 응답 대기 공용). `ISageMallConnectionChecker::check`에 취소, 연결 확인 창 `done`에서 취소 · 결과 버림, 측정은 취소되면 남은 단계를 건너뛰고 파일을 저장하지 않음, 취소 문구 통일. `SageMallHttpTest`에 `Qt::Network` 링크(사용자 승인 2026-11-11, cmake-targets.md 예외). 테스트(HTTP 취소 · 측정 취소 · 풀 사용 · 창 닫기 취소 · checker 취소), threads-and-db.md *몰 요청 풀*
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 2회차 — 1회차 Minor 4 반영: R1 · R2 코드, R3 주제 파일, R4 DEBT_LOG)
- **결과**: merged (develop, 2026-11-11, push 안 함)

## [2026-11-11] feature/t23-total-cell-title
- **목적**: T23 PR3 두 번째 브랜치 — 요약 줄 합계 칸 제목이 칸에 안 들어가면 ① 이름 → ② 상태별 개수 → ③ 개수만 → ④ 괄호 생략 → 말줄임 순으로 줄임 (Claude Design 5차 규격 22, 그림 5d · 5e)
- **변경 내용**: core `SageMallSalesBoard::noDataMallCount` · `SageSalesFormatter::totalLabelForms`(상태 순서 `SAGE_SALES_EXCLUDED_STATE_ORDER` — 미연동 → 미제공 → 불러오는 중 → 연동 오류 → 범위 없음), ui `SageSalesKpiStrip`이 그릴 때 `QFontMetrics`로 들어가는 첫 모양을 고름. 테스트 — 후보 문구 · 상태 순서, 1440 창 → ② · 라벨 폭 202, 최소 창은 「들어가는 첫 후보」 규칙 검사 · 라벨 폭 160(사용자 결정 2026-11-11), 폭을 줄이며 모든 경계 통과 확인. screens.md 규칙 · 디자인과 앱의 칸 폭 계산식, 스크린샷 5d · 5e(visitorsNa)
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 3회차 — 1회차 반려 Major 1 · Minor 1, 2회차 Minor 2, 모두 반영. 3회차 제안 S1은 screens.md 문장으로 반영)
- **결과**: merged (develop, 2026-11-11, push 안 함)

## [2026-11-11] feature/t23-basis-toggle
- **목적**: T23 PR3 첫 브랜치 — 헤더 제목 줄의 총매출 기준 전환 버튼 · 펼친 창으로 「취소 · 반품 차감」 · 「배송비 포함」을 바꾸면 대시보드를 바로 다시 계산하고, 값을 `sageremy.ini`에 기억 (Claude Design 5차 규격 21, 사용자 결정 2026-11-11: 체크박스 16 · 막힌 칸은 해제 상자 그대로)
- **변경 내용**: 지표별 적용 판정 `SageSalesSummary::isRefundDeductibleMetric` · `isShippingFeeIncludableMetric`, 버튼 글 `SageSalesFormatter::salesBasisLabel`, `ISageMallSettingsRepository` 전환 값 읽기 · 쓰기(`[sales_basis]`), `SageCheckBox`(16 상자 변형) · `SageSalesBasisPopup`(폭 300 펼친 창), `SageHeaderPanel`에 `SagePeriodField` 재사용 버튼(방문고객수 숨김), `SageDashboardController`가 전환 값을 들고 다시 계산 · 백그라운드 저장(`QFuture::then`으로 이어 붙임), 헤더 → 컨트롤러 연결. 헤더 테스트를 새 규격(제목 · 분류 · 계산 기준 버튼)으로 고침. 스킬 문서(sageremy-ui · coding-design threads-and-db · ui-composition), 스크린샷 `docs/screenshots/T23/` 5a ~ 5d
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 1 (리뷰 2회차 — 1회차 Minor 6 반영(R5는 DEBT_LOG 전역 스레드 풀 항목), 2회차 R7은 T23 주제 파일 PR3 브랜치 나눔 기록으로 반영)
- **결과**: merged (develop, 2026-11-11, push 안 함)

## [2026-11-11] feature/t23-sales-basis
- **목적**: T23 PR2 — 구간 값을 나눠 담고 지표 계산이 「취소 · 반품 차감」 · 「배송비 포함」 두 전환을 따르게 함 (사용자 결정 2026-11-11: 환불 배송비는 따로 다루지 않음, 데모의 취소/반품 · 배송비는 0)
- **변경 내용**: `SageSalesBinDto`의 매출 · 주문수를 상품 결제액 · 취소/반품 상품액 · 배송비 · 상품주문 수 · 취소/반품 상품주문 수로 나눔. 새 타입 `SageSalesBasis`(처음 값 차감 켬 · 배송비 끔), `SageSalesSummary` · `calculateMetric` · `calculateSeries`가 전환을 받음(총매출 두 전환 · 상품결제단가와 구매전환율 차감만 · 방문고객수 영향 없음, 비교 기간도 같은 기준). 패널은 처음 값을 넘김(화면 전환은 PR3). 데모 소스 · ui 테스트 헤더를 새 필드로 맞춤(디자인 대조 기대값 불변). 테스트 `metricFollowsBasis`(4조합 × 지표 4개) · `seriesFollowsBasis` · `orderMetricsAreZeroWhenAllOrdersAreRefundedAndDeducted` · `demoValuesDoNotDependOnBasis`. coding-design 문서, T23 결정 기록(작업 순서 — 코드 먼저 · 방문은 마지막 한 번, PR2 결정), 조사 문서 0절 안내
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 2회차 — 1회차도 0 · 0 · 0, 제안 S1 · S3 반영, S4는 T23 PR3 줄에 적음)
- **결과**: merged (develop, 2026-11-11, push 안 함)

## [2026-11-11] feature/t23-mall-api-probe
- **목적**: T23 PR1 — 조사 문서 5절의 미확인 값(과거 조회 한도 · 응답 필드 · 페이지 크기 최대값 · 토큰 유효시간 · CAFE24 권한 등)을 고객 PC에서 재기 위해, 연결 확인이 성공하면 같은 토큰으로 몰 API를 재서 파일로 남김 (사용자 결정 2026-11-11 — 자동 측정, 바탕화면 저장, 방문 뒤에도 남김)
- **변경 내용**: infra/mall에 `SageNaverApiProbe` · `SageCoupangApiProbe` · `SageCafe24ApiProbe` · `SageMallProbeReport` 추가, `SageMallHttpReply`에 요청 제한 헤더, `ISageMallConnectionChecker::check`가 측정 파일 결과(`SageMallProbeFileDto`)를 돌려주고 연결 확인 창 알림에 저장 파일 이름 · 저장 실패 사유를 띄움. 쿠팡 서명 요청을 Core 타입(`SageCoupangSignedRequestParts`)으로 나눔, KST 시간대를 `kstTimeZone()` 하나로, T22 연결 확인 쿼리를 측정과 같은 키 상수로 조립(보내는 문자열은 테스트로 고정), 브랜치 C++ 파일 clang-format 적용(refactor). 테스트 tests/infra/mall 추가 · 수정, 가이드 `MALL_CONNECTION_CHECK.md` · `onsite-api-setup.md`, coding-design 폴더 구조도
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 5회차 — 1회차 Minor 4, 2회차 Minor 1, 4회차 Minor 2 반영. 남긴 항목은 DEBT_LOG [2026-11-11] 가정)
- **결과**: merged (develop, 2026-11-11, push 안 함)

## [2026-11-11] docs/t23-real-sales-data-plan
- **목적**: 데모 대시보드를 네이버 · 쿠팡 · CAFE24 실제 주문 데이터로 바꾸는 주제(T23)를 계획에 추가 — 세 몰 API 조사와 사용자 결정(2026-11-10), Claude Design 답(총매출 기준 전환 UI)을 근거로
- **변경 내용**: 조사 문서 `docs/research/MALL_SALES_API_RESEARCH.md`(몰별 API 사실 · 출처, 결정 8개, Claude Design 답 4-1 · 4-2, 실기 확인 목록)와 문의 · 회신 원문 `MALL_API_INQUIRY_DRAFTS.md` 추가. 주제 파일 `T23-real-sales-data.md`(PR1 ~ PR8) 추가, 진행 목록에 T23 행. T22 *범위 밖*과 DEBT_LOG 세 항목(TLS · 전역 스레드 풀 · ini 자동 생성)이 T23 PR을 가리키게 고침
- **PR 링크**: 없음
- **규칙 점검**: 코드 변경 없음
- **결과**: merged (develop, 2026-11-11, push 안 함)

## [2026-11-10] fix/custom-period-floor-month
- **목적**: 「직접 지정」 팝업을 다시 열 때 종료일이 하한의 달(2016년 1월)이면 왼쪽 달이 2015년 12월(전부 막힌 달)로 열리던 것을 막음 — Claude Design 답 B안을 사용자가 승인(2026-11-10)
- **변경 내용**: `SageDateRangeCalendar::showMonth`가 오른쪽 달을 「하한의 달 + 1달」 이상으로 맞춤(왼쪽 = 하한의 달, 이전 달 꺾쇠 막힘). 테스트 `openingInEarliestMonthKeepsItOnLeft`, sageremy-ui screens.md 갱신
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 1 (screens.md 근거 표기 — 반영)
- **결과**: merged (develop, 2026-11-10, push 안 함)

## [2026-11-10] fix/custom-period-ten-year-floor
- **목적**: 「직접 지정」 기간 달력에서 고를 수 있는 날짜를 오늘 기준 10년 전 해의 1월 1일부터 오늘까지로 고정(사용자 결정 2026-11-10). 선택 기간 최대 1년은 그대로
- **변경 내용**: core `SageSalesPeriodRange::customEarliestDate` · `isCustomRangeAllowed` 하한 검사, 상수 `SAGE_CUSTOM_PERIOD_HISTORY_YEARS` · `SAGE_SALES_YEAR_FIRST_MONTH`, 안내 문구 시작 한도에 하한 반영. 달력은 하한 앞 날짜를 막고 이전 달 꺾쇠를 하한의 달에서 멈춤(`SAGE_COLOR_BORDER`, 사용자 결정). 팝업 확인 버튼은 `isCustomRangeAllowed`로 판정. 테스트 6건 추가, sageremy-ui screens.md 갱신
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 3 (확인 버튼 하한 검사 · 꺾쇠 막힘 사용자 확인은 반영, 화면 기록 없음은 DEBT_LOG [2026-11-10])
- **결과**: merged (develop, 2026-11-10, push 안 함)

## [2026-11-10] docs/t20-branch-removed
- **목적**: 쓰지 않는 브랜치 삭제를 기록 — `refactor/t20-declarations`(로컬 · 원격, SageQt 이름 시절 T20 PR3, 마지막 커밋 b0c527d)와 원격 진단 브랜치 `fix/t21-macos-pixel-tests`(내용은 develop 02710f2에 반영됨)를 사용자 결정으로 삭제(2026-11-10)
- **변경 내용**: T20 주제 파일 *시작 전에* 6, 진행 목록 T20 결정 대기에서 브랜치 처리 항목 삭제, DEBT_LOG CI 없이 반영한 브랜치 위치
- **PR 링크**: 없음
- **규칙 점검**: 코드 변경 없음
- **결과**: merged (develop, 2026-11-10, push 안 함)

## [2026-11-10] docs/t21-close
- **목적**: T21(매출 대시보드) 완료 — 사용자 빌드 확인 지시로 develop 93c10b8 macOS CI가 모두 통과한 뒤 주제를 닫음
- **변경 내용**: T21 주제 파일에 *결과* 절(완료 기준 확인 · 범위 밖 · 교훈), PR8 체크, `docs/plans/done/`으로 이동. 진행 목록에서 T21 행 삭제, T20 선행 해제 · 상태 대기 · 결정 대기(위반 목록 다시 세기 · 분할 후보 · 멈춘 PR3 브랜치), T22 결정 대기(창 규격 · 실기 확인). DEBT_LOG [2026-10-08] CI 미실행 항목을 해결됨으로(run 42771427917 · 42771427852 · 42771428354), 앞으로 CI 없이 반영하는 브랜치용 새 열린 항목 「CI(macOS) 없이 반영한 브랜치」, pr-and-release · MIGRATION_PLAN의 가리키는 이름 갱신
- **PR 링크**: 없음
- **규칙 점검**: 코드 변경 없음
- **결과**: merged (develop, 2026-11-10, push 안 함)

## [2026-11-10] fix/t21-chart-legend-compact
- **목적**: 최소 창(1229 × 709)에서 차트 카드 범례가 길면 제목과 겹치고 잘리던 문제를 Claude Design 답(2026-11-10, 사용자 전달)대로 고침 (T21 PR3 리뷰 S2, PR8 스크린샷으로 확인)
- **변경 내용**: 제목 + 24 + 전체 범례(간격 포함) + 좌우 여백(indent 16 + 오른쪽 16)이 카드 contentsRect 폭보다 크면 4개 항목 모두 상태 글자를 뺀 범례(모양 · 이름만, 「갱신 중」 포함)로 바꿈 — `SageTitledCard::titleSpareWidth` · `SageSalesTrendCard::updateLegendMode`(resize · setData · setPeriodRange) · `SageSalesChartLegend` 두 모양. 제목과 범례 사이 최소 24(`SAGE_CHART_LEGEND_TITLE_GAP`). 사용자 결정(2026-11-10): 줄인 모양에서 상태가 빠진 항목에만 툴팁(「스마트스토어 · 불러오는 중」, Qt 기본 QToolTip), 전체 모양은 툴팁 없음, 화면 낭독기 라벨은 범례 하나에 「몰 이름 · 상태」를 「, 」로 이음. 테스트 7건(QEvent::ToolTip 경로 포함). 최소 창 범례 스크린샷 다시 찍음(범례 346 = sizeHint, 제목과 간격 108). 스킬(screens · widgets · design-values) · T21 답 절 · DEBT 해결됨
- **PR 링크**: 없음
- **규칙 점검**: 리뷰 2회 — 1회차 반려 Major 1(디자인 답 밖 결정 미확인 → 사용자 결정) · Minor 3, 2회차 통과 Minor 1(문서 경로 탭 문자) — 모두 고침. CI 없이 로컬 검증(Windows Debug 경고 0, ctest 45/45, check_rules 0 — DEBT_LOG [2026-10-08])
- **결과**: merged (develop, 2026-11-10, push 안 함)

## [2026-11-10] docs/t21-dashboard-close
- **목적**: T21 PR8 마지막 브랜치 — 스킬 동기화, 마감 스크린샷 · 디자인 대조, T20 재점검 (T21 완료는 macOS CI 확인 뒤)
- **변경 내용**: widgets.md(T21 · T22 위젯 14 · 공용 조각 5, 남긴 위젯 6개 · 상태 카드 문구 「재사용 후보」), design-values.md(T21 디자인 상수 122개와 근거), screens.md(대시보드 절, 연결 확인 창은 답 대기), sageremy-ui 폰트 표(Kpi · CaptionStrong), style-scope(콤보 스크롤바 답), coding-design 구조도 · cmake-targets 타깃 표를 코드에 맞춤, git-workflow 브랜치 전략에 `test/*` · `chore/*`(사용자 결정), T20 위반 목록의 삭제된 파일 표시 · 재착수 전 다시 세기 · 멈춘 `refactor/t20-declarations`는 다시 쓰지 않음, DEBT renewRangeToNow는 T21 범위 밖으로 남김(사용자 결정). 스크린샷 `docs/screenshots/T21/` 16장 — 1a · 1j · 1k 긴 테두리선 0px 일치, 상태 조합 요소 일치, 3b 팝업 들어감, **최소 창 범례가 제목과 겹침**(Claude Design 요청, 사용자 결정 → 범위 밖 · DEBT_LOG). 책임 재측정: `SageMainWindow` · `SageDashboardPanel` · `SageDashboardController` · `SageSalesTrendChart` 각 3 · `SageSalesPeriodBar` 2 — 분할 후보로 T20 재착수 때 정함
- **PR 링크**: 없음
- **규칙 점검**: 코드 변경 없음(문서 · 스크린샷만) — 리뷰 생략(pr-and-release 절차 1). 문서 작업 에이전트 보고: 코드와 대조한 이름 · 값만 옮김, 근거 미기록 상수 0
- **결과**: merged (develop, 2026-11-10, push 안 함)

## [2026-11-10] fix/clazy-errors
- **목적**: 9f3a679 CI 정적 분석(clazy)이 낸 오류 38건을 모두 고침 (사용자 결정 「모두 고치기」) — CI가 멈춘 10-08 이후 만든 코드(T21 대시보드 테스트, T22)가 이 검사를 한 번도 거치지 않았음
- **변경 내용**: detaching-temporary 22(테스트, `constLast/constFirst`), range-loop-detach 13(테스트 12 · `SageMallConnectionDlg` 1, const 지역 변수에 담아 순회), use-static-qregularexpression 3(T22 `SageBcrypt` · `SageCafe24ConnectionChecker` · `SageMallHttp` — 함수 안 `static thread_local const QRegularExpression`, Qt 문서는 reentrant만 보장하고 세 함수가 작업 스레드에서 불려 스레드마다 하나). 규칙 예외: threads-and-db.md 전역 상태(사용자 결정 2026-11-10, Qt 문서 근거), naming.md(함수 안 static const는 camelCase), MIGRATION_PLAN 결정 행. 정적 분석의 다음 단계(Check comments)에 걸릴 `SageMainWindow.cpp` 설명 주석 1줄 삭제
- **PR 링크**: 없음
- **규칙 점검**: 리뷰 2회 — 1회차 통과 Minor 2(이름 규칙 · 주석) 고침 + 정규식 스레드 안전 근거를 Qt 문서로 확인해 `thread_local`로 바꿈, 2회차 통과 0. **clazy를 CI로 확인하지 않음**(사용자: CI는 아직 하지 말 것) — 38건 위치와 수정을 리뷰어가 로그와 대조, `static thread_local`을 clazy가 받아들이는지는 다음 빌드 확인 때 확인(DEBT_LOG [2026-10-08]). 로컬 Windows 경고 0 · ctest 45/45 · check_rules 0, build.yml 정적 분석 grep(주석 · auto · 플랫폼 분기) 0
- **결과**: merged (develop, 2026-11-10, push 안 함)

## [2026-11-10] fix/t21-macos-pixel-tests
- **목적**: 9f3a679 CI에서 macOS 테스트 2종이 실패한 원인을 찾아 고침 (사용자 지시 「mac만 테스트해 … 수정하고 원인 찾아봐」)
- **변경 내용**: 진단 출력(`semiBoldInkReport`)을 넣어 macOS CI(build run 42739191548)로 실측 — 헤더 ink 23159 = SemiBold 기준 23159 = Bold 기준 23159, 합계 27703 = 27703 = 27703(PretendardBold 미등록 + CoreText가 700 요청을 SemiBold 파일 그대로 그림), 비활성 Primary 가장 밝은 점 #fffffe(CoreText 합성). 앱은 맞게 그리고 있었고 테스트 기준을 고침: `isSemiBoldInk`의 Bold 비교 `<` → `<=`, 흰 글자 채널마다 1 허용(`SAGE_TEST_TEXT_BLEND_TOLERANCE`, 실측 1). T21 확인한 사실 · DEBT PretendardBold 해결 항목에 기록(Bold 회귀는 Windows에서만 잡힘)
- **PR 링크**: 없음
- **규칙 점검**: 리뷰 2회 — 1회차 통과 Minor 1(실측 기록 누락) 고침, 2회차 통과 0. macOS CI 통과 — build run 42741684299(1306a6d, rebase 전 해시, 원격 `origin/fix/t21-macos-pixel-tests`): macOS debug · release 빌드 · ctest 45/45, verify-macos-arm64-release 통과. 로컬 Windows 경고 0 · ctest 45/45
- **결과**: merged (develop, 2026-11-10, push 안 함)

## [2026-11-10] chore/ci-macos-only
- **목적**: CI 검증을 macOS만으로 — 사용자 결정 「mac만 테스트해. 다른 os는 테스트할 필요없어」 (2026-11-10). develop 9f3a679을 처음 다시 돌린 CI(build run 42734849636 · screenshots run 42734849534)에서 macOS · Linux 테스트 실패와 clazy 38건이 드러난 뒤
- **변경 내용**: build(build · verify-package) · screenshots · font-metrics 워크플로 매트릭스에서 Windows · Linux 항목 제거(OS 조건 step은 다시 켤 때를 위해 남김, 정적 분석 job은 남김 — Linux는 `linux-x64-debug` 컴파일만). 결정 기록(MIGRATION_PLAN 2026-11-10, 2026-09-27 행 변경 표시, 리스크 6), git-workflow SKILL · pr-and-release(push · CI는 빌드 확인 지시 때만, 지시가 없을 때의 로컬 반영 절차), sageremy-ui · style-scope · T19 · T20 · T21 · T22의 세 OS 확인 요구를 「macOS 스크린샷(CI) + Windows 로컬」로, DEBT_LOG(CI 미실행 범위 축소, Windows CI Qt 설치 · 캡처 도구 해결됨, 배포 결과물 macOS 기준, Linux 테스트 실패 3건 새 항목, Linux 후속에 검증 제외 표시)
- **PR 링크**: 없음
- **규칙 점검**: 리뷰 2회 — 1회차 반려 Major 1(세 OS 확인 요구가 남은 규칙 문서) · Minor 3, 2회차 통과 Minor 2(결정 기록 · DEBT 후속 정합) — 모두 고침(2회차 문서 수정은 재리뷰 안 함). CI 설정 변경은 이 브랜치로 CI를 돌리지 않음(뒤 브랜치 fix/t21-macos-pixel-tests 1306a6d · rebase 전 해시에서 macOS 매트릭스 동작 확인 — run 42741684299). 로컬 검증만, DEBT_LOG [2026-10-08]
- **결과**: merged (develop, 2026-11-10, push 안 함)

## [2026-11-10] chore/t21-capture-tool-dashboard
- **목적**: CI 화면 캡처 도구가 PR6 · PR7로 사라진 화면(처음 관리자 알림 창, 작업 영역 탭)을 전제해 지금 앱과 맞지 않던 것을 다시 짬 (T21 PR8 네 번째 브랜치, 사용자 결정 2026-11-10 「지금 앱에 맞게 다시 짜기」)
- **변경 내용**: `tools/dialog-capture/capture.py` — 1 대시보드(사이드바 색 띠로 메인 창 확인, 데모 응답 · 화면 안정 대기) → 2 사이드바 「기타」 쿠팡 연결 확인을 눌러 프레임리스 창 → 3 캡션 끌어 이동(`moved`) → 4 Esc 닫기(`closedByEscape`), 결과 JSON. 캡션 색이 대시보드 합계 줄(같은 39줄) · 표 헤더와 같아 창을 열기 전 화면의 같은 색 띠를 빼고 찾음. 끌기 뒤 캡션을 못 찾으면 멈춤. 탭 찾기 등 쓰지 않게 된 함수 · 상수 삭제. 호출 방식 · 폴더 이름 · screenshots.yml 그대로. DEBT_LOG 캡처 도구 항목 갱신, 앱 값 복제는 [2026-11-10] 중복로직으로 분리
- **PR 링크**: 없음
- **규칙 점검**: 리뷰 1회 통과 Blocker 0 · Major 0 · Minor 2(DEBT 분류 · 3단계 클릭의 숨은 마우스 위치 의존) — 고침. 도구는 실제 마우스를 움직여 로컬에서 실행하지 않음(`py_compile`만), 첫 실행은 마감 CI — DEBT_LOG [2026-11-09] 검증누락
- **결과**: merged (develop, 2026-11-10, push 안 함)

## [2026-11-10] refactor/t21-rename-open-folder-text
- **목적**: 「폴더 열기」 문구 상수 이름을 쓰는 곳에 맞추기 — 상태 카드와 몰별 상세 표가 함께 쓴다 (T21 PR8 세 번째 브랜치, PR7 리뷰 S3)
- **변경 내용**: `SAGE_UI_STATUS_CARD_OPEN_FOLDER` → `SAGE_UI_OPEN_FOLDER` (SageDefine.h · SageStatusCard · SageMallSalesTableDelegate · SageStatusCardTest). 보이는 글 그대로. SageSDI 분류 기록(`docs/decisions/sageremy-ui/`)과 끝난 주제 파일은 원문이라 그대로
- **PR 링크**: 없음
- **규칙 점검**: 리뷰 1회 통과 Blocker 0 · Major 0 · Minor 0. CI 없이 로컬 검증(Windows Debug 경고 0, ctest 45/45, check_rules 0, clang-format 통과, macOS · Linux 미검증 — DEBT_LOG [2026-10-08] 검증누락)
- **결과**: merged (develop, 2026-11-10, push 안 함)

## [2026-11-10] refactor/t21-period-caption-elided-label
- **목적**: 기간 줄 캡션의 말줄임을 공용 위젯 `SageElidedLabel`로 통일 (T21 PR8 두 번째 브랜치, `fix/t21-screen-design-answers` 리뷰 R1)
- **변경 내용**: `SageSalesPeriodBar` 캡션 라벨을 `SageElidedLabel`(`SecondaryCaption`)로 바꾸고 `eventFilter` · `elideCaption` · `m_captionText`를 지움, `caption()`은 `fullText()`. 화면 변화는 캡션이 잘렸을 때만 전체 글 툴팁(사용자 승인 2026-11-10). 잘리는 폭은 그대로(라벨 테두리 · 여백 · indent 없음, `polishLabel`은 폰트 · 색만). 테스트 `SageSalesPeriodBarTest::captionElidesWithFullTextToolTipOnlyWhenNarrow`. widgets.md 사용처
- **PR 링크**: 없음
- **규칙 점검**: 리뷰 1회 통과 Blocker 0 · Major 0 · Minor 1(새 테스트 「오늘」 단계가 캡션 폭을 확인하지 않음) — 고침. 제안: DEBT_LOG [2026-10-09] `renewRangeToNow` 반환 형식 항목은 별도 refactor 브랜치 후보(이번에 섞지 않음). CI 없이 로컬 검증(Windows Debug 경고 0, ctest 45/45, check_rules 0, clang-format 통과, macOS · Linux 미검증 — DEBT_LOG [2026-10-08] 검증누락)
- **결과**: merged (develop, 2026-11-10, push 안 함)

## [2026-11-10] refactor/t21-unregister-pretendard-bold
- **목적**: T21 PR7에서 `ListBold`를 지워 쓰는 곳이 0이 된 `PretendardBold.ttf`의 등록 해제 (T21 PR8 첫 브랜치, DEBT_LOG [2026-11-09] 패턴불일치)
- **변경 내용**: `SAGE_FONT_RESOURCES`(SageRemy/CMakeLists.txt) · `SAGE_FONT_FILES`(SageStyleDefine.h)에서 `PretendardBold.ttf` 제거(ttf 파일은 저장소에 남김). 확인 테스트 `SageFontRegistryTest::catalogRolesResolveToRegisteredFontFiles` — 모든 역할 폰트가 의도한 패밀리이고 실제 잡힌 파일의 OS/2 `usWeightClass`가 역할 굵기(400 · 600 · 700)와 같다(원래 계획의 화면 픽셀 대조 대신, 사용자 승인 2026-11-10). sageremy-ui SKILL.md 폰트 표 · 등록 파일 문장, DEBT_LOG 해결됨
- **PR 링크**: 없음
- **규칙 점검**: 리뷰 1회 통과 Blocker 0 · Major 0 · Minor 2(문서 문구가 테스트 범위보다 넓음, 검증 사실 누락) — 고침. `SageMallSalesTablePanelTest`의 700 기준 잉크가 합성 굵기로 그려지는 점과 macOS · Linux 미검증은 DEBT_LOG 해결 줄에 기록. CI 없이 로컬 검증(Windows Debug 경고 0, ctest 45/45, check_rules 0, clang-format 통과 — DEBT_LOG [2026-10-08] 검증누락)
- **결과**: merged (develop, 2026-11-10, push 안 함)

## [2026-11-10] refactor/t21-remove-login
- **목적**: 로그인을 화면과 기능에서만 빼기 — 「나중에 다시 넣을 수도 있으니」 코드는 남김 (T21 PR6, 사용자 결정 2026-11-09 두 번째. 같은 날 앞선 「로그인 기능 전체 삭제」와 이전 PR6 「시작 시 로그인 창」을 대체)
- **변경 내용**: 헤더의 사용자 라벨 · 역할 배지 · 로그인/로그아웃 버튼과 `SageAuthSession` 의존 제거(헤더 오른쪽은 비움), 사이드바 「비밀번호 변경」 · `SageSidebarRole::LoginRequired` · 로그아웃 경고 제거(「기타」는 몰 연결 확인 3개), 메인 창 인증 인자 · 로그인/비밀번호 변경 창 slot 제거, `main.cpp`의 DB 준비 · 사용자 서비스 조립 · 기본 관리자 · 처음 비밀번호 알림 · 세션 제거(시작 때 DB를 열지 않음, 기존 `sageremy.db`는 건드리지 않음), `tests/app/SageLoginFlowTest` 삭제(사용자 결정), 캡처 도구의 로그인 단계 제거, 쓰는 곳 0이 된 화면 상수 9개 삭제. 남긴 것(쓰는 곳 없음): core/auth · PBKDF2 · infra/db(SageUser 스키마) · `SageUserRepository` · 로그인 · 비밀번호 변경 창 클래스와 단위 테스트 · 상수. CI `verify-package`의 확인 대상을 `sageremy.db` → `sageremy.ini`로(사용자 승인 2026-11-10, 실행 안 함). 문서: T21 · MIGRATION_PLAN 결정 기록(앞선 결정은 취소선), screens.md 헤더 · 로그인 절, design-values.md 삭제 표시, coding-design 구조도 · 타깃 표, values-and-platform 예시, T22 결정 기록. diff 32 files +107 / −784 (코드 · 테스트 · 도구 · CI 20 files +58 / −748)
- **PR 링크**: 없음
- **규칙 점검**: 리뷰 3회 — 1회차 반려 Blocker 0 · Major 1(CI DB 확인) · Minor 4, 2회차 통과 Minor 2, 3회차 통과 Minor 0. 모두 고침. 남긴 항목: DEBT_LOG [2026-11-09] 구조불일치(쓰는 곳 없이 남긴 인증 · DB 코드, 다시 붙일 때 확인할 것) · 검증누락(캡처 도구, PR8 하위 항목), [2026-10-02] 배포 결과물 확인(ini 확인 미실행). CI 없이 로컬 검증(Windows Debug 경고 0, ctest 45/45, check_rules 0, clang-format 통과, clang-tidy · clazy 미실행, macOS · Linux 미검증 — DEBT_LOG [2026-10-08] 검증누락). 화면 변화는 결정된 것뿐(헤더 오른쪽 비움 · 「기타」 4행 → 3행 · 처음 관리자 알림 창 없어짐), 화면으로는 확인하지 않음
- **결과**: merged (develop, 2026-11-10, push 안 함)

## [2026-11-09] refactor/t21-remove-workflow
- **목적**: 매출 대시보드로 바뀐 앱에서 쓰지 않는 워크플로 구조 전체 삭제 (T21 PR7, 사용자 결정 2026-10-07 「워크플로 전체 삭제」, 순서는 2026-11-09 결정으로 PR6 로그인 제거보다 먼저)
- **변경 내용**: core/workflow 전체 · ui/workflow 컨트롤러 · 작업 영역 · 입력 · 결과 · 기록 · 결과 표 패널 · 결과/기록 model · 필터 proxy · `SageTableRole` · `SageResultTableDelegate`(`SageTableView` 기본 delegate · `setRowSeparator` 포함) · `SageFileDropFilter` · 테스트 실행 파일 12개 삭제 — 소스 · 테스트 59개 파일. 표 공통 타입(`SageColumnAlign` · `SageResultTotalRole` · `SageResultTotalCell`)은 `ui/models/SageResultTotalCell.h`로, `SageResultSummaryItem`은 `SageSummaryBar.h`로, 필터 기준은 `SageSearchBox.h`의 `SageSearchCriteria`로 옮김. 이번 삭제로 안 쓰이게 된 상수(SageDefine.h 98개 · enum 3개, SageDesignDefine.h 26개) · `SageFilterPillBar::selectedIndexChanged` · `SageFontRole::ListBold` 삭제. 쓰는 곳 없는 위젯 6개(SageSearchBox · SageSummaryBar · SageSelectionBar · SageSelectionCountLabel · SageStatusCard · SageEmptyState)는 사용자 결정(2026-11-09)으로 남김. 스킬 문서: ui-composition 완료 기준 D(지표 · 몰 연결 확인 추가 때 고칠 곳), 폴더 구조도 · 타깃 표, 규칙 · 리뷰 문서의 워크플로 예시 · 확장 기준, screens.md · widgets.md · style-scope.md. DEBT_LOG 대상 삭제 3건 해결됨, 위치 갱신. 화면 변화 없음(워크플로 화면은 창에 연결되어 있지 않았음). diff 101 files +239 / −6949 (코드 · 테스트 83 files +53 / −6756)
- **PR 링크**: 없음
- **규칙 점검**: 리뷰 3회 — 1회차 Blocker 0 · Major 0 · Minor 6, 2회차 Minor 1, 3회차 Minor 1, 모두 통과. 1 · 2회차 Minor는 고침, 3회차 R1(PretendardBold 등록 남음)은 회차 상한으로 DEBT_LOG [2026-11-09] 패턴불일치 · T21 PR8 하위 항목. 남긴 위젯 5개 검증 공백은 DEBT_LOG [2026-10-01] 항목을 바꿔 씀. CI 없이 로컬 검증(Windows Debug 경고 0, ctest 46/46, check_rules 0, clang-format 통과, clang-tidy · clazy 미실행, macOS · Linux 미검증 — DEBT_LOG [2026-10-08] 검증누락)
- **결과**: merged (develop, 2026-11-09, push 안 함)

## [2026-11-09] docs/t21-remove-login-plan
- **목적**: 아이디 · 비밀번호 로그인 기능을 모두 없애기로 한 사용자 결정을 계획에 반영
- **변경 내용**: T21 결정 기록의 「시작 시 로그인 창」을 대체됨으로 표시, PR6을 `refactor/t21-remove-login`(로그인 기능 전체 삭제, DB 연결 · 스키마 틀은 남김, 헤더 오른쪽 · 「기타」 빈자리는 비워 둠)으로 교체, 순서 PR7 → PR6 → PR8, 함정의 `SageLoginFlowTest` 문장 갱신. sageremy-plan 진행 목록 T21 행, MIGRATION_PLAN 결정 기록 2026-11-09
- **PR 링크**: 없음
- **규칙 점검**: 코드 변경 없음
- **결과**: merged (develop, 2026-11-09, push 안 함)

## [2026-11-09] feature/t22-mall-connection-check
- **목적**: 고객이 판매자 센터 설정(IP · 권한 · 키)을 마쳤는지 앱에서 확인 — 사이드바 「기타」에서 네이버 · 쿠팡 · CAFE24 Open API 연결(토큰 · 주문 1건 조회)을 확인하는 창 (T22 PR1)
- **변경 내용**: core 경계 `ISageMallConnectionChecker`(몰 `SageMall`, 칸 정의, 인증 코드 칸 표시), infra `SageNaverConnectionChecker`(bcrypt 서명) · `SageCoupangConnectionChecker`(HMAC-SHA256 CEA 서명) · `SageCafe24ConnectionChecker`(OAuth 인증 코드, 쇼핑몰 ID 검사 · `QUrl::setHost`) · `SageMallHttp`(동기 요청, 15초 제한, 실패 문구 · IP 미등록 판정) · `SageBcrypt` 직접 구현(cost 4 ~ 12, `$2a$`/`$2b$`/`$2y$`만), ui 공용 `SageMallConnectionDlg`(QtConcurrent, 결과는 메시지 상자), 「기타」 순서 비밀번호 변경 → 네이버 · 쿠팡 · CAFE24, 로그인 없이 열림, checker는 메인 창 생성자로 주입. 테스트: Bcrypt(Openwall 벡터 18 + 거부 9) · MallHttp · 세 checker · 사이드바 · 메인 창. 문서: 사용자 가이드 `docs/guides/MALL_CONNECTION_CHECK.md`, T22 주제 파일, bcrypt 직접 구현 결정(MIGRATION_PLAN 2026-11-06), coding-design 구조도 · cmake-targets · values-and-platform. 브랜치 이름 `feature/t22-coupang-connection-check`에서 바꿈(push 전)
- **PR 링크**: 없음
- **규칙 점검**: 1회차 Blocker 3 · Major 4 · Minor 11 → 재리뷰 Blocker 0 · Major 0 · Minor 5, 모두 고침. 창 폭 480 · 배치는 Claude Design 답 대기(T22 결정 대기, design-values.md · screens.md · 스크린샷은 답 뒤). 남긴 항목 DEBT_LOG [2026-11-06] 검증누락(연결 확인 창 offscreen 테스트) · 가정(IP 대문자) · 검증누락(TLS 플러그인), [2026-10-08] 전역 스레드 풀 항목 보강. CI 없이 로컬 검증(Windows Debug 경고 0, ctest 58/58, check_rules 0, clang-format 통과, clang-tidy · clazy 미실행, macOS · Linux 미검증 — DEBT_LOG [2026-10-08] 검증누락). 실기 연결 확인 전
- **결과**: merged (develop, 2026-11-09, push 안 함)

## [2026-10-09] docs/macos-build-guide
- **목적**: 고객(맥)용 데모 앱을 맥북에서 직접 만들기 위한 가이드 — GitHub Actions 사용량 소진으로 CI 맥 빌드를 쓸 수 없음
- **변경 내용**: `docs/guides/MACOS_BUILD.md` — 맥 초보 기준 0~8단계(칩 · 버전 확인, 명령줄 도구 · Homebrew · CMake · Ninja, aqtinstall로 Qt 6.11.2, 소스 zip, 앱만 빌드, cpack .dmg, 설치 · 첫 실행 확인, 정리), 오류 표, 확인하지 못한 부분(실기 미실행)
- **PR 링크**: 없음
- **규칙 점검**: 코드 변경 없음
- **결과**: merged (develop, 2026-10-09)

## [2026-10-09] feature/t21-demo-ini-first-run
- **목적**: 고객(맥)에게 데모 앱을 넘길 때 설정 파일이 없어 몰 4곳이 전부 미연동으로 보이는 문제
- **변경 내용**: `SageMallSettingsRepository::writeExampleFileIfMissing` — 사용자 설정 폴더(AppDataLocation)에 `sageremy.ini`가 없으면 실행 파일 리소스 `:/settings/sageremy.ini.example`을 바이트 그대로 씀(폴더 생성, QSaveFile), 있으면 손대지 않음, 실패하면 false + 오류 문구. main.cpp가 조립 직후 한 번 부르고 실패 시 경고만 남김(미연동으로 계속). PR1 「ini 없음 = 미연동」 결정을 대체(사용자 결정 2026-10-09). 테스트 3건(없음 → 생성 · 있음 → 유지 · 만들 수 없음 → 미연동)
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 1 (리뷰 1회차). R1 DEBT_LOG 검증누락 위치에 브랜치 추가. 실제 API 연동 때 자동 생성 내용 재검토는 DEBT_LOG [2026-10-09] 임시구현. macOS 실제 경로 미확인. CI 없이 로컬 검증(ctest 53/53, DEBT_LOG 검증누락)
- **결과**: merged (develop, 2026-10-09)

## [2026-10-09] fix/t21-chart-hover-cache
- **목적**: 차트 위 마우스 이동이 끊기는 문제(사용자 보고) — hover 칸이 바뀔 때마다 차트 전체를 다시 그리던 것
- **변경 내용**: `SageSalesTrendChart`가 눈금 · 선 두 겹을 QPixmap으로 보관(배율 맞춤)하고 축 · 몰 이름 글자 · 안내선 · hover 점은 매번 직접 그림(Windows ClearType 유지 — 세 겹 모두 보관하는 안은 글자가 회색조로 바뀌어 버림), 눈금 · 라벨 위치 계산 보관, 무효화는 setPeriodRange · setData · resize · 배율 비교. 칸 이동은 이전 띠 ∪ 새 띠만 갱신(띠 폭은 `SageSeriesMarker::reach`). 측정(offscreen 831 × 272, 칸 이동 1회 평균): Release 30일 15.6 → 1.1ms · 365일 157 → 1.1ms, Debug 30일 271 → 16ms · 365일 3,026 → 17ms. 픽셀 비교: 글자 차이 0, 선 겹침 픽셀 채널 최대 1 차이(사용자 수용), 띠 부분 갱신 화면 = 전체 다시 그린 화면
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 4 (리뷰 1회차). R1 재사용 검증(cacheKey) · R2 테스트 대역 · R3 마커 범위 위치 수정, R4 배율 미검증은 DEBT_LOG [2026-10-09] 검증누락. CI 없이 로컬 검증(ctest 53/53, DEBT_LOG 검증누락)
- **결과**: merged (develop, 2026-10-09)

## [2026-10-09] fix/t21-window-fit-top
- **목적**: Claude Design 규격 20 「8차」(디자인 2026-10-09b) — 묻는 중이던 2건의 답 반영
- **변경 내용**: 가용 영역이 최소 창 크기보다 작으면 창 틀을 위 · 왼쪽 끝에 맞춤(가운데 → 남는 공간이 음수면 0, 넘침은 아래 · 오른쪽뿐), 연동 0곳 + 「오늘」 빈 범위에서 「연동된 쇼핑몰 없음」이 먼저인 것을 테스트로 고정(코드 변경 없음). T21 · screens.md · ui-composition.md 기록
- **PR 링크**: 없음
- **규칙 점검**: 사용자 요청으로 빠르게 진행 — 리뷰 에이전트 생략, 직접 점검(clang-format · check_rules 0건). CI 없이 로컬 검증(ctest 53/53, DEBT_LOG 검증누락)
- **결과**: merged (develop, 2026-10-09)

## [2026-10-09] fix/t21-screen-design-answers
- **목적**: Claude Design 규격 20(PR5 질문 3건과 알릴 것 2건의 답, 디자인 2026-10-09a) 반영
- **변경 내용**: 상태 표시줄 좌우 여백 24 · 오른쪽 말줄임 + 잘렸을 때만 전체 문장 툴팁 — 새 범용 위젯 `SageElidedLabel`(ui/widgets), 동기화 기록 없을 때 「마지막 동기화 없음」, 연동 0곳이면 「연동된 쇼핑몰 없음」 문구(새로고침 켜 둠, 기록 저장 안 함), 미연동 행 설명 가운데 말줄임, 창을 띄운 뒤 틀까지 가용 영역에 맞춰 줄이고 가운데(`fitToAvailableScreen`)
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 2회차). 1회차 Major 1(창의 말줄임 로직 → 위젯) · Minor 2 처리. 창 틀 맞춤 macOS · Linux 미검증은 DEBT_LOG [2026-10-09] 검증누락. Claude Design 질문 2건(최소 크기 > 가용 영역일 때 배치, 연동 0곳 + 빈 범위 문구 우선순위)은 T21에 기록. CI 없이 로컬 검증(ctest 53/53, DEBT_LOG 검증누락)
- **결과**: merged (develop, 2026-10-09)

## [2026-10-09] feature/t21-dashboard-screen
- **목적**: T21 PR5 — 대시보드 화면 조립과 데이터 받기
- **변경 내용**: `SageDashboardController`(ui/ui/dashboard — QtConcurrent 몰별 받기, 기간 변경 시 취소 · 결과 버리기, 새로고침 갱신 중, 지표 변경 다시 계산, 마지막 성공 저장, 빈 범위 요청 안 함, 종료 시 취소 후 대기, 상태 표시줄 · 도구 줄 문구), `SageDashboardPanel` 조립, 사이드바(지표 4 + 기타) · 헤더(지표 제목) · 메인 창(대시보드, 기본 1440 × 860 · 최소 1229 × 709), main.cpp 조립, 데모 기준일 = 요청할 때의 날짜, 툴팁 조상 이동 감지, ui 로그 카테고리 헤더(`SageUiLog`), 폴더 열기. 디자인대로 앱 전체: Secondary 버튼 폭(여백 12, 아이콘 유무 공통) · 비활성 글자 · 아이콘 #B4ABA0. 「오늘 · 현재」 새로고침은 지금 시각으로, 날짜가 바뀌면 값을 비우고 기간 변경처럼 다시 받음. 디자인 HTML과 1a · 1e · 1f · 2c · 2d · 2i · 3d · 3e · 3f · 1j · 1k 전체 화면 대조
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 1 (리뷰 3회차 = 상한). 1회차 Major 1 · Minor 6, 2회차 Minor 4 처리. 남은 Minor 1(renewRangeToNow bool 반환)은 DEBT_LOG [2026-10-09] 구조불일치. Claude Design 질문 3건(상태 표시줄 말줄임 · 동기화 기록 없음 · 창 크기와 제목줄)과 알릴 것 2건(미연동 몰 미제공 순서 · 자정 넘긴 새로고침)은 T21에 기록. CI 없이 로컬 검증(ctest 51/51, DEBT_LOG 검증누락)
- **결과**: merged (develop, 2026-10-09)

## [2026-10-08] fix/t21-empty-range-text
- **목적**: Claude Design 답(2026-10-08f) — 「오늘」 빈 범위 문구를 그때 시각으로
- **변경 내용**: 몰 설명 「hh:00 ~ hh:00 · 요청 안 함」 · 차트 본문 「hh:00 ~ hh:00 — hh:01부터 값이 표시됩니다」를 %n 형식 상수 + 기간 범위 시각으로, 비교 카드에 setPeriodRange 추가(요약 줄과 같은 방식), PR5 상태 표시줄 문구를 시각 형식으로 기록. T21 디자인 기준 2026-10-08f, 규격 19 남은 질문 3건 답 기록(0시대 「현재」 맨 앞 · 스크롤바 Qt 기본은 앱과 같음)
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 1회차). 디자인 글 v3 :57에 「00:01」이 남은 문장은 스크립트(:891)대로 하고 Claude Design에 글 수정 요청. CI 없이 로컬 검증(ctest 49/49, DEBT_LOG 검증누락)
- **결과**: merged (develop, 2026-10-08)

## [2026-10-08] fix/t21-today-range-design
- **목적**: Claude Design 규격 19(PR4 질문 6건의 답, 디자인 2026-10-08e) — 「오늘」 시각 범위 반영
- **변경 내용**: 시각 팝업 폭 334 · 시각 콤보 100(최소값, 두 콤보 같은 폭), 종료 목록을 디자인 endList대로(정각엔 「hh:00」 · 「현재 hh:00」 둘 다 — 사용자 승인), 시작 이하 막기, 시작 > 종료면 종료 자동 맞춤. core 기간에 정각 종료 · 「현재」 종료 구분과 빈 범위 판정, 데모 시간 칸이 고른 범위를 따름, 차트 X축 · 툴팁이 고른 시작부터. 새 몰 상태 「범위 없음」(배지 · 몰 설명 · 차트 빈 상태 · 캡션). 디자인 4a · 4b · 4c와 화면 대조
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 2회차). 1회차 Minor 2(문서) 수정. Claude Design 질문 3건(0시대 종료 목록 「현재」 위치, 빈 범위 문구 00:00 고정, 콤보 스크롤바 모양)은 T21에 기록, 요청 생략 · 상태 표시줄 문구는 PR5로. CI 없이 로컬 검증(ctest 49/49, DEBT_LOG 검증누락)
- **결과**: merged (develop, 2026-10-08)

## [2026-10-08] feature/t21-period-picker
- **목적**: T21 PR4 — 기간 선택(알약 + 기간 입력칸 + 날짜 팝업 + 「오늘」 시각 팝업). 확정된 기간을 signal로 내기만
- **변경 내용**: core에 입력칸 글 · 캡션 · 안내 문구 · 시각 표기와 기간 순서 `SAGE_SALES_PERIODS`. ui에 `SageSalesPeriodBar`(직접 지정 자동 열림 · 직전 기간 미리 선택 · 취소 복귀) · `SagePeriodField` · `SageDateRangePopup` · `SageDateRangeCalendar`(두 달, 미래 · 365일 막기) · `SageHourRangePopup`(Qt::Popup, 현재 이후 막기), `SageComboItemDelegate` · `SageComboArrowPainter`, `SageLineEdit` Active 변형. 앱 전체: 콤보 목록(항목 28 · 최대 7 · 13px · 막힌 항목 #B4ABA0), 콤보 입력칸(테두리 · 면 · 왼쪽 글자 · 화살표), 콤보 폭 계산 한 곳, 알약 폭에 테두리 포함, Primary 비활성 흰 글자. 정각 시각 목록 중복 수정. 디자인 HTML(2026-10-08d)과 1i · 3a · 3b · 2b 대조
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 3회차). 1회차 Major 1 · Minor 3, 2회차 Minor 3 모두 수정. Claude Design 질문 6건(콤보 목록 스크롤 · 종료 목록 끝 · 라벨 폭 · 시작>종료 · 팝업 열린 채 다른 알약 · 시각 팝업 폭)은 T21에 기록, 시각 팝업 폭은 임시로 최소값 320(실측 324). CI 없이 로컬 검증(ctest 49/49, DEBT_LOG 검증누락)
- **결과**: merged (develop, 2026-10-08)

## [2026-10-08] test/t21-chart-design-answers
- **목적**: Claude Design이 PR3 질문 6건에 답한 것(v3 규격 18 「모두 앱 쪽으로 맞춤」)을 기록하고 정해진 동작을 테스트로 고정
- **변경 내용**: 앱 코드 변경 없음. 「모든 값 0」(눈금 0 하나 · 점 바닥선 · 위쪽 격자 없음) 테스트 추가, 빈 차트 축 없음 확인 보강. T21 디자인 기준을 2026-10-08d 사본으로, 「묻는 중」 절을 「답 (규격 18)」으로. 새 디자인 HTML과 차트 화면 10장 재대조(2d · 2i 선 픽셀 수 일치)
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 2 (리뷰 1회차) — 둘 다 반영 기록(DEBT_LOG 브랜치 이름 · T21 작업 줄)이라 이 docs 커밋에서 처리. CI 없이 로컬 검증(ctest 46/46, DEBT_LOG 검증누락)
- **결과**: merged (develop, 2026-10-08)

## [2026-10-08] feature/t21-dashboard-chart
- **목적**: T21 PR3 — 매출 추이 차트 + 툴팁 (데이터를 받아 그리기만)
- **변경 내용**: core에 칸별 지표 시리즈 · 칸별 합계 시리즈, X축 · 툴팁 제목 라벨(「09.07」 「14시」 「10.03 (토)」 「14:00 ~ 14:32」), 차트 동작 상수 `SAGE_SALES_CHART_*`. ui에 `SageSalesTrendCard`(제목 + 제목 줄 범례) · `SageSalesChartLegend` · `SageSalesTrendChart`(Y축 억/만 정확 눈금 · X축 · 4 시리즈 선 모양 · 마커 규칙 · 선 끝 라벨 겹침 피하기 · 갱신 중 · 처음 받기 · 정상 0곳 · 점 1개 · 안내선) · `SageSalesChartTooltip`(최상위 창 자식 겹친 위젯, 뒤집기 · 카드 밖 넘침, 금액 전체 자리), `SageTitledCard` 제목 변경 · 제목 줄 위젯, `SageSeriesMarker` 선 모양. ui-composition 소유 규칙 예외(차트 툴팁) 기록. 디자인 HTML(2026-10-08c)과 1a · 1g · 1h · 2c · 2d · 2e · 2f · 2g · 2i · 2j 화면 대조
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 2회차). 1회차 Major 3 · Minor 3 모두 처리. 디자인 원문끼리 어긋난 6건은 Claude Design 질문 중(T21 결정 기록). GitHub Actions 사용량 소진으로 3-OS CI 미실행 — 로컬 Windows 빌드 · ctest 46/46 · check_rules · 로컬 clang-format/clang-tidy로 검증(사용자 결정, DEBT_LOG 검증누락)
- **결과**: merged (develop, 2026-10-08)

## [2026-10-08] fix/t21-compare-card-row-spacing
- **목적**: Claude Design 수정(2026-10-08c, 규격 17 추가 두 줄)에 맞춰 비교 카드 행 간격과 기준선 안내 줄을 고침
- **변경 내용**: space-evenly를 버리고 고정 간격 + 세로 가운데로(일반 배치 행 사이 · 기준선 줄 위 8, 한 줄 배치 4 · 위아래 여백 4), 남는 높이가 홀수면 1px를 위쪽에(디자인 Chrome 렌더와 같게, 사용자 결정), 한 줄 배치에서 막대를 숨기면 기준선 안내 줄도 숨김. 안 쓰는 상수 2개 삭제. 새 디자인 HTML과 대조해 1440 · 최소 창 비교 카드 막대 위치가 픽셀 단위로 같음. 묶음이 안쪽보다 클 때의 넘침 처리(디자인은 위아래로 넘침)는 생기지 않는 상황이라 지금처럼 둠(사용자 결정)
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 1 (리뷰 2회차). 1회차 Minor 1(문서 부정확) 수정, 2회차 Minor 1(대기 항목 추적)은 사용자 결정을 받아 T21에 기록
- **결과**: merged (develop, 2026-10-08)

## [2026-10-08] fix/t21-compare-card-design-answers
- **목적**: Claude Design 4차 확인 답(v3 규격 17, 우리 질문 6개의 답)을 비교 카드에 반영
- **변경 내용**: 비교 카드 행 값을 단위 없는 전체 자리로, 단위는 제목 줄 「… · 단위 원|명|%」로. 한 줄 배치 값 칸은 네 줄 공통 최대 폭(QFontMetrics, 최소 64), 막대 칸이 40 미만이면 네 줄 모두 막대 숨김. 한 줄 배치 판정을 안쪽 높이 160 / 184(행 사이 8 × 3)로, 기준선 안내 줄 16을 두 배치 공통으로. 디자인 기준을 2026-10-08b 사본으로. 새 디자인 HTML과 비교 카드 화면 대조(막대 위치 일치, 최소 창 총매출만 막대 끝 2px — 디자인 HTML의 글자 폭 추정식 차이)
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 2회차). 1회차 Minor 3 수정. 남은 질문 2개(행 사이 최소 8 vs 그림 space-evenly, 막대 숨김 시 기준선 안내 줄)는 T21에 Claude Design 질문으로 기록
- **결과**: merged (develop, 2026-10-08)

## [2026-10-08] fix/t21-kpi-table-design-match
- **목적**: T21 PR2 위젯을 디자인과 맞추고(사용자 지적 「디자인과 다르다」) 디자인 4차(비교 카드 한 줄 배치)를 반영
- **변경 내용**: 표 헤더 열별 정렬 · SemiBold · 여백 6 · 아래선 #E4DFD7과 합계 줄 SemiBold를 앱 전체 표에 적용(결과 · 기록 표 model도 헤더 정렬 제공), 앱 전체 글꼴 고정폭 숫자(tnum), 비교 카드 바깥 322 · 안쪽 320, 상세 표 251(마지막 행과 합계 줄 위 선 겹침을 `SageTableView` 설정으로), 비교 카드 한 줄 배치(값 칸 넘침 시 넓힘은 Claude Design 답 대기 임시 동작). 디자인 HTML(Chrome headless)과 위젯 offscreen 캡처를 대조 — 상세 표 가로선 14개 위치 일치, 글자 1px 이내. 디자인 기준을 2026-10-08 사본으로, Claude Design에 물을 것 6개를 T21에 기록
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 3 (리뷰 3회차 = 상한). 1회차 Minor 5 · 2회차 Minor 3 수정. 남은 Minor 중 2건(상수 뜻 · 함수 이름)과 Suggestion 1건은 DEBT_LOG [2026-10-08] SageTableView 항목, 1건(커밋에 문서 섞임)은 squash merge로 이력에 남지 않아 기록 안 함
- **결과**: merged (develop, 2026-10-08)

## [2026-10-08] feature/t21-dashboard-kpi-table
- **목적**: T21 PR2 — 매출 요약 줄 · 쇼핑몰 비교 카드 · 상세 표 (데이터를 받아 그리기만)
- **변경 내용**: core에 몰 상태(`SageMallSalesState`) · 상태 DTO · 표시 묶음(`SageMallSalesBoard`) · 표기 함수 추가, ini 섹션 이름을 core 자유 함수로 이동. ui에 `SageSalesKpiStrip` · `SageMallCompareCard` · `SageMallSalesTableModel` · `SageMallSalesTableDelegate`(「폴더 열기」를 delegate가 그림) · `SageMallSalesTablePanel`, 공용 `SageTitledCard` · `SageTableRowPainter` · `SageMallStateStyle` · `SageSeriesMarker` · `SageBadgePainter`, `SageBadge` 상태 변형 4개, 폰트 역할 Kpi · CaptionStrong, `SageTableView` 열 위치 signal · 다른 칸에서 놓기 전달. SageStyle에 위젯 없는 Flat 버튼 = Ghost 판정. 디자인 값 출처를 T21 *확인한 사실*에 기록
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 3회차). 1회차 Major 2 · Minor 8, 2회차 Minor 2 모두 수정. 합계 줄 workflow 타입 이전은 T21 PR7, 비교 카드 최소 창 넘침(Claude Design 답 대기) · 표 헤더 · 합계 줄 굵기 대조 · 스킬 동기화는 T21 PR8 작업으로 넘김
- **결과**: merged (develop, 2026-10-08)

## [2026-10-08] feature/t21-dashboard-core
- **목적**: T21 PR1 — 매출 대시보드의 데이터 · 계산 · 표기 (화면 없음)
- **변경 내용**: core/core/dashboard(기간 · 비교 기간 · 365일 한도, 합계 · 비중 · 순위 · 증감, 전체 자리 표기 · 비율만 반올림 · 정확한 축 눈금, 데이터 소스 · 설정 경계 인터페이스), infra/infra/mall(`sageremy.ini` QSettings 읽기 · 쓰기 `demo_state` · `last_success`, 디자인 난수 데모 소스 · 지연 · 취소), `sageremy.ini.example`, `SAGE_FIRST_INDEX`, 테스트 5개(디자인 기대값 72행), `.clang-tidy` Qt Test `_data` 예외, coding-design 폴더 구조도 · naming.md · T21 결정 기록 갱신
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0 (리뷰 2회차). 1회차 Major 2 · Minor 6 모두 수정, 그중 Minor 2건(종료 시 요청 취소 · 기준일 자정 넘김)과 2회차 Suggestion S1은 T21 PR5 작업으로 넘김
- **결과**: merged (develop, 2026-10-08)

## [2026-10-07] docs/t21-dashboard-plan
- **목적**: 매출 대시보드(B안, 데모 데이터)를 새 주제 T21로 추가하고 T20보다 먼저 진행
- **변경 내용**: T21 구현 지시서 추가 — Claude Design v3 기준 파일, B안 선택 이유(Review 문서 8번 표), 사용자 결정(워크플로 구조 삭제 · `.ini` · 기간 규칙 · 로그인 흐름 등), 디자인 새 값 41개 원문, PR 4단계 · 완료 기준. 진행 목록을 T21 → T20 순서로 바꾸고 T20을 멈춤으로 표시
- **PR 링크**: 없음
- **규칙 점검**: 코드 변경 없음
- **결과**: merged (develop, 2026-10-07)

## [2026-10-07] docs/agent-delivery-loop
- **목적**: 작업 요청 하나를 브랜치 생성 → 구현 → 테스트 → 리뷰 → develop 반영까지 에이전트 루프로 진행
- **변경 내용**: 에이전트 3종(`sageremy-implementer` · `sageremy-tester` · `sageremy-reviewer`)과 지휘 skill `sageremy-deliver` 추가. 관문은 계획 승인 하나, 루프 상한은 테스트 연속 3회 · 리뷰 반려 3회, 작업 브랜치 push · CI 확인은 하지 않음 (사용자 결정 2026-10-07)
- **PR 링크**: 없음
- **규칙 점검**: 코드 변경 없음
- **결과**: merged (develop, 2026-10-07)

## [2026-10-06] chore/rename-to-sageremy
- **목적**: SageQt를 복사한 새 저장소의 프로젝트 이름을 SageRemy로 변경
- **변경 내용**: 소스 폴더 · 실행 파일 · CMake 프로젝트 · 번들 ID · 아이콘 · DB 파일 이름, skill 이름(`sageremy-plan` · `sageremy-ui`), CI 워크플로 · 문서 · 도구 스크립트의 경로와 이름. 이력 문서의 SageQt GitHub 링크와 SageQt 스크래치 경로는 실제 위치라 그대로 둠
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 0
- **결과**: merged (develop · main, 2026-10-06)

## [2026-10-03] refactor/t20-naming-slots
- **목적**: 규칙 위반 정리 (sageremy-plan T20, 두 번째 PR) — 이름 · slot
- **변경 내용**: bool 멤버 10개 `m_is`/`m_has`, private slot 25개를 on + 발신원 + 사건으로 · slots 구역으로, slot 겸 함수 3개 분리, 위젯 멤버 · 접근자 `…Panel`/`…Bar`, `create*` 3개 → `add*`. 규칙 검사에 bool 멤버. slot 이름 결정 기록(발신원 생략 금지, public slot 동사)
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 1(사이드바 slot 발신원 — 고침)
- **결과**: merged (develop, 2026-10-03)

## [2026-10-03] refactor/t20-platform-ownership
- **목적**: 규칙 위반 정리 (sageremy-plan T20, 첫 번째 PR) — 플랫폼 · 소유권
- **변경 내용**: T20 주제 추가. 상태 카드 경로를 `QFileInfo`로 나누고 표시 직전에만 OS 구분자(작업 영역은 내부 경로 전달). 레이아웃 · 사이드바 항목을 만든 다음 줄에서 넘김(`add*`). 테스트 세션을 값 멤버로. `tools/rule-check/check_rules.py` + CI 단계(`\` 경로 · 부모 없는 `new`). `.pyc` 제거 · `.gitignore`
- **PR 링크**: 없음
- **규칙 점검**: Blocker 0 · Major 0 · Minor 1(값 멤버 기본값 — 고침) · Suggestion 1(경로 말줄임 단위 테스트 없음 — 원래부터, PR3 core 테스트와 함께 검토)
- **결과**: merged (develop, 2026-10-03)

## [2026-10-03] docs/skill-compliance-gate
- **목적**: 전체 코드 점검에서 나온 규칙 위반의 원인 차단 — 규칙은 모두 위반 코드보다 먼저 있었는데, 주제가 일부 reference만 읽게 했고 다 쓴 뒤 대조하는 단계가 없었다
- **변경 내용**: (1) coding-rules 작성 후 점검표 · reference 다섯 파일 항상 읽기. (2) develop 반영 전 code-review-expert 규칙 점검(Blocker · Major 0), 주제 종료 시 책임 재측정 · 스킬 동기화. (3) 규칙 해석 16건 사용자 결정 반영(숫자 리터럴 · 소유권 이전 · add* · 오버라이드 접근 수준 · 고정 높이 · 예외 3종 · 값 집합 enum · 업무 상수 블록 · 테스트 색 리터럴 · 문구 속 숫자 · 멤버 기본값 · 테스트 링크 · 테스트 로그 · qdrawutil). (4) 승인된 코드와 어긋난 문서 동기화(infra/auth, Qt::Network, 디자인 값 9개, 위젯 2종 · 라벨 변형 2개, 구조도 3곳)
- **PR 링크**: 없음
- **규칙 점검**: 코드 변경 없음
- **결과**: merged (develop, 2026-10-03)

## [2026-10-03] fix/label-text-color
- **목적**: 글자가 SageSDI보다 진하고 거칠게 보이던 문제 (사용자 확인 화면에서 발견)
- **변경 내용**: (1) `SageStyle::setTextColor`가 `Text` 역할에도 색을 넣는다 — 카드 안 폼 라벨이 본문 색으로 그려지던 버그(세 OS), 테스트 추가. (2) Windows 글자 엔진 GDI — 프리셋 `SAGE_QPA_PLATFORM_ARGUMENTS`, `QT_QPA_PLATFORM`이 비어 있을 때만 적용(사용자 결정). SageSDI 화면과 픽셀 대조로 확인(폼 라벨 15.81 → 0.15). sageremy-ui 폰트 규칙 · DEBT_LOG
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-10-03)

## [2026-10-02] chore/ci-artifacts
- **목적**: CI 결과물 · Qt 없는 환경 실행 확인 (sageremy-plan T18, 세 번째 PR) · T18 완료 처리
- **변경 내용**: build job(release)에 install + cpack + 산출물 업로드, `verify-package` job(새 러너에서 압축 풀고 실행 · DB 생성 확인), Linux 검증 러너에 시스템 라이브러리. T18 결과 · DEBT_LOG
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-10-02)

## [2026-10-02] chore/deploy-script
- **목적**: 배포 스크립트 (sageremy-plan T18, 두 번째 PR)
- **변경 내용**: `SageRemy/packaging/CMakeLists.txt`(install + `qt_generate_deploy_app_script` NO_TRANSLATIONS + 라이선스 · .desktop · 아이콘 설치 + CPack ZIP/DragNDrop/TGZ + SHA256), 프리셋 `SAGE_PACKAGE_PLATFORM`. 로컬 Windows에서 zip 생성 · Qt 없이 실행 · qsqlite 로드 확인
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-10-02)

## [2026-10-02] chore/app-icon
- **목적**: 앱 아이콘 (sageremy-plan T18, 첫 번째 PR — T17에서 넘긴 것)
- **변경 내용**: `tools/app-icon/make_app_icon.py`(원본 구성을 1024로 다시 그림), `resources/icons`(1024 원본 · ico · icns · 256 PNG), Windows rc · macOS Info.plist · Linux .desktop · 창 아이콘 연결, CI 아이콘 검사, DEBT_LOG 아이콘 해결. 사용자 결정 2건(결과물 형식 · 아이콘 B)
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-10-02)

## [2026-10-02] chore/app-metadata
- **목적**: 버전 · 앱 식별 정보 · 폰트 라이선스 (sageremy-plan T17)
- **변경 내용**: `project(VERSION 1.0.0)` + 식별 정보 변수 단일 출처, `SageAppInfo.h` 생성, `packaging/windows/SageRemy.rc.in` · `packaging/linux/SageRemy.desktop.in`, macOS `MACOSX_BUNDLE_*`, `licenses/` 복사, CI 메타데이터 확인 단계, `coding-design` 폴더 구조에 `packaging/`. 아이콘은 원본 대기(DEBT_LOG). 사용자 결정 4건
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-10-02)

## [2026-10-02] feature/status-bar
- **목적**: 상태 표시줄 · 상태 메시지 (sageremy-plan T16, 두 번째 PR) · T16 완료 처리
- **변경 내용**: 작업 영역 `statusChanged`(대기 중 · 처리 중 · 파일 드롭 수신 · 완료 · 실패), 메인 창 상태 표시줄(라벨 · 왼쪽 여백 24 · 높이 24 · 보조 글자색 · 손잡이 없음), `SageStyle` 상태 표시줄 면 · 위 구분선. 사용자 결정 4건. T16 결과 · DEBT_LOG 2건 · 스크린샷
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-10-02)

## [2026-10-02] feature/history-panel
- **목적**: 실행 기록 탭 (sageremy-plan T16, 첫 번째 PR)
- **변경 내용**: core `SageWorkflowHistory`(응답 → 기록 행), `SageHistoryModel` · `SageHistoryFilterProxyModel`, `SageWorkflowHistoryPanel`(필 바 · 표 · 빈 상태), `SageFilterPillBar` · `SageEmptyState`, 공통 표 위젯 `SageTableView`(결과 표에서 뽑아냄), delegate 실패 행 면 · 배지, 표 role `SageTableRole`로 모음, 캡처 스크립트 실행 기록 탭 단계. 사용자 결정 3건(표시기 안 옮김 · 시각 고정 형식 · 기록 표도 결과 표 규칙). 스크린샷 `docs/screenshots/T16/`
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-10-02)

## [2026-10-01] feature/input-table
- **목적**: 입력 표 · 작업 영역 연결 (sageremy-plan T15, 네 번째 PR) · T15 완료 처리
- **변경 내용**: 입력 패널의 입력 표(같은 표 패널 클래스) · 빈 상태 안내 · Ghost 입력 초기화, 작업 영역 표 고르기 · 보이기 조건 · 실행 버튼 조건 · 생성 요청 행 번호와 검증 · 결과 반영 · 요약/합계 갱신 · 업무별 검색어/기준/체크 보존, Ghost 면 = 배경을 칠하는 조상 면, `SageLabel` Hint, 테스트 핸들러 확장 · 작업 영역 테스트 6건. T15 결과 · DEBT_LOG 2건 · 스크린샷
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-10-01)

## [2026-10-01] feature/result-table-controls
- **목적**: 결과 표 패널 안 컨트롤 (sageremy-plan T15, 세 번째 PR)
- **변경 내용**: `SageSearchBox`(기준 콤보 · 검색어 · 돋보기), `SageSelectionBar` + `SageSelectionCountLabel`, `SageSummaryBar`, `SageTableTotalBar`, 표 패널 띠 · 검색 영역 · 합계 막대 · `filterChanged` · `selectionChanged`, proxy가 필터 기준 보관, `SageStyle` Ghost · 아이콘 버튼 · 체크 상자 · 기준 콤보. 사용자 결정 2건(선택 해제 면 · 전체 선택 체크 상자). 테스트 18 + model 13
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-10-01)

## [2026-10-01] feature/result-table-panel
- **목적**: 결과 표 패널 · 그리기 · 결과 탭 연결 (sageremy-plan T15, 두 번째 PR)
- **변경 내용**: `SageResultTablePanel`(제목 + `QTableView`), `SageResultTableDelegate`(교대 행 · 선택 면 + 막대 · 가로선 · 체크 상자 · 강조 열 · 빈 값 흐림 · 마우스를 올린 행 `#F8F1E6`), `SageStyle` 헤더, 열 폭(SageSDI 규칙 — 좁으면 가로 스크롤, `model-view.md` 예외), 업무를 고를 때 열 설정 · 실행 결과로 행 채우기. 캡처 스크립트 결과 탭 단계. 사용자 결정 3건(hover 색 · 가로 스크롤 · 헤더/스크롤바 그대로). 스크린샷 `docs/screenshots/T15/`
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-10-01)

## [2026-09-29] feature/result-table-model
- **목적**: 결과 표 model · 필터 proxy (sageremy-plan T15, 첫 번째 PR)
- **변경 내용**: `SageResultTableModel`(핸들러 열 · 행, 첫 열 가운데, 첫 열 체크), `SageResultFilterProxyModel`(검색어 부분 일치 · 대소문자 무시, 필터 변경 시 체크 해제, 보이는 행 기준 체크 수 · 행 번호 · 복원 · 전체 선택). 테스트 12건. T15 결정 3건 · 확인한 사실 기록
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-09-29)

## [2026-09-29] feature/status-card
- **목적**: 상태 카드 · 시간 기반 진행 표시 · 폴더 열기 (sageremy-plan T14, 두 번째 PR)
- **변경 내용**: `SageStatusCard`(대기 · 처리 중 · 완료 · 실패, 진행 막대 `QProgressBar` + `SageStyle`), 입력 패널 진행 타이머(300ms · 3% · 95%), 작업 영역 결과 문구 · 사유 · 저장 경로, 「폴더 열기」(파일이면 든 폴더 — 사용자 결정), 경로 말줄임(파일 이름 유지). 테스트(카드 상태 · 픽셀 · 진행 · 결과 · 폴더 열기). CLAUDE.md에 C 드라이브 사용 금지 규칙. 스크린샷 `docs/screenshots/T14/`. T14 완료 처리
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-09-29)

## [2026-09-29] feature/workflow-controller
- **목적**: 업무 실행 흐름 — 실행 버튼 → 백그라운드 실행 → 결과 (sageremy-plan T14, 첫 번째 PR)
- **변경 내용**: core `SageWorkflowRunner`(payload 선택 키 규칙, 핸들러 없음 · 예외 → 오류 응답), ui `SageWorkflowController`(QtConcurrent + QFutureWatcher, 실행 중 재시작 거절, 결과 상태 보존/복원), 입력 카드 실행 버튼, 작업 영역 실행 흐름(입력 · 저장 폴더 검증, 결과 탭 전환, 생성 완료 안내, 실행 중 드롭 무시, 입력 표 업무 자동 불러오기). `SAGE_REQUEST_UNKNOWN` 값 변경 · `START_FAILED` 미이관. 테스트(payload · 오류 응답 · 컨트롤러 · 작업 영역 실행). 작업 파일 위치를 D 드라이브로 옮김
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-09-29)

## [2026-09-29] feature/input-panel
- **목적**: 입력 패널(입력 카드 · 파일/폴더 선택)과 창 어디든 파일 드롭 (sageremy-plan T13, 두 번째 PR)
- **변경 내용**: `SageWorkflowInputPanel`(카드 · 경로 칸 · 파일/폴더 창), 핸들러 `inputFileFilter()`(사용자 결정), `SageFileDropFilter`, 업무별 입력 경로 · 저장 폴더 보존, `SageStyle` 읽기 전용 입력칸 · 섹션 제목 · 탭 hover(사용자 결정), 콘텐츠 여백 수정. 테스트(입력 패널 · 경로 보존 · 드롭 세 곳 · 스타일). 규격을 SageSDI 코드로 확정. 스크린샷 `docs/screenshots/T13/`. T13 완료 처리
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-09-29)

## [2026-09-29] feature/workspace-tabs
- **목적**: 작업 영역 탭과 업무별 선택 탭 보존 (sageremy-plan T13, 첫 번째 PR)
- **변경 내용**: `SageWorkspacePanel`(핸들러 탭 → `QStackedWidget` 패널 교체, 업무별 선택 탭 저장 · 복원, 없는 업무는 입력 탭), 입력 · 결과 · 실행 기록 패널 자리, `SageStyle` 탭 그리기(같은 폭 · 좌우 16 · 인디케이터 — 사용자 결정), `SageSurface` `Header` → `Panel`, 창 연결. 테스트(탭 · 상태 · 그린 값). 스크린샷 스크립트의 로그인 버튼 위치에 탭 줄 반영
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-09-29)

## [2026-09-28] feature/login-dialog
- **목적**: SageSDI 로그인 · 비밀번호 변경 다이얼로그와 강제 변경 흐름을 옮기고 헤더 · 사이드바 요청에 연결 (sageremy-plan T10)
- **변경 내용**: `SageLoginDlg` · `SagePasswordChangeDlg`(서비스 호출은 QtConcurrent), `SageLineEdit` · `SageInlineMessage` · `FormLabel`, 입력칸 스타일(포커스 테두리 주 색 — 사용자 결정), 창 연결, 폰트 패밀리 상수 초기화 순서 버그 수정과 규칙, 조립 수준 로그인 흐름 테스트(실제 DB · PBKDF2), 스크린샷 워크플로에 로그인 창 확인. 규격을 SageSDI 코드로 확정. 스크린샷 `docs/screenshots/T10/`. T10 완료 처리
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-09-28)

## [2026-09-28] feature/header
- **목적**: SageSDI 헤더(업무 제목 · 분류 · 인증 표시 · 로그인/로그아웃)를 옮긴다 (sageremy-plan T12)
- **변경 내용**: `SageHeaderPanel` · `SageBadge`, `SageLabel` · `SageSurface` 변형 추가, 앱 팔레트 `Mid`, 사이드바 옆 세로 구분선, `SageAuthSession` → `QObject`(`authStateChanged`). 테스트(인증 표시 · 로그아웃 · 그린 값 · 창 배치). 헤더 규격을 SageSDI 코드로 확정(배지 알약 · 같은 색, 제목 19px). 스크린샷 `docs/screenshots/T12/`. T12 완료 처리
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-09-28)

## [2026-09-28] feature/sidebar
- **목적**: SageSDI 사이드바를 옮기고 메인 창의 첫 패널 배치를 시작 (sageremy-plan T11)
- **변경 내용**: `SageSidebarPanel` · `SageSidebarModel` · `SageSidebarDelegate` · `SageSurface` · `SageLabel`, `SageStyle` polish · 구분선, 등록부 `handlers()` · `registerHandler`, `SageMainWindow` 배치(초기 1280 × 800), `sage_ui` → `sage_core` 링크. 테스트(트리 구성 · 선택 처리 · 그린 값). 사이드바 규격을 SageSDI 코드로 확정, 스크린샷 `docs/screenshots/T11/`. T11 완료 처리
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-09-28)

## [2026-09-28] feature/frameless-dialog
- **목적**: 프레임리스 다이얼로그 기반과 메시지 상자, 시작 시 안내 연결 (sageremy-plan T09)
- **변경 내용**: `SageFramelessDlg` · `SageMessageBoxDlg` · `SageDialogCaptionBar` · `SageButton` · `SageIconEngine`, `SageStyle` 버튼 · 테두리 · 표준 아이콘, `main.cpp` 오류 · 초기 비밀번호 안내. 테스트(키 동작 · 크기 · 그린 색). `screenshots.yml` + `tools/dialog-capture`(세 OS 끌어서 이동 · Enter 확인). SageSDI 코드 대조로 `sageremy-ui` 규격 정정(확인형 제외 · Primary Regular · 캡션 14px SemiBold), 사용자 결정(버튼 hover · 포커스 없음, 본문 말줄임 없음), Linux 끌기 DEBT. T09 완료 처리
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-09-28)

## [2026-09-28] feature/style-foundation
- **목적**: 앱 전체의 모양을 한 곳에서 그리는 기반 — `SageStyle` · 팔레트 · 폰트 등록 · 역할 폰트 (sageremy-plan T08)
- **변경 내용**: `ui/style/` (`SageDesignDefine.h` · `SageStyleDefine.h` · `SageStyle` · `SageFontRegistry` · `SageFontCatalog`), 폰트 qrc(실행 파일 타깃), `main.cpp` 적용, `tests/ui/style/` 2개. `screenshots.yml` 추가, `font-metrics.yml`에 Linux xcb 추가(Linux 폰트 DEBT 해결). 규칙 3건(`setStyle` 예외 · `tests/ui/` · 값은 쓰는 주제에서), 규격 없는 상태 판정을 T09 · T10 · T11 · T13 · T15로 넘김. 스크린샷 `docs/screenshots/T08/`. T08 완료 처리
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-09-28)

## [2026-09-28] docs/sageremy-ui-skill
- **목적**: SageRemy UI 규격 스킬을 만든다 — 디자인 값 · 레이아웃 정책 · 폰트 · 변형 · SageStyle 범위 · 화면별 규격 (sageremy-plan T07)
- **변경 내용**: `.claude/skills/sageremy-ui/`(SKILL.md + design-values · style-scope · widgets · screens), `docs/decisions/sageremy-ui/` 분류표 3개(상수 477 · 컨트롤 25 · sagesdi-ui 분석). `style.md` 얇은 변형 서브클래스 예외, 다른 스킬의 미정 표현 제거, 결정 3건, T08 · T11 · T13 반영. T07 완료 처리
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-09-28)

## [2026-09-27] feature/app-bootstrap
- **목적**: SageSDI `InitInstance` · `ExitInstance`의 시작 · 종료 흐름을 `main.cpp`로 옮긴다 (sageremy-plan T06)
- **변경 내용**: `main.cpp` 조립(식별 정보 · 스키마 준비 · 서비스 · 초기 관리자 · 세션 · 종료 대기), 실패 시 `sage.app` 로그 + `EXIT_FAILURE`. 로그 규칙(`coding-rules`) · 결정 기록. 로컬 실행 확인 — DB 위치, 첫 실행 1.52초(Release), 실패 흉내 종료 코드 1. T06 완료 처리
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-09-27)

## [2026-09-27] feature/auth
- **목적**: SageSDI의 로그인 · 비밀번호 변경 · 초기 관리자 생성 · 세션을 옮긴다 (sageremy-plan T05)
- **변경 내용**: core `auth/` — `SageUserDto` · `SageUserRole` · `ISageUserRepository` · `ISagePasswordHasher` · `SageUserService` · `SageAuthSession`. infra — `SagePbkdf2PasswordHasher`(PBKDF2-HMAC-SHA256 600,000회, `Qt::Network` PRIVATE) · `SageUserRepository`(SageSDI 원문 SQL 4개). 테스트 5개. 결정 3건(해시 · 정책 · 범위), T10 · T12 반영, T05 완료 처리
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-09-27)

## [2026-09-27] docs/workflow-direct-merge
- **목적**: PR 없이 CI 통과 후 `develop`에 반영하는 실제 방식을 `git-workflow` 규칙으로 만든다
- **변경 내용**: `git-workflow` SKILL.md · `pr-and-release.md`에 develop 반영 절차 · 체크리스트 · 보호 원칙. UI 스크린샷 위치 `docs/screenshots/<주제 ID>/`(coding-design · T08 · T10). 리뷰 스킬 문구. 결정 기록 1건. DEBT 1건(Windows CI Qt 새 설치 간헐 실패)
- **PR 링크**: 없음
- **결과**: merged (develop, 2026-09-27)

## [2026-09-27] chore/ci-guards
- **목적**: PR 없이 머지할 때도 머지 전에 CI로 검증하고, 주석 금지 규칙을 도구로 검사한다
- **변경 내용**: `build.yml` · `font-metrics.yml`의 push 트리거를 모든 브랜치(`'**'`)로. 정적 분석 job에 주석 grep(`//` · `/*`, `://` 제외) 단계. `format-and-tools.md` 도구 표 갱신. 위반 검출 테스트: 주석 커밋이 "Check comments" 단계만 실패시킴 (실행 36318817652), 되돌린 뒤 36319310012 통과
- **PR 링크**: 없음 — `develop`에 직접 squash merge
- **결과**: merged (develop, 2026-09-27)

## [2026-09-27] feature/db-infra
- **목적**: SageSDI의 SQLite 연결 · 스키마 준비를 QtSql로 옮긴다 (sageremy-plan T04)
- **변경 내용**: `sage_infra` — `SageDbConfig`(기본 경로 = 앱 데이터 폴더 `sageremy.db`, busy timeout 5000ms) · `SageDbConnection`(고유 연결 이름 · 폴더 생성 · `PRAGMA foreign_keys` · RAII 정리) · `SageSchemaInitializer`(`SageUser`). 테스트 3개. 앱 식별 정보 · 레거시 마이그레이션 생략 결정 기록. `.clang-format` `FixNamespaceComments: false`와 T03 테스트의 namespace 주석 제거. T04 완료 처리
- **PR 링크**: 없음 — `develop`에 직접 squash merge
- **결과**: merged (develop, 2026-09-27)

## [2026-09-27] feature/workflow-core
- **목적**: SageSDI 워크플로 모델을 `sage_core`로 옮기고 Qt Test 기반을 만든다 (sageremy-plan T03)
- **변경 내용**: `sage_core` — 핸들러 인터페이스(`QJsonObject` · `QList` · `enum class`, 사이드바 라벨 · 분류 추가) · 탭 · 결과 표 타입 · 결과 행 · 응답 · 결과 변환 · 등록부 · 샘플 핸들러(요청 ID `sample-run`). `tests/` 기반과 테스트 4개(17건), 테스트 프리셋 6개, CI `ctest` 단계. 규칙 3건(인터페이스 기본 소멸자 · 테스트 추가 위치 · 테스트 데이터 리터럴). T03 완료 처리
- **PR 링크**: 없음 — 사용자 결정으로 `develop`에 직접 squash merge
- **결과**: merged (develop, 2026-09-27)

## [2026-09-27] chore/font-metrics-probe
- **목적**: SageSDI 번들 폰트가 세 OS의 Qt에서 어떤 이름 · 크기로 그려지는지 실측해 T07 레이아웃 정책의 근거를 만든다 (sageremy-plan T02)
- **변경 내용**: `coding-design`에 `tools/` · `SAGE_BUILD_TOOLS` 규칙. `SageRemy/resources/`에 폰트 6개 + OFL 라이선스 2개. 측정 도구 `tools/font-probe`(역할 11종 × 문자열 9개, 포인트 · 픽셀 크기). `font-metrics.yml`로 Windows · macOS 실제 플랫폼 + 3 OS offscreen 측정. 결과 — GDI식 폰트 이름은 환경마다 다른 폰트로 잡힘, macOS는 72 DPI라 포인트 크기로 약 25% 작고 픽셀 크기로는 ±4% 안. T02 완료 처리
- **PR 링크**: https://github.com/JakeKim4926/SageQt/pull/10
- **결과**: merged (develop, 2026-09-27)

## [2026-09-27] chore/static-analysis
- **목적**: 코딩 규칙을 CI가 검사하게 한다 (sageremy-plan T01)
- **변경 내용**: `.clang-format`(포맷 규칙 6개) · `.clang-tidy`(네이밍 · `NULL` · C 캐스트 · `explicit` · `override` · 멤버 함수 `const`) 추가. CI `static-analysis` job — clang-format 22.1.3, clang-tidy 22, clazy 1.17.1(LLVM 22 소스 빌드), 플랫폼 분기 · `auto` grep. 빌드 job 6개 경고 에러화. 위반 검출 테스트 5개로 각 검사가 실패하는 것을 확인. `format-and-tools.md` 도구 표 수정, `DEBT_LOG.md` 신설(2건), T01 완료 처리
- **PR 링크**: https://github.com/JakeKim4926/SageQt/pull/9
- **결과**: merged (develop, 2026-09-27)

## [2026-09-24] docs/plan-restructure
- **목적**: 개발 계획을 구현 가능한 주제 단위로 나누고, 진행 중인 주제의 지시서만 읽도록 계획 관리 구조를 바꿈
- **변경 내용**: `sageremy-plan`을 절차 + 진행 중인 주제 목록(T01~T19)으로 재작성, 주제별 구현 지시서 `references/Txx-*.md` 19개 작성(SageSDI 원본 사실을 값 · 경로 · 줄 번호까지 기록), 끝난 주제는 `docs/plans/done/`으로 옮기는 절차. `MIGRATION_PLAN.md`를 배경 · 결정 기록 문서로 재구성하고 `.rc`(UTF-16LE) 사실 정정. CLAUDE.md와 스킬 3곳이 새 구조를 가리키도록 갱신
- **PR 링크**: https://github.com/JakeKim4926/SageQt/pull/8
- **결과**: merged (develop, 2026-09-24)

## [2026-09-23] chore/ci-3os-build
- **목적**: "코드는 하나"를 CI가 커밋마다 세 OS에서 검증하게 함 (PR 0-4)
- **변경 내용**: GitHub Actions 매트릭스 6개(windows-2025 · macos-15 · ubuntu-24.04 × Debug · Release), Qt 6.11.2 설치, 외부 action 커밋 해시 고정. Windows 설치 실패 원인(Qt 6.11 Windows 저장소 구조 변경, aqtinstall 3.3.0 미지원)을 찾아 aqtinstall main 커밋 `076e165`로 고정. 6개 모두 통과, 경고 0
- **PR 링크**: https://github.com/JakeKim4926/SageQt/pull/7
- **결과**: merged (develop, 2026-09-23)

## [2026-09-23] chore/cmake-presets-3os
- **목적**: OS별 차이를 CMake 프리셋에 두기 위해 세 OS 프리셋을 갖춤 (PR 0-3)
- **변경 내용**: `macos-arm64` · `linux-x64` 기본 프리셋 추가(호스트 OS 조건), 프리셋 이름을 `<OS>-<아키텍처>-<구성>`으로 통일, 예시 파일 갱신. Windows 두 프리셋 빌드 경고 0, 예시 파일 동작 확인
- **PR 링크**: https://github.com/JakeKim4926/SageQt/pull/6
- **결과**: merged (develop, 2026-09-23)

## [2026-09-23] refactor/cmake-layer-targets
- **목적**: VS 템플릿 구조를 SageRemy 계층 타깃 구조로 교체 (PR 0-2)
- **변경 내용**: 템플릿 파일 4개 제거. CMake 3.22 · C++20 · Qt 6.11 정책 · 경고 수준 상향. `sage_define` · `sage_ui`(`SageMainWindow`) · 실행 파일, 타깃별 include 루트 격리, `main.cpp` 조립 지점. Windows Debug · Release 경고 0, 실행 확인, 격리 음성 테스트(링크 안 한 헤더 include 시 C1083) 확인
- **PR 링크**: https://github.com/JakeKim4926/SageQt/pull/5
- **결과**: merged (develop, 2026-09-23)

## [2026-09-23] chore/gitattributes
- **목적**: 줄 끝 규칙을 PC 설정이 아니라 저장소가 정하도록 고정 (PR 0-1, 리스크 #9)
- **변경 내용**: `.gitattributes`에 `* text=auto eol=lf` 추가. 저장소 안은 이미 LF라 내용 변경 없음, 적용 후 추적 파일 33개 모두 `i/lf w/lf`
- **PR 링크**: https://github.com/JakeKim4926/SageQt/pull/4
- **결과**: merged (develop, 2026-09-23)

## [2026-09-23] docs/step0-plan
- **목적**: 이관 Step 0 착수 전 계획 상세화와 결정 반영 (PR 0-0)
- **변경 내용**: `MIGRATION_PLAN.md`에 Step 0 작업 순서 · 완료 기준 · 범위 밖 기록, 결정 3건(계층 타깃은 소스가 생길 때 생성 / 경고 수준 상향 · CI에서만 에러 / `SageRemy.slnx` 유지) 반영. 컴파일 경고 규칙과 `.slnx` 예외를 스킬과 리뷰 점검 항목에 추가
- **PR 링크**: https://github.com/JakeKim4926/SageQt/pull/3
- **결과**: merged (develop, 2026-09-23)

## [2026-09-23] docs/skills-residue-cleanup
- **목적**: 스킬에 남은 SageSDI 사례 · 예시를 정리해 스킬을 SageRemy의 영구 규칙으로만 유지
- **변경 내용**: `coding-design` 참조 파일의 SageSDI 사례 · 비교 제거. `git-workflow` · `sageremy-plan` · `debt-log-guard` 예시를 SageRemy 기준으로 교체. SageRemy 규칙과 모순되던 예시 2건(PCH 경로, UTF-8 컴파일러 옵션) 교체. 규칙 변경 없음
- **PR 링크**: https://github.com/JakeKim4926/SageQt/pull/2
- **결과**: merged (develop, 2026-09-23)

## [2026-09-23] docs/sageremy-skills
- **목적**: SageSDI(MFC) 이관을 시작하기 전에 코드 규칙 · 프로젝트 목표 · 이관 계획을 확정 (Step -1)
- **변경 내용**: `CLAUDE.md`에 프로젝트 목표 추가. 스킬 6종 추가 — `coding-rules` · `coding-design` · `code-review-expert`는 Qt 6 기준으로 재작성, `git-workflow` · `sageremy-plan` · `debt-log-guard`는 이식, SKILL.md 300줄 이하 + `references/` 분리. `MIGRATION_PLAN.md` 추가 및 Step -1 완료 반영
- **PR 링크**: https://github.com/JakeKim4926/SageQt/pull/1
- **결과**: merged (develop, 2026-09-23)

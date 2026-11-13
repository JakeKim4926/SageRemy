# T21 — 매출 대시보드 (B안, 데모 데이터)

> 이 파일은 구현 지시서다. 위에서부터 순서대로 읽고 따른다.

## 목표
쇼핑몰 4곳(네이버 스마트스토어 · 쿠팡 윙 · CAFE24 자사몰 · 마켓컬리)의 매출 지표를 한 화면에서 비교하는 대시보드(B안)를 데모 데이터로 만든다. 기존 워크플로 구조(입력 → 실행 → 결과)는 모두 지운다. 실제 API 연결은 이 주제에 넣지 않는다.

## 시작 전에
1. 선행 주제: 없음. T20(규칙 위반 정리)은 PR2까지 끝난 상태에서 멈추고 이 주제를 먼저 한다 (사용자 결정 2026-10-07)
2. 스킬 로드: `coding-rules`(reference 다섯 파일 모두), `coding-design`, `sageremy-ui`, `git-workflow`, `code-review-expert`, `debt-log-guard`
   - 이 주제에 고유한 reference: `sageremy-ui/references/design-values.md`, `coding-design/references/ui-composition.md`, `coding-design/references/style.md`
3. 디자인 기준 — **아래 두 파일만** 기준으로 한다. 같은 프로젝트의 다른 파일(`… B.dc.html` · `… B v2.dc.html` · `DashboardScreen*.dc.html` · `… Review.dc.html`)은 이전 판이다
   - Claude Design 프로젝트 `68be620d-08d5-4599-9956-9481d5dc3a70`
   - `SageRemy Dashboard B v3.dc.html` — 화면 3a ~ 3f · 2b ~ 2k · 1a ~ 1k와 규격표 1 ~ 16
   - `DashboardScreenB3.dc.html` — 화면 컴포넌트. 데모 데이터 생성 · 표기 함수 · 상태 판정이 이 파일의 `<script>`에 있다
   - 기준 사본: 2026-10-09b 사본 `D:\ClaudeWork\SageRemy\design6-10-09b\` (저장소 밖, 규격 20 끝에 「8차」 두 줄 v3 :70 · :71 — 10-09a와 줄 번호 같음, 차이는 `diff-from-2026-10-09a.txt`). 그 이전 2026-10-09a 사본 `D:\ClaudeWork\SageRemy\design\2026-10-09a\` (저장소 밖, v3 새 규격 20 「7차 확인 사항」 — PR5 질문 3건과 「Claude Design에 알릴 것」 2건의 답). 2026-10-08f 사본과의 차이는 `D:\ClaudeWork\SageRemy\design\2026-10-09a\diff-from-2026-10-08f.txt` — 상태 표시줄 마크업(`DashboardScreenB3.dc.html` :392 — 좌우 여백 `padding:0 24px`, 글을 `text-overflow:ellipsis` span으로), `statusOf` 미제공 판정을 미연동 뒤로(:577 ~ :583), v3 규격 20(:62 ~ :71) · 규격 12 미연동(:301 「표 행만 — 상태 표시줄은 오른쪽 말줄임」) · 4c 빈 범위 문장 「hh:01부터」(:57). 규격 20의 답은 「10-09a :NNN」으로 적는다 — 10-09a `DashboardScreenB3.dc.html`은 10-08f와 줄 번호가 같고, `SageRemy Dashboard B v3.dc.html`은 규격 20(:62 ~ :71) 10줄이 늘어 10-08f :62 이후가 10줄 밀렸다. 그 이전 2026-10-08f 사본 `D:\ClaudeWork\SageRemy\design\2026-10-08f\` (저장소 밖, 규격 19 남은 질문 3건의 답 — 0시대 「현재」는 종료 목록 맨 앞, 빈 범위 문구는 그때 시각, 스크롤바 Qt 기본). 2026-10-08e 사본과의 차이는 `D:\ClaudeWork\SageRemy\design\2026-10-08f\diff-from-2026-10-08e.txt` — 4a 스크롤바 그림 14px(:128, 위치 표시용 근사), 빈 범위 문구 `subFor`(:690) · `statusText`(:809) · `emptyBody`(:891)의 시각을 `pad2(nowH)`로, 0시대 종료 목록 맨 앞 「현재」(:856), v3 4a 설명(:29) · 규격 19 스크롤바(:52) · 종료 목록(:53) · 길이 0(:57). 그 이전 2026-10-08e 사본 `D:\ClaudeWork\SageRemy\design\2026-10-08e\` (v3 새 화면 4a · 4b · 4c와 규격 19 「「오늘」 시각 팝업 — 모두 앱 쪽으로 맞춤」 추가 — PR4 질문 6건의 답, 2b는 4a로 옮김). 2026-10-08d 사본과의 차이는 `D:\ClaudeWork\SageRemy\design\2026-10-08e\diff-from-2026-10-08d.txt` — 시각 팝업 폭 334(최소값) · 라벨 28 · 콤보 100 · 목록 스크롤바(:112 ~ :128), 팝업이 열린 채 알약을 누르면 닫기만(:606 · :618 `selectPeriod`), 「오늘」 시각 범위(:641 ~ :656 `zeroRange` · `tN` · `todayBins` · `xLabels` · `tipTitles` · `rangeText`), 빈 범위 상태(:431 `BADGES.empty` · :666 · :690 `subFor` · :809 `statusText` · :889 · :890 `emptyTitle` · `emptyBody`), 종료 목록(:855 ~ :860 `endList` · `hourItems` · `sbH` · `sbTop`), 입력칸 글(:874 `rangeFieldText`), v3 규격 19(:50 ~ :59) · 규격 9(:262 · :264) · 규격표 3 네 행(:524 · :529 · :531 · :533). 그 이전 2026-10-08d 사본 `D:\ClaudeWork\SageRemy\design\2026-10-08d\` (v3 규격 18 「5차 확인 사항 — 모두 앱 쪽으로 맞춤」 추가 — PR3 질문 6건의 답). 2026-10-08c 사본(`D:\ClaudeWork\SageRemy\design\2026-10-08c\`, v3 규격 17에 「행 간격 (그림 수정)」 · 「막대를 숨겼을 때 안내 줄」 두 줄 추가)과의 차이는 `D:\ClaudeWork\SageRemy\design\2026-10-08d\diff-from-2026-10-08c.txt` — 범례 마커 색(`markerColor`), 빈 차트 바닥선(`hasAxes`) · X축 눈금(`withData.length === 0 ? []`), 모든 값 0(`allZero`), 마커 기준 `n <= 7`, 그림 영역 계산(322 · 251), v3 규격 18 · 규격 11 툴팁 높이 141. 2026-10-08c 사본과 2026-10-08b 사본(`D:\ClaudeWork\SageRemy\design\2026-10-08b\`, 4차 확인 답 — v3 규격 17)과의 차이는 `diff-from-2026-10-08b.txt` — 비교 카드 두 배치의 행 간격(space-evenly → 고정 간격 + 세로 가운데, 한 줄 배치 여백 · 간격 4), 한 줄 배치에서 막대를 숨기면 안내 줄도 숨김(`hasRefCompact`), v3 규격 17 · 규격표 3. 2026-10-08b 사본과 2026-10-08 사본(`D:\ClaudeWork\SageRemy\design\2026-10-08\`)과의 차이는 `diff-from-2026-10-08.txt` — 비교 카드 값 · 단위 · 값 칸 · 막대 숨김 · 판정식 · 기준선 안내 줄, 요약 칸 증감 칸, 2i 표 안내, v3 규격 5 · 규격 17 · 규격표 3. 그 이전 2026-10-08 사본과 2026-10-07 사본(`D:\ClaudeWork\SageRemy\design\`)의 차이는 비교 카드 「한 줄 배치」 하나뿐 (`diff-2026-10-07-to-08.txt`)
   - 줄 번호(:NNN)는 따로 적지 않으면 2026-10-07 사본 `DashboardScreenB3.dc.html` 기준이다 (`sageremy-ui` 문서의 :299 · :341도 같다). 2026-10-08 사본에서는 그 :266 ~ :290이 1줄, :291 ~ :845가 27줄, :846 이후가 28줄 뒤로 밀렸다. 4차(한 줄 배치) 값은 「10-08 :NNN」, 4차 확인 답은 「10-08b :NNN」, 규격 17 추가 답은 「10-08c :NNN」으로 적는다. 10-08c `DashboardScreenB3.dc.html`은 10-08b와 줄 번호가 같고, `SageRemy Dashboard B v3.dc.html`은 :116 · :117 두 줄이 늘어 그 뒤가 2줄 밀렸다. 규격 18 답은 「10-08d :NNN」으로 적는다. 10-08d `DashboardScreenB3.dc.html`은 10-08c의 :214 ~ :702가 2줄, :704 이후가 3줄 뒤로 밀렸고(:213 바닥선 · :703 `bstep`처럼 줄 번호가 1:1로 대응하지 않는 줄이 있다 — 내용이 바뀐 줄 전체는 diff-from-2026-10-08c.txt), `SageRemy Dashboard B v3.dc.html`은 규격 18(:120 ~ :130) 11줄이 늘어 10-08c :120 이후가 11줄 밀렸다. 규격 19 남은 질문의 답은 「10-08f :NNN」으로 적는다 — 10-08f `SageRemy Dashboard B v3.dc.html`은 10-08e와 줄 번호가 같고, `DashboardScreenB3.dc.html`은 :856 한 줄이 늘어 10-08e :856 이후가 1줄 밀렸다. 규격 19 답은 「10-08e :NNN」으로 적는다 — 10-08e `SageRemy Dashboard B v3.dc.html`은 4차 절(:20 ~ :63)이 맨 앞에 들어가고 2b 화면이 빠졌으며, `DashboardScreenB3.dc.html`은 시각 팝업 마크업 · 스크립트가 늘어 10-08d :112 이후가 줄마다 다르게 밀렸다(바뀐 줄 전체는 diff-from-2026-10-08d.txt)
   - 읽는 방법: `DesignSync` `get_file` (사용자가 `/design-login`을 해 둔 상태여야 한다)
4. 결정 대기
   - [확정] core · infra 파일 배치, `.ini` 데모 항목 이름, 요약 칸 숫자 넘침 — *결정 기록*의 *PR1 착수 때 확정한 것*으로 옮겼다
   - ui 위젯 · 패널 · 컨트롤러 배치 — 그 PR(PR2 ~ PR5) 착수 때 `coding-design`으로 안을 만들어 승인받는다
5. 재확인할 사실 — 착수 시 다시 확인한다
   - 디자인 파일이 그 뒤로 바뀌지 않았는지 (`list_files` · 파일 수정 여부)
   - 아래 *디자인 기존 값*의 상수가 코드에 그대로 있는지 (grep)

## 결정 기록

### B안을 고른 이유 (Claude Design `SageRemy Dashboard Review.dc.html` 8번 표, 2026-10-07)
A안 = 쇼핑몰별 2×2 카드(카드마다 자기 축), B안 = 같은 축 차트 + 비교 막대 + 상세 표.

| 기준 | A안 | B안 |
|---|---|---|
| 한눈에 읽기 | 강함. 몰마다 숫자 · 증감 · 추이 · 상태가 한 칸에 모임 | 보통. 숫자는 바로 읽히지만 선 4개가 겹쳐 개별 몰의 모양은 덜 보임 |
| 쇼핑몰 간 비교 | 약함. 카드마다 축이 달라 11배 차이 나는 몰도 그래프 높이가 비슷해 보임 | 강함. 같은 축 · 막대 · 비중 · 순위로 규모 차이가 그대로 보임. 작은 몰의 추이는 바닥에 붙음 |
| 작은 창 (1280 × 800) | 2×2 유지, 차트만 낮아짐(139 → 109) | 차트만 낮아짐(271 → 211), 표 4행 그대로 |
| 상태 표시 | 카드 하나가 통째로 상태 화면이 되어 가장 분명함 | 요약 칸 배지 · 범례 · 표 상태 열 세 곳에 나뉨 |
| 구현 난이도 | 낮음 | 중간. 다중 시리즈 차트 + 막대 카드 + 표 모델 · delegate |

결론: 이 화면의 목적이 「4곳 비교」이므로 같은 축 · 같은 표인 B안. A안의 장점(몰별 상태를 한 칸에서 읽기)은 B안 요약 줄의 칸별 상태 배지로 가져왔다. A안 카드는 나중에 「쇼핑몰 상세」 화면이 생기면 그쪽에 쓴다.

### 사용자 결정 (2026-10-07)
- 기존 워크플로 구조 전체 삭제: `core/workflow`, 워크플로 패널 · 컨트롤러 · 결과 · 기록 모델, 관련 테스트. 재사용하는 위젯(`SageTableView` · `SageTableTotalBar` · `SageFilterPillBar` · `SageBadge` · `SageButton` 등)은 남긴다
- 데이터: 앱 시작 때 한 번 + 새로고침 버튼으로만 받는다. 자동 주기 없음. 몰별 「다시 시도」 · 「연동 설정」 버튼 없음
- 지표를 바꾸면 받은 데이터로 다시 계산, 기간을 바꾸면 진행 중 요청을 모두 취소하고 다시 받는다
- 상태 판정: 미연동 = `.ini`에 연동 정보 없음(요청 안 함) / 불러오는 중 = 요청 진행 중 / 연동 오류 = 마지막 요청 실패 / 미제공 = 그 몰 API에 해당 지표 없음(지표 단위, 몰 요청은 함)
- 데모: `.ini`에 몰별 데모 상태를 적어 그대로 보여 준다
- `.ini`: `QSettings` IniFormat, 파일 `sageremy.ini`, 위치 `QStandardPaths::AppDataLocation`(DB와 같은 폴더). 저장소에는 예시 파일만 두고 실제 파일은 git에 넣지 않는다. 쓰면 주석이 사라지므로 예시 파일에 주석을 넣지 않는다
- 마지막 성공 시각은 몰 섹션에 `last_success=` 한 줄로 저장한다
- 「오늘」은 시각(1시간 단위) 선택, 「직접 지정」은 날짜만. 직접 지정 최대 기간은 시작일 · 종료일 포함 365일(윤년 2월 29일이 끼면 366일), 미래 날짜 불가
- 「직접 지정」 알약을 누르면 팝업이 자동으로 열리고 직전 기간이 미리 선택된다. 취소하면 직전 알약 · 직전 기간으로 돌아가고 다시 받지 않는다
- 차트 툴팁 있음. 표 행 선택 없음(마우스 올림 색만)
- ~~앱을 시작하면 로그인 창부터 띄운다. 로그인 창 취소 = 앱 종료, 헤더 로그아웃 = 로그인 창을 다시 띄움. 로그인하지 않은 대시보드 화면은 없다~~ → **대체됨 (사용자 결정 2026-11-09 두 번째): 로그인 화면 · 기능만 뺀다, 코드는 남긴다.** 「나중에 다시 넣을 수도 있으니 화면이랑 기능만 빼 놓는다.」 앱은 로그인 없이 바로 대시보드를 연다. 헤더 오른쪽(사용자 라벨 · 역할 배지 · 로그인/로그아웃 버튼)은 비워 두고, 사이드바 「기타」의 「비밀번호 변경」도 뺀다. 인증 core · PBKDF2 · `infra/db` · 로그인 · 비밀번호 변경 창과 그 단위 테스트는 쓰는 곳 없이 남기고, 앱은 시작 때 DB를 열지 않는다. 같은 날 앞선 결정 「아이디 · 비밀번호 로그인 기능을 모두 없앤다」(코드 삭제)를 대체한다. 워크플로 삭제(PR7)를 먼저 하고 그다음 로그인 제거(PR6)
- 차트는 `QPainter`로 직접 그린다 (Qt Charts 사용 안 함)
- 데모 데이터: 기준일 − 60일보다 앞 날짜는 추세 항을 61일 구간 맨 앞 날(i = 0)의 값 `1 + trend × (0 − 30)`으로 고정한다. 요일 효과 · 난수 흔들림은 그대로, 61일 구간 숫자는 바뀌지 않는다 (값이 음수가 되지 않게)
- `.ini`에 `demo_state` 키가 없거나, 모르는 값이거나, 파일 자체가 없으면 그 몰은 미연동이다 (「미연동 = `.ini`에 연동 정보 없음」과 맞춤)
- 전환율 축 눈금은 최소 소수 1자리, 정확히 표현하려면 그 이상 (「2.0%」 「1.5%」 「1.25%」, 0 눈금은 「0」). 금액(억/만) · 인원 축은 정확한 자리만큼 그대로

### PR1 착수 때 확정한 것
- 파일 배치 — core: `core/core/dashboard/`(몰 · 지표 · 기간 · 단위 타입, 데이터 소스 · 설정 경계 인터페이스, 기간 · 집계 · 표기), infra: `infra/infra/mall/`(`.ini` 읽기 · 쓰기, 데모 데이터 소스). `coding-design` 폴더 구조도에 반영
- `.ini` 데모 항목 이름 — 몰 섹션 `[naver]` `[coupang]` `[cafe24]` `[kurly]`에 `demo_state=normal|loading|error|unlinked`, `last_success=` (연동 정보 항목 이름은 범위 밖)
- 요약 칸 숫자 넘침 — 금액을 전체 자리로 쓰므로 디자인 2k의 1단계(「123.5억」)를 쓸 수 없다. 사용자 결정(2026-10-07): 우선 17px 대체까지만 구현하고, 스크린샷에서 잘리면 그때 사용자에게 묻는다

### PR1 구현 결정
- `last_success`는 ISO 8601(`Qt::ISODate`)로 읽고 쓴다 (`SageMallSettingsRepository`)
- 데모 소스는 취소 여부를 50ms(`SAGE_DEMO_CANCEL_POLL_MS`)마다 확인한다
- `ISageMallSalesSource::fetchMallSales`는 `std::stop_token` 대신 취소 확인 함수(`std::function<bool()>`)를 받는다 — macOS Apple clang의 libc++에서 `std::stop_token`이 실험 기능이다
- 데모 61일 구간보다 앞 날짜는 별도 seed(몰 seed + 1000, `SAGE_DEMO_HISTORY_SEED_OFFSET`)로 만든다. 가장 앞 날짜는 직접 지정 최대 기간과 그 비교 기간을 합친 기준일 − 731일(윤년 2월 29일이 끼는 366일 기간)이다 (테스트 `historyDaysStayPositiveForTwoYears`)

### 화면 대조 뒤 사용자 결정 (2026-10-08, 디자인 4차)
1. 숫자 고정폭 — 앱 전체. `SageFontCatalog`가 만드는 모든 글꼴에 Pretendard `tnum`을 켠다 (디자인 :20 `font-variant-numeric:tabular-nums`, `QFont::setFeature`)
2. 비교 카드 폭 — `SAGE_COMPARE_CARD_WIDTH` 320은 안쪽 폭, 바깥 322 (디자인 :261 `width:320px` content-box + 테두리 1). 본문 288 = 320 − 16 × 2, 막대는 카드 왼쪽 테두리 기준 x 17에서 시작
3. 표 헤더 아래선 — 앱 전체 표. 헤더 높이 36 안의 마지막 줄 1px #E4DFD7 (`SAGE_COLOR_LIST_HEADER_BORDER`, 디자인 :299)
4. 상세 표 251 — 합계 줄 위 테두리가 마지막 행 아래선과 겹친다 (디자인 :341 `margin-top:-1px`)
5. 비교 카드 한 줄 배치 (4차, 10-08 :266-317 · :873) — 판정식 · 값 칸은 아래 *Claude Design 답* 4 · 5로 바뀌었다
6. 요약 줄 금액 — v3 규격 5(10-08b)는 요약 줄을 아직 억/만 축약(「5억 7,821만」)으로 적지만, 사용자 결정(2026-10-07, 어디서나 전체 자리)을 유지한다. 비교 카드 · 표는 규격 5(10-08b)도 전체 자리다

### Claude Design 답 (2026-10-08 규격 17)
v3 규격 17 「4차 확인 사항」(10-08b `SageRemy Dashboard B v3.dc.html` :108-115)이 2026-10-08에 물은 여섯 항목의 답이다.
1. 2i 요약 칸 들여쓰기 — 의도가 아니었다. 증감이 없으면 증감 칸을 그리지 않는다(10-08b :164-166 `hasTotalDelta`). 반영: 앱은 이미 들여쓰기 없음 — 바꿀 것 없음
2. 2i 표 제목 줄 안내 — 규격 13대로 지운다. 「금액은 원 단위 전체 표기」도 지움(10-08b :886 `tableNote`). 반영: 앱은 이미 지움(`SageMallSalesTableModel`) — 바꿀 것 없음
3. 기준선 안내 줄 — 일반 · 한 줄 배치 모두 높이 16(`SAGE_COMPARE_REF_ROW_HEIGHT`, 10-08b :291 · :321 `height:16px`), 위 행과 간격 8. 반영: 높이 16을 두 배치에 적용(`SAGE_COMPARE_REF_NOTE_HEIGHT`를 이 이름으로 합침, 글꼴 높이로 정하던 `referenceLegendHeight` 삭제). 위 행과 간격은 10-08c에서 일반 8 · 한 줄 4로 바뀌었다(10-08c v3 :112) — 배치는 아래 *Claude Design 답 (2026-10-08 규격 17 추가)* 1
4. 비교 카드 값 — 전체 자리, 단위는 행에서 빼고 제목 줄 「{기간} · {합계|기간 평균} · 단위 {원|명|%}」(10-08b :762 `value` · :883 `periodShort`). 두 배치가 같은 `r.value`를 쓴다(10-08b :275 · :313). 한 줄 배치 값 칸 = 네 줄 공통 폭 = 가장 넓은 값, 최소 64, 오른쪽 정렬, 자르지 않음. 막대 칸 = 288 − 12 − 이름 칸 − 값 칸 − 8 × 3, 40 미만이면 네 줄 모두 막대를 숨기고 빈 칸(10-08b :757-758 · :302-313). 반영: 행 값 `SageSalesFormatter::formatNumber`(전환율 「4.09」), 제목 줄 `SAGE_UI_SALES_UNIT_NOTE_FORMAT`, `SAGE_COMPARE_VALUE_WIDTH` 104 → 64, `SageMallCompareCard::compactBarWidth` · `canShowCompactBars` · `hasCompactBars`. 값 칸 폭은 디자인 `textW × 1.04`(추정)가 아니라 `QFontMetrics`로 잰다. 기준선 안내 문구는 전체 자리 + 단위(전환율은 「3.18%」, 그 밖은 「 원」 · 「 명」, 10-08b :884) — 앱은 이미 같음. 디자인 스크립트 :758은 이름 칸 84 고정으로 막대 폭을 계산하지만, 앱은 규격 17 글(가장 긴 이름이 84보다 넓으면 네 줄 모두 늘어남)과 마크업(이름 min-width:84px, 막대 flex:1)대로 실제 이름 칸 폭을 쓴다 — 지금 네 몰 이름은 84 안이라 결과가 같다
5. 판정식의 + 8 — 근거 없는 여유값이었다. 「행 사이 최소 간격 8 × 3」으로 바꿈: 안쪽 높이(위아래 여백 12 제외) ≥ 4 × 34 + 3 × 8 = 160, 기준선이 있으면 + 8 + 16 = 184 (10-08b :882). 반영: `SAGE_COMPARE_ROW_GAP` = 8(행 사이 최소 간격 — 10-08c에서 고정 간격으로 바뀜, 아래 *규격 17 추가* 1), `SAGE_COMPARE_NORMAL_MIN_SPARE` 삭제. 기존 `SAGE_COMPARE_ROW_GAP` 6(일반 배치 제목 줄 · 막대 사이, :268 `gap:6px`)은 `SAGE_COMPARE_TITLE_BAR_GAP`으로 이름을 옮겼다
6. 이름 칸 84 — 최소값, 네 줄 공통 폭 = 가장 긴 이름(10-08b :300 `min-width:84px`, HTML 말줄임 삭제). 반영: 앱은 이미 같음(`compactNameWidth`)

### Claude Design 답 (2026-10-08 규격 17 추가)
위 답 뒤에 남은 두 질문(행 간격과 그림의 차이, 막대를 숨긴 한 줄 배치의 안내 줄)을 2026-10-08에 물었고, v3 규격 17에 추가된 두 줄(10-08c `SageRemy Dashboard B v3.dc.html` :116 · :117)이 그 답이다.
1. 행 간격 (그림 수정) — space-evenly를 버리고 고정 간격 + 세로 가운데(10-08c :269 · :296 `justify-content:center`). 일반 배치: 행 사이 · 기준선 안내 줄 위 8 고정(:269 `gap:8px`), 여백 12/16 그대로, 남는 높이는 위아래로 똑같이 — 판정 경계(안쪽 160, 기준선 있으면 184)에서 위아래 여유 0. 한 줄 배치: 8을 지키면 4 × 20 + 3 × 8 + 8 + 16 = 128이 필요해 최소 창(안쪽 104)에서 넘치므로 행 사이 · 기준선 줄 위 4, 위아래 여백 4(:296 `padding:4px 16px;gap:4px`) — 4 × 20 + 3 × 4 + 4 + 16 = 112 = 본문 120 − 4 × 2로 정확히 들어간다. 기준선이 없는 지표는 92라 가운데에 놓인다. 판정식(160 / 184)은 그대로(:882). 반영: `SageMallCompareCard::itemRects` — 묶음 높이 = 항목 높이 합 + 간격 × (항목 수 − 1), 남는 높이 ÷ 2(올림)를 위에 둔다(홀수면 남는 1px는 위 — 디자인 Chrome 렌더와 같게, 사용자 결정 2026-10-08). `SAGE_COMPARE_ROW_GAP` 8을 최소값에서 고정으로, 새 상수 `SAGE_COMPARE_COMPACT_ROW_GAP` 4 · `SAGE_COMPARE_COMPACT_PAD_V` 4, 쓰이지 않게 된 `SAGE_COMPARE_COMPACT_PAD_Y` 8 · `SAGE_SPACE_EVENLY_EXTRA_GAPS` 삭제. 묶음이 안쪽보다 클 때 — 디자인(:269 · :296 `justify-content:center`, CSS 기본 동작)은 가운데를 기준으로 위아래로 똑같이 넘치고, 앱은 기존 처리대로 안쪽 위에 붙여 그리고 본문 밖은 자른다(`paintEvent`의 `setClipRect(bodyRect())`) — 디자인과 다르다. 판정상 일반 배치에서는 생기지 않고, 한 줄 배치도 최소 창 본문 120에서 112로 맞아 지금 창 크기 안에서는 생기지 않는다(리뷰 2026-10-08 확인). 사용자 결정(2026-10-08): 지금처럼 둔다 — 생기지 않는 상황이고, 잘린다면 1위 행부터 보이는 쪽이 낫다
2. 막대를 숨겼을 때 안내 줄 — 함께 숨긴다. 세로선이 없는데 「세로선 = …」만 남으면 가리킬 대상이 없고, 전체 값은 요약 줄 첫 칸에 있다(10-08c :320 · :883 `hasRefCompact = hasRef && cBarW >= 40`). 일반 배치 안내 줄은 그대로. 반영: `SageMallCompareCard::hasReferenceLegend`(기준선 있음 && (일반 배치 || 한 줄 배치 막대 보임)) — `itemRects`가 이것으로 안내 줄 칸을 넣는다. 판정식은 `hasRef`를 그대로 쓴다(:882 `rankCompact`)

### Claude Design 답 (2026-10-08 규격 18) — 6건 모두 앱과 같음
PR3에서 디자인 원문끼리 어긋나 물은 6건(10-08c 기준)의 답이 v3 규격 18 「5차 확인 사항 — 모두 앱 쪽으로 맞춤」(10-08d `SageRemy Dashboard B v3.dc.html` :120 ~ :130)이다. 6건 모두 디자인이 앱 처리 쪽으로 고쳐져 앱 코드는 바꾸지 않는다. 줄 번호는 10-08d 사본 — 규격 = `SageRemy Dashboard B v3.dc.html`, 스크립트 · 마크업 = `DashboardScreenB3.dc.html`.
1. 마커를 모든 점에 그리는 기준 — 7칸 이하. 그림의 15칸 기준이 잘못이었고 「오늘」(최대 24칸)은 끝점만 (v3 :123, 스크립트 :716 `dense = n <= 7`, 규격표 3 v3 :478 · 1h v3 :349는 그대로). 앱: `SAGE_SALES_CHART_ALL_MARKERS_MAX_POINTS` 7 · `SageSalesTrendChart::hasAllMarkers` — 바꿀 것 없음 (테스트 `markersCoverAllPointsUpToSevenBins`)
2. 빈 차트의 축 (2d · 2i) — 축 없음. 바닥선 · X축 날짜 · Y축 모두 그리지 않고 가운데 안내만 (v3 :124, 마크업 :213 ~ :215 바닥선 `sc-if hasAxes` · 스크립트 :871 `hasAxes: withData.length > 0`, :715 `xTicks = withData.length === 0 ? [] : …`, :710 Y 눈금 `if (withData.length)`). 앱: 빈 상태는 `drawEmptyState`만 그린다 — 바꿀 것 없음 (테스트 `firstLoadShowsProgressWithoutAxes` · `noNormalMallShowsEmptyMessage` — Y · X 눈금 0개, 바닥선 · 눈금선 #DCD6CD 픽셀 없음)
3. 정상 아닌 몰의 범례 — 마커 #B4ABA0, 범례 선 #DCD6CD(규격 2대로), 그림을 고침 (v3 :125, 마크업 :203 마커를 `l.markerColor`로 채움 · 스크립트 :732 `markerColor` = 정상 아닌 몰 `OFF`). 앱: `SageSalesTrendCard::legendItem`의 `m_markerColor` = `SAGE_COLOR_SERIES_INACTIVE`, `m_lineColor` = `SAGE_COLOR_LEGEND_LINE_INACTIVE` — 바꿀 것 없음
4. 그림 영역 — 실제 카드 크기 기준. 비교 카드 테두리 포함 322, 표 251 → 차트 그림 폭 = 콘텐츠 폭 − 16 − 322 − 2, 높이 = 콘텐츠 높이 − 32 − 16 − 96 − 16 − 16 − 251 − 2 − 38(최소 창에서 121) (v3 :126, 스크립트 :700 · :701). 앱: 실제 위젯 크기(`width()` · `height()`)로 계산 — 바꿀 것 없음 (테스트 `tooltipOverflowsCardInMinimumWindow` 최소 창 차트 620 × 121)
5. 툴팁 높이 — 141(테두리 포함), 규격 11을 고침 (v3 :127 · 규격 11 v3 :252 「높이 141(여백 24 + 날짜 줄 18 + 구분선 17 + 몰 줄 20 × 4 + 테두리 2)」). 앱: 141 — 바꿀 것 없음 (테스트 `tooltipListsMallsByValueAndStatesLast` 220 × 141)
6. 모든 값이 0 — Y축 눈금 「0」 하나, 점은 바닥선 위, 위쪽 격자는 그리지 않음 (v3 :128, 스크립트 :705 `allZero = bmax <= 0` · :706 `btop = allZero ? 1 : …` · :710 `g <= (allZero ? 0 : btop + 1e-9)`). 데이터가 있으므로 바닥선 · X축 눈금 · 날짜는 그린다(:871 `hasAxes` · :715). 앱: `rebuildAxis`가 눈금 0 하나(`m_axisTop` 0), `valueY`가 그림 영역 바닥을 돌려준다 — 바꿀 것 없음 (테스트 `allZeroValuesKeepOnlyZeroTick`)

### PR5 착수 때 확정한 것 (사용자 승인 2026-10-08)
- 데모 기준일 = 요청할 때마다 그날 날짜. `SageDemoMallSalesSource`는 생성자에서 기준일 대신 현재 시각 함수를 받고, `fetchMallSales`가 요청마다 그 날짜로 기준일 뒤 검사와 데이터 생성을 함께 한다(`demoSalesAt`). 컨트롤러는 `fetchMallSales`만 부르므로 PR1 리뷰 S1(기준일 뒤 날짜 검사를 `demoSales` 안으로)은 해당 없음
- 컨트롤러 배치 — `ui/ui/dashboard/SageDashboardController`(ui/workflow 컨트롤러와 같은 성격), `main.cpp`가 만들고 메인 창 · 대시보드 패널에 참조로 넘긴다. 종료 시 `main.cpp`가 `cancelRequests` 뒤 `QThreadPool::waitForDone`

### 화면 대조 뒤 사용자 결정 (2026-10-08, PR4) — 디자인대로, 앱 전체
줄 번호는 10-08d `DashboardScreenB3.dc.html`.
1. 알약 폭 = 글자 폭 + 여백 12 × 2 + 테두리 1 × 2 (:55 · :58 `box-sizing:border-box;padding:0 12px;border:1px`). 이전 앱은 테두리를 빠뜨려 알약마다 2px 좁았다 (메인 세션 측정: 디자인 47 · 67 · 75, 앱 44 · 64 · 71). 반영: `SageFilterPillBar::pillRects`, 테스트 `SageFilterPillBarTest`
2. 콤보 입력칸 — 높이 32, 면 #F8F6F1, 테두리 #DCD6CD(목록이 열리면 #9A6B3F), 글자 왼쪽 정렬 · 테두리 + 여백 10, 화살표 9 × 6을 오른쪽 여백 10 안쪽 · 세로 가운데 (:117 · :121). 반영: `SageStyle::drawComboBox` · `comboArrowRect` · `CE_ComboBoxLabel` · `CT_ComboBox`, `SAGE_COMBO_FIELD_PAD_X`, 테스트 `SageComboItemDelegateTest::comboField*`. `SageSearchBox` 안 콤보도 같은 모양이 된다 — 그 콤보의 픽셀을 보는 테스트는 없다
3. 콤보 목록 글자 13px = 목록 역할 `List` (:124 `font-size:13px`). 반영: `SageStyle::drawComboMenuItem` · `SageComboItemDelegate::sizeHint`, 테스트 `listItemTextUsesListFont`
4. Primary 버튼 비활성 글자 #FFFFFF (:106 면 #DCD6CD · `color:#FFFFFF`). 반영: `SageStyle::pushButtonTextColor`, 테스트 `SageStyleTest::disabledPrimaryButtonDrawsWhiteText`

### Claude Design 답 (2026-10-08 규격 19) — 6건 모두 앱 쪽으로 맞춤
PR4에서 물은 6건(10-08d 기준)의 답이 v3 규격 19 「「오늘」 시각 팝업 — 모두 앱 쪽으로 맞춤」(10-08e `SageRemy Dashboard B v3.dc.html` :50 ~ :59)과 새 화면 4a · 4b · 4c(:28 · :34 · :40)다. 줄 번호는 10-08e 사본 — 규격 = `SageRemy Dashboard B v3.dc.html`, 스크립트 · 마크업 = `DashboardScreenB3.dc.html`. 반영 브랜치 `fix/t21-today-range-design`.
1. 콤보 목록 스크롤 위치 · 스크롤바 — Qt 기본. 열 때 선택 항목이 보이도록 스크롤해 「현재」가 맨 아래 줄, 스크롤바를 숨기지 않는다. 2b의 「5번째 줄 · 스크롤바 없음」은 근거 없는 그림이었다 (v3 :52, 규격표 3 :533 「넘치면 Qt 기본 스크롤바」, 4a 스크립트 :858 `top7 = … selIdx − 6`). 반영: 앱은 이미 같음 — 바꿀 것 없음. 4a 마크업(:128)은 8px 스크롤바(바탕 #F2EEE7 · 막대 #C9BFB1)를 그리지만 앱은 Qt Fusion 14px 그대로다. 스크롤바 모양 — 답 받음 (2026-10-08f): Qt 기본, 스크롤바 폭 · 색 포함. 그림의 14px 막대(10-08f :128)는 위치 표시용 근사 (10-08f v3 :52, 4a 설명 :29). 앱은 Fusion 그대로 — 바꿀 것 없음
2. 종료 목록 — 01:00 ~ 23:00, 「현재 hh:mm」을 현재 시(hh:00) 바로 뒤에, 그 뒤 항목은 막힘(#B4ABA0), 24:00 없음. 시작 이하 시각도 막힘. 시작 목록은 00:00 ~ 23:00, 현재 시 뒤는 막힘 (v3 :53 · :55, 스크립트 :856 `endList` — `blocked: h > nowH || … || h <= tS`, 「현재」는 막히지 않음). 정각(분 0)에는 「hh:00」과 「현재 hh:00」이 둘 다 들어간다(:856 — 사용자 승인 2026-10-08, PR4 리뷰의 「중복 제거」를 디자인대로 되돌림). 반영: `SageHourRangePopup::fillEndCombo`, 테스트 `SageSalesPeriodBarTest::hourPopupEndListFollowsDesign`(이전 `hourPopupListsEachTimeOnce`)
   - 0시대 「현재」 — 답 받음 (2026-10-08f): 현재가 0시대(00:00 ~ 00:59)면 「현재 00:mm」을 종료 목록 맨 앞에 둔다(앱과 같음, 10-08f v3 :53 · 스크립트 :856 `if (nowH === 0) endList.push(…)`). 반영: 앱은 이미 같음 — 바꿀 것 없음
3. 라벨 폭 — 28(`SAGE_POPUP_LABEL_WIDTH`), 그림의 24를 고쳤다 (v3 :54, 마크업 :116 · :119). 반영: 앱은 이미 같음 — 바꿀 것 없음
4. 시작 ≥ 종료 · 입력칸 · 캡션 — 막지 않는다. 시작을 종료 이후로 바꾸면 종료를 「시작 + 1시간」(현재보다 늦으면 「현재」)으로 맞춘다. 입력칸 · 캡션 기본 「00:00 ~ 현재 14:32」 · 「비교: 어제 00:00 ~ 14:32」, 고른 뒤 「09:00 ~ 13:00」 · 「비교: 어제 09:00 ~ 13:00」(4b), 종료가 현재면 「09:00 ~ 현재 14:32」. 차트 X축 · 툴팁 · 값도 고른 시각부터 (v3 :55 · :56, 스크립트 :643 `todayBins` — 종료가 정각이면 `hourBins(…, tE − 1, 1)`로 그 시각 전까지 온전한 시간만, :651 `xLabels` · :652 `tipTitles` · :656 `rangeText` · :874 `rangeFieldText`). 반영: `SageSalesPeriodRange::fromTodayHours` · `isEndCurrentTime`(정각 종료와 「현재」 종료를 구분 — 현재 14:00이면 둘의 칸 수가 14 · 15로 다르다), `SageDemoMallSalesSource` 시간 칸, `SageSalesFormatter::periodFieldText`, `SageHourRangePopup`의 시작 콤보 변경 → 종료 자동 맞춤 · `rangeAccepted`의 「현재」 여부, `SageSalesPeriodBar`
   - 길이 0 범위(4c) — 「오늘」 · 종료가 현재 · 시작 = 현재 시 · 현재 분 0 (스크립트 :641 `zeroRange`). 요청하지 않고, 연동된 몰은 「범위 없음」 배지(:431 `BADGES.empty` — 면 #FFFFFF · 테두리 #DCD6CD · 글자 #6E655B, :666), 몰 설명 「00:00 ~ 00:00 · 요청 안 함」(:690), 차트는 빈 상태(축 없음) 「선택한 범위가 비어 있습니다」 · 「00:00 ~ 00:00 — 00:01부터 값이 표시됩니다」(:889 · :890), 캡션 「선택한 범위가 비어 있습니다」(:656), 미연동 몰은 그대로 미연동 (v3 :57). 반영: `SageSalesPeriodRange::isEmpty`, `SageMallSalesState::EmptyRange` · `SageBadge::SageBadgeVariant::EmptyRange`, `SageSalesTrendChart::emptyTitle` · `emptyBody`, `SageSalesFormatter::periodCaption`. 요청하지 않기와 상태 표시줄 「오늘 00:00 ~ 00:00 · 범위가 비어 있어 요청하지 않음」(:809)은 PR5 (10-08f에서 문구의 시각이 그때 시각으로 바뀜 — 아래 「답 받음」)
   - 빈 범위 문구의 시각 — 답 받음 (2026-10-08f): 그때 시각으로 쓴다. 몰 설명 「hh:00 ~ hh:00 · 요청 안 함」(10-08f :690 `subFor`), 차트 본문 「hh:00 ~ hh:00 — hh:01부터 값이 표시됩니다」(:891 `emptyBody`), 상태 표시줄 「오늘 hh:00 ~ hh:00 · 범위가 비어 있어 요청하지 않음」(:809 `statusText`), hh = 현재 시 = 시작 시각 (v3 :57 「14:00 ~ 14:00」 · 「14:01부터」). v3 :57의 다음 문장에는 아직 「선택한 범위가 비어 있습니다 · 00:01부터 값이 표시됩니다」가 남아 있어 스크립트(실제 렌더)와 글이 다르다 — 스크립트대로 한다. 반영 브랜치 `fix/t21-empty-range-text`: `SAGE_UI_SALES_CAUSE_EMPTY_RANGE_FORMAT` · `SAGE_UI_SALES_CHART_EMPTY_RANGE_BODY_FORMAT`(%1 형식 — 기간 범위의 시작 · 종료 시각과 시작 + 1분을 `SageSalesFormatter::hourLabel`로 채움), `SageSalesFormatter::mallStateCause`(기간 범위를 받음) · `emptyRangeChartBody`, `SageMallCompareCard::setPeriodRange`. 테스트 00:00 · 14:00 (`SageSalesFormatterTest` · `SageSalesKpiStripTest` · `SageMallCompareCardTest` · `SageSalesTrendChartTest`)
5. 팝업이 열린 채 다른 알약 — 팝업만 닫고 취소(바깥 클릭과 같음), 기간은 바뀌지 않는다. 그림의 「바로 바뀜」을 고쳤다. 직접 지정 팝업도 같다 (v3 :58 · 규격 9 :262, 스크립트 :606 · :618 `if (st.popup !== 'none') { … popup: 'none' }; return;`). 반영: 앱은 이미 같음(`Qt::WA_NoMouseReplay`) — 바꿀 것 없음
6. 팝업 폭 — 팝업 334(최소값) · 콤보 100(최소값). 내용 300(라벨 28 × 2 · 콤보 100 × 2 · 「~」 12 · 간격 8 × 4) + 여백 32 + 테두리 2 = 334. 시작 · 종료 콤보는 같은 폭 (v3 :59, 규격표 3 :524 · :531, 마크업 :112 `min-width:334px` · :117 · :121 `width:100px`). 반영: `SAGE_TIME_POPUP_WIDTH` 320 → 334, `SAGE_HOUR_COMBO_WIDTH` 92 → 100, 두 콤보의 최소 폭을 둘 중 넓은 sizeHint(100 이상)로 맞춤 (`SageHourRangePopup::syncComboWidths`). 테스트 `hourPopupWidensToFitEndComboText` · `hourPopupAlignsToFieldRightWithFittedWidth`. 이전 측정(PR4, Windows offscreen · 등록한 Pretendard 14px): 종료 콤보 sizeHint 98 = 「현재 14:32」 글자 67(`boundingRect`) + (테두리 1 + 여백 10) × 2 + 화살표 9, 시작 콤보 sizeHint 70 — 320 최소값일 때 팝업 324

### 화면 대조 뒤 사용자 결정 (2026-10-08, PR5) — 디자인대로
줄 번호는 10-08f 사본 — 규격 = `SageRemy Dashboard B v3.dc.html`, 마크업 · 스크립트 = `DashboardScreenB3.dc.html`. 비교 캡처 `D:\ClaudeWork\SageRemy\shots\T21-pr5\compare\` (위 디자인, 아래 앱).
1. Secondary 버튼 비활성 — 글자와 아이콘 #B4ABA0, 면 #F8F6F1 · 테두리 #DCD6CD는 그대로 (마크업 :152 ~ :155, v3 규격 10 :271). 앱 전체. 반영: `SageStyle::pushButtonTextColor`(비활성 `SAGE_COLOR_TEXT_PLACEHOLDER`), 아이콘 선 색을 `SageIconEngine::strokeColor` 한 곳으로(비활성 #B4ABA0 — 초기화 · 닫기 아이콘 모두, 이전 #DCD6CD). 테스트 `SageStyleTest::disabledSecondaryButtonDrawsPlaceholderTextAndIcon`
   - 새로고침 버튼 폭 — 디자인 = max(96, 테두리 1 + 여백 12 + 아이콘 15 + 사이 6 + 글자 + 12 + 1) (:146 · :152 `min-width:96px;box-sizing:border-box;padding:0 12px;border:1px;gap:6px`). 메인 세션 캡처의 버튼 테두리(y 77 · 108 가로줄) 측정: 디자인 1a 「새로고침」 x 1320 ~ 1415 = 96, 2d 「새로고침 중」 x 1305 ~ 1415 = 111(글자 64). 앱(이 변경 전) 96 · 98 — 앱은 Qt 계산(아이콘 16 + 4, Fusion 여백)이었다. 반영: `SageStyle::sizeFromContents` `CT_PushButton` — 아이콘이 있는 Secondary 버튼만 위 식(`SAGE_BUTTON_PAD_X` 12 새 상수), 최소 96은 패널의 `setMinimumWidth` 그대로. 테스트 `SageStyleTest::secondaryIconButtonWidthFollowsDesignPadding` · `SageDashboardPanelTest::assemblesWidgetsInDesignLayout`. 변경 뒤 앱 폭은 아직 재지 않았다(빌드 · 캡처는 메인 세션)
   - 같은 캡처에서 본 다른 차이 (바꾸지 않음, 사용자에게 보고): 헤더 「로그아웃」(Secondary, 아이콘 없음) 디자인 74(x 1342 ~ 1415, :48 `min-width:68px;padding:0 12px`) · 앱 80(Fusion 글자 버튼 최소 80). 아이콘 없는 버튼 폭은 이번 결정 범위 밖이라 그대로 두었다
2. 「오늘」이고 종료가 「현재」인 범위는 새로고침할 때 범위 끝을 지금 시각으로 다시 계산해 받는다 (v3 규격 19 :57 「1분 뒤 새로고침하면 정상으로 받습니다」). 빈 범위(00:00 ~ 00:00)도 00:01에 새로고침하면 00:00 ~ 00:01로 요청한다. 정각 종료 범위(종료가 「현재」가 아님)는 그대로. 반영: `SageSalesPeriodBar::renewRangeToNow`(입력칸 글 · 캡션 갱신, 범위의 날짜가 바뀌었는지 `bool`로 돌려줌, `periodChanged`는 내지 않음 — 기간 변경이 아니라 새로고침이므로 같은 날이면 값을 지우지 않는다), `SageDashboardPanel::onRefreshButtonClicked`(기간 줄의 공개 함수 · `period` · `periodRange`만 써서 위젯에 새 범위를 넘김), `SageDashboardController::refresh(range)`. 테스트 `SageSalesPeriodBarTest::renewRangeToNowMovesOnlyCurrentEnd`, `SageDashboardPanelTest::refreshRenewsCurrentTimeRange`(14:32에 받은 뒤 14:40 새로고침 → 끝 14:40 · 「00:00 ~ 현재 14:40」) · `refreshAfterEmptyRangeRequestsNextMinute`(00:00 빈 범위 → 00:01 새로고침 → 요청) · `refreshKeepsWholeHourRange`

### PR5 리뷰 뒤 사용자 결정 (2026-10-08)
줄 번호는 10-08f `DashboardScreenB3.dc.html`.
1. 미제공 판정 순서 — 디자인 `statusOf`(:577 ~ :582)는 미제공(`na`)을 연동 오류 · 불러오는 중보다 먼저 낸다(빈 범위는 :666에서 미제공보다 앞). 앱도 미연동 → 빈 범위 → 미제공 → 연동 오류 · 불러오는 중 · 갱신 중 · 정상 순서로 판정한다. **디자인과 다른 점**: 디자인은 몰의 미제공 지표를 처음부터 안다(`m.noVisitors`). 앱은 한 번도 응답을 받지 못한 몰의 미제공을 모른다 — 첫 응답 전에는 불러오는 중 · 연동 오류 그대로, 한 번 받으면 기억해 그 뒤로는 미제공을 먼저 보인다. 반영: `SageDashboardController::displayState`, 테스트 `SageDashboardControllerTest::knownNotProvidedMallStaysNotProvidedOnErrorAndRefresh` · `notProvidedIsUnknownBeforeFirstResponse`
   - 미연동 몰의 미제공 — 답 받음 (2026-10-09a 규격 20): 미연동이 먼저다. 요청하지 않는 몰은 어떤 지표에서든 「미연동」, 상태 5종 우선순위는 미연동 → 미제공 → 불러오는 중 → 연동 오류 → 정상 (10-09a v3 :68, `statusOf` :577 ~ :583). 반영: 앱은 이미 같음 — 바꿀 것 없음 (이전 기록: 디자인 `statusOf`(10-08f :577 ~ :578)는 미연동 몰도 미제공을 먼저 보였다. 앱은 요청하지 않는 몰의 미제공을 모르므로 미연동으로 보인다)
2. 자정을 넘긴 새로고침 — 답 받음 (2026-10-09a 규격 20, 10-09a v3 :69): 「오늘」은 00:00 ~ 현재로 되돌리고, 최근 7 · 30일은 기간 변경처럼 값을 비우고 다시 받으며(규격 15), 직접 지정은 일반 새로고침과 같다 — 아래 3까지 반영한 앱과 같음, 바꿀 것 없음. (이전 기록: 디자인에 없는 동작 — 사용자 결정.) 새로고침할 때 날짜가 바뀌었으면 「오늘」은 기본 범위 「00:00 ~ 현재」로 되돌리고, 최근 7 · 30일은 새 날 기준으로 다시 계산한다. 직접 지정은 날짜로 정한 기간이라 그대로다(디자인도 `customS` · `customE`를 날짜로 둔다, :546). 같은 날이면 지금처럼 「현재」 끝만 옮긴다. `periodChanged`는 내지 않는다(새로고침). 반영: `SageSalesPeriodBar::renewRangeToNow`(이전 `renewCurrentTimeRange`), `SageDashboardPanel::onRefreshButtonClicked`, 테스트 `SageSalesPeriodBarTest::renewRangeToNowResetsTodayOnNextDay`(09:00 ~ 현재 → 다음 날 00:05 → 00:00 ~ 현재 00:05) · `renewRangeToNowMovesRecentDaysButKeepsCustomOnNextDay`. 최근 7일 확인은 `setFixedNow`가 이미 최근 기간을 다시 계산하므로(테스트용 함수) 결과만 확인한다
3. 날짜가 바뀐 뒤의 새로고침 (사용자 결정 2026-10-09, 2를 보완) — 날짜가 바뀐 경우에만 기간 변경처럼 값을 비우고 다시 받는다(상단 캡션 「기간 변경 — 다시 받는 중…」, 규격 15 · 3d). 이전에는 새로고침이라 어제 값을 새 축 위에 「갱신 중」으로 흐리게 그렸다. 같은 날 새로고침은 그대로 값을 두고 「갱신 중」이다. 직접 지정은 범위가 바뀌지 않으므로 같은 날 새로고침과 같다. 반영: `SageSalesPeriodBar::renewRangeToNow`가 범위의 마지막 날이 바뀌었는지 `bool`로 돌려주고, `SageDashboardPanel::onRefreshButtonClicked`가 바뀌었으면 `SageDashboardController::changePeriod`, 아니면 `refresh`를 부른다. 테스트 `SageDashboardPanelTest::refreshOnNextDayClearsValuesAndRefetches`(「오늘」 10-07 14:32 → 10-08 00:05 새로고침 → 기간 변경 캡션 · 값 비움 · 00:00 ~ 00:05 요청), `SageSalesPeriodBarTest`의 `renewRangeToNow*` 세 테스트(반환값). 최근 7 · 30일의 반환값은 `setFixedNow`가 범위를 먼저 다시 계산해 단위 테스트로 확인하지 못한다(2의 끝 문장과 같은 이유)

### 답 받음 (2026-10-09a 규격 20) — 이전 「Claude Design에 묻는 중 (2026-10-08, PR5)」
줄 번호는 따로 적지 않으면 10-09a 사본. 반영 브랜치 `fix/t21-screen-design-answers`.
1. 상태 표시줄 말줄임 — 오른쪽 말줄임(`Qt::ElideRight`, 끝에 「…」), 잘린 경우에만 마우스를 올리면 전체 문장 툴팁 (v3 :65). 「경로 가운데 말줄임」은 규격 12의 표 행 안내에만 적용된다 (v3 :65 · :301). 이전 질문: 규격 12(10-08f v3 :291)는 「넘치면 경로 가운데 말줄임」, 마크업(:392)은 오른쪽 자르기였다. 반영: `SageElidedLabel`(`ui/widgets/` — 상태 문구가 바뀔 때 `setText` · 라벨 크기가 바뀔 때 `resizeEvent`에서 다시 계산, 잘리지 않으면 툴팁 없음. 처음에는 `SageMainWindow::elideStatusText`였으나 리뷰에서 창이 글자 폭 측정을 갖는다고 지적받아 위젯으로 옮김). 창은 생성 · `addWidget` · `statusTextChanged → setText` 연결만 한다. 테스트 `SageElidedLabelTest`, `SageMainWindowTest::statusBarElidesLongTextWithFullTextToolTip` · `statusBarShowsDashboardStatus`(툴팁 없음). 확인만 함: 표 행 안내(`SageMallSalesTableDelegate::drawMessageCell`의 설명 줄)는 지금 `Qt::ElideRight`다 — 가운데 말줄임이 아니다 (이 브랜치에서 바꾸지 않음)
2. 「마지막 동기화」 표기 — 빈칸으로 두지 않는다. 한 번도 받은 적이 없으면 「마지막 동기화 없음」, 처음 받는 중이면 「처음 데이터를 받는 중…」, 연동된 몰이 0곳이면 「연동된 쇼핑몰 없음」이고 상태 표시줄은 「연동된 쇼핑몰 없음 — sageremy.ini에 연동 정보 필요」, 새로고침 버튼은 켜 둔다 (v3 :66). 이전 질문: 디자인은 기본값 `syncTime: '14:32'`뿐이라 받은 적 없는 상태가 없었다. 반영: `SageDashboardController::syncText` · `statusText`(연동 0곳이 빈 범위보다 먼저 — 몰 상태 판정의 미연동 → 빈 범위 순서와 같다), `finishBatchIfDone`(연동 0곳이면 동기화 시각을 기록하지 않음), `SAGE_UI_SALES_LAST_SYNC_NONE` · `SAGE_UI_SALES_NO_LINKED_MALL` · `SAGE_UI_SALES_SYNC_NO_LINKED_MALL_FORMAT`(파일 이름은 `settingsFileName()`으로 채움). 테스트 `SageDashboardControllerTest::neverSyncedShowsNoLastSync` · `noLinkedMallShowsNoLinkedMallWithoutRecordingSync`, `SageDashboardPanelTest::noLinkedMallKeepsRefreshButtonEnabled`
3. 기본 창 크기와 제목줄 — 제목줄까지 포함해 화면 가용 영역 안에 들어가야 한다. 클라이언트 1440 × 860으로 띄운 직후 `frameGeometry()`가 `availableGeometry()`를 넘으면 넘친 만큼 클라이언트를 줄이고 가운데에 둔다. 최소 1229 × 709보다 작아지지 않는다 (v3 :67). 그래도 넘치면 위 · 왼쪽 끝에 맞춘다 (아래 *답 받음 (2026-10-09b)* 1). 이전 질문: 규격 1(10-08f v3 :420)과 :422의 「약 1440 × 847」. 반영: 생성자는 `resize(SAGE_MAIN_WINDOW_WIDTH, SAGE_MAIN_WINDOW_HEIGHT)`, `main.cpp`가 `show()` 직후 `SageMainWindow::fitToAvailableScreen`을 부른다(창 틀 두께를 `frameGeometry()`와 `geometry()`의 차이로 재서 `SageMainWindow::fittedClientGeometry`에 넘김 — 이전 `initialSize` 대신). 테스트 `SageMainWindowTest::fittedClientGeometry*` 세 개(들어감 · 넘침 · 최소 크기 바닥)

### 답 받음 (2026-10-09b 규격 20 「8차」) — 이전 「Claude Design에 묻는 중 (2026-10-09, 규격 20 뒤)」
사본 `D:\ClaudeWork\SageRemy\design6-10-09b\`, 10-09a와의 차이는 `diff-from-2026-10-09a.txt` — 규격 20 글 두 줄(v3 :70 · :71)뿐, 그림 · 스크립트 같음.
1. 가용 영역 < 최소 크기 (v3 :70) — 위쪽을 가용 영역 위 끝에 맞춘다(제목줄은 늘 화면 안). 가로는 남으면 가운데, 모자라면 왼쪽 끝. 넘치는 쪽은 아래 · 오른쪽뿐, 최소 크기는 줄이지 않는다. 반영: `SageMainWindow::fittedClientGeometry`가 축마다 남는 공간이 음수면 0으로, 테스트 `fittedClientGeometryStopsAtMinimumSize`(위 끝 31) · `fittedClientGeometryAlignsLeftWhenWidthOverflows` (`fix/t21-window-fit-top`)
2. 연동 0곳 + 「오늘」 빈 범위 (v3 :71) — 「연동된 쇼핑몰 없음」이 먼저(앱과 같음). 우선순위 연동 0곳 → 빈 범위 → 몰별 상태. 테스트 `SageDashboardControllerTest::noLinkedMallComesBeforeEmptyRange`

### 데모 배포 사용자 결정 (2026-10-09)
- `sageremy.ini`가 없으면 처음 실행 때 예시 내용으로 자동 생성한다 — PR1 「ini 없음 = 미연동」을 대체한다. 고객 맥 데모 배포용. 반영: `sageremy.ini.example`을 실행 파일 리소스 `:/settings/sageremy.ini.example`로 등록, `SageMallSettingsRepository::writeExampleFileIfMissing`(파일이 없을 때만 폴더를 만들고 바이트 그대로 씀)을 `main.cpp`가 저장소 조립 직후 부른다. 만들지 못하면 `sage.app` 경고만 남기고 미연동으로 계속. 저장소 자체의 「파일 없음 = 미연동」 판정은 그대로다. 테스트 `SageMallSettingsRepositoryTest::missingFileIsCreatedFromExample` · `existingFileIsKeptUnchanged` · `uncreatableFileKeepsMallsUnlinked` (`feature/t21-demo-ini-first-run`)

### Claude Design 답 (2026-11-10 범례)
최소 창 차트 카드 범례가 제목과 겹치는 문제(PR3 리뷰 S2, *확인한 사실* 2026-11-10 스크린샷)에 대한 답 — 사용자 전달(2026-11-10) 원문 요약.
- 측정(Pretendard): 제목 「시간대별 상품결제단가」 133px. 범례 전체 폭 — 4곳 「· 연동 오류」 516(카드 622에서 약 123px 겹침, 다 들어가려면 카드 746), 4곳 「· 불러오는 중」 558(약 165px 겹침, 787), 모양 · 이름만 302(83px 여유, 499). 「· 범위 없음」은 「· 연동 오류」와 길이 같음. 가장 긴 경우는 「· 불러오는 중」. (간격 16 기준)
- a. 줄이는 방식: **상태 글자를 빼고 모양 · 이름만 남긴다.** 상태는 범례의 회색 선 · 모양 · 글자, 몰 카드 배지, 툴팁, 상태 표시줄에 이미 있다. 두 줄 · 아래로 내림은 제목 줄 높이(38 고정) · 차트 높이 계산이 바뀌어 안 함. 말줄임은 몰 이름까지 잘라 안 함. **빠진 상태는 마우스를 올렸을 때 풍선 글(툴팁)과 화면 낭독기용 라벨(accessible name)에 「스마트스토어 · 불러오는 중」처럼 그대로 넣는다.** **4개 항목을 한꺼번에 바꾼다**(섞어 보이지 않게). **「· 갱신 중」도 같이 뺀다**(선 색이 이미 연한 갱신 중 색)
- b. 제목과 범례 사이 최소 간격 **24px**. 범례 항목끼리는 지금처럼 16
- c. 바꾸는 기준: 고정 px보다 「전체 범례가 안 들어갈 때」 — **제목 + 24 + 전체 범례 + 48(범례 사이 간격 3개) + 32(좌우 여백)가 카드 폭보다 크면 줄인 범례**. 자리가 남으면 상태 글자가 그대로 보인다. (고정 값이 꼭 필요하면 카드 폭 796 미만 ≈ 창 1403 미만 — 쓰지 않는다, 규칙 방식)
- 코드 값으로 읽은 규칙 (`fix/t21-chart-legend-compact`): 「전체 범례 + 48」 = `SageSalesChartLegend::fullWidth`(항목 폭의 합 + 항목 사이 `SAGE_CHART_LEGEND_GAP` × 3 — 상태 글자를 넣은 `sizeHint` 폭과 같다). 「32(좌우 여백)」 = 제목 라벨 indent `SAGE_CARD_PADDING` 16 + 제목 줄 레이아웃 오른쪽 여백 `SAGE_CARD_PADDING` 16. 「카드 폭」 = 제목 줄 폭 = 카드 `contentsRect().width()`(카드 테두리 1 × 2를 뺀 폭 — 테두리를 넣은 바깥 폭과 비교하면 경계에서 간격이 22가 되어 b의 24를 지키지 못한다). 「제목」 = 제목 라벨 폰트(`Section`)의 `horizontalAdvance`. 반영: `SageTitledCard::titleSpareWidth`(= 제목 줄 폭 − indent − 제목 글자 − 오른쪽 여백), `SageSalesTrendCard::updateLegendMode`(`SAGE_CHART_LEGEND_TITLE_GAP` + `fullWidth` > `titleSpareWidth`이면 줄인 범례 — 같으면 전체 모양, 간격이 정확히 24), 카드 `resizeEvent` · `setData` · `setPeriodRange`에서 부른다
- 툴팁 · accessible name 방식 (사용자 결정 2026-11-10, 답에 없는 부분 — 1회차 리뷰 지적 뒤 정함): 범례는 위젯 하나가 항목을 직접 그리므로 항목별 툴팁은 `event`에서 `QEvent::ToolTip`을 받아 `QToolTip::showText`(항목 칸을 범위로)로 띄운다
  1. **줄인 모양에서 상태 글자가 빠진 항목에만 툴팁** — 불러오는 중 · 연동 오류 · 갱신 중 · 범위 없음 · 미연동 · 미제공처럼 이름 뒤에 상태 글자가 붙던 항목에 「몰 이름 · 상태」. 정상 항목은 빠진 글자가 없어 툴팁 없음(`SageSalesChartLegend::toolTipAt` — 항목 전체 글 `m_text`가 이름 `m_name`과 같으면 빈 글, 항목 사이도 빈 글). 툴팁이 없으면 이벤트를 받지 않는다(`ignore`) — `SageElidedLabel` 「잘렸을 때만 툴팁」과 같은 방식
  2. **화면 낭독기 라벨(accessible name)은 범례 하나에** 모든 항목의 「몰 이름 · 상태」(정상은 이름)를 「, 」(`SAGE_SALES_LEGEND_ACCESSIBLE_SEPARATOR`)로 이어 넣는다 — 항목마다 둘 수 없다(자식 위젯이 아님). 두 모양 모두
  3. **전체 모양은 툴팁 없음** — 글자가 다 보인다(디자인 답 a와 기존 동작에서 따라 나옴)
  - 툴팁 모양은 Qt 기본 `QToolTip`이다 — 차트 툴팁 `SageSalesChartTooltip`과 모양이 다르다
  - 규칙 c의 「카드 폭」은 카드 `contentsRect` 폭(바깥 폭에서 테두리 1 × 2 = 2px를 뺀 폭)으로 읽었다 — 바깥 폭으로 비교하면 경계에서 제목과 범례 사이가 22가 되어 b의 최소 24를 지키지 못한다 (위 *코드 값으로 읽은 규칙*)

## 디자인에서 옮길 것

### 화면 구성 (1440 × 860 기준)
사이드바 220(로고 「SageRemy」, 「매출 분석」 아래 총매출 · 방문고객수 · 상품결제단가 · 구매전환율, 「기타」 아래 비밀번호 변경) | 구분선 1 | 콘텐츠(헤더 57 · 여백 20/24 · 도구 줄 32 · 요약 줄 96 · 차트 카드 + 비교 카드 320(바깥 322) · 상세 표 251) | 상태 표시줄 24. 탭 줄은 없다.
- 상세 표 251 = 테두리 위아래 2 + 제목 줄 38 + 헤더 36 + 행 34 × 4 + 합계 줄 40 − 1. 합계 줄 위 테두리가 마지막 행 아래선과 겹친다 (디자인 :341 `margin-top:-1px`) — 앱은 마지막 행을 33으로 줄이고 그 행의 아래선을 그리지 않아 합계 줄 위 선이 그 자리에 온다 (패널은 `SageTableView::setFooterLineOverlap`을 켜고 표 높이를 `SageTableView::rowAreaHeight(행 수)`로 받는다. 마지막 행 높이 · 아래선 생략 · 겹침을 뺀 행 영역 높이는 `SageTableView`가 정한다 — delegate는 `SageTableRowPainter::hasBottomLine`으로 묻는다)

### 디자인 기존 값 (규격표 4 — 코드에 있음, 2026-10-07 grep 확인)
`SAGE_CARD_HEADER_HEIGHT` 38 · `SAGE_CARD_PADDING` 16 · `SAGE_CARD_GAP` 16 · `SAGE_CARD_ROW_GAP` 12 · `SageFilterPillBar`(`SAGE_PILL_*` 28/12/8/14) · 새로고침 `SageButton` Secondary 32, 최소 폭 `SAGE_LOGIN_DLG_BTN_WIDTH` 96 + `SAGE_ICON_RESET_*` · `SageBadge` 20/8 · `SAGE_STATUS_CARD_ICON_SIZE` 18 · `SAGE_STATUS_CARD_PROGRESS_HEIGHT` 6 · `SAGE_STATUS_CARD_ACTION_WIDTH` 80(「폴더 열기」) · `SAGE_LIST_ROW_HEIGHT` 34 · `SAGE_LIST_HEADER_HEIGHT` 36 · `SageTableTotalBar` 40 · `SAGE_LIST_BADGE_RADIUS` 4 · `SAGE_ICON_STROKE` 2 · `SAGE_SUMMARY_FONT_POINT_SIZE` 128(17px) · `SAGE_COLOR_PRIMARY_PRESS` (118, 80, 42). 폰트: 카드 제목 = 섹션 제목 15, 표 13, 라벨 · 축 = 캡션 12.

### 디자인 새 값 (규격표 3, v3 원문)

| 이름 | 용도 | 값 | 방식 |
|---|---|---|---|
| `SAGE_MAIN_WINDOW_WIDTH / HEIGHT` | 초기 클라이언트 크기 (1280 × 800에서 변경, 화면 가용 영역으로 제한) | 1440 × 860 | 초기 크기 |
| `SAGE_MAIN_WINDOW_MIN_WIDTH / HEIGHT` | 최소 클라이언트 크기 — 콘텐츠 폭 960 · 차트 카드 높이 160 | 1229 × 709 | 최소 크기 |
| `SAGE_CONTENT_MIN_WIDTH` | 콘텐츠 영역 최소 폭 | 960 | 최소값 |
| `SAGE_KPI_FONT_POINT_SIZE` | 요약 줄 숫자 · SemiBold (16.5pt) | 22px | 폰트 |
| `SAGE_KPI_STRIP_HEIGHT` | 요약 줄 (5칸 균등, 칸 여백 12/16, 칸 구분선 #EDE8E0) | 96 | 고정 |
| `SAGE_KPI_LINE_HEIGHT` | 요약 칸 숫자 줄 (라벨 · 증감 줄은 16, 줄 간격 4) | 30 | 고정 |
| `SAGE_CHART_MARKER_SIZE` | 시리즈 마커 지름 — 7일 이하 모든 점, 그 외 끝점만 | 8 | 고정 |
| `SAGE_CHART_AXIS_WIDTH` | 차트 Y축 글자 칸 (글자와 격자 사이 8) | 64 | 최소값 |
| `SAGE_CHART_LABEL_WIDTH` | 선 끝 직접 라벨 칸 (라벨 최소 간격 16, 끌어낸 선 6) | 120 | 최소값 |
| `SAGE_CHART_TOP_PAD` | 차트 위 여백 | 16 | 고정 |
| `SAGE_CHART_X_AXIS_HEIGHT` | 차트 X축 날짜 칸 (눈금 4) | 30 | 고정 |
| `SAGE_CHART_MIN_HEIGHT` | 차트 카드 최소 높이 (제목 줄 38 포함, 그림 영역 120) | 160 | 최소값 |
| `SAGE_COMPARE_CARD_WIDTH` | 「쇼핑몰 비교」 막대 카드 안쪽 폭 — 테두리 1 × 2를 더한 바깥 폭은 322, 본문 288 = 320 − 16 × 2 (디자인 :261 `width:320px` content-box + `border:1px`) | 320 | 고정 |
| `SAGE_COMPARE_BAR_HEIGHT` | 비교 막대 (기준선은 위아래 3씩 넘침) | 10 | 고정 |
| `SAGE_COMPARE_ROW_GAP` | 비교 카드 일반 배치 행 사이 · 기준선 안내 줄 위 — 고정. 행 묶음은 세로 가운데, 남는 높이는 위아래로 (4차) | 8 | 고정 |
| `SAGE_COMPARE_REF_ROW_HEIGHT` | 비교 카드 기준선 안내 줄 (일반 · 한 줄 배치 공통) (4차) | 16 | 고정 |
| `SAGE_COMPARE_COMPACT_ROW_HEIGHT` | 한 줄 배치 행. 일반 배치 안쪽 높이가 4 × 34 + 3 × 8 = 160 (기준선 있으면 + 8 + 16 = 184)보다 낮을 때 (4차) | 20 | 고정 |
| `SAGE_COMPARE_COMPACT_ROW_GAP` | 한 줄 배치 행 사이 · 기준선 안내 줄 위 — 고정 (4차) | 4 | 고정 |
| `SAGE_COMPARE_COMPACT_PAD_V` | 한 줄 배치 위아래 여백 (좌우는 16 그대로). 최소 창 안쪽 112 = 4 × 20 + 3 × 4 + 4 + 16 (4차) | 4 | 고정 |
| `SAGE_COMPARE_NAME_WIDTH` | 한 줄 배치 몰 이름 칸 — 네 줄 공통 폭 = 가장 긴 이름, 이름이 길면 늘어남 (4차) | 84 | 최소값 |
| `SAGE_COMPARE_VALUE_WIDTH` | 한 줄 배치 값 칸 — 네 줄 공통 폭 = 가장 넓은 값(전체 자리, 단위 없음), 오른쪽 정렬, 자르지 않음 (4차) | 64 | 최소값 |
| `SAGE_COMPARE_BAR_MIN_WIDTH` | 한 줄 배치 막대 칸 — 이보다 좁아지면 막대를 네 줄 모두 숨김 (4차) | 40 | 최소값 |
| `SAGE_DASH_RANK_WIDTH` | 표 순위 열 | 56 | 표 열 최소 폭 |
| `SAGE_DASH_MALL_WIDTH` | 표 쇼핑몰 열 — 남는 폭을 받음 | 160 | 표 열 최소 폭 |
| `SAGE_DASH_VALUE_WIDTH` | 표 값 · 이전 기간 열 | 160 | 표 열 최소 폭 |
| `SAGE_DASH_SHARE_WIDTH` | 표 비중 / 전체 대비 열 | 120 | 표 열 최소 폭 |
| `SAGE_DASH_DELTA_WIDTH` | 표 증감 · 상태 열 | 110 | 표 열 최소 폭 |
| `SAGE_PERIOD_FIELD_GAP` | 알약 줄과 기간 입력칸 사이 (= `SAGE_HEADER_GAP` 값) | 12 | 고정 |
| `SAGE_POPUP_OFFSET` | 입력칸 아래 끝과 팝업 위 끝 사이 | 4 | 고정 |
| `SAGE_DATE_POPUP_WIDTH` | 「직접 지정」 팝업 (높이는 내용대로) | 560 | 고정 |
| `SAGE_TIME_POPUP_WIDTH` | 「오늘」 시각 팝업 — 내용 300(라벨 28 × 2 · 콤보 100 × 2 · 「~」 12 · 간격 8 × 4) + 여백 32 + 테두리 2. 내용이 넓으면 늘어남 (10-08e 규격 19, 320에서 변경) | 334 | 최소값 |
| `SAGE_CAL_CELL_WIDTH / HEIGHT` | 달력 날짜 칸 | 36 × 32 | 고정 |
| `SAGE_CAL_WEEKDAY_HEIGHT` | 달력 요일 줄 | 24 | 고정 |
| `SAGE_CAL_HEADER_HEIGHT` | 달력 월 제목 줄 (화살표 버튼은 `SAGE_DLG_CAPTION_BTN_SIZE` 28) | 32 | 고정 |
| `SAGE_CAL_MONTH_GAP` | 두 달 사이 | 24 | 고정 |
| `SAGE_POPUP_LABEL_WIDTH` | 「시작」 「종료」 라벨 (직접 지정 · 오늘 팝업 공통) | 28 | 최소값 |
| `SAGE_DATE_FIELD_WIDTH` | 팝업의 날짜 칸 (읽기 전용 입력칸) | 100 | 최소값 |
| `SAGE_HOUR_COMBO_WIDTH` | 「오늘」 팝업 시각 콤보 — 「현재 14:32」 + 화살표가 들어가는 폭, 시작 · 종료 같은 폭 (10-08e 규격 19, 92에서 변경) | 100 | 최소값 |
| `SAGE_COMBO_ITEM_HEIGHT` | 콤보 목록 항목 | 28 | 고정 |
| `SAGE_COMBO_MAX_VISIBLE_ITEMS` | 콤보 목록에 한 번에 보이는 항목 수 — 넘치면 Qt 기본 스크롤바 | 7 | 최대값 |
| `SAGE_CHART_TOOLTIP_WIDTH` | 차트 툴팁 (여백 12 = `SAGE_CARD_ROW_GAP`) | 220 | 최소값 |
| `SAGE_CHART_TOOLTIP_TITLE_HEIGHT` | 툴팁 날짜 줄 (구분선 위아래 8) | 18 | 고정 |
| `SAGE_CHART_TOOLTIP_ROW_HEIGHT` | 툴팁 몰 줄 | 20 | 고정 |
| `SAGE_CHART_TOOLTIP_OFFSET` | 안내선과 툴팁 사이 · 위로 올림 8 | 12 | 고정 |
| `SAGE_CHART_HOVER_MARKER_SIZE` | 마우스 올린 점의 마커 (흰 테두리 2 = `SAGE_ICON_STROKE`) | 10 | 고정 |
| `SAGE_CHART_HOVER_HIT_PAD` | 그림 영역 좌우로 툴팁이 반응하는 범위 | 12 | 고정 |
| `SAGE_CHART_EMPTY_PROGRESS_WIDTH` | 빈 차트 안 진행 막대 (높이 `SAGE_STATUS_CARD_PROGRESS_HEIGHT` 6) | 160 | 고정 |
| `SAGE_CUSTOM_PERIOD_MAX_DAYS` | 「직접 지정」 최대 기간 — 시작일 · 종료일 포함, 윤년이 끼면 366 | 365 | 최대값 |
| `SAGE_KPI_FALLBACK_FONT` | 요약 칸 숫자가 「x.x억」으로도 넘칠 때 → `SAGE_SUMMARY_FONT_POINT_SIZE` | 17px | 기존 값 |

### 시리즈 (규격표 2)
| 몰 (id) | 색 | 선 · 마커 |
|---|---|---|
| 스마트스토어 (`naver`) | #2F2A24 | 실선 2 · ● |
| 쿠팡 윙 (`coupang`) | #9A6B3F | 실선 2 · ■ |
| CAFE24 (`cafe24`) | #7A7064 | 파선 6/4 · ▲ |
| 마켓컬리 (`kurly`) | #5F7F5F | 점선 1/4 · ◆ |

정상이 아닌 몰: 마커 #B4ABA0, 범례 선 #DCD6CD. 갱신 중: 선 #C9BFB1, 값 #7A7064.

### 표기 · 계산 (규격표 5 + 사용자 표기 결정 2026-10-07 — 규격 5와 다르면 이 절이 우선)
- 금액 · 인원 — 어디서나(요약 · 비교 막대 · 표 · 툴팁) 전체 자리 + 콤마 「578,210,000」 「426,118 명」. 억/만 축약 · 반올림 없음. 원 미만 소수(단가 등)만 원 단위 반올림(디자인 `nf` = `Math.round`와 같음)
- 비교 카드 · 표는 전체 자리. 비교 카드 행 값에는 단위를 붙이지 않고(전환율도 「2.84」), 단위는 비교 카드 제목 줄 「단위 원 · 명 · %」에 쓴다 (10-08b 규격 5 · 17). 기준선 안내 문구만 단위를 붙인다(「세로선 = 전체 3.18%」 「… 46,812 원」)
- 비율만 반올림 — 전환율 소수 2자리 「2.84%」, 증감 ▲▼ 소수 1자리 %, 전환율 증감 ▲▼ 소수 2자리 %p, 비중 1자리, 전체 대비 디자인 `fmtDiff`와 같음. 0 근처는 디자인과 같게 「– 0.0%」 「– 0.00%p」. 반올림은 JS `toFixed`와 같은 결과(이진 부동소수 값 기준)
- 차트 Y축 — 금액 눈금만 억/만 단위(1억 이상 「억」, 1만 이상 「만」, 전환율은 %). 눈금 값은 반올림하지 않고 정확히 표현되는 소수 자리만큼 쓴다(「1.25억」). 전환율만 최소 소수 1자리(「2.0%」, 결정 기록 2026-10-07). 눈금 간격은 디자인 `niceStep`과 같다
- 증감 — 같은 길이의 바로 앞 기간과 비교(오늘은 어제 같은 시각 범위). ▲ #2F2A24, ▼ #B85C4A
- 합계 — 값이 있는 몰만. 단가 = Σ매출 ÷ Σ주문, 전환율 = Σ주문 ÷ Σ방문(방문을 주는 몰만). 빠진 몰 이름을 합계 옆에 적는다
- 긴 값 — 디자인 2k의 「123.5억」 축약 단계는 쓰지 않는다. 요약 칸 숫자가 넘치면 17px까지만(판정은 `QFontMetrics::horizontalAdvance`), 그래도 잘리면 사용자에게 묻는다
- 구현 — `core/dashboard/SageSalesFormatter`(표기) · `SageSalesSummary`(집계) · `SageSalesPeriodRange`(기간). 디자인 값 대조 테스트: `tests/core/dashboard/` · `tests/infra/mall/SageDemoMallSalesSourceTest`

### 동작 (규격표 9 ~ 16 요약 — 세부는 원문)
- 기간 입력칸: 「오늘」 · 「직접 지정」에서만. 오늘 「00:00 ~ 현재 14:32」, 직접 지정 「2026.09.23 ~ 2026.10.06」
- 날짜 팝업: 두 달 나란히(오른쪽 = 종료일의 달), 첫 클릭 시작일 · 두 번째 종료일(앞이면 서로 바꿈) · 세 번째 새로 시작. 시작일만 고르면 「시작일 + 1년 − 1일」 뒤와 「시작일 − 1년 + 1일」 앞을 #B4ABA0으로 막는다. Esc · 바깥 클릭 = 취소, Enter = 확인
- 새로고침: 요청 중 버튼 비활성(「새로고침 중」), 이전 값은 흐리게 유지(갱신 중), 응답 온 몰부터 정상 색
- 기간 변경: 값을 비우고 「불러오는 중」, 상단 캡션 「기간 변경 — 다시 받는 중…」
- 툴팁: 가장 가까운 점에 세로 안내선 1px #6E655B, 마커 10 + 흰 테두리 2, 안내선 오른쪽 12(넘치면 왼쪽), 값 큰 순서, 정상 아닌 몰은 맨 아래 상태 글자
- 오류 · 미연동 안내: 표 행의 값 ~ 증감 네 열을 합쳐 한 칸. 미연동은 `.ini` 실제 경로 + 「폴더 열기」(Ghost)
- 상태 표시줄: 분모 = 연동된 몰 수(미연동만 뺌), 분자 = 마지막 요청이 성공한 몰. 「동기화 완료 2 / 3곳 · 2026.10.07 14:32 · CAFE24 연동 오류 — 인증 만료 (HTTP 401) · 쿠팡 윙 미연동 — sageremy.ini에 연동 정보 필요」
- 빈 상태(정상 0곳) · 점 1개(오늘 0시대) · 최소 창 툴팁 넘침: 화면 2i · 2j · 2g

## 옮기지 않는 것
- A안 카드 · A안 전용 값(`SAGE_KPI_LARGE_FONT_POINT_SIZE` 등) — B안을 골랐다
- 연동 설정 화면 · 몰별 「다시 시도」 — 사용자 결정
- 실제 쇼핑몰 API 호출 — 범위 밖

## 함정
- `SAGE_CUSTOM_PERIOD_MAX_DAYS`는 PR4에서 안내 문구에 쓸 때 추가한다 (PR1에서는 쓰는 곳이 없어 두지 않는다 — 기간 한도는 `SageSalesPeriodRange::customLastDateLimit`이 날짜로 계산한다). 디자인 값이 아니라 동작 값이므로 `SageDesignDefine.h`가 아니라 동작 상수 위치에 둔다 (`coding-rules` 값 위치 규칙으로 확인)
- 툴팁을 `Qt::ToolTip` 창으로 만들면 메인 창에 잘리지 않는 별도 창이 된다. 디자인(2g)은 카드 밖 · 창 안으로 넘치는 모양이다 → 사용자 결정(2026-10-08, PR3 승인): 툴팁은 최상위 창(`window()`)의 자식 위젯으로 차트 위에 겹쳐 그린다(`Qt::ToolTip` 창 아님, 디자인 2g처럼 카드 밖 · 창 안). 수명: 차트가 처음 마우스를 받을 때 만들고 `QPointer`로 들며, 차트 `destroyed` → 툴팁 `deleteLater`, `Qt::WA_TransparentForMouseEvents` (`SageSalesTrendChart::syncTooltip` · `SageSalesChartTooltip`). `coding-design/references/ui-composition.md` 소유 규칙 3의 예외로 그 절에 적었다
- 디자인의 글자 폭 계산(`textW`)은 추정이다. 실제 판정은 `QFontMetrics`로 한다
- 디자인의 숫자 표기는 JS `toLocaleString('ko-KR')` · `toFixed` 기준이다. Qt `QLocale`의 반올림 · 콤마 결과가 같은지 테스트로 확인한다. 경계값 주의: 디자인 `fmtShort`는 1억 이상에서는 만 단위가 10000이 되면 억을 올리지만, 1억 바로 아래(예: 99,995,000원)는 `100만 ~ 1억` 분기로 가서 「10,000만」을 낸다 → 이 경우 표기를 사용자에게 확인한다
- 데모 데이터는 디자인 `rng(seed)`(seed × 7919, × 16807 mod 2147483647)로 만든다. 같은 값을 내야 디자인 화면과 숫자로 대조할 수 있다. 기준일은 디자인이 2026-10-07 고정, 앱은 현재 날짜
- 워크플로 구조를 지우면 T20의 남은 PR3 ~ PR7 위반 목록 중 상당수가 대상 파일째 사라진다 → 이 주제가 끝난 뒤 T20을 다시 점검한다
- `tests/app/SageLoginFlowTest.cpp`(조립 수준 흐름 테스트)는 로그인 흐름 하나만 검증해, 로그인 화면 · 기능을 빼면서 지웠다 (PR6, 사용자 결정 2026-11-09). 로그인을 다시 붙이면 흐름 테스트도 다시 만든다 (DEBT_LOG [2026-11-09] 「쓰는 곳 없음」 항목)

## 작업
PR마다 develop 반영 전 규칙 점검(`git-workflow` *develop 반영 절차* 1)을 하고 PR_LOG에 적는다. 괄호 안 번호는 디자인 화면 · 규격표 번호다.
- [x] PR1 `feature/t21-dashboard-core` — 데이터 · 계산 · 표기 (화면 없음) — 2026-10-08 develop 반영
  - core/core/dashboard: `SageDashboardDefine.h`(몰 · 지표 · 기간 · 단위 enum, 동작 상수, 표기 문자열), `SageSalesBinDto` · `SageMallSalesDto` · `SageSalesRequest`, `SageSalesPeriodRange`(기간 · 비교 기간 · 365일 · 직전 기간, 오늘 = 시간대별 · 어제 같은 시각 범위 (1g · 2j)), `SageSalesSummary`(합계 · 비중/전체 대비 · 순위 · 증감, 데이터 있는 몰만, 합계에서 빠진 몰 목록), `SageSalesFormatter`(전체 자리 · 비율만 반올림 · 축 정확 표기), `ISageMallSalesSource` · `ISageMallSettingsRepository`
  - infra/infra/mall: `SageMallDefine.h`, `SageMallSettingsRepository`(QSettings Ini, AppDataLocation/sageremy.ini), `SageDemoMallSalesSource`(디자인 난수 · 지연 600 + 순서×350ms · `demo_state`, 마켓컬리 방문고객수 미제공 (1b))
  - 저장소 루트 `sageremy.ini.example`, `SageDefine.h` 공통 상수(필요한 것만)
  - 문서: coding-design 폴더 구조도, 이 파일 *표기 · 계산* 절을 사용자 표기 결정으로 갱신
  - 테스트: tests/core/dashboard(표기 · 집계 · 기간), tests/infra/mall(ini 읽기 · 쓰기, 데모 숫자 = 디자인 값)
- [x] PR2 `feature/t21-dashboard-kpi-table` — 요약 줄 · 비교 카드 · 상세 표 — 2026-10-08 develop 반영
  - `SageDesignDefine.h` 새 값 · 화면에 쓴 색 24개(규격 7) 중 없는 색, 사이드바 색(#241F1A · #CDC4B9 · #82786C · #3A3129) 확인
  - `SageBadge` 상태 변형 4개(불러오는 중 · 연동 오류 · 미연동 · 미제공)
  - 요약 줄: 5칸 · 배지 · 짧은 원인 한 줄, 갱신 중(값 #7A7064 + 「갱신 중」, 합계 칸 포함 (2c)), 처음 받기 = 배지만 (2d), 정상 0곳 = 「—」 + 「정상 쇼핑몰 없음」 (2i), 합계에서 빠진 몰 이름, 숫자 넘침 판정(`QFontMetrics` → 17px까지, 그래도 잘리면 사용자에게 묻는다) (2k)
  - 비교 카드: 막대 · 기준선 (1d) · 상태 글자, 갱신 중 막대 #DCD6CD (2c), 처음 받기 「—」 (2d)
  - 상세 표 model · delegate: 합친 안내 칸(연동 오류 원인 + 마지막 성공, 미연동 실제 경로) · 「폴더 열기」, 합계 줄(「합계 · 0곳」 (2i)), 갱신 중 값 #7A7064 + 「불러오는 중」 배지 (2c), 표 제목 줄 안내(정상 0곳이면 지움 (2i)), 행 선택 없음 · 마우스 올림 색만
  - 테스트: tests/ui/widgets · models (offscreen, 그린 색 · 칸 내용)
- [x] PR2 후속 `fix/t21-kpi-table-design-match` — 표 헤더 · 합계 줄 디자인 맞춤(앱 전체), 고정폭 숫자(tnum), 비교 카드 폭 322, 디자인 4차 한 줄 배치, 화면 대조 — 2026-10-08 develop 반영
- [x] PR2 후속 2 `fix/t21-compare-card-design-answers` — Claude Design 4차 확인 답(규격 17) 반영: 비교 카드 값 단위를 제목 줄로, 값 칸 공통 폭 최소 64, 막대 40 미만 숨김, 판정 160 / 184, 기준선 줄 16 — 2026-10-08 develop 반영
- [x] PR2 후속 3 `fix/t21-compare-card-row-spacing` — Claude Design 수정(2026-10-08c) 반영: 비교 카드 행 간격 고정(일반 8 · 한 줄 4) + 세로 가운데(남는 1px 위), 막대 숨김 시 기준선 안내 줄 숨김 — 2026-10-08 develop 반영
- [x] PR3 `feature/t21-dashboard-chart` — 추이 차트 + 툴팁 — 2026-10-08 develop 반영 (CI 없이 로컬 검증, DEBT_LOG)
- [x] PR3 후속 `test/t21-chart-design-answers` — Claude Design 규격 18(10-08d) 답 기록(6건 모두 앱과 같음), 모든 값 0 · 빈 차트 축 없음 테스트 — 2026-10-08 develop 반영 (CI 없이 로컬 검증, DEBT_LOG)
  - 4 시리즈 · 마커 · 파선 · 선 끝 라벨 겹침 피하기 · 범례, 정상 아닌 몰 마커 #B4ABA0 · 범례 선 #DCD6CD (규격 2)
  - X축: 오늘 = 시간대별, 그 외 일별 (1g), 7일 이하 모든 점 마커 · 그 외 끝점만 (1h)
  - 갱신 중 선 #C9BFB1 (2c), 처음 받기 = 축 없이 「데이터를 받는 중입니다 · n / m곳 완료」 + 진행 막대 160 × 6 (2d), 정상 0곳 문구 (2i), 점 1개 (2j)
  - 툴팁(창 안 겹친 위젯): 안내선 · 마커 10 + 흰 테두리, 값 큰 순서 · 정상 아닌 몰 맨 아래 상태 글자 (2e), 왼쪽 뒤집기 (2e · 2f), 카드 밖 넘침 (2g)
  - 테스트: 축 눈금 · 라벨 위치 · 툴팁 뒤집기 (offscreen)
- [x] PR4 `feature/t21-period-picker` — 기간 선택 — 2026-10-08 develop 반영 (CI 없이 로컬 검증, DEBT_LOG)
- [x] PR4 후속 `fix/t21-today-range-design` — Claude Design 규격 19(10-08e) 반영: 시각 팝업 334 · 콤보 100, 종료 목록 · 시작 이하 막기 · 자동 맞춤, 「오늘」 고른 시작부터, 빈 범위 「범위 없음」 — 2026-10-08 develop 반영 (CI 없이 로컬 검증, DEBT_LOG)
- [x] PR4 후속 2 `fix/t21-empty-range-text` — Claude Design 답(10-08f): 빈 범위 문구를 그때 시각으로(몰 설명 · 차트 본문), 비교 카드 setPeriodRange — 2026-10-08 develop 반영 (CI 없이 로컬 검증, DEBT_LOG)
  - 기간 입력칸(오늘 · 직접 지정에서만, 팝업 열리면 테두리 #9A6B3F) + 오른쪽 캡션 「14일 · 비교: …」 (규격 9 · 14)
  - 날짜 팝업: 두 달 · 365일 막기 · 자동 열림 + 직전 기간 미리 선택 · 취소 복귀 (3a ~ 3c), 안내 문구(dHint) (규격 14), 종료일 전 확인 버튼 비활성, 읽기 전용 날짜 칸, 창 오른쪽을 넘으면 입력칸 오른쪽 끝에 맞춤 (규격 9)
  - 「오늘」 시각 팝업: 현재 이후 막기 · 「현재 14:32」 항목 (2b), 콤보 목록 항목 28 · 최대 7개
  - 테스트: 날짜 고르기 순서 · 막힌 날짜 · Esc/Enter · 팝업 위치 (offscreen)
- [x] PR5 `feature/t21-dashboard-screen` — 화면 조립과 데이터 받기 — 2026-10-09 develop 반영 (CI 없이 로컬 검증, DEBT_LOG)
  - ui/dashboard 컨트롤러: QtConcurrent로 몰별 받기 · 기간 변경 시 결과 버리기 · 마지막 성공 저장, 지표 변경 = 다시 계산만
  - 대시보드 패널, 사이드바(로고 · 지표 4 + 기타), 헤더 제목
  - 도구 줄: 새로고침 버튼 비활성 「새로고침 중」 (규격 10), 상단 캡션 「처음 데이터를 받는 중…」 · 「기간 변경 — 다시 받는 중…」 (2d · 3d)
  - 상태 표시줄 문구 · 분모/분자 (규격 16), 경로 가운데 말줄임 (규격 12) — 상태 표시줄은 오른쪽 말줄임 · 잘렸을 때만 툴팁으로 답 받음(*답 받음 (2026-10-09a 규격 20)* 1)
  - 「폴더 열기」 → 파일 탐색기에서 `.ini` 폴더 열기
  - 창 기본 1440 × 860(창 틀까지 `QScreen::availableGeometry()` 안으로 줄임 — *답 받음 (2026-10-09a 규격 20)* 3) · 최소 1229 × 709 (규격 1), main.cpp 조립
  - 앱 종료 시 진행 중 요청을 모두 취소한 뒤 대기 — 데모 `loading` 상태는 취소될 때까지 끝나지 않는다 (`SageDemoMallSalesSource::waitForCancel`)
  - 데모 소스 기준일을 정하는 방법(자정 넘김) 결정 — 지금은 생성자에서 한 번 받아, 앱을 켠 채 자정이 지나면 「오늘」 요청이 `SAGE_MALL_ERROR_FUTURE_DATE`로 실패한다. 방법은 PR5 착수 때 사용자와 정한다
  - 컨트롤러가 `SageDemoMallSalesSource::demoSales`를 직접 부르게 되면 기준일 뒤 날짜 검사를 그 안으로 옮긴다 — 지금은 `fetchMallSales`만 막고, `demoSales`에 기준일 뒤 날짜가 들어오면 `QList::at`이 범위를 벗어난다 (PR1 리뷰 S1)
  - 툴팁이 떠 있는 상태에서 배치 변경 시 위치 갱신 확인(조상 이동 감지) — `SageSalesTrendChart::moveEvent`는 차트가 카드 안에서 움직일 때만 불려, 카드 · 패널만 움직이면 툴팁이 이전 위치에 남는다 (PR3 리뷰 S1)
  - 「오늘」 빈 범위(`SageSalesPeriodRange::isEmpty`)면 요청하지 않고 연동된 몰을 `SageMallSalesState::EmptyRange`로, 상태 표시줄 「오늘 hh:00 ~ hh:00 · 범위가 비어 있어 요청하지 않음」 — hh는 그때 시각(빈 범위의 시작 시각), 문구에 시각을 직접 쓰지 않고 `SageSalesFormatter::hourLabel`로 채운다 (10-08f 스크립트 :809, 규격 19 v3 :57). 대시보드 패널은 `SageMallCompareCard`에도 `setPeriodRange`를 넘긴다. PR5 패널 테스트에서 빈 범위일 때 비교 카드 몰 설명 시각까지 확인한다(빈 범위 문구 브랜치 리뷰 S2)
  - 대시보드 패널은 `SageSalesPeriodBar`의 `periodChanged`만 쓰고 내부 위젯 접근자(`pillBar` · `periodField` · `dateRangePopup` · `hourRangePopup` — 테스트용)를 쓰지 않는다 (`coding-design/references/ui-composition.md` 소유 규칙 2, PR4 리뷰 S2)
  - 테스트: 컨트롤러(취소 · 분모/분자), 패널 · 메인 창 테스트 갱신
- [x] PR5 후속 `fix/t21-screen-design-answers` — Claude Design 규격 20(10-09a) 반영: 상태 표시줄 좌우 여백 24 · 오른쪽 말줄임 + 잘렸을 때 툴팁(`SageElidedLabel`), 「마지막 동기화 없음」 · 「연동된 쇼핑몰 없음」, 미연동 행 설명 가운데 말줄임, 창을 띄운 뒤 가용 영역에 맞춤 — 2026-10-09 develop 반영 (CI 없이 로컬 검증, DEBT_LOG)
- [x] PR5 후속 2 `fix/t21-window-fit-top` — Claude Design 규격 20 8차(10-09b) 반영: 가용 영역이 최소 창보다 작으면 위 · 왼쪽 끝에 맞춤, 연동 0곳 + 빈 범위 우선순위 테스트 — 2026-10-09 develop 반영 (CI 없이 로컬 검증, DEBT_LOG)
- [x] PR5 후속 3 `fix/t21-chart-hover-cache` — 차트 hover 끊김: 눈금 · 선만 보관 그림(글자 · 안내선 · hover 점은 직접 그림, ClearType 유지), 위치 계산 보관, 칸 이동은 이전 · 새 띠만 다시 그림. Release 365일 칸 이동 157 → 1.1ms, Debug 3,026 → 17ms. 선 겹침 픽셀 채널 ±1 차이는 사용자 수용(2026-10-09) — 2026-10-09 develop 반영 (CI 없이 로컬 검증, DEBT_LOG)
- [x] PR5 후속 4 `feature/t21-demo-ini-first-run` — 고객(맥) 데모 배포: 사용자 설정 폴더에 `sageremy.ini`가 없으면 처음 실행 때 `sageremy.ini.example` 내용(리소스)으로 만듦, 있으면 그대로, 실패 시 미연동 + 경고 — 2026-10-09 develop 반영 (CI 없이 로컬 검증, DEBT_LOG)
- [x] PR6 `refactor/t21-remove-login` — **PR7 다음에 한다.** 로그인 화면 · 기능만 빼기, 코드는 남김 (사용자 결정 2026-11-09 두 번째 — 같은 날 앞선 「로그인 기능 전체 삭제」와 이전 PR6 「시작 시 로그인 창」(`feature/t21-startup-login`)을 대체)
  - 뺄 것(연결을 끊고 해당 코드만 삭제): 헤더(`SageHeaderPanel`)의 사용자 라벨 · 역할 배지 · 로그인/로그아웃 버튼 · `SageAuthSession` 의존 · `loginRequested`(헤더 오른쪽은 비워 둠, 제목 · 분류 · 높이 · 여백은 그대로), 사이드바(`SageSidebarModel` · `SageSidebarPanel`)의 「비밀번호 변경」 · `SageSidebarRole::LoginRequired` · `SageAuthSession` 의존 · `passwordChangeRequested` · 로그아웃 상태 경고(「기타」에는 몰 연결 확인 3개만), 메인 창의 `SageUserService` · `SageAuthSession` 인자와 로그인 · 비밀번호 변경 창을 여는 slot, `main.cpp`의 DB 준비(`SageDbConfig::buildDefaultConfig` · `SageSchemaInitializer::prepare`) · 사용자 저장소 · 해시 · 서비스 조립 · `ensureDefaultAdmin`과 처음 관리자 비밀번호 알림 · `SageAuthSession`, `tests/app/SageLoginFlowTest`, 캡처 도구(`tools/dialog-capture/capture.py`)의 로그인 단계, 이 연결 끊기로 쓰는 곳이 0이 된 화면 상수(`SAGE_UI_LOGIN_BTN` · `SAGE_UI_LOGOUT_BTN` · `SAGE_UI_ROLE_ADMIN` · `SAGE_UI_ROLE_USER` · `SAGE_UI_CHANGE_PW_MENU` · `SAGE_UI_LOGIN_REQUIRED` · `SAGE_HEADER_GAP` · `SAGE_LOGIN_BTN_WIDTH` · `SAGE_USER_LABEL_WIDTH`)
  - 남길 것(코드 · 테스트 그대로, 쓰는 곳 없음): core/auth 전체(`SageAuthSession` · `SageUserService` · `ISageUserRepository` · `ISagePasswordHasher` · `SageUserDto`), infra/auth(`SagePbkdf2PasswordHasher` · `SagePasswordHashDefine.h`), `infra/db` 전체(`SageDbConfig` · `SageDbConnection` · `SageSchemaInitializer`(SageUser 스키마 그대로) · `SageUserRepository`), `SageLoginDlg` · `SagePasswordChangeDlg`, 그 단위 테스트(tests/core/auth · tests/infra/auth · tests/infra/db · `SageLoginDlgTest` · `SagePasswordChangeDlgTest`)와 두 창 테스트가 쓰는 `tests/ui/SageTestAuth.h`, 이 클래스들이 쓰는 상수(`SAGE_UI_LOGIN_*` · `SAGE_UI_CHANGE_PW_*` · `SAGE_DEFAULT_ADMIN_ID` 등). `main.cpp`만 쓰던 `SAGE_UI_INITIAL_ADMIN_PW_FORMAT`도 남긴다 — 다시 붙일 때 처음 관리자 비밀번호 알림에 필요하고, `SageMessageBoxDlgTest`가 긴 본문 예로 쓴다. CMake 타깃 · 링크(`Qt::Sql` 등)는 그대로. `SageMallConnectionDlg`가 빌려 쓰는 `SAGE_PASSWORD_DLG_LABEL_WIDTH` · `SAGE_LOGIN_DLG_BTN_WIDTH`는 이름 그대로(Claude Design 답 때 정리). 다시 붙일 때 확인할 곳은 DEBT_LOG [2026-11-09] 「쓰는 곳 없음」 항목
  - 착수 때 정한 것 (사용자 결정 2026-11-09): 앱은 시작 때 DB를 열지 않는다(`sageremy.db`를 만들지 않음). 스키마는 바꾸지 않는다 — 사용자 테이블을 빼지 않고 초기화 코드도 쓰는 곳 없이 남는다. 이미 사용자 PC에 있는 `sageremy.db`는 건드리지 않는다(지우는 코드 없음). `SageLoginFlowTest`는 지운다 — 조립에 `writeExampleFileIfMissing` 호출을 넣을지(`feature/t21-demo-ini-first-run` 리뷰 S1)는 해당 없음
  - 확인: `git grep -nE "SageAuthSession|SageUserService|SageLoginDlg|SagePasswordChangeDlg" -- SageRemy/main.cpp SageRemy/ui/ui/window SageRemy/ui/ui/panels SageRemy/ui/ui/models` 0건, `git grep -nE "LoginRequired|passwordChangeRequested|loginRequested" -- SageRemy tests` 0건, 빌드 경고 0 · ctest 통과
  - `SageLoginDlg` · `SagePasswordChangeDlg`는 남기므로 T20 위반 목록의 해당 항목도 남는다 — PR8의 T20 재점검 때 그대로 다룬다
  - 2026-11-10 develop 로컬 반영 (push 안 함, CI 없이 로컬 검증 — Windows Debug 경고 0 · ctest 45/45 · check_rules 0). 리뷰 3회 — 1회차 반려(Major 1: CI verify-package가 `sageremy.db`를 확인 → `sageremy.ini`로, 사용자 승인 · Minor 4), 2회차 통과 Minor 2, 3회차 통과 Minor 0, 모두 고침. 캡처 도구는 CI(screenshots.yml)에서만 돌아 로컬에서 확인하지 않았다 — DEBT_LOG, PR8 하위 항목
- [x] PR7 `refactor/t21-remove-workflow` — **PR6보다 먼저 한다** (사용자 결정 2026-11-09 — 워크플로 인터페이스의 `isLoginRequired()`가 함께 사라져 로그인 제거가 작아진다). core/workflow 전체, 워크플로 패널 · 컨트롤러 · 결과/기록 model · 결과 표 delegate, 관련 상수 · 테스트 삭제. 확인: `git ls-files SageRemy tests | grep -i workflow` 0건, 빌드 · ctest 통과
  - 2026-11-09 develop 로컬 반영 (push 안 함, CI 없이 로컬 검증 — Windows Debug 경고 0 · ctest 46/46 · check_rules 0). 리뷰 3회 모두 통과 — 1회차 Minor 6 · 2회차 Minor 1(`ListBold` 삭제) 고침, 3회차 Minor 1(PretendardBold 등록)은 회차 상한으로 DEBT_LOG [2026-11-09] 패턴불일치 (결과는 *확인한 사실* 2026-11-09)
  - `SageTableTotalBar`가 쓰는 `SageResultTotalCell` · `SageResultTotalRole` · `SageColumnAlign`(`core/workflow/SageWorkflowResultTable.h`)과 `SAGE_UI_AMOUNT_EMPTY_MARK` · `SAGE_UI_STATUS_CARD_OPEN_FOLDER`는 지우지 말고 알맞은 위치로 옮긴다 (PR2 리뷰 R4) — 결론(2026-11-09): 세 타입은 `ui/models/SageResultTotalCell.h`로 옮겼다. 두 상수는 `SageDefine.h`에 그대로 둔다 — `SAGE_UI_AMOUNT_EMPTY_MARK`는 `SageMallSalesTableModel` · `SageMallCompareCard` · `SageSalesKpiStrip`, `SAGE_UI_STATUS_CARD_OPEN_FOLDER`는 `SageStatusCard` · `SageMallSalesTableDelegate`가 쓰는 ui 여러 곳의 화면 문자열이라 한 모듈 옆 `Sage*Define.h`로 옮길 자리가 없다
  - `coding-design/references/ui-composition.md`의 「사이드바 트리는 등록부의 핸들러 목록으로 만든다」와 완료 기준 D(워크플로 1종 추가 = 4곳)는 워크플로 삭제와 함께 다시 쓴다 — 사이드바는 이미 지표 목록이다 (PR5 리뷰 R2)
  - `SageFileDropFilter`(`ui/ui/window/SageFileDropFilter.cpp` · `.h`)는 쓰는 곳이 없다 — 파일 · `SageRemy/ui/CMakeLists.txt` 등록 두 줄 · `coding-design/SKILL.md` 폴더 구조도 `window/` 줄의 언급을 함께 지운다. 이름에 workflow가 없어 위 확인 명령(`git ls-files SageRemy tests | grep -i workflow`)에 잡히지 않는다 (PR5 리뷰 R6)
- [x] PR8 `docs/t21-dashboard-close` — 스킬 동기화(`design-values.md` · 위젯 목록 · 타깃 표), 스크린샷 `docs/screenshots/T21/`(1440 × 860 · 1280 × 800 · 1229 × 709 · 상태 조합), T21 → done/, T20 재점검
  - 스킬 동기화 나머지와 책임 재측정 (`sageremy-plan` *주제를 끝낼 때* 1)
    - 2026-11-10 `docs/t21-dashboard-close` (문서만, develop 반영은 메인 세션) — `design-values.md`에 *T21 매출 대시보드 값* 122개(근거 = 이 파일의 규격표 · *확인한 사실* · *Claude Design 답*, 근거 미기록 0, 기하 공통 상수 · `SAGE_MALL_CONNECT_DLG_WIDTH`(T22 답 대기)는 넣지 않음), `screens.md` *대시보드* 절과 *몰 연결 확인 창 (T22)* 「답 대기」, sageremy-ui SKILL.md 폰트 표에 `Kpi` · `CaptionStrong`, `style-scope.md` 콤보 스크롤바를 답(Qt 기본)으로, coding-design 폴더 구조도 · `cmake-targets.md` 타깃 표를 코드에 맞춤(`sage_common` · `infra/file`은 아직 없음, `sage_ui`의 `Qt::Concurrent` PRIVATE). 책임 재측정(완료 기준 A)은 보고만 — 둘 이상: `SageMainWindow` · `SageDashboardPanel` · `SageDashboardController` · `SageSalesPeriodBar` · `SageSalesTrendChart`, 나눌 주제는 사용자에게 제안 (코드 안 고침)
  - [x] 쓰는 곳이 없어진 `PretendardBold.ttf` 등록 해제와 sageremy-ui SKILL.md 폰트 문장 정정 — DEBT_LOG [2026-11-09] 패턴불일치 (PR7 3회차 리뷰 R1). 등록을 빼면 화면 대조로 확인한다
    - 2026-11-10 `refactor/t21-unregister-pretendard-bold` develop 로컬 반영 (push 안 함, Windows Debug 경고 0 · ctest 45/45, 리뷰 1회 통과 Minor 2 고침). 화면 대조 대신 확인 테스트로 확인(사용자 승인 2026-11-10) — `SAGE_FONT_RESOURCES` · `SAGE_FONT_FILES`에서 등록 해제(ttf는 남김), 확인 테스트 `SageFontRegistryTest::catalogRolesResolveToRegisteredFontFiles`(역할별 패밀리 + 실제 잡힌 파일의 OS/2 `usWeightClass` = 역할 굵기), sageremy-ui SKILL.md 폰트 표 · 등록 파일 문장 정정, DEBT_LOG 해결됨
  - [x] 기간 줄 캡션 말줄임을 새 위젯으로 통일 — `SageSalesPeriodBar`의 `eventFilter` · `elideCaption`을 `SageElidedLabel`로 바꾼다 (`fix/t21-screen-design-answers` 리뷰 R1) — 바꾸면 캡션에 「잘렸을 때만 툴팁」이 새로 생기므로 착수 때 넣을지 먼저 묻는다 (리뷰 2회차 S2)
    - 2026-11-10 `refactor/t21-period-caption-elided-label` develop 로컬 반영 (push 안 함, Windows Debug 경고 0 · ctest 45/45 · SageSalesPeriodBarTest 38/38, 리뷰 1회 통과 Minor 1 고침 — 「오늘」 단계도 캡션 폭 80을 먼저 확인). 툴팁은 넣는다(사용자 승인 2026-11-10 「바꾼다 (툴팁 생김)」). 캡션 라벨을 `SageElidedLabel` `SecondaryCaption`으로 바꾸고 `eventFilter` · `elideCaption` · `m_captionText`를 지움, `caption()`은 `fullText()`. 잘리는 폭은 그대로 — 캡션 라벨은 테두리 없음(`QFrame::NoFrame`) · `margin` 0 · `indent` -1이고 `SageStyle::polishLabel`의 `SecondaryCaption`은 폰트 · 글자색만 정해 `contentsRect().width() - max(indent(), 0)` = `width()`. 테스트 `SageSalesPeriodBarTest::captionElidesWithFullTextToolTipOnlyWhenNarrow`
  - git-workflow 브랜치 전략 표에 `test/*` · `chore/*` 접두사를 넣을지 정한다 (선례: `test/t21-chart-design-answers`, PR_LOG의 `chore/` 11건 — PR3 후속 리뷰 S1)
    - 2026-11-10 `docs/t21-dashboard-close` — 넣음(사용자 결정 2026-11-10 「넣는다」). 브랜치 전략 표 · 흐름 그림에 `test/*` · `chore/*`, 커밋 타입과 짝(`feature/*` = `feat`, `style`만 짝 없음)
  - [x] 비교 카드 최소 창 넘침 — 4차로 해결(한 줄 배치, 2026-10-08 `fix/t21-kpi-table-design-match`). 4차 확인 답 반영(2026-10-08 `fix/t21-compare-card-design-answers`)
  - [x] 표 헤더 · 합계 줄 굵기 — 열별 정렬 · SemiBold 600, 합계 줄 600, 헤더 아래선으로 처리 (2026-10-08 `fix/t21-kpi-table-design-match`, *화면 대조 뒤 사용자 결정*)
  - [x] *Claude Design 답*의 *남은 것* — 행 간격 · 기준선 위 간격과 그림(space-evenly)의 차이, 막대를 숨긴 한 줄 배치의 안내 줄. 10-08c 규격 17 추가 답으로 해결 — 고정 간격 + 세로 가운데, 막대를 숨기면 안내 줄도 숨김 (2026-10-08 `fix/t21-compare-card-row-spacing`, *Claude Design 답 (2026-10-08 규격 17 추가)*)
  - 스킬 동기화에 PR2 관례 포함: `widgets.md`의 `SageTableView` 행에 「다른 칸에서 놓으면 누른 칸 delegate에 놓기를 넘김」(PR2 리뷰 S1), 새 공용 조각 `SageTitledCard` · `SageTableRowPainter` · `SageMallStateStyle` · `SageSeriesMarker` · `SageBadgePainter`
    - 2026-11-10 `docs/t21-dashboard-close` — `widgets.md` *T21 · T22에서 만든 위젯 · 공용 조각*에 넣음, `SageTableView` 행에 놓기 넘김(`mouseReleaseEvent`)
  - [x] 스크린샷: 최소 창 차트 카드 범례 4곳 모두 긴 상태 글자 조합 확인 — 긴 상태 범례가 제목과 겹칠 수 있다 (PR3 리뷰 S2)
    - 2026-11-10 확인 — **겹친다**(*확인한 사실* 2026-11-10 스크린샷). Claude Design에 규격을 요청하기로 함(사용자 결정 2026-11-10) → *범위 밖*, DEBT_LOG [2026-11-10] 디자인 답 대기
    - 2026-11-10 `fix/t21-chart-legend-compact` — Claude Design 답(*Claude Design 답 (2026-11-10 범례)*)대로 고침: 전체 범례가 안 들어가면 4개 항목 모두 상태 글자(「갱신 중」 포함)를 뺀 범례, 제목과 사이 최소 24(`SAGE_CHART_LEGEND_TITLE_GAP`), 줄인 모양에서 상태 글자가 빠진 항목의 툴팁(정상 항목은 툴팁 없음 — 사용자 결정 2026-11-10) · 범례 accessible name. 테스트 `SageSalesTrendCardTest::legendKeepsStateTextWhenFullLegendFits` · `legendDropsStateTextWhenFullLegendDoesNotFit` · `compactLegendShowsStateInToolTipAndAccessibleName` · `compactLegendDropsRefreshingText` · `legendTurnsCompactOnlyWhenRuleWidthExceedsCard` · `legendModeFollowsStateChange` · `legendToolTipEventShowsOnlyCompactStateItems`(`QEvent::ToolTip` 경로). 같은 조합 재캡처 완료(c89639d — `docs/screenshots/T21/legend_1229x709_today_aov_loading.png` · `legend_1229x709_today_aov_error.png` · `legend_card_only_hour_aov_loading.png`, 값은 *확인한 사실* 2026-11-10 스크린샷 · 디자인 대조의 PR3 리뷰 S2 범례)
  - 스킬 동기화에 PR3 새 공용 조각 포함: `SageSalesChartLegend`, `SageTitledCard::setTitle` · `addTitleWidget`, `SageSeriesMarker::seriesPen` · 마커 테두리(`paint`의 테두리 펜 인자)
    - 2026-11-10 `docs/t21-dashboard-close` — 같은 절에 넣음 (`SageSalesChartLegend` · `SageSalesTrendCard` · `SageSalesTrendChart` · `SageSalesChartTooltip`, `SageTitledCard` · `SageSeriesMarker` 행)
  - 스킬 동기화에 PR4 새 위젯 · 조각 포함: `SagePeriodField` · `SageSalesPeriodBar` · `SageDateRangePopup` · `SageHourRangePopup` · `SageDateRangeCalendar` · `SageComboItemDelegate` · `SageComboArrowPainter` (PR4 리뷰 R4)
    - 2026-11-10 `docs/t21-dashboard-close` — 같은 절에 넣음. 남긴 위젯 6개 · `SAGE_UI_STATUS_CARD_IDLE` · `RUNNING`은 「쓰는 곳 없음 — 재사용 후보로 남김(사용자 결정 2026-11-09 · 2026-11-10)」
  - [x] 스크린샷: 날짜 팝업 3b의 안내 문구 · 버튼이 macOS 스크린샷(CI) + Windows 로컬 화면의 글자 폭에서 들어가는지 확인 (PR4 리뷰 S3). Linux는 범위 밖 — CI는 macOS만(사용자 결정 2026-11-10)
    - 2026-11-10 Windows 확인 — 들어간다: 안내 글자 303 ≤ 라벨 314(여유 11), 버튼 96 안. macOS는 마감 CI 스크린샷 몫
  - [x] 후보: `SAGE_UI_STATUS_CARD_OPEN_FOLDER`를 몰별 상세 표 delegate(`SageMallSalesTableDelegate`)도 쓰게 되어 이름의 `STATUS_CARD`가 쓰임과 어긋난다 — 이름을 바꿀지 착수 때 정한다 (PR7 리뷰 S3)
    - 2026-11-10 `refactor/t21-rename-open-folder-text` develop 로컬 반영 — `SAGE_UI_OPEN_FOLDER`로 바꿈(사용자 승인 2026-11-10, 보이는 글 그대로, Windows Debug 경고 0 · ctest 45/45, 리뷰 1회 통과 지적 0). 리뷰 참고: `SAGE_UI_STATUS_CARD_IDLE` · `SAGE_UI_STATUS_CARD_RUNNING`(워크플로 문구)은 앱 코드에서 쓰는 곳 0, 남긴 위젯 `SageStatusCard`의 테스트만 쓴다 — 5번 마무리의 T20 재점검 · 스킬 동기화 때 함께 본다
  - DEBT_LOG · T20 주제 파일에서 지운 파일(워크플로 · `SageLoginFlowTest`) 참조 정리 — 남긴 인증 코드 참조(DEBT_LOG [2026-11-09] 쓰는 곳 없음 항목)는 남긴다 (PR7 리뷰 S3)
    - 2026-11-10 `docs/t21-dashboard-close` — T20 *위반 목록*에 「삭제됨」 · 「대상 삭제」 표시(남은 위반은 다시 세지 않음). DEBT_LOG 열린 항목에는 지운 파일 참조가 남긴 `SageLoginFlowTest` 언급([2026-11-09] 쓰는 곳 없음 항목) 하나뿐이라 고칠 것 없음
  - [x] 화면 캡처 도구(`tools/dialog-capture/capture.py`)를 지금 앱(대시보드 · 몰 연결 확인)에 맞게 다시 짤지, 로컬 캡처로 대신할지 정한다 — DEBT_LOG [2026-11-09] 캡처 도구 검증누락
    - 2026-11-10 `chore/t21-capture-tool-dashboard` develop 로컬 반영 (push 안 함, 리뷰 1회 통과 Minor 2 고침 — 앱 값 복제는 DEBT_LOG [2026-11-10] 중복로직으로 분리, 3단계 클릭은 찾은 좌표로) — 다시 짜기로 정함(사용자 승인 2026-11-10 「지금 앱에 맞게 다시 짜기」). 단계: 1 대시보드 · 2 사이드바 쿠팡 연결 확인 창 · 3 캡션 끌어 이동 · 4 Esc 닫기, 결과 JSON에 단계별 판정과 좌표. 캡션은 대시보드에 이미 있던 같은 색 띠(합계 줄 등)를 빼고 찾는다. 로컬에서 돌리지 않음(문법 확인만), 확인은 마감 CI — DEBT_LOG [2026-11-09] 캡처 도구

## 완료 기준
- macOS CI 통과(사용자 결정 2026-11-10 — CI는 macOS만, Windows는 로컬 빌드 · ctest), `tools/rule-check/check_rules.py` 0건
- 표기 · 집계 테스트가 디자인 예시 값(규격표 5)과 같은 문자열을 낸다
- 1440 × 860 · 1280 × 800 · 1229 × 709 스크린샷이 디자인 1a · 1j · 1k와 배치가 같다 (요소 위치 차이를 측정해 *확인한 사실*에 적는다)
- 데모 상태 조합(정상 · 연동 오류 + 불러오는 중 · 미연동 · 정상 0곳)마다 스크린샷이 디자인 1e · 3e · 3f · 2i와 같은 요소를 보여 준다
- 저장소에 `core/workflow` · 워크플로 패널 · 컨트롤러 · 관련 테스트 파일이 0개 (`git ls-files SageRemy tests | grep -i workflow`)
- 각 PR의 규칙 점검 Blocker · Major 0 (PR_LOG)

## 범위 밖
- (해결 2026-11-10 `fix/t21-chart-legend-compact`) 최소 창(1229 × 709)에서 차트 카드 범례가 길면(4곳 모두 「불러오는 중」 · 「연동 오류」 등) 제목과 겹치고 끝이 잘린다 — Claude Design 답(*Claude Design 답 (2026-11-10 범례)*)대로 전체 범례가 안 들어가면 상태 글자를 뺀 범례로 바꿈. DEBT_LOG [2026-11-10] 해결됨
- 실제 쇼핑몰 API 연결 · 몰별 `.ini` 연동 정보 항목 이름 · 실제 API 사양(마켓컬리 방문고객수 제공 여부, 조회 기간 한도) — API 연결 주제로 (아직 없음, 사용자가 정한 뒤 추가)
- 최대 기간 365일 재검토 — API 조회 한도를 확인한 뒤
- 연동 설정 화면 — 사용자 결정으로 만들지 않음. 필요해지면 새 주제
- A안 카드를 쓰는 「쇼핑몰 상세」 화면 — 아직 계획 없음
- 기간 줄 `SageSalesPeriodBar::renewRangeToNow`의 `bool` 반환(상태를 바꾸면서 「마지막 날이 바뀌었는지」를 돌려줌)을 `void`로 정리하는 일 — T21 범위 밖으로 남김(사용자 결정 2026-11-10). 다음에 기간 줄을 고치는 브랜치에서 한다 (DEBT_LOG [2026-10-09] 구조불일치)

## 확인한 사실
- 2026-10-07: `.ini` 경로 — `SageDbConfig.cpp:8`이 `QStandardPaths::AppDataLocation`을 쓰고, 조직 · 앱 이름은 `CMakeLists.txt:5-6`의 `Sage` · `SageRemy` → macOS `~/Library/Application Support/Sage/SageRemy/`, Windows `%APPDATA%\Sage\SageRemy\`, Linux `~/.local/share/Sage/SageRemy/` (디자인 규격 12와 같음)
- 2026-10-07: `SageBadge`의 변형은 `Neutral` 하나뿐 (`SageBadge.h`). 콤보 목록 선택 항목은 `SAGE_COLOR_PRIMARY` 면 (`SageStyle::drawComboMenuItem`). Secondary 버튼 비활성 = 면 `SAGE_COLOR_APP_BACKGROUND` · 테두리 `SAGE_COLOR_BORDER` (`SageStyle::drawPushButtonPanel`)
- 2026-10-08 PR2 디자인에서 읽은 값 — 규격표 3에 이름이 없어 `DashboardScreenB3.dc.html`(2026-10-07 사본 `D:\ClaudeWork\SageRemy\design\`)의 마크업 · 스크립트에서 읽었다. 스킬 문서(`design-values.md`) 반영은 PR8
  - 요약 줄: `SAGE_KPI_CELL_PAD_X` = 16 · `SAGE_KPI_CELL_PAD_Y` = 12 (:157 · :169 `padding:12px 16px`), `SAGE_KPI_CAPTION_LINE_HEIGHT` = 16 (:158 · :170 `height:16px`), `SAGE_KPI_LINE_GAP` = 4 (:157 `gap:4px`), `SAGE_KPI_VALUE_TOP_OFFSET` = 2 (:159 · :176 · :186 `margin-top:2px`), `SAGE_KPI_UNIT_GAP` = 4 (:159 · :176 `gap:4px`), `SAGE_KPI_ITEM_GAP` = 6 (:163 · :170 · :180 `gap:6px`)
  - 마커: `SAGE_MALL_MARKER_BOX_SIZE` = 12 (:171 · :270 · :312 `svg width="12"`), `SAGE_MALL_MARKER_TEXT_GAP` = 8 (:269 · :311 `gap:8px`), `SAGE_MARKER_SQUARE_INSET` = 0.5 · `SAGE_MARKER_TRIANGLE_OUTSET` = 0.5 · `SAGE_MARKER_DIAMOND_OUTSET` = 1.0 (:491 · :492 · :493 `markerPath`의 `r - 0.5` · `r + 0.5` · `r + 1`)
  - 비교 카드: `SAGE_COMPARE_HEADER_GAP` = 8 (:262 `gap:8px`), `SAGE_COMPARE_BODY_PAD_Y` = 12 (:266 `padding:12px 16px`, 좌우 16은 `SAGE_CARD_PADDING`), `SAGE_COMPARE_TITLE_BAR_GAP` = 6 (:268 `gap:6px`, 처음 이름 `SAGE_COMPARE_ROW_GAP` — 4차 확인 답에서 그 이름이 행 사이 간격 8이 되어 옮김), `SAGE_COMPARE_ROW_TITLE_HEIGHT` = 18 (:269 `height:18px`), `SAGE_COMPARE_REF_LINE_WIDTH` = 1 · `SAGE_COMPARE_REF_OVERHANG` = 3 (:278 `width:1px` · `top:-3px;bottom:-3px`), `SAGE_COMPARE_REF_LEGEND_HEIGHT` = 12 · `SAGE_COMPARE_REF_LEGEND_GAP` = 6 (:288 `height:12px` · `gap:6px` — 12는 세로선 표시 높이. 줄 높이는 4차 확인 답의 `SAGE_COMPARE_REF_ROW_HEIGHT` 16)
  - 상세 표: `SAGE_DASH_TABLE_HEADER_GAP` = 12 (:295 `gap:12px`), `SAGE_DASH_MESSAGE_GAP` = 8 (:316 `gap:8px`)
  - 색: `SAGE_COLOR_SERIES_NAVER` #2F2A24 · `_COUPANG` #9A6B3F · `_CAFE24` #7A7064 · `_KURLY` #5F7F5F (:365 ~ :368 `SERIES`, 규격표 2와 같음), `SAGE_COLOR_SERIES_REFRESHING` #C9BFB1 · `SAGE_COLOR_SERIES_INACTIVE` #B4ABA0 (:385 `STALE` · `OFF`), `SAGE_COLOR_COMPARE_BAR_REFRESHING` #DCD6CD (:724 `barColor`)
  - 폰트 역할: `Kpi` = Pretendard SemiBold 22px (`SAGE_KPI_FONT_POINT_SIZE` 165, 규격표 3 · :160 · :177 `font-weight:600`, :454 `size: 22`), `CaptionStrong` = Pretendard SemiBold 12px (:164 · :181 증감 · :317 원인 `font-weight:600`, 글자 크기는 :163 · :180 · :316 `font-size:12px`)
- 2026-10-08 4차 디자인에서 읽은 값 — 규격표 3 새 3행 밖의 한 줄 배치 값 (2026-10-08 사본 `DashboardScreenB3.dc.html`): `SAGE_COMPARE_COMPACT_PAD_Y` = 8 (10-08 :294 `padding:8px 16px`), `SAGE_COMPARE_COMPACT_GAP` = 8 (10-08 :296 `gap:8px`), `SAGE_COMPARE_BAR_MIN_WIDTH` = 40 (10-08 :300 `min-width:40px`, 처음 이름 `SAGE_COMPARE_COMPACT_BAR_MIN_WIDTH` — 규격표 3 이름으로 바꿈), `SAGE_COMPARE_REF_ROW_HEIGHT` = 16 (10-08 :314 `height:16px` · :873 판정식의 `16`, 처음 이름 `SAGE_COMPARE_REF_NOTE_HEIGHT`). `SAGE_COMPARE_NORMAL_MIN_SPARE` 8은 4차 확인 답에서 삭제(*Claude Design 답* 5). 한 줄 배치의 막대 바탕 #F2EEE7 = `SAGE_COLOR_LIST_HEADER`, 상태 글자 12px #7A7064 = 캡션 · `SAGE_COLOR_SECONDARY_TEXT`, 값 SemiBold 13px = `ListStrong`. 스킬 문서(`design-values.md`) 반영은 PR8 (2026-10-08c로 바뀜: 여백 4, 안쪽 112 · 상수 삭제)
- 2026-10-08: 최소 창(1229 × 709)의 비교 카드 = 바깥 322 × 160 — 디자인 :692 `chH = max(120, …)`가 최소 창에서 120(그림 영역), 카드 = 120 + 제목 줄 38 + 테두리 2. 본문 120 − 여백 8 × 2 = 104 ≥ 행 20 × 4 + 기준선 안내 16 = 96이라 한 줄 배치로 넘치지 않는다 (테스트 `SageMallCompareCardTest::minimumWindow*FitsInCompactRows`) (2026-10-08c로 바뀜: 여백 4, 안쪽 112 · 상수 삭제) (10-08d 규격 18: 그림 영역은 실제 카드 크기 기준 — 최소 창에서 121, 차트 카드 · 비교 카드 높이 161)
- 2026-10-08: CI clang-tidy는 테스트 .cpp까지 모든 .cpp를 검사한다 (`build.yml:262`). Qt Test `<함수>_data`는 `.clang-tidy` `MethodIgnoredRegexp`로 예외 처리했다. 로컬에는 compile_commands.json이 없어 VS 번들 clang-tidy 22.1.3을 수동 플래그로 돌렸으므로 CI static-analysis 결과와 다를 수 있다
- 2026-10-08: 비교 카드 행 묶음의 세로 위치 — 1440 화면은 디자인 10-08c와 막대 세로 위치가 같고, 최소 창(카드 322 × 161)에서는 앱이 1px 위에 있었다 (쿠팡 막대 y 디자인 83 · 앱 82, 전환율 49 · 48, CAFE24 97 · 96, 메인 세션 측정). 디자인 HTML(Chrome)의 `justify-content:center`는 남는 높이가 홀수면 위쪽에 1px를 더 주고, 앱 `itemRects`는 남는 높이 ÷ 2를 내림해 위에 두었다. 사용자 결정(2026-10-08): 디자인처럼 남는 1px를 위쪽에 준다 — 위 여백 = 남는 높이 ÷ 2 올림 (`SageMallCompareCard::itemRects`의 `qCeil`, 테스트 `SageMallCompareCardTest::oddSpareHeightGoesToTop`)
- 2026-10-08 PR3 디자인에서 읽은 값 — 규격표 3에 이름이 없어 10-08c `DashboardScreenB3.dc.html`의 마크업 · 스크립트(줄 번호는 10-08c 사본)에서 읽었다. 스킬 문서(`design-values.md`) 반영은 PR8
  - 차트: `SAGE_CHART_AXIS_LABEL_GAP` = 8 (:707 `lx: plotX0 - 8`), `SAGE_CHART_LABEL_OFFSET` = 16 (:725 `endX + 16`), `SAGE_CHART_LABEL_MIN_GAP` = 16 (:722), `SAGE_CHART_LEADER_START_OFFSET` = 6 · `SAGE_CHART_LEADER_END_OFFSET` = 12 (:725 `endX + 6` · `endX + 12`), `SAGE_CHART_LEADER_WIDTH` = 1 (:221), `SAGE_CHART_TEXT_LINE_HEIGHT` = 14 (:228 · :231 · :234 `line-height:14px`, :707 `− 7` · :725 `− 11` = − 7 − 4), `SAGE_CHART_X_TICK_LENGTH` = 4 (:712 `plotY1 + 4`), `SAGE_CHART_X_LABEL_OFFSET` = 8 (:712 `plotY1 + 8`), `SAGE_CHART_X_LABEL_WIDTH` = 80 (:231 `width:80px`), `SAGE_CHART_LINE_WIDTH` = 2 (:219), 파선 6/4 · 점선 1/4 (:401 · :402), `SAGE_CHART_GRID_THICKNESS` · `SAGE_CHART_GUIDE_WIDTH` = 1 (:211 · :217), `SAGE_SALES_CHART_HEADROOM_RATIO` = 1.05 · `SAGE_SALES_CHART_Y_TICK_INTERVALS` = 4 (:702 · :703), `SAGE_SALES_CHART_TICK_TOLERANCE` = 1e-9 (:707), X 눈금 간격 7→1 · 15→2 · 24→3 · 45→7 · 120→14 · 그 밖 30 (:708, `SAGE_SALES_CHART_X_TICK_POINT_LIMITS` · `_INTERVALS` · `_WIDEST_INTERVAL`), 점 1개 = 가운데 (:704, `SAGE_SALES_CHART_SINGLE_POINT_COUNT`), 모든 점 마커 7칸 이하 (`SAGE_SALES_CHART_ALL_MARKERS_MAX_POINTS`, *Claude Design 답 (2026-10-08 규격 18)* 1 — 10-08d :716 `dense = n <= 7`). 이 동작 값들은 픽셀 값이 아니므로 `SageDesignDefine.h`가 아니라 `core/core/dashboard/SageDashboardDefine.h`에 둔다 (PR3 리뷰 R5)
  - 범례: 선 칸 24 × 12 · 선 안쪽 1 (:203 `svg width="24" height="12"` · `M1 6h22`), 글자와 사이 6 (:202 `gap:6px`), 항목 사이 · 제목과 사이 16 (:199 `gap:16px`), 정상 아닌 몰 선 #DCD6CD (`SAGE_COLOR_LEGEND_LINE_INACTIVE`, :729)
  - 빈 차트: 줄 사이 8 (:237 `gap:8px`), 진행 막대 위 4 (:241 `margin-top:4px`), 제목 14 SemiBold #6E655B · 본문 12 #7A7064 (:238 · :239), 막대 바탕 #EDE8E0 · 채움 #9A6B3F (:241)
  - 툴팁: 여백 12 (`SAGE_CHART_TOOLTIP_PADDING` = `SAGE_CARD_ROW_GAP`, :246), 구분선 위아래 8 (:251), 칸 사이 8 (:247 · :253 `gap:8px`), 테두리 #C9BFB1 (`SAGE_COLOR_CHART_TOOLTIP_BORDER`, :246), 위로 올림 8 (`SAGE_CHART_TOOLTIP_LIFT`, :746 `plotY0 - 8`), 차트 안쪽 4 (`SAGE_CHART_TOOLTIP_EDGE_INSET`, :742 · :743)
- 2026-10-08 PR4 디자인에서 읽은 값 — 규격표 3 이름 밖 값은 10-08d `DashboardScreenB3.dc.html`의 마크업 · 스크립트에서 읽었다(줄 번호는 10-08d 사본). 스킬 문서(`design-values.md`) 반영은 PR8
  - 입력칸: 알약 줄 · 입력칸 · 캡션 사이 12 (:51 `gap:12px`, `SAGE_PERIOD_FIELD_GAP`), 안쪽 여백 10 · 글자와 화살표 사이 8 (:64 `padding:0 10px;gap:8px`, `SAGE_PERIOD_FIELD_PAD_X` · `SAGE_PERIOD_FIELD_ARROW_GAP`), 화살표 칸 9 × 6 (:66 `svg width="9" height="6"`, `M0.5 0.5h8L4.5 5.5z` — 기존 콤보 화살표 8 × 5와 같은 모양, `SAGE_COMBO_ARROW_BOX_WIDTH / HEIGHT`), 테두리 :858 `fieldBorder`(팝업 열림 #9A6B3F), 열린 동안 글 :857 `rangeFieldText`(종료일 전 「2023.12.05 ~」)
  - 날짜 팝업: 위치 :70 `top:36px`(입력칸 32 + 4), 테두리 #C9BFB1 = `SAGE_COLOR_BUTTON_BORDER`, 여백 16 (:71 · :95 · :103, `SAGE_POPUP_PADDING`), 두 달 사이 24 · 달 폭 252 (:71 · :73), 월 제목 줄 32 · 화살표 칸 28 (:74 · :75), 꺾쇠 8 × 12 `M6.5 1L1.5 6l5 5` · 선 2 #6E655B (:76, `SAGE_CAL_ARROW_*`), 다음 달 막힘 #DCD6CD (:835 `nextColor`), 제목 15 SemiBold = 섹션 역할 (:78), 요일 줄 24 · 12 #7A7064 (:83), 칸 36 × 32 · 13 (:86 · :88), 구분선 #EDE8E0 = `SAGE_COLOR_LIST_GRID` (:94 · :102), 날짜 줄 간격 8 (:95, `SAGE_POPUP_FIELD_GAP`), 라벨 28 · 12 #6E655B (:96), 날짜 칸 100 × 32 · 면 #F8F6F1 · 여백 10 (:97), 「~」 칸 16 · #7A7064 (:98, `SAGE_POPUP_RANGE_MARK_WIDTH`), 종료 칸 테두리 · 글자 :862 `dEndBorder` · `dEndColor`(종료일 전 #9A6B3F · 「종료일 선택」 #B4ABA0 → `SageLineEdit` `Active` 변형 · 안내 글), 아래 줄 간격 10 (:103, `SAGE_POPUP_BUTTON_GAP`), 안내 12 #7A7064 (:104), 버튼 최소 96 (:105 · :106)
  - 달 배치: 팝업 560은 테두리 포함(border-box)이라 안쪽 526 < 252 × 2 + 24 = 528 — Chrome은 두 달 칸을 251로 줄이고 날짜 격자(36 × 7 = 252)는 1px 넘친다. 앱 `SageDateRangeCalendar`도 달 폭 = (폭 − 24) ÷ 2 = 251, 날짜 칸은 달 왼쪽부터 36씩(오른쪽 달 x = 팝업 왼쪽 + 1 + 16 + 251 + 24 = 292)
  - 달력 동작: 막힘 :799 ~ :805 · :818 (`maxEndK` · `minStartK`), 고르기 :828, 칸 색 :823 ~ :826, 다음 달 :831 `atMax`, 오른쪽 달 = 종료일의 달 :535 `calFor`, 3b 화면 = `draftStart 20231205 · draftEnd 0 · calOffset -22`(오른쪽 달 2024년 12월)
  - 캡션 :646 ~ :648 `rangeText`(오늘 「비교: 어제 00:00 ~ 14:32」, 최근 「09.07 ~ 10.06 (30일) · 비교: 08.08 ~ 09.06」, 직접 지정 「14일 · 비교: …」), 안내 :863 `dHint`
  - 시각 팝업: 폭 320 (:112), 여백 16 · 줄 사이 12 (:113, `SAGE_TIME_POPUP_ROW_GAP`), 제목 「오늘 · 2026.10.07 (수)」 12 #6E655B (:114), 콤보 92 × 32 (:117 · :121), 「~」 칸 12 (:118, `SAGE_TIME_POPUP_RANGE_MARK_WIDTH`), 목록 콤보 바로 아래 · 폭 92 · 테두리 #C9BFB1 (:122), 항목 28 · 가운데 · 선택 #9A6B3F 면 흰 글자 · 막힘 #B4ABA0 (:124 · :843 `hourItems`), 안내 「현재 시각 이후는 고를 수 없습니다」 (:129) (10-08e 규격 19로 바뀜: 팝업 334 · 콤보 100 최소값 — *Claude Design 답 (규격 19)* 6)
  - 그림자 끄기: Qt 6.11 문서 `Qt::NoDropShadowWindowHint` 「Disables window drop shadow on supporting platforms.」 — 팝업 창 플래그 `Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint`
  - 콤보 목록(앱 전체, 사용자 결정 2026-10-08): Qt 6.11 소스 확인 — Fusion `SH_ComboBox_Popup`은 편집 불가 콤보에서 참이고(qfusionstyle.cpp `return !cmb->editable`), 참이면 `QComboBox::showPopup`이 `maxVisibleItems`를 무시하고 현재 항목을 콤보 위에 겹쳐 연다(qcombobox.cpp `if (!usePopup && count >= d->maxVisibleItems)`). 디자인(목록이 콤보 바로 아래 · 7개)을 따르려고 `SageStyle::styleHint`가 거짓을 돌려주고, 그러면 Qt가 메뉴형 delegate 대신 `QComboBoxDelegate`를 쓰므로 `SageStyle::polish`가 `SageComboItemDelegate`(그리기는 `SageStyle` `CE_MenuItem`)를 넣는다. 목록 위 끝은 `SC_ComboBoxListBoxPopup` 높이 + 1로 콤보 아래 끝(32)에 붙인다(Qt는 `bottomLeft()` = 31에 연다)
- 2026-10-08 PR5 디자인에서 읽은 값 — 줄 번호는 10-08f 사본(규격 = `SageRemy Dashboard B v3.dc.html`, 마크업 · 스크립트 = `DashboardScreenB3.dc.html`). 스킬 문서(`design-values.md`) 반영은 PR8
  - 창: 기본 클라이언트 1440 × 860, `QScreen::availableGeometry()`보다 크면 그 안으로 · 최소 1229 × 709 (v3 :420 · :421, 규격표 3 `SAGE_MAIN_WINDOW_*`). 앱은 띄운 직후 창 틀까지 가용 영역 안으로 줄이고 가운데에 둔다 — 남는 공간이 없으면 위 · 왼쪽 끝(`SageMainWindow::fitToAvailableScreen` · `fittedClientGeometry`, 2026-10-09a 규격 20 · 10-09b 8차)
  - 배치: 콘텐츠 여백 20/24 (:50 `padding:20px 24px` = `SAGE_CONTENT_PAD_Y` · `_X`), 도구 줄 32 · 칸 사이 12 (:51 `height:32px;gap:12px` — `SAGE_DASH_TOOL_ROW_GAP` = `SAGE_PERIOD_FIELD_GAP`), 요약 줄 · 차트 줄 · 표 위 16 (:159 · :200 · :333 `margin-top:16px` = `SAGE_CARD_GAP`), 차트 줄 칸 사이 16 (:200 `gap:16px`), 비교 카드 320 + 테두리 (:268), 상태 표시줄 24 · 위선 #DCD6CD · 면 #F8F6F1 · 왼쪽 24 · #7A7064 · 줄바꿈 없이 넘치면 자름 (:392 `white-space:nowrap;overflow:hidden`)
  - 사이드바 (:22 ~ :37): 로고 줄 56 · 왼쪽 20 · Gmarket Sans 19 #CDC4B9, 선 1 #332C25, 목록 위 16, 항목 34, 분류 12 · 자간 1 #82786C, 선택 왼쪽 막대 3 #9A6B3F + 면 #3A3129 + SemiBold #FFFFFF(글자 시작 17 + 3 = 20), 항목 #CDC4B9. 항목 목록 :863 `navItems`(「매출 분석」 · 지표 4 · 「기타」 · 「비밀번호 변경」) — 앱 기존 사이드바 그리기와 같다
  - 헤더 (:41 ~ :49): 57(아래선 포함) · 좌우 24, 제목 19 SemiBold `{지표}` · 사이 10 · 「매출 분석」 12 #7A7064 최소 80, 사용자 최소 150 · 역할 배지 · 로그아웃 최소 68 — 앱 기존 헤더와 같다
  - 도구 줄 문구 (:144 · :883 `syncText`): 12 #7A7064, 받는 중 「처음 데이터를 받는 중…」 · 「기간 변경 — 다시 받는 중…」 · 「동기화 중…」, 아니면 「마지막 동기화 2026.10.07 14:32」(마지막 요청이 끝난 시각, 스크립트 :599 `syncTime`)
  - 새로고침 버튼 (:146 ~ :155, 규격 10 v3 :271): 높이 32 · 최소 96 · 아이콘 15 + 사이 6 (규격표 4 `SAGE_ICON_RESET_*`) · 여백 12 · 테두리 1, 받는 중 비활성 「새로고침 중」(글자 · 아이콘 #B4ABA0) — 폭 · 비활성 색은 *화면 대조 뒤 사용자 결정 (2026-10-08, PR5)* 1
  - 받는 방식 (스크립트 :585 ~ :601 `run`, 규격 15 v3 :138 ~ :140): 새로고침은 값이 있던 몰(정상 · 갱신 중)을 갱신 중으로, 나머지(오류 · 불러오는 중)는 불러오는 중으로. 기간 변경은 모두 불러오는 중(값 비움). 미연동은 요청 안 함
  - 상태 표시줄 문구 (스크립트 :800 ~ :809 `statusText`, 규격 16 v3 :146 ~ :148): 받는 중 「{처음 데이터를 받는 중|기간을 바꿔 다시 받는 중|동기화 중} — n / m곳 완료」, 끝나면 「동기화 완료 성공 수 / m곳 · 날짜 시각」 + 연동 오류 몰마다 「 · {몰} 연동 오류 — {원인}」 + 미연동 몰마다 「 · {몰} 미연동 — sageremy.ini에 연동 정보 필요」(파일 이름은 설정 경로에서), 빈 범위 「오늘 hh:00 ~ hh:00 · 범위가 비어 있어 요청하지 않음」. m = 연동된 몰 수(미연동만 뺌)
  - 미제공 판정: 디자인(:577 `statusOf`)은 몰마다 미리 알지만 앱은 받은 응답의 `m_isVisitorsProvided`로 안다 — 한 번도 받지 못한 몰은 「불러오는 중」, 한 번 받은 뒤에는 기억해 기간을 바꿔도 「미제공」
- 2026-11-09 PR7 `refactor/t21-remove-workflow` (develop c45d77f 기준, 이 주제 파일 갱신 커밋 전 수치)
  - 삭제 파일 59개 — 소스 44(core/workflow 19 · ui/workflow 2 · 패널 10 · model 9 · 결과 표 delegate 2 · `SageFileDropFilter` 2), 테스트 15(테스트 실행 파일 12개 — core/workflow 6 · `SageWorkflowControllerTest` · `SageResultTableModelTest` · 패널 테스트 4 — 와 CMakeLists · 대역 헤더). 추가 1(`ui/models/SageResultTotalCell.h`). `SageTableViewTest::rowSeparatorSkipsLastRowWhenFooterLineOverlaps` 삭제 — 지운 기본 delegate의 가로선을 보던 테스트, 마지막 행 아래선 생략은 `SageMallSalesTablePanelTest::drawsTitleRowAndStripedRows`가 계속 본다
  - diff — 소스 · 테스트(`SageRemy` · `tests`) 78 files +50 −6748, 스킬 문서 포함 91 files +147 −6870
  - 상수 — 이번 삭제로 쓰이지 않게 된 `SageDefine.h` 상수 98개 · enum 3개(`SageWorkflowType` · `SageTaskType` · `SageWorkflowTabKind`), `SageDesignDefine.h` 상수 26개 삭제. 삭제 전 두 파일에 원래 안 쓰이던 상수는 0개였다(스크립트 확인)
  - 옮긴 타입 — `SageColumnAlign` · `SageResultTotalRole` · `SageResultTotalCell` → `ui/models/SageResultTotalCell.h`, `SageResultSummaryItem` → `SageSummaryBar.h`, `SageWorkflowFilterCriteria` → `SageSearchBox.h`의 `SageSearchCriteria`(쓰지 않던 `m_field` 뺌). `SAGE_UI_AMOUNT_EMPTY_MARK` · `SAGE_UI_STATUS_CARD_OPEN_FOLDER`는 `SageDefine.h`에 그대로(남은 사용처가 대시보드 · 상태 카드 — ui 여러 곳이 쓰는 화면 문자열)
  - `git ls-files | grep -i workflow` — `.github/workflows/*` 3 · `git-workflow` 스킬 2 · `docs/plans/done/T03-workflow-core.md` · `T14-workflow-run.md`만 남음 (이름에 workflow가 든 이력 · 설정 파일)
  - `tools/rule-check/check_rules.py` 위반 0, 바뀐 소스 clang-format 통과, 추가 줄 `auto` · `delete` 0. 빌드 · ctest는 다음(테스트) 단계
- 2026-11-10 macOS 픽셀 테스트 실패 원인 (`fix/t21-macos-pixel-tests`)
  - develop 9f3a679 build run 42734849636에서 macOS debug · release 모두 `SageMallSalesTablePanelTest::headerLabelsFollowColumnAlignmentInSemiBold` · `totalBarTextIsSemiBold`와 `SageStyleTest::disabledPrimaryButtonDrawsWhiteText`가 실패했다
  - 진단 커밋 8110562(rebase 전 해시, 원격 `origin/fix/t21-macos-pixel-tests`에 있음)의 build run 42739191548 실측 — 잉크 양(ink · regular 400 · semiBold 600 · bold 700): 헤더 「쇼핑몰」 23159 · 17718 · 23159 · 23159, 합계 줄 27703 · 20988 · 27703 · 27703. 비활성 Primary 버튼 글자의 가장 밝은 점 #fffffe
  - 원인: `PretendardBold.ttf`를 등록하지 않아(T21 PR8 `refactor/t21-unregister-pretendard-bold`) 700 요청이 SemiBold 파일로 잡히고, CoreText는 그 위에 합성 굵기를 얹지 않아 600과 700이 같은 그림이 된다 — 기존 판정(600과의 차이 `<` 700과의 차이)이 같음에서 실패. 흰 글자는 CoreText 글자 합성으로 가장 밝은 점이 #fffffe(채널 1 차이)
  - 고침: SemiBold 판정을 `<=`로(700 기준과 같아도 SemiBold), 흰 글자는 채널마다 1까지 허용. 1306a6d(rebase 전 해시) build run 42741684299에서 macOS debug · release 빌드 · ctest 45/45, verify-macos-arm64-release 통과(`sageremy.ini` 생성 확인) — static-analysis만 clazy로 실패(`fix/clazy-errors`)
- 2026-11-10 스크린샷 · 디자인 대조 (T21 PR8, `docs/t21-dashboard-close`) — Windows 10 · Qt 6.11.2 Release · offscreen · HighDPI 끔 · 등록 폰트 · 데모 시각 2026-10-07 14:32, 앱 = develop 8970ea9, 디자인 캡처는 10-08 판(`D:\ClaudeWork\SageRemy\shots\T21-pr5\design`, 3b는 `T21-pr4\design` — 10-09a · b는 새로 찍지 못함). 캡처 `docs/screenshots/T21/`(16장), 비교 · 측정 `D:\ClaudeWork\SageRemy\shots\T21-pr8\`(report.md · compare · measure), 캡처 프로그램 `D:\ClaudeWork\SageRemy\scratch\pr5-capture\`
  - 완료 기준 「1440 × 860 · 1280 × 800 · 1229 × 709 배치 = 1a · 1j · 1k」: 긴 테두리선(#DCD6CD 90px 이상) 24개가 세 크기 모두 0px 일치(사이드바 구분선 x 220, 헤더선 y 56, 요약 · 차트 · 비교 · 표 카드 네 변, 상태 표시줄 위선). 세부 차이: 요약 칸 셋째 줄 +2px, 요약 칸 구분선 일부 +1(5칸 나머지 픽셀 분배로 추정), 사이드바 선택 막대 · 글자 −1 ~ −2, 글자 폭(Windows Qt vs Chrome — 알약 누적 −6, 캡션 −5 / −13, 상태 표시줄 문장 +10 ~ +21), 3b 날짜 칸 102(디자인 100), 1229 비교 카드 한 줄 배치 막대 끝 +4 · +2. 의도한 차이: 금액 전체 자리(2026-10-07), 헤더 오른쪽 · 「기타」(PR6), 미연동 안내 가운데 말줄임(10-09a 규격 12). 원인 미확인: 셋째 줄 +2 · 구분선 +1 · 사이드바 −1 · 날짜 칸 102 · 막대 끝
  - 완료 기준 「상태 조합 1e · 3e · 3f · 2i 요소」: 영역별 요소 묶음 수가 디자인과 같고 긴 테두리선 23 ~ 26개 일치 — 맞음
  - PR3 리뷰 S2 범례: 최소 창 차트 카드(622 폭)에서 간격(범례 왼쪽 − 제목 글자 끝)이 불러오는 중 −59 ~ −124(범례 폭 578 < sizeHint 594라 16px 잘림), 연동 오류 · 범위 없음 −35 ~ −100, 미연동 · 미제공 +17 ~ −48, 갱신 중 +5 ~ −67, 정상 +59 ~ +173. 1440에서는 겹치지 않음. 계산상 창 폭 1369 이상이면 최악 조합도 겹치지 않음
    - Claude Design 답(2026-11-10) 정정: 가장 긴 경우는 「불러오는 중」(디자인 측정 약 165px 겹침)이고, 124px 겹침은 「연동 오류」 경우(디자인 측정 약 123px)다. 위 앱 측정의 「불러오는 중」 −124는 범례가 16px 잘린 폭(578)으로 잰 값이다
    - 고친 뒤 재캡처(`fix/t21-chart-legend-compact` c89639d — `docs/screenshots/T21/legend_1229x709_today_aov_loading.png` · `legend_1229x709_today_aov_error.png` · `legend_card_only_hour_aov_loading.png`): 1229 × 709 「불러오는 중」 · 「연동 오류」 모두 범례 폭 346 = sizeHint(줄인 범례), 제목 글자 끝과 범례 사이 108, 오른쪽 여백 17. 측정 로그 `D:\ClaudeWork\SageRemy\logs\t21-pr8\capture-run.log`의 범례 측정 15줄 모두 범례 폭 = sizeHint
  - PR4 리뷰 S3 3b: 팝업 560 × 380 같음, 위치 x −6(알약 글자 폭 누적), 「취소」 · 「확인」 0px 일치, 안내 문구 303 ≤ 314

## 결과
- 2026-10-07 ~ 2026-11-10, PR 없이 `develop`에 squash merge (PR1 ~ PR8 · 후속, 브랜치와 develop 커밋은 *작업* 절과 PR_LOG). 앱은 로그인 없이 시작해 바로 B안 매출 대시보드(데모 데이터)를 연다 — 지표 4종 · 기간(오늘 시각 · 최근 7 · 30일 · 직접 지정) · 요약 줄 · 추이 차트 · 몰 비교 카드 · 몰별 상세 표 · 상태 표시줄. 워크플로 코드 전체 삭제(PR7), 로그인은 화면 · 기능만 빼고 코드는 남김(PR6), 처음 실행 때 데모 설정 파일 생성
- 완료 기준 확인 (2026-11-10)
  - macOS CI 통과 — develop 93c10b8: build run 42771427917(macOS debug · release 빌드 · ctest 45/45, verify-macos-arm64-release로 Qt 없는 러너에서 실행 + `sageremy.ini` 생성, static-analysis clang-tidy · clazy · 규칙 grep), screenshots run 42771427852, font-metrics run 42771428354. `check_rules.py` 0건
  - 표기 · 집계 — `tests/core/dashboard/`(SageSalesFormatterTest · SageSalesSummaryTest · SageSalesPeriodRangeTest 등)가 디자인 예시 값과 사용자 표기 결정(전체 자리) 문자열을 대조하고 위 CI에서 통과
  - 세 크기 · 상태 조합 스크린샷 — *확인한 사실* 2026-11-10 스크린샷 (긴 테두리선 0px 일치, 요소 일치, 1 ~ 2px 세부 차이 기록), `docs/screenshots/T21/`
  - 워크플로 파일 0 (`git ls-files SageRemy tests | grep -i workflow` 0건)
  - 각 PR 규칙 점검 Blocker · Major 0 — PR_LOG(반려 회차는 고친 뒤 통과)
- 범위 밖으로 남긴 것: 실제 쇼핑몰 API 연결(T22 연결 확인 창까지만 있음), renewRangeToNow 반환형, 화면 클래스 분할 후보(T20 재착수 때), T22 연결 확인 창 규격(Claude Design 답 대기)
- 교훈
  - CI가 멈춘 한 달(10-08 ~ 11-10) 동안 로컬 Windows 검증만으로 반영한 코드에서 macOS 픽셀 테스트 실패 2종 · Linux 실패 3건 · clazy 38건 · 숨은 주석 위반이 한꺼번에 드러났다 — 로컬 검증이 대신하지 못하는 것(다른 OS 글자 렌더링, CI 전용 정적 분석)은 몰아서 늦게 터진다
  - 픽셀 테스트는 「가장 밝은/어두운 점이 정확한 값」 같은 한 OS 기준을 쓰면 다른 OS에서 깨진다. 같은 환경에서 그린 기준과 비교하거나 근거 있는 허용값을 둔다
  - 디자인 답에 없는 화면 결정(툴팁 대상, 낭독기 문구)은 작아도 사용자에게 묻는다 — 리뷰가 Major로 잡았다
  - 리뷰 회차 상한(3회)에 닿을 때까지 Minor가 계속 나왔다 — 문서 정합(결정 기록 · DEBT · 스킬)이 코드보다 손이 더 갔다

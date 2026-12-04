# SageRemy

네이버 스마트스토어 · 쿠팡 윙 · CAFE24의 매출을 판매자 API로 받아 한 화면에서 비교하는 macOS 우선 데스크톱 앱입니다.

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C) ![Qt](https://img.shields.io/badge/Qt-6.11%20Widgets-41CD52) ![CMake](https://img.shields.io/badge/CMake-presets-064F8C) ![SQLite](https://img.shields.io/badge/SQLite-QtSql-003B57) ![macOS](https://img.shields.io/badge/macOS-13%2B-000000)

![매출 대시보드 (내장 데모 데이터)](docs/screenshots/T21/1a_1440x860_normal.png)

<sub>내장 데모 데이터로 그린 화면이며 실제 매출이 아닙니다.</sub>

[릴리스 노트](docs/RELEASE_NOTES.md) · [설계 결정 기록](docs/decisions/MIGRATION_PLAN.md) · [몰 연결 설명서](docs/guides/MALL_SETUP_MANUAL.md)

## 개요

Windows 전용 MFC 앱을 하나의 C++20 / Qt 6 코드베이스로 옮기고, 실제 고객 한 곳의 매출 대시보드로 확장했습니다. 세 쇼핑몰의 주문 · 방문자 데이터를 시간 단위로 로컬에 쌓아 총매출 · 방문고객수 · 상품결제단가 · 구매전환율을 기간별로 비교하며, 고객 macOS 환경에 v1.0부터 v1.2까지 배포했습니다. 1인 프로젝트로 요구사항 · 설계 결정 · 계획 승인 · 결과 검토를 맡았고, 구현은 아래의 AI 에이전트 루프로 진행했습니다.

## 화면

<table>
  <tr>
    <td width="50%"><img src="docs/screenshots/T23/12a_1440x860_today_visitors_completed_hours.png" alt="방문고객수 — 오늘 시간대별"><br><sub><b>방문고객수 · 오늘</b> — 지난 시간끼리 어제와 비교</sub></td>
    <td width="50%"><img src="docs/screenshots/T23/12b_1229x709_today_conversion_completed_hours.png" alt="구매전환율 — 작은 창"><br><sub><b>구매전환율</b> — 작은 창(1229×709)에서의 배치</sub></td>
  </tr>
  <tr>
    <td><img src="docs/screenshots/T23/5a_1440x860_revenue_basis_popup_both_on.png" alt="총매출 집계 기준 팝업"><br><sub><b>집계 기준</b> — 취소 · 반품 차감, 배송비 포함 여부 선택</sub></td>
    <td><img src="docs/screenshots/T21/3b_1440x860_date_popup.png" alt="직접 지정 달력"><br><sub><b>직접 지정</b> — 최대 366일, 고를 수 없는 날은 흐리게</sub></td>
  </tr>
  <tr>
    <td><img src="docs/screenshots/T21/2c_1440x860_refreshing.png" alt="새로고침 중"><br><sub><b>새로고침 중</b> — 받은 몰부터 보이고 나머지는 「갱신 중」</sub></td>
    <td><img src="docs/screenshots/T23/9b_1440x860_error_detail_coupang_request_json.png" alt="오류 상세 창"><br><sub><b>오류 상세</b> — 원인 · 요청 · 서버 응답 원문, 「오류 내용 복사」</sub></td>
  </tr>
</table>

<sub>모두 내장 데모 데이터로 그린 앱 화면입니다. 오류 화면의 값은 테스트용 가짜 응답입니다.</sub>

## 핵심 엔지니어링

### 필요한 날만 다시 받는 매출 캐시
몰 API는 요청 간격 제한이 있고, 취소 · 반품 때문에 지난 날짜의 매출도 바뀝니다. 시간별 매출을 SQLite에 저장하고 비어 있는 날과 최근 7일만 다시 요청하며, 날짜 계산은 PC 시간대와 상관없이 한국 시간(KST)으로 고정했습니다.
→ [구현](SageRemy/infra/infra/mall/SageStoredMallSalesSource.cpp) · [테스트](tests/infra/mall/SageStoredMallSalesSourceTest.cpp)

### 문서와 다른 외부 응답에 대한 대응
몰별 요청 간격을 지키고 쿠팡은 오류가 몰리면 잠시 요청을 멈추며, 오류는 원인 · 요청 · 서버 응답 원문으로 나누되 키 · 토큰은 가립니다. 읽을 수 있는 예상 밖 값은 받은 그대로 보이고 로그에 남기며, 값을 읽을 수 없거나 요청이 실패할 때만 그 몰을 오류로 처리합니다.
→ [요청 제한](SageRemy/infra/infra/mall/SageMallRequestLimiter.h) · [데이터 확인 로그](SageRemy/infra/infra/mall/SageMallDataCheckLog.h) · [가짜 HTTP 서버 기반 테스트](tests/infra/mall)

### 측정으로 정한 OS 간 글자 크기
같은 폰트 설정이 OS마다 다르게 그려지는 문제를 측정 도구로 세 OS에서 재 보니, macOS(논리 DPI 72)에서만 포인트 크기 글자가 20~28% 작게 그려졌습니다. 픽셀 크기 + 패밀리 · 굵기 지정으로 바꿔 폭 차이를 ±4% 안으로 줄였습니다.
→ [측정 도구](tools/font-probe) · [측정 결과](docs/decisions/MIGRATION_PLAN.md)

## 아키텍처

```mermaid
flowchart LR
    UI["UI<br/>Qt Widgets"] --> Core["Core<br/>지표 · 기간 · 인터페이스"]
    Infra["Infra"] -. 구현 .-> Core
    Infra --> Cache[("SQLite<br/>시간별 매출")]
    Infra --> Malls["몰 API<br/>네이버 · 쿠팡 · CAFE24"]
    Infra --> Demo["데모 데이터"]
```

- **계층 = CMake 타깃.** UI는 Core만 링크하고 Infra를 모르며, 구현은 [main.cpp](SageRemy/main.cpp) 한 곳에서 조립합니다. 계층을 어기면 컴파일 오류가 납니다 ([core](SageRemy/core/CMakeLists.txt) · [infra](SageRemy/infra/CMakeLists.txt) · [ui](SageRemy/ui/CMakeLists.txt)).
- **스타일은 QSS 대신 `QProxyStyle` + `QPalette`.** 디자인 값을 C++ 한 곳에 모아 플랫폼 모양에 묶이지 않게 했습니다.

## AI 에이전트 개발 방식

![개발 루프 — 사람 · 메인 세션 · 서브에이전트 · 도구와 실패 복귀](docs/images/loop-design.svg)

- **지침** — 「모르는 값은 추측하지 말고 재거나 물을 것」, 네이밍 · 배치 · UI 규격을 규칙 문서로 둡니다 ([CLAUDE.md](CLAUDE.md), [skills](.claude/skills)).
- **역할 분리 + 도구 제한** — 테스터는 코드를 고치지 않고, 리뷰어는 읽기 · 검색 도구만 쓰며, 테스트 실패나 반려가 3번이면 멈추고 보고합니다 ([agents](.claude/agents), [작업 루프](.claude/skills/sageremy-deliver/SKILL.md)).
- **사람 승인** — 계획을 승인받기 전에는 브랜치를 만들거나 코드를 쓰지 않습니다.
- **자동 검사** — ctest, [규칙 검사 스크립트](tools/rule-check/check_rules.py), CI의 clang-format · clang-tidy · clazy와 금지 패턴 검사를 돌립니다 ([build.yml](.github/workflows/build.yml)).

병합을 실제로 막는 강제 게이트는 없습니다. develop 반영은 로컬 squash merge이고, CI는 push 뒤에 돕니다.

## 테스트와 검증

- **몰 연동** — 로컬 가짜 HTTP 서버로 서명 · 페이지 처리 · 재시도 · 요청 간격 · 오류 분류를 실제 네트워크 없이 확인합니다 ([tests/infra/mall](tests/infra/mall)).
- **저장소** — 스키마 업그레이드와, 앱보다 새 버전인 DB는 고치지 않고 거부하는지 확인합니다 ([tests/infra/db](tests/infra/db)).
- **화면** — offscreen 플랫폼에서 위젯 · 대시보드의 상태별 표시를 확인합니다 ([tests/ui](tests/ui)).
- **배포 파일 (macOS CI)** — `.dmg`를 Qt가 없는 머신에서 열어 앱이 살아 있고 DB · 설정 파일을 만드는지 확인합니다.

빌드한 뒤 아래 명령으로 테스트와 규칙 검사를 돌립니다.

```bash
ctest --preset macos-arm64-debug
python3 tools/rule-check/check_rules.py
```

## 시작하기

Qt 6.11(Concurrent · Core · Network · Sql · Widgets), CMake 3.22 이상, Ninja, C++20 컴파일러가 필요합니다. 프리셋은 `QTDIR`로 Qt를 찾고, Windows · Linux용 프리셋(`windows-x64-*` · `linux-x64-*`)도 있습니다.

```bash
export QTDIR=/path/to/Qt/6.11.2/macos
cmake --preset macos-arm64-debug
cmake --build --preset macos-arm64-debug
```

몰 API 키 없이는 실제 매출을 받을 수 없습니다. 첫 실행 때 생기는 `~/Library/Application Support/Sage/SageRemy/sageremy.ini`의 몰 섹션(예: `[naver]`)에 `demo_state=normal`을 넣으면 데모 데이터로 화면을 볼 수 있습니다.

## 한계

- 몰 응답 필드의 일부 해석은 공개 문서 기반이며 실기 확인이 남아 있습니다 ([DEBT_LOG](docs/DEBT_LOG.md)).
- 쿠팡 로켓그로스 주문은 취소 · 반품을 차감하지 못합니다.
- macOS 앱은 서명 · 공증 전이며, Windows · Linux는 현재 CI 검증 대상이 아닙니다.

## 문서 · 라이선스

배경과 결정 이력은 [MIGRATION_PLAN.md](docs/decisions/MIGRATION_PLAN.md), 반영 기록은 [PR_LOG.md](docs/decisions/PR_LOG.md)에 있습니다. 저장소에는 라이선스 파일이 없으며, 번들 폰트(Pretendard · Gmarket Sans)의 라이선스는 [SageRemy/resources](SageRemy/resources)에 있습니다.

# SageRemy

국내 쇼핑몰(네이버 스마트스토어 · 쿠팡 윙 · CAFE24)의 매출을 API로 받아 한 화면에서 비교하는 macOS 우선 크로스 플랫폼 데스크톱 앱입니다.

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C) ![Qt](https://img.shields.io/badge/Qt-6.11%20Widgets-41CD52) ![CMake](https://img.shields.io/badge/CMake-presets-064F8C) ![SQLite](https://img.shields.io/badge/SQLite-QtSql-003B57) ![macOS](https://img.shields.io/badge/macOS-13%2B-000000)

![매출 대시보드 (내장 데모 데이터로 그린 화면)](docs/screenshots/T21/1a_1440x860_normal.png)

<sub>위 화면은 앱에 내장된 데모 데이터 소스로 그린 것이며 실제 매출이 아닙니다.</sub>

## 개요

Windows 전용 MFC 앱(SageSDI)을 **하나의 C++20 / Qt 6 코드베이스**로 옮기는 것에서 시작해, 실제 고객 한 곳의 매출 대시보드로 확장한 프로젝트입니다. 네이버 · 쿠팡 · CAFE24의 판매자 API에서 주문 · 방문자 데이터를 받아 로컬 SQLite에 시간 단위로 쌓고, 총매출 · 방문고객수 · 상품결제단가 · 구매전환율을 기간별로 비교합니다. 고객 macOS 환경에 v1.0(2026-11-13)부터 배포했고 현재 버전은 v1.2입니다 ([릴리스 노트](docs/RELEASE_NOTES.md)).

배경과 결정 이력은 [MIGRATION_PLAN.md](docs/decisions/MIGRATION_PLAN.md)에 있습니다.

## 핵심 엔지니어링

| 문제 | 해결 방법 | 근거 |
|---|---|---|
| 원본 MFC 앱은 계층 규칙을 문서로만 두어 core가 infra를 include하는 위반이 실제로 있었음 | 계층마다 CMake 정적 라이브러리 타깃을 두고 include 루트를 격리. `sage_ui`는 `sage_core`만 링크하고 `sage_infra`를 모르며, 구현 조립은 [main.cpp](SageRemy/main.cpp) 한 곳에서만 함. 계층 위반이 컴파일 오류가 됨 | [core](SageRemy/core/CMakeLists.txt) · [infra](SageRemy/infra/CMakeLists.txt) · [ui](SageRemy/ui/CMakeLists.txt) CMakeLists, 결정 기록 2026-09-23 |
| 몰 API는 요청 간격 제한이 있고, 취소 · 반품으로 지난 날짜의 매출이 바뀜 | [SageStoredMallSalesSource](SageRemy/infra/infra/mall/SageStoredMallSalesSource.cpp)가 시간별 매출을 SQLite에 저장하고, 저장되지 않은 날과 최근 7일만 다시 요청. 이어진 날짜는 한 요청으로 묶고, 오늘은 저장하지 않으며, 날짜 계산은 PC 시간대와 무관하게 KST로 고정 | [SageStoredMallSalesSourceTest](tests/infra/mall/SageStoredMallSalesSourceTest.cpp) (캐시 · 재요청 · 취소 · 시간대 케이스) |
| 외부 응답이 문서와 다를 때 틀린 숫자를 내거나, 반대로 받기 전체가 멈춤 | 몰별 요청 간격 · 오류 폭주 시 대기([SageMallRequestLimiter](SageRemy/infra/infra/mall/SageMallRequestLimiter.h)), 오류를 원인 · 세부 · 요청 · 서버 응답으로 분리하고 키 · 토큰은 `****`로 가림. v1.2부터 읽을 수 있는 예상 밖 값은 받은 그대로 보이고 [data-check.log](SageRemy/infra/infra/mall/SageMallDataCheckLog.h)(1 MB 회전)에 남기며, 필드 없음 · 형식 깨짐 · HTTP 실패일 때만 멈춤 | [tests/infra/mall](tests/infra/mall) — 로컬 `QTcpServer` 가짜 서버([SageTestMallServer.h](tests/infra/mall/SageTestMallServer.h))로 실제 네트워크 없이 검증 |
| 같은 폰트 설정이 OS마다 다른 크기 · 다른 폰트로 그려짐 | [font-probe](tools/font-probe) 도구로 Windows · macOS · Linux(2026-09 T02 측정)에서 역할 11종 × 문자열 9개의 폭을 측정. macOS는 논리 DPI 72라 포인트 지정 시 약 20~28% 작게 그려지는 것을 확인하고, 픽셀 크기 + 패밀리 · 굵기 지정으로 바꿔 폭 차이를 ±4% 안으로 줄임 | MIGRATION_PLAN *폰트 · 텍스트 메트릭*, [font-metrics.yml](.github/workflows/font-metrics.yml) |

## 주요 기능

- **매출 대시보드** — 총매출 · 방문고객수 · 상품결제단가 · 구매전환율, 오늘 · 최근 7일 · 최근 30일 · 직접 지정 기간과 이전 기간 비교
- **몰 연동** — 네이버 커머스 API(bcrypt 서명), 쿠팡 윙(HMAC 서명, 로켓그로스 주문 포함), CAFE24(OAuth 토큰 재발급, 시간별 방문자)
- **연결 확인 창** — 몰마다 키를 넣고 단계별 요청으로 연결을 확인, 결과를 측정 파일로 저장
- **오류 상세 창** — 실패 원인과 서버 응답 원문을 보고, 키 · 토큰을 가린 상태로 복사
- **데모 데이터 소스** — 연동하지 않은 몰은 설정 파일의 `demo_state`로 데모 데이터를 보여 줌

## 아키텍처

```mermaid
flowchart LR
    main["main.cpp<br/>(조립)"] --> ui & infra
    subgraph ui["sage_ui (Qt Widgets)"]
        ctrl["SageDashboardController<br/>QtConcurrent + QFutureWatcher"]
    end
    subgraph core["sage_core (Qt::Core만)"]
        iface["ISageMallSalesSource<br/>기간 · 집계 · 표기"]
    end
    subgraph infra["sage_infra (Network · Sql은 PRIVATE)"]
        router["SourceRouter"] --> stored["StoredMallSalesSource"]
        router --> demo["DemoMallSalesSource"]
        stored --> repo[("SQLite<br/>시간별 매출")]
        stored --> malls["Naver · Coupang · CAFE24<br/>+ RequestLimiter"]
    end
    ctrl --> iface
    router -. 구현 .-> iface
```

UI는 core의 인터페이스만 알고, 몰 요청은 UI 스레드 밖의 전용 스레드 풀에서 돕니다. 스타일은 QSS 대신 Fusion 기반 `QProxyStyle`(`SageStyle`) + `QPalette`로 C++ 한 곳에 모았습니다 (결정 기록 2026-09-23). DB 스키마는 `PRAGMA user_version`으로 버전을 관리하고, 앱보다 높은 버전의 DB는 고치지 않고 시작을 멈춥니다.

## AI 에이전트 개발 방식

커밋 141개 중 139개가 Claude Code와 공동 작성입니다. 개발자는 요구사항 · 설계 결정 · 계획 승인 · 고객 현장 확인을 맡았고, 결정은 [MIGRATION_PLAN.md](docs/decisions/MIGRATION_PLAN.md)의 결정 기록에 *사용자 확정*으로 남겼습니다. 가장 큰 위험은 에이전트가 **모르는 값(픽셀 · API 필드 의미)을 그럴듯하게 채우는 것**과 **규칙에서 조금씩 벗어난 코드가 쌓이는 것**이었습니다.

| 위험 | 통제 | 수준 | 근거 |
|---|---|---|---|
| 추측으로 값 채우기, 범위 밖 수정 | 「추측 금지 · 측정하거나 묻기」, 최소 변경 규칙 | 지침 | [CLAUDE.md](CLAUDE.md) |
| 네이밍 · 배치 · 소유권 규칙 이탈 | 규칙을 스킬로 분리(코딩 규칙 · 구조 설계 · UI 규격 · Git · 리뷰 · 기술부채 · 계획 · 작업 루프) | 지침 | [.claude/skills](.claude/skills) |
| 구현자가 자기 코드를 검토 | 구현 · 테스트 · 리뷰 에이전트 분리. 테스터는 코드 수정 금지, 리뷰어는 Read · Grep · Glob · Bash만 허용. 테스트 실패 3회 · 반려 3회에서 멈추고 보고 | 지침 + 도구 제한 | [.claude/agents](.claude/agents), [sageremy-deliver](.claude/skills/sageremy-deliver/SKILL.md) |
| 승인 없는 작업 착수 | 브랜치 생성 전에 계획 승인 | 수동 통제 | 같은 스킬 [0] 단계 |
| 회귀 · 규칙 위반 | ctest, [check_rules.py](tools/rule-check/check_rules.py), CI의 clang-format · clang-tidy · clazy · 금지 패턴 grep(플랫폼 매크로 · `auto` · 주석), 경고를 오류로 | 자동 검사 | [build.yml](.github/workflows/build.yml) |
| 미검증 가정의 망각 | 범위 밖 위험을 기록, 반영마다 리뷰 결과 개수 기록 | 수동 통제 | [DEBT_LOG.md](docs/DEBT_LOG.md), [PR_LOG.md](docs/decisions/PR_LOG.md) |

**한계:** 병합을 실제로 막는 강제 게이트는 없습니다. 작업 브랜치는 PR 없이 로컬에서 `develop`으로 squash merge하고, CI는 push 이후에 돌며 현재는 macOS 작업만 남아 있습니다(Windows · Linux 작업은 2026-11-10에 제외). Claude Code hook도 두지 않았습니다.

## 테스트와 검증

- **범위** — Qt Test 기반 테스트 실행 파일이 계층별로 있습니다 (`tests/core` · `tests/infra` · `tests/ui`). 몰 연동은 로컬 가짜 HTTP 서버로 서명 · 페이지 처리 · 재시도 · 요청 간격 · 오류 분류를, DB는 스키마 업그레이드 · 높은 버전 거부를, UI는 offscreen 위젯으로 상태별 표시를 확인합니다
- **CI (macOS)** — Debug · Release 빌드와 테스트, 번들 메타데이터(버전 · 번들 ID · 최소 macOS 13.0) 확인, `.dmg` 생성 후 **Qt가 없는 러너에서 실행해** 20초 생존과 DB · 설정 파일 생성 확인
- **정적 분석 (Linux 러너)** — clang-format, clang-tidy 22, clazy, 금지 패턴 grep, `check_rules.py`

```bash
cmake --preset macos-arm64-debug
cmake --build --preset macos-arm64-debug
ctest --preset macos-arm64-debug
python3 tools/rule-check/check_rules.py
```

## 시작하기

필요한 것: Qt 6.11 (Concurrent · Core · Network · Sql · Widgets), CMake 3.22 이상, Ninja, C++20 컴파일러. 프리셋은 `QTDIR` 환경 변수로 Qt를 찾습니다.

```bash
export QTDIR=/path/to/Qt/6.11.2/macos
cmake --preset macos-arm64-release
cmake --build --preset macos-arm64-release
```

프리셋은 `macos-arm64-*` · `windows-x64-*` · `linux-x64-*`가 있습니다. 첫 실행 때 사용자 데이터 폴더(macOS: `~/Library/Application Support/Sage/SageRemy/`)에 `sageremy.ini`와 `sageremy.db`가 생깁니다. 몰 키 없이 화면을 보려면 `sageremy.ini`의 몰 섹션(`[naver]` 등)에 `demo_state=normal`을 넣으면 데모 데이터가 나옵니다. 실제 연동에는 각 몰의 판매자 API 키가 필요합니다 ([몰 연결 설명서](docs/guides/MALL_SETUP_MANUAL.md)).

## 한계와 남은 과제

- 몰 응답의 일부 필드 해석(쿠팡 발주서 조회 기준, CAFE24 품주 금액 계산 등)은 공개 문서 기반이며 실기 확인이 끝나지 않았습니다. 열린 항목은 [DEBT_LOG.md](docs/DEBT_LOG.md)에 있습니다
- 쿠팡 로켓그로스 주문은 취소 · 반품을 차감하지 못합니다
- macOS 앱은 서명 · 공증 전입니다 (계획 T19)
- Windows · Linux는 빌드 설정만 있고 현재 CI 검증 대상이 아닙니다
- 원본에서 옮긴 로그인 · 비밀번호 계층(PBKDF2-HMAC-SHA256)은 코드와 테스트가 남아 있지만 현재 앱에서는 로그인 화면을 띄우지 않습니다

## 라이선스

저장소에 라이선스 파일이 없습니다. 번들 폰트(Pretendard · Gmarket Sans)의 라이선스는 [SageRemy/resources](SageRemy/resources)에 있습니다.

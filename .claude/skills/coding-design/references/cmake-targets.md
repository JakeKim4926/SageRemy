# CMake 타깃 · 파일 절차

`coding-design`의 상세 규칙이다. 파일을 추가 · 이동 · 삭제할 때, `CMakeLists.txt`를 만질 때, core가 infra 기능을 써야 할 때 읽는다.

## `core/core/`처럼 폴더가 겹치는 이유

바깥은 **타깃 폴더**(`CMakeLists.txt`가 있는 곳), 안쪽은 **include 접두사**다.
각 타깃은 자기 바깥 폴더만 include 루트로 공개한다.
그래서 `sage_ui`는 링크한 `sage_core`의 헤더(`"core/..."`)는 보지만, 링크하지 않은 `sage_infra`의 헤더(`"infra/..."`)는 **파일을 찾지 못해 컴파일 에러**가 난다.
모든 타깃이 소스 루트 하나를 include 루트로 공유하면 이 보호가 사라진다 — 헤더가 디스크에서 찾아지고, 실행 파일이 모든 타깃을 링크하므로 링크까지 통과한다.

---

## CMake 타깃이 의존 방향을 강제한다 (CRITICAL)

| 타깃 | 폴더 | 링크 |
|---|---|---|
| `sage_define` | `SageRemy/define` | `Qt::Core` |
| `sage_common` | `SageRemy/common` | `sage_define`, `Qt::Core` — **아직 없음** (2026-11-10 코드 확인 — 폴더 · 타깃이 없고 다른 타깃도 링크하지 않는다) |
| `sage_core` | `SageRemy/core` | `sage_define`, `Qt::Core` |
| `sage_infra` | `SageRemy/infra` | `sage_core`, `sage_define`, `Qt::Core`, `Qt::Sql`(PRIVATE — `infra/db`: 매출 저장소 · 스키마 초기화(T23 PR5), 쓰는 곳 없이 남긴 `SageUserRepository`), `Qt::Network`(PRIVATE — `QPasswordDigestor`(쓰는 곳 없이 남긴 `infra/auth`), 결정 기록 2026-09-27 · 몰 API 연결 확인의 `QNetworkAccessManager`(HTTPS), T22) |
| `sage_ui` | `SageRemy/ui` | `sage_core`, `sage_define`, `Qt::Widgets`, `Qt::Concurrent`(PRIVATE — `QtConcurrent::run`: 대시보드 컨트롤러(T21) · 몰 연결 확인 창(T22) · 쓰는 곳 없이 남긴 로그인 · 비밀번호 변경 창) |
| `SageRemy` | `SageRemy/` (`main.cpp`) | `sage_core`, `sage_define`, `sage_infra`, `sage_ui`, `Qt::Widgets` (모두 PRIVATE) |
| 테스트 | `tests/` | 대상 타깃 + `Qt::Test`. 저장된 행을 직접 읽어야 검증되는 infra 테스트만 `Qt::Sql` · `Qt::Concurrent`를 더 링크할 수 있다 (사용자 결정 2026-10-03). HTTP 코드(`SageMallHttp`) 자체를 확인하는 infra 테스트(`SageMallHttpTest`)는 로컬 `QTcpServer`(응답하지 않는 서버 · 429를 돌려주는 서버)를 띄우기 위해 `Qt::Network`를 링크할 수 있다 (사용자 결정 2026-11-11, T23 PR4). 몰 주문 조회 테스트(`Sage*MallSalesSourceTest` — 몰 API에 주문을 조회하는 소스의 테스트. 저장 · 데모 소스 테스트는 들지 않는다)도 같은 예외로 `Qt::Network`를 링크할 수 있다 — 로컬 `QTcpServer`로 몰 API 응답(토큰 · 여러 페이지 · HTTP 오류)을 흉내 내 요청 순서 · 서명 · 실패 · 취소를 확인하기 위해서다. 앱은 몰 데이터를 조회(GET)만 하고, 이 테스트는 실제 몰에 요청하지 않는다 (사용자 결정 2026-11-12 — T23 PR6에서 네이버 테스트만 허용했던 것을 T23 PR7에서 이 범주로 넓힘). 몰 토큰 공급 테스트(`SageCafe24AccessTokenSourceTest`)도 같은 예외로 `Qt::Network`를 링크할 수 있다 — 로컬 `QTcpServer`로 CAFE24 토큰 재발급 응답을 흉내 내 재발급 직렬화 · 저장 · 만료 · 실패를 확인하기 위해서다. 실제 몰에는 요청하지 않는다 (사용자 결정 2026-11-12, T23 PR8). 몰 연결 확인 테스트(`Sage*ConnectionCheckerTest` — 네이버 · 쿠팡 · CAFE24 checker의 테스트)도 같은 예외로 `Qt::Network`를 링크할 수 있다 — 로컬 `QTcpServer`로 연결 확인 · 측정 응답을 흉내 내 연동 정보 저장 · 측정 파일 저장 · 측정 중 취소를 확인하기 위해서다. 주소는 checker 생성자의 API 주소(네이버 · 쿠팡) · API 주소 함수(CAFE24)로 로컬 주소를 넘기고, 실제 몰에는 요청하지 않는다 (사용자 결정 2026-11-17). 요청 간격(`SageMallRequestLimiterTest`)은 네트워크 없이 확인하므로 이 예외에 들지 않는다 |
| 개발 도구 | `tools/<도구>/` | 필요한 Qt 모듈만. 앱 계층 타깃은 링크하지 않는다 |

- `sage_core`는 `Qt::Gui` / `Qt::Widgets`를 링크하지 않는다 → `core`에서 `<QWidget>`을 include하면 컴파일 에러
- `sage_ui`는 `sage_infra`를 링크하지 않는다 → `ui`에서 `"infra/..."`를 include하면 컴파일 에러
- `Qt::Sql`은 `sage_infra`가 **PRIVATE**로 링크한다 → `QSqlDatabase` · `QSqlQuery`가 `infra` 밖으로 새지 않는다. Repository의 공개 헤더에는 DTO와 경계 인터페이스만 나타난다
- **`target_link_libraries` 변경은 계층 규칙 변경이다.** 컴파일 에러를 없애려고 링크를 추가하지 않는다 — 배치가 잘못됐다는 신호다. 변경이 필요해 보이면 작업을 멈추고 승인을 받는다
- `file(GLOB)` 금지. 소스 파일은 목록에 명시한다 (새 파일이 리뷰에서 드러나도록)
- 개발 도구는 소스 루트 `SageRemy/CMakeLists.txt`의 `SAGE_BUILD_TOOLS` 옵션(기본 `OFF`)이 켜졌을 때만 추가한다. Qt · C++ 표준 · 경고 설정이 그 디렉터리 범위에 있어서, 도구가 설정을 복사하지 않고 그대로 물려받게 하기 위해서다. 앱 빌드와 빌드 job에는 들어가지 않고, 도구를 쓰는 CI job과 정적 분석 job만 켠다. 도구 코드도 `coding-rules`를 똑같이 따른다
- 테스트(`tests/`)도 같은 이유로 소스 루트 `SageRemy/CMakeLists.txt`가 추가한다. 테스트는 평소 빌드에 포함한다. `enable_testing()`은 `ctest`가 빌드 루트에서 테스트를 찾도록 최상위 `CMakeLists.txt`에 둔다

## 계층 경계 인터페이스

구현체가 하나뿐인 인터페이스는 만들지 않는다 — **단, `core`가 `infra` 기능을 쓰기 위한 경계 인터페이스는 예외다.**
`core`는 `infra`를 include할 수 없으므로(CMake가 막는다) 구현체가 하나여도 인터페이스가 있어야 한다.

- 경계 인터페이스는 **`core`에 둔다**: `core/auth/ISageUserRepository.h`
- 구현은 **`infra`에 둔다**: `infra/db/SageUserRepository` (`ISageUserRepository` 구현)
- 조립은 **`main.cpp`에서 한다**

같은 계층 안에서는 여전히 두 번째 구현이 실제로 필요해질 때 인터페이스를 추출한다.
구현이 여럿으로 계획에 정해진 같은 계층 인터페이스는 먼저 둘 수 있다 — `ISageMallHourlySalesSource`(몰 소스 T23 PR6 ~ PR8 세 곳, 저장 소스 테스트의 가짜 자리) (사용자 결정 2026-11-12)

---

## 신규 파일 추가 절차 (CRITICAL — 2단계 모두 수행)

1. **디스크에 파일 생성** — 위 폴더 구조에 맞는 경로에 생성한다.
2. **그 계층 타깃의 `CMakeLists.txt` 소스 목록에 추가한다.**
   `SageRemy/core/core/dashboard/SageSalesSummary.cpp` → `SageRemy/core/CMakeLists.txt`

`core` · `infra` 클래스를 추가하거나 동작을 바꾸면 `tests/`의 같은 계층 경로에 테스트를 추가하거나 고친다.

### 파일 이동 시

- [ ] 이동한 파일을 참조하는 모든 `#include` 경로를 수정했는가
- [ ] 옮기기 전 타깃의 목록에서 지우고, 옮긴 후 타깃의 목록에 추가했는가 (중복 금지)
- [ ] 이동으로 계층 의존 방향이 깨지지 않는가
- [ ] 대응 테스트 파일도 함께 옮겼는가

### 빌드 정의

- 빌드 정의는 `CMakeLists.txt`와 `CMakePresets.json`이 유일한 원천이다
- IDE 프로젝트 파일(`.sln`, `.vcxproj`, `.xcodeproj`, `.pro`)을 만들거나 커밋하지 않는다. 예외는 저장소 루트의 `SageRemy.slnx` 하나다 — Visual Studio 진입점으로 유지하며, 빌드 설정을 담지 않는다
- OS별 차이(컴파일러, Qt 경로, 아키텍처)는 `CMakePresets.json`에 둔다
- `CMakeLists.txt`의 `if(WIN32)` / `if(APPLE)` 분기는 패키징·배포 설정에만 허용한다
- 리소스(폰트 · 아이콘 · 설정 예시 `sageremy.ini.example`)는 **`SageRemy` 실행 파일 타깃에 등록한다.** 리소스를 읽는 코드의 테스트는 같은 변수(`SAGE_FONT_RESOURCES` · `SAGE_SETTINGS_RESOURCES`)로 테스트 실행 파일에 다시 등록한다. 정적 라이브러리에 넣은 리소스는 링커가 등록 코드를 제거할 수 있다

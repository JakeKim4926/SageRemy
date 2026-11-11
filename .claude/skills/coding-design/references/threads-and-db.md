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

예외 (T21 사용자 결정 2026-10-08): 작은 설정 파일 조회(`QSettings` ini — 요청을 시작할 때 몰 연동 여부, `SageDashboardController::requestAll`의 `isLinked`)는 UI 스레드에서 해도 된다.

### 결과 전달 구조

```
UI 스레드 — SageDashboardController
   │  QtConcurrent::run(요청 값)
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
- 예외 (사용자 결정 2026-10-03): **모달 다이얼로그 안에서만 쓰는 짧은 작업**(로그인 · 비밀번호 변경의 인증)은 다이얼로그가 `QtConcurrent::run`과 자기를 부모로 둔 `QFutureWatcher`로 직접 돌린다. 컨트롤러를 따로 두지 않는다. 값만 주고받는 규칙은 같다
- `QFutureWatcher`는 컨트롤러가 부모로 소유한다. 컨트롤러가 먼저 파괴되면 결과는 버려진다 — 수신 창 생존을 따로 검증하지 않는다
- 진행률은 `QPromise<T>`로 보고하고 `QFutureWatcher::progressValueChanged`로 받는다
- **결과를 받지 않는 저장**(화면 설정 값을 ini에 쓰기 — `SageDashboardController::saveSalesBasis`, T23)은 `QFutureWatcher` 없이 앞 저장 뒤에 `QFuture::then(QtFuture::Launch::Async, …)`로 이어 순서대로 쓴다 — 앞 저장이 끝났으면 `QtConcurrent::run`으로 새로 시작한다. 작업은 값과 앱 수명 참조(위 예외)만 잡고 `this`를 잡지 않는다. 이어진 작업은 앞 작업의 `run` 안에서 전역 스레드 풀에 들어가므로, 이벤트 루프가 끝난 뒤에도 아래 *종료 대기*(`main.cpp`의 `waitForDone`)가 마지막 저장까지 기다린다
- 백그라운드 작업이 쓰는 서비스는 앱 수명 동안 살아 있어야 한다. **`main.cpp`는 이벤트 루프가 끝난 뒤, 서비스를 파괴하기 전에 실행 중인 백그라운드 작업이 끝나기를 기다린다**

### DB 연결

**DB 연결은 연 스레드에서만 쓸 수 있다** (Qt 공식 제약). `QtConcurrent`는 스레드 풀의 임의 스레드에서 작업을 돌리므로:

- 작업마다 **고유한 연결 이름**으로 연결을 열고, 작업이 끝나면 닫는다 — `infra/db/`의 RAII 연결 스코프가 이 순서를 보장한다
- 연결을 스레드 사이에서 공유하거나, 멤버로 보관해 다음 작업에서 재사용하지 않는다
- 스키마 준비(생성 · 마이그레이션)는 `main.cpp`가 이벤트 루프 시작 전에 수행한다

### 전역 상태

**전역 인스턴스와 싱글턴을 두지 않는다** (함수 안 `static` 인스턴스 포함).
- 예외: 바뀌지 않는 값을 미리 만들어 두는 **함수 안 `static thread_local const`**(예: 상수 패턴으로 만든 `QRegularExpression` — clazy `use-static-qregularexpression`)는 허용한다. `thread_local`로 스레드마다 하나씩 둔다 — Qt 문서는 `QRegularExpression`에 「All functions in this class are reentrant.」라고만 적어(https://doc.qt.io/qt-6/qregularexpression.html), 스레드마다 다른 객체를 쓰는 것은 안전하지만 같은 객체를 여러 스레드가 함께 쓰는 것은 보장하지 않는다. 몰 연결 확인처럼 `QtConcurrent` 작업 스레드에서 불리는 함수도 그대로 쓸 수 있다. 이름은 지역 변수처럼 camelCase다 (`coding-rules/references/naming.md`). 서비스 · 세션 · 설정처럼 상태나 의존성을 가진 객체는 이 예외가 아니다 (사용자 결정 2026-11-10)

DB 연결 설정(경로 · 옵션), 서비스, 인증 세션 같은 앱 공통 객체는 **`main.cpp`가 소유하고 생성자 인자로 주입한다.**
DB **연결** 자체는 스레드에 묶이므로 주입하지 않는다 — 연결 설정을 주입받은 Repository가 작업 안에서 연다.
필요한 객체를 전역에서 꺼내 쓰지 않는다 — 생성자 목록이 그 클래스의 의존성 목록이다.

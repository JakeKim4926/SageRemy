# 타입 · 클래스 · 반환 규약

`coding-rules`의 상세 규칙이다. 함수 시그니처 · 반환 타입 · signal/slot · 클래스 선언 · include를 쓸 때 읽는다.

## 타입 규칙

### `bool`
`bool`만 쓴다.

### 문자열
- `QString`을 쓴다
- 형식 문자열은 `QString::arg`로 만든다. `sprintf` 계열을 쓰지 않는다

### 컨테이너
- 기본은 Qt 컨테이너다: `QList`, `QStringList`, `QHash`, `QMap`, `QSet`
- 복사할 수 없는 원소(`std::unique_ptr` 등)만 `std::vector`에 담는다
- 한 API 안에서 Qt 컨테이너와 표준 컨테이너를 섞지 않는다
- const가 아닌 Qt 컨테이너를 range-for로 돌 때는 `std::as_const`로 감싼다 — Qt 컨테이너는 암시적 공유라 불필요한 복사(detach)가 일어난다

```cpp
for (const SageMallSalesBoardRow& row : std::as_const(m_rows)) {
    ...
}
```

### enum
`enum class`만 쓴다.

메타 객체 등록(`Q_ENUM`)이 필요한 enum — 위젯 property, `QVariant` 저장 — 은 그것을 쓰는 `Q_OBJECT` / `Q_GADGET` 클래스 **안에** 선언한다.
`SageDefine.h`의 공용 enum은 등록하지 않는다. 클래스 밖 enum은 `Q_NAMESPACE` + `Q_ENUM_NS`와 moc 처리가 필요한데, `sage_define`은 moc이 돌지 않는 헤더 전용 타깃이다.

---

## 클래스 작성 규칙

- 인자 하나로 호출할 수 있는 생성자는 `explicit`
- 오버라이드에는 `override`를 쓰고 `virtual`을 반복하지 않는다
- 상태를 바꾸지 않는 멤버 함수는 `const`
- 모든 멤버는 선언부 기본값으로 초기화한다 (사용자 결정 2026-10-03 — 값 타입 멤버 전부)
  - 정수 · 부동소수 · `bool` · enum · 포인터 → `= 값` (`bool m_isRunning = false;`, `QLabel* m_titleLabel = nullptr;`)
  - 클래스 타입(`QString` · `QList` · `std::optional` · DTO 등) → `{}` (`QString m_title{};`)
  - 참조 멤버(`const SageUserService& m_userService;`)는 생성자 초기화 목록으로만 정할 수 있어 대상이 아니다
  - 생성자 인자로 정하는 멤버도 선언부 기본값을 둔다 — 생성자 초기화 목록이 덮어쓴다
- `QObject`를 상속하는 **모든** 클래스에 `Q_OBJECT`를 쓴다 — signal이 없어도 쓴다. 빠지면 `qobject_cast`와 `metaObject()`가 잘못 동작한다 (Qt 공식 권고)

### 선언 순서

```cpp
class SageSamplePanel : public QWidget
{
    Q_OBJECT

public:
    explicit SageSamplePanel(QWidget* parent = nullptr);

    QString inputPath() const;
    void setRunning(bool isRunning);

signals:
    void runRequested(const QString& inputPath);

private slots:
    void onRunButtonClicked();

private:
    void createWidgets();
    void createLayout();
    void connectSignals();

private:
    QLineEdit* m_inputEdit = nullptr;
    QPushButton* m_runButton = nullptr;
    bool m_isRunning = false;
};
```

`public` (생성자 → 접근자·설정자 → 동작) → `signals` → `public slots` → `protected` (오버라이드) → `private slots` → `private` 함수 → `private` 멤버 변수.
**오버라이드는 기반 클래스와 같은 접근 수준에 둔다** (사용자 결정 2026-10-03). Qt에서 public인 가상 함수(`sizeHint` · `data` · `rowCount` · `setModel`)는 `public`의 동작 뒤에, protected인 것(`paintEvent` · `resizeEvent`)은 `protected`에 둔다. 접근 수준을 낮추면 파생 타입으로 부르는 코드가 컴파일되지 않는다.
멤버 변수는 별도의 `private:` 구역에 둔다.

---

## signal / slot 규칙

- `connect`는 함수 포인터 문법만 쓴다. `SIGNAL()` / `SLOT()` 문자열 매크로 금지 (컴파일 타임 검사 불가)
- 이름 기반 자동 연결(`on_<객체>_<signal>` + `connectSlotsByName`) 금지
- 멤버 함수 slot을 우선하고, 람다는 `ownership-and-threads.md`의 *소유권 규약 4*를 따른다
- slot으로 쓰는 함수는 `slots` 구역에 선언한다
- signal 인자는 값 또는 `const T&`다. 포인터를 signal로 넘기지 않는다
- 패널은 내부 위젯의 signal을 그대로 밖에 노출하지 않고 의미 있는 signal로 다시 낸다 (`coding-design/references/ui-composition.md`의 *소유 규칙*)

---

## 반환 규약

### 실패 가능한 함수
`bool`을 반환하고 실패 이유는 `QString& outError`로 전달한다.

```cpp
static bool buildDefaultFilePath(QString& outFilePath, QString& outError);
```

예외: 실패 이유가 문구 하나로 끝나지 않고 늘 함께 다니는 값 묶음이면 그 묶음 DTO를 `outError`로 받는다 — 몰 받기 경계의 `SageMallFetchErrorDto& outError`(오류 종류 · 짧은 원인 · 세부 · 요청 · 서버 응답, `coding-design/references/threads-and-db.md` *실패 출력*). 그 오류의 원인과 세부를 만드는 infra 함수(몰 소스의 형식 검사 · 키 읽기, 설정 저장소의 CAFE24 주문 경로 읽기 · 설정 저장)도 같은 DTO를 받는다 — 원인과 세부를 만드는 자리에서 따로 담기 위해서다(T23 Claude Design 9차). 반환은 그대로 `bool`이다. 출처: T23 Claude Design 7차 답 2026-11-18 · 9차 · `fix/t23-error-cause-split` 구현 때 정함.

같은 예외로 DB 기본 함수(`SageDbConnection::open` · `execute`, `SageDbQuery::prepare` · `execute`)는 DB 원인 · 세부 DTO `SageDbErrorDto& outError`(원인 문장 · 세부)를 받는다. 이 DB 함수들과 `SageMallSettingsRepository::writeValues`처럼 출력 타입만 다른 `QString&` 판 / DTO 판 오버로드 쌍을 둘 수 있다 — 대시보드 밖 경로용 `QString&` 판은 DTO 판을 감싸 `dbErrorLine` · `mallErrorLine`(원인 + 공백 + 세부)으로 잇는다 (`fix/t23-error-cause-split` 리뷰 3회차 R2).

### 단순 상태 변경 / UI 갱신 함수
`void`를 사용한다.

```cpp
void updateExportButtonState();
void setRunning(bool isRunning);
```

### 예외 사용 원칙
복구 불가능한 초기화 실패, 내부 계약 위반 등 치명적 오류에만 제한적으로 사용한다.
복구 가능한 일반 실패는 `bool + outError`를 쓴다.
**예외가 slot · 이벤트 핸들러 · 백그라운드 작업 밖으로 나가게 두지 않는다.** Qt 이벤트 루프는 예외를 전파하지 않는다.

### 로그
- 앱 코드(`SageRemy/`)는 `QLoggingCategory`로 계층별 카테고리를 쓴다: `sage.app`(`main.cpp`) · `sage.core` · `sage.infra` · `sage.ui`. 카테고리는 그 계층에서 처음 필요할 때 만든다
- 카테고리는 쓰는 파일 안에서 `Q_STATIC_LOGGING_CATEGORY`로 정의한다. 여러 파일이 같은 카테고리를 쓰게 되면 그 계층에 선언 헤더를 둔다. 이름 문자열은 `SageDefine.h`의 `SAGE_LOG_CATEGORY_*`
  - 선언 헤더는 그 계층 include 접두사 바로 아래에 `Sage<계층>Log.h` · `.cpp` 한 쌍으로 둔다 — 헤더는 `Q_DECLARE_LOGGING_CATEGORY(sage<계층>Log)`, `.cpp`는 `Q_LOGGING_CATEGORY(sage<계층>Log, SAGE_LOG_CATEGORY_*)`. 지금 있는 것: `ui/ui/SageUiLog.h` (`sageUiLog` — `SageDialogCaptionBar` · `SageDashboardController`, T21), `infra/infra/SageInfraLog.h` (`sageInfraLog`, `SAGE_LOG_CATEGORY_INFRA` 「sage.infra」 — `SageCafe24MallSalesSource`(방문자 실패 원인) · `SageCafe24AccessTokenSource`(토큰을 기억하지 못함), `fix/t23-mall-response-guards`)
  - `qC*` 매크로와 `QLoggingCategory`는 스레드 안전하다 (Qt 문서) — 백그라운드 작업 안에서도 같은 카테고리로 쓴다
- 출력은 `qCDebug` · `qCInfo` · `qCWarning` · `qCCritical`만 쓴다. 카테고리 없는 `qDebug()` 등과 `std::cout` · `printf`는 쓰지 않는다
- 이 로그 규칙은 앱 코드(`SageRemy/`)에만 적용한다. 테스트 · 도구의 개발자용 출력은 `qInfo()` 등을 쓸 수 있다 (사용자 결정 2026-10-03)
- 출력 위치는 Qt 기본 메시지 처리기다. 로그 파일은 만들지 않는다 — 예외: 몰 응답에서 예상과 다른 값을 남기는 데이터 확인 기록 `logs/data-check.log`(`SageMallDataCheckLog`, `qC*` 로그가 아니라 사용자 · 담당자가 열어 보는 파일, 사용자 지시 2026-11-24 — `coding-design/references/threads-and-db.md` *데이터 확인 기록*)
- 비밀번호 · 초기 비밀번호 · 개인정보를 로그에 쓰지 않는다
- 사용자가 알아야 하는 오류는 화면(메시지 상자)으로 알린다. 로그는 개발자를 위한 것이다

### null 계약 (CRITICAL)

**null 가능성은 반환 타입이 결정하고, 이름이 그것을 드러낸다.**

| 상황 | 반환 | 이름 | 호출부 |
|---|---|---|---|
| 항상 존재하는 객체 | `T&` / `const T&` | 명사 (`userService()`) | 검사하지 않는다 |
| 없을 수 있는 객체 (비소유) | `T*` | `find*` (`findMallConnectionChecker()`) | **반드시** `nullptr` 검사 |
| 없을 수 있는 값 | `std::optional<T>` | 조회 동사 | `has_value()` 검사 |
| 소유권 이전 | `std::unique_ptr<T>` | `create*` | 호출자가 소유 |
| 만들어 Qt 부모 · 레이아웃 · 모델에 넣고 빌려 줌 | `T*` (null 아님) | `add*` (`addFormLabel()`) | 검사하지 않는다. 소유자는 Qt 부모 |

`add*`는 Qt 관례(`QMenu::addAction`)를 따른 것이다 (사용자 결정 2026-10-03). 부모가 소유하는 위젯을 만드는 함수에 `create*`를 쓰지 않는다 — `create*`는 호출자가 소유하는 `unique_ptr`만 뜻한다. 화면 클래스의 `createWidgets()` · `createLayout()`은 반환값이 없는 작성 단계라 이 표의 대상이 아니다.

```cpp
SageUserService& userService();
const ISageMallConnectionChecker* findMallConnectionChecker(SageMall mall) const;

const ISageMallConnectionChecker* connectionChecker = findMallConnectionChecker(mall);
if (connectionChecker == nullptr) {
    return;
}
```

**이름·타입과 호출부가 어긋나면 호출부가 아니라 이름과 타입을 고친다.**
`find*`인데 항상 유효하면 참조를 반환하는 명사 접근자로 바꾼다.

출력 매개변수에 포인터를 넘기지 않는다 (`T*& out` 금지). 없을 수 있는 조회 결과는 `std::optional`로 채운다.

```cpp
bool selectByLoginId(const QString& loginId, std::optional<SageUserDto>& outUser, QString& outError);
```

### 매개변수

| 종류 | 형태 |
|---|---|
| 입력, 복사가 싼 타입 (`int`, `bool`, enum) | 값 |
| 입력, 그 외 | `const T&` |
| 출력 | `T&` + `out` 접두사 |
| 비소유 필수 | `T&` |
| 비소유 생략 가능 | `T*` (기본값 `nullptr`) |
| Qt 부모 | `QWidget* parent` / `QObject* parent` |

### 프레임워크 / 외부 라이브러리 시그니처

아래는 외부 계약이므로 위 규약에 맞추려고 바꾸지 않는다.

- Qt 가상 함수 오버라이드 (`paintEvent`, `resizeEvent`, `data`, `drawControl` 등)

---

## include 규칙

- 헤더는 `#pragma once`
- 프로젝트 헤더는 계층 이름부터 쓴다: `#include "core/dashboard/SageSalesSummary.h"`
- 공통 상수는 `#include "SageDefine.h"`
- Qt 헤더는 클래스명만 쓴다: `#include <QPushButton>` (`<QtWidgets/QPushButton>` 쓰지 않음). 예외: 클래스 헤더가 없는 Qt 함수 헤더는 그 이름 그대로 쓴다 — `<qdrawutil.h>` (`qDrawPlainRect` 등, 사용자 결정 2026-10-03)
- 순서: 대응 헤더 → 프로젝트 헤더 → Qt → 표준 라이브러리. 그룹 사이는 빈 줄
- 각 파일은 쓰는 헤더를 직접 include한다. 미리 컴파일된 헤더(pch)에 기대지 않는다
- 헤더에서 포인터·참조로만 쓰는 타입은 전방 선언한다

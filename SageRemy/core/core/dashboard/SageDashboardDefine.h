#pragma once

#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>
#include <QTimeZone>
#include <QtTypes>

#include <array>

enum class SageMall
{
    Naver,
    Coupang,
    Cafe24,
    Kurly
};

enum class SageSalesMetric
{
    Revenue,
    Visitors,
    AverageOrderValue,
    ConversionRate
};

enum class SageSalesPeriod
{
    Today,
    RecentWeek,
    RecentMonth,
    Custom
};

enum class SageSalesUnit
{
    Won,
    Person,
    Percent
};

enum class SageSalesBinUnit
{
    Hour,
    Day
};

enum class SageMallSalesState
{
    Normal,
    Loading,
    Refreshing,
    Error,
    Unlinked,
    NotProvided,
    EmptyRange
};

enum class SageMallErrorKind
{
    Connection,
    RocketGrowth
};

enum class SageMallServerResponseState
{
    Raw,
    Missing,
    TooLong,
    Combined,
    NotApplicable
};

enum class SageSalesComparisonScope
{
    WholeRange,
    CompletedHours,
    NoCompletedHour
};

enum class SageSalesDeltaDirection
{
    Up,
    Down,
    Flat,
    NotCompared
};

inline const QList<SageMall> SAGE_MALLS = {SageMall::Naver, SageMall::Coupang, SageMall::Cafe24, SageMall::Kurly};
inline const QList<SageMall> SAGE_MALL_CONNECTION_CHECK_MALLS = {SageMall::Naver, SageMall::Coupang, SageMall::Cafe24};
inline constexpr SageMall SAGE_ORDER_PLACE_SETTING_MALL = SageMall::Cafe24;
inline const QList<SageSalesMetric> SAGE_SALES_METRICS = {SageSalesMetric::Revenue, SageSalesMetric::Visitors,
                                                          SageSalesMetric::AverageOrderValue,
                                                          SageSalesMetric::ConversionRate};
inline const QList<SageSalesPeriod> SAGE_SALES_PERIODS = {SageSalesPeriod::Today, SageSalesPeriod::RecentWeek,
                                                          SageSalesPeriod::RecentMonth, SageSalesPeriod::Custom};
inline const QList<SageMallSalesState> SAGE_SALES_EXCLUDED_STATE_ORDER = {
    SageMallSalesState::Unlinked, SageMallSalesState::NotProvided, SageMallSalesState::Loading,
    SageMallSalesState::Error, SageMallSalesState::EmptyRange};
inline const QList<SageMallErrorKind> SAGE_MALL_ERROR_KIND_ORDER = {SageMallErrorKind::Connection,
                                                                    SageMallErrorKind::RocketGrowth};

inline constexpr int SAGE_RECENT_WEEK_DAYS = 7;
inline constexpr int SAGE_RECENT_MONTH_DAYS = 30;
inline constexpr int SAGE_CUSTOM_PERIOD_LIMIT_YEARS = 1;
inline constexpr int SAGE_CUSTOM_PERIOD_HISTORY_YEARS = 10;
inline constexpr int SAGE_CUSTOM_PERIOD_MAX_DAYS = 365;
inline constexpr int SAGE_SALES_FIRST_HOUR = 0;
inline constexpr int SAGE_SALES_LAST_HOUR = 23;
inline constexpr int SAGE_SALES_DAYS_PER_WEEK = 7;
inline constexpr int SAGE_SALES_ONE_DAY = 1;
inline constexpr int SAGE_CUSTOM_PERIOD_LEAP_MAX_DAYS = SAGE_CUSTOM_PERIOD_MAX_DAYS + SAGE_SALES_ONE_DAY;
inline constexpr int SAGE_SALES_ONE_HOUR = 1;
inline constexpr int SAGE_SALES_HOUR_START_MINUTE = 0;
inline constexpr int SAGE_SALES_SECONDS_PER_MINUTE = 60;
inline constexpr int SAGE_SALES_MONTH_FIRST_DAY = 1;
inline constexpr int SAGE_SALES_YEAR_FIRST_MONTH = 1;
inline constexpr int SAGE_SALES_ONE_MONTH = 1;
inline constexpr int SAGE_SALES_FIRST_RANK = 1;
inline constexpr int SAGE_SALES_RANK_NONE = 0;
inline constexpr int SAGE_SALES_MALL_COUNT_NONE = 0;
inline constexpr int SAGE_SALES_MALL_COUNT_ONE = 1;
inline constexpr int SAGE_SALES_BIN_COUNT_NONE = 0;
inline constexpr double SAGE_SALES_EMPTY_VALUE = 0.0;
inline constexpr double SAGE_SALES_RATIO_ONE = 1.0;
inline constexpr double SAGE_PERCENT_SCALE = 100.0;

inline constexpr int SAGE_SALES_RATE_DECIMALS = 2;
inline constexpr int SAGE_SALES_SHARE_DECIMALS = 1;
inline constexpr int SAGE_SALES_DELTA_DECIMALS = 1;
inline constexpr int SAGE_SALES_RATE_DELTA_DECIMALS = 2;
inline constexpr double SAGE_SALES_DELTA_FLAT_LIMIT = 0.05;
inline constexpr double SAGE_SALES_RATE_DELTA_FLAT_LIMIT = 0.005;
inline constexpr double SAGE_SALES_ROUND_HALF = 0.5;
inline constexpr double SAGE_SALES_ROUND_STEP = 1.0;

inline constexpr double SAGE_SALES_AXIS_EOK = 100000000.0;
inline constexpr double SAGE_SALES_AXIS_MAN = 10000.0;
inline constexpr int SAGE_SALES_AXIS_EOK_DECIMALS = 8;
inline constexpr int SAGE_SALES_AXIS_MAN_DECIMALS = 4;
inline constexpr double SAGE_SALES_AXIS_DECIMAL_BASE = 10.0;
inline constexpr double SAGE_SALES_AXIS_FALLBACK_STEP = 1.0;
inline constexpr double SAGE_SALES_AXIS_STEP_ONE = 1.0;
inline constexpr double SAGE_SALES_AXIS_STEP_TWO = 2.0;
inline constexpr double SAGE_SALES_AXIS_STEP_TWO_HALF = 2.5;
inline constexpr double SAGE_SALES_AXIS_STEP_FIVE = 5.0;
inline constexpr double SAGE_SALES_AXIS_STEP_TEN = 10.0;
inline constexpr int SAGE_SALES_AXIS_TWO_HALF_EXTRA_DECIMALS = 1;
inline constexpr int SAGE_SALES_AXIS_TEN_EXPONENT_SHIFT = 1;
inline constexpr int SAGE_SALES_AXIS_NO_DECIMALS = 0;
inline constexpr int SAGE_SALES_AXIS_RATE_MIN_DECIMALS = 1;

inline constexpr double SAGE_SALES_CHART_HEADROOM_RATIO = 1.05;
inline constexpr int SAGE_SALES_CHART_Y_TICK_INTERVALS = 4;
inline constexpr double SAGE_SALES_CHART_TICK_TOLERANCE = 1e-9;
inline constexpr int SAGE_SALES_CHART_ALL_MARKERS_MAX_POINTS = 7;
inline constexpr int SAGE_SALES_CHART_SINGLE_POINT_COUNT = 1;
inline constexpr std::array<int, 5> SAGE_SALES_CHART_X_TICK_POINT_LIMITS = {7, 15, 24, 45, 120};
inline constexpr std::array<int, 5> SAGE_SALES_CHART_X_TICK_INTERVALS = {1, 2, 3, 7, 14};
inline constexpr int SAGE_SALES_CHART_X_TICK_WIDEST_INTERVAL = 30;
inline const QString SAGE_SALES_LEGEND_ACCESSIBLE_SEPARATOR = QStringLiteral(", ");

inline const QString SAGE_MALL_SECTION_NAVER = QStringLiteral("naver");
inline const QString SAGE_MALL_SECTION_COUPANG = QStringLiteral("coupang");
inline const QString SAGE_MALL_SECTION_CAFE24 = QStringLiteral("cafe24");
inline const QString SAGE_MALL_SECTION_KURLY = QStringLiteral("kurly");

inline QString mallSectionName(SageMall mall)
{
    switch (mall) {
    case SageMall::Naver:
        return SAGE_MALL_SECTION_NAVER;
    case SageMall::Coupang:
        return SAGE_MALL_SECTION_COUPANG;
    case SageMall::Cafe24:
        return SAGE_MALL_SECTION_CAFE24;
    case SageMall::Kurly:
        return SAGE_MALL_SECTION_KURLY;
    }
    return QString();
}

inline constexpr int SAGE_KST_OFFSET_SECONDS = 32400;

inline QTimeZone kstTimeZone()
{
    return QTimeZone::fromSecondsAheadOfUtc(SAGE_KST_OFFSET_SECONDS);
}

inline QDateTime currentKstDateTime()
{
    return QDateTime::currentDateTime(kstTimeZone());
}

inline const QString SAGE_UI_MALL_NAVER_NAME = QStringLiteral("네이버 스마트스토어");
inline const QString SAGE_UI_MALL_COUPANG_NAME = QStringLiteral("쿠팡 윙");
inline const QString SAGE_UI_MALL_CAFE24_NAME = QStringLiteral("CAFE24 자사몰");
inline const QString SAGE_UI_MALL_KURLY_NAME = QStringLiteral("마켓컬리");
inline const QString SAGE_UI_MALL_NAVER_SHORT_NAME = QStringLiteral("스마트스토어");
inline const QString SAGE_UI_MALL_COUPANG_SHORT_NAME = QStringLiteral("쿠팡 윙");
inline const QString SAGE_UI_MALL_CAFE24_SHORT_NAME = QStringLiteral("CAFE24");
inline const QString SAGE_UI_MALL_KURLY_SHORT_NAME = QStringLiteral("마켓컬리");

inline const QString SAGE_UI_MALL_STATE_NORMAL = QStringLiteral("정상");
inline const QString SAGE_UI_MALL_STATE_LOADING = QStringLiteral("불러오는 중");
inline const QString SAGE_UI_MALL_STATE_ERROR = QStringLiteral("연동 오류");
inline const QString SAGE_UI_MALL_STATE_ROCKET_GROWTH_ERROR = QStringLiteral("로켓그로스 오류");
inline const QString SAGE_UI_MALL_STATE_UNLINKED = QStringLiteral("미연동");
inline const QString SAGE_UI_MALL_STATE_NOT_PROVIDED = QStringLiteral("미제공");
inline const QString SAGE_UI_MALL_STATE_EMPTY_RANGE = QStringLiteral("범위 없음");

inline const QString SAGE_UI_METRIC_REVENUE = QStringLiteral("총매출");
inline const QString SAGE_UI_METRIC_VISITORS = QStringLiteral("방문고객수");
inline const QString SAGE_UI_METRIC_AVERAGE_ORDER_VALUE = QStringLiteral("상품결제단가");
inline const QString SAGE_UI_METRIC_CONVERSION_RATE = QStringLiteral("구매전환율");

inline const QString SAGE_UI_UNIT_WON = QStringLiteral("원");
inline const QString SAGE_UI_UNIT_PERSON = QStringLiteral("명");
inline const QString SAGE_UI_UNIT_PERCENT = QStringLiteral("%");

inline const QString SAGE_UI_PERIOD_TODAY = QStringLiteral("오늘");
inline const QString SAGE_UI_PERIOD_RECENT_DAYS_FORMAT = QStringLiteral("최근 %1일");
inline const QString SAGE_UI_PERIOD_CUSTOM = QStringLiteral("직접 지정");
inline const QString SAGE_UI_PERIOD_DATE_FORMAT = QStringLiteral("yyyy.MM.dd");
inline const QString SAGE_UI_PERIOD_SHORT_DATE_FORMAT = QStringLiteral("MM.dd");
inline const QString SAGE_UI_PERIOD_DATE_WEEKDAY_FORMAT = QStringLiteral("yyyy.MM.dd (ddd)");
inline const QString SAGE_UI_PERIOD_RANGE_FORMAT = QStringLiteral("%1 ~ %2");
inline const QString SAGE_UI_PERIOD_OPEN_RANGE_FORMAT = QStringLiteral("%1 ~");
inline const QString SAGE_UI_PERIOD_CURRENT_TIME_FORMAT = QStringLiteral("현재 %1");
inline const QString SAGE_UI_PERIOD_CAPTION_TODAY_FORMAT = QStringLiteral("비교: 어제 %1 ~ %2");
inline const QString SAGE_UI_PERIOD_CAPTION_VISITOR_HOURS_FORMAT = QStringLiteral("방문자는 %1까지 비교 · %2시간 단위");
inline const QString SAGE_UI_PERIOD_EMPTY_RANGE = QStringLiteral("선택한 범위가 비어 있습니다");
inline const QString SAGE_UI_PERIOD_CAPTION_RECENT_FORMAT = QStringLiteral("%1 ~ %2 (%3일) · 비교: %4 ~ %5");
inline const QString SAGE_UI_PERIOD_CAPTION_CUSTOM_FORMAT = QStringLiteral("%1일 · 비교: %2 ~ %3");
inline const QString SAGE_UI_PERIOD_HINT_PICK_END_FORMAT = QStringLiteral("종료일을 고르세요 — 최대 %1일 (%2 ~ %3)");
inline const QString SAGE_UI_PERIOD_HINT_SELECTED_FORMAT = QStringLiteral("%1일 선택 · 최대 %2일 (윤년 포함 시 %3일)");
inline const QString SAGE_UI_PERIOD_MONTH_TITLE_FORMAT = QStringLiteral("%1년 %2월");
inline const QString SAGE_UI_PERIOD_START_LABEL = QStringLiteral("시작");
inline const QString SAGE_UI_PERIOD_END_LABEL = QStringLiteral("종료");
inline const QString SAGE_UI_PERIOD_RANGE_MARK = QStringLiteral("~");
inline const QString SAGE_UI_PERIOD_END_PLACEHOLDER = QStringLiteral("종료일 선택");
inline const QString SAGE_UI_PERIOD_CANCEL = QStringLiteral("취소");
inline const QString SAGE_UI_PERIOD_CONFIRM = QStringLiteral("확인");
inline const QString SAGE_UI_PERIOD_HOUR_HINT = QStringLiteral("현재 시각 이후는 고를 수 없습니다");
inline const QStringList SAGE_UI_CALENDAR_WEEKDAYS = {
    QStringLiteral("일"), QStringLiteral("월"), QStringLiteral("화"), QStringLiteral("수"),
    QStringLiteral("목"), QStringLiteral("금"), QStringLiteral("토"),
};

inline const QString SAGE_UI_SALES_UP_MARK = QStringLiteral("▲");
inline const QString SAGE_UI_SALES_DOWN_MARK = QStringLiteral("▼");
inline const QString SAGE_UI_SALES_FLAT_MARK = QStringLiteral("–");
inline const QString SAGE_UI_SALES_PLUS_SIGN = QStringLiteral("+");
inline const QString SAGE_UI_SALES_MINUS_SIGN = QStringLiteral("−");
inline const QString SAGE_UI_SALES_PERCENT_FORMAT = QStringLiteral("%1%");
inline const QString SAGE_UI_SALES_DELTA_PERCENT_FORMAT = QStringLiteral("%1 %2%");
inline const QString SAGE_UI_SALES_DELTA_POINT_FORMAT = QStringLiteral("%1 %2%p");
inline const QString SAGE_UI_SALES_DIFF_PERCENT_FORMAT = QStringLiteral("%1%2%");
inline const QString SAGE_UI_SALES_DIFF_POINT_FORMAT = QStringLiteral("%1%2%p");
inline const QString SAGE_UI_SALES_TOTAL_SUM = QStringLiteral("합계");
inline const QString SAGE_UI_SALES_TOTAL_OVERALL = QStringLiteral("전체");
inline const QString SAGE_UI_SALES_TOTAL_LABEL_FORMAT = QStringLiteral("%1 · %2곳");
inline const QString SAGE_UI_SALES_NAME_SEPARATOR = QStringLiteral(" · ");
inline const QString SAGE_UI_SALES_PREVIOUS_DAYS_FORMAT = QStringLiteral("이전 %1일");
inline const QString SAGE_UI_SALES_PREVIOUS_SAME_HOURS = QStringLiteral("어제 같은 시간");
inline const QString SAGE_UI_SALES_PREVIOUS_UNTIL_HOUR_FORMAT = QStringLiteral("어제 ~%1");
inline const QString SAGE_UI_SALES_EXCLUDED_LABEL_FORMAT = QStringLiteral("%1 (%2 제외)");
inline const QString SAGE_UI_SALES_PARENTHESIZED_LABEL_FORMAT = QStringLiteral("%1 (%2)");
inline const QString SAGE_UI_SALES_MALL_COUNT_FORMAT = QStringLiteral("%1곳");
inline const QString SAGE_UI_SALES_STATE_MALL_COUNT_FORMAT = QStringLiteral("%1곳 %2");
inline const QString SAGE_UI_SALES_COMPARED_FORMAT = QStringLiteral("%1 대비");
inline const QString SAGE_UI_SALES_COMPARED_UNTIL_HOUR_FORMAT = QStringLiteral("%1까지 · 어제 대비");
inline const QString SAGE_UI_SALES_COMPARED_FROM_HOUR_FORMAT = QStringLiteral("%1부터 비교");
inline const QString SAGE_UI_SALES_REFRESHING = QStringLiteral("갱신 중");
inline const QString SAGE_UI_SALES_LOADING_COUNT_FORMAT = QStringLiteral("%1곳 받는 중");
inline const QString SAGE_UI_SALES_NO_NORMAL_MALL = QStringLiteral("정상 쇼핑몰 없음");
inline const QString SAGE_UI_SALES_SHARE_FORMAT = QStringLiteral("비중 %1");
inline const QString SAGE_UI_SALES_DIFFERENCE_FORMAT = QStringLiteral("전체 대비 %1");
inline const QString SAGE_UI_SALES_CAUSE_LOADING = QStringLiteral("요청 중");
inline const QString SAGE_UI_SALES_CAUSE_UNLINKED = QStringLiteral("설정 파일에 연동 정보 없음");
inline const QString SAGE_UI_SALES_CAUSE_NOT_PROVIDED = QStringLiteral("API에 해당 지표 없음");
inline const QString SAGE_UI_SALES_CAUSE_EMPTY_RANGE_FORMAT = QStringLiteral("%1 ~ %2 · 요청 안 함");
inline const QString SAGE_SALES_CAUSE_LINE_BREAK = QStringLiteral("\n");
inline const QString SAGE_ERROR_TEXT_JOIN_FORMAT = QStringLiteral("%1 %2");
inline const QString SAGE_UI_SALES_CAUSE_LINE_SEPARATOR = QStringLiteral(" · ");
inline const QString SAGE_UI_SALES_VALUE_UNIT_FORMAT = QStringLiteral("%1 %2");
inline const QString SAGE_UI_SALES_PAIR_FORMAT = QStringLiteral("%1 · %2");
inline const QString SAGE_UI_SALES_PERIOD_AVERAGE = QStringLiteral("기간 평균");
inline const QString SAGE_UI_SALES_COMPARE_TITLE = QStringLiteral("쇼핑몰 비교");
inline const QString SAGE_UI_SALES_REFERENCE_FORMAT = QStringLiteral("세로선 = 전체 %1");
inline const QString SAGE_UI_SALES_UNIT_NOTE_FORMAT = QStringLiteral("단위 %1");
inline const QString SAGE_UI_SALES_TABLE_TITLE = QStringLiteral("쇼핑몰별 상세");
inline const QString SAGE_UI_SALES_TABLE_NOTE_EXCLUDED_FORMAT =
    QStringLiteral("%1 제외 — 합계 · 비중 · 순위는 %2곳 기준");
inline const QString SAGE_UI_SALES_TABLE_NOTE_FULL_DIGITS = QStringLiteral("금액은 원 단위 전체 표기");
inline const QString SAGE_UI_SALES_TABLE_NOTE_REFUND_UNDEDUCTED =
    QStringLiteral("쿠팡 로켓그로스 몫은 취소 · 반품 차감 전 금액");
inline const QString SAGE_UI_SALES_COLUMN_RANK = QStringLiteral("순위");
inline const QString SAGE_UI_SALES_COLUMN_MALL = QStringLiteral("쇼핑몰");
inline const QString SAGE_UI_SALES_COLUMN_VALUE_FORMAT = QStringLiteral("%1 (%2)");
inline const QString SAGE_UI_SALES_COLUMN_SHARE = QStringLiteral("비중");
inline const QString SAGE_UI_SALES_COLUMN_DIFFERENCE = QStringLiteral("전체 대비");
inline const QString SAGE_UI_SALES_COLUMN_DELTA = QStringLiteral("증감");
inline const QString SAGE_UI_SALES_COLUMN_STATE = QStringLiteral("상태");
inline const QString SAGE_UI_SALES_LAST_SUCCESS_FORMAT = QStringLiteral("마지막 성공 %1");
inline const QString SAGE_UI_SALES_LAST_SUCCESS_TIME_FORMAT = QStringLiteral("MM.dd HH:mm");
inline const QString SAGE_UI_SALES_RETRY_HINT = QStringLiteral("새로고침하면 다시 요청합니다");
inline const QString SAGE_UI_SALES_ROCKET_GROWTH_EXCLUDED =
    QStringLiteral("로켓그로스 주문을 받지 못해 쿠팡 전체를 뺐습니다");
inline const QString SAGE_UI_SALES_UNLINKED_CAUSE = QStringLiteral("연동 정보 없음");
inline const QString SAGE_UI_SALES_UNLINKED_DETAIL_FORMAT =
    QStringLiteral("%1 의 [%2] 항목에 연동 정보를 등록한 뒤 새로고침");
inline const QString SAGE_UI_SALES_NOT_PROVIDED_CAUSE = QStringLiteral("해당 지표 없음");
inline const QString SAGE_UI_SALES_NOT_PROVIDED_VISITORS_FORMAT =
    QStringLiteral("%1 API는 방문고객수를 제공하지 않습니다");
inline const QString SAGE_UI_SALES_NOT_PROVIDED_RATE_FORMAT =
    QStringLiteral("%1 API가 방문고객수를 제공하지 않아 계산할 수 없습니다");
inline const QString SAGE_UI_SALES_AXIS_EOK_FORMAT = QStringLiteral("%1억");
inline const QString SAGE_UI_SALES_AXIS_MAN_FORMAT = QStringLiteral("%1만");
inline const QString SAGE_UI_SALES_DAY_AXIS_FORMAT = QStringLiteral("MM.dd");
inline const QString SAGE_UI_SALES_DAY_TITLE_FORMAT = QStringLiteral("MM.dd (ddd)");
inline const QString SAGE_UI_SALES_HOUR_AXIS_FORMAT = QStringLiteral("%1시");
inline const QString SAGE_UI_SALES_HOUR_TIME_FORMAT = QStringLiteral("HH:mm");
inline const QString SAGE_UI_SALES_HOUR_TITLE_FORMAT = QStringLiteral("%1 ~ %2");
inline const QString SAGE_UI_SALES_CHART_DAILY_TITLE_FORMAT = QStringLiteral("일별 %1");
inline const QString SAGE_UI_SALES_CHART_HOURLY_TITLE_FORMAT = QStringLiteral("시간대별 %1");
inline const QString SAGE_UI_SALES_CHART_LOADING_TITLE = QStringLiteral("데이터를 받는 중입니다");
inline const QString SAGE_UI_SALES_CHART_PROGRESS_FORMAT = QStringLiteral("%1 / %2곳 완료");
inline const QString SAGE_UI_SALES_CHART_EMPTY_TITLE = QStringLiteral("표시할 쇼핑몰이 없습니다");
inline const QString SAGE_UI_SALES_CHART_EMPTY_BODY = QStringLiteral("연동 상태를 확인한 뒤 새로고침하세요");
inline const QString SAGE_UI_SALES_CHART_EMPTY_RANGE_BODY_FORMAT = QStringLiteral("%1 ~ %2 — %3부터 값이 표시됩니다");
inline const QString SAGE_UI_SALES_TOOLTIP_TOTAL_FORMAT = QStringLiteral("%1 %2");
inline const QString SAGE_UI_SALES_ANALYSIS = QStringLiteral("매출 분석");
inline const QString SAGE_UI_SALES_REFRESH_BUTTON = QStringLiteral("새로고침");
inline const QString SAGE_UI_SALES_BASIS_REFUND_DEDUCTED = QStringLiteral("취소·반품 차감");
inline const QString SAGE_UI_SALES_BASIS_REFUND_INCLUDED = QStringLiteral("취소·반품 포함");
inline const QString SAGE_UI_SALES_BASIS_SHIPPING_FEE_INCLUDED = QStringLiteral("배송비 포함");
inline const QString SAGE_UI_SALES_BASIS_SHIPPING_FEE_EXCLUDED = QStringLiteral("배송비 제외");
inline const QString SAGE_UI_SALES_BASIS_REFUND_OPTION = QStringLiteral("취소 · 반품 차감");
inline const QString SAGE_UI_SALES_BASIS_REFUND_NOTE = QStringLiteral("끄면 취소 · 반품된 주문도 매출에 넣습니다");
inline const QString SAGE_UI_SALES_BASIS_REFUND_UNDEDUCTED_NOTE =
    QStringLiteral("쿠팡 로켓그로스 주문은 취소 · 반품을 알 수 없어\n결제 금액 그대로 넣습니다");
inline const QString SAGE_UI_SALES_BASIS_SHIPPING_FEE_OPTION = QStringLiteral("배송비 포함");
inline const QString SAGE_UI_SALES_BASIS_SHIPPING_FEE_NOTE = QStringLiteral("결제 금액에 배송비를 더합니다");
inline const QString SAGE_UI_SALES_BASIS_SHIPPING_FEE_EXCLUDED_FORMAT =
    QStringLiteral("%1는 늘 배송비를 빼고 계산합니다");
inline const QString SAGE_UI_SALES_BASIS_NOT_APPLIED_FORMAT = QStringLiteral("%1에는 적용되지 않습니다");
inline const QString SAGE_UI_SALES_REFRESH_BUSY_BUTTON = QStringLiteral("새로고침 중");
inline const QString SAGE_UI_SALES_SYNC_FIRST_LOAD = QStringLiteral("처음 데이터를 받는 중");
inline const QString SAGE_UI_SALES_SYNC_PERIOD_CHANGE = QStringLiteral("기간을 바꿔 다시 받는 중");
inline const QString SAGE_UI_SALES_SYNC_REFRESH = QStringLiteral("동기화 중");
inline const QString SAGE_UI_SALES_SYNC_PROGRESS_FORMAT = QStringLiteral("%1 — %2 / %3곳 완료");
inline const QString SAGE_UI_SALES_SYNC_DONE_FORMAT = QStringLiteral("동기화 완료 %1 / %2곳 · %3");
inline const QString SAGE_UI_SALES_SYNC_ERROR_FORMAT = QStringLiteral(" · %1 %2 — %3");
inline const QString SAGE_UI_SALES_SYNC_ERRORS_FORMAT = QStringLiteral(" · %1곳 오류 (%2)");
inline const QString SAGE_UI_SALES_SYNC_ERROR_MALL_FORMAT = QStringLiteral("%1 %2");
inline const QString SAGE_UI_SALES_SYNC_UNLINKED_FORMAT = QStringLiteral(" · %1 미연동 — %2에 연동 정보 필요");
inline const QString SAGE_UI_SALES_SYNC_EMPTY_RANGE_FORMAT =
    QStringLiteral("%1 %2 ~ %3 · 범위가 비어 있어 요청하지 않음");
inline const QString SAGE_UI_SALES_SYNC_ONGOING_FORMAT = QStringLiteral("%1…");
inline const QString SAGE_UI_SALES_SYNC_PERIOD_CHANGE_CAPTION = QStringLiteral("기간 변경 — 다시 받는 중…");
inline const QString SAGE_UI_SALES_LAST_SYNC_FORMAT = QStringLiteral("마지막 동기화 %1");
inline const QString SAGE_UI_SALES_LAST_SYNC_NONE = QStringLiteral("마지막 동기화 없음");
inline const QString SAGE_UI_SALES_NO_LINKED_MALL = QStringLiteral("연동된 쇼핑몰 없음");
inline const QString SAGE_UI_SALES_SYNC_NO_LINKED_MALL_FORMAT = QStringLiteral("%1 — %2에 연동 정보 필요");
inline const QString SAGE_UI_SALES_SYNC_TIME_FORMAT = QStringLiteral("%1 %2");
inline const QString SAGE_UI_ERROR_DETAIL_NAME = QStringLiteral("오류 상세");
inline const QString SAGE_UI_ERROR_DETAIL_TITLE_FORMAT = QStringLiteral("%1 · %2곳");
inline const QString SAGE_UI_ERROR_DETAIL_OCCURRED_FORMAT = QStringLiteral("발생 %1");
inline const QString SAGE_UI_ERROR_DETAIL_CAUSE = QStringLiteral("원인");
inline const QString SAGE_UI_ERROR_DETAIL_DETAIL = QStringLiteral("세부");
inline const QString SAGE_UI_ERROR_DETAIL_REQUEST = QStringLiteral("요청");
inline const QString SAGE_UI_ERROR_DETAIL_LAST_SUCCESS = QStringLiteral("마지막 성공");
inline const QString SAGE_UI_ERROR_DETAIL_SERVER_RESPONSE = QStringLiteral("서버 응답");
inline const QString SAGE_UI_ERROR_DETAIL_NO_SERVER_RESPONSE = QStringLiteral("서버가 응답 내용을 보내지 않았습니다.");
inline const QString SAGE_UI_ERROR_DETAIL_SERVER_RESPONSE_TOO_LONG_FORMAT =
    QStringLiteral("응답은 정상으로 받았지만 %1자가 넘어 담지 않았습니다.");
inline const QString SAGE_UI_ERROR_DETAIL_SERVER_RESPONSE_TOO_LONG_SIZE_FORMAT =
    QStringLiteral("응답은 정상으로 받았지만 %1자가 넘어(%2) 담지 않았습니다.");
inline const QString SAGE_UI_ERROR_DETAIL_SERVER_RESPONSE_COMBINED =
    QStringLiteral("여러 응답을 합쳐 비교한 결과라 응답 원문은 담지 않았습니다.");
inline const QString SAGE_UI_ERROR_DETAIL_SERVER_RESPONSE_OMITTED_HINT_FORMAT =
    QStringLiteral("문제가 된 값은 위 「%1」 줄에 있습니다.");
inline const QString SAGE_UI_ERROR_DETAIL_APP_ERROR_FORMAT = QStringLiteral("서버와 관계없이 %1 안에서 난 오류입니다.");
inline const QString SAGE_UI_ERROR_DETAIL_APP_ERROR_HINT_FORMAT =
    QStringLiteral("원인이 된 파일 · 값은 위 「%1」 줄에 있습니다.");
inline const QString SAGE_ERROR_DETAIL_NOTE_LINE_SEPARATOR = QStringLiteral("\n");
inline const QString SAGE_UI_ERROR_DETAIL_COPY = QStringLiteral("오류 내용 복사");
inline const QString SAGE_UI_ERROR_DETAIL_COPIED = QStringLiteral("복사했습니다");
inline const QString SAGE_UI_ERROR_DETAIL_CLOSE = QStringLiteral("닫기");
inline const QString SAGE_UI_ERROR_DETAIL_HINT_FORMAT =
    QStringLiteral("문의할 때 「%1」로 복사한 내용을 붙여 보내 주세요.");
inline const QString SAGE_UI_ERROR_DETAIL_BUTTON = QStringLiteral("자세히");
inline const QString SAGE_UI_ERROR_DETAIL_LINK = QStringLiteral("오류 자세히");
inline const QString SAGE_UI_ERROR_REPORT_TITLE_FORMAT = QStringLiteral("%1 %2 · %3 · 버전 %4");
inline const QString SAGE_UI_ERROR_REPORT_PERIOD = QStringLiteral("기간");
inline const QString SAGE_UI_ERROR_REPORT_MALL_FORMAT = QStringLiteral("[%1] %2");
inline const QString SAGE_UI_ERROR_REPORT_FIELD_FORMAT = QStringLiteral("%1: %2");
inline const QString SAGE_UI_ERROR_REPORT_FIELD_TITLE_FORMAT = QStringLiteral("%1:");
inline const QString SAGE_UI_ERROR_REPORT_NO_SERVER_RESPONSE = QStringLiteral("(없음)");
inline const QString SAGE_UI_ERROR_REPORT_SERVER_RESPONSE_TOO_LONG_FORMAT =
    QStringLiteral("(정상으로 받음 · %1자 넘어 담지 않음)");
inline const QString SAGE_UI_ERROR_REPORT_SERVER_RESPONSE_TOO_LONG_SIZE_FORMAT =
    QStringLiteral("(정상으로 받음 · %1 · %2자 넘어 담지 않음)");
inline const QString SAGE_UI_ERROR_REPORT_SERVER_RESPONSE_COMBINED =
    QStringLiteral("(정상으로 받음 · 여러 응답 비교 · 담지 않음)");
inline const QString SAGE_UI_ERROR_REPORT_APP_ERROR = QStringLiteral("(해당 없음 · 앱 안에서 난 오류)");
inline const QString SAGE_UI_BYTE_SIZE_B_FORMAT = QStringLiteral("%1 B");
inline const QString SAGE_UI_BYTE_SIZE_KB_FORMAT = QStringLiteral("%1 KB");
inline const QString SAGE_UI_BYTE_SIZE_MB_FORMAT = QStringLiteral("%1 MB");
inline constexpr qint64 SAGE_BYTES_PER_KB = 1024;
inline constexpr qint64 SAGE_BYTES_PER_MB = SAGE_BYTES_PER_KB * SAGE_BYTES_PER_KB;
inline constexpr int SAGE_BYTE_SIZE_MB_DECIMALS = 1;
inline constexpr int SAGE_SERVER_RESPONSE_PREVIEW_LENGTH = 300;
inline const QString SAGE_ERROR_REPORT_LINE_SEPARATOR = QStringLiteral("\n");
inline const QString SAGE_ERROR_REPORT_BLOCK_SEPARATOR = QStringLiteral("\n\n");

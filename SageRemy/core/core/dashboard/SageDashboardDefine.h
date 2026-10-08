#pragma once

#include <QList>
#include <QString>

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

enum class SageSalesDeltaDirection
{
    Up,
    Down,
    Flat
};

inline const QList<SageMall> SAGE_MALLS = {SageMall::Naver, SageMall::Coupang, SageMall::Cafe24, SageMall::Kurly};

inline constexpr int SAGE_RECENT_WEEK_DAYS = 7;
inline constexpr int SAGE_RECENT_MONTH_DAYS = 30;
inline constexpr int SAGE_CUSTOM_PERIOD_LIMIT_YEARS = 1;
inline constexpr int SAGE_SALES_ONE_DAY = 1;
inline constexpr int SAGE_SALES_MONTH_FIRST_DAY = 1;
inline constexpr int SAGE_SALES_FIRST_RANK = 1;
inline constexpr int SAGE_SALES_RANK_NONE = 0;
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

inline const QString SAGE_UI_MALL_NAVER_NAME = QStringLiteral("네이버 스마트스토어");
inline const QString SAGE_UI_MALL_COUPANG_NAME = QStringLiteral("쿠팡 윙");
inline const QString SAGE_UI_MALL_CAFE24_NAME = QStringLiteral("CAFE24 자사몰");
inline const QString SAGE_UI_MALL_KURLY_NAME = QStringLiteral("마켓컬리");
inline const QString SAGE_UI_MALL_NAVER_SHORT_NAME = QStringLiteral("스마트스토어");
inline const QString SAGE_UI_MALL_COUPANG_SHORT_NAME = QStringLiteral("쿠팡 윙");
inline const QString SAGE_UI_MALL_CAFE24_SHORT_NAME = QStringLiteral("CAFE24");
inline const QString SAGE_UI_MALL_KURLY_SHORT_NAME = QStringLiteral("마켓컬리");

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
inline const QString SAGE_UI_SALES_AXIS_EOK_FORMAT = QStringLiteral("%1억");
inline const QString SAGE_UI_SALES_AXIS_MAN_FORMAT = QStringLiteral("%1만");

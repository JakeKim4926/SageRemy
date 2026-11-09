#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QList>
#include <QString>

enum class SageMallDemoState
{
    Normal,
    Loading,
    Error,
    Unlinked
};

inline const QString SAGE_MALL_SETTINGS_FILE_NAME = QStringLiteral("sageremy.ini");
inline const QString SAGE_MALL_SETTINGS_EXAMPLE_RESOURCE = QStringLiteral(":/settings/sageremy.ini.example");
inline const QString SAGE_MALL_KEY_DEMO_STATE = QStringLiteral("demo_state");
inline const QString SAGE_MALL_KEY_LAST_SUCCESS = QStringLiteral("last_success");
inline const QString SAGE_MALL_DEMO_STATE_NORMAL = QStringLiteral("normal");
inline const QString SAGE_MALL_DEMO_STATE_LOADING = QStringLiteral("loading");
inline const QString SAGE_MALL_DEMO_STATE_ERROR = QStringLiteral("error");

inline const QString SAGE_MALL_ERROR_DIRECTORY_NOT_FOUND = QStringLiteral("설정 폴더 경로를 찾을 수 없습니다. File=%1");
inline const QString SAGE_MALL_ERROR_SAVE = QStringLiteral("설정 파일 저장 실패. File=%1");
inline const QString SAGE_MALL_ERROR_EXAMPLE_READ = QStringLiteral("설정 예시를 읽을 수 없습니다. Resource=%1");
inline const QString SAGE_MALL_ERROR_CREATE = QStringLiteral("설정 파일 생성 실패. File=%1");
inline const QString SAGE_MALL_ERROR_UNLINKED = QStringLiteral("연동 정보가 없는 쇼핑몰입니다. Mall=%1");
inline const QString SAGE_MALL_ERROR_CANCELED = QStringLiteral("요청이 취소되었습니다. Mall=%1");
inline const QString SAGE_MALL_ERROR_FUTURE_DATE = QStringLiteral("기준일 뒤의 날짜는 요청할 수 없습니다. Date=%1");
inline const QString SAGE_UI_DEMO_MALL_ERROR_CAUSE = QStringLiteral("인증 만료 (HTTP 401)");

inline constexpr int SAGE_DEMO_RESPONSE_DELAY_MS = 600;
inline constexpr int SAGE_DEMO_RESPONSE_STEP_MS = 350;
inline constexpr int SAGE_DEMO_CANCEL_POLL_MS = 50;

inline constexpr qint64 SAGE_DEMO_RANDOM_SEED_MULTIPLIER = 7919;
inline constexpr qint64 SAGE_DEMO_RANDOM_MULTIPLIER = 16807;
inline constexpr qint64 SAGE_DEMO_RANDOM_MODULUS = 2147483647;
inline constexpr qint64 SAGE_DEMO_RANDOM_OFFSET = 1;
inline constexpr double SAGE_DEMO_RANDOM_RANGE = 2147483646.0;
inline constexpr qint64 SAGE_DEMO_HISTORY_SEED_OFFSET = 1000;
inline constexpr qint64 SAGE_DEMO_SEED_NONE = 0;

inline constexpr double SAGE_DEMO_FACTOR_ONE = 1.0;
inline constexpr double SAGE_DEMO_NOISE_CENTER = 0.5;
inline constexpr double SAGE_DEMO_VISITORS_NOISE = 0.16;
inline constexpr double SAGE_DEMO_ORDERS_NOISE = 0.2;
inline constexpr double SAGE_DEMO_REVENUE_NOISE = 0.12;
inline constexpr double SAGE_DEMO_HOUR_NOISE = 0.3;
inline constexpr int SAGE_DEMO_TREND_CENTER_INDEX = 30;
inline constexpr int SAGE_DEMO_REFERENCE_DAY_INDEX = 60;
inline constexpr int SAGE_DEMO_FIRST_DAY_INDEX = 0;
inline constexpr int SAGE_DEMO_HISTORY_DAY_COUNT_NONE = 0;
inline constexpr double SAGE_DEMO_MINUTES_PER_HOUR = 60.0;
inline constexpr double SAGE_DEMO_MIN_HOUR_FRACTION = 0.05;

struct SageDemoMallProfile
{
    SageMall m_mall = SageMall::Naver;
    double m_visitors = SAGE_SALES_EMPTY_VALUE;
    double m_conversion = SAGE_SALES_EMPTY_VALUE;
    double m_averageOrderValue = SAGE_SALES_EMPTY_VALUE;
    double m_trend = SAGE_SALES_EMPTY_VALUE;
    double m_weekendChange = SAGE_SALES_EMPTY_VALUE;
    qint64 m_seed = SAGE_DEMO_SEED_NONE;
    bool m_isVisitorsProvided = true;
};

inline const QString SAGE_COUPANG_API_HOST = QStringLiteral("https://api-gateway.coupang.com");
inline const QString SAGE_COUPANG_ORDERSHEETS_PATH =
    QStringLiteral("/v2/providers/openapi/apis/api/v5/vendors/%1/ordersheets");
inline const QString SAGE_COUPANG_CHECK_QUERY =
    QStringLiteral("createdAtFrom=%1&createdAtTo=%1&status=ACCEPT&maxPerPage=1");
inline const QString SAGE_COUPANG_SIGNED_DATE_FORMAT = QStringLiteral("yyMMdd'T'HHmmss'Z'");
inline const QString SAGE_COUPANG_METHOD_GET = QStringLiteral("GET");
inline const QString SAGE_COUPANG_AUTHORIZATION_FORMAT =
    QStringLiteral("CEA algorithm=HmacSHA256, access-key=%1, signed-date=%2, signature=%3");
inline constexpr char SAGE_COUPANG_CONTENT_TYPE[] = "application/json;charset=UTF-8";
inline constexpr int SAGE_MALL_CONNECTION_TIMEOUT_MS = 15000;
inline constexpr int SAGE_MALL_CONNECTION_BODY_PREVIEW = 300;
inline constexpr int SAGE_HTTP_STATUS_NONE = 0;
inline constexpr int SAGE_HTTP_OK = 200;
inline constexpr int SAGE_HTTP_UNAUTHORIZED = 401;
inline constexpr int SAGE_HTTP_FORBIDDEN = 403;
inline constexpr int SAGE_HTTP_BAD_REQUEST = 400;
inline constexpr char SAGE_MALL_FORM_CONTENT_TYPE[] = "application/x-www-form-urlencoded";
inline const QString SAGE_MALL_ACCESS_TOKEN_KEY = QStringLiteral("access_token");
inline const QString SAGE_MALL_BEARER_FORMAT = QStringLiteral("Bearer %1");
inline const QString SAGE_HTTP_IP_WORD_PATTERN = QStringLiteral("(?<![A-Za-z])IP(?![A-Za-z])");
inline constexpr char SAGE_HTTP_HEADER_AUTHORIZATION[] = "Authorization";
inline constexpr char SAGE_HTTP_HEADER_CONTENT_TYPE[] = "Content-Type";
inline const QString SAGE_HTTP_QUERY_MARK = QStringLiteral("?");
inline constexpr char SAGE_HTTP_FORM_PAIR_SEPARATOR = '&';
inline constexpr char SAGE_HTTP_FORM_KEY_VALUE_SEPARATOR = '=';
inline const QString SAGE_HTTP_BASIC_FORMAT = QStringLiteral("Basic %1");
inline const QString SAGE_HTTP_BASIC_CREDENTIAL_FORMAT = QStringLiteral("%1:%2");
inline const QString SAGE_OAUTH_KEY_GRANT_TYPE = QStringLiteral("grant_type");
inline const QString SAGE_OAUTH_KEY_CLIENT_ID = QStringLiteral("client_id");
inline const QString SAGE_OAUTH_KEY_CODE = QStringLiteral("code");
inline const QString SAGE_OAUTH_KEY_REDIRECT_URI = QStringLiteral("redirect_uri");
inline const QString SAGE_OAUTH_KEY_RESPONSE_TYPE = QStringLiteral("response_type");
inline const QString SAGE_OAUTH_KEY_STATE = QStringLiteral("state");
inline const QString SAGE_OAUTH_KEY_SCOPE = QStringLiteral("scope");
inline const QString SAGE_OAUTH_GRANT_CLIENT_CREDENTIALS = QStringLiteral("client_credentials");
inline const QString SAGE_OAUTH_GRANT_AUTHORIZATION_CODE = QStringLiteral("authorization_code");
inline const QString SAGE_OAUTH_RESPONSE_TYPE_CODE = QStringLiteral("code");
inline constexpr char SAGE_COUPANG_HEADER_REQUESTED_BY[] = "X-Requested-By";

inline const QString SAGE_NAVER_API_HOST = QStringLiteral("https://api.commerce.naver.com/external");
inline const QString SAGE_NAVER_TOKEN_PATH = QStringLiteral("/v1/oauth2/token");
inline const QString SAGE_NAVER_ORDERS_PATH = QStringLiteral("/v1/pay-order/seller/product-orders");
inline const QString SAGE_NAVER_CHECK_QUERY = QStringLiteral("from=%1&rangeType=PAYED_DATETIME&pageSize=1");
inline const QString SAGE_NAVER_DAY_START_SUFFIX = QStringLiteral("T00:00:00.000+09:00");
inline const QString SAGE_NAVER_SIGN_PASSWORD_FORMAT = QStringLiteral("%1_%2");
inline const QString SAGE_NAVER_FORM_TIMESTAMP = QStringLiteral("timestamp");
inline const QString SAGE_NAVER_FORM_CLIENT_SECRET_SIGN = QStringLiteral("client_secret_sign");
inline const QString SAGE_NAVER_FORM_TYPE = QStringLiteral("type");
inline const QString SAGE_NAVER_TOKEN_TYPE_SELF = QStringLiteral("SELF");

inline const QString SAGE_HTTPS_SCHEME = QStringLiteral("https");
inline const QString SAGE_CAFE24_MALL_ID_PATTERN = QStringLiteral("^[A-Za-z0-9](?:[A-Za-z0-9-]*[A-Za-z0-9])?$");
inline const QString SAGE_CAFE24_API_HOST_FORMAT = QStringLiteral("%1.cafe24api.com");
inline const QString SAGE_CAFE24_AUTHORIZE_PATH = QStringLiteral("/api/v2/oauth/authorize");
inline const QString SAGE_CAFE24_TOKEN_PATH = QStringLiteral("/api/v2/oauth/token");
inline const QString SAGE_CAFE24_ORDERS_COUNT_PATH = QStringLiteral("/api/v2/admin/orders/count");
inline const QString SAGE_CAFE24_QUERY_START_DATE = QStringLiteral("start_date");
inline const QString SAGE_CAFE24_QUERY_END_DATE = QStringLiteral("end_date");
inline const QString SAGE_CAFE24_SCOPE = QStringLiteral("mall.read_order");
inline const QString SAGE_CAFE24_STATE = QStringLiteral("sageremy");

inline const QList<double> SAGE_DEMO_HOUR_WEIGHTS = {1.0, 0.6, 0.4, 0.3, 0.3, 0.4, 0.8, 1.4, 2.0, 2.6, 3.0, 3.2,
                                                     3.6, 3.3, 3.1, 3.0, 3.2, 3.6, 4.0, 4.6, 5.2, 5.0, 3.6, 2.0};

inline const QList<SageDemoMallProfile> SAGE_DEMO_MALL_PROFILES = {
    {SageMall::Naver, 14200.0, 0.029, 46800.0, 0.004, 0.10, 11, true},
    {SageMall::Coupang, 9600.0, 0.041, 31200.0, 0.002, 0.06, 23, true},
    {SageMall::Cafe24, 3100.0, 0.018, 58400.0, -0.003, -0.08, 37, true},
    {SageMall::Kurly, 2400.0, 0.026, 27500.0, 0.005, 0.04, 41, false},
};

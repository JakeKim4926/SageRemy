#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QByteArray>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QTime>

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
inline const QString SAGE_MALL_KEY_CLIENT_ID = QStringLiteral("client_id");
inline const QString SAGE_MALL_KEY_CLIENT_SECRET = QStringLiteral("client_secret");
inline const QString SAGE_MALL_KEY_VENDOR_ID = QStringLiteral("vendor_id");
inline const QString SAGE_MALL_KEY_ACCESS_KEY = QStringLiteral("access_key");
inline const QString SAGE_MALL_KEY_SECRET_KEY = QStringLiteral("secret_key");
inline const QString SAGE_MALL_KEY_MALL_ID = QStringLiteral("mall_id");
inline const QString SAGE_MALL_KEY_REFRESH_TOKEN = QStringLiteral("refresh_token");
inline const QString SAGE_MALL_KEY_REFRESH_TOKEN_EXPIRES_AT = QStringLiteral("refresh_token_expires_at");
inline const QString SAGE_MALL_KEY_REDIRECT_URI = QStringLiteral("redirect_uri");
inline const QString SAGE_MALL_KEY_CONNECTION_CHECKED_AT = QStringLiteral("connection_checked_at");
inline const QString SAGE_MALL_KEY_REJECTED_REFRESH_TOKEN_SHA256 = QStringLiteral("rejected_refresh_token_sha256");
inline const QString SAGE_MALL_ISO_UTC_DESIGNATOR = QStringLiteral("Z");
inline const QStringList SAGE_MALL_SECRET_CREDENTIAL_KEYS = {SAGE_MALL_KEY_CLIENT_SECRET, SAGE_MALL_KEY_SECRET_KEY};
inline const QMap<SageMall, QStringList> SAGE_MALL_REQUIRED_CREDENTIAL_KEYS = {
    {SageMall::Naver, {SAGE_MALL_KEY_CLIENT_ID, SAGE_MALL_KEY_CLIENT_SECRET}},
    {SageMall::Coupang, {SAGE_MALL_KEY_VENDOR_ID, SAGE_MALL_KEY_ACCESS_KEY, SAGE_MALL_KEY_SECRET_KEY}},
    {SageMall::Cafe24,
     {SAGE_MALL_KEY_MALL_ID, SAGE_MALL_KEY_CLIENT_ID, SAGE_MALL_KEY_CLIENT_SECRET, SAGE_MALL_KEY_REFRESH_TOKEN}}};
inline const QMap<SageMall, QStringList> SAGE_MALL_CONNECTION_FIELD_KEYS = {
    {SageMall::Naver, {SAGE_MALL_KEY_CLIENT_ID, SAGE_MALL_KEY_CLIENT_SECRET}},
    {SageMall::Coupang, {SAGE_MALL_KEY_VENDOR_ID, SAGE_MALL_KEY_ACCESS_KEY, SAGE_MALL_KEY_SECRET_KEY}},
    {SageMall::Cafe24,
     {SAGE_MALL_KEY_MALL_ID, SAGE_MALL_KEY_CLIENT_ID, SAGE_MALL_KEY_CLIENT_SECRET, SAGE_MALL_KEY_REDIRECT_URI}}};
inline const QString SAGE_SALES_BASIS_SECTION = QStringLiteral("sales_basis");
inline const QString SAGE_SALES_BASIS_KEY_REFUND_DEDUCTED = QStringLiteral("refund_deducted");
inline const QString SAGE_SALES_BASIS_KEY_SHIPPING_FEE_INCLUDED = QStringLiteral("shipping_fee_included");
inline const QString SAGE_CAFE24_ORDER_PLACES_SECTION = QStringLiteral("cafe24_order_places");
inline const QString SAGE_CAFE24_ORDER_PLACES_KEY_SMARTSTORE_INCLUDED = QStringLiteral("smartstore_included");
inline const QString SAGE_CAFE24_ORDER_PLACES_KEY_COUPANG_INCLUDED = QStringLiteral("coupang_included");
inline const QString SAGE_CAFE24_ORDER_PLACES_KEY_OTHER_MARKET_INCLUDED = QStringLiteral("other_market_included");
inline const QString SAGE_MALL_DEMO_STATE_NORMAL = QStringLiteral("normal");
inline const QString SAGE_MALL_DEMO_STATE_LOADING = QStringLiteral("loading");
inline const QString SAGE_MALL_DEMO_STATE_ERROR = QStringLiteral("error");

inline const QString SAGE_MALL_ERROR_DIRECTORY_NOT_FOUND = QStringLiteral("설정 폴더 경로를 찾을 수 없습니다. File=%1");
inline const QString SAGE_MALL_ERROR_SAVE = QStringLiteral("설정 파일 저장 실패.");
inline const QString SAGE_MALL_ERROR_EXAMPLE_READ = QStringLiteral("설정 예시를 읽을 수 없습니다. Resource=%1");
inline const QString SAGE_MALL_ERROR_CREATE = QStringLiteral("설정 파일 생성 실패. File=%1");
inline const QString SAGE_MALL_ERROR_UNLINKED = QStringLiteral("연동 정보가 없는 쇼핑몰입니다.");
inline const QString SAGE_MALL_ERROR_CANCELED = QStringLiteral("요청이 취소되었습니다.");
inline const QString SAGE_MALL_ERROR_FUTURE_DATE = QStringLiteral("기준일 뒤의 날짜는 요청할 수 없습니다.");
inline const QString SAGE_MALL_ERROR_RUN_DATES = QStringLiteral("받은 날짜가 요청한 날짜와 다릅니다.");
inline const QString SAGE_MALL_ERROR_DAY_HOUR_BIN_COUNT = QStringLiteral("받은 날의 시간 칸이 %1개가 아닙니다.");
inline const QString SAGE_MALL_ERROR_UNTIL_INVALID = QStringLiteral("받을 끝 시각이 없습니다.");
inline const QString SAGE_MALL_ERROR_FLAG_VALUE = QStringLiteral("설정 파일의 값을 읽을 수 없습니다 (%1만 받음).");
inline const QString SAGE_MALL_ERROR_MALL_DETAIL_FORMAT = QStringLiteral("Mall=%1");
inline const QString SAGE_MALL_ERROR_FILE_DETAIL_FORMAT = QStringLiteral("File=%1");
inline const QString SAGE_MALL_ERROR_DATE_DETAIL_FORMAT = QStringLiteral("Date=%1");
inline const QString SAGE_MALL_ERROR_VALUE_DETAIL_FORMAT = QStringLiteral("Value=%1");
inline const QString SAGE_MALL_ERROR_KEY_DETAIL_FORMAT = QStringLiteral("Key=%1");
inline const QString SAGE_MALL_ERROR_KEY_VALUE_DETAIL_FORMAT = QStringLiteral("Key=%1 Value=%2");
inline const QString SAGE_MALL_ERROR_KEY_INDEX_VALUE_DETAIL_FORMAT = QStringLiteral("Key=%1 Index=%2 Value=%3");
inline const QString SAGE_MALL_ERROR_KEY_VALUE_FIELD_DETAIL_FORMAT = QStringLiteral("Key=%1 Value=%2 %3=%4");
inline const QString SAGE_MALL_ERROR_SECTION_KEY_VALUE_DETAIL_FORMAT = QStringLiteral("Section=%1 Key=%2 Value=%3");
inline const QString SAGE_MALL_ERROR_BODY_DETAIL_FORMAT = QStringLiteral("Body=%1");
inline const QString SAGE_MALL_ERROR_ORDER_ID_DETAIL_FORMAT = QStringLiteral("OrderId=%1");
inline const QString SAGE_MALL_ERROR_RUN_DATES_DETAIL_FORMAT = QStringLiteral("Mall=%1, First=%2, Last=%3, Days=%4");
inline const QString SAGE_MALL_ERROR_DAY_HOUR_BIN_COUNT_DETAIL_FORMAT = QStringLiteral("Mall=%1, Date=%2, Count=%3");
inline const QString SAGE_MALL_DATA_CHECK_DIRECTORY_NAME = QStringLiteral("logs");
inline const QString SAGE_MALL_DATA_CHECK_FILE_NAME = QStringLiteral("data-check.log");
inline const QString SAGE_MALL_DATA_CHECK_ROTATED_FILE_NAME = QStringLiteral("data-check.log.1");
inline constexpr qint64 SAGE_MALL_DATA_CHECK_MAX_BYTES = 1048576;
inline const QString SAGE_MALL_DATA_CHECK_TIME_FORMAT = QStringLiteral("yyyy-MM-dd HH:mm:ss 'KST'");
inline const QString SAGE_MALL_DATA_CHECK_LINE_FORMAT = QStringLiteral("%1 | %2 | %3 | %4 | %5");
inline const QString SAGE_MALL_DATA_CHECK_LINE_BREAK = QStringLiteral("\n");
inline const QString SAGE_MALL_DATA_CHECK_NO_SUBJECT = QStringLiteral("-");
inline const QString SAGE_MALL_DATA_CHECK_VALUE_FORMAT = QStringLiteral("%1=%2");
inline const QString SAGE_MALL_DATA_CHECK_VALUE_SEPARATOR = QStringLiteral(" ");
inline const QString SAGE_MALL_ERROR_DATA_CHECK_DIRECTORY_NOT_FOUND =
    QStringLiteral("데이터 확인 기록 폴더 경로를 찾을 수 없습니다.");
inline const QString SAGE_MALL_ERROR_DATA_CHECK_CREATE_DIRECTORY = QStringLiteral("폴더를 만들 수 없습니다.");
inline const QString SAGE_MALL_LOG_DATA_CHECK_WRITE_FAILED =
    QStringLiteral("데이터 확인 기록을 쓰지 못했습니다. File=%1 Error=%2");
inline const QString SAGE_MALL_DATA_CHECK_RANGE_SUBJECT_FORMAT = QStringLiteral("Range=%1 ~ %2");
inline const QString SAGE_MALL_CHECK_NEGATIVE_AMOUNT = QStringLiteral("금액이 0보다 작음 — 받은 값 그대로");
inline const QString SAGE_MALL_CHECK_QUANTITY =
    QStringLiteral("수량이 정수가 아니거나 최솟값보다 작음 — 받은 값 그대로");
inline const QString SAGE_MALL_CHECK_CURRENCY = QStringLiteral("통화가 원화(%1)가 아님 — 받은 금액 그대로");
inline constexpr double SAGE_MALL_FULL_REFUND_RATIO = 1.0;
inline constexpr double SAGE_MALL_NO_REFUND_RATIO = 0.0;
inline constexpr double SAGE_MALL_NO_QUANTITY = 0.0;
inline const QStringList SAGE_MALL_FLAG_TRUE_TEXTS = {QStringLiteral("true"), QStringLiteral("1")};
inline const QStringList SAGE_MALL_FLAG_FALSE_TEXTS = {QStringLiteral("false"), QStringLiteral("0")};
inline const QString SAGE_MALL_FLAG_TEXT_SEPARATOR = QStringLiteral(" · ");
inline const QString SAGE_UI_DEMO_MALL_ERROR_CAUSE = QStringLiteral("인증 만료 (HTTP 401)");

inline constexpr int SAGE_SALES_REFUND_CHANGEABLE_RECENT_DAYS = 7;
inline constexpr int SAGE_MALL_SALES_END_MARGIN_SECONDS = 5;
inline constexpr int SAGE_SALES_HOURS_PER_DAY = SAGE_SALES_LAST_HOUR + SAGE_SALES_ONE_HOUR;

inline constexpr int SAGE_DEMO_RESPONSE_DELAY_MS = 600;
inline constexpr int SAGE_DEMO_RESPONSE_STEP_MS = 350;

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
inline const QString SAGE_COUPANG_SIGNED_DATE_FORMAT = QStringLiteral("yyMMdd'T'HHmmss'Z'");
inline const QString SAGE_COUPANG_METHOD_GET = QStringLiteral("GET");
inline const QString SAGE_COUPANG_AUTHORIZATION_FORMAT =
    QStringLiteral("CEA algorithm=HmacSHA256, access-key=%1, signed-date=%2, signature=%3");
inline constexpr char SAGE_COUPANG_CONTENT_TYPE[] = "application/json;charset=UTF-8";
inline constexpr int SAGE_MALL_CONNECTION_TIMEOUT_MS = 15000;
inline constexpr int SAGE_MALL_CANCEL_POLL_MS = 50;
inline constexpr int SAGE_NAVER_REQUEST_INTERVAL_MS = 500;
inline constexpr int SAGE_COUPANG_REQUEST_INTERVAL_MS = 250;
inline constexpr int SAGE_CAFE24_REQUEST_INTERVAL_MS = 500;
inline constexpr int SAGE_COUPANG_RG_REQUEST_INTERVAL_MS = 1300;
inline const QMap<SageMall, int> SAGE_COUPANG_RG_REQUEST_INTERVALS_MS = {
    {SageMall::Coupang, SAGE_COUPANG_RG_REQUEST_INTERVAL_MS}};
inline const QMap<SageMall, int> SAGE_MALL_REQUEST_INTERVALS_MS = {
    {SageMall::Naver, SAGE_NAVER_REQUEST_INTERVAL_MS},
    {SageMall::Coupang, SAGE_COUPANG_REQUEST_INTERVAL_MS},
    {SageMall::Cafe24, SAGE_CAFE24_REQUEST_INTERVAL_MS}};
inline constexpr int SAGE_MALL_REQUEST_INTERVAL_NONE_MS = 0;
inline constexpr int SAGE_MALL_ERROR_HOLD_RULE_NONE = 0;

struct SageMallErrorHoldRule
{
    int m_allowedErrorCount = SAGE_MALL_ERROR_HOLD_RULE_NONE;
    int m_windowMs = SAGE_MALL_ERROR_HOLD_RULE_NONE;
    int m_holdMs = SAGE_MALL_ERROR_HOLD_RULE_NONE;
};

inline constexpr int SAGE_COUPANG_ERROR_HOLD_ALLOWED_ERROR_COUNT = 20;
inline constexpr int SAGE_COUPANG_ERROR_HOLD_WINDOW_MS = 5000;
inline constexpr int SAGE_COUPANG_ERROR_HOLD_MS = 600000;
inline const QMap<SageMall, SageMallErrorHoldRule> SAGE_MALL_ERROR_HOLD_RULES = {
    {SageMall::Coupang,
     {SAGE_COUPANG_ERROR_HOLD_ALLOWED_ERROR_COUNT, SAGE_COUPANG_ERROR_HOLD_WINDOW_MS, SAGE_COUPANG_ERROR_HOLD_MS}}};
inline constexpr int SAGE_MALL_CONNECTION_BODY_PREVIEW = SAGE_SERVER_RESPONSE_PREVIEW_LENGTH;
inline constexpr int SAGE_HTTP_STATUS_NONE = 0;
inline constexpr int SAGE_HTTP_OK = 200;
inline constexpr int SAGE_HTTP_UNAUTHORIZED = 401;
inline constexpr int SAGE_HTTP_FORBIDDEN = 403;
inline constexpr int SAGE_HTTP_BAD_REQUEST = 400;
inline constexpr int SAGE_HTTP_TOO_MANY_REQUESTS = 429;
inline constexpr int SAGE_HTTP_SERVER_ERROR_FIRST = 500;
inline constexpr int SAGE_HTTP_SERVER_ERROR_END = 600;
inline constexpr char SAGE_MALL_FORM_CONTENT_TYPE[] = "application/x-www-form-urlencoded";
inline const QString SAGE_MALL_ACCESS_TOKEN_KEY = QStringLiteral("access_token");
inline const QString SAGE_MALL_BEARER_FORMAT = QStringLiteral("Bearer %1");
inline const QString SAGE_MALL_FIELD_PATH_FORMAT = QStringLiteral("%1.%2");
inline const QString SAGE_MALL_JSON_VALUE_FORMAT = QStringLiteral("%1 (%2)");
inline const QString SAGE_MALL_JSON_TYPE_NULL = QStringLiteral("null");
inline const QString SAGE_MALL_JSON_TYPE_BOOLEAN = QStringLiteral("boolean");
inline const QString SAGE_MALL_JSON_TYPE_NUMBER = QStringLiteral("number");
inline const QString SAGE_MALL_JSON_TYPE_STRING = QStringLiteral("string");
inline const QString SAGE_MALL_JSON_TYPE_ARRAY = QStringLiteral("array");
inline const QString SAGE_MALL_JSON_TYPE_OBJECT = QStringLiteral("object");
inline const QString SAGE_MALL_JSON_TYPE_MISSING = QStringLiteral("missing");
inline const QString SAGE_MALL_CURRENCY_KRW = QStringLiteral("KRW");
inline const QString SAGE_HTTP_IP_WORD_PATTERN = QStringLiteral("(?<![A-Za-z])IP(?![A-Za-z])");
inline constexpr char SAGE_HTTP_HEADER_AUTHORIZATION[] = "Authorization";
inline constexpr char SAGE_HTTP_HEADER_CONTENT_TYPE[] = "Content-Type";
inline constexpr char SAGE_HTTP_HEADER_RETRY_AFTER[] = "Retry-After";
inline constexpr char SAGE_CAFE24_HEADER_CALL_REMAIN[] = "X-Cafe24-Call-Remain";
inline constexpr char SAGE_CAFE24_HEADER_TIME_REMAIN[] = "X-Cafe24-Time-Remain";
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
inline const QString SAGE_OAUTH_GRANT_REFRESH_TOKEN = QStringLiteral("refresh_token");
inline const QString SAGE_OAUTH_KEY_REFRESH_TOKEN = QStringLiteral("refresh_token");
inline const QString SAGE_OAUTH_KEY_ERROR = QStringLiteral("error");
inline const QString SAGE_OAUTH_ERROR_INVALID_GRANT = QStringLiteral("invalid_grant");
inline const QString SAGE_OAUTH_RESPONSE_TYPE_CODE = QStringLiteral("code");
inline constexpr char SAGE_COUPANG_HEADER_REQUESTED_BY[] = "X-Requested-By";
inline constexpr char SAGE_COUPANG_HEADER_MARKET[] = "X-MARKET";
inline constexpr char SAGE_COUPANG_MARKET_KOREA[] = "KR";
inline const QList<QByteArray> SAGE_MALL_RATE_LIMIT_HEADERS = {QByteArrayLiteral("GNCP-GW-RateLimit-Remaining"),
                                                               QByteArrayLiteral("X-CAG-Warnings"),
                                                               QByteArrayLiteral("X-Api-Call-Limit"),
                                                               QByteArrayLiteral("X-Cafe24-Call-Usage"),
                                                               QByteArrayLiteral("X-Cafe24-Time-Usage"),
                                                               QByteArray(SAGE_CAFE24_HEADER_CALL_REMAIN),
                                                               QByteArray(SAGE_CAFE24_HEADER_TIME_REMAIN),
                                                               QByteArrayLiteral("X-RateLimit-Remaining"),
                                                               QByteArrayLiteral("X-RateLimit-Requested-Tokens"),
                                                               QByteArrayLiteral("X-RateLimit-Burst-Capacity"),
                                                               QByteArrayLiteral("X-RateLimit-Replenish-Rate"),
                                                               QByteArray(SAGE_HTTP_HEADER_RETRY_AFTER)};
inline const QList<QByteArray> SAGE_MALL_RETRY_WAIT_HEADERS = {QByteArray(SAGE_HTTP_HEADER_RETRY_AFTER),
                                                               QByteArray(SAGE_CAFE24_HEADER_CALL_REMAIN),
                                                               QByteArray(SAGE_CAFE24_HEADER_TIME_REMAIN)};
inline constexpr int SAGE_MALL_RETRY_WAIT_MIN_SECONDS = 0;
inline constexpr int SAGE_MALL_RETRY_WAIT_MAX_MS = SAGE_MALL_CONNECTION_TIMEOUT_MS;
inline constexpr qint64 SAGE_MALL_RATE_LIMIT_HOLD_NONE_MS = 0;

inline const QString SAGE_NAVER_API_HOST = QStringLiteral("https://api.commerce.naver.com/external");
inline const QString SAGE_NAVER_TOKEN_PATH = QStringLiteral("/v1/oauth2/token");
inline const QString SAGE_NAVER_ORDERS_PATH = QStringLiteral("/v1/pay-order/seller/product-orders");
inline const QString SAGE_NAVER_SIGN_PASSWORD_FORMAT = QStringLiteral("%1_%2");
inline const QString SAGE_NAVER_FORM_TIMESTAMP = QStringLiteral("timestamp");
inline const QString SAGE_NAVER_FORM_CLIENT_SECRET_SIGN = QStringLiteral("client_secret_sign");
inline const QString SAGE_NAVER_FORM_TYPE = QStringLiteral("type");
inline const QString SAGE_MALL_SECRET_MASK = QStringLiteral("****");
inline const QString SAGE_MALL_SECRET_SIGNATURE_KEY = QStringLiteral("signature");
inline const QStringList SAGE_MALL_SECRET_KEYS = {
    SAGE_MALL_ACCESS_TOKEN_KEY,  SAGE_MALL_KEY_REFRESH_TOKEN,    SAGE_NAVER_FORM_CLIENT_SECRET_SIGN,
    SAGE_MALL_KEY_CLIENT_SECRET, SAGE_MALL_SECRET_SIGNATURE_KEY, QString::fromLatin1(SAGE_HTTP_HEADER_AUTHORIZATION)};
inline const QString SAGE_MALL_SECRET_KEY_PATTERN_SEPARATOR = QStringLiteral("|");
inline const QString SAGE_MALL_SECRET_JSON_PATTERN_FORMAT =
    QStringLiteral(R"re(("(?:%1)"\s*:\s*")(?:[^"\x5C]|\x5C.)*\x5C?("|$))re");
inline const QString SAGE_MALL_SECRET_FIELD_PATTERN_FORMAT = QStringLiteral(R"re(\b((?:%1)=)[^&\s"',;]+)re");
inline const QString SAGE_MALL_SECRET_HEADER_PATTERN_FORMAT = QStringLiteral(R"re(\b(%1\s*:\s*)[^\r\n"]+)re");
inline const QString SAGE_MALL_SECRET_JSON_REPLACEMENT_FORMAT = QStringLiteral(R"(\1%1\2)");
inline const QString SAGE_MALL_SECRET_PREFIX_REPLACEMENT_FORMAT = QStringLiteral(R"(\1%1)");
inline const QString SAGE_NAVER_TOKEN_TYPE_SELF = QStringLiteral("SELF");

inline const QString SAGE_HTTPS_SCHEME = QStringLiteral("https");
inline const QString SAGE_CAFE24_MALL_ID_PATTERN = QStringLiteral("^[A-Za-z0-9](?:[A-Za-z0-9-]*[A-Za-z0-9])?$");
inline const QString SAGE_CAFE24_API_HOST_FORMAT = QStringLiteral("%1.cafe24api.com");
inline const QString SAGE_CAFE24_AUTHORIZE_PATH = QStringLiteral("/api/v2/oauth/authorize");
inline const QString SAGE_CAFE24_TOKEN_PATH = QStringLiteral("/api/v2/oauth/token");
inline const QString SAGE_CAFE24_ORDERS_COUNT_PATH = QStringLiteral("/api/v2/admin/orders/count");
inline const QString SAGE_CAFE24_QUERY_START_DATE = QStringLiteral("start_date");
inline const QString SAGE_CAFE24_QUERY_END_DATE = QStringLiteral("end_date");
inline const QString SAGE_CAFE24_SCOPE_READ_ORDER = QStringLiteral("mall.read_order");
inline const QString SAGE_CAFE24_SCOPE_READ_ANALYTICS = QStringLiteral("mall.read_analytics");
inline const QStringList SAGE_CAFE24_SCOPES = {SAGE_CAFE24_SCOPE_READ_ORDER, SAGE_CAFE24_SCOPE_READ_ANALYTICS};
inline const QString SAGE_CAFE24_SCOPE_SEPARATOR = QStringLiteral(" ");
inline const QString SAGE_CAFE24_STATE = QStringLiteral("sageremy");

inline constexpr int SAGE_HTTP_SUCCESS_FIRST = 200;
inline constexpr int SAGE_HTTP_SUCCESS_END = 300;
inline constexpr char SAGE_HTTP_JSON_CONTENT_TYPE[] = "application/json";
inline const QList<int> SAGE_MALL_PROBE_DAYS_AGO = {1, 365, 1095, 3650};
inline constexpr int SAGE_MALL_PROBE_COUNT_NONE = 0;
inline const QString SAGE_MALL_PROBE_FILE_NAME_FORMAT = QStringLiteral("mall-probe-%1-%2.txt");
inline const QString SAGE_MALL_PROBE_FILE_TIME_FORMAT = QStringLiteral("yyyyMMdd-HHmmss");
inline const QString SAGE_MALL_PROBE_LINE_FORMAT = QStringLiteral("%1: %2");
inline const QString SAGE_MALL_PROBE_LINE_BREAK = QStringLiteral("\n");
inline const QString SAGE_MALL_PROBE_LABEL_MALL = QStringLiteral("몰");
inline const QString SAGE_MALL_PROBE_LABEL_MEASURED_AT = QStringLiteral("측정 시각");
inline const QString SAGE_MALL_PROBE_LABEL_APP_VERSION = QStringLiteral("앱 버전");
inline const QString SAGE_MALL_PROBE_TOKEN_LABEL_FORMAT = QStringLiteral("토큰 %1");
inline const QString SAGE_MALL_PROBE_DAY_LABEL_FORMAT = QStringLiteral("%1 · %2일 전 (%3)");
inline const QString SAGE_MALL_PROBE_HEADER_LABEL_FORMAT = QStringLiteral("%1 · 헤더 %2");
inline const QString SAGE_MALL_PROBE_SUCCESS_FORMAT = QStringLiteral("HTTP %1 · %2");
inline const QString SAGE_MALL_PROBE_FAILURE_FORMAT = QStringLiteral("HTTP %1 · 오류 응답 %2");
inline const QString SAGE_MALL_PROBE_NETWORK_FORMAT = QStringLiteral("네트워크 오류 · %1");
inline const QString SAGE_MALL_PROBE_COUNT_FORMAT = QStringLiteral("건수 %1");
inline const QString SAGE_MALL_PROBE_LIST_SEPARATOR = QStringLiteral(", ");
inline const QString SAGE_MALL_PROBE_FIELD_PATH_SEPARATOR = QStringLiteral(".");
inline const QString SAGE_MALL_PROBE_ARRAY_SUFFIX = QStringLiteral("[]");
inline const QString SAGE_MALL_PROBE_NONE = QStringLiteral("없음");
inline const QString SAGE_MALL_PROBE_PRESENT = QStringLiteral("있음");
inline const QString SAGE_MALL_PROBE_TRUE = QStringLiteral("true");
inline const QString SAGE_MALL_PROBE_FALSE = QStringLiteral("false");
inline const QString SAGE_MALL_ERROR_PROBE_DIRECTORY_NOT_FOUND =
    QStringLiteral("측정 결과를 저장할 바탕화면 경로를 찾을 수 없습니다.");

inline constexpr int SAGE_NAVER_SINGLE_ROW_PAGE_SIZE = 1;
inline const QList<int> SAGE_NAVER_PROBE_LARGE_PAGE_SIZES = {300, 1000};
inline const QString SAGE_NAVER_QUERY_FROM = QStringLiteral("from");
inline const QString SAGE_NAVER_QUERY_TO = QStringLiteral("to");
inline const QString SAGE_NAVER_QUERY_RANGE_TYPE = QStringLiteral("rangeType");
inline const QString SAGE_NAVER_QUERY_PAGE_SIZE = QStringLiteral("pageSize");
inline const QString SAGE_NAVER_RANGE_TYPE_PAYED = QStringLiteral("PAYED_DATETIME");
inline const QString SAGE_NAVER_KEY_EXPIRES_IN = QStringLiteral("expires_in");
inline constexpr int SAGE_NAVER_ACCESS_TOKEN_EXPIRY_MARGIN_SECONDS = 60;
inline const QString SAGE_NAVER_KEY_DATA = QStringLiteral("data");
inline const QString SAGE_NAVER_KEY_CONTENTS = QStringLiteral("contents");
inline const QString SAGE_NAVER_KEY_PAGINATION = QStringLiteral("pagination");
inline const QString SAGE_NAVER_KEY_HAS_NEXT = QStringLiteral("hasNext");
inline const QString SAGE_NAVER_PROBE_LABEL_ORDERS = QStringLiteral("결제일 조회 %1=%2");
inline const QString SAGE_NAVER_PROBE_PAGE_FORMAT = QStringLiteral("건수 %1 · %2 %3");
inline const QString SAGE_NAVER_PROBE_LABEL_FIELDS = QStringLiteral("상품주문 필드 이름");
inline constexpr int SAGE_NAVER_ORDERS_PAGE_SIZE = 300;
inline constexpr int SAGE_NAVER_ORDERS_FIRST_PAGE = 1;
inline const QString SAGE_NAVER_QUERY_PAGE = QStringLiteral("page");
inline const QString SAGE_NAVER_KEY_CONTENT = QStringLiteral("content");
inline const QString SAGE_NAVER_KEY_ORDER = QStringLiteral("order");
inline const QString SAGE_NAVER_KEY_PAYMENT_DATE = QStringLiteral("paymentDate");
inline const QString SAGE_NAVER_KEY_PRODUCT_ORDER = QStringLiteral("productOrder");
inline const QString SAGE_NAVER_KEY_INITIAL_PAYMENT_AMOUNT = QStringLiteral("initialPaymentAmount");
inline const QString SAGE_NAVER_KEY_REMAIN_PAYMENT_AMOUNT = QStringLiteral("remainPaymentAmount");
inline const QString SAGE_NAVER_KEY_DELIVERY_FEE_AMOUNT = QStringLiteral("deliveryFeeAmount");
inline const QString SAGE_NAVER_KEY_SECTION_DELIVERY_FEE = QStringLiteral("sectionDeliveryFee");
inline const QString SAGE_NAVER_KEY_DELIVERY_DISCOUNT_AMOUNT = QStringLiteral("deliveryDiscountAmount");
inline const QString SAGE_NAVER_KEY_PACKAGE_NUMBER = QStringLiteral("packageNumber");
inline const QString SAGE_NAVER_KEY_SHIPPING_FEE_TYPE = QStringLiteral("shippingFeeType");
inline const QString SAGE_NAVER_SHIPPING_FEE_TYPE_COLLECT = QStringLiteral("착불");
inline const QString SAGE_NAVER_ERROR_ORDERS_RESPONSE = QStringLiteral("네이버 주문 응답을 읽을 수 없습니다.");
inline const QString SAGE_NAVER_ERROR_PAYMENT_DATE = QStringLiteral("네이버 상품주문의 결제 시각을 읽을 수 없습니다.");
inline const QString SAGE_NAVER_ERROR_AMOUNT = QStringLiteral("네이버 상품주문의 금액을 읽을 수 없습니다.");
inline const QString SAGE_NAVER_KEY_PRODUCT_ORDER_ID = QStringLiteral("productOrderId");
inline const QString SAGE_NAVER_DATA_CHECK_SUBJECT_FORMAT = QStringLiteral("ProductOrderId=%1");
inline const QString SAGE_NAVER_CHECK_PAYMENT_DATE_OUTSIDE_WINDOW =
    QStringLiteral("결제 시각이 조회 구간 밖 — 넣을 칸이 없어 이 상품주문을 건너뜀");
inline constexpr double SAGE_MALL_ONE_PRODUCT_ORDER = 1.0;

inline constexpr int SAGE_COUPANG_SINGLE_ROW_PAGE_SIZE = 1;
inline constexpr int SAGE_COUPANG_PROBE_LARGE_PAGE_SIZE = 100;
inline const QString SAGE_COUPANG_QUERY_CREATED_AT_FROM = QStringLiteral("createdAtFrom");
inline const QString SAGE_COUPANG_QUERY_CREATED_AT_TO = QStringLiteral("createdAtTo");
inline const QString SAGE_COUPANG_CREATED_AT_DATE_FORMAT = QStringLiteral("yyyy-MM-ddttt");
inline const QString SAGE_COUPANG_QUERY_STATUS = QStringLiteral("status");
inline const QString SAGE_COUPANG_QUERY_MAX_PER_PAGE = QStringLiteral("maxPerPage");
inline const QString SAGE_COUPANG_STATUS_ACCEPT = QStringLiteral("ACCEPT");
inline const QString SAGE_COUPANG_STATUS_FINAL_DELIVERY = QStringLiteral("FINAL_DELIVERY");
inline const QString SAGE_COUPANG_RG_ORDERS_PATH =
    QStringLiteral("/v2/providers/rg_open_api/apis/api/v1/vendors/%1/rg/orders");
inline const QString SAGE_COUPANG_RG_QUERY_PAID_DATE_FROM = QStringLiteral("paidDateFrom");
inline const QString SAGE_COUPANG_RG_QUERY_PAID_DATE_TO = QStringLiteral("paidDateTo");
inline const QString SAGE_COUPANG_RG_DATE_FORMAT = QStringLiteral("yyyyMMdd");
inline constexpr int SAGE_COUPANG_RG_PAID_DATE_MAX_DAYS = 30;
inline constexpr int SAGE_COUPANG_RG_PAID_DATE_TO_EXTRA_DAYS = 1;
inline const QString SAGE_COUPANG_KEY_ORDER_ID = QStringLiteral("orderId");
inline const QString SAGE_COUPANG_KEY_VENDOR_ITEM_ID = QStringLiteral("vendorItemId");
inline const QString SAGE_COUPANG_KEY_SALES_QUANTITY = QStringLiteral("salesQuantity");
inline const QString SAGE_COUPANG_KEY_UNIT_SALES_PRICE = QStringLiteral("unitSalesPrice");
inline const QString SAGE_COUPANG_RG_ORDER_ITEM_KEY_FORMAT = QStringLiteral("%1/%2");
inline constexpr double SAGE_COUPANG_RG_MIN_SALES_QUANTITY = 1.0;
inline constexpr double SAGE_COUPANG_RG_MIN_UNIT_SALES_PRICE = 0.0;
inline constexpr qint64 SAGE_COUPANG_RG_MIN_PAID_AT_MS = 0;
inline constexpr qint64 SAGE_COUPANG_RG_PAID_AT_UNREADABLE_MS = -1;
inline const QString SAGE_COUPANG_KEY_CURRENCY = QStringLiteral("currency");
inline const QString SAGE_COUPANG_RG_REQUEST_LABEL_FORMAT = QStringLiteral("로켓그로스 %1=%2 %3=%4 · %5쪽");
inline const QString SAGE_COUPANG_ERROR_RG_NOT_OBJECT =
    QStringLiteral("쿠팡 로켓그로스 주문 응답의 항목이 객체가 아닙니다.");
inline const QString SAGE_COUPANG_ERROR_RG_ORDERS_RESPONSE =
    QStringLiteral("쿠팡 로켓그로스 주문 응답을 읽을 수 없습니다.");
inline const QString SAGE_COUPANG_ERROR_RG_PAID_AT =
    QStringLiteral("쿠팡 로켓그로스 주문의 결제 시각을 읽을 수 없습니다.");
inline const QString SAGE_COUPANG_CHECK_RG_PAID_AT =
    QStringLiteral("결제 시각이 날짜로 바꿀 수 있는 범위 밖 — 넣을 날이 없어 이 주문을 건너뜀");
inline const QString SAGE_COUPANG_ERROR_RG_ORDER_VALUE = QStringLiteral("쿠팡 로켓그로스 주문 값을 읽을 수 없습니다.");
inline const QString SAGE_COUPANG_ERROR_RG_ORDER_ITEMS =
    QStringLiteral("쿠팡 로켓그로스 주문의 주문 상품 목록을 읽을 수 없습니다.");
inline const QString SAGE_COUPANG_ERROR_RG_QUANTITY = QStringLiteral("쿠팡 로켓그로스 주문의 수량을 읽을 수 없습니다.");
inline const QString SAGE_COUPANG_ERROR_RG_AMOUNT = QStringLiteral("쿠팡 로켓그로스 주문의 금액을 읽을 수 없습니다.");
inline const QString SAGE_COUPANG_KEY_DATA = QStringLiteral("data");
inline const QString SAGE_COUPANG_KEY_NEXT_TOKEN = QStringLiteral("nextToken");
inline const QString SAGE_COUPANG_KEY_CODE = QStringLiteral("code");
inline constexpr int SAGE_COUPANG_SUCCESS_CODE = 200;
inline constexpr int SAGE_COUPANG_FIRST_PAGE = 1;
inline const QString SAGE_COUPANG_ERROR_RESPONSE_CODE = QStringLiteral("쿠팡 응답의 결과 코드가 성공이 아닙니다.");
inline const QString SAGE_COUPANG_ERROR_NEXT_TOKEN = QStringLiteral("쿠팡 응답의 다음 쪽 값을 읽을 수 없습니다.");
inline const QString SAGE_COUPANG_ERROR_NEXT_TOKEN_REPEATED =
    QStringLiteral("쿠팡 응답의 다음 쪽 값을 이번 조회에서 이미 보냈습니다.");
inline const QString SAGE_COUPANG_CHECK_NEXT_TOKEN_REPEATED =
    QStringLiteral("다음 쪽 값을 이번 조회에서 이미 보냄 — 이 조회의 쪽 넘김을 끝내고 받은 것은 그대로");
inline const QString SAGE_COUPANG_KEY_ORDERED_AT = QStringLiteral("orderedAt");
inline const QString SAGE_COUPANG_KEY_PAID_AT = QStringLiteral("paidAt");
inline const QString SAGE_COUPANG_PROBE_LABEL_ORDERS = QStringLiteral("발주서 %1=%2 %3=%4");
inline const QString SAGE_COUPANG_PROBE_PAGE_FORMAT = QStringLiteral("건수 %1 · %2 %3 · %4 창 안 %5 · %6 창 안 %7");
inline const QString SAGE_COUPANG_PROBE_LABEL_FIELDS = QStringLiteral("발주서 필드 이름");
inline const QString SAGE_COUPANG_PROBE_LABEL_RG =
    QStringLiteral("로켓그로스 주문 (%1 · %2 yyyymmdd는 공식 문서 기준, X-MARKET 헤더는 비공식 사례 기준)");
inline const QString SAGE_COUPANG_PROBE_RG_REQUEST_LABEL_FORMAT = QStringLiteral("%1 · %2=%3 %4=%5 (%6)");
inline const QString SAGE_COUPANG_PROBE_RG_SHAPE_SAME_DAY = QStringLiteral("어제 하루를 시작 · 끝 같은 날로");
inline const QString SAGE_COUPANG_PROBE_RG_SHAPE_YESTERDAY = QStringLiteral("매출 소스가 어제를 받을 때의 모양");
inline const QString SAGE_COUPANG_PROBE_RG_SHAPE_TODAY =
    QStringLiteral("매출 소스가 「오늘」을 받을 때의 모양 · 끝이 내일");
inline const QString SAGE_COUPANG_PROBE_RG_SUMMARY_FORMAT =
    QStringLiteral("건수 %1 · %2(KST) 날짜별 %3 · 한 응답 안에서 같은 %4+%5 키가 다시 나온 수 %6");
inline const QString SAGE_COUPANG_PROBE_RG_PAID_DATE_COUNT_FORMAT = QStringLiteral("%1 %2건");
inline const QString SAGE_COUPANG_PROBE_RG_ZERO_LINES_FORMAT = QStringLiteral("%1 · %2 0인 줄 %3 · %4 0인 줄 %5");
inline constexpr double SAGE_COUPANG_PROBE_ZERO_VALUE = 0.0;
inline const QString SAGE_COUPANG_PROBE_RG_PAID_AT_UNREADABLE = QStringLiteral("읽을 수 없음");
inline const QString SAGE_COUPANG_PROBE_RG_NO_DATA_FORMAT = QStringLiteral("%1 배열 없음 · 최상위 필드 %2");
inline const QString SAGE_COUPANG_PROBE_PAGE_LABEL_FORMAT = QStringLiteral("%1 · %2쪽");
inline const QString SAGE_COUPANG_PROBE_LABEL_RG_FIELDS = QStringLiteral("로켓그로스 주문 필드 이름");
inline const QString SAGE_COUPANG_PROBE_LABEL_ORDER_IDS = QStringLiteral("발주서 주문번호 모으기 %1=%2 (%3 ~ %4)");
inline const QString SAGE_COUPANG_PROBE_LABEL_RG_OVERLAP =
    QStringLiteral("로켓그로스 · 발주서 주문번호 겹침 (로켓그로스는 %1=%2 %3=%4 응답 모든 쪽의 주문 · "
                   "발주서는 매출 소스와 같은 %5 ~ %6 조회)");
inline const QString SAGE_COUPANG_PROBE_OVERLAP_FORMAT = QStringLiteral("로켓그로스 %1건 · 발주서 %2건 · 겹침 %3건");
inline const QString SAGE_COUPANG_PROBE_NOT_COMPARABLE = QStringLiteral("비교 불가");
inline constexpr int SAGE_COUPANG_PROBE_FIRST_PAGE = 1;
inline const QString SAGE_COUPANG_RETURN_REQUESTS_PATH =
    QStringLiteral("/v2/providers/openapi/apis/api/v6/vendors/%1/returnRequests");
inline const QString SAGE_COUPANG_QUERY_SEARCH_TYPE = QStringLiteral("searchType");
inline const QString SAGE_COUPANG_SEARCH_TYPE_TIME_FRAME = QStringLiteral("timeFrame");
inline const QString SAGE_COUPANG_TIME_FRAME_FORMAT = QStringLiteral("yyyy-MM-dd'T'HH:mm");
inline const QString SAGE_COUPANG_QUERY_CANCEL_TYPE = QStringLiteral("cancelType");
inline const QString SAGE_COUPANG_CANCEL_TYPE_CANCEL = QStringLiteral("CANCEL");
inline const QStringList SAGE_COUPANG_RETURN_STATUSES = {QStringLiteral("RU"), QStringLiteral("UC"),
                                                         QStringLiteral("CC"), QStringLiteral("PR")};
inline constexpr int SAGE_COUPANG_PROBE_RETURN_DAYS = 7;
inline const QString SAGE_COUPANG_PROBE_QUERY_FIELD_FORMAT = QStringLiteral("%1=%2");
inline const QString SAGE_COUPANG_PROBE_LABEL_RETURNS =
    QStringLiteral("반품 · 취소 목록 %1 (%2 ~ %3, %4=%5 · 다음 쪽 없음(timeFrame)이라 건수가 잘렸는지 모름)");
inline const QString SAGE_COUPANG_PROBE_LABEL_RETURN_FIELDS =
    QStringLiteral("반품 · 취소 목록 %1 (%2 ~ %3) · 첫 건 필드 이름");
inline const QString SAGE_COUPANG_PROBE_RETURN_SUMMARY_FORMAT =
    QStringLiteral("건수 %1 · 로켓그로스 %2=%3 %4=%5 응답 주문번호 겹침 %6 · 발주서 %7 ~ %8 조회 주문번호 겹침 %9");
inline constexpr int SAGE_COUPANG_ORDERS_PAGE_SIZE = 50;
inline constexpr int SAGE_COUPANG_CREATED_AT_LEAD_DAYS = 1;
inline constexpr int SAGE_COUPANG_CREATED_AT_MAX_SPAN_DAYS = 30;
inline const QString SAGE_COUPANG_QUERY_NEXT_TOKEN = QStringLiteral("nextToken");
inline const QString SAGE_COUPANG_STATUS_INSTRUCT = QStringLiteral("INSTRUCT");
inline const QString SAGE_COUPANG_STATUS_DEPARTURE = QStringLiteral("DEPARTURE");
inline const QString SAGE_COUPANG_STATUS_DELIVERING = QStringLiteral("DELIVERING");
inline const QString SAGE_COUPANG_STATUS_NONE_TRACKING = QStringLiteral("NONE_TRACKING");
inline const QStringList SAGE_COUPANG_ORDER_STATUSES = {
    SAGE_COUPANG_STATUS_ACCEPT,     SAGE_COUPANG_STATUS_INSTRUCT,       SAGE_COUPANG_STATUS_DEPARTURE,
    SAGE_COUPANG_STATUS_DELIVERING, SAGE_COUPANG_STATUS_FINAL_DELIVERY, SAGE_COUPANG_STATUS_NONE_TRACKING};
inline const QString SAGE_COUPANG_KEY_SHIPMENT_BOX_ID = QStringLiteral("shipmentBoxId");
inline const QString SAGE_COUPANG_KEY_SHIPPING_PRICE = QStringLiteral("shippingPrice");
inline const QString SAGE_COUPANG_KEY_REMOTE_PRICE = QStringLiteral("remotePrice");
inline const QString SAGE_COUPANG_KEY_ORDER_ITEMS = QStringLiteral("orderItems");
inline const QString SAGE_COUPANG_KEY_ORDER_PRICE = QStringLiteral("orderPrice");
inline const QString SAGE_COUPANG_KEY_DISCOUNT_PRICE = QStringLiteral("discountPrice");
inline const QString SAGE_COUPANG_KEY_SHIPPING_COUNT = QStringLiteral("shippingCount");
inline const QString SAGE_COUPANG_KEY_CANCEL_COUNT = QStringLiteral("cancelCount");
inline const QString SAGE_COUPANG_KEY_HOLD_COUNT_FOR_CANCEL = QStringLiteral("holdCountForCancel");
inline const QString SAGE_COUPANG_KEY_UNITS = QStringLiteral("units");
inline const QString SAGE_COUPANG_KEY_NANOS = QStringLiteral("nanos");
inline const QString SAGE_COUPANG_KEY_CURRENCY_CODE = QStringLiteral("currencyCode");
inline constexpr double SAGE_COUPANG_NANOS_PER_UNIT = 1000000000.0;
inline constexpr double SAGE_COUPANG_MIN_MONEY_UNITS = 0.0;
inline constexpr double SAGE_COUPANG_MIN_NANOS = 0.0;
inline constexpr double SAGE_COUPANG_MAX_NANOS = 999999999.0;
inline constexpr double SAGE_COUPANG_MIN_PAYMENT_AMOUNT = 0.0;
inline constexpr double SAGE_COUPANG_MIN_SHIPPING_COUNT = 1.0;
inline constexpr double SAGE_COUPANG_MIN_CANCEL_COUNT = 0.0;
inline const QString SAGE_COUPANG_ORDERS_REQUEST_LABEL_FORMAT = QStringLiteral("발주서 %1=%2 %3=%4 %5=%6 · %7쪽");
inline const QString SAGE_COUPANG_PAYMENT_FIELD_FORMAT = QStringLiteral("%1-%2");
inline const QString SAGE_COUPANG_ERROR_SHIPMENT_BOX_DETAIL_FORMAT = QStringLiteral("ShipmentBoxId=%1");
inline const QString SAGE_COUPANG_ERROR_NOT_OBJECT = QStringLiteral("쿠팡 발주서 응답의 항목이 객체가 아닙니다.");
inline const QString SAGE_COUPANG_CHECK_PAYMENT_AMOUNT =
    QStringLiteral("주문 금액에서 할인을 뺀 값이 0보다 작음 — 계산한 값 그대로");
inline const QString SAGE_COUPANG_CHECK_NANOS = QStringLiteral("금액의 nanos가 범위 밖 — 받은 값 그대로 더함");
inline const QString SAGE_COUPANG_ERROR_ORDERS_RESPONSE = QStringLiteral("쿠팡 발주서 응답을 읽을 수 없습니다.");
inline const QString SAGE_COUPANG_ERROR_PAID_AT = QStringLiteral("쿠팡 발주서의 결제 시각을 읽을 수 없습니다.");
inline const QString SAGE_COUPANG_ERROR_AMOUNT = QStringLiteral("쿠팡 발주서의 금액을 읽을 수 없습니다.");
inline const QString SAGE_COUPANG_ERROR_COUNT = QStringLiteral("쿠팡 발주서의 수량을 읽을 수 없습니다.");
inline const QString SAGE_COUPANG_CANCELED_COUNT_FIELD_FORMAT = QStringLiteral("%1+%2");
inline const QString SAGE_COUPANG_CHECK_CANCELED_COUNT =
    QStringLiteral("취소 수량이 주문 수량보다 많음 — 받은 값 그대로 계산");
inline const QString SAGE_COUPANG_ERROR_SHIPMENT_BOX_ID = QStringLiteral("쿠팡 발주서의 배송번호를 읽을 수 없습니다.");
inline const QString SAGE_COUPANG_ERROR_ORDER_ITEMS =
    QStringLiteral("쿠팡 발주서의 주문 상품 목록을 읽을 수 없습니다.");

inline constexpr int SAGE_CAFE24_PROBE_ORDERS_DAYS_AGO = 7;
inline constexpr int SAGE_CAFE24_PROBE_ORDERS_LIMIT = 1;
inline constexpr int SAGE_CAFE24_PROBE_FIRST_PAGE = 1;
inline const QString SAGE_CAFE24_ORDERS_PATH = QStringLiteral("/api/v2/admin/orders");
inline const QString SAGE_CAFE24_QUERY_LIMIT = QStringLiteral("limit");
inline const QString SAGE_CAFE24_QUERY_EMBED = QStringLiteral("embed");
inline const QString SAGE_CAFE24_EMBED_ITEMS = QStringLiteral("items");
inline const QTime SAGE_CAFE24_PROBE_HALF_DAY_END_TIME = QTime(11, 59, 59);
inline const QString SAGE_CAFE24_KEY_REFRESH_TOKEN = QStringLiteral("refresh_token");
inline const QString SAGE_CAFE24_KEY_REFRESH_TOKEN_EXPIRES_AT = QStringLiteral("refresh_token_expires_at");
inline const QString SAGE_CAFE24_KEY_EXPIRES_AT = QStringLiteral("expires_at");
inline const QString SAGE_CAFE24_KEY_ISSUED_AT = QStringLiteral("issued_at");
inline constexpr int SAGE_CAFE24_ACCESS_TOKEN_EXPIRY_MARGIN_SECONDS = 60;
inline const QStringList SAGE_CAFE24_PROBE_TOKEN_KEYS = {
    SAGE_CAFE24_KEY_EXPIRES_AT, SAGE_CAFE24_KEY_REFRESH_TOKEN_EXPIRES_AT, QStringLiteral("scopes")};
inline const QString SAGE_CAFE24_KEY_COUNT = QStringLiteral("count");
inline const QString SAGE_CAFE24_KEY_ORDERS = QStringLiteral("orders");
inline const QString SAGE_CAFE24_PROBE_LABEL_COUNT = QStringLiteral("orders/count 하루");
inline const QString SAGE_CAFE24_PROBE_LABEL_HALF_DAY = QStringLiteral("orders/count 어제 %1 ~ %2");
inline const QString SAGE_CAFE24_PROBE_LABEL_HALF_DAY_COMPARE = QStringLiteral("시간 단위 구간 %1와 하루 %1");
inline const QString SAGE_CAFE24_PROBE_COUNT_FORMAT = QStringLiteral("%1 %2");
inline const QString SAGE_CAFE24_PROBE_SAME = QStringLiteral("같음");
inline const QString SAGE_CAFE24_PROBE_DIFFERENT = QStringLiteral("다름");
inline const QString SAGE_CAFE24_PROBE_NOT_COMPARABLE = QStringLiteral("비교 불가");
inline const QString SAGE_CAFE24_PROBE_EMPTY_DAY_FORMAT = QStringLiteral("%1 (하루 %2건)");
inline const QString SAGE_CAFE24_PROBE_LABEL_ORDERS = QStringLiteral("orders %1일 전 ~ 어제 %2=%3 %4=%5");
inline const QString SAGE_CAFE24_PROBE_LABEL_FIELDS = QStringLiteral("주문 필드 이름 (%1=%2)");
inline const QString SAGE_CAFE24_PROBE_LABEL_TOKEN_FIELDS = QStringLiteral("토큰 응답 필드 이름");
inline const QString SAGE_CAFE24_PROBE_LABEL_ORDER_AMOUNTS =
    QStringLiteral("orders %1쪽 (%2일 전 ~ 어제 %3=%4 %5=%6 %7=%8)");
inline const QString SAGE_CAFE24_PROBE_ORDER_AMOUNTS_FORMAT =
    QStringLiteral("주문 %1건 · 품주 %2 합 + 배송비가 %3과 다른 주문 %4건 · 비교 불가 %5건 · "
                   "다른 주문에서 0이 아닌 그 밖의 %6 필드 %7");
inline const QString SAGE_CAFE24_PROBE_LABEL_UNKNOWN_ORDER_PLACES = QStringLiteral("orders %1쪽 모르는 %2 값");
inline const QString SAGE_CAFE24_PROBE_LABEL_DISCOUNTED_ITEMS =
    QStringLiteral("orders %1쪽 할인 칸(%2)이 0이 아닌 품주 줄");
inline const QString SAGE_CAFE24_PROBE_LABEL_PAY_DATE_COUNT = QStringLiteral("orders/count (%1일 전 ~ 어제 %2=%3)");
inline const QString SAGE_CAFE24_PROBE_LABEL_COUNT_LIST_COMPARE =
    QStringLiteral("orders/count와 orders %1쪽 (%2일 전 ~ 어제 %3=%4)");
inline const QString SAGE_CAFE24_PROBE_COUNT_LIST_FORMAT = QStringLiteral("%1 %2 · 목록 %3 %4건(중복 제거) · %5");
inline const QString SAGE_CAFE24_PROBE_LIST_FULL_FORMAT = QStringLiteral("목록 꽉 참(%1=%2) · %3");
inline const QString SAGE_CAFE24_PROBE_LIST_NOT_FULL_FORMAT = QStringLiteral("목록 덜 참(%1=%2) · %3");
inline const QString SAGE_CAFE24_PROBE_DISCOUNTED_ITEMS_FORMAT = QStringLiteral("%1줄 / 전체 %2줄");
inline const QString SAGE_CAFE24_PROBE_LABEL_BEFORE_PAYMENT_ITEMS =
    QStringLiteral("orders %1쪽 결제 전 상태(%2) · 입금전취소(%3) 품주 줄");
inline const QString SAGE_CAFE24_PROBE_BEFORE_PAYMENT_ITEMS_FORMAT =
    QStringLiteral("결제 전 %1줄 · 입금전취소 %2줄 / 전체 %3줄");
inline const QStringList SAGE_CAFE24_OWN_ORDER_PLACE_IDS = {QStringLiteral("cafe24"), QStringLiteral("mobile"),
                                                            QStringLiteral("mobile_d"), QStringLiteral("NCHECKOUT")};
inline constexpr double SAGE_CAFE24_PROBE_AMOUNT_TOLERANCE = 0.005;
inline constexpr double SAGE_CAFE24_PROBE_ZERO_AMOUNT = 0.0;
inline const QString SAGE_CAFE24_ANALYTICS_API_HOST = QStringLiteral("ca-api.cafe24data.com");
inline const QString SAGE_CAFE24_VISITORS_VIEW_PATH = QStringLiteral("/visitors/view");
inline const QString SAGE_CAFE24_QUERY_MALL_ID = QStringLiteral("mall_id");
inline const QString SAGE_CAFE24_QUERY_SHOP_NO = QStringLiteral("shop_no");
inline constexpr int SAGE_CAFE24_DEFAULT_SHOP_NO = 1;
inline const QString SAGE_CAFE24_QUERY_FORMAT_TYPE = QStringLiteral("format_type");
inline const QString SAGE_CAFE24_FORMAT_TYPE_HOUR = QStringLiteral("hour");
inline const QString SAGE_CAFE24_QUERY_DEVICE_TYPE = QStringLiteral("device_type");
inline const QString SAGE_CAFE24_DEVICE_TYPE_TOTAL = QStringLiteral("total");
inline constexpr int SAGE_CAFE24_PROBE_VISITORS_LIMIT = 50;
inline const QString SAGE_CAFE24_KEY_HOUR = QStringLiteral("hour");
inline const QString SAGE_CAFE24_PROBE_LABEL_VISITORS = QStringLiteral("visitors/view %1=%2 %3=%4 %5=%6");
inline const QString SAGE_CAFE24_PROBE_VISITORS_SUMMARY_FORMAT = QStringLiteral("최상위 키 %1 · %2");
inline const QString SAGE_CAFE24_PROBE_VISITORS_ARRAY_FORMAT = QStringLiteral("배열 %1 건수 %2");
inline const QString SAGE_CAFE24_PROBE_VISITORS_NO_ARRAY = QStringLiteral("배열 없음");
inline const QString SAGE_CAFE24_PROBE_VISITORS_FORBIDDEN_FORMAT =
    QStringLiteral("HTTP %1 · 권한 없음 또는 애널리틱스 미이용 · 오류 응답 %2");
inline const QString SAGE_CAFE24_PROBE_LABEL_VISITORS_FIELDS = QStringLiteral("visitors/view 항목 필드 이름");
inline const QString SAGE_CAFE24_PROBE_LABEL_VISITORS_HOUR_RANGE = QStringLiteral("visitors/view %1 최소 ~ 최대");
inline const QString SAGE_CAFE24_PROBE_RANGE_FORMAT = QStringLiteral("%1 ~ %2");
inline const QString SAGE_CAFE24_PROBE_HOUR_RANGE_TYPE_FORMAT = QStringLiteral("%1 · 첫 항목 JSON 형 %2");
inline const QString SAGE_CAFE24_QUERY_DATE_TYPE = QStringLiteral("date_type");
inline const QString SAGE_CAFE24_DATE_TYPE_PAY_DATE = QStringLiteral("pay_date");
inline const QString SAGE_CAFE24_QUERY_OFFSET = QStringLiteral("offset");
inline constexpr int SAGE_CAFE24_ORDERS_PAGE_SIZE = 1000;
inline constexpr int SAGE_CAFE24_ORDERS_FIRST_OFFSET = 0;
inline constexpr int SAGE_CAFE24_ORDERS_MAX_OFFSET = 15000;
inline constexpr qsizetype SAGE_CAFE24_ORDERS_COUNT_NONE = 0;
inline constexpr int SAGE_CAFE24_PAYMENT_DATE_MAX_SPAN_DAYS = 30;
inline const QString SAGE_CAFE24_KEY_ORDER_ID = QStringLiteral("order_id");
inline const QString SAGE_CAFE24_KEY_ORDER_PLACE_ID = QStringLiteral("order_place_id");
inline const QStringList SAGE_CAFE24_SMARTSTORE_ORDER_PLACE_IDS = {QStringLiteral("shopn")};
inline const QStringList SAGE_CAFE24_COUPANG_ORDER_PLACE_IDS = {QStringLiteral("coupang")};
inline const QStringList SAGE_CAFE24_OTHER_MARKET_ORDER_PLACE_IDS = {
    QStringLiteral("inpark"), QStringLiteral("auction"), QStringLiteral("sk11st"), QStringLiteral("gmarket")};
inline const QString SAGE_CAFE24_KEY_PAYMENT_DATE = QStringLiteral("payment_date");
inline const QString SAGE_CAFE24_KEY_ITEMS = QStringLiteral("items");
inline const QString SAGE_CAFE24_KEY_INITIAL_ORDER_AMOUNT = QStringLiteral("initial_order_amount");
inline const QString SAGE_CAFE24_KEY_SHIPPING_FEE = QStringLiteral("shipping_fee");
inline const QString SAGE_CAFE24_KEY_SHIPPING_FEE_DISCOUNT_AMOUNT = QStringLiteral("shipping_fee_discount_amount");
inline const QString SAGE_CAFE24_KEY_COUPON_SHIPPING_FEE_AMOUNT = QStringLiteral("coupon_shipping_fee_amount");
inline const QString SAGE_CAFE24_KEY_PAYMENT_AMOUNT = QStringLiteral("payment_amount");
inline const QString SAGE_CAFE24_KEY_PRODUCT_PRICE = QStringLiteral("product_price");
inline const QString SAGE_CAFE24_KEY_OPTION_PRICE = QStringLiteral("option_price");
inline const QString SAGE_CAFE24_KEY_ADDITIONAL_DISCOUNT_PRICE = QStringLiteral("additional_discount_price");
inline const QString SAGE_CAFE24_KEY_COUPON_DISCOUNT_PRICE = QStringLiteral("coupon_discount_price");
inline const QString SAGE_CAFE24_KEY_APP_ITEM_DISCOUNT_AMOUNT = QStringLiteral("app_item_discount_amount");
inline const QString SAGE_CAFE24_KEY_QUANTITY = QStringLiteral("quantity");
inline const QString SAGE_CAFE24_KEY_CLAIM_QUANTITY = QStringLiteral("claim_quantity");
inline const QString SAGE_CAFE24_KEY_ORDER_STATUS = QStringLiteral("order_status");
inline const QString SAGE_CAFE24_KEY_ORDER_ITEM_CODE = QStringLiteral("order_item_code");
inline const QStringList SAGE_CAFE24_ORDER_STATUSES = {
    QStringLiteral("N00"), QStringLiteral("N01"), QStringLiteral("N02"), QStringLiteral("N03"), QStringLiteral("N10"),
    QStringLiteral("N20"), QStringLiteral("N21"), QStringLiteral("N22"), QStringLiteral("N30"), QStringLiteral("N40"),
    QStringLiteral("N50"), QStringLiteral("C00"), QStringLiteral("C10"), QStringLiteral("C11"), QStringLiteral("C34"),
    QStringLiteral("C35"), QStringLiteral("C36"), QStringLiteral("C40"), QStringLiteral("C41"), QStringLiteral("C42"),
    QStringLiteral("C43"), QStringLiteral("C47"), QStringLiteral("C48"), QStringLiteral("C49"), QStringLiteral("R00"),
    QStringLiteral("R10"), QStringLiteral("R11"), QStringLiteral("R12"), QStringLiteral("R13"), QStringLiteral("R20"),
    QStringLiteral("R30"), QStringLiteral("R31"), QStringLiteral("R34"), QStringLiteral("R35"), QStringLiteral("R36"),
    QStringLiteral("R40"), QStringLiteral("R41"), QStringLiteral("R42"), QStringLiteral("R43"), QStringLiteral("E00"),
    QStringLiteral("E10"), QStringLiteral("E11"), QStringLiteral("E12"), QStringLiteral("E13"), QStringLiteral("E20"),
    QStringLiteral("E30"), QStringLiteral("E31"), QStringLiteral("E32"), QStringLiteral("E33"), QStringLiteral("E34"),
    QStringLiteral("E35"), QStringLiteral("E36"), QStringLiteral("E40")};
inline const QStringList SAGE_CAFE24_BEFORE_PAYMENT_STATUSES = {QStringLiteral("N00"), QStringLiteral("N02")};
inline const QStringList SAGE_CAFE24_CANCELED_BEFORE_PAYMENT_STATUSES = {QStringLiteral("C47"), QStringLiteral("C48"),
                                                                         QStringLiteral("C49")};
inline const QStringList SAGE_CAFE24_REFUND_COMPLETED_STATUSES = {
    QStringLiteral("C40"), QStringLiteral("C41"), QStringLiteral("C42"), QStringLiteral("C43"),
    QStringLiteral("R40"), QStringLiteral("R41"), QStringLiteral("R42"), QStringLiteral("R43")};
inline const QString SAGE_CAFE24_EXCHANGE_STATUS_PREFIX = QStringLiteral("E");
inline constexpr double SAGE_CAFE24_MIN_QUANTITY = 1.0;
inline constexpr double SAGE_CAFE24_MIN_CLAIM_QUANTITY = 0.0;
inline constexpr double SAGE_CAFE24_NO_CLAIM_QUANTITY = 0.0;
inline constexpr double SAGE_CAFE24_MIN_ITEM_PAYMENT_AMOUNT = 0.0;
inline constexpr double SAGE_CAFE24_MIN_SHIPPING_FEE = 0.0;
inline constexpr double SAGE_CAFE24_MIN_AMOUNT = 0.0;
inline constexpr qint64 SAGE_CAFE24_MIN_ORDERS_COUNT = 0;
inline const QString SAGE_CAFE24_ORDERS_COUNT_KEY = QStringLiteral("orders/count");
inline const QString SAGE_CAFE24_RECEIVED_ORDERS_KEY = QStringLiteral("received");
inline const QString SAGE_CAFE24_ERROR_ITEM_DETAIL_FORMAT = QStringLiteral("OrderId=%1 ItemCode=%2");
inline const QString SAGE_CAFE24_ERROR_NOT_OBJECT = QStringLiteral("CAFE24 주문 응답의 항목이 객체가 아닙니다.");
inline const QString SAGE_CAFE24_CHECK_UNKNOWN_ORDER_STATUS =
    QStringLiteral("공식 목록에 없는 품주 상태 — 다른 품주와 같은 규칙으로 셈");
inline const QString SAGE_CAFE24_CHECK_BEFORE_PAYMENT_STATUS =
    QStringLiteral("결제일 조회에 결제 전 상태 — 받은 그대로 셈");
inline const QString SAGE_CAFE24_CHECK_COMPLETED_WITHOUT_CLAIM =
    QStringLiteral("완료 상태인데 클레임 수량 0 — 받은 값 그대로(차감 0)");
inline const QString SAGE_CAFE24_CHECK_ITEMS_EMPTY =
    QStringLiteral("품주 목록이 비어 있음 — 셀 것이 없어 이 주문을 건너뜀");
inline const QString SAGE_CAFE24_ERROR_ORDERS_COUNT_VALUE = QStringLiteral("CAFE24 주문 수 응답을 읽을 수 없습니다.");
inline const QString SAGE_CAFE24_CHECK_ORDERS_COUNT =
    QStringLiteral("주문 수 조회보다 받은 주문이 적음 — 받은 주문만 셈");
inline const QString SAGE_CAFE24_CHECK_NEGATIVE_ORDERS_COUNT =
    QStringLiteral("주문 수가 0보다 작음 — 받은 값 그대로 비교");
inline const QString SAGE_CAFE24_LOG_VISITORS_UNAVAILABLE =
    QStringLiteral("CAFE24 방문자를 받지 못해 이번 받기의 방문자를 미제공으로 둡니다. Date=%1 Cause=%2");
inline const QString SAGE_CAFE24_LOG_REJECTED_REFRESH_TOKEN_NOT_SAVED =
    QStringLiteral("만료된 CAFE24 인증을 설정 파일에 표시하지 못했습니다. %1");
inline const QString SAGE_CAFE24_LOG_ACCESS_TOKEN_NOT_REMEMBERED =
    QStringLiteral("CAFE24 access token의 %1 · %2를 읽지 못했거나 유효시간이 여유보다 짧아 기억하지 않습니다. "
                   "이번 받기에만 씁니다.");
inline const QString SAGE_CAFE24_ERROR_ORDERS_RESPONSE = QStringLiteral("CAFE24 주문 응답을 읽을 수 없습니다.");
inline const QString SAGE_CAFE24_ERROR_PAYMENT_DATE = QStringLiteral("CAFE24 주문의 결제 시각을 읽을 수 없습니다.");
inline const QString SAGE_CAFE24_ERROR_ORDER_VALUE = QStringLiteral("CAFE24 주문 값을 읽을 수 없습니다.");
inline const QString SAGE_CAFE24_ERROR_AMOUNT = QStringLiteral("CAFE24 주문의 금액을 읽을 수 없습니다.");
inline const QString SAGE_CAFE24_CHECK_SHIPPING_FEE =
    QStringLiteral("배송비에서 할인을 뺀 값이 0보다 작음 — 계산한 값 그대로");
inline const QString SAGE_CAFE24_CHECK_ITEM_PAYMENT_AMOUNT =
    QStringLiteral("판매가에서 할인을 뺀 값이 0보다 작음 — 계산한 값 그대로");
inline const QString SAGE_CAFE24_ERROR_ITEMS = QStringLiteral("CAFE24 주문의 품주 목록을 읽을 수 없습니다.");
inline const QString SAGE_CAFE24_ERROR_QUANTITY = QStringLiteral("CAFE24 품주의 수량을 읽을 수 없습니다.");
inline const QString SAGE_CAFE24_CHECK_CLAIM_OVER_QUANTITY =
    QStringLiteral("클레임 수량이 주문 수량보다 많음 — 받은 값 그대로 계산");
inline const QString SAGE_CAFE24_ERROR_ORDERS_OFFSET =
    QStringLiteral("CAFE24 주문이 너무 많아 한 조회 구간에서 다 받을 수 없습니다.");
inline constexpr int SAGE_CAFE24_VISITORS_LIMIT = 1000;
inline constexpr qsizetype SAGE_CAFE24_VISITORS_ARRAY_KEY_COUNT = 1;
inline constexpr double SAGE_CAFE24_MIN_VISIT_COUNT = 0.0;
inline const QString SAGE_CAFE24_KEY_VISIT_COUNT = QStringLiteral("visit_count");
inline const QString SAGE_CAFE24_ERROR_VISITORS_RESPONSE = QStringLiteral("CAFE24 방문자 응답을 읽을 수 없습니다.");
inline const QString SAGE_CAFE24_ERROR_VISITORS_VALUE = QStringLiteral("CAFE24 방문자 값을 읽을 수 없습니다.");
inline const QString SAGE_CAFE24_CHECK_VISITORS_HOUR =
    QStringLiteral("방문자 시간이 하루 범위 밖 — 넣을 칸이 없어 이 항목을 건너뜀");
inline const QString SAGE_CAFE24_CHECK_VISITORS_DUPLICATE_HOUR =
    QStringLiteral("방문자 응답에 같은 시간이 또 있음 — 두 값을 더함");
inline const QString SAGE_CAFE24_CHECK_NEGATIVE_VISIT_COUNT = QStringLiteral("방문자 수가 0보다 작음 — 받은 값 그대로");
inline const QString SAGE_CAFE24_ERROR_VISITORS_HOUR_DETAIL_FORMAT = QStringLiteral("Date=%1 Hour=%2");

inline const QList<double> SAGE_DEMO_HOUR_WEIGHTS = {1.0, 0.6, 0.4, 0.3, 0.3, 0.4, 0.8, 1.4, 2.0, 2.6, 3.0, 3.2,
                                                     3.6, 3.3, 3.1, 3.0, 3.2, 3.6, 4.0, 4.6, 5.2, 5.0, 3.6, 2.0};

inline const QList<SageDemoMallProfile> SAGE_DEMO_MALL_PROFILES = {
    {SageMall::Naver, 14200.0, 0.029, 46800.0, 0.004, 0.10, 11, true},
    {SageMall::Coupang, 9600.0, 0.041, 31200.0, 0.002, 0.06, 23, true},
    {SageMall::Cafe24, 3100.0, 0.018, 58400.0, -0.003, -0.08, 37, true},
    {SageMall::Kurly, 2400.0, 0.026, 27500.0, 0.005, 0.04, 41, false},
};

#include "infra/db/SageMallSalesRepository.h"

#include "SageDefine.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "core/dashboard/SageSalesBinDto.h"
#include "infra/db/SageDbConnection.h"
#include "infra/db/SageDbDefine.h"
#include "infra/db/SageDbErrorDto.h"
#include "infra/db/SageDbQuery.h"
#include "infra/mall/SageMallDefine.h"

#include <QMetaType>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

const QString SAGE_MALL_SALES_SQL_SELECT_DAYS =
    QStringLiteral("SELECT sales_date, sales_hour, paid_product_amount, refunded_product_amount, shipping_fee, "
                   "product_orders, refunded_product_orders, visitors "
                   "FROM SageMallSalesHour "
                   "WHERE mall = ? AND sales_date BETWEEN ? AND ? "
                   "ORDER BY sales_date, sales_hour;");
const QString SAGE_MALL_SALES_SQL_DELETE_DAY =
    QStringLiteral("DELETE FROM SageMallSalesHour WHERE mall = ? AND sales_date = ?;");
const QString SAGE_MALL_SALES_SQL_DELETE_MALL = QStringLiteral("DELETE FROM SageMallSalesHour WHERE mall = ?;");
const QString SAGE_MALL_SALES_SQL_INSERT_HOUR =
    QStringLiteral("INSERT INTO SageMallSalesHour "
                   "(mall, sales_date, sales_hour, paid_product_amount, refunded_product_amount, shipping_fee, "
                   "product_orders, refunded_product_orders, visitors) "
                   "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?);");

constexpr int SAGE_MALL_SALES_COLUMN_DATE = 0;
constexpr int SAGE_MALL_SALES_COLUMN_HOUR = 1;
constexpr int SAGE_MALL_SALES_COLUMN_PAID_PRODUCT_AMOUNT = 2;
constexpr int SAGE_MALL_SALES_COLUMN_REFUNDED_PRODUCT_AMOUNT = 3;
constexpr int SAGE_MALL_SALES_COLUMN_SHIPPING_FEE = 4;
constexpr int SAGE_MALL_SALES_COLUMN_PRODUCT_ORDERS = 5;
constexpr int SAGE_MALL_SALES_COLUMN_REFUNDED_PRODUCT_ORDERS = 6;
constexpr int SAGE_MALL_SALES_COLUMN_VISITORS = 7;

SageSalesDayDto emptyDay(const QDate& date)
{
    SageSalesDayDto day;
    day.m_date = date;
    day.m_hourBins = QList<SageSalesBinDto>(SAGE_SALES_HOURS_PER_DAY);
    return day;
}

void readHour(const QSqlQuery& query, SageSalesDayDto& day)
{
    const int hourIndex = query.value(SAGE_MALL_SALES_COLUMN_HOUR).toInt() - SAGE_SALES_FIRST_HOUR;
    SageSalesBinDto& bin = day.m_hourBins[hourIndex];
    bin.m_paidProductAmount = query.value(SAGE_MALL_SALES_COLUMN_PAID_PRODUCT_AMOUNT).toDouble();
    bin.m_refundedProductAmount = query.value(SAGE_MALL_SALES_COLUMN_REFUNDED_PRODUCT_AMOUNT).toDouble();
    bin.m_shippingFee = query.value(SAGE_MALL_SALES_COLUMN_SHIPPING_FEE).toDouble();
    bin.m_productOrders = query.value(SAGE_MALL_SALES_COLUMN_PRODUCT_ORDERS).toDouble();
    bin.m_refundedProductOrders = query.value(SAGE_MALL_SALES_COLUMN_REFUNDED_PRODUCT_ORDERS).toDouble();
    const QVariant visitors = query.value(SAGE_MALL_SALES_COLUMN_VISITORS);
    if (visitors.isNull()) {
        day.m_isVisitorsProvided = false;
        return;
    }
    bin.m_visitors = visitors.toDouble();
}

SageMallFetchErrorDto mallFetchErrorOf(const SageDbErrorDto& error)
{
    SageMallFetchErrorDto fetchError;
    fetchError.m_cause = error.m_cause;
    fetchError.m_detail = error.m_detail;
    fetchError.m_serverResponseState = SageMallServerResponseState::NotApplicable;
    return fetchError;
}

bool hasFullHourBins(const QList<SageSalesDayDto>& days, SageDbErrorDto& outError)
{
    for (const SageSalesDayDto& day : days) {
        if (day.m_hourBins.size() != SAGE_SALES_HOURS_PER_DAY) {
            outError = dbError(SAGE_DB_ERROR_HOUR_BIN_COUNT.arg(SAGE_SALES_HOURS_PER_DAY),
                               SAGE_DB_ERROR_HOUR_BIN_COUNT_DETAIL_FORMAT.arg(day.m_date.toString(Qt::ISODate))
                                   .arg(day.m_hourBins.size()));
            return false;
        }
    }
    return true;
}

bool saveDay(const QSqlDatabase& database, const QString& mallSection, const SageSalesDayDto& day,
             SageDbErrorDto& outError)
{
    const QString dateText = day.m_date.toString(Qt::ISODate);
    QSqlQuery deleteQuery(database);
    if (!SageDbQuery::prepare(deleteQuery, SAGE_MALL_SALES_SQL_DELETE_DAY, outError)) {
        return false;
    }
    deleteQuery.addBindValue(mallSection);
    deleteQuery.addBindValue(dateText);
    if (!SageDbQuery::execute(deleteQuery, outError)) {
        return false;
    }

    QSqlQuery insertQuery(database);
    if (!SageDbQuery::prepare(insertQuery, SAGE_MALL_SALES_SQL_INSERT_HOUR, outError)) {
        return false;
    }
    for (int hourIndex = SAGE_FIRST_INDEX; hourIndex < day.m_hourBins.size(); ++hourIndex) {
        const SageSalesBinDto& bin = day.m_hourBins.at(hourIndex);
        insertQuery.addBindValue(mallSection);
        insertQuery.addBindValue(dateText);
        insertQuery.addBindValue(SAGE_SALES_FIRST_HOUR + hourIndex);
        insertQuery.addBindValue(bin.m_paidProductAmount);
        insertQuery.addBindValue(bin.m_refundedProductAmount);
        insertQuery.addBindValue(bin.m_shippingFee);
        insertQuery.addBindValue(bin.m_productOrders);
        insertQuery.addBindValue(bin.m_refundedProductOrders);
        insertQuery.addBindValue(day.m_isVisitorsProvided ? QVariant(bin.m_visitors)
                                                          : QVariant(QMetaType::fromType<double>()));
        if (!SageDbQuery::execute(insertQuery, outError)) {
            return false;
        }
    }
    return true;
}

bool selectStoredDays(const SageDbConfig& config, SageMall mall, const QDate& firstDate, const QDate& lastDate,
                      QList<SageSalesDayDto>& outDays, SageDbErrorDto& outError)
{
    outDays.clear();

    SageDbConnection connection(config);
    if (!connection.open(outError)) {
        return false;
    }
    QSqlQuery query(connection.database());
    if (!SageDbQuery::prepare(query, SAGE_MALL_SALES_SQL_SELECT_DAYS, outError)) {
        return false;
    }
    query.addBindValue(mallSectionName(mall));
    query.addBindValue(firstDate.toString(Qt::ISODate));
    query.addBindValue(lastDate.toString(Qt::ISODate));
    if (!SageDbQuery::execute(query, outError)) {
        return false;
    }

    while (query.next()) {
        const QDate date = QDate::fromString(query.value(SAGE_MALL_SALES_COLUMN_DATE).toString(), Qt::ISODate);
        if (outDays.isEmpty() || outDays.constLast().m_date != date) {
            outDays.append(emptyDay(date));
        }
        readHour(query, outDays.last());
    }
    return true;
}

bool saveStoredDays(const SageDbConfig& config, SageMall mall, const QList<SageSalesDayDto>& days,
                    SageDbErrorDto& outError)
{
    if (days.isEmpty()) {
        return true;
    }
    if (!hasFullHourBins(days, outError)) {
        return false;
    }

    SageDbConnection connection(config);
    if (!connection.open(outError)) {
        return false;
    }
    QSqlDatabase database = connection.database();
    if (!database.transaction()) {
        outError = dbError(SAGE_DB_ERROR_EXECUTE, SAGE_DB_ERROR_SQL_DETAIL_FORMAT.arg(database.lastError().text()));
        return false;
    }
    const QString mallSection = mallSectionName(mall);
    for (const SageSalesDayDto& day : days) {
        if (!saveDay(database, mallSection, day, outError)) {
            database.rollback();
            return false;
        }
    }
    if (!database.commit()) {
        outError = dbError(SAGE_DB_ERROR_EXECUTE, SAGE_DB_ERROR_SQL_DETAIL_FORMAT.arg(database.lastError().text()));
        database.rollback();
        return false;
    }
    return true;
}

bool deleteStoredMallSales(const SageDbConfig& config, SageMall mall, SageDbErrorDto& outError)
{
    SageDbConnection connection(config);
    if (!connection.open(outError)) {
        return false;
    }
    QSqlQuery query(connection.database());
    if (!SageDbQuery::prepare(query, SAGE_MALL_SALES_SQL_DELETE_MALL, outError)) {
        return false;
    }
    query.addBindValue(mallSectionName(mall));
    return SageDbQuery::execute(query, outError);
}

}

SageMallSalesRepository::SageMallSalesRepository(const SageDbConfig& config)
    : m_config(config)
{
}

bool SageMallSalesRepository::selectDays(SageMall mall, const QDate& firstDate, const QDate& lastDate,
                                         QList<SageSalesDayDto>& outDays, SageMallFetchErrorDto& outError) const
{
    SageDbErrorDto error;
    if (!selectStoredDays(m_config, mall, firstDate, lastDate, outDays, error)) {
        outError = mallFetchErrorOf(error);
        return false;
    }
    return true;
}

bool SageMallSalesRepository::saveDays(SageMall mall, const QList<SageSalesDayDto>& days,
                                       SageMallFetchErrorDto& outError) const
{
    SageDbErrorDto error;
    if (!saveStoredDays(m_config, mall, days, error)) {
        outError = mallFetchErrorOf(error);
        return false;
    }
    return true;
}

bool SageMallSalesRepository::deleteStoredSales(SageMall mall, SageMallFetchErrorDto& outError) const
{
    SageDbErrorDto error;
    if (!deleteStoredMallSales(m_config, mall, error)) {
        outError = mallFetchErrorOf(error);
        return false;
    }
    return true;
}

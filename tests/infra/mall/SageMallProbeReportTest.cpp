#include "infra/mall/SageMallProbeReport.h"

#include "infra/mall/SageMallHttp.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QStandardPaths>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QTime>
#include <QTimeZone>

class SageMallProbeReportTest : public QObject
{
    Q_OBJECT

private slots:
    void headerListsMallMeasuredTimeWithOffsetAndVersion();
    void headerShowsMissingVersionAsNone();
    void fileNameUsesMallSectionAndMeasuredTime();
    void successReplyWritesSummaryWithoutBody();
    void failureReplyWritesErrorPreviewOnOneLine();
    void failureReplyCutsErrorPreviewAfter300Characters();
    void networkFailureWritesNetworkError();
    void heldReplyWritesRateLimitHoldInsteadOfNetworkError();
    void replyWritesRateLimitHeaders();
    void fieldPathsListNestedAndArrayNamesWithoutValues();
    void fieldNamesLineLeaksNoValues();
    void emptyFieldNamesShowNone();
    void valueTextReadsTokenMetadata();
    void saveWritesUtf8LinesIntoDirectory();
    void saveFailsWithoutDirectory();
    void saveFailureShowsNativePathAndCause();
    void defaultDirectoryIsDesktop();

private:
    static QDateTime measuredAt();
    static QJsonValue orderWithPersonalValues();
};

QDateTime SageMallProbeReportTest::measuredAt()
{
    return QDateTime(QDate(2026, 11, 11), QTime(15, 30, 5), QTimeZone::fromSecondsAheadOfUtc(32400));
}

QJsonValue SageMallProbeReportTest::orderWithPersonalValues()
{
    return QJsonDocument::fromJson(R"({
        "orderId": "2024110500000001",
        "orderer": {"name": "홍길동", "tel": "010-1234-5678"},
        "items": [{"name": "상품A", "price": {"units": 12000, "nanos": 0}}],
        "tags": ["gift", "fast"],
        "memo": null,
        "extra": {}
    })")
        .object();
}

void SageMallProbeReportTest::headerListsMallMeasuredTimeWithOffsetAndVersion()
{
    const SageMallProbeReport report(SageMall::Coupang, measuredAt(), QStringLiteral("1.2.0"));

    QCOMPARE(report.lines(),
             QStringList({QStringLiteral("몰: coupang"), QStringLiteral("측정 시각: 2026-11-11T15:30:05+09:00"),
                          QStringLiteral("앱 버전: 1.2.0")}));
}

void SageMallProbeReportTest::headerShowsMissingVersionAsNone()
{
    const SageMallProbeReport report(SageMall::Naver, measuredAt(), QString());

    QCOMPARE(report.lines().constLast(), QStringLiteral("앱 버전: 없음"));
}

void SageMallProbeReportTest::fileNameUsesMallSectionAndMeasuredTime()
{
    const SageMallProbeReport report(SageMall::Cafe24, measuredAt(), QString());

    QCOMPARE(report.fileName(), QStringLiteral("mall-probe-cafe24-20261111-153005.txt"));
}

void SageMallProbeReportTest::successReplyWritesSummaryWithoutBody()
{
    SageMallProbeReport report(SageMall::Naver, measuredAt(), QString());
    SageMallHttpReply reply;
    reply.m_status = 200;
    reply.m_body = QByteArray(R"({"data":{"contents":[{"ordererName":"홍길동","amount":25000}]}})");

    report.addReply(QStringLiteral("주문"), reply, QStringLiteral("건수 1"));

    QCOMPARE(report.lines().constLast(), QStringLiteral("주문: HTTP 200 · 건수 1"));
    QVERIFY(!report.lines().join(QStringLiteral("\n")).contains(QStringLiteral("홍길동")));
    QVERIFY(!report.lines().join(QStringLiteral("\n")).contains(QStringLiteral("25000")));
}

void SageMallProbeReportTest::failureReplyWritesErrorPreviewOnOneLine()
{
    SageMallProbeReport report(SageMall::Naver, measuredAt(), QString());
    SageMallHttpReply reply;
    reply.m_status = 400;
    reply.m_body = QByteArray("{\"code\":\"104105\",\n \"message\":\"range\"}");

    report.addReply(QStringLiteral("주문"), reply, QStringLiteral("건수 0"));

    QCOMPARE(report.lines().constLast(),
             QStringLiteral("주문: HTTP 400 · 오류 응답 {\"code\":\"104105\", \"message\":\"range\"}"));
}

void SageMallProbeReportTest::failureReplyCutsErrorPreviewAfter300Characters()
{
    SageMallProbeReport report(SageMall::Coupang, measuredAt(), QString());
    SageMallHttpReply reply;
    reply.m_status = 500;
    reply.m_body = QByteArray(300, 'a') + QByteArray("AFTER_LIMIT");

    report.addReply(QStringLiteral("발주서"), reply, QStringLiteral("건수 0"));

    const QString failureLine = report.lines().constLast();
    QCOMPARE(failureLine, QStringLiteral("발주서: HTTP 500 · 오류 응답 ") + QString(300, QLatin1Char('a')));
    QVERIFY(!failureLine.contains(QStringLiteral("AFTER_LIMIT")));
}

void SageMallProbeReportTest::networkFailureWritesNetworkError()
{
    SageMallProbeReport report(SageMall::Coupang, measuredAt(), QString());
    SageMallHttpReply reply;
    reply.m_networkError = QStringLiteral("host not found");

    report.addReply(QStringLiteral("발주서"), reply, QStringLiteral("건수 0"));

    QCOMPARE(report.lines().constLast(), QStringLiteral("발주서: 네트워크 오류 · host not found"));
}

void SageMallProbeReportTest::heldReplyWritesRateLimitHoldInsteadOfNetworkError()
{
    SageMallProbeReport report(SageMall::Naver, measuredAt(), QString());
    SageMallHttpReply reply;
    reply.m_rateLimitHoldRemainingMs = 15500;

    report.addReply(QStringLiteral("주문"), reply, QStringLiteral("건수 0"));

    QCOMPARE(report.lines().constLast(), QStringLiteral("주문: 요청 제한으로 16초 뒤에 다시 요청할 수 있습니다."));
}

void SageMallProbeReportTest::replyWritesRateLimitHeaders()
{
    SageMallProbeReport report(SageMall::Cafe24, measuredAt(), QString());
    SageMallHttpReply reply;
    reply.m_status = 200;
    reply.m_rateLimitHeaders = {{QByteArray("X-Api-Call-Limit"), QByteArray("8/40")},
                                {QByteArray("X-Cafe24-Call-Usage"), QByteArray("12")}};

    report.addReply(QStringLiteral("count"), reply, QStringLiteral("count 3"));

    const QStringList lines = report.lines();
    QCOMPARE(lines.at(lines.size() - 3), QStringLiteral("count: HTTP 200 · count 3"));
    QCOMPARE(lines.at(lines.size() - 2), QStringLiteral("count · 헤더 X-Api-Call-Limit: 8/40"));
    QCOMPARE(lines.at(lines.size() - 1), QStringLiteral("count · 헤더 X-Cafe24-Call-Usage: 12"));
}

void SageMallProbeReportTest::fieldPathsListNestedAndArrayNamesWithoutValues()
{
    QCOMPARE(
        SageMallProbeReport::fieldPaths(orderWithPersonalValues()),
        QStringList({QStringLiteral("extra"), QStringLiteral("items[].name"), QStringLiteral("items[].price.nanos"),
                     QStringLiteral("items[].price.units"), QStringLiteral("memo"), QStringLiteral("orderId"),
                     QStringLiteral("orderer.name"), QStringLiteral("orderer.tel"), QStringLiteral("tags[]")}));
}

void SageMallProbeReportTest::fieldNamesLineLeaksNoValues()
{
    SageMallProbeReport report(SageMall::Naver, measuredAt(), QString());

    report.addFieldNames(QStringLiteral("필드"), orderWithPersonalValues());

    const QString fieldLine = report.lines().constLast();
    QVERIFY(fieldLine.startsWith(QStringLiteral("필드: extra, items[].name")));
    for (const QString& value :
         {QStringLiteral("2024110500000001"), QStringLiteral("홍길동"), QStringLiteral("010-1234-5678"),
          QStringLiteral("상품A"), QStringLiteral("12000"), QStringLiteral("gift")}) {
        QVERIFY2(!fieldLine.contains(value), qPrintable(value));
    }
}

void SageMallProbeReportTest::emptyFieldNamesShowNone()
{
    SageMallProbeReport report(SageMall::Naver, measuredAt(), QString());

    report.addFieldNames(QStringLiteral("필드"), QJsonValue());

    QCOMPARE(report.lines().constLast(), QStringLiteral("필드: 없음"));
}

void SageMallProbeReportTest::valueTextReadsTokenMetadata()
{
    QCOMPARE(SageMallProbeReport::valueText(QJsonValue(10800)), QStringLiteral("10800"));
    QCOMPARE(SageMallProbeReport::valueText(QJsonValue(QStringLiteral("2024-11-05T12:00:00.000"))),
             QStringLiteral("2024-11-05T12:00:00.000"));
    QCOMPARE(SageMallProbeReport::valueText(
                 QJsonArray({QStringLiteral("mall.read_order"), QStringLiteral("mall.read_analytics")})),
             QStringLiteral("mall.read_order, mall.read_analytics"));
    QCOMPARE(SageMallProbeReport::valueText(QJsonValue(QJsonValue::Undefined)), QStringLiteral("없음"));
}

void SageMallProbeReportTest::saveWritesUtf8LinesIntoDirectory()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    SageMallProbeReport report(SageMall::Naver, measuredAt(), QStringLiteral("1.2.0"));
    report.addLine(QStringLiteral("토큰 expires_in"), QStringLiteral("10800"));
    QString fileName;
    QString error;

    QVERIFY2(report.save(directory.path(), fileName, error), qPrintable(error));

    QCOMPARE(fileName, QStringLiteral("mall-probe-naver-20261111-153005.txt"));
    QFile probeFile(QDir(directory.path()).filePath(fileName));
    QVERIFY(probeFile.open(QIODevice::ReadOnly));
    QCOMPARE(QString::fromUtf8(probeFile.readAll()),
             QStringLiteral("몰: naver\n측정 시각: 2026-11-11T15:30:05+09:00\n앱 버전: 1.2.0\n"
                            "토큰 expires_in: 10800\n"));
}

void SageMallProbeReportTest::saveFailsWithoutDirectory()
{
    const SageMallProbeReport report(SageMall::Naver, measuredAt(), QString());
    QString fileName;
    QString error;

    QVERIFY(!report.save(QString(), fileName, error));

    QCOMPARE(error, QStringLiteral("바탕화면 폴더를 찾을 수 없습니다."));
    QVERIFY(fileName.isEmpty());
}

void SageMallProbeReportTest::saveFailureShowsNativePathAndCause()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallProbeReport report(SageMall::Naver, measuredAt(), QString());
    const QString filePath = QDir(directory.path()).filePath(report.fileName());
    QVERIFY(QDir().mkpath(filePath));
    QString fileName;
    QString error;

    QVERIFY(!report.save(directory.path(), fileName, error));

    const QString errorStart =
        QStringLiteral("측정 파일을 쓰지 못했습니다. (%1 — ").arg(QDir::toNativeSeparators(filePath));
    QVERIFY2(error.startsWith(errorStart), qPrintable(error));
    QVERIFY2(error.endsWith(QStringLiteral(")")), qPrintable(error));
    QVERIFY2(!error.endsWith(QStringLiteral(" — )")), qPrintable(error));
    QVERIFY(fileName.isEmpty());
}

void SageMallProbeReportTest::defaultDirectoryIsDesktop()
{
    QString directory;
    QString error;

    QVERIFY2(SageMallProbeReport::buildDefaultDirectory(directory, error), qPrintable(error));

    QCOMPARE(directory, QStandardPaths::writableLocation(QStandardPaths::DesktopLocation));
    QVERIFY(error.isEmpty());
}

QTEST_APPLESS_MAIN(SageMallProbeReportTest)
#include "SageMallProbeReportTest.moc"

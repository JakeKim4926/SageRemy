#include "infra/mall/SageMallSalesSourceRouter.h"

#include "SageTestMallFile.h"
#include "SageTestMallSales.h"
#include "core/dashboard/ISageMallSalesSource.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "core/dashboard/SageMallSalesDto.h"
#include "core/dashboard/SageSalesPeriodRange.h"
#include "core/dashboard/SageSalesRequest.h"
#include "infra/mall/SageMallSettingsRepository.h"

#include <QByteArray>
#include <QDate>
#include <QDir>
#include <QFile>
#include <QList>
#include <QMap>
#include <QObject>
#include <QString>
#include <QTemporaryDir>
#include <QTest>

#include <functional>

using SageTestMallFile::writeIni;
using SageTestMallSales::notCanceled;

namespace {

const QByteArray SAGE_TEST_NAVER_KEYS = "client_id=client-1\nclient_secret=secret-1\n";

class SageTestMallSalesSource final : public ISageMallSalesSource
{
public:
    bool canDeductAllRefunds(SageMall mall) const override
    {
        Q_UNUSED(mall)
        return m_canDeductAllRefunds;
    }

    bool fetchMallSales(const SageSalesRequest& request, const std::function<bool()>& isCanceled,
                        SageMallSalesDto& outSales, SageMallFetchErrorDto& outError) const override
    {
        Q_UNUSED(isCanceled)
        outError = SageMallFetchErrorDto{};
        outError.m_kind = m_errorKind;
        if (m_errorKind != SageMallErrorKind::Connection) {
            outError.m_cause = QStringLiteral("인증 만료 (HTTP 401)");
            outError.m_serverResponse = QStringLiteral("{\"code\": 401, \"message\": \"Unauthorized\"}");
            return false;
        }
        m_requestedMalls.append(request.m_mall);
        outSales = SageMallSalesDto();
        outSales.m_mall = request.m_mall;
        return true;
    }

    QList<SageMall> requestedMalls() const
    {
        return m_requestedMalls;
    }

    bool m_canDeductAllRefunds = true;
    SageMallErrorKind m_errorKind = SageMallErrorKind::Connection;

private:
    mutable QList<SageMall> m_requestedMalls{};
};

SageSalesRequest makeRequest(SageMall mall)
{
    SageSalesRequest request;
    request.m_mall = mall;
    request.m_range = SageSalesPeriodRange::fromCustomDays(QDate(2026, 9, 3), QDate(2026, 9, 4));
    return request;
}

}

class SageMallSalesSourceRouterTest : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void demoStateWinsOverSavedKeys();
    void demoStateGoesToDemoSourceWithoutMallSource();
    void savedKeysGoToMallSource();
    void missingDemoStateAndKeysIsUnlinked();
    void oneSavedKeyIsUnlinked();
    void savedKeysOfMallWithoutSourceAreUnlinked();
    void savedKeysWithoutAssembledSourceAreUnlinked();
    void mallSourceErrorKindIsKept();
    void refundDeductionOfLinkedMallComesFromMallSource();
    void refundDeductionOfDemoMallComesFromDemoSource();
    void refundDeductionOfUnlinkedMallComesFromDemoSource();

private:
    QString iniPath() const;

private:
    QTemporaryDir m_tempDir{};
};

void SageMallSalesSourceRouterTest::init()
{
    QVERIFY(m_tempDir.isValid());
    QFile::remove(iniPath());
}

void SageMallSalesSourceRouterTest::demoStateWinsOverSavedKeys()
{
    QVERIFY(writeIni(iniPath(), "[naver]\ndemo_state=normal\n" + SAGE_TEST_NAVER_KEYS));
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageTestMallSalesSource demoSource;
    const SageTestMallSalesSource naverSource;
    const SageMallSalesSourceRouter router(demoSource, {{SageMall::Naver, &naverSource}}, settingsRepository);
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QVERIFY2(router.fetchMallSales(makeRequest(SageMall::Naver), notCanceled(), sales, error),
             qPrintable(error.m_cause));

    QCOMPARE(demoSource.requestedMalls(), QList<SageMall>({SageMall::Naver}));
    QVERIFY(naverSource.requestedMalls().isEmpty());
    QCOMPARE(sales.m_mall, SageMall::Naver);
}

void SageMallSalesSourceRouterTest::demoStateGoesToDemoSourceWithoutMallSource()
{
    QVERIFY(writeIni(iniPath(), "[kurly]\ndemo_state=error\n"));
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageTestMallSalesSource demoSource;
    const SageTestMallSalesSource naverSource;
    const SageMallSalesSourceRouter router(demoSource, {{SageMall::Naver, &naverSource}}, settingsRepository);
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QVERIFY2(router.fetchMallSales(makeRequest(SageMall::Kurly), notCanceled(), sales, error),
             qPrintable(error.m_cause));

    QCOMPARE(demoSource.requestedMalls(), QList<SageMall>({SageMall::Kurly}));
    QVERIFY(naverSource.requestedMalls().isEmpty());
}

void SageMallSalesSourceRouterTest::savedKeysGoToMallSource()
{
    QVERIFY(writeIni(iniPath(), "[naver]\n" + SAGE_TEST_NAVER_KEYS));
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageTestMallSalesSource demoSource;
    const SageTestMallSalesSource naverSource;
    const SageMallSalesSourceRouter router(demoSource, {{SageMall::Naver, &naverSource}}, settingsRepository);
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QVERIFY2(router.fetchMallSales(makeRequest(SageMall::Naver), notCanceled(), sales, error),
             qPrintable(error.m_cause));

    QCOMPARE(naverSource.requestedMalls(), QList<SageMall>({SageMall::Naver}));
    QVERIFY(demoSource.requestedMalls().isEmpty());
    QCOMPARE(sales.m_mall, SageMall::Naver);
}

void SageMallSalesSourceRouterTest::missingDemoStateAndKeysIsUnlinked()
{
    QVERIFY(writeIni(iniPath(), "[naver]\nlast_success=2026-10-06T23:10:00\n"));
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageTestMallSalesSource demoSource;
    const SageTestMallSalesSource naverSource;
    const SageMallSalesSourceRouter router(demoSource, {{SageMall::Naver, &naverSource}}, settingsRepository);
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QCOMPARE(router.fetchMallSales(makeRequest(SageMall::Naver), notCanceled(), sales, error), false);

    QCOMPARE(error.m_cause, QStringLiteral("연동 정보가 없는 쇼핑몰입니다."));
    QCOMPARE(error.m_detail, QStringLiteral("Mall=naver"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
    QVERIFY(demoSource.requestedMalls().isEmpty());
    QVERIFY(naverSource.requestedMalls().isEmpty());
}

void SageMallSalesSourceRouterTest::oneSavedKeyIsUnlinked()
{
    QVERIFY(writeIni(iniPath(), "[naver]\nclient_id=client-1\nclient_secret=\n"));
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageTestMallSalesSource demoSource;
    const SageTestMallSalesSource naverSource;
    const SageMallSalesSourceRouter router(demoSource, {{SageMall::Naver, &naverSource}}, settingsRepository);
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QCOMPARE(router.fetchMallSales(makeRequest(SageMall::Naver), notCanceled(), sales, error), false);

    QCOMPARE(error.m_cause, QStringLiteral("연동 정보가 없는 쇼핑몰입니다."));
    QCOMPARE(error.m_detail, QStringLiteral("Mall=naver"));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
    QVERIFY(demoSource.requestedMalls().isEmpty());
    QVERIFY(naverSource.requestedMalls().isEmpty());
}

void SageMallSalesSourceRouterTest::savedKeysOfMallWithoutSourceAreUnlinked()
{
    QVERIFY(writeIni(iniPath(), "[cafe24]\nmall_id=myshop\nclient_id=client-1\nclient_secret=secret-1\n"
                                "refresh_token=refresh-1\n"));
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageTestMallSalesSource demoSource;
    const SageTestMallSalesSource naverSource;
    const SageMallSalesSourceRouter router(demoSource, {{SageMall::Naver, &naverSource}}, settingsRepository);
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QCOMPARE(router.fetchMallSales(makeRequest(SageMall::Cafe24), notCanceled(), sales, error), false);

    QCOMPARE(error.m_cause, QStringLiteral("연동 정보가 없는 쇼핑몰입니다."));
    QCOMPARE(error.m_detail, QStringLiteral("Mall=cafe24"));
    QVERIFY(demoSource.requestedMalls().isEmpty());
    QVERIFY(naverSource.requestedMalls().isEmpty());
}

void SageMallSalesSourceRouterTest::savedKeysWithoutAssembledSourceAreUnlinked()
{
    QVERIFY(writeIni(iniPath(), "[naver]\n" + SAGE_TEST_NAVER_KEYS));
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageTestMallSalesSource demoSource;
    const SageMallSalesSourceRouter router(demoSource, {}, settingsRepository);
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QCOMPARE(router.fetchMallSales(makeRequest(SageMall::Naver), notCanceled(), sales, error), false);

    QCOMPARE(error.m_cause, QStringLiteral("연동 정보가 없는 쇼핑몰입니다."));
    QCOMPARE(error.m_detail, QStringLiteral("Mall=naver"));
    QVERIFY(demoSource.requestedMalls().isEmpty());
}

void SageMallSalesSourceRouterTest::mallSourceErrorKindIsKept()
{
    QVERIFY(writeIni(iniPath(), "[naver]\n" + SAGE_TEST_NAVER_KEYS));
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageTestMallSalesSource demoSource;
    SageTestMallSalesSource naverSource;
    naverSource.m_errorKind = SageMallErrorKind::RocketGrowth;
    const SageMallSalesSourceRouter router(demoSource, {{SageMall::Naver, &naverSource}}, settingsRepository);
    SageMallSalesDto sales;
    SageMallFetchErrorDto error;

    QVERIFY(!router.fetchMallSales(makeRequest(SageMall::Naver), notCanceled(), sales, error));

    QCOMPARE(error.m_kind, SageMallErrorKind::RocketGrowth);
    QCOMPARE(error.m_cause, QStringLiteral("인증 만료 (HTTP 401)"));
    QCOMPARE(error.m_serverResponse, QStringLiteral("{\"code\": 401, \"message\": \"Unauthorized\"}"));
}

void SageMallSalesSourceRouterTest::refundDeductionOfLinkedMallComesFromMallSource()
{
    QVERIFY(writeIni(iniPath(), "[naver]\n" + SAGE_TEST_NAVER_KEYS));
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageTestMallSalesSource demoSource;
    SageTestMallSalesSource naverSource;
    naverSource.m_canDeductAllRefunds = false;
    const SageMallSalesSourceRouter router(demoSource, {{SageMall::Naver, &naverSource}}, settingsRepository);

    QVERIFY(!router.canDeductAllRefunds(SageMall::Naver));
}

void SageMallSalesSourceRouterTest::refundDeductionOfDemoMallComesFromDemoSource()
{
    QVERIFY(writeIni(iniPath(), "[naver]\ndemo_state=normal\n" + SAGE_TEST_NAVER_KEYS));
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageTestMallSalesSource demoSource;
    SageTestMallSalesSource naverSource;
    naverSource.m_canDeductAllRefunds = false;
    const SageMallSalesSourceRouter router(demoSource, {{SageMall::Naver, &naverSource}}, settingsRepository);

    QVERIFY(router.canDeductAllRefunds(SageMall::Naver));
}

void SageMallSalesSourceRouterTest::refundDeductionOfUnlinkedMallComesFromDemoSource()
{
    QVERIFY(writeIni(iniPath(), "[naver]\nclient_id=client-1\n"));
    const SageMallSettingsRepository settingsRepository(iniPath());
    const SageTestMallSalesSource demoSource;
    SageTestMallSalesSource naverSource;
    naverSource.m_canDeductAllRefunds = false;
    const SageMallSalesSourceRouter router(demoSource, {{SageMall::Naver, &naverSource}}, settingsRepository);

    QVERIFY(router.canDeductAllRefunds(SageMall::Naver));
}

QString SageMallSalesSourceRouterTest::iniPath() const
{
    return QDir(m_tempDir.path()).filePath(QString::fromLatin1(QTest::currentTestFunction()));
}

QTEST_GUILESS_MAIN(SageMallSalesSourceRouterTest)

#include "SageMallSalesSourceRouterTest.moc"

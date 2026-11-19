#include "infra/mall/SageMallSettingsRepository.h"

#include "SageTestMallFile.h"
#include "SageTestTimeZone.h"
#include "core/dashboard/ISageMallConnectionChecker.h"
#include "core/dashboard/SageCafe24OrderPlaces.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallFetchErrorDto.h"
#include "core/dashboard/SageSalesBasis.h"
#include "infra/mall/SageMallDefine.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QList>
#include <QMap>
#include <QObject>
#include <QStandardPaths>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QTime>
#include <QTimeZone>
#include <QVariant>

#include <optional>

using SageTestMallFile::SAGE_TEST_READ_ONLY_PERMISSIONS;
using SageTestMallFile::writeIni;

namespace {

QByteArray readIni(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QByteArray();
    }
    return file.readAll();
}

}

class SageMallSettingsRepositoryTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void defaultFilePathIsInAppDataFolder();
    void readsDemoStateOfEachMall();
    void missingFileMeansUnlinkedState();
    void missingDemoStateMeansUnlinkedState();
    void unknownDemoStateMeansUnlinkedState();
    void unlinkedMallIsNotLinked();
    void isLinkedFollowsDemoStateOrRequiredCredentials_data();
    void isLinkedFollowsDemoStateOrRequiredCredentials();
    void emptyLastSuccessIsMissing();
    void saveLastSuccessWritesMallSection();
    void saveLastSuccessKeepsOtherValues();
    void missingFileIsCreatedFromExample();
    void existingFileIsKeptUnchanged();
    void uncreatableFileKeepsMallsUnlinked();
    void missingSalesBasisMeansDefaultBasis();
    void readsSavedSalesBasis();
    void saveSalesBasisWritesBasisSection();
    void saveSalesBasisKeepsMallValues();
    void missingCafe24OrderPlacesMeansDefaultPlaces();
    void readsSavedCafe24OrderPlaces();
    void readsCafe24OrderPlaceFlagsCaseInsensitively();
    void readCafe24OrderPlacesFailsForUnknownFlag_data();
    void readCafe24OrderPlacesFailsForUnknownFlag();
    void readFlagAcceptsOnlyTrueFalseOneZero_data();
    void readFlagAcceptsOnlyTrueFalseOneZero();
    void saveCafe24OrderPlacesWritesOrderPlacesSection();
    void failedCafe24OrderPlacesSaveKeepsSavedPlaces();
    void emptyCredentialIsMissing();
    void saveCredentialsWritesMallSection();
    void saveCredentialsKeepsOtherValues();
    void saveCredentialsOverwritesSavedValue();
    void saveCredentialsReportsUnwritableFile();
    void failedSaveKeepsReadsEqualToFile();
    void saveCheckedConnectionWritesCredentialsAndCheckedTime();
    void savedConnectionReadsFieldsWithoutSecretValues();
    void storedTimesAreKstInAnyProcessTimeZone_data();
    void storedTimesAreKstInAnyProcessTimeZone();
    void savedConnectionIsEmptyWithoutSavedValues();
    void savedConnectionReadsAuthorizationState_data();
    void savedConnectionReadsAuthorizationState();
    void connectionValuesFillOnlyEmptySecretsWithSavedValues();
    void savedConnectionNeverReturnsSecretKeyValues();
    void saveRejectedRefreshTokenKeepsOnlyHash();

private:
    static QList<SageMallConnectionField> cafe24Fields();
    QString iniPath() const;

private:
    QTemporaryDir m_tempDir{};
};

void SageMallSettingsRepositoryTest::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName(QStringLiteral("Sage"));
    QCoreApplication::setApplicationName(QStringLiteral("SageRemy"));
}

void SageMallSettingsRepositoryTest::init()
{
    QVERIFY(m_tempDir.isValid());
    QFile::remove(iniPath());
}

void SageMallSettingsRepositoryTest::defaultFilePathIsInAppDataFolder()
{
    QString filePath;
    QString error;

    QCOMPARE(SageMallSettingsRepository::buildDefaultFilePath(filePath, error), true);

    const QString dataDirectory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QCOMPARE(filePath, QDir(dataDirectory).filePath(QStringLiteral("sageremy.ini")));
    QVERIFY(error.isEmpty());
}

void SageMallSettingsRepositoryTest::readsDemoStateOfEachMall()
{
    QVERIFY(writeIni(iniPath(), "[naver]\ndemo_state=normal\n\n[coupang]\ndemo_state=loading\n\n"
                                "[cafe24]\ndemo_state=error\n\n[kurly]\ndemo_state=unlinked\n"));
    const SageMallSettingsRepository repository(iniPath());

    QCOMPARE(repository.demoState(SageMall::Naver), SageMallDemoState::Normal);
    QCOMPARE(repository.demoState(SageMall::Coupang), SageMallDemoState::Loading);
    QCOMPARE(repository.demoState(SageMall::Cafe24), SageMallDemoState::Error);
    QCOMPARE(repository.demoState(SageMall::Kurly), SageMallDemoState::Unlinked);
}

void SageMallSettingsRepositoryTest::missingFileMeansUnlinkedState()
{
    const SageMallSettingsRepository repository(iniPath());

    QCOMPARE(repository.demoState(SageMall::Naver), SageMallDemoState::Unlinked);
    QCOMPARE(repository.isLinked(SageMall::Naver), false);
    QCOMPARE(repository.lastSuccess(SageMall::Naver).has_value(), false);
}

void SageMallSettingsRepositoryTest::missingDemoStateMeansUnlinkedState()
{
    QVERIFY(writeIni(iniPath(), "[naver]\nlast_success=2026-10-06T23:10:00\n\n[coupang]\ndemo_state=normal\n"));
    const SageMallSettingsRepository repository(iniPath());

    QCOMPARE(repository.demoState(SageMall::Naver), SageMallDemoState::Unlinked);
    QCOMPARE(repository.isLinked(SageMall::Naver), false);
    QCOMPARE(repository.demoState(SageMall::Cafe24), SageMallDemoState::Unlinked);
    QCOMPARE(repository.demoState(SageMall::Coupang), SageMallDemoState::Normal);
}

void SageMallSettingsRepositoryTest::unknownDemoStateMeansUnlinkedState()
{
    QVERIFY(writeIni(iniPath(), "[naver]\ndemo_state=paused\n\n[coupang]\ndemo_state=\n"));
    const SageMallSettingsRepository repository(iniPath());

    QCOMPARE(repository.demoState(SageMall::Naver), SageMallDemoState::Unlinked);
    QCOMPARE(repository.isLinked(SageMall::Naver), false);
    QCOMPARE(repository.demoState(SageMall::Coupang), SageMallDemoState::Unlinked);
}

void SageMallSettingsRepositoryTest::unlinkedMallIsNotLinked()
{
    QVERIFY(writeIni(iniPath(), "[coupang]\ndemo_state=unlinked\n[cafe24]\ndemo_state=error\n"));
    const SageMallSettingsRepository repository(iniPath());

    QCOMPARE(repository.isLinked(SageMall::Coupang), false);
    QCOMPARE(repository.isLinked(SageMall::Cafe24), true);
}

void SageMallSettingsRepositoryTest::isLinkedFollowsDemoStateOrRequiredCredentials_data()
{
    QTest::addColumn<QByteArray>("content");
    QTest::addColumn<SageMall>("mall");
    QTest::addColumn<bool>("hasRequiredCredentials");
    QTest::addColumn<bool>("isLinked");

    QTest::newRow("demo state only") << QByteArray("[naver]\ndemo_state=normal\n") << SageMall::Naver << false << true;
    QTest::newRow("both naver keys") << QByteArray("[naver]\nclient_id=client-1\nclient_secret=secret-1\n")
                                     << SageMall::Naver << true << true;
    QTest::newRow("demo state and both keys")
        << QByteArray("[naver]\ndemo_state=error\nclient_id=client-1\nclient_secret=secret-1\n") << SageMall::Naver
        << true << true;
    QTest::newRow("one naver key only") << QByteArray("[naver]\nclient_id=client-1\n") << SageMall::Naver << false
                                        << false;
    QTest::newRow("empty naver key") << QByteArray("[naver]\nclient_id=client-1\nclient_secret=\n") << SageMall::Naver
                                     << false << false;
    QTest::newRow("naver keys in other mall")
        << QByteArray("[kurly]\nclient_id=client-1\nclient_secret=secret-1\n") << SageMall::Kurly << false << false;
    QTest::newRow("all coupang keys")
        << QByteArray("[coupang]\nvendor_id=A00012345\naccess_key=access-1\nsecret_key=secret-1\n") << SageMall::Coupang
        << true << true;
    QTest::newRow("coupang keys without secret key")
        << QByteArray("[coupang]\nvendor_id=A00012345\naccess_key=access-1\n") << SageMall::Coupang << false << false;
    QTest::newRow("all cafe24 keys") << QByteArray(
                                            "[cafe24]\nmall_id=myshop\nclient_id=client-1\nclient_secret=secret-1\n"
                                            "refresh_token=refresh-1\n")
                                     << SageMall::Cafe24 << true << true;
    QTest::newRow("cafe24 keys without refresh token")
        << QByteArray("[cafe24]\nmall_id=myshop\nclient_id=client-1\nclient_secret=secret-1\n") << SageMall::Cafe24
        << false << false;
}

void SageMallSettingsRepositoryTest::isLinkedFollowsDemoStateOrRequiredCredentials()
{
    QFETCH(QByteArray, content);
    QFETCH(SageMall, mall);
    QFETCH(bool, hasRequiredCredentials);
    QFETCH(bool, isLinked);
    QVERIFY(writeIni(iniPath(), content));
    const SageMallSettingsRepository repository(iniPath());

    QCOMPARE(repository.hasRequiredCredentials(mall), hasRequiredCredentials);
    QCOMPARE(repository.isLinked(mall), isLinked);
}

void SageMallSettingsRepositoryTest::emptyLastSuccessIsMissing()
{
    QVERIFY(writeIni(iniPath(), "[naver]\ndemo_state=normal\nlast_success=\n"));
    const SageMallSettingsRepository repository(iniPath());

    QCOMPARE(repository.lastSuccess(SageMall::Naver).has_value(), false);
}

void SageMallSettingsRepositoryTest::saveLastSuccessWritesMallSection()
{
    const SageMallSettingsRepository repository(iniPath());
    const QDateTime successTime(QDate(2026, 10, 6), QTime(23, 10), kstTimeZone());
    QString error;

    QCOMPARE(repository.saveLastSuccess(SageMall::Cafe24, successTime, error), true);

    QVERIFY(error.isEmpty());
    const std::optional<QDateTime> savedTime = repository.lastSuccess(SageMall::Cafe24);
    QVERIFY(savedTime.has_value());
    QCOMPARE(savedTime.value(), successTime);
    QCOMPARE(repository.lastSuccess(SageMall::Naver).has_value(), false);
    const QByteArray content = readIni(iniPath());
    QVERIFY(content.contains("[cafe24]"));
    QVERIFY(content.contains("last_success=2026-10-06T23:10:00+09:00"));
}

void SageMallSettingsRepositoryTest::saveLastSuccessKeepsOtherValues()
{
    QVERIFY(writeIni(iniPath(), "[naver]\ndemo_state=error\n\n[kurly]\ndemo_state=loading\n"));
    const SageMallSettingsRepository repository(iniPath());
    QString error;

    QCOMPARE(repository.saveLastSuccess(SageMall::Naver, QDateTime(QDate(2026, 10, 7), QTime(9, 0)), error), true);

    QCOMPARE(repository.demoState(SageMall::Naver), SageMallDemoState::Error);
    QCOMPARE(repository.demoState(SageMall::Kurly), SageMallDemoState::Loading);
}

void SageMallSettingsRepositoryTest::missingFileIsCreatedFromExample()
{
    const QString filePath = QDir(iniPath()).filePath(QStringLiteral("sageremy.ini"));
    const SageMallSettingsRepository repository(filePath);
    QString error;

    QCOMPARE(repository.writeExampleFileIfMissing(error), true);

    QVERIFY(error.isEmpty());
    const QByteArray exampleContent = readIni(QStringLiteral(":/settings/sageremy.ini.example"));
    QVERIFY(!exampleContent.isEmpty());
    QCOMPARE(readIni(filePath), exampleContent);
    QVERIFY(!exampleContent.contains("demo_state"));
    for (const SageMall mall : SAGE_MALLS) {
        QCOMPARE(repository.demoState(mall), SageMallDemoState::Unlinked);
        QCOMPARE(repository.isLinked(mall), false);
        QCOMPARE(repository.lastSuccess(mall).has_value(), false);
    }
}

void SageMallSettingsRepositoryTest::existingFileIsKeptUnchanged()
{
    const QByteArray content = "[naver]\ndemo_state=error\n";
    QVERIFY(writeIni(iniPath(), content));
    const SageMallSettingsRepository repository(iniPath());
    QString error;

    QCOMPARE(repository.writeExampleFileIfMissing(error), true);

    QVERIFY(error.isEmpty());
    QCOMPARE(readIni(iniPath()), content);
    QCOMPARE(repository.demoState(SageMall::Naver), SageMallDemoState::Error);
    QCOMPARE(repository.demoState(SageMall::Coupang), SageMallDemoState::Unlinked);
}

void SageMallSettingsRepositoryTest::uncreatableFileKeepsMallsUnlinked()
{
    QVERIFY(writeIni(iniPath(), "blocker"));
    const QString filePath = QDir(iniPath()).filePath(QStringLiteral("sageremy.ini"));
    const SageMallSettingsRepository repository(filePath);
    QString error;

    QCOMPARE(repository.writeExampleFileIfMissing(error), false);

    QVERIFY(!error.isEmpty());
    QCOMPARE(QFile::exists(filePath), false);
    for (const SageMall mall : SAGE_MALLS) {
        QCOMPARE(repository.demoState(mall), SageMallDemoState::Unlinked);
        QCOMPARE(repository.isLinked(mall), false);
    }
}

void SageMallSettingsRepositoryTest::missingSalesBasisMeansDefaultBasis()
{
    QVERIFY(writeIni(iniPath(), "[naver]\ndemo_state=normal\n"));
    const SageMallSettingsRepository missingFileRepository(QDir(iniPath()).filePath(QStringLiteral("none.ini")));
    const SageMallSettingsRepository repository(iniPath());

    QCOMPARE(missingFileRepository.salesBasis().m_isRefundDeducted, true);
    QCOMPARE(missingFileRepository.salesBasis().m_isShippingFeeIncluded, false);
    QCOMPARE(repository.salesBasis().m_isRefundDeducted, true);
    QCOMPARE(repository.salesBasis().m_isShippingFeeIncluded, false);
}

void SageMallSettingsRepositoryTest::readsSavedSalesBasis()
{
    QVERIFY(writeIni(iniPath(), "[sales_basis]\nrefund_deducted=false\nshipping_fee_included=true\n"));
    const SageMallSettingsRepository repository(iniPath());

    QCOMPARE(repository.salesBasis().m_isRefundDeducted, false);
    QCOMPARE(repository.salesBasis().m_isShippingFeeIncluded, true);
}

void SageMallSettingsRepositoryTest::saveSalesBasisWritesBasisSection()
{
    const SageMallSettingsRepository repository(iniPath());
    SageSalesBasis basis;
    basis.m_isRefundDeducted = false;
    basis.m_isShippingFeeIncluded = true;
    QString error;

    QCOMPARE(repository.saveSalesBasis(basis, error), true);

    QVERIFY(error.isEmpty());
    const SageMallSettingsRepository reopenedRepository(iniPath());
    QCOMPARE(reopenedRepository.salesBasis().m_isRefundDeducted, false);
    QCOMPARE(reopenedRepository.salesBasis().m_isShippingFeeIncluded, true);
    const QByteArray content = readIni(iniPath());
    QVERIFY(content.contains("[sales_basis]"));
    QVERIFY(content.contains("refund_deducted=false"));
    QVERIFY(content.contains("shipping_fee_included=true"));

    QCOMPARE(repository.saveSalesBasis(SageSalesBasis{}, error), true);
    QCOMPARE(reopenedRepository.salesBasis().m_isRefundDeducted, true);
    QCOMPARE(reopenedRepository.salesBasis().m_isShippingFeeIncluded, false);
}

void SageMallSettingsRepositoryTest::saveSalesBasisKeepsMallValues()
{
    QVERIFY(writeIni(iniPath(), "[naver]\ndemo_state=error\nlast_success=2026-10-06T23:10:00\n"));
    const SageMallSettingsRepository repository(iniPath());
    QString error;

    QCOMPARE(repository.saveSalesBasis(SageSalesBasis{}, error), true);

    QCOMPARE(repository.demoState(SageMall::Naver), SageMallDemoState::Error);
    QCOMPARE(repository.lastSuccess(SageMall::Naver).value(),
             QDateTime(QDate(2026, 10, 6), QTime(23, 10), kstTimeZone()));
}

void SageMallSettingsRepositoryTest::missingCafe24OrderPlacesMeansDefaultPlaces()
{
    QVERIFY(writeIni(iniPath(), "[cafe24]\ndemo_state=normal\n"));
    const SageMallSettingsRepository missingFileRepository(QDir(iniPath()).filePath(QStringLiteral("none.ini")));
    const SageMallSettingsRepository repository(iniPath());

    const QList<SageCafe24OrderPlaces> readPlaces = {missingFileRepository.cafe24OrderPlaces(),
                                                     repository.cafe24OrderPlaces()};
    for (const SageCafe24OrderPlaces& places : readPlaces) {
        QCOMPARE(places.m_isSmartstoreIncluded, false);
        QCOMPARE(places.m_isCoupangIncluded, false);
        QCOMPARE(places.m_isOtherMarketIncluded, true);
    }
}

void SageMallSettingsRepositoryTest::readsSavedCafe24OrderPlaces()
{
    QVERIFY(writeIni(iniPath(), "[cafe24_order_places]\nsmartstore_included=true\ncoupang_included=true\n"
                                "other_market_included=false\n"));
    const SageMallSettingsRepository repository(iniPath());

    const SageCafe24OrderPlaces places = repository.cafe24OrderPlaces();

    QCOMPARE(places.m_isSmartstoreIncluded, true);
    QCOMPARE(places.m_isCoupangIncluded, true);
    QCOMPARE(places.m_isOtherMarketIncluded, false);
}

void SageMallSettingsRepositoryTest::readsCafe24OrderPlaceFlagsCaseInsensitively()
{
    QVERIFY(writeIni(iniPath(), "[cafe24_order_places]\nsmartstore_included=TRUE\ncoupang_included=1\n"
                                "other_market_included=False\n"));
    const SageMallSettingsRepository repository(iniPath());
    SageCafe24OrderPlaces places;
    SageMallFetchErrorDto error;

    QVERIFY2(repository.readCafe24OrderPlaces(places, error), qPrintable(error.m_cause));

    QCOMPARE(places.m_isSmartstoreIncluded, true);
    QCOMPARE(places.m_isCoupangIncluded, true);
    QCOMPARE(places.m_isOtherMarketIncluded, false);
}

void SageMallSettingsRepositoryTest::readCafe24OrderPlacesFailsForUnknownFlag_data()
{
    QTest::addColumn<QByteArray>("iniText");
    QTest::addColumn<QString>("expectedDetail");

    QTest::newRow("no") << QByteArray("[cafe24_order_places]\nsmartstore_included=no\n")
                        << QStringLiteral("Section=cafe24_order_places Key=smartstore_included Value=no");
    QTest::newRow("yes") << QByteArray("[cafe24_order_places]\ncoupang_included=yes\n")
                         << QStringLiteral("Section=cafe24_order_places Key=coupang_included Value=yes");
    QTest::newRow("empty") << QByteArray("[cafe24_order_places]\nother_market_included=\n")
                           << QStringLiteral("Section=cafe24_order_places Key=other_market_included Value=");
    QTest::newRow("two") << QByteArray("[cafe24_order_places]\nsmartstore_included=2\n")
                         << QStringLiteral("Section=cafe24_order_places Key=smartstore_included Value=2");
}

void SageMallSettingsRepositoryTest::readCafe24OrderPlacesFailsForUnknownFlag()
{
    QFETCH(QByteArray, iniText);
    QFETCH(QString, expectedDetail);
    QVERIFY(writeIni(iniPath(), iniText));
    const SageMallSettingsRepository repository(iniPath());
    SageCafe24OrderPlaces places;
    SageMallFetchErrorDto error;

    QVERIFY(!repository.readCafe24OrderPlaces(places, error));

    QCOMPARE(error.m_cause, QStringLiteral("설정 파일의 값을 읽을 수 없습니다 (true · 1 · false · 0만 받음)."));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
    QCOMPARE(error.m_detail, expectedDetail);
    QVERIFY(repository.cafe24OrderPlaces() == SageCafe24OrderPlaces{});
}

void SageMallSettingsRepositoryTest::readFlagAcceptsOnlyTrueFalseOneZero_data()
{
    QTest::addColumn<QVariant>("value");
    QTest::addColumn<bool>("isRead");
    QTest::addColumn<bool>("expectedFlag");

    QTest::newRow("missing uses default") << QVariant() << true << true;
    QTest::newRow("true") << QVariant(QStringLiteral("true")) << true << true;
    QTest::newRow("True") << QVariant(QStringLiteral("True")) << true << true;
    QTest::newRow("1") << QVariant(QStringLiteral("1")) << true << true;
    QTest::newRow("false") << QVariant(QStringLiteral("false")) << true << false;
    QTest::newRow("FALSE") << QVariant(QStringLiteral("FALSE")) << true << false;
    QTest::newRow("0") << QVariant(QStringLiteral("0")) << true << false;
    QTest::newRow("bool false") << QVariant(false) << true << false;
    QTest::newRow("no") << QVariant(QStringLiteral("no")) << false << false;
    QTest::newRow("on") << QVariant(QStringLiteral("on")) << false << false;
    QTest::newRow("spaced true") << QVariant(QStringLiteral(" true")) << false << false;
}

void SageMallSettingsRepositoryTest::readFlagAcceptsOnlyTrueFalseOneZero()
{
    QFETCH(QVariant, value);
    QFETCH(bool, isRead);
    QFETCH(bool, expectedFlag);
    bool flag = false;

    QCOMPARE(SageMallSettingsRepository::readFlag(value, true, flag), isRead);

    if (isRead) {
        QCOMPARE(flag, expectedFlag);
    }
}

void SageMallSettingsRepositoryTest::saveCafe24OrderPlacesWritesOrderPlacesSection()
{
    QVERIFY(writeIni(iniPath(), "[cafe24]\nmall_id=myshop\n\n[sales_basis]\nrefund_deducted=false\n"));
    const SageMallSettingsRepository repository(iniPath());
    SageCafe24OrderPlaces places;
    places.m_isSmartstoreIncluded = true;
    places.m_isOtherMarketIncluded = false;
    SageMallFetchErrorDto error;

    QCOMPARE(repository.saveCafe24OrderPlaces(places, error), true);

    QVERIFY(error.m_cause.isEmpty());
    const SageMallSettingsRepository reopenedRepository(iniPath());
    QVERIFY(reopenedRepository.cafe24OrderPlaces() == places);
    const QByteArray content = readIni(iniPath());
    QVERIFY(content.contains("[cafe24_order_places]"));
    QVERIFY(content.contains("smartstore_included=true"));
    QVERIFY(content.contains("coupang_included=false"));
    QVERIFY(content.contains("other_market_included=false"));
    QCOMPARE(reopenedRepository.credential(SageMall::Cafe24, QStringLiteral("mall_id")).value(),
             QStringLiteral("myshop"));
    QCOMPARE(reopenedRepository.salesBasis().m_isRefundDeducted, false);

    QCOMPARE(repository.saveCafe24OrderPlaces(SageCafe24OrderPlaces{}, error), true);
    QVERIFY(reopenedRepository.cafe24OrderPlaces() == SageCafe24OrderPlaces{});
}

void SageMallSettingsRepositoryTest::failedCafe24OrderPlacesSaveKeepsSavedPlaces()
{
    const QByteArray savedText("[cafe24_order_places]\nsmartstore_included=true\n");
    QVERIFY(writeIni(iniPath(), savedText));
    const QFile::Permissions writablePermissions = QFile::permissions(iniPath());
    QVERIFY(QFile::setPermissions(iniPath(), SAGE_TEST_READ_ONLY_PERMISSIONS));
    const SageMallSettingsRepository repository(iniPath());
    SageCafe24OrderPlaces places;
    places.m_isCoupangIncluded = true;
    places.m_isOtherMarketIncluded = false;
    SageMallFetchErrorDto error;

    const bool isSaved = repository.saveCafe24OrderPlaces(places, error);
    const QList<SageCafe24OrderPlaces> readPlaces = {repository.cafe24OrderPlaces(),
                                                     SageMallSettingsRepository(iniPath()).cafe24OrderPlaces()};
    const QByteArray fileText = readIni(iniPath());
    QVERIFY(QFile::setPermissions(iniPath(), writablePermissions));

    QVERIFY(!isSaved);
    QCOMPARE(error.m_cause, QStringLiteral("설정 파일 저장 실패."));
    QCOMPARE(error.m_detail, QStringLiteral("File=%1").arg(iniPath()));
    QCOMPARE(error.m_serverResponseState, SageMallServerResponseState::NotApplicable);
    for (const SageCafe24OrderPlaces& read : readPlaces) {
        QCOMPARE(read.m_isSmartstoreIncluded, true);
        QCOMPARE(read.m_isCoupangIncluded, false);
        QCOMPARE(read.m_isOtherMarketIncluded, true);
    }
    QCOMPARE(fileText, savedText);
}

void SageMallSettingsRepositoryTest::emptyCredentialIsMissing()
{
    QVERIFY(writeIni(iniPath(), "[naver]\nclient_id=\n"));
    const SageMallSettingsRepository repository(iniPath());

    QCOMPARE(repository.credential(SageMall::Naver, QStringLiteral("client_id")).has_value(), false);
    QCOMPARE(repository.credential(SageMall::Naver, QStringLiteral("client_secret")).has_value(), false);
}

void SageMallSettingsRepositoryTest::saveCredentialsWritesMallSection()
{
    const SageMallSettingsRepository repository(iniPath());
    const QMap<QString, QString> credentials = {{QStringLiteral("vendor_id"), QStringLiteral("A00012345")},
                                                {QStringLiteral("access_key"), QStringLiteral("access-1")},
                                                {QStringLiteral("secret_key"), QStringLiteral("secret,1=$2a$")}};
    SageMallFetchErrorDto error;

    QCOMPARE(repository.saveCredentials(SageMall::Coupang, credentials, error), true);

    QVERIFY(error.m_cause.isEmpty());
    const SageMallSettingsRepository reopenedRepository(iniPath());
    QCOMPARE(reopenedRepository.credential(SageMall::Coupang, QStringLiteral("vendor_id")).value(),
             QStringLiteral("A00012345"));
    QCOMPARE(reopenedRepository.credential(SageMall::Coupang, QStringLiteral("access_key")).value(),
             QStringLiteral("access-1"));
    QCOMPARE(reopenedRepository.credential(SageMall::Coupang, QStringLiteral("secret_key")).value(),
             QStringLiteral("secret,1=$2a$"));
    QCOMPARE(reopenedRepository.credential(SageMall::Naver, QStringLiteral("vendor_id")).has_value(), false);
    QVERIFY(readIni(iniPath()).contains("[coupang]"));
}

void SageMallSettingsRepositoryTest::saveCredentialsKeepsOtherValues()
{
    QVERIFY(writeIni(iniPath(), "[naver]\ndemo_state=error\nlast_success=2026-10-06T23:10:00\n\n"
                                "[kurly]\ndemo_state=loading\n\n"
                                "[sales_basis]\nrefund_deducted=false\nshipping_fee_included=true\n"));
    const SageMallSettingsRepository repository(iniPath());
    SageMallFetchErrorDto error;

    QCOMPARE(repository.saveCredentials(SageMall::Naver,
                                        {{QStringLiteral("client_id"), QStringLiteral("client-1")},
                                         {QStringLiteral("client_secret"), QStringLiteral("secret-1")}},
                                        error),
             true);

    QCOMPARE(repository.demoState(SageMall::Naver), SageMallDemoState::Error);
    QCOMPARE(repository.lastSuccess(SageMall::Naver).value(),
             QDateTime(QDate(2026, 10, 6), QTime(23, 10), kstTimeZone()));
    QCOMPARE(repository.demoState(SageMall::Kurly), SageMallDemoState::Loading);
    QCOMPARE(repository.salesBasis().m_isRefundDeducted, false);
    QCOMPARE(repository.salesBasis().m_isShippingFeeIncluded, true);
    QCOMPARE(repository.credential(SageMall::Naver, QStringLiteral("client_id")).value(), QStringLiteral("client-1"));
    QCOMPARE(repository.credential(SageMall::Kurly, QStringLiteral("client_id")).has_value(), false);
}

void SageMallSettingsRepositoryTest::saveCredentialsOverwritesSavedValue()
{
    const SageMallSettingsRepository repository(iniPath());
    SageMallFetchErrorDto error;

    QCOMPARE(repository.saveCredentials(SageMall::Cafe24,
                                        {{QStringLiteral("mall_id"), QStringLiteral("myshop")},
                                         {QStringLiteral("refresh_token"), QStringLiteral("refresh-old")}},
                                        error),
             true);
    QCOMPARE(repository.saveCredentials(SageMall::Cafe24,
                                        {{QStringLiteral("refresh_token"), QStringLiteral("refresh-new")}}, error),
             true);

    QCOMPARE(repository.credential(SageMall::Cafe24, QStringLiteral("refresh_token")).value(),
             QStringLiteral("refresh-new"));
    QCOMPARE(repository.credential(SageMall::Cafe24, QStringLiteral("mall_id")).value(), QStringLiteral("myshop"));
}

void SageMallSettingsRepositoryTest::saveCredentialsReportsUnwritableFile()
{
    QVERIFY(writeIni(iniPath(), "blocker"));
    const QString filePath = QDir(iniPath()).filePath(QStringLiteral("sageremy.ini"));
    const SageMallSettingsRepository repository(filePath);
    SageMallFetchErrorDto error;

    QCOMPARE(
        repository.saveCredentials(SageMall::Naver, {{QStringLiteral("client_id"), QStringLiteral("client-1")}}, error),
        false);

    QCOMPARE(error.m_cause, QStringLiteral("설정 파일 저장 실패."));
    QCOMPARE(error.m_detail, QStringLiteral("File=%1").arg(filePath));
    QCOMPARE(QFile::exists(filePath), false);
}

void SageMallSettingsRepositoryTest::failedSaveKeepsReadsEqualToFile()
{
    QVERIFY(writeIni(iniPath(), "[naver]\nclient_id=client-1\n\n[sales_basis]\nrefund_deducted=false\n"));
    const QFile::Permissions writablePermissions = QFile::permissions(iniPath());
    QVERIFY(QFile::setPermissions(iniPath(), SAGE_TEST_READ_ONLY_PERMISSIONS));
    const SageMallSettingsRepository repository(iniPath());
    SageSalesBasis basis;
    basis.m_isRefundDeducted = true;
    basis.m_isShippingFeeIncluded = true;
    SageMallFetchErrorDto credentialsError;
    QString basisError;
    QString lastSuccessError;

    const bool isCredentialsSaved =
        repository.saveCredentials(SageMall::Naver,
                                   {{QStringLiteral("client_id"), QStringLiteral("client-2")},
                                    {QStringLiteral("client_secret"), QStringLiteral("secret-2")}},
                                   credentialsError);
    const bool isBasisSaved = repository.saveSalesBasis(basis, basisError);
    const bool isLastSuccessSaved = repository.saveLastSuccess(
        SageMall::Naver, QDateTime(QDate(2026, 11, 17), QTime(10, 0), QTimeZone::UTC), lastSuccessError);
    const SageMallSettingsRepository freshRepository(iniPath());
    const QString clientId =
        freshRepository.credential(SageMall::Naver, QStringLiteral("client_id")).value_or(QString());
    const bool hasClientSecret =
        freshRepository.credential(SageMall::Naver, QStringLiteral("client_secret")).has_value();
    const SageSalesBasis readBasis = freshRepository.salesBasis();
    const bool hasLastSuccess = freshRepository.lastSuccess(SageMall::Naver).has_value();
    const QByteArray fileText = readIni(iniPath());
    QVERIFY(QFile::setPermissions(iniPath(), writablePermissions));

    QVERIFY(!isCredentialsSaved);
    QVERIFY(!isBasisSaved);
    QVERIFY(!isLastSuccessSaved);
    QCOMPARE(clientId, QStringLiteral("client-1"));
    QVERIFY(!hasClientSecret);
    QVERIFY(!readBasis.m_isRefundDeducted);
    QVERIFY(!readBasis.m_isShippingFeeIncluded);
    QVERIFY(!hasLastSuccess);
    QCOMPARE(fileText, QByteArray("[naver]\nclient_id=client-1\n\n[sales_basis]\nrefund_deducted=false\n"));
}

QString SageMallSettingsRepositoryTest::iniPath() const
{
    return QDir(m_tempDir.path()).filePath(QString::fromLatin1(QTest::currentTestFunction()));
}

QList<SageMallConnectionField> SageMallSettingsRepositoryTest::cafe24Fields()
{
    return {{QStringLiteral("쇼핑몰 ID"), false, false, true},
            {QStringLiteral("Client ID"), false, false, true},
            {QStringLiteral("Client Secret"), true, false, true},
            {QStringLiteral("Redirect URI"), false},
            {QStringLiteral("인증 코드"), false, true}};
}

void SageMallSettingsRepositoryTest::saveCheckedConnectionWritesCredentialsAndCheckedTime()
{
    const SageMallSettingsRepository repository(iniPath());
    const QDateTime beforeSave = QDateTime::currentDateTime().addSecs(-1);
    SageMallFetchErrorDto error;

    QVERIFY(repository.saveCheckedConnection(SageMall::Naver, {{QStringLiteral("client_id"), QStringLiteral("id-1")}},
                                             error));

    QVERIFY(error.m_cause.isEmpty());
    const SageMallSettingsRepository reopenedRepository(iniPath());
    QCOMPARE(reopenedRepository.credential(SageMall::Naver, QStringLiteral("client_id")).value(),
             QStringLiteral("id-1"));
    const QDateTime checkedAt = QDateTime::fromString(
        reopenedRepository.credential(SageMall::Naver, QStringLiteral("connection_checked_at")).value(), Qt::ISODate);
    QVERIFY(checkedAt.isValid());
    QVERIFY(checkedAt >= beforeSave);
    QVERIFY(checkedAt <= QDateTime::currentDateTime().addSecs(1));
}

void SageMallSettingsRepositoryTest::savedConnectionReadsFieldsWithoutSecretValues()
{
    QVERIFY(writeIni(iniPath(), "[cafe24]\nmall_id=myshop\nclient_id=client-1\nclient_secret=secret-1\n"
                                "redirect_uri=https://example.com/cb\nconnection_checked_at=2026-11-16T17:03:00\n"));
    const SageMallSettingsRepository repository(iniPath());

    const SageMallSavedConnectionDto saved = repository.savedConnection(SageMall::Cafe24, cafe24Fields());

    QCOMPARE(saved.m_fields.size(), 5);
    QCOMPARE(saved.m_fields.at(0).m_value, QStringLiteral("myshop"));
    QVERIFY(saved.m_fields.at(0).m_isSaved);
    QCOMPARE(saved.m_fields.at(1).m_value, QStringLiteral("client-1"));
    QVERIFY(saved.m_fields.at(2).m_isSaved);
    QVERIFY(saved.m_fields.at(2).m_value.isEmpty());
    QCOMPARE(saved.m_fields.at(3).m_value, QStringLiteral("https://example.com/cb"));
    QVERIFY(!saved.m_fields.at(4).m_isSaved);
    QVERIFY(saved.m_fields.at(4).m_value.isEmpty());
    QVERIFY(saved.m_checkedAt.has_value());
    QCOMPARE(saved.m_checkedAt.value(), QDateTime(QDate(2026, 11, 16), QTime(17, 3), kstTimeZone()));
    QVERIFY(saved.m_authorizationState == SageMallAuthorizationState::None);
    QVERIFY(!saved.m_authorizationExpiresAt.has_value());
}

void SageMallSettingsRepositoryTest::storedTimesAreKstInAnyProcessTimeZone_data()
{
    SageTestTimeZone::addNonKstTimeZoneRows();
}

void SageMallSettingsRepositoryTest::storedTimesAreKstInAnyProcessTimeZone()
{
    QFETCH(QByteArray, timeZone);
    QFETCH(int, januaryOffsetSeconds);
    const SageTestTimeZone::SageTestTimeZoneScope timeZoneScope(timeZone);
    QCOMPARE(SageTestTimeZone::localJanuaryOffsetSeconds(), januaryOffsetSeconds);
    QVERIFY(writeIni(iniPath(), "[naver]\nlast_success=2026-10-06T23:10:00\n\n"
                                "[cafe24]\nconnection_checked_at=2026-11-16T17:03:00\n"
                                "last_success=2026-03-08T02:30:00\nrefresh_token=refresh-1\n"
                                "refresh_token_expires_at=2026-03-08T02:30:00.000\n"));
    const SageMallSettingsRepository repository(iniPath());
    const QTimeZone kst = QTimeZone::fromSecondsAheadOfUtc(9 * 60 * 60);
    const QDateTime pacificDaylightGap(QDate(2026, 3, 8), QTime(2, 30), kst);

    QCOMPARE(repository.lastSuccess(SageMall::Naver).value(), QDateTime(QDate(2026, 10, 6), QTime(23, 10), kst));
    QCOMPARE(repository.lastSuccess(SageMall::Cafe24).value(), pacificDaylightGap);
    const SageMallSavedConnectionDto saved = repository.savedConnection(SageMall::Cafe24, cafe24Fields());
    QCOMPARE(saved.m_checkedAt.value(), QDateTime(QDate(2026, 11, 16), QTime(17, 3), kst));
    QCOMPARE(saved.m_authorizationExpiresAt.value(), pacificDaylightGap);

    QString lastSuccessError;
    QVERIFY(repository.saveLastSuccess(SageMall::Coupang, QDateTime(QDate(2026, 10, 6), QTime(20, 0), QTimeZone::UTC),
                                       lastSuccessError));
    SageMallFetchErrorDto checkedError;
    QVERIFY(repository.saveCheckedConnection(SageMall::Kurly, {{QStringLiteral("client_id"), QStringLiteral("id-1")}},
                                             checkedError));

    QCOMPARE(repository.credential(SageMall::Coupang, QStringLiteral("last_success")).value(),
             QStringLiteral("2026-10-07T05:00:00+09:00"));
    QVERIFY(repository.credential(SageMall::Kurly, QStringLiteral("connection_checked_at"))
                .value()
                .endsWith(QStringLiteral("+09:00")));
}

void SageMallSettingsRepositoryTest::savedConnectionIsEmptyWithoutSavedValues()
{
    const SageMallSettingsRepository repository(iniPath());

    const SageMallSavedConnectionDto saved = repository.savedConnection(SageMall::Cafe24, cafe24Fields());

    QCOMPARE(saved.m_fields.size(), 5);
    for (const SageMallSavedFieldDto& field : saved.m_fields) {
        QVERIFY(!field.m_isSaved);
        QVERIFY(field.m_value.isEmpty());
    }
    QVERIFY(!saved.m_checkedAt.has_value());
    QVERIFY(saved.m_authorizationState == SageMallAuthorizationState::None);
}

void SageMallSettingsRepositoryTest::savedConnectionReadsAuthorizationState_data()
{
    QTest::addColumn<QByteArray>("authorizationLines");
    QTest::addColumn<int>("expectedState");
    QTest::addColumn<QDateTime>("expectedExpiresAt");

    const QTimeZone kst = QTimeZone::fromSecondsAheadOfUtc(9 * 60 * 60);
    QTest::newRow("no refresh token") << QByteArray("refresh_token_expires_at=2099-11-30T12:00:00.000\n")
                                      << static_cast<int>(SageMallAuthorizationState::None) << QDateTime();
    QTest::newRow("valid until date")
        << QByteArray("refresh_token=refresh-1\nrefresh_token_expires_at=2099-11-30T12:00:00.000\n")
        << static_cast<int>(SageMallAuthorizationState::Valid) << QDateTime(QDate(2099, 11, 30), QTime(12, 0), kst);
    QTest::newRow("expired") << QByteArray(
                                    "refresh_token=refresh-1\nrefresh_token_expires_at=2020-11-30T12:00:00.000\n")
                             << static_cast<int>(SageMallAuthorizationState::Expired)
                             << QDateTime(QDate(2020, 11, 30), QTime(12, 0), kst);
    QTest::newRow("valid without date") << QByteArray("refresh_token=refresh-1\n")
                                        << static_cast<int>(SageMallAuthorizationState::Valid) << QDateTime();
    QTest::newRow("unreadable date") << QByteArray("refresh_token=refresh-1\nrefresh_token_expires_at=soon\n")
                                     << static_cast<int>(SageMallAuthorizationState::Valid) << QDateTime();
    QTest::newRow("rejected before date")
        << QByteArray(
               "refresh_token=refresh-1\nrefresh_token_expires_at=2099-11-30T12:00:00.000\n"
               "rejected_refresh_token_sha256=bd473e5dcdce2510c2df4f0c5a54a605fa3647fe74afae20a8cdb8b91b1a1f63\n")
        << static_cast<int>(SageMallAuthorizationState::Expired) << QDateTime();
    QTest::newRow("rejected after date")
        << QByteArray(
               "refresh_token=refresh-1\nrefresh_token_expires_at=2020-11-30T12:00:00.000\n"
               "rejected_refresh_token_sha256=bd473e5dcdce2510c2df4f0c5a54a605fa3647fe74afae20a8cdb8b91b1a1f63\n")
        << static_cast<int>(SageMallAuthorizationState::Expired) << QDateTime(QDate(2020, 11, 30), QTime(12, 0), kst);
    QTest::newRow("older token rejected")
        << QByteArray("refresh_token=refresh-2\nrejected_refresh_token_sha256="
                      "bd473e5dcdce2510c2df4f0c5a54a605fa3647fe74afae20a8cdb8b91b1a1f63\n")
        << static_cast<int>(SageMallAuthorizationState::Valid) << QDateTime();
}

void SageMallSettingsRepositoryTest::savedConnectionReadsAuthorizationState()
{
    QFETCH(QByteArray, authorizationLines);
    QFETCH(int, expectedState);
    QFETCH(QDateTime, expectedExpiresAt);
    const QString settingsPath = iniPath() + QString::fromLatin1(QTest::currentDataTag());
    QVERIFY(writeIni(settingsPath, QByteArray("[cafe24]\nmall_id=myshop\n") + authorizationLines));
    const SageMallSettingsRepository repository(settingsPath);

    const SageMallSavedConnectionDto saved = repository.savedConnection(SageMall::Cafe24, cafe24Fields());

    QCOMPARE(static_cast<int>(saved.m_authorizationState), expectedState);
    QCOMPARE(saved.m_authorizationExpiresAt.has_value(), expectedExpiresAt.isValid());
    if (expectedExpiresAt.isValid()) {
        QCOMPARE(saved.m_authorizationExpiresAt.value(), expectedExpiresAt);
    }
}

void SageMallSettingsRepositoryTest::connectionValuesFillOnlyEmptySecretsWithSavedValues()
{
    QVERIFY(writeIni(iniPath(), "[cafe24]\nmall_id=saved-shop\nclient_id=saved-client\nclient_secret=saved-secret\n"
                                "redirect_uri=https://saved.example.com/cb\n"));
    const SageMallSettingsRepository repository(iniPath());

    QCOMPARE(repository.connectionValues(SageMall::Cafe24, cafe24Fields(),
                                         {QStringLiteral("myshop"), QString(), QString(), QString(), QString()}),
             QStringList({QStringLiteral("myshop"), QString(), QStringLiteral("saved-secret"), QString(), QString()}));
    QCOMPARE(
        repository.connectionValues(SageMall::Cafe24, cafe24Fields(),
                                    {QStringLiteral("myshop"), QStringLiteral("client-1"), QStringLiteral("new-secret"),
                                     QStringLiteral("https://example.com/cb"), QStringLiteral("code-1")}),
        QStringList({QStringLiteral("myshop"), QStringLiteral("client-1"), QStringLiteral("new-secret"),
                     QStringLiteral("https://example.com/cb"), QStringLiteral("code-1")}));
}

void SageMallSettingsRepositoryTest::savedConnectionNeverReturnsSecretKeyValues()
{
    QVERIFY(writeIni(iniPath(), "[coupang]\nvendor_id=A00012345\naccess_key=access-1\nsecret_key=secret-1\n"));
    const SageMallSettingsRepository repository(iniPath());
    const QList<SageMallConnectionField> fieldsWithoutSecretFlag = {{QStringLiteral("업체코드"), false},
                                                                    {QStringLiteral("Access Key"), false},
                                                                    {QStringLiteral("Secret Key"), false}};

    const SageMallSavedConnectionDto saved = repository.savedConnection(SageMall::Coupang, fieldsWithoutSecretFlag);

    QCOMPARE(saved.m_fields.at(1).m_value, QStringLiteral("access-1"));
    QVERIFY(saved.m_fields.at(2).m_isSaved);
    QVERIFY(saved.m_fields.at(2).m_value.isEmpty());
}

void SageMallSettingsRepositoryTest::saveRejectedRefreshTokenKeepsOnlyHash()
{
    QVERIFY(writeIni(iniPath(), "[cafe24]\nmall_id=myshop\nrefresh_token=refresh-1\n"));
    const SageMallSettingsRepository repository(iniPath());
    SageMallFetchErrorDto error;

    QVERIFY(repository.saveRejectedRefreshToken(SageMall::Cafe24, QStringLiteral("refresh-1"), error));

    QCOMPARE(repository.credential(SageMall::Cafe24, QStringLiteral("rejected_refresh_token_sha256")).value(),
             QStringLiteral("bd473e5dcdce2510c2df4f0c5a54a605fa3647fe74afae20a8cdb8b91b1a1f63"));
    QCOMPARE(readIni(iniPath()).count("refresh-1"), 1);
    QVERIFY(repository.isRefreshTokenRejected(SageMall::Cafe24, QStringLiteral("refresh-1")));
    QVERIFY(!repository.isRefreshTokenRejected(SageMall::Cafe24, QStringLiteral("refresh-2")));
}

QTEST_GUILESS_MAIN(SageMallSettingsRepositoryTest)

#include "SageMallSettingsRepositoryTest.moc"

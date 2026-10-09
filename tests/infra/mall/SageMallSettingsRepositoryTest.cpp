#include "infra/mall/SageMallSettingsRepository.h"

#include "core/dashboard/SageDashboardDefine.h"
#include "infra/mall/SageMallDefine.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QObject>
#include <QStandardPaths>
#include <QString>
#include <QTemporaryDir>
#include <QTest>
#include <QTime>

#include <optional>

namespace {

bool writeIni(const QString& filePath, const QByteArray& content)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    return file.write(content) == content.size();
}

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
    void emptyLastSuccessIsMissing();
    void saveLastSuccessWritesMallSection();
    void saveLastSuccessKeepsOtherValues();
    void missingFileIsCreatedFromExample();
    void existingFileIsKeptUnchanged();
    void uncreatableFileKeepsMallsUnlinked();

private:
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

void SageMallSettingsRepositoryTest::emptyLastSuccessIsMissing()
{
    QVERIFY(writeIni(iniPath(), "[naver]\ndemo_state=normal\nlast_success=\n"));
    const SageMallSettingsRepository repository(iniPath());

    QCOMPARE(repository.lastSuccess(SageMall::Naver).has_value(), false);
}

void SageMallSettingsRepositoryTest::saveLastSuccessWritesMallSection()
{
    const SageMallSettingsRepository repository(iniPath());
    const QDateTime successTime(QDate(2026, 10, 6), QTime(23, 10));
    QString error;

    QCOMPARE(repository.saveLastSuccess(SageMall::Cafe24, successTime, error), true);

    QVERIFY(error.isEmpty());
    const std::optional<QDateTime> savedTime = repository.lastSuccess(SageMall::Cafe24);
    QVERIFY(savedTime.has_value());
    QCOMPARE(savedTime.value(), successTime);
    QCOMPARE(repository.lastSuccess(SageMall::Naver).has_value(), false);
    const QByteArray content = readIni(iniPath());
    QVERIFY(content.contains("[cafe24]"));
    QVERIFY(content.contains("last_success=2026-10-06T23:10:00"));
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
    for (const SageMall mall : SAGE_MALLS) {
        QCOMPARE(repository.demoState(mall), SageMallDemoState::Normal);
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

QString SageMallSettingsRepositoryTest::iniPath() const
{
    return QDir(m_tempDir.path()).filePath(QString::fromLatin1(QTest::currentTestFunction()));
}

QTEST_GUILESS_MAIN(SageMallSettingsRepositoryTest)

#include "SageMallSettingsRepositoryTest.moc"

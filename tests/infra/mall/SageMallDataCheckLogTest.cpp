#include "infra/mall/SageMallDataCheckLog.h"

#include "SageTestMallFile.h"
#include "core/dashboard/SageDashboardDefine.h"

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QList>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QTime>
#include <QTimeZone>

class SageMallDataCheckLogTest : public QObject
{
    Q_OBJECT

private slots:
    void lineShowsKstTimeMallSubjectMessageAndValues();
    void lineShowsMissingSubjectAsDash();
    void valuesJoinKeyValuePairsWithSpace();
    void setSubjectFillsOnlyNotesWithoutSubjectFromIndex();
    void appendAddsOneLinePerNoteAtFileEnd();
    void appendWritesNothingWithoutNotes();
    void appendMovesFileOverOneMegabyteToRotatedFile();
    void appendKeepsFileOfExactlyOneMegabyte();
    void appendWarnsWithoutFailingWhenDirectoryCannotBeMade();
    void appendWarnsWithoutDirectory();
    void defaultDirectoryIsLogsUnderAppData();

private:
    static SageMallDataCheckNoteDto completedWithoutClaimNote();
    static QStringList fileLines(const QString& filePath);
};

SageMallDataCheckNoteDto SageMallDataCheckLogTest::completedWithoutClaimNote()
{
    SageMallDataCheckNoteDto note;
    note.m_subject = QStringLiteral("OrderId=20261025-0000245 ItemCode=20261025-0000245-01");
    note.m_message = QStringLiteral("완료 상태인데 클레임 수량 0 — 받은 값 그대로(차감 0)");
    note.m_values = QStringLiteral("claim_quantity=0 order_status=C40");
    return note;
}

QStringList SageMallDataCheckLogTest::fileLines(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QStringList();
    }
    return QString::fromUtf8(file.readAll()).split(QStringLiteral("\n"), Qt::SkipEmptyParts);
}

void SageMallDataCheckLogTest::lineShowsKstTimeMallSubjectMessageAndValues()
{
    const QDateTime checkedAt(QDate(2026, 11, 24), QTime(4, 35, 12), QTimeZone::UTC);

    QCOMPARE(SageMallDataCheckLog::line(checkedAt, SageMall::Cafe24, completedWithoutClaimNote()),
             QStringLiteral("2026-11-24 13:35:12 KST | CAFE24 | OrderId=20261025-0000245 "
                            "ItemCode=20261025-0000245-01 | 완료 상태인데 클레임 수량 0 — 받은 값 그대로(차감 0) | "
                            "claim_quantity=0 order_status=C40"));
}

void SageMallDataCheckLogTest::lineShowsMissingSubjectAsDash()
{
    SageMallDataCheckNoteDto note = completedWithoutClaimNote();
    note.m_subject.clear();
    const QDateTime checkedAt(QDate(2026, 11, 24), QTime(13, 35, 12), QTimeZone::fromSecondsAheadOfUtc(32400));

    QCOMPARE(
        SageMallDataCheckLog::line(checkedAt, SageMall::Coupang, note),
        QStringLiteral("2026-11-24 13:35:12 KST | COUPANG | - | 완료 상태인데 클레임 수량 0 — 받은 값 그대로(차감 0) | "
                       "claim_quantity=0 order_status=C40"));
}

void SageMallDataCheckLogTest::valuesJoinKeyValuePairsWithSpace()
{
    QCOMPARE(mallDataCheckValues({{QStringLiteral("claim_quantity"), QStringLiteral("0")},
                                  {QStringLiteral("order_status"), QStringLiteral("C40")}}),
             QStringLiteral("claim_quantity=0 order_status=C40"));
}

void SageMallDataCheckLogTest::setSubjectFillsOnlyNotesWithoutSubjectFromIndex()
{
    QList<SageMallDataCheckNoteDto> notes = {mallDataCheckNote(QStringLiteral("앞"), QString()),
                                             mallDataCheckNote(QStringLiteral("안"), QString()),
                                             completedWithoutClaimNote()};

    setMallDataCheckSubject(notes, 1, QStringLiteral("OrderId=1"));

    QVERIFY(notes.at(0).m_subject.isEmpty());
    QCOMPARE(notes.at(1).m_subject, QStringLiteral("OrderId=1"));
    QCOMPARE(notes.at(2).m_subject, completedWithoutClaimNote().m_subject);
}

void SageMallDataCheckLogTest::appendAddsOneLinePerNoteAtFileEnd()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString logDirectory = QDir(directory.path()).filePath(QStringLiteral("logs"));
    const SageMallDataCheckLog log(logDirectory);

    log.append(SageMall::Cafe24, {completedWithoutClaimNote()});
    log.append(SageMall::Naver, {completedWithoutClaimNote(), completedWithoutClaimNote()});

    QCOMPARE(log.filePath(), QDir(logDirectory).filePath(QStringLiteral("data-check.log")));
    const QStringList lines = fileLines(log.filePath());
    QCOMPARE(lines.size(), 3);
    const QRegularExpression timePattern(
        QStringLiteral("^[0-9]{4}-[0-9]{2}-[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2} KST [|] "));
    QVERIFY2(timePattern.match(lines.at(0)).hasMatch(), qPrintable(lines.at(0)));
    QVERIFY2(lines.at(0).endsWith(QStringLiteral(" | CAFE24 | OrderId=20261025-0000245 ItemCode=20261025-0000245-01 | "
                                                 "완료 상태인데 클레임 수량 0 — 받은 값 그대로(차감 0) | "
                                                 "claim_quantity=0 order_status=C40")),
             qPrintable(lines.at(0)));
    QVERIFY2(lines.at(1).contains(QStringLiteral(" | NAVER | ")), qPrintable(lines.at(1)));
    QVERIFY2(lines.at(2).contains(QStringLiteral(" | NAVER | ")), qPrintable(lines.at(2)));
}

void SageMallDataCheckLogTest::appendWritesNothingWithoutNotes()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallDataCheckLog log(directory.path());

    log.append(SageMall::Cafe24, {});

    QVERIFY(!QFileInfo::exists(log.filePath()));
}

void SageMallDataCheckLogTest::appendMovesFileOverOneMegabyteToRotatedFile()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallDataCheckLog log(directory.path());
    const QByteArray fullContent(1048577, 'x');
    QVERIFY(SageTestMallFile::writeIni(log.filePath(), fullContent));
    QVERIFY(SageTestMallFile::writeIni(log.rotatedFilePath(), QByteArray("older")));

    log.append(SageMall::Cafe24, {completedWithoutClaimNote()});

    QCOMPARE(QFileInfo(log.rotatedFilePath()).size(), fullContent.size());
    const QStringList lines = fileLines(log.filePath());
    QCOMPARE(lines.size(), 1);
    QVERIFY2(lines.constFirst().contains(QStringLiteral(" | CAFE24 | ")), qPrintable(lines.constFirst()));
}

void SageMallDataCheckLogTest::appendKeepsFileOfExactlyOneMegabyte()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const SageMallDataCheckLog log(directory.path());
    const QByteArray fullContent(1048576, 'x');
    QVERIFY(SageTestMallFile::writeIni(log.filePath(), fullContent));

    log.append(SageMall::Cafe24, {completedWithoutClaimNote()});

    QVERIFY(!QFileInfo::exists(log.rotatedFilePath()));
    QVERIFY(QFileInfo(log.filePath()).size() > fullContent.size());
}

void SageMallDataCheckLogTest::appendWarnsWithoutFailingWhenDirectoryCannotBeMade()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString blockingFilePath = QDir(directory.path()).filePath(QStringLiteral("logs"));
    QVERIFY(SageTestMallFile::writeIni(blockingFilePath, QByteArray("not a folder")));
    const SageMallDataCheckLog log(blockingFilePath);

    QTest::ignoreMessage(QtWarningMsg,
                         QRegularExpression(QStringLiteral("^") + QRegularExpression::escape(QStringLiteral(
                                                                      "데이터 확인 기록을 쓰지 못했습니다. "))));
    log.append(SageMall::Cafe24, {completedWithoutClaimNote()});

    QCOMPARE(QFileInfo(blockingFilePath).size(), QByteArray("not a folder").size());
}

void SageMallDataCheckLogTest::appendWarnsWithoutDirectory()
{
    const SageMallDataCheckLog log{QString()};

    QTest::ignoreMessage(QtWarningMsg, "데이터 확인 기록 폴더 경로를 찾을 수 없습니다.");
    log.append(SageMall::Cafe24, {completedWithoutClaimNote()});
}

void SageMallDataCheckLogTest::defaultDirectoryIsLogsUnderAppData()
{
    QString directory;
    QString error;

    QVERIFY2(SageMallDataCheckLog::buildDefaultDirectory(directory, error), qPrintable(error));

    QCOMPARE(directory,
             QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath(QStringLiteral("logs")));
    QVERIFY(error.isEmpty());
}

QTEST_APPLESS_MAIN(SageMallDataCheckLogTest)
#include "SageMallDataCheckLogTest.moc"

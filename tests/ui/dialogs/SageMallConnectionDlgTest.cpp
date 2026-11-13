#include "ui/dialogs/SageMallConnectionDlg.h"

#include "SageTestModalDriver.h"
#include "core/dashboard/ISageMallConnectionChecker.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageButton.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDeadlineTimer>
#include <QDialog>
#include <QLabel>
#include <QList>
#include <QMutex>
#include <QMutexLocker>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QThread>
#include <QThreadPool>
#include <QUrl>
#include <QWidget>

#include <functional>

class SageTestWaitingConnectionChecker final : public ISageMallConnectionChecker
{
public:
    SageMall mall() const override
    {
        return SageMall::Coupang;
    }

    QString title() const override
    {
        return QStringLiteral("test connection");
    }

    QList<SageMallConnectionField> fields() const override
    {
        return {};
    }

    bool hasAuthorizationStep() const override
    {
        return false;
    }

    bool authorizationUrl(const QStringList& values, QUrl& outUrl, QString& outError) const override
    {
        Q_UNUSED(values)
        Q_UNUSED(outUrl)
        Q_UNUSED(outError)
        return false;
    }

    bool check(const QStringList& values, const std::function<bool()>& isCanceled, SageMallProbeFileDto& outProbeFile,
               SageMallCredentialsSaveDto& outCredentialsSave, QString& outError) const override
    {
        Q_UNUSED(values)
        Q_UNUSED(outProbeFile)
        Q_UNUSED(outCredentialsSave)
        Q_UNUSED(outError)
        {
            const QMutexLocker locker(&m_mutex);
            m_hasStarted = true;
        }
        const QDeadlineTimer deadline(5000);
        while (!isCanceled() && !deadline.hasExpired()) {
            QThread::msleep(5);
        }
        const QMutexLocker locker(&m_mutex);
        m_hasSeenCancel = isCanceled();
        return true;
    }

    bool hasStarted() const
    {
        const QMutexLocker locker(&m_mutex);
        return m_hasStarted;
    }

    bool hasSeenCancel() const
    {
        const QMutexLocker locker(&m_mutex);
        return m_hasSeenCancel;
    }

private:
    mutable QMutex m_mutex{};
    mutable bool m_hasStarted = false;
    mutable bool m_hasSeenCancel = false;
};

class SageTestConnectedConnectionChecker final : public ISageMallConnectionChecker
{
public:
    SageTestConnectedConnectionChecker(const SageMallProbeFileDto& probeFile,
                                       const SageMallCredentialsSaveDto& credentialsSave)
        : m_probeFile(probeFile)
        , m_credentialsSave(credentialsSave)
    {
    }

    SageMall mall() const override
    {
        return SageMall::Naver;
    }

    QString title() const override
    {
        return QStringLiteral("test connection");
    }

    QList<SageMallConnectionField> fields() const override
    {
        return {};
    }

    bool hasAuthorizationStep() const override
    {
        return false;
    }

    bool authorizationUrl(const QStringList& values, QUrl& outUrl, QString& outError) const override
    {
        Q_UNUSED(values)
        Q_UNUSED(outUrl)
        Q_UNUSED(outError)
        return false;
    }

    bool check(const QStringList& values, const std::function<bool()>& isCanceled, SageMallProbeFileDto& outProbeFile,
               SageMallCredentialsSaveDto& outCredentialsSave, QString& outError) const override
    {
        Q_UNUSED(values)
        Q_UNUSED(isCanceled)
        Q_UNUSED(outError)
        outProbeFile = m_probeFile;
        outCredentialsSave = m_credentialsSave;
        return true;
    }

private:
    SageMallProbeFileDto m_probeFile{};
    SageMallCredentialsSaveDto m_credentialsSave{};
};

class SageMallConnectionDlgTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void closingDuringCheckCancelsCheckAndDropsResult();
    void connectedMessageHasNoCredentialsNoteWhenSaved();
    void connectedMessageTellsCredentialsSaveFailure();
    void connectedMessageKeepsProbeAndCredentialsFailuresApart();

private:
    static SageButton* button(QWidget& dialog, const QString& text);
    static SageMallProbeFileDto savedProbeFile();
    static SageMallCredentialsSaveDto failedCredentialsSave();
    static QStringList connectedMessages(const ISageMallConnectionChecker& connectionChecker);
};

void SageMallConnectionDlgTest::initTestCase()
{
    QString error;
    QVERIFY2(SageFontRegistry::registerApplicationFonts(error), qPrintable(error));
    QApplication::setStyle(new SageStyle);
    QApplication::setPalette(QApplication::style()->standardPalette());
}

SageButton* SageMallConnectionDlgTest::button(QWidget& dialog, const QString& text)
{
    const QList<SageButton*> buttons = dialog.findChildren<SageButton*>();
    for (SageButton* candidate : buttons) {
        if (candidate->text() == text) {
            return candidate;
        }
    }
    return nullptr;
}

void SageMallConnectionDlgTest::closingDuringCheckCancelsCheckAndDropsResult()
{
    const SageTestWaitingConnectionChecker connectionChecker;
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool);
    const SageTestModalDriver driver([](QDialog& modal) { modal.reject(); });
    dialog.show();

    button(dialog, QStringLiteral("연결 확인"))->click();
    QTRY_VERIFY(connectionChecker.hasStarted());
    QCOMPARE(requestPool.activeThreadCount(), 1);
    QCOMPARE(QThreadPool::globalInstance()->activeThreadCount(), 0);

    dialog.reject();

    QVERIFY(requestPool.waitForDone(5000));
    QVERIFY(connectionChecker.hasSeenCancel());
    QCoreApplication::processEvents();
    QVERIFY(driver.titles().isEmpty());
}

QStringList SageMallConnectionDlgTest::connectedMessages(const ISageMallConnectionChecker& connectionChecker)
{
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool);
    QStringList messageTexts;
    const SageTestModalDriver driver([&messageTexts](QDialog& modal) {
        const QList<QLabel*> labels = modal.findChildren<QLabel*>();
        for (const QLabel* label : labels) {
            if (!label->text().isEmpty()) {
                messageTexts.append(label->text());
            }
        }
        modal.accept();
    });
    dialog.show();

    button(dialog, QStringLiteral("연결 확인"))->click();
    if (!requestPool.waitForDone(5000) || !QTest::qWaitFor([&driver]() { return !driver.titles().isEmpty(); }, 5000)) {
        return {};
    }
    dialog.reject();
    return messageTexts;
}

SageMallProbeFileDto SageMallConnectionDlgTest::savedProbeFile()
{
    SageMallProbeFileDto probeFile;
    probeFile.m_fileName = QStringLiteral("mall-probe-naver-20261112-090000.txt");
    probeFile.m_isSaved = true;
    return probeFile;
}

SageMallCredentialsSaveDto SageMallConnectionDlgTest::failedCredentialsSave()
{
    SageMallCredentialsSaveDto credentialsSave;
    credentialsSave.m_isSaved = false;
    credentialsSave.m_error = QStringLiteral("설정 파일 저장 실패. File=/settings/sageremy.ini");
    return credentialsSave;
}

void SageMallConnectionDlgTest::connectedMessageHasNoCredentialsNoteWhenSaved()
{
    SageMallCredentialsSaveDto credentialsSave;
    credentialsSave.m_isSaved = true;
    const SageTestConnectedConnectionChecker connectionChecker(savedProbeFile(), credentialsSave);

    const QStringList messageTexts = connectedMessages(connectionChecker);

    QVERIFY(messageTexts.contains(
        QStringLiteral("연결되었습니다. 측정 결과를 저장했습니다: mall-probe-naver-20261112-090000.txt")));
}

void SageMallConnectionDlgTest::connectedMessageTellsCredentialsSaveFailure()
{
    const SageTestConnectedConnectionChecker connectionChecker(savedProbeFile(), failedCredentialsSave());

    const QStringList messageTexts = connectedMessages(connectionChecker);

    QVERIFY(messageTexts.contains(
        QStringLiteral("연결되었습니다. 측정 결과를 저장했습니다: mall-probe-naver-20261112-090000.txt\n\n"
                       "연동 정보를 저장하지 못했습니다.\n\n사유: 설정 파일 저장 실패. File=/settings/sageremy.ini")));
}

void SageMallConnectionDlgTest::connectedMessageKeepsProbeAndCredentialsFailuresApart()
{
    SageMallProbeFileDto probeFile;
    probeFile.m_isSaved = false;
    probeFile.m_error = QStringLiteral("바탕화면 폴더를 찾을 수 없습니다.");
    const SageTestConnectedConnectionChecker connectionChecker(probeFile, failedCredentialsSave());

    const QStringList messageTexts = connectedMessages(connectionChecker);

    QVERIFY(messageTexts.contains(
        QStringLiteral("연결되었습니다. 측정 결과를 저장하지 못했습니다.\n\n사유: 바탕화면 폴더를 찾을 수 없습니다.\n\n"
                       "연동 정보를 저장하지 못했습니다.\n\n사유: 설정 파일 저장 실패. File=/settings/sageremy.ini")));
}

QTEST_MAIN(SageMallConnectionDlgTest)

#include "SageMallConnectionDlgTest.moc"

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
               QString& outError) const override
    {
        Q_UNUSED(values)
        Q_UNUSED(outProbeFile)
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

class SageMallConnectionDlgTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void closingDuringCheckCancelsCheckAndDropsResult();

private:
    static SageButton* button(QWidget& dialog, const QString& text);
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

QTEST_MAIN(SageMallConnectionDlgTest)

#include "SageMallConnectionDlgTest.moc"

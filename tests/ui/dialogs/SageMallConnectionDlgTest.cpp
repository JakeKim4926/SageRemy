#include "ui/dialogs/SageMallConnectionDlg.h"

#include "SageTestModalDriver.h"
#include "core/dashboard/ISageMallConnectionChecker.h"
#include "core/dashboard/SageCafe24OrderPlaceSettingDto.h"
#include "core/dashboard/SageCafe24OrderPlaces.h"
#include "core/dashboard/SageDashboardDefine.h"
#include "ui/panels/SageOrderPlacePanel.h"
#include "ui/style/SageFontRegistry.h"
#include "ui/style/SageStyle.h"
#include "ui/widgets/SageButton.h"
#include "ui/widgets/SageCheckBox.h"
#include "ui/widgets/SageDialogCaptionBar.h"
#include "ui/widgets/SageInlineMessage.h"
#include "ui/widgets/SageLineEdit.h"
#include "ui/widgets/SageSurface.h"

#include <QApplication>
#include <QColor>
#include <QCoreApplication>
#include <QDeadlineTimer>
#include <QDialog>
#include <QFrame>
#include <QImage>
#include <QLabel>
#include <QList>
#include <QMutex>
#include <QMutexLocker>
#include <QObject>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QStringList>
#include <QTest>
#include <QThread>
#include <QThreadPool>
#include <QToolButton>
#include <QUrl>
#include <QWidget>

#include <functional>
#include <optional>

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

class SageTestAuthorizationConnectionChecker final : public ISageMallConnectionChecker
{
public:
    SageMall mall() const override
    {
        return SageMall::Cafe24;
    }

    QString title() const override
    {
        return QStringLiteral("test connection");
    }

    QList<SageMallConnectionField> fields() const override
    {
        return {{QStringLiteral("쇼핑몰 ID"), false},
                {QStringLiteral("Client Secret"), true},
                {QStringLiteral("인증 코드"), false, true}};
    }

    bool hasAuthorizationStep() const override
    {
        return true;
    }

    bool authorizationUrl(const QStringList& values, QUrl& outUrl, QString& outError) const override
    {
        Q_UNUSED(outUrl)
        const QMutexLocker locker(&m_mutex);
        m_authorizationValues = values;
        outError = QStringLiteral("인증 주소를 만들 수 없습니다.");
        return false;
    }

    bool check(const QStringList& values, const std::function<bool()>& isCanceled, SageMallProbeFileDto& outProbeFile,
               SageMallCredentialsSaveDto& outCredentialsSave, QString& outError) const override
    {
        Q_UNUSED(values)
        Q_UNUSED(isCanceled)
        Q_UNUSED(outProbeFile)
        Q_UNUSED(outCredentialsSave)
        Q_UNUSED(outError)
        const QMutexLocker locker(&m_mutex);
        ++m_checkCount;
        return false;
    }

    QStringList authorizationValues() const
    {
        const QMutexLocker locker(&m_mutex);
        return m_authorizationValues;
    }

    int checkCount() const
    {
        const QMutexLocker locker(&m_mutex);
        return m_checkCount;
    }

private:
    mutable QMutex m_mutex{};
    mutable QStringList m_authorizationValues{};
    mutable int m_checkCount = 0;
};

class SageTestKeyConnectionChecker final : public ISageMallConnectionChecker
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
        return {{QStringLiteral("업체코드"), false},
                {QStringLiteral("Access Key"), false},
                {QStringLiteral("Secret Key"), true}};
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
        Q_UNUSED(outProbeFile)
        Q_UNUSED(outCredentialsSave)
        Q_UNUSED(outError)
        return false;
    }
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
    void emptyFieldsShowInlineErrorWithoutCheck();
    void authorizationSkipsOnlyAuthorizationCodeField();
    void authorizationErrorIsShownInline();
    void checkButtonIsDisabledWhileChecking();
    void dialogWithoutAuthorizationHintHasMinimumWidth();
    void orderPlaceSectionIsBuiltOnlyWithSetting();
    void heightFollowsReloadHintOfOrderPlacePanel();
    void orderPlacesFollowChecksHoweverClosed_data();
    void orderPlacesFollowChecksHoweverClosed();
    void orderPlaceDividerSpansContentWithGridColor();

private:
    static SageButton* button(QWidget& dialog, const QString& text);
    static SageCheckBox* checkBox(QWidget& dialog, const QString& text);
    static QStringList labelTexts(const QWidget& dialog);
    static SageCafe24OrderPlaceSettingDto orderPlaceSetting(bool hasFetchedSales);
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
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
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
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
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

SageCheckBox* SageMallConnectionDlgTest::checkBox(QWidget& dialog, const QString& text)
{
    const QList<SageCheckBox*> checkBoxes = dialog.findChildren<SageCheckBox*>();
    for (SageCheckBox* candidate : checkBoxes) {
        if (candidate->text() == text) {
            return candidate;
        }
    }
    return nullptr;
}

QStringList SageMallConnectionDlgTest::labelTexts(const QWidget& dialog)
{
    QStringList texts;
    const QList<QLabel*> labels = dialog.findChildren<QLabel*>();
    for (const QLabel* label : labels) {
        texts.append(label->text());
    }
    return texts;
}

SageCafe24OrderPlaceSettingDto SageMallConnectionDlgTest::orderPlaceSetting(bool hasFetchedSales)
{
    SageCafe24OrderPlaceSettingDto setting;
    setting.m_isNaverLinked = true;
    setting.m_isCoupangLinked = true;
    setting.m_hasFetchedSales = hasFetchedSales;
    return setting;
}

void SageMallConnectionDlgTest::emptyFieldsShowInlineErrorWithoutCheck()
{
    const SageTestAuthorizationConnectionChecker connectionChecker;
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();
    const QList<SageLineEdit*> edits = dialog.findChildren<SageLineEdit*>();
    QCOMPARE(edits.size(), 3);
    edits.at(0)->setText(QStringLiteral("myshop"));
    edits.at(1)->setText(QStringLiteral("secret"));

    button(dialog, QStringLiteral("연결 확인"))->click();

    QCOMPARE(dialog.findChild<SageInlineMessage*>()->message(), QStringLiteral("모든 칸을 입력하세요."));
    QVERIFY(requestPool.waitForDone(5000));
    QCOMPARE(connectionChecker.checkCount(), 0);
    QVERIFY(button(dialog, QStringLiteral("연결 확인"))->isEnabled());
    dialog.reject();
}

void SageMallConnectionDlgTest::authorizationSkipsOnlyAuthorizationCodeField()
{
    const SageTestAuthorizationConnectionChecker connectionChecker;
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();
    const QList<SageLineEdit*> edits = dialog.findChildren<SageLineEdit*>();
    edits.at(0)->setText(QStringLiteral("myshop"));

    button(dialog, QStringLiteral("브라우저에서 인증"))->click();

    QCOMPARE(dialog.findChild<SageInlineMessage*>()->message(), QStringLiteral("인증 코드 외의 칸을 먼저 입력하세요."));
    QVERIFY(connectionChecker.authorizationValues().isEmpty());
    dialog.reject();
}

void SageMallConnectionDlgTest::authorizationErrorIsShownInline()
{
    const SageTestAuthorizationConnectionChecker connectionChecker;
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();
    const QList<SageLineEdit*> edits = dialog.findChildren<SageLineEdit*>();
    edits.at(0)->setText(QStringLiteral(" myshop "));
    edits.at(1)->setText(QStringLiteral("secret"));

    button(dialog, QStringLiteral("브라우저에서 인증"))->click();

    QCOMPARE(connectionChecker.authorizationValues(),
             QStringList({QStringLiteral("myshop"), QStringLiteral("secret"), QString()}));
    QCOMPARE(dialog.findChild<SageInlineMessage*>()->message(), QStringLiteral("인증 주소를 만들 수 없습니다."));
    dialog.reject();
}

void SageMallConnectionDlgTest::checkButtonIsDisabledWhileChecking()
{
    const SageTestWaitingConnectionChecker connectionChecker;
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();
    SageButton* checkButton = button(dialog, QStringLiteral("연결 확인"));

    checkButton->click();

    QVERIFY(!checkButton->isEnabled());
    QVERIFY(dialog.findChild<SageInlineMessage*>()->message().isEmpty());
    QTRY_VERIFY(connectionChecker.hasStarted());
    QVERIFY(!checkButton->isEnabled());
    dialog.reject();
    QVERIFY(requestPool.waitForDone(5000));
    QTRY_VERIFY(checkButton->isEnabled());
}

void SageMallConnectionDlgTest::dialogWithoutAuthorizationHintHasMinimumWidth()
{
    const SageTestKeyConnectionChecker connectionChecker;
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);

    QCOMPARE(dialog.width(), 480);
    QCOMPARE(dialog.size(), dialog.minimumSize());
    QCOMPARE(dialog.size(), dialog.maximumSize());
}

void SageMallConnectionDlgTest::orderPlaceSectionIsBuiltOnlyWithSetting()
{
    const SageTestAuthorizationConnectionChecker connectionChecker;
    QThreadPool requestPool;
    SageMallConnectionDlg plainDialog(connectionChecker, requestPool, std::nullopt);
    SageMallConnectionDlg settingDialog(connectionChecker, requestPool, orderPlaceSetting(false));

    QVERIFY(plainDialog.findChildren<SageOrderPlacePanel*>().isEmpty());
    QVERIFY(plainDialog.findChildren<SageSurface*>().isEmpty());
    QVERIFY(!labelTexts(plainDialog).contains(QStringLiteral("주문 경로")));
    QVERIFY(!plainDialog.orderPlaces().has_value());
    const SageOrderPlacePanel* panel = settingDialog.findChild<SageOrderPlacePanel*>();
    QVERIFY(panel != nullptr);
    const QStringList texts = labelTexts(settingDialog);
    QVERIFY(texts.contains(QStringLiteral("주문 경로")));
    QVERIFY(texts.contains(QStringLiteral("창을 닫으면 받아 둔 CAFE24 매출을 지우고 새 기준으로 다시 받습니다")));
    QVERIFY(settingDialog.orderPlaces() == panel->orderPlaces());
    QCOMPARE(plainDialog.size(), plainDialog.minimumSize());
    QCOMPARE(plainDialog.size(), plainDialog.maximumSize());
    QCOMPARE(settingDialog.size(), settingDialog.maximumSize());
    QCOMPARE(settingDialog.width(), plainDialog.width());
    QVERIFY(settingDialog.height() > plainDialog.height());
}

void SageMallConnectionDlgTest::heightFollowsReloadHintOfOrderPlacePanel()
{
    const SageTestAuthorizationConnectionChecker connectionChecker;
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, orderPlaceSetting(true));
    dialog.show();
    const int closedHeight = dialog.height();

    checkBox(dialog, QStringLiteral("스마트스토어"))->click();

    QCOMPARE(dialog.height(), closedHeight + 24);
    QCOMPARE(dialog.size(), dialog.minimumSize());
    QCOMPARE(dialog.size(), dialog.maximumSize());

    checkBox(dialog, QStringLiteral("스마트스토어"))->click();

    QCOMPARE(dialog.height(), closedHeight);
    QCOMPARE(dialog.size(), dialog.maximumSize());
    dialog.reject();
}

void SageMallConnectionDlgTest::orderPlacesFollowChecksHoweverClosed_data()
{
    QTest::addColumn<QString>("closeWay");

    QTest::newRow("close button") << QStringLiteral("close button");
    QTest::newRow("caption close") << QStringLiteral("caption close");
    QTest::newRow("escape") << QStringLiteral("escape");
}

void SageMallConnectionDlgTest::orderPlacesFollowChecksHoweverClosed()
{
    QFETCH(QString, closeWay);
    const SageTestAuthorizationConnectionChecker connectionChecker;
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, orderPlaceSetting(true));
    dialog.show();
    checkBox(dialog, QStringLiteral("쿠팡"))->click();
    checkBox(dialog, QStringLiteral("그 밖의 마켓"))->click();

    if (closeWay == QStringLiteral("close button")) {
        button(dialog, QStringLiteral("닫기"))->click();
    } else if (closeWay == QStringLiteral("caption close")) {
        dialog.findChild<SageDialogCaptionBar*>()->findChild<QToolButton*>()->click();
    } else {
        QTest::keyClick(&dialog, Qt::Key_Escape);
    }

    QVERIFY(dialog.isHidden());
    QCOMPARE(dialog.result(), static_cast<int>(QDialog::Rejected));
    const std::optional<SageCafe24OrderPlaces> places = dialog.orderPlaces();
    QVERIFY(places.has_value());
    QCOMPARE(places->m_isSmartstoreIncluded, false);
    QCOMPARE(places->m_isCoupangIncluded, true);
    QCOMPARE(places->m_isOtherMarketIncluded, false);
}

void SageMallConnectionDlgTest::orderPlaceDividerSpansContentWithGridColor()
{
    const SageTestAuthorizationConnectionChecker connectionChecker;
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, orderPlaceSetting(false));
    dialog.show();
    const QFrame* divider = nullptr;
    const QList<QFrame*> frames = dialog.findChildren<QFrame*>();
    for (const QFrame* frame : frames) {
        if (frame->frameShape() == QFrame::HLine) {
            QVERIFY(divider == nullptr);
            divider = frame;
        }
    }
    QVERIFY(divider != nullptr);
    const SageSurface* surface = dialog.findChild<SageSurface*>();
    QVERIFY(surface != nullptr);
    const QWidget* content = surface->parentWidget();
    const QRect dividerRect(divider->mapTo(content, QPoint(0, 0)), divider->size());

    QCOMPARE(dividerRect.height(), 1);
    QCOMPARE(dividerRect.left(), 16);
    QCOMPARE(dividerRect.right(), content->width() - 16 - 1);
    const QImage image = dialog.grab().toImage();
    const QPoint center = divider->mapTo(&dialog, divider->rect().center());
    QCOMPARE(QColor(image.pixel(center * image.devicePixelRatio())), QColor(237, 232, 224));
}

QTEST_MAIN(SageMallConnectionDlgTest)

#include "SageMallConnectionDlgTest.moc"

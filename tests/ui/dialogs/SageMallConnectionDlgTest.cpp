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
#include "ui/widgets/SageLabel.h"
#include "ui/widgets/SageLineEdit.h"
#include "ui/widgets/SageSurface.h"
#include "ui/widgets/SageWrappedText.h"

#include <QApplication>
#include <QColor>
#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDeadlineTimer>
#include <QDialog>
#include <QFrame>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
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
#include <QTime>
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

    SageMallSavedConnectionDto savedConnection() const override
    {
        return {};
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

    SageMallSavedConnectionDto savedConnection() const override
    {
        return {};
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

    SageMallSavedConnectionDto savedConnection() const override
    {
        return {};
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

    SageMallSavedConnectionDto savedConnection() const override
    {
        return {};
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

class SageTestSavedConnectionChecker final : public ISageMallConnectionChecker
{
public:
    explicit SageTestSavedConnectionChecker(const SageMallSavedConnectionDto& savedConnection)
        : m_savedConnection(savedConnection)
    {
    }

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
        return {{QStringLiteral("쇼핑몰 ID"), false, false, true},
                {QStringLiteral("Client ID"), false, false, true},
                {QStringLiteral("Client Secret"), true, false, true},
                {QStringLiteral("Redirect URI"), false},
                {QStringLiteral("인증 코드"), false, true}};
    }

    bool hasAuthorizationStep() const override
    {
        return true;
    }

    SageMallSavedConnectionDto savedConnection() const override
    {
        const QMutexLocker locker(&m_mutex);
        if (m_checkCount > 0 && m_savedConnectionAfterCheck.has_value()) {
            return m_savedConnectionAfterCheck.value();
        }
        return m_savedConnection;
    }

    void setSavedConnectionAfterCheck(const SageMallSavedConnectionDto& savedConnection)
    {
        const QMutexLocker locker(&m_mutex);
        m_savedConnectionAfterCheck = savedConnection;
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
        Q_UNUSED(isCanceled)
        const QMutexLocker locker(&m_mutex);
        m_checkValues = values;
        ++m_checkCount;
        if (m_isConnected) {
            outProbeFile.m_fileName = QStringLiteral("mall-probe-cafe24-20261118-093000.txt");
            outProbeFile.m_isSaved = true;
            outCredentialsSave.m_isSaved = m_isCredentialsSaved;
            outCredentialsSave.m_error = m_isCredentialsSaved ? QString() : QStringLiteral("설정 파일 저장 실패");
            return true;
        }
        outError = QStringLiteral("확인 실패");
        return false;
    }

    void setConnected(bool isConnected)
    {
        const QMutexLocker locker(&m_mutex);
        m_isConnected = isConnected;
    }

    void setCredentialsSaved(bool isCredentialsSaved)
    {
        const QMutexLocker locker(&m_mutex);
        m_isCredentialsSaved = isCredentialsSaved;
    }

    QStringList authorizationValues() const
    {
        const QMutexLocker locker(&m_mutex);
        return m_authorizationValues;
    }

    QStringList checkValues() const
    {
        const QMutexLocker locker(&m_mutex);
        return m_checkValues;
    }

    int checkCount() const
    {
        const QMutexLocker locker(&m_mutex);
        return m_checkCount;
    }

private:
    SageMallSavedConnectionDto m_savedConnection{};
    std::optional<SageMallSavedConnectionDto> m_savedConnectionAfterCheck{};
    mutable QMutex m_mutex{};
    mutable QStringList m_authorizationValues{};
    mutable QStringList m_checkValues{};
    mutable int m_checkCount = 0;
    bool m_isConnected = false;
    bool m_isCredentialsSaved = true;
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
    void savedValuesFillFieldsAndSavedNote();
    void savedNoteWithoutCheckedTimeShowsOnlyFilledNote();
    void dialogWithoutSavedValuesHasNoSavedNote();
    void untouchedSavedSecretIsCheckedWithSavedValue();
    void typingInSavedSecretReplacesWholeValue();
    void erasingSavedSecretLeavesFieldEmpty();
    void validAuthorizationReplacesCodeRowAndChecksWithoutCode();
    void validAuthorizationWithoutDateShowsOnlyAuthorized();
    void reauthorizeShowsCodeRowInSamePlaceAndFocusesCode();
    void expiredAuthorizationOpensCodeRowWithExpiredHint();
    void changedKeyOpensCodeRowWithKeysChangedHint();
    void typingInSavedSecretKeyOpensCodeRow();
    void authorizationTreatsSavedSecretAsFilled();
    void hintKeepsDialogWidthWithOrderPlaceSection();
    void expiredRejectionOpensCodeRowWithoutErrorDialog();
    void otherCheckFailureShowsErrorDialog();
    void expandedRowWithEmptyCodeChecksWithSavedAuthorization();
    void expiredAuthorizationNeedsCodeEvenWithSameKeys();
    void successRedrawsSavedAuthorizationAndSecret();
    void firstSuccessShowsSavedNote();
    void successWithoutSavedCredentialsKeepsEnteredValues();

private:
    static SageWrappedText* hintText(QWidget& dialog);
    static void assertHintFitsDialog(QWidget& dialog, const char* caseName);
    static SageMallSavedConnectionDto savedConnection(SageMallAuthorizationState authorizationState,
                                                      const std::optional<QDateTime>& authorizationExpiresAt);
    static SageLabel* label(QWidget& dialog, const QString& text);
    static SageLineEdit* edit(QWidget& dialog, int fieldIndex);
    static QStringList checkedValues(SageMallConnectionDlg& dialog, QThreadPool& requestPool,
                                     const SageTestSavedConnectionChecker& connectionChecker);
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

SageMallSavedConnectionDto
SageMallConnectionDlgTest::savedConnection(SageMallAuthorizationState authorizationState,
                                           const std::optional<QDateTime>& authorizationExpiresAt)
{
    SageMallSavedConnectionDto saved;
    saved.m_fields = {{QStringLiteral("myshop"), true},
                      {QStringLiteral("client-1"), true},
                      {QString(), true},
                      {QStringLiteral("https://example.com/cb"), true},
                      {QString(), false}};
    saved.m_checkedAt = QDateTime(QDate(2026, 11, 16), QTime(17, 3), kstTimeZone());
    saved.m_authorizationState = authorizationState;
    saved.m_authorizationExpiresAt = authorizationExpiresAt;
    return saved;
}

SageLabel* SageMallConnectionDlgTest::label(QWidget& dialog, const QString& text)
{
    const QList<SageLabel*> labels = dialog.findChildren<SageLabel*>();
    for (SageLabel* candidate : labels) {
        if (candidate->text() == text) {
            return candidate;
        }
    }
    return nullptr;
}

SageLineEdit* SageMallConnectionDlgTest::edit(QWidget& dialog, int fieldIndex)
{
    return dialog.findChildren<SageLineEdit*>().at(fieldIndex);
}

QStringList SageMallConnectionDlgTest::checkedValues(SageMallConnectionDlg& dialog, QThreadPool& requestPool,
                                                     const SageTestSavedConnectionChecker& connectionChecker)
{
    const SageTestModalDriver driver([](QDialog& modal) { modal.reject(); });
    button(dialog, QStringLiteral("연결 확인"))->click();
    if (!requestPool.waitForDone(5000) || connectionChecker.checkCount() == 0 ||
        !QTest::qWaitFor([&driver]() { return !driver.titles().isEmpty(); }, 5000)) {
        return {};
    }
    return connectionChecker.checkValues();
}

void SageMallConnectionDlgTest::savedValuesFillFieldsAndSavedNote()
{
    const SageTestSavedConnectionChecker connectionChecker(
        savedConnection(SageMallAuthorizationState::None, std::nullopt));
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();

    QCOMPARE(edit(dialog, 0)->text(), QStringLiteral("myshop"));
    QCOMPARE(edit(dialog, 1)->text(), QStringLiteral("client-1"));
    QCOMPARE(edit(dialog, 2)->text(), QStringLiteral("••••••••"));
    QCOMPARE(edit(dialog, 2)->echoMode(), QLineEdit::Password);
    QCOMPARE(edit(dialog, 3)->text(), QStringLiteral("https://example.com/cb"));
    QVERIFY(edit(dialog, 4)->text().isEmpty());
    QVERIFY(edit(dialog, 4)->isVisible());
    SageLabel* savedNote = label(dialog, QStringLiteral("저장된 연동 정보로 채웠습니다 · 마지막 확인 11.16 17:03"));
    QVERIFY(savedNote != nullptr);
    QCOMPARE(savedNote->variant(), SageLabel::SageLabelVariant::SecondaryCaption);
    QCOMPARE(savedNote->height(), 20);
    QCOMPARE(edit(dialog, 0)->mapTo(&dialog, QPoint()).y() - savedNote->mapTo(&dialog, QPoint()).y(), 20 + 12);
    QCOMPARE(savedNote->mapTo(&dialog, QPoint()).x(),
             label(dialog, QStringLiteral("쇼핑몰 ID"))->mapTo(&dialog, QPoint()).x());
    QCOMPARE(hintText(dialog)->text(),
             QStringLiteral("인증 후 이동된 주소를 인증 코드 칸에 붙여 넣고 1분 안에 연결 확인을 누르세요."));
    QVERIFY(hintText(dialog)->isVisible());
    QVERIFY(button(dialog, QStringLiteral("브라우저에서 인증"))->isVisible());
    QVERIFY(!button(dialog, QStringLiteral("다시 인증"))->isVisible());
    dialog.reject();
}

void SageMallConnectionDlgTest::savedNoteWithoutCheckedTimeShowsOnlyFilledNote()
{
    SageMallSavedConnectionDto saved = savedConnection(SageMallAuthorizationState::None, std::nullopt);
    saved.m_checkedAt.reset();
    const SageTestSavedConnectionChecker connectionChecker(saved);
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);

    QVERIFY(label(dialog, QStringLiteral("저장된 연동 정보로 채웠습니다")) != nullptr);
}

void SageMallConnectionDlgTest::dialogWithoutSavedValuesHasNoSavedNote()
{
    const SageTestSavedConnectionChecker connectionChecker{SageMallSavedConnectionDto{}};
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();

    const QList<SageLineEdit*> fieldEdits = dialog.findChildren<SageLineEdit*>();
    for (const SageLineEdit* fieldEdit : fieldEdits) {
        QVERIFY(fieldEdit->text().isEmpty());
        QVERIFY(fieldEdit->isVisible());
    }
    const QList<SageLabel*> labels = dialog.findChildren<SageLabel*>();
    for (const SageLabel* candidate : labels) {
        QVERIFY(!candidate->text().startsWith(QStringLiteral("저장된 연동 정보")) || !candidate->isVisible());
    }
    QVERIFY(!button(dialog, QStringLiteral("다시 인증"))->isVisible());
    dialog.reject();
}

void SageMallConnectionDlgTest::untouchedSavedSecretIsCheckedWithSavedValue()
{
    const SageTestSavedConnectionChecker connectionChecker(
        savedConnection(SageMallAuthorizationState::None, std::nullopt));
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();
    edit(dialog, 4)->setText(QStringLiteral("code-1"));

    QCOMPARE(checkedValues(dialog, requestPool, connectionChecker),
             QStringList({QStringLiteral("myshop"), QStringLiteral("client-1"), QString(),
                          QStringLiteral("https://example.com/cb"), QStringLiteral("code-1")}));
    dialog.reject();
}

void SageMallConnectionDlgTest::typingInSavedSecretReplacesWholeValue()
{
    const SageTestSavedConnectionChecker connectionChecker(
        savedConnection(SageMallAuthorizationState::None, std::nullopt));
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();
    edit(dialog, 4)->setText(QStringLiteral("code-1"));

    QTest::keyClicks(edit(dialog, 2), QStringLiteral("new"));

    QCOMPARE(edit(dialog, 2)->text(), QStringLiteral("new"));
    QCOMPARE(checkedValues(dialog, requestPool, connectionChecker).at(2), QStringLiteral("new"));
    dialog.reject();
}

void SageMallConnectionDlgTest::erasingSavedSecretLeavesFieldEmpty()
{
    const SageTestSavedConnectionChecker connectionChecker(
        savedConnection(SageMallAuthorizationState::None, std::nullopt));
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();
    edit(dialog, 4)->setText(QStringLiteral("code-1"));

    QTest::keyClick(edit(dialog, 2), Qt::Key_Backspace);
    button(dialog, QStringLiteral("연결 확인"))->click();

    QVERIFY(edit(dialog, 2)->text().isEmpty());
    QCOMPARE(dialog.findChild<SageInlineMessage*>()->message(), QStringLiteral("모든 칸을 입력하세요."));
    QVERIFY(requestPool.waitForDone(5000));
    QCOMPARE(connectionChecker.checkCount(), 0);
    dialog.reject();
}

void SageMallConnectionDlgTest::validAuthorizationReplacesCodeRowAndChecksWithoutCode()
{
    const SageTestSavedConnectionChecker connectionChecker(savedConnection(
        SageMallAuthorizationState::Valid, QDateTime(QDate(2099, 11, 30), QTime(12, 0), kstTimeZone())));
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();

    SageLabel* status = label(dialog, QStringLiteral("인증됨 · 11.30까지 유효"));
    QVERIFY(status != nullptr);
    QVERIFY(status->isVisible());
    QCOMPARE(status->variant(), SageLabel::SageLabelVariant::MutedCaption);
    QVERIFY(label(dialog, QStringLiteral("인증"))->isVisible());
    QVERIFY(!label(dialog, QStringLiteral("인증 코드"))->isVisible());
    QVERIFY(!edit(dialog, 4)->isVisible());
    QVERIFY(!button(dialog, QStringLiteral("브라우저에서 인증"))->isVisible());
    SageButton* reauthorizeButton = button(dialog, QStringLiteral("다시 인증"));
    QVERIFY(reauthorizeButton->isVisible());
    QCOMPARE(reauthorizeButton->variant(), SageButton::SageButtonVariant::Ghost);
    QCOMPARE(reauthorizeButton->mapTo(&dialog, QPoint(reauthorizeButton->width(), 0)).x(),
             edit(dialog, 3)->mapTo(&dialog, QPoint(edit(dialog, 3)->width(), 0)).x());
    QVERIFY(!hintText(dialog)->isVisible());

    QCOMPARE(checkedValues(dialog, requestPool, connectionChecker),
             QStringList({QStringLiteral("myshop"), QStringLiteral("client-1"), QString(),
                          QStringLiteral("https://example.com/cb"), QString()}));
    dialog.reject();
}

void SageMallConnectionDlgTest::validAuthorizationWithoutDateShowsOnlyAuthorized()
{
    const SageTestSavedConnectionChecker connectionChecker(
        savedConnection(SageMallAuthorizationState::Valid, std::nullopt));
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);

    QVERIFY(label(dialog, QStringLiteral("인증됨")) != nullptr);
}

void SageMallConnectionDlgTest::reauthorizeShowsCodeRowInSamePlaceAndFocusesCode()
{
    const SageTestSavedConnectionChecker connectionChecker(savedConnection(
        SageMallAuthorizationState::Valid, QDateTime(QDate(2099, 11, 30), QTime(12, 0), kstTimeZone())));
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();
    SageButton* reauthorizeButton = button(dialog, QStringLiteral("다시 인증"));
    const int statusRowY = reauthorizeButton->parentWidget()->mapTo(&dialog, QPoint()).y();
    const int redirectEditY = edit(dialog, 3)->mapTo(&dialog, QPoint()).y();
    const int collapsedHeight = dialog.height();

    reauthorizeButton->click();

    QVERIFY(edit(dialog, 4)->isVisible());
    QVERIFY(label(dialog, QStringLiteral("인증 코드"))->isVisible());
    QVERIFY(!label(dialog, QStringLiteral("인증"))->isVisible());
    QVERIFY(!reauthorizeButton->isVisible());
    QVERIFY(button(dialog, QStringLiteral("브라우저에서 인증"))->isVisible());
    QVERIFY(hintText(dialog)->isVisible());
    QCOMPARE(hintText(dialog)->text(),
             QStringLiteral("인증 후 이동된 주소를 인증 코드 칸에 붙여 넣고 1분 안에 연결 확인을 누르세요."));
    QVERIFY(dialog.focusWidget() == edit(dialog, 4));
    QCOMPARE(edit(dialog, 4)->mapTo(&dialog, QPoint()).y(), statusRowY);
    QCOMPARE(edit(dialog, 3)->mapTo(&dialog, QPoint()).y(), redirectEditY);
    QCOMPARE(dialog.height(), collapsedHeight + hintText(dialog)->height());
    QCOMPARE(dialog.width(), 480);
    dialog.reject();
}

void SageMallConnectionDlgTest::expiredAuthorizationOpensCodeRowWithExpiredHint()
{
    const SageTestSavedConnectionChecker connectionChecker(savedConnection(
        SageMallAuthorizationState::Expired, QDateTime(QDate(2020, 11, 30), QTime(12, 0), kstTimeZone())));
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();

    QVERIFY(edit(dialog, 4)->isVisible());
    QVERIFY(button(dialog, QStringLiteral("브라우저에서 인증"))->isVisible());
    QVERIFY(!button(dialog, QStringLiteral("다시 인증"))->isVisible());
    SageWrappedText* hint = hintText(dialog);
    QCOMPARE(hint->text(), QStringLiteral("저장된 인증이 만료되었습니다(11.30). 「브라우저에서 인증」을 눌러 받은 "
                                          "주소를 인증 코드 칸에 붙여 넣고 1분 안에 「연결 확인」을 누르세요."));
    QVERIFY(hint->isVisible());
    QCOMPARE(hint->variant(), SageWrappedText::SageWrappedTextVariant::Hint);
    assertHintFitsDialog(dialog, "expired");
    dialog.reject();
}

void SageMallConnectionDlgTest::changedKeyOpensCodeRowWithKeysChangedHint()
{
    const SageTestSavedConnectionChecker connectionChecker(savedConnection(
        SageMallAuthorizationState::Valid, QDateTime(QDate(2099, 11, 30), QTime(12, 0), kstTimeZone())));
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();

    QTest::keyClicks(edit(dialog, 0), QStringLiteral("2"));

    QVERIFY(edit(dialog, 4)->isVisible());
    QVERIFY(!button(dialog, QStringLiteral("다시 인증"))->isVisible());
    SageWrappedText* hint = hintText(dialog);
    QCOMPARE(hint->text(), QStringLiteral("쇼핑몰 ID · Client ID · Client Secret이 바뀌어 다시 인증해야 합니다. "
                                          "「브라우저에서 인증」을 눌러 받은 주소를 인증 코드 칸에 붙여 넣고 "
                                          "1분 안에 「연결 확인」을 누르세요."));
    QVERIFY(hint->isVisible());
    assertHintFitsDialog(dialog, "keys changed");
    button(dialog, QStringLiteral("연결 확인"))->click();
    QCOMPARE(dialog.findChild<SageInlineMessage*>()->message(), QStringLiteral("모든 칸을 입력하세요."));
    dialog.reject();
}

void SageMallConnectionDlgTest::typingInSavedSecretKeyOpensCodeRow()
{
    const SageTestSavedConnectionChecker connectionChecker(savedConnection(
        SageMallAuthorizationState::Valid, QDateTime(QDate(2099, 11, 30), QTime(12, 0), kstTimeZone())));
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();

    QTest::keyClicks(edit(dialog, 2), QStringLiteral("x"));

    QVERIFY(edit(dialog, 4)->isVisible());
    QVERIFY(!button(dialog, QStringLiteral("다시 인증"))->isVisible());
    dialog.reject();
}

void SageMallConnectionDlgTest::authorizationTreatsSavedSecretAsFilled()
{
    const SageTestSavedConnectionChecker connectionChecker(savedConnection(
        SageMallAuthorizationState::Expired, QDateTime(QDate(2020, 11, 30), QTime(12, 0), kstTimeZone())));
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();

    button(dialog, QStringLiteral("브라우저에서 인증"))->click();

    QCOMPARE(connectionChecker.authorizationValues(),
             QStringList({QStringLiteral("myshop"), QStringLiteral("client-1"), QString(),
                          QStringLiteral("https://example.com/cb"), QString()}));
    QCOMPARE(dialog.findChild<SageInlineMessage*>()->message(), QStringLiteral("인증 주소를 만들 수 없습니다."));
    dialog.reject();
}

SageWrappedText* SageMallConnectionDlgTest::hintText(QWidget& dialog)
{
    return dialog.findChild<SageWrappedText*>();
}

void SageMallConnectionDlgTest::assertHintFitsDialog(QWidget& dialog, const char* caseName)
{
    const SageWrappedText* hint = hintText(dialog);
    const qsizetype lineCount = hint->lines(hint->width()).size();
    qInfo("%s hint lines: %d", caseName, static_cast<int>(lineCount));
    QVERIFY(lineCount <= 3);
    QCOMPARE(hint->height(), static_cast<int>(lineCount) * 18 + 6);
    QCOMPARE(dialog.width(), 480);
}

void SageMallConnectionDlgTest::hintKeepsDialogWidthWithOrderPlaceSection()
{
    const SageTestSavedConnectionChecker noAuthorizationChecker(
        savedConnection(SageMallAuthorizationState::None, std::nullopt));
    const SageTestSavedConnectionChecker expiredChecker(savedConnection(
        SageMallAuthorizationState::Expired, QDateTime(QDate(2020, 11, 30), QTime(12, 0), kstTimeZone())));
    QThreadPool requestPool;
    SageMallConnectionDlg noAuthorizationDialog(noAuthorizationChecker, requestPool, orderPlaceSetting(true));
    SageMallConnectionDlg expiredDialog(expiredChecker, requestPool, orderPlaceSetting(true));
    noAuthorizationDialog.show();
    expiredDialog.show();

    assertHintFitsDialog(noAuthorizationDialog, "authorization hint");
    assertHintFitsDialog(expiredDialog, "expired with order places");
    QVERIFY(hintText(expiredDialog)->height() > 24);
    noAuthorizationDialog.reject();
    expiredDialog.reject();
}

void SageMallConnectionDlgTest::expiredRejectionOpensCodeRowWithoutErrorDialog()
{
    SageTestSavedConnectionChecker connectionChecker(savedConnection(
        SageMallAuthorizationState::Valid, QDateTime(QDate(2099, 11, 30), QTime(12, 0), kstTimeZone())));
    connectionChecker.setSavedConnectionAfterCheck(savedConnection(SageMallAuthorizationState::Expired, std::nullopt));
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    const SageTestModalDriver driver([](QDialog& modal) { modal.reject(); });
    dialog.show();
    SageButton* checkButton = button(dialog, QStringLiteral("연결 확인"));

    checkButton->click();
    QVERIFY(requestPool.waitForDone(5000));
    QTRY_VERIFY(checkButton->isEnabled());
    QCoreApplication::processEvents();

    QVERIFY(driver.titles().isEmpty());
    QVERIFY(edit(dialog, 4)->isVisible());
    QVERIFY(!button(dialog, QStringLiteral("다시 인증"))->isVisible());
    QCOMPARE(hintText(dialog)->text(),
             QStringLiteral("저장된 인증이 만료되었습니다. 「브라우저에서 인증」을 눌러 받은 주소를 인증 코드 칸에 "
                            "붙여 넣고 1분 안에 「연결 확인」을 누르세요."));
    QVERIFY(dialog.focusWidget() == button(dialog, QStringLiteral("브라우저에서 인증")));
    assertHintFitsDialog(dialog, "expired without date");
    dialog.reject();
}

void SageMallConnectionDlgTest::otherCheckFailureShowsErrorDialog()
{
    const SageTestSavedConnectionChecker connectionChecker(savedConnection(
        SageMallAuthorizationState::Valid, QDateTime(QDate(2099, 11, 30), QTime(12, 0), kstTimeZone())));
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();

    QVERIFY(!checkedValues(dialog, requestPool, connectionChecker).isEmpty());

    QVERIFY(!edit(dialog, 4)->isVisible());
    QVERIFY(button(dialog, QStringLiteral("다시 인증"))->isVisible());
    dialog.reject();
}

void SageMallConnectionDlgTest::expandedRowWithEmptyCodeChecksWithSavedAuthorization()
{
    const SageTestSavedConnectionChecker connectionChecker(savedConnection(
        SageMallAuthorizationState::Valid, QDateTime(QDate(2099, 11, 30), QTime(12, 0), kstTimeZone())));
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();
    button(dialog, QStringLiteral("다시 인증"))->click();

    QCOMPARE(checkedValues(dialog, requestPool, connectionChecker),
             QStringList({QStringLiteral("myshop"), QStringLiteral("client-1"), QString(),
                          QStringLiteral("https://example.com/cb"), QString()}));
    dialog.reject();
}

void SageMallConnectionDlgTest::expiredAuthorizationNeedsCodeEvenWithSameKeys()
{
    const SageTestSavedConnectionChecker connectionChecker(savedConnection(
        SageMallAuthorizationState::Expired, QDateTime(QDate(2020, 11, 30), QTime(12, 0), kstTimeZone())));
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();

    button(dialog, QStringLiteral("연결 확인"))->click();

    QCOMPARE(dialog.findChild<SageInlineMessage*>()->message(), QStringLiteral("모든 칸을 입력하세요."));
    QVERIFY(requestPool.waitForDone(5000));
    QCOMPARE(connectionChecker.checkCount(), 0);
    dialog.reject();
}

void SageMallConnectionDlgTest::successRedrawsSavedAuthorizationAndSecret()
{
    SageTestSavedConnectionChecker connectionChecker(savedConnection(
        SageMallAuthorizationState::Expired, QDateTime(QDate(2020, 11, 30), QTime(12, 0), kstTimeZone())));
    SageMallSavedConnectionDto savedAfterCheck =
        savedConnection(SageMallAuthorizationState::Valid, QDateTime(QDate(2099, 11, 30), QTime(12, 0), kstTimeZone()));
    savedAfterCheck.m_checkedAt = QDateTime(QDate(2026, 11, 18), QTime(9, 30), kstTimeZone());
    connectionChecker.setSavedConnectionAfterCheck(savedAfterCheck);
    connectionChecker.setConnected(true);
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();
    QTest::keyClicks(edit(dialog, 2), QStringLiteral("new"));
    edit(dialog, 4)->setText(QStringLiteral("code-1"));

    QCOMPARE(checkedValues(dialog, requestPool, connectionChecker).at(2), QStringLiteral("new"));

    QVERIFY(label(dialog, QStringLiteral("인증됨 · 11.30까지 유효"))->isVisible());
    QVERIFY(button(dialog, QStringLiteral("다시 인증"))->isVisible());
    QVERIFY(!edit(dialog, 4)->isVisible());
    QVERIFY(edit(dialog, 4)->text().isEmpty());
    QVERIFY(!hintText(dialog)->isVisible());
    QCOMPARE(edit(dialog, 2)->text(), QStringLiteral("••••••••"));
    QVERIFY(label(dialog, QStringLiteral("저장된 연동 정보로 채웠습니다 · 마지막 확인 11.18 09:30"))->isVisible());
    QCOMPARE(dialog.width(), 480);
    dialog.reject();
}

void SageMallConnectionDlgTest::firstSuccessShowsSavedNote()
{
    SageTestSavedConnectionChecker connectionChecker{SageMallSavedConnectionDto{}};
    connectionChecker.setSavedConnectionAfterCheck(savedConnection(SageMallAuthorizationState::None, std::nullopt));
    connectionChecker.setConnected(true);
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();
    edit(dialog, 0)->setText(QStringLiteral("myshop"));
    edit(dialog, 1)->setText(QStringLiteral("client-1"));
    edit(dialog, 2)->setText(QStringLiteral("secret-1"));
    edit(dialog, 3)->setText(QStringLiteral("https://example.com/cb"));
    edit(dialog, 4)->setText(QStringLiteral("code-1"));
    const int firstEditY = edit(dialog, 0)->mapTo(&dialog, QPoint()).y();

    QVERIFY(!checkedValues(dialog, requestPool, connectionChecker).isEmpty());

    QVERIFY(label(dialog, QStringLiteral("저장된 연동 정보로 채웠습니다 · 마지막 확인 11.16 17:03"))->isVisible());
    QCOMPARE(edit(dialog, 0)->mapTo(&dialog, QPoint()).y(), firstEditY + 32);
    QCOMPARE(edit(dialog, 2)->text(), QStringLiteral("••••••••"));
    dialog.reject();
}

void SageMallConnectionDlgTest::successWithoutSavedCredentialsKeepsEnteredValues()
{
    SageTestSavedConnectionChecker connectionChecker(savedConnection(
        SageMallAuthorizationState::Expired, QDateTime(QDate(2020, 11, 30), QTime(12, 0), kstTimeZone())));
    connectionChecker.setSavedConnectionAfterCheck(savedConnection(
        SageMallAuthorizationState::Valid, QDateTime(QDate(2099, 11, 30), QTime(12, 0), kstTimeZone())));
    connectionChecker.setConnected(true);
    connectionChecker.setCredentialsSaved(false);
    QThreadPool requestPool;
    SageMallConnectionDlg dialog(connectionChecker, requestPool, std::nullopt);
    dialog.show();
    edit(dialog, 0)->setText(QStringLiteral("newshop"));
    QTest::keyClicks(edit(dialog, 2), QStringLiteral("new"));
    edit(dialog, 4)->setText(QStringLiteral("code-1"));

    QVERIFY(!checkedValues(dialog, requestPool, connectionChecker).isEmpty());

    QCOMPARE(edit(dialog, 0)->text(), QStringLiteral("newshop"));
    QCOMPARE(edit(dialog, 2)->text(), QStringLiteral("new"));
    QCOMPARE(edit(dialog, 4)->text(), QStringLiteral("code-1"));
    QVERIFY(edit(dialog, 4)->isVisible());
    QVERIFY(!button(dialog, QStringLiteral("다시 인증"))->isVisible());
    dialog.reject();
}

QTEST_MAIN(SageMallConnectionDlgTest)

#include "SageMallConnectionDlgTest.moc"

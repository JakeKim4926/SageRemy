#pragma once

#include "SageDefine.h"
#include "core/dashboard/ISageMallConnectionChecker.h"
#include "core/dashboard/SageCafe24OrderPlaceSettingDto.h"
#include "core/dashboard/SageCafe24OrderPlaces.h"
#include "ui/dialogs/SageFramelessDlg.h"

#include <QFutureWatcher>
#include <QList>
#include <QPromise>
#include <QString>
#include <QStringList>

#include <optional>

class QFrame;
class QGridLayout;
class QThreadPool;
class QWidget;
class SageButton;
class SageInlineMessage;
class SageLabel;
class SageLineEdit;
class SageOrderPlacePanel;
class SageSurface;
class SageWrappedText;

struct SageMallConnectionAttempt
{
    bool m_isConnected = false;
    QString m_error{};
    SageMallProbeFileDto m_probeFile{};
    SageMallCredentialsSaveDto m_credentialsSave{};
};

class SageMallConnectionDlg : public SageFramelessDlg
{
    Q_OBJECT

public:
    SageMallConnectionDlg(const ISageMallConnectionChecker& connectionChecker, QThreadPool& mallRequestPool,
                          const std::optional<SageCafe24OrderPlaceSettingDto>& orderPlaceSetting,
                          QWidget* parent = nullptr);

    std::optional<SageCafe24OrderPlaces> orderPlaces() const;

public slots:
    void done(int result) override;

private slots:
    void onAuthorizeButtonClicked();
    void onCheckButtonClicked();
    void onCheckWatcherFinished();
    void onOrderPlacePanelReloadHintVisibilityChanged();
    void onFieldEditTextEdited(int fieldIndex);
    void onReauthorizeButtonClicked();

private:
    enum class SageMallConnectionDlgGridColumn
    {
        Label,
        Edit
    };

    static void checkConnection(QPromise<SageMallConnectionAttempt>& promise,
                                const ISageMallConnectionChecker& connectionChecker, const QStringList& values);
    void createWidgets(const std::optional<SageCafe24OrderPlaceSettingDto>& orderPlaceSetting);
    void createSavedConnectionWidgets();
    void applySavedConnection();
    void reloadSavedConnection();
    void createLayout();
    int placeOrderPlaceRows(QGridLayout& layout, int firstRow);
    void placeAuthorizationStatusRow(QGridLayout& layout, int row);
    void connectSignals();
    QStringList fieldValues() const;
    bool hasEmptyField(const QStringList& values, bool isAuthorizationCodeSkipped) const;
    bool hasSavedField() const;
    bool hasAuthorizationKeysChanged() const;
    bool hasSavedAuthorization() const;
    bool canUseSavedAuthorization() const;
    bool showExpiredAuthorizationIfRejected();
    QString authorizationHint() const;
    void showAuthorizationState();
    void refitToContent(QWidget& changedWidget);
    void fitToContent();

private:
    const ISageMallConnectionChecker& m_connectionChecker;
    QThreadPool& m_mallRequestPool;
    SageMallSavedConnectionDto m_savedConnection{};
    QList<SageLabel*> m_fieldLabels{};
    QList<SageLineEdit*> m_fieldEdits{};
    QList<bool> m_keptSavedSecrets{};
    int m_authorizationCodeIndex = SAGE_INDEX_NONE;
    bool m_isAuthorizationExpanded = false;
    QWidget* m_savedNoteRow = nullptr;
    SageLabel* m_savedNoteLabel = nullptr;
    SageLabel* m_authorizationLabel = nullptr;
    QWidget* m_authorizationStatusRow = nullptr;
    SageLabel* m_authorizationStatusLabel = nullptr;
    SageButton* m_reauthorizeButton = nullptr;
    SageInlineMessage* m_errorMessage = nullptr;
    SageWrappedText* m_hintText = nullptr;
    QWidget* m_buttonRow = nullptr;
    SageButton* m_authorizeButton = nullptr;
    SageButton* m_checkButton = nullptr;
    SageButton* m_closeButton = nullptr;
    QFutureWatcher<SageMallConnectionAttempt>* m_checkWatcher = nullptr;
    SageSurface* m_orderPlaceDividerSurface = nullptr;
    QFrame* m_orderPlaceDivider = nullptr;
    SageLabel* m_orderPlaceLabel = nullptr;
    SageOrderPlacePanel* m_orderPlacePanel = nullptr;
};

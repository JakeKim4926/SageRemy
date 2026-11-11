#pragma once

#include "core/dashboard/ISageMallConnectionChecker.h"
#include "ui/dialogs/SageFramelessDlg.h"

#include <QFutureWatcher>
#include <QList>
#include <QString>
#include <QStringList>

class QWidget;
class SageButton;
class SageInlineMessage;
class SageLabel;
class SageLineEdit;

struct SageMallConnectionAttempt
{
    bool m_isConnected = false;
    QString m_error{};
    SageMallProbeFileDto m_probeFile{};
};

class SageMallConnectionDlg : public SageFramelessDlg
{
    Q_OBJECT

public:
    explicit SageMallConnectionDlg(const ISageMallConnectionChecker& connectionChecker, QWidget* parent = nullptr);

private slots:
    void onAuthorizeButtonClicked();
    void onCheckButtonClicked();
    void onCheckWatcherFinished();

private:
    enum class SageMallConnectionDlgGridColumn
    {
        Label,
        Edit
    };

    void createWidgets();
    void createLayout();
    void connectSignals();
    QStringList fieldValues() const;

private:
    const ISageMallConnectionChecker& m_connectionChecker;
    QList<SageLabel*> m_fieldLabels{};
    QList<SageLineEdit*> m_fieldEdits{};
    SageInlineMessage* m_errorMessage = nullptr;
    SageLabel* m_hintLabel = nullptr;
    QWidget* m_buttonRow = nullptr;
    SageButton* m_authorizeButton = nullptr;
    SageButton* m_checkButton = nullptr;
    SageButton* m_closeButton = nullptr;
    QFutureWatcher<SageMallConnectionAttempt>* m_checkWatcher = nullptr;
};

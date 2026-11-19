#pragma once

#include "core/dashboard/SageDashboardDefine.h"
#include "core/dashboard/SageMallSalesStatusDto.h"
#include "ui/dialogs/SageFramelessDlg.h"

#include <QDateTime>
#include <QList>
#include <QString>

class QFrame;
class QTimer;
class QWidget;
class SageButton;
class SageElidedLabel;
class SageMallErrorDetailPanel;
class SageMallErrorList;
class SageSurface;

class SageMallErrorDetailDlg : public SageFramelessDlg
{
    Q_OBJECT

public:
    SageMallErrorDetailDlg(const QList<SageMallSalesStatusDto>& errorStatuses, SageMall selectedMall,
                           const QString& periodText, const QDateTime& syncTime, QWidget* parent = nullptr);

    SageMallErrorList& errorList();
    const SageMallErrorDetailPanel& detailPanel() const;
    SageButton& copyButton();
    SageButton& closeButton();

private slots:
    void onErrorListCurrentMallChanged(SageMall mall);
    void onCopyButtonClicked();
    void onCopiedFeedbackTimerTimeout();

private:
    void createWidgets();
    void createLayout();
    void connectSignals();
    void showErrorStatus(SageMall mall);
    static QString captionTitle(const QList<SageMallSalesStatusDto>& errorStatuses);

private:
    QList<SageMallSalesStatusDto> m_errorStatuses{};
    QString m_periodText{};
    QDateTime m_syncTime{};
    SageMallErrorList* m_errorList = nullptr;
    SageMallErrorDetailPanel* m_detailPanel = nullptr;
    SageSurface* m_footerDividerSurface = nullptr;
    QFrame* m_footerDivider = nullptr;
    QWidget* m_footerRow = nullptr;
    SageElidedLabel* m_hintLabel = nullptr;
    SageButton* m_copyButton = nullptr;
    SageButton* m_closeButton = nullptr;
    QTimer* m_copiedFeedbackTimer = nullptr;
};

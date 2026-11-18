#pragma once

#include "core/dashboard/SageMallSalesStatusDto.h"

#include <QString>
#include <QWidget>

class QGridLayout;
class QScrollArea;
class SageBadge;
class SageLabel;
class SageRawTextView;
class SageWrappedText;

class SageMallErrorDetailPanel : public QWidget
{
    Q_OBJECT

public:
    explicit SageMallErrorDetailPanel(QWidget* parent = nullptr);

    void showStatus(const SageMallSalesStatusDto& status);

    const SageLabel& mallNameLabel() const;
    const SageBadge& errorBadge() const;
    const SageLabel& occurredLabel() const;
    const SageWrappedText& causeText() const;
    const SageWrappedText& detailText() const;
    const SageWrappedText& requestText() const;
    const SageLabel& lastSuccessLabel() const;
    const SageRawTextView& serverResponseView() const;
    const QScrollArea& detailScrollArea() const;

private:
    enum class SageMallErrorDetailPanelGridRow
    {
        Cause,
        Detail,
        Request,
        LastSuccess
    };

    enum class SageMallErrorDetailPanelGridColumn
    {
        Label,
        Value
    };

    void createWidgets();
    void createLayout();
    SageLabel* addRowLabel(const QString& text, int lineHeight);
    static void placeRow(QGridLayout& layout, SageMallErrorDetailPanelGridRow row, QWidget& label, QWidget& value);
    static void setRowVisible(QWidget& label, QWidget& value, bool isVisible);

private:
    SageLabel* m_mallNameLabel = nullptr;
    SageBadge* m_errorBadge = nullptr;
    SageLabel* m_occurredLabel = nullptr;
    QScrollArea* m_detailScrollArea = nullptr;
    QWidget* m_detailContent = nullptr;
    SageLabel* m_causeTitleLabel = nullptr;
    SageWrappedText* m_causeText = nullptr;
    SageLabel* m_detailTitleLabel = nullptr;
    SageWrappedText* m_detailText = nullptr;
    SageLabel* m_requestTitleLabel = nullptr;
    SageWrappedText* m_requestText = nullptr;
    SageLabel* m_lastSuccessTitleLabel = nullptr;
    SageLabel* m_lastSuccessLabel = nullptr;
    SageLabel* m_serverTitleLabel = nullptr;
    SageRawTextView* m_serverResponseView = nullptr;
};

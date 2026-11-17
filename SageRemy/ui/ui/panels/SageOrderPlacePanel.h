#pragma once

#include "core/dashboard/SageCafe24OrderPlaceSettingDto.h"
#include "core/dashboard/SageCafe24OrderPlaces.h"

#include <QString>
#include <QWidget>

class QLabel;
class SageCheckBox;
class SageLabel;

class SageOrderPlacePanel : public QWidget
{
    Q_OBJECT

public:
    SageOrderPlacePanel(const SageCafe24OrderPlaceSettingDto& orderPlaceSetting, const QString& mallName,
                        QWidget* parent = nullptr);

    SageCafe24OrderPlaces orderPlaces() const;

signals:
    void reloadHintVisibilityChanged();

private slots:
    void onOrderPlaceCheckToggled();

private:
    void createWidgets(const QString& mallName);
    void createLayout();
    void connectSignals();

private:
    SageCafe24OrderPlaceSettingDto m_orderPlaceSetting{};
    QLabel* m_ownMallLabel = nullptr;
    SageLabel* m_ownMallNoteLabel = nullptr;
    SageLabel* m_marketPlusLabel = nullptr;
    SageCheckBox* m_smartstoreCheck = nullptr;
    SageLabel* m_smartstoreNoteLabel = nullptr;
    SageCheckBox* m_coupangCheck = nullptr;
    SageLabel* m_coupangNoteLabel = nullptr;
    SageCheckBox* m_otherMarketCheck = nullptr;
    SageLabel* m_otherMarketNoteLabel = nullptr;
    SageLabel* m_reloadHintLabel = nullptr;
};

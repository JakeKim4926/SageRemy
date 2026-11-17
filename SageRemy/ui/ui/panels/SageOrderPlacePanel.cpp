#include "ui/panels/SageOrderPlacePanel.h"

#include "SageDefine.h"
#include "core/dashboard/SageCafe24OrderPlaceSettingDto.h"
#include "core/dashboard/SageCafe24OrderPlaces.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/widgets/SageCheckBox.h"
#include "ui/widgets/SageLabel.h"

#include <QLabel>
#include <QString>
#include <QVBoxLayout>

SageOrderPlacePanel::SageOrderPlacePanel(const SageCafe24OrderPlaceSettingDto& orderPlaceSetting,
                                         const QString& mallName, QWidget* parent)
    : QWidget(parent)
    , m_orderPlaceSetting(orderPlaceSetting)
{
    createWidgets(mallName);
    createLayout();
    connectSignals();
}

SageCafe24OrderPlaces SageOrderPlacePanel::orderPlaces() const
{
    SageCafe24OrderPlaces places;
    places.m_isSmartstoreIncluded = m_smartstoreCheck->isChecked();
    places.m_isCoupangIncluded = m_coupangCheck->isChecked();
    places.m_isOtherMarketIncluded = m_otherMarketCheck->isChecked();
    return places;
}

void SageOrderPlacePanel::onOrderPlaceCheckToggled()
{
    const bool isReloadHintShown =
        m_orderPlaceSetting.m_hasFetchedSales && orderPlaces() != m_orderPlaceSetting.m_places;
    if (m_reloadHintLabel->isHidden() != isReloadHintShown) {
        return;
    }
    m_reloadHintLabel->setVisible(isReloadHintShown);
    emit reloadHintVisibilityChanged();
}

void SageOrderPlacePanel::createWidgets(const QString& mallName)
{
    m_ownMallLabel = new QLabel(SAGE_UI_MALL_CONNECT_ORDER_PLACE_OWN_MALL, this);
    m_ownMallLabel->setFixedHeight(SAGE_ORDER_PLACE_LEAD_HEIGHT);
    m_ownMallNoteLabel = new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption,
                                       SAGE_UI_MALL_CONNECT_ORDER_PLACE_OWN_MALL_NOTE, this);
    m_ownMallNoteLabel->setFixedHeight(SAGE_ORDER_PLACE_NOTE_HEIGHT);
    m_marketPlusLabel = new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption,
                                      SAGE_UI_MALL_CONNECT_ORDER_PLACE_MARKET_PLUS, this);
    m_marketPlusLabel->setFixedHeight(SAGE_ORDER_PLACE_NOTE_HEIGHT);

    m_smartstoreCheck =
        new SageCheckBox(SageCheckBox::SageCheckBoxVariant::List, SAGE_UI_MALL_CONNECT_ORDER_PLACE_SMARTSTORE, this);
    m_smartstoreCheck->setFixedHeight(SAGE_ORDER_PLACE_OPTION_HEIGHT);
    m_smartstoreCheck->setChecked(m_orderPlaceSetting.m_places.m_isSmartstoreIncluded);
    m_smartstoreNoteLabel =
        new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption,
                      m_orderPlaceSetting.m_isNaverLinked ? SAGE_UI_MALL_CONNECT_ORDER_PLACE_NAVER_LINKED_NOTE
                                                          : SAGE_UI_MALL_CONNECT_ORDER_PLACE_NAVER_UNLINKED_NOTE,
                      this);
    m_coupangCheck =
        new SageCheckBox(SageCheckBox::SageCheckBoxVariant::List, SAGE_UI_MALL_CONNECT_ORDER_PLACE_COUPANG, this);
    m_coupangCheck->setFixedHeight(SAGE_ORDER_PLACE_OPTION_HEIGHT);
    m_coupangCheck->setChecked(m_orderPlaceSetting.m_places.m_isCoupangIncluded);
    m_coupangNoteLabel =
        new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption,
                      m_orderPlaceSetting.m_isCoupangLinked ? SAGE_UI_MALL_CONNECT_ORDER_PLACE_COUPANG_LINKED_NOTE
                                                            : SAGE_UI_MALL_CONNECT_ORDER_PLACE_COUPANG_UNLINKED_NOTE,
                      this);
    m_otherMarketCheck =
        new SageCheckBox(SageCheckBox::SageCheckBoxVariant::List, SAGE_UI_MALL_CONNECT_ORDER_PLACE_OTHER_MARKET, this);
    m_otherMarketCheck->setFixedHeight(SAGE_ORDER_PLACE_OPTION_HEIGHT);
    m_otherMarketCheck->setChecked(m_orderPlaceSetting.m_places.m_isOtherMarketIncluded);
    m_otherMarketNoteLabel =
        new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption,
                      SAGE_UI_MALL_CONNECT_ORDER_PLACE_OTHER_MARKET_NOTE_FORMAT.arg(SAGE_UI_APP_TITLE), this);
    for (SageLabel* noteLabel : {m_smartstoreNoteLabel, m_coupangNoteLabel, m_otherMarketNoteLabel}) {
        noteLabel->setFixedHeight(SAGE_ORDER_PLACE_NOTE_HEIGHT);
        noteLabel->setContentsMargins(SAGE_ORDER_PLACE_NOTE_INDENT, SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN);
    }

    m_reloadHintLabel = new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption,
                                      SAGE_UI_MALL_CONNECT_ORDER_PLACE_RELOAD_HINT_FORMAT.arg(mallName), this);
    m_reloadHintLabel->setContentsMargins(SAGE_NO_MARGIN, SAGE_ORDER_PLACE_HINT_GAP, SAGE_NO_MARGIN, SAGE_NO_MARGIN);
    m_reloadHintLabel->setFixedHeight(SAGE_ORDER_PLACE_HINT_GAP + SAGE_ORDER_PLACE_NOTE_HEIGHT);
    m_reloadHintLabel->setVisible(false);
}

void SageOrderPlacePanel::createLayout()
{
    QVBoxLayout* panelLayout = new QVBoxLayout(this);
    panelLayout->setContentsMargins(SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN);
    panelLayout->setSpacing(SAGE_NO_MARGIN);
    panelLayout->addWidget(m_ownMallLabel);
    panelLayout->addWidget(m_ownMallNoteLabel);
    panelLayout->addSpacing(SAGE_ORDER_PLACE_GROUP_GAP);
    panelLayout->addWidget(m_marketPlusLabel);
    panelLayout->addSpacing(SAGE_ORDER_PLACE_TITLE_GAP);
    panelLayout->addWidget(m_smartstoreCheck);
    panelLayout->addWidget(m_smartstoreNoteLabel);
    panelLayout->addSpacing(SAGE_ORDER_PLACE_OPTION_GAP);
    panelLayout->addWidget(m_coupangCheck);
    panelLayout->addWidget(m_coupangNoteLabel);
    panelLayout->addSpacing(SAGE_ORDER_PLACE_OPTION_GAP);
    panelLayout->addWidget(m_otherMarketCheck);
    panelLayout->addWidget(m_otherMarketNoteLabel);
    panelLayout->addWidget(m_reloadHintLabel);
}

void SageOrderPlacePanel::connectSignals()
{
    for (SageCheckBox* check : {m_smartstoreCheck, m_coupangCheck, m_otherMarketCheck}) {
        connect(check, &SageCheckBox::toggled, this, &SageOrderPlacePanel::onOrderPlaceCheckToggled);
    }
}

#include "ui/dialogs/SageMallConnectionDlg.h"

#include "SageDefine.h"
#include "core/dashboard/ISageMallConnectionChecker.h"
#include "core/dashboard/SageCafe24OrderPlaceSettingDto.h"
#include "core/dashboard/SageCafe24OrderPlaces.h"
#include "core/dashboard/SageSalesFormatter.h"
#include "ui/dialogs/SageMessageBoxDlg.h"
#include "ui/panels/SageOrderPlacePanel.h"
#include "ui/style/SageDesignDefine.h"
#include "ui/widgets/SageButton.h"
#include "ui/widgets/SageInlineMessage.h"
#include "ui/widgets/SageLabel.h"
#include "ui/widgets/SageLineEdit.h"
#include "ui/widgets/SageSurface.h"

#include <QDesktopServices>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLayout>
#include <QLineEdit>
#include <QList>
#include <QPromise>
#include <QString>
#include <QThreadPool>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>
#include <QtConcurrentRun>

#include <optional>

SageMallConnectionDlg::SageMallConnectionDlg(const ISageMallConnectionChecker& connectionChecker,
                                             QThreadPool& mallRequestPool,
                                             const std::optional<SageCafe24OrderPlaceSettingDto>& orderPlaceSetting,
                                             QWidget* parent)
    : SageFramelessDlg(connectionChecker.title(), parent)
    , m_connectionChecker(connectionChecker)
    , m_mallRequestPool(mallRequestPool)
{
    createWidgets(orderPlaceSetting);
    createLayout();
    connectSignals();
    fitToContent();
}

std::optional<SageCafe24OrderPlaces> SageMallConnectionDlg::orderPlaces() const
{
    if (m_orderPlacePanel == nullptr) {
        return std::nullopt;
    }
    return m_orderPlacePanel->orderPlaces();
}

void SageMallConnectionDlg::done(int result)
{
    m_checkWatcher->cancel();
    SageFramelessDlg::done(result);
}

void SageMallConnectionDlg::onAuthorizeButtonClicked()
{
    m_errorMessage->clearMessage();
    const QStringList values = fieldValues();
    const QList<SageMallConnectionField> fields = m_connectionChecker.fields();
    for (int index = SAGE_FIRST_INDEX; index < values.size(); ++index) {
        if (!fields.at(index).m_isAuthorizationCode && values.at(index).isEmpty()) {
            m_errorMessage->setMessage(SAGE_UI_MALL_CONNECT_AUTH_EMPTY);
            return;
        }
    }
    QUrl authorizationUrl;
    QString error;
    if (!m_connectionChecker.authorizationUrl(values, authorizationUrl, error)) {
        m_errorMessage->setMessage(error);
        return;
    }
    if (!QDesktopServices::openUrl(authorizationUrl)) {
        m_errorMessage->setMessage(SAGE_UI_MALL_CONNECT_BROWSER_FAILED);
    }
}

void SageMallConnectionDlg::onCheckButtonClicked()
{
    m_errorMessage->clearMessage();
    const QStringList values = fieldValues();
    for (const QString& value : values) {
        if (value.isEmpty()) {
            m_errorMessage->setMessage(SAGE_UI_MALL_CONNECT_EMPTY);
            return;
        }
    }

    m_checkButton->setEnabled(false);
    const ISageMallConnectionChecker& connectionChecker = m_connectionChecker;
    m_checkWatcher->setFuture(QtConcurrent::run(
        &m_mallRequestPool, [&connectionChecker, values](QPromise<SageMallConnectionAttempt>& promise) {
            checkConnection(promise, connectionChecker, values);
        }));
}

void SageMallConnectionDlg::onCheckWatcherFinished()
{
    m_checkButton->setEnabled(true);
    if (!m_checkWatcher->future().isResultReadyAt(SAGE_FIRST_INDEX)) {
        return;
    }
    const SageMallConnectionAttempt attempt = m_checkWatcher->result();
    if (attempt.m_isConnected) {
        const SageMallProbeFileDto& probeFile = attempt.m_probeFile;
        const QString& messageFormat =
            probeFile.m_isSaved ? SAGE_UI_MALL_CONNECT_PROBE_SAVED : SAGE_UI_MALL_CONNECT_PROBE_SAVE_FAILED;
        const QString& probeDetail = probeFile.m_isSaved ? probeFile.m_fileName : probeFile.m_error;
        QString connectedMessage = messageFormat.arg(SAGE_UI_MALL_CONNECT_CONNECTED, probeDetail);
        const SageMallCredentialsSaveDto& credentialsSave = attempt.m_credentialsSave;
        if (!credentialsSave.m_isSaved) {
            connectedMessage += SAGE_UI_MESSAGE_PARAGRAPH_BREAK +
                                SAGE_UI_MALL_CONNECT_CREDENTIALS_SAVE_FAILED.arg(credentialsSave.m_error);
        }
        SageMessageBoxDlg connectedDialog(SageMessageIcon::Info, connectedMessage, this);
        connectedDialog.exec();
        return;
    }
    SageMessageBoxDlg errorDialog(SageMessageIcon::Error, attempt.m_error, this);
    errorDialog.exec();
}

void SageMallConnectionDlg::onOrderPlacePanelReloadHintVisibilityChanged()
{
    QWidget* layoutOwner = m_orderPlacePanel;
    while (layoutOwner != nullptr) {
        QLayout* ownerLayout = layoutOwner->layout();
        if (ownerLayout != nullptr) {
            ownerLayout->activate();
        }
        layoutOwner = layoutOwner == this ? nullptr : layoutOwner->parentWidget();
    }
    fitToContent();
}

void SageMallConnectionDlg::checkConnection(QPromise<SageMallConnectionAttempt>& promise,
                                            const ISageMallConnectionChecker& connectionChecker,
                                            const QStringList& values)
{
    SageMallConnectionAttempt attempt;
    attempt.m_isConnected = connectionChecker.check(
        values, [&promise]() { return promise.isCanceled(); }, attempt.m_probeFile, attempt.m_credentialsSave,
        attempt.m_error);
    if (promise.isCanceled()) {
        return;
    }
    promise.addResult(attempt);
}

void SageMallConnectionDlg::createWidgets(const std::optional<SageCafe24OrderPlaceSettingDto>& orderPlaceSetting)
{
    const QList<SageMallConnectionField> fields = m_connectionChecker.fields();
    for (const SageMallConnectionField& field : fields) {
        SageLabel* label = new SageLabel(SageLabel::SageLabelVariant::FormLabel, field.m_label, contentWidget());
        label->setMinimumWidth(SAGE_PASSWORD_DLG_LABEL_WIDTH);
        m_fieldLabels.append(label);
        SageLineEdit* edit = new SageLineEdit(contentWidget());
        if (field.m_isSecret) {
            edit->setEchoMode(QLineEdit::Password);
        }
        m_fieldEdits.append(edit);
    }

    m_errorMessage = new SageInlineMessage(SageInlineMessage::SageInlineMessageVariant::Error, contentWidget());
    m_hintLabel =
        new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption, SAGE_UI_MALL_CONNECT_AUTH_HINT, contentWidget());
    m_hintLabel->setFixedHeight(SAGE_INLINE_MSG_HEIGHT);
    m_hintLabel->setVisible(m_connectionChecker.hasAuthorizationStep());

    m_buttonRow = new QWidget(contentWidget());
    m_authorizeButton = new SageButton(SAGE_UI_MALL_CONNECT_AUTHORIZE, m_buttonRow);
    m_authorizeButton->setMinimumWidth(SAGE_LOGIN_DLG_BTN_WIDTH);
    m_authorizeButton->setVisible(m_connectionChecker.hasAuthorizationStep());
    m_checkButton = new SageButton(SAGE_UI_MALL_CONNECT_OK, m_buttonRow);
    m_checkButton->setVariant(SageButton::SageButtonVariant::Primary);
    m_checkButton->setMinimumWidth(SAGE_LOGIN_DLG_BTN_WIDTH);
    m_checkButton->setDefault(true);
    m_closeButton = new SageButton(SAGE_UI_MALL_CONNECT_CLOSE, m_buttonRow);
    m_closeButton->setMinimumWidth(SAGE_LOGIN_DLG_BTN_WIDTH);

    m_checkWatcher = new QFutureWatcher<SageMallConnectionAttempt>(this);

    if (!orderPlaceSetting.has_value()) {
        return;
    }
    m_orderPlaceDividerSurface = new SageSurface(SageSurface::SageSurfaceVariant::DialogBody, contentWidget());
    m_orderPlaceDivider = new QFrame(m_orderPlaceDividerSurface);
    m_orderPlaceDivider->setFrameShape(QFrame::HLine);
    m_orderPlaceDivider->setFixedHeight(SAGE_LIST_GRID_THICKNESS);
    m_orderPlaceLabel =
        new SageLabel(SageLabel::SageLabelVariant::FormLabel, SAGE_UI_MALL_CONNECT_ORDER_PLACE_LABEL, contentWidget());
    m_orderPlaceLabel->setMinimumWidth(SAGE_PASSWORD_DLG_LABEL_WIDTH);
    m_orderPlaceLabel->setFixedHeight(SAGE_ORDER_PLACE_LEAD_HEIGHT);
    m_orderPlacePanel = new SageOrderPlacePanel(
        *orderPlaceSetting, SageSalesFormatter::mallShortName(m_connectionChecker.mall()), contentWidget());
}

void SageMallConnectionDlg::createLayout()
{
    QGridLayout* layout = new QGridLayout(contentWidget());
    layout->setContentsMargins(SAGE_MARGIN, SAGE_MARGIN, SAGE_MARGIN, SAGE_MARGIN);
    layout->setHorizontalSpacing(SAGE_ROW_GAP);
    layout->setVerticalSpacing(SAGE_NO_MARGIN);
    const int labelColumn = static_cast<int>(SageMallConnectionDlgGridColumn::Label);
    const int editColumn = static_cast<int>(SageMallConnectionDlgGridColumn::Edit);
    const int columnCount = editColumn + SAGE_LAST_INDEX_OFFSET;
    int row = SAGE_FIRST_INDEX;
    for (int index = SAGE_FIRST_INDEX; index < m_fieldEdits.size(); ++index) {
        if (index > SAGE_FIRST_INDEX) {
            layout->setRowMinimumHeight(row++, SAGE_ROW_GAP);
        }
        layout->addWidget(m_fieldLabels.at(index), row, labelColumn);
        layout->addWidget(m_fieldEdits.at(index), row++, editColumn);
    }
    layout->addWidget(m_errorMessage, row++, editColumn);
    layout->addWidget(m_hintLabel, row++, editColumn);
    if (m_orderPlacePanel != nullptr) {
        row = placeOrderPlaceRows(*layout, row);
    }
    layout->setRowMinimumHeight(row++, SAGE_ROW_GAP);
    layout->addWidget(m_buttonRow, row, labelColumn, SAGE_GRID_SINGLE_ROW_SPAN, columnCount);
    layout->setColumnStretch(editColumn, SAGE_LAYOUT_STRETCH);

    QHBoxLayout* buttonLayout = new QHBoxLayout(m_buttonRow);
    buttonLayout->setContentsMargins(SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN);
    buttonLayout->setSpacing(SAGE_ROW_GAP);
    buttonLayout->addWidget(m_authorizeButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_checkButton);
    buttonLayout->addWidget(m_closeButton);
}

int SageMallConnectionDlg::placeOrderPlaceRows(QGridLayout& layout, int firstRow)
{
    const int labelColumn = static_cast<int>(SageMallConnectionDlgGridColumn::Label);
    const int editColumn = static_cast<int>(SageMallConnectionDlgGridColumn::Edit);
    const int columnCount = editColumn + SAGE_LAST_INDEX_OFFSET;
    int row = firstRow;
    layout.setRowMinimumHeight(row++, SAGE_ORDER_PLACE_DIVIDER_GAP);
    layout.addWidget(m_orderPlaceDividerSurface, row++, labelColumn, SAGE_GRID_SINGLE_ROW_SPAN, columnCount);
    layout.setRowMinimumHeight(row++, SAGE_ORDER_PLACE_DIVIDER_GAP);
    layout.addWidget(m_orderPlaceLabel, row, labelColumn, Qt::AlignTop);
    layout.addWidget(m_orderPlacePanel, row++, editColumn);

    QVBoxLayout* dividerLayout = new QVBoxLayout(m_orderPlaceDividerSurface);
    dividerLayout->setContentsMargins(SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN);
    dividerLayout->addWidget(m_orderPlaceDivider);
    return row;
}

void SageMallConnectionDlg::connectSignals()
{
    connect(m_authorizeButton, &SageButton::clicked, this, &SageMallConnectionDlg::onAuthorizeButtonClicked);
    connect(m_checkButton, &SageButton::clicked, this, &SageMallConnectionDlg::onCheckButtonClicked);
    connect(m_closeButton, &SageButton::clicked, this, &SageMallConnectionDlg::reject);
    connect(m_checkWatcher, &QFutureWatcher<SageMallConnectionAttempt>::finished, this,
            &SageMallConnectionDlg::onCheckWatcherFinished);
    if (m_orderPlacePanel == nullptr) {
        return;
    }
    connect(m_orderPlacePanel, &SageOrderPlacePanel::reloadHintVisibilityChanged, this,
            &SageMallConnectionDlg::onOrderPlacePanelReloadHintVisibilityChanged);
}

QStringList SageMallConnectionDlg::fieldValues() const
{
    QStringList values;
    for (const SageLineEdit* edit : m_fieldEdits) {
        values.append(edit->text().trimmed());
    }
    return values;
}

void SageMallConnectionDlg::fitToContent()
{
    ensurePolished();
    setMinimumSize(SAGE_MALL_CONNECT_DLG_WIDTH, SAGE_NO_MINIMUM_SIZE);
    setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
    setFixedSize(sizeHint());
}

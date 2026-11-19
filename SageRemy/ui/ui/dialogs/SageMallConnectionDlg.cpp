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
#include "ui/widgets/SageWrappedText.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLayout>
#include <QLineEdit>
#include <QList>
#include <QPromise>
#include <QSize>
#include <QString>
#include <QStringList>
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
    , m_savedConnection(connectionChecker.savedConnection())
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
    if (hasEmptyField(values, true)) {
        m_errorMessage->setMessage(SAGE_UI_MALL_CONNECT_AUTH_EMPTY);
        return;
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
    if (hasEmptyField(values, canUseSavedAuthorization())) {
        m_errorMessage->setMessage(SAGE_UI_MALL_CONNECT_EMPTY);
        return;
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
        if (credentialsSave.m_isSaved) {
            reloadSavedConnection();
        } else {
            connectedMessage += SAGE_UI_MESSAGE_PARAGRAPH_BREAK +
                                SAGE_UI_MALL_CONNECT_CREDENTIALS_SAVE_FAILED.arg(credentialsSave.m_error);
        }
        SageMessageBoxDlg connectedDialog(SageMessageIcon::Info, connectedMessage, this);
        connectedDialog.exec();
        return;
    }
    if (showExpiredAuthorizationIfRejected()) {
        return;
    }
    SageMessageBoxDlg errorDialog(SageMessageIcon::Error, attempt.m_error, this);
    errorDialog.exec();
}

void SageMallConnectionDlg::onOrderPlacePanelReloadHintVisibilityChanged()
{
    refitToContent(*m_orderPlacePanel);
}

void SageMallConnectionDlg::onFieldEditTextEdited(int fieldIndex)
{
    if (m_keptSavedSecrets.at(fieldIndex)) {
        m_keptSavedSecrets[fieldIndex] = false;
        SageLineEdit* edit = m_fieldEdits.at(fieldIndex);
        edit->setText(edit->text().remove(SAGE_MALL_CONNECT_SAVED_SECRET_MASK_CHAR));
    }
    if (!hasSavedAuthorization() || !m_connectionChecker.fields().at(fieldIndex).m_isAuthorizationKey) {
        return;
    }
    if (hasAuthorizationKeysChanged()) {
        m_isAuthorizationExpanded = true;
    }
    showAuthorizationState();
    refitToContent(*contentWidget());
}

void SageMallConnectionDlg::onReauthorizeButtonClicked()
{
    m_isAuthorizationExpanded = true;
    showAuthorizationState();
    refitToContent(*contentWidget());
    m_fieldEdits.at(m_authorizationCodeIndex)->setFocus();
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
        m_keptSavedSecrets.append(false);
        if (field.m_isAuthorizationCode) {
            m_authorizationCodeIndex = static_cast<int>(m_fieldEdits.size()) - SAGE_LAST_INDEX_OFFSET;
        }
    }

    m_errorMessage = new SageInlineMessage(SageInlineMessage::SageInlineMessageVariant::Error, contentWidget());
    m_hintText = new SageWrappedText(SageWrappedText::SageWrappedTextVariant::Hint, contentWidget());
    m_hintText->setText(SAGE_UI_MALL_CONNECT_AUTH_HINT);
    m_hintText->setVisible(m_connectionChecker.hasAuthorizationStep());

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

    createSavedConnectionWidgets();
    applySavedConnection();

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

void SageMallConnectionDlg::createSavedConnectionWidgets()
{
    m_savedNoteRow = new QWidget(contentWidget());
    m_savedNoteLabel = new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption, QString(), m_savedNoteRow);
    m_savedNoteLabel->setFixedHeight(SAGE_MALL_CONNECT_SAVED_NOTE_HEIGHT);

    if (!m_connectionChecker.hasAuthorizationStep() || m_authorizationCodeIndex == SAGE_INDEX_NONE) {
        return;
    }
    m_authorizationLabel =
        new SageLabel(SageLabel::SageLabelVariant::FormLabel, SAGE_UI_MALL_CONNECT_FIELD_AUTH, contentWidget());
    m_authorizationLabel->setMinimumWidth(SAGE_PASSWORD_DLG_LABEL_WIDTH);
    m_authorizationStatusRow = new QWidget(contentWidget());
    m_authorizationStatusRow->setFixedHeight(SAGE_EDIT_HEIGHT);
    m_authorizationStatusLabel =
        new SageLabel(SageLabel::SageLabelVariant::MutedCaption, QString(), m_authorizationStatusRow);
    m_reauthorizeButton = new SageButton(SAGE_UI_MALL_CONNECT_REAUTHORIZE, m_authorizationStatusRow);
    m_reauthorizeButton->setVariant(SageButton::SageButtonVariant::Ghost);
}

void SageMallConnectionDlg::applySavedConnection()
{
    const QList<SageMallConnectionField> fields = m_connectionChecker.fields();
    for (int index = SAGE_FIRST_INDEX; index < m_fieldEdits.size(); ++index) {
        const SageMallSavedFieldDto savedField = m_savedConnection.m_fields.value(index);
        m_keptSavedSecrets[index] = false;
        if (!savedField.m_isSaved) {
            continue;
        }
        if (fields.at(index).m_isSecret) {
            m_fieldEdits.at(index)->setText(
                QString(SAGE_MALL_CONNECT_SAVED_SECRET_MASK_LENGTH, SAGE_MALL_CONNECT_SAVED_SECRET_MASK_CHAR));
            m_keptSavedSecrets[index] = true;
        } else {
            m_fieldEdits.at(index)->setText(savedField.m_value);
        }
    }

    m_savedNoteLabel->setText(m_savedConnection.m_checkedAt.has_value()
                                  ? SAGE_UI_MALL_CONNECT_SAVED_NOTE_CHECKED_FORMAT.arg(
                                        SAGE_UI_MALL_CONNECT_SAVED_NOTE,
                                        SageSalesFormatter::kstDateTimeText(*m_savedConnection.m_checkedAt,
                                                                            SAGE_UI_MALL_CONNECT_SAVED_TIME_FORMAT))
                                  : SAGE_UI_MALL_CONNECT_SAVED_NOTE);
    m_savedNoteRow->setVisible(hasSavedField());

    m_isAuthorizationExpanded = m_savedConnection.m_authorizationState != SageMallAuthorizationState::Valid;
    if (m_authorizationStatusLabel != nullptr) {
        m_authorizationStatusLabel->setText(
            m_savedConnection.m_authorizationExpiresAt.has_value()
                ? SAGE_UI_MALL_CONNECT_AUTH_VALID_UNTIL_FORMAT.arg(
                      SAGE_UI_MALL_CONNECT_AUTH_VALID,
                      SageSalesFormatter::kstDateTimeText(*m_savedConnection.m_authorizationExpiresAt,
                                                          SAGE_UI_MALL_CONNECT_AUTH_DATE_FORMAT))
                : SAGE_UI_MALL_CONNECT_AUTH_VALID);
    }
    showAuthorizationState();
}

void SageMallConnectionDlg::reloadSavedConnection()
{
    m_savedConnection = m_connectionChecker.savedConnection();
    if (m_authorizationCodeIndex != SAGE_INDEX_NONE) {
        m_fieldEdits.at(m_authorizationCodeIndex)->clear();
    }
    applySavedConnection();
    refitToContent(*contentWidget());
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
    layout->addWidget(m_savedNoteRow, row++, labelColumn, SAGE_GRID_SINGLE_ROW_SPAN, columnCount);
    for (int index = SAGE_FIRST_INDEX; index < m_fieldEdits.size(); ++index) {
        if (index > SAGE_FIRST_INDEX) {
            layout->setRowMinimumHeight(row++, SAGE_ROW_GAP);
        }
        if (index == m_authorizationCodeIndex && m_authorizationStatusRow != nullptr) {
            placeAuthorizationStatusRow(*layout, row);
        }
        layout->addWidget(m_fieldLabels.at(index), row, labelColumn);
        layout->addWidget(m_fieldEdits.at(index), row++, editColumn);
    }
    layout->addWidget(m_errorMessage, row++, editColumn);
    layout->addWidget(m_hintText, row++, editColumn);
    if (m_orderPlacePanel != nullptr) {
        row = placeOrderPlaceRows(*layout, row);
    }
    layout->setRowMinimumHeight(row++, SAGE_ROW_GAP);
    layout->addWidget(m_buttonRow, row, labelColumn, SAGE_GRID_SINGLE_ROW_SPAN, columnCount);
    layout->setColumnStretch(editColumn, SAGE_LAYOUT_STRETCH);

    QVBoxLayout* savedNoteLayout = new QVBoxLayout(m_savedNoteRow);
    savedNoteLayout->setContentsMargins(SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN,
                                        SAGE_MALL_CONNECT_SAVED_NOTE_GAP);
    savedNoteLayout->addWidget(m_savedNoteLabel);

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

void SageMallConnectionDlg::placeAuthorizationStatusRow(QGridLayout& layout, int row)
{
    layout.addWidget(m_authorizationLabel, row, static_cast<int>(SageMallConnectionDlgGridColumn::Label));
    layout.addWidget(m_authorizationStatusRow, row, static_cast<int>(SageMallConnectionDlgGridColumn::Edit));

    QHBoxLayout* statusLayout = new QHBoxLayout(m_authorizationStatusRow);
    statusLayout->setContentsMargins(SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN);
    statusLayout->setSpacing(SAGE_ROW_GAP);
    statusLayout->addWidget(m_authorizationStatusLabel);
    statusLayout->addStretch();
    statusLayout->addWidget(m_reauthorizeButton);
}

void SageMallConnectionDlg::connectSignals()
{
    connect(m_authorizeButton, &SageButton::clicked, this, &SageMallConnectionDlg::onAuthorizeButtonClicked);
    connect(m_checkButton, &SageButton::clicked, this, &SageMallConnectionDlg::onCheckButtonClicked);
    connect(m_closeButton, &SageButton::clicked, this, &SageMallConnectionDlg::reject);
    connect(m_checkWatcher, &QFutureWatcher<SageMallConnectionAttempt>::finished, this,
            &SageMallConnectionDlg::onCheckWatcherFinished);
    for (int index = SAGE_FIRST_INDEX; index < m_fieldEdits.size(); ++index) {
        connect(m_fieldEdits.at(index), &SageLineEdit::textEdited, this,
                [this, index]() { onFieldEditTextEdited(index); });
    }
    if (m_reauthorizeButton != nullptr) {
        connect(m_reauthorizeButton, &SageButton::clicked, this, &SageMallConnectionDlg::onReauthorizeButtonClicked);
    }
    if (m_orderPlacePanel == nullptr) {
        return;
    }
    connect(m_orderPlacePanel, &SageOrderPlacePanel::reloadHintVisibilityChanged, this,
            &SageMallConnectionDlg::onOrderPlacePanelReloadHintVisibilityChanged);
}

QStringList SageMallConnectionDlg::fieldValues() const
{
    QStringList values;
    for (int index = SAGE_FIRST_INDEX; index < m_fieldEdits.size(); ++index) {
        values.append(m_keptSavedSecrets.at(index) ? QString() : m_fieldEdits.at(index)->text().trimmed());
    }
    return values;
}

bool SageMallConnectionDlg::hasEmptyField(const QStringList& values, bool isAuthorizationCodeSkipped) const
{
    for (int index = SAGE_FIRST_INDEX; index < values.size(); ++index) {
        const bool isFilled = !values.at(index).isEmpty() || m_keptSavedSecrets.at(index);
        const bool isSkipped = isAuthorizationCodeSkipped && index == m_authorizationCodeIndex;
        if (!isFilled && !isSkipped) {
            return true;
        }
    }
    return false;
}

bool SageMallConnectionDlg::hasSavedField() const
{
    for (const SageMallSavedFieldDto& savedField : m_savedConnection.m_fields) {
        if (savedField.m_isSaved) {
            return true;
        }
    }
    return false;
}

bool SageMallConnectionDlg::hasAuthorizationKeysChanged() const
{
    const QList<SageMallConnectionField> fields = m_connectionChecker.fields();
    for (int index = SAGE_FIRST_INDEX; index < m_fieldEdits.size(); ++index) {
        if (!fields.at(index).m_isAuthorizationKey) {
            continue;
        }
        const bool isChanged = fields.at(index).m_isSecret ? !m_keptSavedSecrets.at(index)
                                                           : m_fieldEdits.at(index)->text().trimmed() !=
                                                                 m_savedConnection.m_fields.value(index).m_value;
        if (isChanged) {
            return true;
        }
    }
    return false;
}

bool SageMallConnectionDlg::hasSavedAuthorization() const
{
    return m_authorizationStatusRow != nullptr &&
           m_savedConnection.m_authorizationState != SageMallAuthorizationState::None;
}

bool SageMallConnectionDlg::canUseSavedAuthorization() const
{
    return m_authorizationStatusRow != nullptr &&
           m_savedConnection.m_authorizationState == SageMallAuthorizationState::Valid &&
           !hasAuthorizationKeysChanged();
}

bool SageMallConnectionDlg::showExpiredAuthorizationIfRejected()
{
    if (m_authorizationStatusRow == nullptr ||
        m_savedConnection.m_authorizationState != SageMallAuthorizationState::Valid) {
        return false;
    }
    const SageMallSavedConnectionDto latestConnection = m_connectionChecker.savedConnection();
    if (latestConnection.m_authorizationState != SageMallAuthorizationState::Expired) {
        return false;
    }
    m_savedConnection.m_authorizationState = latestConnection.m_authorizationState;
    m_savedConnection.m_authorizationExpiresAt = latestConnection.m_authorizationExpiresAt;
    m_isAuthorizationExpanded = true;
    showAuthorizationState();
    refitToContent(*contentWidget());
    m_authorizeButton->setFocus();
    return true;
}

QString SageMallConnectionDlg::authorizationHint() const
{
    if (!hasSavedAuthorization()) {
        return SAGE_UI_MALL_CONNECT_AUTH_HINT;
    }
    const QString authorizationSteps = SAGE_UI_MALL_CONNECT_AUTH_STEPS_FORMAT.arg(
        SAGE_UI_MALL_CONNECT_AUTHORIZE, SAGE_UI_MALL_CONNECT_FIELD_AUTH_CODE, SAGE_UI_MALL_CONNECT_OK);
    if (hasAuthorizationKeysChanged()) {
        QStringList keyLabels;
        const QList<SageMallConnectionField> fields = m_connectionChecker.fields();
        for (const SageMallConnectionField& field : fields) {
            if (field.m_isAuthorizationKey) {
                keyLabels.append(field.m_label);
            }
        }
        return SAGE_UI_MALL_CONNECT_AUTH_KEYS_CHANGED_HINT_FORMAT.arg(
            keyLabels.join(SAGE_UI_MALL_CONNECT_FIELD_LABEL_SEPARATOR), authorizationSteps);
    }
    if (m_savedConnection.m_authorizationState != SageMallAuthorizationState::Expired) {
        return SAGE_UI_MALL_CONNECT_AUTH_HINT;
    }
    if (!m_savedConnection.m_authorizationExpiresAt.has_value()) {
        return SAGE_UI_MALL_CONNECT_AUTH_EXPIRED_NO_DATE_HINT_FORMAT.arg(authorizationSteps);
    }
    return SAGE_UI_MALL_CONNECT_AUTH_EXPIRED_HINT_FORMAT.arg(
        SageSalesFormatter::kstDateTimeText(*m_savedConnection.m_authorizationExpiresAt,
                                            SAGE_UI_MALL_CONNECT_AUTH_DATE_FORMAT),
        authorizationSteps);
}

void SageMallConnectionDlg::showAuthorizationState()
{
    if (m_authorizationStatusRow == nullptr) {
        return;
    }
    const bool isCodeRowShown = m_isAuthorizationExpanded || !hasSavedAuthorization();
    m_fieldLabels.at(m_authorizationCodeIndex)->setVisible(isCodeRowShown);
    m_fieldEdits.at(m_authorizationCodeIndex)->setVisible(isCodeRowShown);
    m_authorizationLabel->setVisible(!isCodeRowShown);
    m_authorizationStatusRow->setVisible(!isCodeRowShown);
    m_authorizeButton->setVisible(isCodeRowShown);
    m_hintText->setVisible(isCodeRowShown);
    m_hintText->setText(authorizationHint());
}

void SageMallConnectionDlg::refitToContent(QWidget& changedWidget)
{
    QWidget* layoutOwner = &changedWidget;
    while (layoutOwner != nullptr) {
        QLayout* ownerLayout = layoutOwner->layout();
        if (ownerLayout != nullptr) {
            ownerLayout->activate();
        }
        layoutOwner = layoutOwner == this ? nullptr : layoutOwner->parentWidget();
    }
    fitToContent();
}

void SageMallConnectionDlg::fitToContent()
{
    ensurePolished();
    setMinimumSize(SAGE_MALL_CONNECT_DLG_WIDTH, SAGE_NO_MINIMUM_SIZE);
    setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
    const QSize contentSize = sizeHint();
    const int dialogHeight = hasHeightForWidth() ? heightForWidth(contentSize.width()) : contentSize.height();
    setFixedSize(contentSize.width(), dialogHeight);
}

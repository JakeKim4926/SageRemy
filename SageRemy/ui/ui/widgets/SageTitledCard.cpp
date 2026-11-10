#include "ui/widgets/SageTitledCard.h"

#include "ui/style/SageDesignDefine.h"
#include "ui/widgets/SageLabel.h"

#include <QFontMetrics>
#include <QHBoxLayout>
#include <QMargins>
#include <QPalette>
#include <QVBoxLayout>
#include <QWidget>

SageTitledCard::SageTitledCard(const QString& title, int titleNoteGap, QWidget* parent)
    : QFrame(parent)
{
    setFrameShape(QFrame::Box);
    setLineWidth(SAGE_BORDER_THICKNESS);
    setBackgroundRole(QPalette::Base);
    setAutoFillBackground(true);
    createWidgets(title);
    createLayout(titleNoteGap);
}

QString SageTitledCard::title() const
{
    return m_titleLabel->text();
}

void SageTitledCard::setTitle(const QString& title)
{
    m_titleLabel->setText(title);
}

int SageTitledCard::titleSpareWidth() const
{
    m_titleLabel->ensurePolished();
    const int titleTextWidth = QFontMetrics(m_titleLabel->font()).horizontalAdvance(m_titleLabel->text());
    return contentsRect().width() - m_titleLabel->indent() - titleTextWidth - m_titleLayout->contentsMargins().right();
}

QString SageTitledCard::note() const
{
    return m_noteLabel->text();
}

void SageTitledCard::setNote(const QString& note)
{
    m_noteLabel->setText(note);
}

void SageTitledCard::addTitleWidget(QWidget* widget)
{
    m_titleLayout->addWidget(widget);
}

void SageTitledCard::addBodyWidget(QWidget* body)
{
    m_layout->addWidget(body);
}

QRect SageTitledCard::bodyRect() const
{
    QRect body = contentsRect();
    body.setTop(m_titleLine->geometry().bottom() + SAGE_RECT_EDGE_OFFSET);
    return body;
}

void SageTitledCard::createWidgets(const QString& title)
{
    m_titleLabel = new SageLabel(SageLabel::SageLabelVariant::Section, title, this);
    m_titleLabel->setFixedHeight(SAGE_CARD_HEADER_HEIGHT - SAGE_BORDER_THICKNESS);
    m_titleLabel->setIndent(SAGE_CARD_PADDING);
    m_titleLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_noteLabel = new SageLabel(SageLabel::SageLabelVariant::SecondaryCaption, QString(), m_titleLabel);
    m_titleLine = new QFrame(this);
    m_titleLine->setFrameShape(QFrame::HLine);
    m_titleLine->setFixedHeight(SAGE_BORDER_THICKNESS);
}

void SageTitledCard::createLayout(int titleNoteGap)
{
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_NO_MARGIN);
    m_layout->setSpacing(SAGE_NO_MARGIN);
    m_layout->setAlignment(Qt::AlignTop);
    m_layout->addWidget(m_titleLabel);
    m_layout->addWidget(m_titleLine);

    m_titleLayout = new QHBoxLayout(m_titleLabel);
    m_titleLayout->setContentsMargins(SAGE_NO_MARGIN, SAGE_NO_MARGIN, SAGE_CARD_PADDING, SAGE_NO_MARGIN);
    m_titleLayout->setSpacing(titleNoteGap);
    m_titleLayout->addStretch();
    m_titleLayout->addWidget(m_noteLabel);
}

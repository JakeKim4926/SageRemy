#pragma once

#include <QString>
#include <QTextEdit>
#include <QtTypes>

class QFont;

class SageRawTextView : public QTextEdit
{
    Q_OBJECT

public:
    explicit SageRawTextView(QWidget* parent = nullptr);

    bool isShowingEmptyText() const;
    void setRawText(const QString& rawText, const QString& emptyText);

private:
    void applyTextFormat();
    static qreal centeredBaselineShift(const QFont& textFont);

private:
    bool m_isShowingEmptyText = false;
};

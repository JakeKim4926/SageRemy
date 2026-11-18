#pragma once

#include <QString>
#include <QTextEdit>
#include <QtTypes>

class QFont;
class QTextDocument;

class SageRawTextView : public QTextEdit
{
    Q_OBJECT

public:
    explicit SageRawTextView(QWidget* parent = nullptr);

    bool isShowingNoteText() const;
    void setRawText(const QString& rawText);
    void setNoteText(const QString& noteText);

    bool hasHeightForWidth() const override;
    int heightForWidth(int width) const override;

private:
    void showText(const QString& text, bool isNoteText);
    static void applyTextFormat(QTextDocument& document, bool isNoteText);
    static qreal centeredBaselineShift(const QFont& textFont);

private:
    bool m_isShowingNoteText = false;
};

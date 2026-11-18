#pragma once

#include <QColor>
#include <QFont>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <optional>

class QPaintEvent;

class SageWrappedText : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(SageWrappedTextVariant variant READ variant CONSTANT)

public:
    enum class SageWrappedTextVariant
    {
        Cause,
        Code,
        Hint
    };
    Q_ENUM(SageWrappedTextVariant)

    explicit SageWrappedText(SageWrappedTextVariant variant, QWidget* parent = nullptr);

    SageWrappedTextVariant variant() const;
    QString text() const;
    void setText(const QString& text);
    int lineHeight() const;
    QStringList lines(int width) const;

    bool hasHeightForWidth() const override;
    int heightForWidth(int width) const override;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QFont textFont() const;
    QColor textColor() const;
    std::optional<int> maxLineCount() const;
    int verticalPadding() const;
    static QString withoutTrailingSpaces(const QString& lineText);

private:
    SageWrappedTextVariant m_variant = SageWrappedTextVariant::Cause;
    QString m_text{};
};

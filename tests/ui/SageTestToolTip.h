#pragma once

#include <QString>
#include <QTextDocument>
#include <QTextDocumentFragment>

namespace SageTestToolTip {

inline QString shownText(const QString& toolTip)
{
    return Qt::mightBeRichText(toolTip) ? QTextDocumentFragment::fromHtml(toolTip).toPlainText() : toolTip;
}

}

#include "ui/widgets/SageTableView.h"

#include "SageDefine.h"
#include "ui/style/SageDesignDefine.h"

#include <QAbstractItemDelegate>
#include <QAbstractItemModel>
#include <QEvent>
#include <QFrame>
#include <QHeaderView>
#include <QMouseEvent>
#include <QScrollBar>
#include <QStyleOptionViewItem>

#include <utility>

SageTableView::SageTableView(QWidget* parent)
    : QTableView(parent)
{
    setFrameShape(QFrame::Box);
    setFrameShadow(QFrame::Plain);
    setLineWidth(SAGE_BORDER_THICKNESS);
    setShowGrid(false);
    setSelectionBehavior(QAbstractItemView::SelectRows);
    setSelectionMode(QAbstractItemView::SingleSelection);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setWordWrap(false);
    setMouseTracking(true);
    verticalHeader()->hide();
    verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    verticalHeader()->setDefaultSectionSize(SAGE_LIST_ROW_HEIGHT);
    horizontalHeader()->setSectionsClickable(false);
    horizontalHeader()->setHighlightSections(false);
    horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    connect(this, &SageTableView::entered, this, [this](const QModelIndex& index) { setHoveredRow(index.row()); });
    connect(horizontalHeader(), &QHeaderView::sectionResized, this, &SageTableView::columnPositionsChanged);
    connect(horizontalScrollBar(), &QScrollBar::valueChanged, this, &SageTableView::columnPositionsChanged);
}

void SageTableView::setColumnSpecs(const QList<SageTableColumnSpec>& columnSpecs)
{
    m_columnSpecs = columnSpecs;
    applyColumnWidths();
}

void SageTableView::setFooterLineOverlap(bool enabled)
{
    m_hasFooterLineOverlap = enabled;
    applyRowHeights();
    viewport()->update();
}

int SageTableView::hoveredRow() const
{
    return m_hoveredRow;
}

bool SageTableView::hasRowBottomLine(int row) const
{
    if (!m_hasFooterLineOverlap || model() == nullptr) {
        return true;
    }
    return row != model()->rowCount() - SAGE_LAST_INDEX_OFFSET;
}

int SageTableView::contentHeightForRows(int rowCount) const
{
    const int footerOverlap =
        m_hasFooterLineOverlap && rowCount > SAGE_MODEL_CHILD_COUNT_NONE ? SAGE_BORDER_THICKNESS : SAGE_NO_MARGIN;
    return SAGE_LIST_HEADER_HEIGHT + SAGE_LIST_ROW_HEIGHT * rowCount - footerOverlap;
}

void SageTableView::setModel(QAbstractItemModel* model)
{
    disconnectModel();
    QTableView::setModel(model);
    if (model == nullptr) {
        return;
    }
    m_modelConnections = {
        connect(model, &QAbstractItemModel::modelReset, this, [this]() { setHoveredRow(SAGE_INDEX_NONE); }),
        connect(model, &QAbstractItemModel::rowsInserted, this, [this]() { setHoveredRow(SAGE_INDEX_NONE); }),
        connect(model, &QAbstractItemModel::rowsRemoved, this, [this]() { setHoveredRow(SAGE_INDEX_NONE); }),
        connect(model, &QAbstractItemModel::modelReset, this, &SageTableView::onModelRowsChanged),
        connect(model, &QAbstractItemModel::rowsInserted, this, &SageTableView::onModelRowsChanged),
        connect(model, &QAbstractItemModel::rowsRemoved, this, &SageTableView::onModelRowsChanged),
        connect(model, &QAbstractItemModel::layoutChanged, this, &SageTableView::onModelRowsChanged),
    };
    if (m_hasFooterLineOverlap) {
        applyRowHeights();
    }
}

bool SageTableView::viewportEvent(QEvent* event)
{
    if (event->type() == QEvent::Resize) {
        applyColumnWidths();
    }
    if (event->type() == QEvent::Leave) {
        setHoveredRow(-1);
    }
    return QTableView::viewportEvent(event);
}

void SageTableView::mousePressEvent(QMouseEvent* event)
{
    m_pressedIndex = indexAt(event->position().toPoint());
    QTableView::mousePressEvent(event);
}

void SageTableView::mouseReleaseEvent(QMouseEvent* event)
{
    const QPersistentModelIndex pressedIndex = m_pressedIndex;
    m_pressedIndex = QPersistentModelIndex();
    QTableView::mouseReleaseEvent(event);
    if (!pressedIndex.isValid() || pressedIndex == indexAt(event->position().toPoint())) {
        return;
    }
    QStyleOptionViewItem option;
    initViewItemOption(&option);
    option.rect = visualRect(pressedIndex);
    itemDelegateForIndex(pressedIndex)->editorEvent(event, model(), option, pressedIndex);
    update(pressedIndex);
}

void SageTableView::onModelRowsChanged()
{
    if (m_hasFooterLineOverlap) {
        applyRowHeights();
    }
}

void SageTableView::applyColumnWidths()
{
    const int columnCount = qMin(static_cast<int>(m_columnSpecs.size()), horizontalHeader()->count());
    int fixedWidth = 0;
    int stretchMinimumWidth = 0;
    int lastStretchColumn = -1;
    for (int column = 0; column < columnCount; ++column) {
        const SageTableColumnSpec& spec = m_columnSpecs.at(column);
        if (spec.m_isStretch) {
            stretchMinimumWidth += spec.m_width;
            lastStretchColumn = column;
            continue;
        }
        fixedWidth += spec.m_width;
    }
    const int stretchWidth = viewport()->width() - fixedWidth;
    const bool fitsStretch = stretchMinimumWidth > 0 && stretchWidth >= stretchMinimumWidth;
    int assignedStretchWidth = 0;
    for (int column = 0; column < columnCount; ++column) {
        const SageTableColumnSpec& spec = m_columnSpecs.at(column);
        int width = spec.m_width;
        if (spec.m_isStretch && fitsStretch) {
            width = column == lastStretchColumn ? stretchWidth - assignedStretchWidth
                                                : spec.m_width * stretchWidth / stretchMinimumWidth;
            assignedStretchWidth += width;
        }
        horizontalHeader()->resizeSection(column, width);
    }
}

void SageTableView::applyRowHeights()
{
    QHeaderView* rowHeader = verticalHeader();
    for (int row = SAGE_FIRST_INDEX; row < rowHeader->count(); ++row) {
        const int rowHeight =
            hasRowBottomLine(row) ? SAGE_LIST_ROW_HEIGHT : SAGE_LIST_ROW_HEIGHT - SAGE_BORDER_THICKNESS;
        if (rowHeader->sectionSize(row) != rowHeight) {
            rowHeader->resizeSection(row, rowHeight);
        }
    }
}

void SageTableView::setHoveredRow(int row)
{
    m_hoveredRow = row;
    viewport()->update();
}

void SageTableView::disconnectModel()
{
    for (const QMetaObject::Connection& connection : std::as_const(m_modelConnections)) {
        disconnect(connection);
    }
    m_modelConnections.clear();
}

#include "ui/models/SageSidebarModel.h"

#include "SageDefine.h"
#include "core/dashboard/SageSalesFormatter.h"

#include <QStandardItem>
#include <QVariant>

SageSidebarModel::SageSidebarModel(QObject* parent)
    : QStandardItemModel(parent)
{
    QStandardItem* salesGroup = addGroup(SAGE_UI_SALES_ANALYSIS);
    for (const SageSalesMetric metric : SAGE_SALES_METRICS) {
        addMetric(*salesGroup, metric);
    }

    QStandardItem* etcGroup = addGroup(SAGE_UI_SIDEBAR_GROUP_ETC);
    addChangePassword(*etcGroup);
    for (const SageMall mall : SAGE_MALL_CONNECTION_CHECK_MALLS) {
        addMallConnection(*etcGroup, mall);
    }
}

QModelIndex SageSidebarModel::firstMetricIndex() const
{
    for (int groupRow = SAGE_FIRST_INDEX; groupRow < rowCount(); ++groupRow) {
        const QStandardItem* group = item(groupRow);
        for (int row = SAGE_FIRST_INDEX; row < group->rowCount(); ++row) {
            const QStandardItem* child = group->child(row);
            if (child->data(static_cast<int>(SageSidebarRole::ItemKind)).value<SageSidebarItemKind>() ==
                SageSidebarItemKind::Metric) {
                return child->index();
            }
        }
    }
    return {};
}

QStandardItem* SageSidebarModel::addGroup(const QString& label)
{
    QStandardItem* group = new QStandardItem(label);
    appendRow(group);
    group->setFlags(Qt::ItemIsEnabled);
    group->setData(QVariant::fromValue(SageSidebarItemKind::Group), static_cast<int>(SageSidebarRole::ItemKind));
    return group;
}

void SageSidebarModel::addMetric(QStandardItem& group, SageSalesMetric metric)
{
    QStandardItem* metricItem = new QStandardItem(SageSalesFormatter::metricLabel(metric));
    group.appendRow(metricItem);
    metricItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    metricItem->setData(QVariant::fromValue(SageSidebarItemKind::Metric), static_cast<int>(SageSidebarRole::ItemKind));
    metricItem->setData(QVariant::fromValue(metric), static_cast<int>(SageSidebarRole::Metric));
}

void SageSidebarModel::addMallConnection(QStandardItem& group, SageMall mall)
{
    QStandardItem* mallConnection = new QStandardItem(mallConnectionLabel(mall));
    group.appendRow(mallConnection);
    mallConnection->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    mallConnection->setData(QVariant::fromValue(SageSidebarItemKind::MallConnection),
                            static_cast<int>(SageSidebarRole::ItemKind));
    mallConnection->setData(QVariant::fromValue(mall), static_cast<int>(SageSidebarRole::Mall));
}

QString SageSidebarModel::mallConnectionLabel(SageMall mall)
{
    switch (mall) {
    case SageMall::Naver:
        return SAGE_UI_MALL_CONNECT_NAVER_MENU;
    case SageMall::Coupang:
        return SAGE_UI_MALL_CONNECT_COUPANG_MENU;
    case SageMall::Cafe24:
        return SAGE_UI_MALL_CONNECT_CAFE24_MENU;
    case SageMall::Kurly:
        break;
    }
    return QString();
}

void SageSidebarModel::addChangePassword(QStandardItem& group)
{
    QStandardItem* changePassword = new QStandardItem(SAGE_UI_CHANGE_PW_MENU);
    group.appendRow(changePassword);
    changePassword->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    changePassword->setData(QVariant::fromValue(SageSidebarItemKind::ChangePassword),
                            static_cast<int>(SageSidebarRole::ItemKind));
    changePassword->setData(true, static_cast<int>(SageSidebarRole::LoginRequired));
}

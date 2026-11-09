#pragma once

#include "core/dashboard/SageDashboardDefine.h"

#include <QModelIndex>
#include <QStandardItemModel>
#include <QString>

class QStandardItem;

enum class SageSidebarRole
{
    ItemKind = Qt::UserRole,
    Metric,
    LoginRequired,
    Mall
};

enum class SageSidebarItemKind
{
    Group,
    Metric,
    ChangePassword,
    MallConnection
};

class SageSidebarModel : public QStandardItemModel
{
    Q_OBJECT

public:
    explicit SageSidebarModel(QObject* parent = nullptr);

    QModelIndex firstMetricIndex() const;

private:
    QStandardItem* addGroup(const QString& label);
    static void addMetric(QStandardItem& group, SageSalesMetric metric);
    static void addChangePassword(QStandardItem& group);
    static void addMallConnection(QStandardItem& group, SageMall mall);
    static QString mallConnectionLabel(SageMall mall);
};

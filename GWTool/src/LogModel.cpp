#include "LogModel.h"

LogModel::LogModel(QObject *parent)
    : QAbstractListModel{parent}
{
    m_roleName.insert(logColorRole, "logColor");
    m_roleName.insert(logMessageRole, "logMessage");
}

int LogModel::rowCount(const QModelIndex &parent) const
{
    if(parent.isValid())
        return 0;
    return m_listData.count();
}

QHash<int, QByteArray> LogModel::roleNames() const
{
    return m_roleName;
}

QVariant LogModel::data(const QModelIndex &index, int role) const
{
    if(!index.isValid())
        return QVariant();
    switch (role) {
    case logColorRole:
        return m_listData.value(index.row()).logColor;
    case logMessageRole:
        return m_listData.value(index.row()).logMessage;
    default:
        break;
    }
    return QVariant();
}

QAbstractItemModel *LogModel::model()
{
    return this;
}

void LogModel::appendData(const QString &message, const QString &color)
{
    LIST_ITEM_INFO data;
    data.logColor = color;
    data.logMessage = message;
    insertData(m_listData.count(), data);
}

void LogModel::insertData(int index, const LIST_ITEM_INFO &data)
{
    if( index < 0 || index > m_listData.count()) return;
    QMutexLocker<QMutex> lc(&m_mutex);
    beginInsertRows(QModelIndex(), index, index);
    m_listData.insert(index, data);
    endInsertRows();
    emit countChanged(m_listData.count());
}

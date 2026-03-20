/**
 * @file        LogModel.h
* @brief    	Log Model class
* @details  	This can storage the log color and message for log listview.
* @author		xuqiang
* @email		xu.qiang@zlingsmart.com
* @date         2023-08-09
* @version      V0.0.1
* @copyright	Copyright (c) 2023-2024  ZlingSmart Company Ltd.
**********************************************************************************
* @attention    linux
* 硬件平台: (可选) \n
* SDK版本： (可选)
* @par 修改日志:
* <table>
* <tr><th>Date        <th>Version  <th>Author    <th>Description
* <tr><td>2023/04/17  <td>1.0      <td>zlingsmart  <td>创建初始版本
* </table>
*
**********************************************************************************
*/
#ifndef LOGMODEL_H
#define LOGMODEL_H

#include <QAbstractListModel>
#include <QObject>
#include <QMutex>
#include <QMutexLocker>

struct LIST_ITEM_INFO {
    QString logColor;
    QString logMessage;
};

class LogModel : public QAbstractListModel
{
    Q_OBJECT
public:
    explicit LogModel(QObject *parent = nullptr);

    // Basic functionality:
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;

    QHash<int,QByteArray> roleNames() const override;

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    Q_INVOKABLE QAbstractItemModel* model();

signals:
    void countChanged(int arg);
public:
    void appendData(const QString& message, const QString& color = "white");
    void insertData(int index, const LIST_ITEM_INFO& data);
public:
    enum LIST_ITEM_ROLE
    {
        logColorRole = Qt::UserRole+1,
        logMessageRole,
    };

private:
    QList<LIST_ITEM_INFO>           m_listData;
    QHash<int,QByteArray>           m_roleName;
    QMutex m_mutex;
};
#endif // LOGMODEL_H

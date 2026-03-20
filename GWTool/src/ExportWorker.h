/**
 * @file       ExportWorker.h
* @brief    	Export the exporter by excel file.
* @details  	Use neeed to choose a save path.
* @author		xuqiang
* @email		xu.qiang@zlingsmart.com
* @date        2023-08-26
* @version     V0.0.1
* @copyright	Copyright (c) 2023-2024  ZlingSmart Company Ltd.
**********************************************************************************
* @attention   Windows
* 硬件平台: (可选) \n
* SDK版本： (可选)
* @par 修改日志:
* <table>
* <tr><th>Date        <th>Version  <th>Author    <th>Description
* <tr><td>2023/08/26  <td>0.0.1    <td>zlingsmart  <td>创建初始版本
* </table>
*
**********************************************************************************
*/
#ifndef EXPORTWORKER_H
#define EXPORTWORKER_H

#include <QObject>
#include <QThread>


class AppController;
class ExportWorker: public QThread {
    Q_OBJECT
public :
    ExportWorker(QObject* parent = nullptr);
    ExportWorker(AppController* app = nullptr);
    void run() override;
signals:
    void exportExcelFinished(bool result);
    void exportLogFinished(bool result);
private:
    AppController* m_appController;
};

#endif // EXPORTWORKER_H

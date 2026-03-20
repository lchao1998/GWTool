/**
 * @file        AutoTestService.h
* @brief    	This class is handle automotive testing one by one.
* @details  	which have a  thread to deal with the test tasks.
* @author		xuqiang
* @email        xu.qiang@zlingsmart.com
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
#ifndef AUTOTESTSERVICE_H
#define AUTOTESTSERVICE_H

#include <QObject>
#include <QThread>
#include <vector>
#include <functional>
#include <condition_variable>
#include <mutex>


class AutoTestTask;
class AppController;
class AutoTestService : public QThread
{
    Q_OBJECT
public:
    AutoTestService(QObject* parent = nullptr);
    AutoTestService(AppController* app = nullptr);
    /**
    * @brief Append the tasks.
    * @param[in] serviceId :  the service id
    * @param[in] cmdId :  the cmd id
    * @param[in] &func :  the test function
    * @return false: failed; true : success
    */
    void AppendTask(uint8_t serviceId, uint8_t cmdId, std::function<bool(void)> func);
    void run() override;
public:
    /**
    * @brief The exit function for user who want to exit thread safety. and must use wait() to wating for exit.
    */
    void exitThread();
signals:
    /**
    * @brief The signals when finish auto test ref<_autoTestState>.
    */
    void autoTestFinished(uint8_t state, QString error = "");
    /**
    * @brief The test progress informatuon.
    * @param[in] percent :  the percent of testing task.
    * @param[in] serviceId : service Id.
    * @param[in] serviceId : command Id.
    */
    void currentTestTask(uint8_t percent,  uint8_t serviceId, uint8_t cmdId);
private:
    /**
    * @brief The backup battery charge test.
    * @return false: failed; true : success
    */
    bool exeOneTask();
private:
    std::vector<AutoTestTask> m_autoTestList;
    uint8_t m_currentTaskId = 0;
    uint8_t m_taskCount = 0;
    std::condition_variable m_cv;
    std::mutex m_cvMutex;
    /// keep test state 0: success, 1: failed, 2: timeout.
    uint8_t m_autoTestState = 0;
    bool m_running = true;
    AppController* m_appController;
};

#endif // AUTOTESTSERVICE_H

#include "AutoTestService.h"
#include "AppController.h"

#define AUTO_TEST_TASK_TIMEOUT 20 // SECOND

struct AutoTestTask {
    uint8_t     m_taskId;
    uint8_t     m_serviceId;
    uint8_t     m_cmdId;
    std::function<bool(void)> m_func;
};

AutoTestService::AutoTestService(QObject *parent)
{

}

AutoTestService::AutoTestService(AppController* app):m_appController(app)
{

}

void AutoTestService::AppendTask(uint8_t serviceId, uint8_t cmdId, std::function<bool (void)> func)
{
    AutoTestTask autoTestTask;
    autoTestTask.m_taskId = m_autoTestList.size();
    autoTestTask.m_serviceId = serviceId;
    autoTestTask.m_cmdId = cmdId;
    autoTestTask.m_func = func;

    m_autoTestList.push_back(autoTestTask);

    printf("add task count : %d", autoTestTask.m_taskId);
}

void AutoTestService::run()
{
    QString errorMsg = "";
    while(m_running) {

        if(exeOneTask()){
//            if(m_cv.wait_for(lock, std::chrono::seconds(AUTO_TEST_TASK_TIMEOUT)) == std::cv_status::timeout) {
//                printf("Execute task timeout ! [id:%d]", m_currentTaskId);
//                //errorMsg = QString("Execute task timeout ! [id:%1] [serverid:%2] [cmdid:%3]").arg(m_currentTaskId, m_autoTestList[m_currentTaskId].m_serviceId, m_autoTestList[m_currentTaskId].m_cmdId);
//                m_running = false;
//                m_autoTestState = 2;
//            }
            m_currentTaskId++;
            if(m_currentTaskId >= m_autoTestList.size()) {
                m_running = false;
                m_autoTestState = 0;
            }
        }else {
            printf("Auto test task error ! [id:%d]", m_currentTaskId);
            //errorMsg = QString("Execute task timeout ! [id:%1] [serverid:%2] [cmdid:%3]").arg(m_currentTaskId, m_autoTestList[m_currentTaskId].m_serviceId, m_autoTestList[m_currentTaskId].m_cmdId);
            m_autoTestState = 1;
        }
    }
    printf("Auto test execute end ...");
    emit autoTestFinished(m_autoTestState, errorMsg);
}

void AutoTestService::exitThread()
{
    m_running = false;
}

bool AutoTestService::exeOneTask()
{
    std::unique_lock<std::mutex> lock(m_cvMutex);
    if(m_autoTestList.size() <= 0 || m_currentTaskId >= m_autoTestList.size()){
        return false;
    }
    if(m_autoTestList[m_currentTaskId].m_func){
        m_autoTestList[m_currentTaskId].m_func();
    }else {
        printf("task func error [id:%d]", m_currentTaskId);
    }
    return true;
}

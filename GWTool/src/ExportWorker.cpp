#include "ExportWorker.h"
#include "AppController.h"
#include <QDebug>

ExportWorker::ExportWorker(QObject *parent)
{

}

ExportWorker::ExportWorker(AppController *app)
{
    m_appController = app;
}

void ExportWorker::run()
{
    if(m_appController){
        emit exportExcelFinished(m_appController->exportExcel());
        emit exportLogFinished(m_appController->exportLog());
    }
}

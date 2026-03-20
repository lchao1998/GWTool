#include "SettingsWrapper.h"
#include "CommonDefine.h"
#include "QStandardPaths"
#include <QDir>


SettingsWrapper::SettingsWrapper(QObject *parent)
    : QObject(parent)
{
    m_settings = QSharedPointer<QSettings>::create(QSettings::IniFormat, QSettings::UserScope, SETTINGS_COMPANY_NAME, SETTINGS_APP_NAME, this);
    if(!m_settings->contains(SETTINGS_VALUE_REPORT_PATH)){
        QString documentsDir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        QDir dir(documentsDir);
        QString subDir =  dir.filePath(SETTINGS_APP_NAME);
        m_settings->setValue(SETTINGS_VALUE_REPORT_PATH, subDir);
        m_reportPath = subDir;
    }else {
        m_reportPath = m_settings->value(SETTINGS_VALUE_REPORT_PATH, "").toString();
    }
    if(!m_settings->contains(SETTINGS_VALUE_AUTOTEST_END)){
        m_settings->setValue(SETTINGS_VALUE_AUTOTEST_END, "false");
        m_autoTest = false;
    }else {
        m_autoTest = m_settings->value(SETTINGS_VALUE_AUTOTEST_END, "false").toBool();
        qDebug()<<"m_autoTest " << m_autoTest;
    }
}

void SettingsWrapper::setValue(const QString &key, const QVariant &value)
{
    m_settings->setValue(key, value);
    if(key == SETTINGS_VALUE_REPORT_PATH) {
        m_reportPath = value.toString();
    }else if(key == SETTINGS_VALUE_AUTOTEST_END){
        m_autoTest = value.toBool();
    }
}

QVariant SettingsWrapper::getValue(const QString &key, const QVariant &defaultValue) const
{
    return m_settings->value(key, defaultValue);
}

QString SettingsWrapper::getReportPath()
{
    return m_reportPath;
}

bool SettingsWrapper::getAutoTest()
{
    return m_autoTest;
}


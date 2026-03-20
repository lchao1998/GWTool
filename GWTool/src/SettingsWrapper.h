#ifndef SETTINGSWRAPPER_H
#define SETTINGSWRAPPER_H

#include <QObject>

#include <QSettings>
#include <QObject>

class SettingsWrapper : public QObject
{
    Q_OBJECT
public:
    explicit SettingsWrapper(QObject *parent = nullptr);

    Q_INVOKABLE void setValue(const QString &key, const QVariant &value);
    Q_INVOKABLE QVariant getValue(const QString &key, const QVariant &defaultValue = QVariant()) const;

    QString getReportPath();
    bool getAutoTest();
private:
    QSharedPointer<QSettings> m_settings;
    QString m_reportPath;
    bool m_autoTest;
};


#endif // SETTINGSWRAPPER_H

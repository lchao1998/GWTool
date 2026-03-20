#ifndef SCANNERSERIALREADER_H
#define SCANNERSERIALREADER_H
#include <QSharedPointer>
#include <QtSerialPort/QSerialPortInfo>
#include <QtSerialPort/QSerialPort>
#include <QObject>

class ScannerSerialReader : public QObject
{
    Q_OBJECT
public:
    explicit ScannerSerialReader(QSerialPort* serialPort, QObject *parent);
private:
    QSerialPort* m_serialPort;
signals:
    void newDataAvailable(const QByteArray &data);
private slots:
    void handleReadyRead();
};

#endif // SCANNERSERIALREADER_H

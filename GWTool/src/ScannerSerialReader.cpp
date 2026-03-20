#include "ScannerSerialReader.h"

ScannerSerialReader::ScannerSerialReader(QSerialPort* serialPort, QObject *parent): QObject(parent), m_serialPort(serialPort)
{
    connect(m_serialPort, &QSerialPort::readyRead, this, &ScannerSerialReader::handleReadyRead);
}

void ScannerSerialReader::handleReadyRead()
{
    if (m_serialPort->bytesAvailable() > 0) {
        QByteArray data = m_serialPort->readAll();
        emit newDataAvailable(data);
    }
}


#include "AppController.h"
#include <QQmlContext>
#include <QDebug>
#include <chrono>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QJsonArray>
#include <QDateTime>
#include <xlsxdocument.h>
#include <xlsxcellrange.h>
#include <xlsxchart.h>
#include <xlsxformat.h>
#include <QDir>
#include <QUrl>
#include <QByteArray>

#include "Log.h"
#include "crcLib.h"
#include "SettingsWrapper.h"
#include <future>

//struct AutoTestTask {
//    uint8_t     m_taskId;
//    uint8_t     m_serviceId;
//    uint8_t     m_cmdId;
//    std::function<bool(void)> m_func;
//};

const QString GLOBAL_CONSTANT_BUSY = QString("任务执行中...");
const QString GLOBAL_CONSTANT_BUSY_AUTOTEST = QString("自动化测试中...");
using namespace std;
QXLSX_USE_NAMESPACE

class MessageProcessor : public QRunnable {
public:
    MessageProcessor(QSharedPointer<Message> message, AppController* app) : m_message(message), m_app(app) {
        setAutoDelete(true);
    }
    void run() override {
        /// Process the message.
        /// Optional: Notyfy UI or other components ...
        if(m_message->head != MESSAGE_HEAD) return;
        uint32_t crc = crc32(m_message->payload, MESSAGE_PAYLOAD_MAX_SIZE);
        if(crc != m_message->crc){
            QString message = QString("crc failed message id [%1] service id[%2] cmd id[%3] ").arg( m_message->serialNum, m_message->serviceID).arg(m_message->cmdID);
            QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, message));
            return;
            /// TODO requeset again.
        }
        QString msgCmdId = QString(" cmd id [%1]").arg(m_message->cmdID);
        QString msgInfo = QString("Get message id [%1] service id[%2]").arg(m_message->serialNum, m_message->serviceID) + msgCmdId;
        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS),  Q_ARG(QString, msgInfo ));

        QJsonObject jsonObj;
        try {
            if(m_message->payloadLength != 0) {
                QByteArray dataArray = QByteArray::fromRawData((char*)m_message->payload, m_message->payloadLength);
                QString jsonStr = QString::fromUtf8(dataArray);
                QJsonDocument jsonDoc = QJsonDocument::fromJson(jsonStr.toUtf8());
                if(jsonDoc.isNull()){
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "Json: create document failed ...in SERVICE_ID_COMMUNICATION_MANAGER"));
                    return;
                }
                jsonObj = jsonDoc.object();
            }
        } catch (const std::exception& e) {
            QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
            QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
        }

        switch (m_message->serviceID) {
        case SERVICE_ID_COMMUNICATION_MANAGER:
            try {
                if (m_message->cmdID == CMD_ID_HAND_SHAKE && m_message->messageType == RESPONSE_TYPE){
                    QString deviceID, sw , hw;
                    if(jsonObj.contains("deviceId"))
                        deviceID = jsonObj["deviceId"].toString();
                    if(jsonObj.contains("software_version"))
                        sw = jsonObj["software_version"].toString();
                    if(jsonObj.contains("hardware_version"))
                        hw = jsonObj["hardware_version"].toString();
                    QMetaObject::invokeMethod(m_app, "handleConnected", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(QString, deviceID), Q_ARG(QString, sw), Q_ARG(QString, hw));
                } else if(m_message->cmdID == CMD_ID_HEART_BEAT && m_message->messageType == RESPONSE_TYPE) {

                    QMetaObject::invokeMethod(m_app, "handleHeartBeatCounter", Qt::QueuedConnection);
                }
            } catch (const std::exception& e) {
                QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
            }

            break;
        case SERVICE_ID_POWER_TEST:
            if (m_message->cmdID == CMD_ID_POWER_ON_TEST && m_message->messageType == RESPONSE_TYPE){
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_POWER_ON_TEST]Message result field is NULL"));
                        return;
                    }
                    QString mcuAcc, mcuOn, g9x, ec20, mcu;
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("mcu_acc"))
                        mcuAcc = jsonObj["state"].toObject().value("mcu_acc").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("mcu_on"))
                        mcuOn = jsonObj["state"].toObject().value("mcu_on").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("G9X"))
                        g9x = jsonObj["state"].toObject().value("G9X").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("EC20"))
                        ec20 = jsonObj["state"].toObject().value("EC20").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("MCU"))
                        mcu = jsonObj["state"].toObject().value("MCU").toString();
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handlePowerOn", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS),Q_ARG(QString, mcuAcc),Q_ARG(QString, mcuOn), Q_ARG(QString, g9x), Q_ARG(QString, ec20), Q_ARG(QString, mcu));
                    }else {
                        QString g9xError, ec20Error, mcuError;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mpu_error"))
                            g9xError = jsonObj["msg"].toObject().value("mpu_error").toString();
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("EC20_error"))
                            ec20Error = jsonObj["msg"].toObject().value("EC20_error").toString();
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mcu_error"))
                            mcuError = jsonObj["msg"].toObject().value("mcu_error").toString();
                        QMetaObject::invokeMethod(m_app, "handlePowerOn", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),Q_ARG(QString, mcuAcc),Q_ARG(QString, mcuOn),Q_ARG(QString, g9x), Q_ARG(QString, ec20), Q_ARG(QString, mcu),Q_ARG(QString, g9xError), Q_ARG(QString, ec20Error), Q_ARG(QString, mcuError));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            }else if(m_message->cmdID == CMD_ID_ACC_AWAKEN_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_ACC_AWAKEN_TEST]Message result field is NULL"));
                        return;
                    }

                    QString mcuAcc, mcuOn, g9x, ec20, mcu;
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("mcu_acc"))
                        mcuAcc = jsonObj["state"].toObject().value("mcu_acc").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("mcu_on"))
                        mcuOn = jsonObj["state"].toObject().value("mcu_on").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("G9X"))
                        g9x = jsonObj["state"].toObject().value("G9X").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("EC20"))
                        ec20 = jsonObj["state"].toObject().value("EC20").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("MCU"))
                        mcu = jsonObj["state"].toObject().value("MCU").toString();
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleAccAwaken", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS),Q_ARG(QString, mcuAcc),Q_ARG(QString, mcuOn), Q_ARG(QString, g9x), Q_ARG(QString, ec20), Q_ARG(QString, mcu));
                    }else {
                        QString g9xError, ec20Error, mcuError;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mpu_error"))
                            g9xError = jsonObj["msg"].toObject().value("mpu_error").toString();
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("EC20_error"))
                            ec20Error = jsonObj["msg"].toObject().value("EC20_error").toString();
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mcu_error"))
                            mcuError = jsonObj["msg"].toObject().value("mcu_error").toString();
                        QMetaObject::invokeMethod(m_app, "handleAccAwaken", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),Q_ARG(QString, mcuAcc),Q_ARG(QString, mcuOn), Q_ARG(QString, g9x), Q_ARG(QString, ec20), Q_ARG(QString, mcu),Q_ARG(QString, g9xError), Q_ARG(QString, ec20Error), Q_ARG(QString, mcuError));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            }else if(m_message->cmdID == CMD_ID_MSG_AWAKEN_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_MSG_AWAKEN_TEST]Message result field is NULL"));
                        return;
                    }
                    QString mcuAcc, mcuOn, g9x, ec20, mcu;
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("mcu_acc"))
                        mcuAcc = jsonObj["state"].toObject().value("mcu_acc").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("mcu_on"))
                        mcuOn = jsonObj["state"].toObject().value("mcu_on").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("G9X"))
                        g9x = jsonObj["state"].toObject().value("G9X").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("EC20"))
                        ec20 = jsonObj["state"].toObject().value("EC20").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("MCU"))
                        mcu = jsonObj["state"].toObject().value("MCU").toString();
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleMsgAwaken", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(QString, mcuAcc),Q_ARG(QString, mcuOn), Q_ARG(QString, g9x), Q_ARG(QString, ec20), Q_ARG(QString, mcu));
                    }else {
                        QString g9xError, ec20Error, mcuError;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mpu_error"))
                            g9xError = jsonObj["msg"].toObject().value("mpu_error").toString();
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("EC20_error"))
                            ec20Error = jsonObj["msg"].toObject().value("EC20_error").toString();
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mcu_error"))
                            mcuError = jsonObj["msg"].toObject().value("mcu_error").toString();
                        QMetaObject::invokeMethod(m_app, "handleMsgAwaken", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),Q_ARG(QString, mcuAcc),Q_ARG(QString, mcuOn), Q_ARG(QString, g9x), Q_ARG(QString, ec20), Q_ARG(QString, mcu),Q_ARG(QString, g9xError), Q_ARG(QString, ec20Error), Q_ARG(QString, mcuError));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            }else if(m_message->cmdID == CMD_ID_BACKUP_BATTERY_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_BACKUP_BATTERY_TEST]Message result field is NULL"));
                        return;
                    }
                    if(result.contains("success")){
                        QString powerState;
                        if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("power_state"))
                            powerState= jsonObj["state"].toObject().value("power_state").toString();
                        QMetaObject::invokeMethod(m_app, "handleBackupBattery", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS));
                    }else {
                        QMetaObject::invokeMethod(m_app, "handleBackupBattery", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            }else if(m_message->cmdID == CMD_ID_WATCH_DOG_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_WATCH_DOG_TEST]Message result field is NULL"));
                        return;
                    }
                    if(result.contains("success")){

                        QMetaObject::invokeMethod(m_app, "handleWatchDog", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS));
                    }else {
                        QString g9xError, ec20Error, mcuError;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mpu_error"))
                            g9xError = jsonObj["msg"].toObject().value("mpu_error").toString();
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("EC20_error"))
                            ec20Error = jsonObj["msg"].toObject().value("EC20_error").toString();
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mcu_error"))
                            mcuError = jsonObj["msg"].toObject().value("mcu_error").toString();
                        QMetaObject::invokeMethod(m_app, "handleWatchDog", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),Q_ARG(QString, g9xError), Q_ARG(QString, ec20Error), Q_ARG(QString, mcuError));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            }else if(m_message->cmdID == CMD_ID_BAKUP_BATTERY_CHARGE_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_BAKUP_BATTERY_CHARGE_TEST]Message result field is NULL"));
                        return;
                    }
                    if(result.contains("success")){

                        QMetaObject::invokeMethod(m_app, "handleBatteryCharge", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS));
                    }else {
                        QString error;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error"))
                            error = jsonObj["msg"].toObject().value("error").toString();
                        QMetaObject::invokeMethod(m_app, "handleBatteryCharge", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            }

            break;
        case SERVICE_ID_COMMUNICATION_TEST:
            if(m_message->cmdID == CMD_ID_4G_G9X_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_4G_G9X_TEST]Message result field is NULL"));
                        return;
                    }
                    QString eth, uart;
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("eth_comm"))
                        eth = jsonObj["state"].toObject().value("eth_comm").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("uart_comm"))
                        uart = jsonObj["state"].toObject().value("uart_comm").toString();
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handle4GG9XConnect", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(QString, eth), Q_ARG(QString, uart));
                    }else {
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handle4GG9XConnect", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, eth), Q_ARG(QString, uart), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            } else if(m_message->cmdID == CMD_ID_WIFI_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_WIFI_TEST]Message result field is NULL"));
                        return;
                    }
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleWifiConnect", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS));
                    }else {
                        QMetaObject::invokeMethod(m_app, "handleWifiConnect", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            } else if(m_message->cmdID == CMD_ID_DIAL_UP_TEST && m_message->messageType == RESPONSE_TYPE) {

                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_DIAL_UP_TEST]Message result field is NULL"));
                        return;
                    }
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleDialUp", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS));
                    }else {
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleDialUp", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            } else if(m_message->cmdID == CMD_ID_T1_NETWORK_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_T1_NETWORK_TEST]Message result field is NULL"));
                        return;
                    }

                    QString t11, t12, t13, t14;
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("T1_1"))
                        t11 = jsonObj["state"].toObject().value("T1_1").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("T1_2"))
                        t12 = jsonObj["state"].toObject().value("T1_2").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("T1_3"))
                        t13 = jsonObj["state"].toObject().value("T1_3").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("T1_4"))
                        t14 = jsonObj["state"].toObject().value("T1_4").toString();

                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleT1", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(QString,t11), Q_ARG(QString,t12), Q_ARG(QString,t13), Q_ARG(QString,t14));
                    }else {
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleT1", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString,t11), Q_ARG(QString,t12), Q_ARG(QString,t13), Q_ARG(QString,t14), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }

            } else if(m_message->cmdID == CMD_ID_CAN_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_CAN_TEST]Message result field is NULL"));
                        return;
                    }

                    QString can1, can2, can3, can4, can5, can6;
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("can1"))
                        can1 = jsonObj["state"].toObject().value("can1").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("can2"))
                        can2 = jsonObj["state"].toObject().value("can2").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("can3"))
                        can3 = jsonObj["state"].toObject().value("can3").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("can4"))
                        can4 = jsonObj["state"].toObject().value("can4").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("can5"))
                        can5 = jsonObj["state"].toObject().value("can5").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("can6"))
                        can6 = jsonObj["state"].toObject().value("can6").toString();

                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleCan", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(QString,can1), Q_ARG(QString,can2), Q_ARG(QString,can3), Q_ARG(QString,can4), Q_ARG(QString,can5), Q_ARG(QString,can6));
                    }else {
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleCan", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString,can1), Q_ARG(QString,can2), Q_ARG(QString,can3), Q_ARG(QString,can4), Q_ARG(QString,can5), Q_ARG(QString,can6), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }

            } else if(m_message->cmdID == CMD_ID_LIN_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_LIN_TEST]Message result field is NULL"));
                        return;
                    }
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleLin", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS));
                    }else {
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleLin", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleLin", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }

            } else if(m_message->cmdID == CMD_ID_USB_NETWORK_CARD_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_USB_NETWORK_CARD_TEST]Message result field is NULL"));
                        return;
                    }
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleUsbNetwork", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS));
                    }else {
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleUsbNetwork", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            }

            break;
        case SERVICE_ID_IO_TEST:
            if(m_message->cmdID == CMD_ID_HIGH_LEVELS_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_HIGH_LEVELS_TEST]Message result field is NULL"));
                        return;
                    }
                    QString gpio1, gpio2, gpio3, gpio4;
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("GPIO_1"))
                        gpio1 = jsonObj["state"].toObject().value("GPIO_1").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("GPIO_2"))
                        gpio2 = jsonObj["state"].toObject().value("GPIO_2").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("GPIO_3"))
                        gpio3 = jsonObj["state"].toObject().value("GPIO_3").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("GPIO_4"))
                        gpio4 = jsonObj["state"].toObject().value("GPIO_4").toString();
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleLevel", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(int, 0), Q_ARG(QString, gpio1), Q_ARG(QString, gpio2), Q_ARG(QString, gpio3), Q_ARG(QString, gpio4));
                    }else {
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleLevel", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(int, 0), Q_ARG(QString, gpio1), Q_ARG(QString, gpio2), Q_ARG(QString, gpio3), Q_ARG(QString, gpio4), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            } else if(m_message->cmdID == CMD_ID_LOW_LEVELS_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_LOW_LEVELS_TEST]Message result field is NULL"));
                        return;
                    }
                    QString gpio1, gpio2, gpio3, gpio4;
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("GPIO_1"))
                        gpio1 = jsonObj["state"].toObject().value("GPIO_1").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("GPIO_2"))
                        gpio2 = jsonObj["state"].toObject().value("GPIO_2").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("GPIO_3"))
                        gpio3 = jsonObj["state"].toObject().value("GPIO_3").toString();
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("GPIO_4"))
                        gpio4 = jsonObj["state"].toObject().value("GPIO_4").toString();
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleLevel", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(int, 1), Q_ARG(QString, gpio1), Q_ARG(QString, gpio2), Q_ARG(QString, gpio3), Q_ARG(QString, gpio4));
                    }else {
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleLevel", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(int, 1), Q_ARG(QString, gpio1), Q_ARG(QString, gpio2), Q_ARG(QString, gpio3), Q_ARG(QString, gpio4), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            } else if(m_message->cmdID == CMD_ID_ADC_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_LOW_LEVELS_TEST]Message result field is NULL"));
                        return;
                    }
                    QString voltage;
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("voltage"))
                        voltage = jsonObj["state"].toObject().value("voltage").toString();
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleAdc", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(QString, voltage));
                    }else {
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleAdc", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, voltage), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            } else if(m_message->cmdID == CMD_ID_CONNECT_IO_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_CONNECT_IO_TEST]Message result field is NULL"));
                        return;
                    }

                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleIoTestDeviceResult", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS));
                    }else {
                        QString ec20High,ec20Low,g9xHigh,g9xLow;
                        if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("ec20_io_out_high"))
                            ec20High = jsonObj["state"].toObject().value("ec20_io_out_high").toString();
                        if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("ec20_io_out_low"))
                            ec20Low = jsonObj["state"].toObject().value("ec20_io_out_low").toString();
                        if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("g9x_io_out_high"))
                            g9xHigh = jsonObj["state"].toObject().value("g9x_io_out_high").toString();
                        if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("g9x_io_out_low"))
                            g9xLow = jsonObj["state"].toObject().value("g9x_io_out_low").toString();
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleIoTestDeviceResult", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, ec20High), Q_ARG(QString, ec20Low), Q_ARG(QString, g9xHigh), Q_ARG(QString, g9xLow), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            }
            break;
        case SERVICE_ID_ANTENNA_TEST:
            if(m_message->cmdID == CMD_ID_ANTENNA_CONNECT_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_ANTENNA_CONNECT_TEST]Message result field is NULL"));
                        return;
                    }
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleAntenna", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(int, 0));
                    }else {
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleAntenna", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(int, 0), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            } else if(m_message->cmdID == CMD_ID_ANTENNA_OPEN_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_ANTENNA_OPEN_TEST]Message result field is NULL"));
                        return;
                    }
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleAntenna", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(int, 1));
                    }else {
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleAntenna", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(int, 1), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            } else if(m_message->cmdID == CMD_ID_ANTENNA_SHORT_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_ANTENNA_SHORT_TEST]Message result field is NULL"));
                        return;
                    }
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleAntenna", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(int, 2));
                    }else {
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleAntenna", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(int, 2), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            }
            break;
        case SERVICE_ID_GNSS_TEST:
            if(m_message->cmdID == CMD_ID_SEARCH_SATELLITE_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_SEARCH_SATELLITE_TEST]Message result field is NULL"));
                        return;
                    }
                    QString starNum = UNKNOWN_MESSAGE;
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("star_num"))
                        starNum = jsonObj["state"].toObject().value("star_num").toString();
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleSearchSatellite", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(QString, starNum));
                    }else {
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleSearchSatellite", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),Q_ARG(QString, starNum), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            }
            break;
        case SERVICE_ID_EXTERNAL_STORAGE_TEST:
            if(m_message->cmdID == CMD_ID_SD_CARD_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_SD_CARD_TEST]Message result field is NULL"));
                        return;
                    }
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleSDCard", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS));
                    }else {
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleSDCard", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            }
            break;
        case SERVICE_ID_HSM_TEST:
            if(m_message->cmdID == CMD_ID_HSM_CHIP_ID_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_HSM_ENCRYPTION_TEST]Message result field is NULL"));
                        return;
                    }

                    QString chipId;
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("hsm_id"))
                        chipId = jsonObj["state"].toObject().value("hsm_id").toString();

                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleHsmChipId", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(QString, chipId));
                    }else {
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleHsmChipId", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, chipId), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            }
            break;
        case SERVICE_ID_OFFLINE_SETTING:
            if(m_message->cmdID == CMD_ID_SET_DEVICE_ID_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_SET_DEVICE_ID_TEST]Message result field is NULL"));
                        return;
                    }
                    if(result.contains("success")){
                        QString deviceId;
                        if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("deviceId"))
                            deviceId = jsonObj["state"].toObject().value("deviceId").toString();
                        QMetaObject::invokeMethod(m_app, "handleDeviceIdSetting", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(QString, deviceId));
                    }else {
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleDeviceIdSetting", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, ""), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            } else if(m_message->cmdID == CMD_ID_SET_HW_TEST && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_SET_HW_TEST]Message result field is NULL"));
                        return;
                    }
                    if(result.contains("success")){
                        QString hw;
                        if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("hardware_version"))
                            hw = jsonObj["state"].toObject().value("hardware_version").toString();
                        QMetaObject::invokeMethod(m_app, "handleHwSetting", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(QString, hw));
                    }else {
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleHwSetting", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, ""), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            }
            break;
        case SERVICE_ID_CONTROL_MANAGE:
            if(m_message->cmdID == CMD_ID_EC20_GPIO3_LEVEL && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_SET_HW_TEST]Message result field is NULL"));
                        return;
                    }
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleEc20GPIO3DeviceResult", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS));
                    }else {
                        QString error = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            error = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleEc20GPIO3DeviceResult", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, error));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            }
            break;
        case SERVICE_ID_FIXTURE_CONTROL_MANAGER:
            if(m_message->cmdID == CMD_ID_FIXTURE_POWER_CONTROL && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_FIXTURE_POWER_CONTROL]Message result field is NULL"));
                        return;
                    }
                    QString retAcc = UNKNOWN_MESSAGE, retOn = UNKNOWN_MESSAGE, retKl30 = UNKNOWN_MESSAGE;
                    if((jsonObj.contains("ctrl_cmd_return") && jsonObj["ctrl_cmd_return"].toObject().contains("acc"))){
                        retAcc = jsonObj["ctrl_cmd_return"].toObject().value("acc").toString();
                    }
                    if((jsonObj.contains("ctrl_cmd_return") && jsonObj["ctrl_cmd_return"].toObject().contains("on"))){
                        retOn = jsonObj["ctrl_cmd_return"].toObject().value("on").toString();
                    }
                    if((jsonObj.contains("ctrl_cmd_return") && jsonObj["ctrl_cmd_return"].toObject().contains("kl30"))){
                        retKl30 = jsonObj["ctrl_cmd_return"].toObject().value("kl30").toString();
                    }

                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleFixturePowerControl", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(QString, retAcc), Q_ARG(QString, retOn), Q_ARG(QString, retKl30));
                    }else {
                        QString mpuError = UNKNOWN_MESSAGE, mcuError = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mpu_error"))
                            mpuError = jsonObj["msg"].toObject().value("mpu_error").toString();
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mcu_error"))
                            mcuError = jsonObj["msg"].toObject().value("mcu_error").toString();
                        QMetaObject::invokeMethod(m_app, "handleFixturePowerControl", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, retAcc), Q_ARG(QString, retOn), Q_ARG(QString, retKl30), Q_ARG(QString, mpuError), Q_ARG(QString, mcuError));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            } else if(m_message->cmdID == CMD_ID_FIXTURE_IO_CONTROL && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_FIXTURE_IO_CONTROL]Message result field is NULL"));
                        return;
                    }
                    QString levelType;
                    if((jsonObj.contains("ctrl_cmd_return") && jsonObj["ctrl_cmd_return"].toObject().contains("io_ctrl"))){
                        levelType = jsonObj["ctrl_cmd_return"].toObject().value("io_ctrl").toString();

                        if(result.contains("success")){
                            if(levelType == "high"){
                                QMetaObject::invokeMethod(m_app, "handleHighLevelFixtureResult", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS));
                            }else if(levelType == "low"){
                                QMetaObject::invokeMethod(m_app, "handleLowLevelFixtureResult", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS));
                            }
                        }else {
                            QString mpuError = UNKNOWN_MESSAGE, mcuError = UNKNOWN_MESSAGE;
                            if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mpu_error"))
                                mpuError = jsonObj["msg"].toObject().value("mpu_error").toString();
                            if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mcu_error"))
                                mcuError = jsonObj["msg"].toObject().value("mcu_error").toString();
                            if(levelType == "high"){
                                QMetaObject::invokeMethod(m_app, "handleHighLevelFixtureResult", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, mpuError), Q_ARG(QString, mcuError));
                            } else if(levelType == "low") {
                                QMetaObject::invokeMethod(m_app, "handleLowLevelFixtureResult", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, mpuError), Q_ARG(QString, mcuError));
                            }

                        }
                    }

                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            } else if(m_message->cmdID == CMD_ID_FIXTURE_G9_SYS_WAKE0_CONTROL && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_FIXTURE_G9_SYS_WAKE0_CONTROL]Message result field is NULL"));
                        return;
                    }


                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleG9SysWake0CtlFixtureResult", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS));
                    }else {
                        QString mpuError = UNKNOWN_MESSAGE, mcuError = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mpu_error"))
                            mpuError = jsonObj["msg"].toObject().value("mpu_error").toString();
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mcu_error"))
                            mcuError = jsonObj["msg"].toObject().value("mcu_error").toString();
                        QMetaObject::invokeMethod(m_app, "handleG9SysWake0CtlFixtureResult", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, mpuError), Q_ARG(QString, mcuError));
                    }


                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            } else if(m_message->cmdID == CMD_ID_FIXTURE_BACKUP_BATTERY_CONTROL && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_FIXTURE_G9_SYS_WAKE0_CONTROL]Message result field is NULL"));
                        return;
                    }
                    QString cmdResult = UNKNOWN_MESSAGE;
                    if((jsonObj.contains("ctrl_cmd_return") && jsonObj["ctrl_cmd_return"].toObject().contains("switch")))
                        cmdResult = jsonObj["ctrl_cmd_return"].toObject().value("switch").toString();

                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleBackupBatteryFixture", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(QString, cmdResult));
                    }else {
                        QString mpuError = UNKNOWN_MESSAGE, mcuError = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mpu_error"))
                            mpuError = jsonObj["msg"].toObject().value("mpu_error").toString();
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mcu_error"))
                            mcuError = jsonObj["msg"].toObject().value("mcu_error").toString();
                        QMetaObject::invokeMethod(m_app, "handleBackupBatteryFixture", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, cmdResult), Q_ARG(QString, mpuError), Q_ARG(QString, mcuError));
                    }

                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            }else if(m_message->cmdID == CMD_ID_FIXTURE_ANTENNA_CONTROL && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_FIXTURE_G9_SYS_WAKE0_CONTROL]Message result field is NULL"));
                        return;
                    }

                    QString shortResult = UNKNOWN_MESSAGE;
                    if((jsonObj.contains("ctrl_cmd_return") && jsonObj["ctrl_cmd_return"].toObject().contains("short")))
                        shortResult = jsonObj["ctrl_cmd_return"].toObject().value("short").toString();

                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleAntenaFixture", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(QString, shortResult));
                    }else {
                        QString mpuError = UNKNOWN_MESSAGE, mcuError = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mpu_error"))
                            mpuError = jsonObj["msg"].toObject().value("mpu_error").toString();
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mcu_error"))
                            mcuError = jsonObj["msg"].toObject().value("mcu_error").toString();
                        QMetaObject::invokeMethod(m_app, "handleAntenaFixture", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),Q_ARG(QString, shortResult),  Q_ARG(QString, mpuError), Q_ARG(QString, mcuError));
                    }


                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            } else if(m_message->cmdID == CMD_ID_FIXTURE_CAN_CONTROL && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_FIXTURE_CAN_CONTROL]Message result field is NULL"));
                        return;
                    }

                    QString activeResult = UNKNOWN_MESSAGE;
                    if((jsonObj.contains("ctrl_cmd_return") && jsonObj["ctrl_cmd_return"].toObject().contains("active")))
                        activeResult = jsonObj["ctrl_cmd_return"].toObject().value("active").toString();

                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleCanFixture", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(QString, activeResult));
                    }else {

                        QString erroMsg = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            erroMsg = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleCanFixture", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, activeResult), Q_ARG(QString, erroMsg));
                    }

                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            }
            else if(m_message->cmdID == CMD_ID_FIXTURE_LIN_CONTROL && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_FIXTURE_LIN_CONTROL]Message result field is NULL"));
                        return;
                    }

                    QString activeResult = UNKNOWN_MESSAGE;
                    if((jsonObj.contains("ctrl_cmd_return") && jsonObj["ctrl_cmd_return"].toObject().contains("active")))
                        activeResult = jsonObj["ctrl_cmd_return"].toObject().value("active").toString();

                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleLinFixture", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(QString, activeResult));
                    }else {

                        QString erroMsg = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("error_msg"))
                            erroMsg = jsonObj["msg"].toObject().value("error_msg").toString();
                        QMetaObject::invokeMethod(m_app, "handleLinFixture", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, activeResult), Q_ARG(QString, erroMsg));
                    }

                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            }
            break;
        case SERVICE_ID_FIXTURE_COMMUNICAT_MANAGER:
            try {
                if (m_message->cmdID == CMD_ID_FIXTURE_HAND_SHAKE && m_message->messageType == RESPONSE_TYPE){
                    QMetaObject::invokeMethod(m_app, "handleFixtureConnected", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS));
                } else if(m_message->cmdID == CMD_ID_FIXTURE_HEART_BEAT && m_message->messageType == RESPONSE_TYPE) {

                    QMetaObject::invokeMethod(m_app, "handleFixtureHeartBeatCounter", Qt::QueuedConnection);
                }
            } catch (const std::exception& e) {
                QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
            }

            break;
        case SERVICE_ID_FIXTURE_CHECK_MANAGER:
            if(m_message->cmdID == CMD_ID_FIXTURE_CHECK_STANDBY_ELEC && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_FIXTURE_CHECK_STANDBY_ELEC]Message result field is NULL"));
                        return;
                    }
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleFixtureStandByElecControl", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS));
                    }else {
                        QString mpuError = UNKNOWN_MESSAGE, mcuError = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mpu_error"))
                            mpuError = jsonObj["msg"].toObject().value("mpu_error").toString();
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mcu_error"))
                            mcuError = jsonObj["msg"].toObject().value("mcu_error").toString();
                        QMetaObject::invokeMethod(m_app, "handleFixtureStandByElecControl", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, mpuError), Q_ARG(QString, mcuError));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            } else if(m_message->cmdID == CMD_ID_FIXTURE_CHECK_G9_SYS_WAKE1 && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_FIXTURE_CHECK_G9_SYS_WAKE1]Message result field is NULL"));
                        return;
                    }
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleG9SysWake1FixtureResult", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS));
                    }else {
                        QString g9xSysWake1 = UNKNOWN_MESSAGE;
                        QString mpuError = UNKNOWN_MESSAGE;
                        QString mcuError = UNKNOWN_MESSAGE;
                        if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("G9_SYS_WAKE1"))
                            g9xSysWake1 = jsonObj["state"].toObject().value("G9_SYS_WAKE1").toString();
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mpu_error"))
                            mpuError = jsonObj["msg"].toObject().value("mpu_error").toString();
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mcu_error"))
                            mcuError = jsonObj["msg"].toObject().value("mcu_error").toString();
                        QMetaObject::invokeMethod(m_app, "handleG9SysWake1FixtureResult", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, g9xSysWake1), Q_ARG(QString, mpuError), Q_ARG(QString, mcuError));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            } else if(m_message->cmdID == CMD_ID_FIXTURE_CHECK_G9_SYS_WAKE0 && m_message->messageType == RESPONSE_TYPE) {
                try {
                    QString result;
                    if(jsonObj.contains("result"))
                        result = jsonObj["result"].toString();
                    if(result.isEmpty()){
                        QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, "[CMD_ID_FIXTURE_CHECK_G9_SYS_WAKE0]Message result field is NULL"));
                        return;
                    }
                    QString wakeup = UNKNOWN_MESSAGE;
                    if(jsonObj.contains("state") && jsonObj["state"].toObject().contains("G9_SYS_WAKE0"))
                        wakeup = jsonObj["state"].toObject().value("G9_SYS_WAKE0").toString();
                    if(result.contains("success")){
                        QMetaObject::invokeMethod(m_app, "handleG9SysWake0FixtureResult", Qt::QueuedConnection, Q_ARG(int, RequestResult::SUCCESS), Q_ARG(QString, wakeup));
                    }else {

                        QString mpuError = UNKNOWN_MESSAGE;
                        QString mcuError = UNKNOWN_MESSAGE;


                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mpu_error"))
                            mpuError = jsonObj["msg"].toObject().value("mpu_error").toString();
                        if(jsonObj.contains("msg") && jsonObj["msg"].toObject().contains("mcu_error"))
                            mcuError = jsonObj["msg"].toObject().value("mcu_error").toString();
                        QMetaObject::invokeMethod(m_app, "handleG9SysWake0FixtureResult", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED), Q_ARG(QString, wakeup), Q_ARG(QString, mpuError), Q_ARG(QString, mcuError));
                    }
                } catch (const std::exception& e) {
                    QString errorMsg = QString("Handle message [serverID:%1][cmdID:%2] error [%1]").arg(m_message->serviceID, m_message->cmdID).arg(e.what());
                    QMetaObject::invokeMethod(m_app, "handleMessage", Qt::QueuedConnection, Q_ARG(int, RequestResult::FAILED),  Q_ARG(QString, errorMsg));
                }
            }
            break;
        default:
            break;
        }
    }
private:
    QSharedPointer<Message> m_message;
    AppController* m_app;
};

class MessageWorker : public QThread {
public:
    MessageWorker(AppController* app): m_appController(app){

    }
    void run() override {
        while (m_running) {
            if(m_appController && m_appController->checkThreadPoolIdle()) {
                QSharedPointer<Message> msg = m_appController->getMessage();
                if(msg)
                {
                    //QSharedPointer<MessageProcessor> process = QSharedPointer<MessageProcessor>::create(msg, m_appController);
                    MessageProcessor *process = new MessageProcessor(msg, m_appController);
                    if(process){
                        m_appController->starProcess(process);
                    }
                }
            }
            QThread::msleep(100);
        }
    }
    void stop(){
        m_running = false;
    }
private:
    bool m_running = true;
    AppController* m_appController;
};

AppController &AppController::getInstance()
{
    static AppController instance;
    return instance;
}

void AppController::initQMLEngineContext(QQmlEngine *engine)
{
    if (!engine) return;
    QQmlContext *rootContext = engine->rootContext();
    if (!rootContext) return;
    rootContext->setContextProperty("logModel", logModel());
    rootContext->setContextProperty("app", this);
    //SettingsWrapper *settings = new SettingsWrapper(this);
    m_appSettings = QSharedPointer<SettingsWrapper>::create(this);
    rootContext->setContextProperty("appSettings", m_appSettings.get());

}

bool AppController::connectServer(const QString &ip, const QString & port)
{
    if(m_connectState == RequestResult::SUCCESS){
        connectStateChanged(RequestResult::SUCCESS, m_deviceId, m_sw, m_hw);
        return true;
    }
    /// TODO:Check the IP and port.
    if (ip.isEmpty()) {
        appLog(QString("输入IP地址错误 ..."));
        return false;
    }
    if(port.isEmpty()){
        appLog(QString("输入端口号错误 ..."));
        return false;
    }
    m_serverAddr = QHostAddress(ip);
    m_serverIP = ip;
    m_serverPort = port.toUInt();

    if(m_connectState == RequestResult::TESTING) {
        appLog(QString("任务执行中,请稍后再试 ..."));
        return false;
    }
    appLog(QString("[提示]等待连接待测设备 ..."), LogColor::COLOR_TIPS);
    m_connectState = RequestResult::TESTING;
    //requestConnect();
    //m_connectTimeOutCheck->start();
    //appLog("开启连接超时监测 ...");
    appLog(QString("Start connection timeout listening ..."),LogColor::COLOR_INFO, false);

    return true;
}

bool AppController::connectFixtureServer(const QString &ip, const QString &port)
{
    if( m_fixtureConnectState == RequestResult::SUCCESS) {
        fixtureConnectStateChanged(RequestResult::SUCCESS);
        return true;
    }
    /// TODO:Check the IP and port.
    if (ip.isEmpty()) {
        appLog(QString("输入IP地址错误 ..."));
        return false;
    }
    if(port.isEmpty()){
        appLog(QString("输入端口号错误 ..."));
        return false;
    }
    m_fixtureServerIP = ip;
    m_fixtureServerPort = port.toUInt();
    m_fixtureServerAddr = QHostAddress(ip);
    if(m_fixtureConnectState == RequestResult::TESTING) {
        appLog(QString("任务执行中,请稍后再试 ..."));
        return false;
    }
    appLog(QString("[提示]等待连接夹具设备 ..."), LogColor::COLOR_TIPS);
    m_fixtureConnectState = RequestResult::TESTING;
    //requestFixtureConnect();
    return true;
}

bool AppController::disConnectServer()
{
    if(m_connectState == RequestResult::SUCCESS) {
        if(checkExistTaskRunning()){
            appLog(QString("任务进行中,禁止断开!!!请稍后再试! ..."), LogColor::COLOR_WARNING);
            return false;
        }
        appLog(QString("连接已断开..."), LogColor::COLOR_WARNING);
        setConnectState(RequestResult::FAILED);
    }
    return true;
}

bool AppController::powerOnTest(void)
{
    //std::lock_guard<std::mutex> lk(m_autoTestMutex);
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit powerOnChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    requestPowerOn();
    setPowerOn(RequestResult::TESTING);
    return true;
}

bool AppController::standbyTest()
{
    //std::lock_guard<std::mutex> lk(m_autoTestMutex);
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit standbyTestStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }

    //requestStandby();
    setStandbyTestState(RequestResult::TESTING);
    requestStandbyControl(false);
    return true;
}

bool AppController::accAwakenTest()
{
    //std::lock_guard<std::mutex> lk(m_autoTestMutex);
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit accAwakenTestStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    m_bAccAwakenTesting = true;
    requestAccAwaken(TEST_STEP_01);
    setAccAwakenTestState(RequestResult::TESTING);
    return true;
}

bool AppController::msgAwakenTest()
{
    //std::lock_guard<std::mutex> lk(m_autoTestMutex);
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit msgAwakenTestStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    m_bMsgAwakenTesting = true;
    requestMsgAwaken(TEST_STEP_01);
    setMsgAwakenTestState(RequestResult::TESTING);
    return true;
}

bool AppController::connect4GG9XTest()
{
    //std::lock_guard<std::mutex> lk(m_autoTestMutex);
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit connect4GG9XTestStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    request4gg9xConnect();
    setConnect4GG9XTestState(RequestResult::TESTING);
    return true;
}

bool AppController::usbNetworkTest()
{
    //std::lock_guard<std::mutex> lk(m_autoTestMutex);
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit usbNetWorkTestStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    requestUsbNetwork();
    setUsbNetWorkTestState(RequestResult::TESTING);
    return true;
}

bool AppController::wifiConnectTest()
{
    //std::lock_guard<std::mutex> lk(m_autoTestMutex);
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit wifiTestStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    requestWifiConnect();
    setWifiTestState(RequestResult::TESTING);
    return true;
}

bool AppController::backupBatteryTest()
{
    //std::lock_guard<std::mutex> lk(m_autoTestMutex);
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit backupBatteryTestStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    //requestBackupBattery();
    setBackupBatteryTestState(RequestResult::TESTING);
    requestBackupBatteryFixture("true");

    return true;
}

bool AppController::sdCardTest()
{
    //std::lock_guard<std::mutex> lk(m_autoTestMutex);
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit sdCardTestStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    requestSdCard();
    setSdCardTestState(RequestResult::TESTING);

    return true;
}

bool AppController::hsmEncryptionTest()
{
    //std::lock_guard<std::mutex> lk(m_autoTestMutex);
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit hsmEncryptionTestStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    requestHsmEncryption();
    setHsmEncryptionTestState(RequestResult::TESTING);

    return true;
}

bool AppController::hsmChipIdTest()
{
    //std::lock_guard<std::mutex> lk(m_autoTestMutex);
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit hsmChipIdTestStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    requestHsmChipId();
    setHsmChipIdTestState(RequestResult::TESTING);

    return true;
}

bool AppController::watchDogTest()
{
    //std::lock_guard<std::mutex> lk(m_autoTestMutex);
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit watchDogTestStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    m_bWatchDogTesting = true;
    //requestWatchDog(TEST_STEP_01);
    setWatchDogTestStateEx(RequestResult::TESTING);

    // v2.0 requirement.
    QTimer::singleShot(TASK_WATCH_DOG_TIMEOUT, [&](){
        if(checkConnect()){
            // success
            setWatchDogTestStateEx(RequestResult::SUCCESS);
        }else {
            // FAIL
            setWatchDogTestStateEx(RequestResult::FAILED);
        }
    });

    return true;
}

bool AppController::hwSettingTest(const QString& hw)
{
    //std::lock_guard<std::mutex> lk(m_autoTestMutex);
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit hwSettingTestStateChanged(RequestResult::DISCONNECT, hw);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    setHwSettingTestState(RequestResult::TESTING);
    requestSetHw(hw);
    return true;
}

bool AppController::deviceIdSettingTest(const QString& deviceId)
{
    //std::lock_guard<std::mutex> lk(m_autoTestMutex);
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit deviceIdSettingTestStateChanged(RequestResult::DISCONNECT, deviceId);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    setDeviceIdSettingTestState(RequestResult::TESTING);
    requestSetDeviceId(deviceId);
    return true;
}

bool AppController::exportReport(const QString &savePath)
{

    if(m_exportWorker->isRunning()){
        appLog(QString("The export task is running..."), LogColor::COLOR_WARNING);
        return false;
    }

    if(savePath.isEmpty()) return false;
    QDateTime dateTime = QDateTime::currentDateTime();
    QDir folderDir = savePath;

    // 检查文件夹是否存在
    if (!folderDir.exists()) {
        // 文件夹不存在，尝试创建
        if (folderDir.mkpath(".")) {
            appLog(QString("文件夹已创建：%1").arg(folderDir.path()), LogColor::COLOR_INFO, false);
        } else {
            appLog(QString("无法已创建：%1").arg(folderDir.path()), LogColor::COLOR_INFO, false);
        }
    } else {
        appLog(QString("文件夹已创建：%1").arg(folderDir.path()), LogColor::COLOR_INFO, false);
    }
    m_reportDir = folderDir.path();
    m_reportPath = folderDir.filePath( dateTime.toString("网关测试报告_yyyyMMdd_hhmmss_zzz") + QString(".xlsx"));

    m_reportPath.replace("\\", "/");

    m_exportWorker->start();
    appLog(QString("开始导出报告 ..."), LogColor::COLOR_INFO);
    appLog(QString("开始导出日志 ..."), LogColor::COLOR_INFO);
    return true;
}

bool AppController::canNetworkTest()
{
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit canTestStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    setCanTestState(RequestResult::TESTING);
    requestCanFixture("true");


    return true;
}

bool AppController::t1NetworkTest()
{
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit t1TestStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    requestT1();
    setT1TestState(RequestResult::TESTING);

    return true;
}

bool AppController::dialNetworkTest()
{
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit dialTestStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    requestDial();
    setDialTestState(RequestResult::TESTING);

    return true;
}

bool AppController::searchSatelliteTest()
{
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit searchSatelliteTestStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    requestSearchSatellite();
    setSearchSatelliteTestState(RequestResult::TESTING);

    return true;
}

bool AppController::highLevelTest()
{
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit highLevelStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    requestHighLevel();
    setHighLevelState(RequestResult::TESTING);
    return true;
}

bool AppController::lowLevelTest()
{
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit lowLevelStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    requestLowLevel();
    setLowLevelState(RequestResult::TESTING);
    return true;
}

bool AppController::adcTest()
{
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit adcTestStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    requestAdc();
    setAdcTestState(RequestResult::TESTING);
    return true;
}

bool AppController::antennaOpenTest()
{
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit antennaConnectStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    requestAntennaOpen();
    setAntennaOpenState(RequestResult::TESTING);
    return true;
}

bool AppController::antennaShortTest()
{
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit antennaShortStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    //requestAntennaShort();
    requestAntennaShortFixture("true");
    setAntennaShortState(RequestResult::TESTING);
    return true;
}

bool AppController::antennaConnectTest()
{
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit antennaConnectStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    requestAntennaConnect();
    setAntennaConnectState(RequestResult::TESTING);
    return true;
}

bool AppController::linTest()
{
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit linStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    //requestLin();
    requestLinFixture("true");
    setLinState(RequestResult::TESTING);
    return true;
}

bool AppController::batteryChargeTest()
{
    if(!checkSingleTest())return false;
    if(!checkConnect()){
        emit batteryChargeTestStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    requestBatteryCharge();
    setBatteryChargeTestState(RequestResult::TESTING);
    return true;
}

bool AppController::ioTest()
{
    if(!checkSingleTest())return false;
    if(!checkConnect()) {
        emit ioTestStateChanged(RequestResult::DISCONNECT);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    requestIoTestFromTestDevice();
    setIoTestState(RequestResult::TESTING);
    return true;
}

bool AppController::singleTestCheck(const QString& pwd)
{
    if(pwd == SINGLE_TEST_PASS_WORD){
        setSingleTest(true);
        return true;
    }else {
        setSingleTest(false);
        return false;
    }
}

bool AppController::autoTest()
{
//    if(m_autoTestService->isRunning())
//        return true;
    if(!checkConnect()) {
        emit autoTestStateChanged(RequestResult::FAILED);
        return false;
    }
    if(checkExistTaskRunning()){
        if(m_autoTestState == RequestResult::TESTING) {
            appLog(GLOBAL_CONSTANT_BUSY_AUTOTEST, LogColor::COLOR_WARNING);
        }else {
            appLog(GLOBAL_CONSTANT_BUSY, LogColor::COLOR_WARNING);
        }
        return false;
    }
    resetAllTestState();
    setAutoTestState(RequestResult::TESTING);
    hwSettingTest(m_hw);
//    initAutoTest();
//    if(m_autoTestService)
//        m_autoTestService->start();
    return true;
}

QString AppController::appVersion()
{
    return m_version;
}

int AppController::fixtureConnectState()
{
    return m_fixtureConnectState;
}

int AppController::connectState()
{
    return m_connectState;
}

int AppController::powerOn()
{
    return m_powerOnState;
}

int AppController::standbyTestState()
{
    return m_standbyState;
}

int AppController::accAwakenTestState()
{
    return m_accAwakenState;
}

int AppController::msgAwakenTestState()
{
    return m_msgAwakenState;
}

int AppController::connect4GG9XTestState()
{
    return m_connect4GG9xState;
}

int AppController::usbNetWorkTestState()
{
    return m_usbNetWorkState;
}

int AppController::wifiTestState()
{
    return m_wifiState;
}

int AppController::backupBatteryTestState()
{
    return m_bakupBatteryState;
}

int AppController::sdCardTestState()
{
    return m_sdCardState;
}

int AppController::hsmEncryptionTestState()
{
    return m_hsmEncryptionState;
}

int AppController::hsmChipIdTestState()
{
    return m_hsmChipState;
}

int AppController::watchDogTestState()
{
    return m_watchDogState;
}

int AppController::hwSettingTestState()
{
    return m_hwSettingState;
}

int AppController::deviceIdSettingTestState()
{
    return m_deviceIdSettingState;
}

bool AppController::exportState()
{
    return m_exportState;
}

int AppController::canTestState()
{
    return m_canNetworkState;
}

int AppController::t1TestState()
{
    return m_t1NetworkState;
}

int AppController::dialTestState()
{
    return m_dialNetworkState;
}

int AppController::searchSatelliteTestState()
{
    return m_searchSatelliteTestState;
}

int AppController::highLevelState()
{
    return m_highTestState;
}

int AppController::lowLevelState()
{
    return m_lowTestState;
}

int AppController::adcTestState()
{
    return m_adcTestState;
}

int AppController::antennaConnectState()
{
    return m_antennaConnectTestState;
}

int AppController::antennaOpenState()
{
    return m_antennaOpenTestState;
}

int AppController::antennaShortState()
{
    return m_antennaShortTestState;
}

int AppController::linState()
{
    return m_linTestState;
}

int AppController::batteryChargeTestState()
{
    return m_batteryChargeTestState;
}

int AppController::ioTestState()
{
    return m_ioTestState;
}

bool AppController::singleTest()
{
    return m_bSingleTest;
}

int AppController::autoTestState()
{
    return m_autoTestState;
}

QString AppController::scannerDeviceId()
{
    return m_scannerDeviceId;
}

QString AppController::scannerHw()
{
    return m_scannerHw;
}

void AppController::setScannerHw(const QString &hw)
{
    m_scannerHw = hw;
    emit scannerHwChanged(hw);
}

void AppController::setScannerDeviceId(const QString &deviceId)
{
    m_scannerDeviceId = deviceId;
    emit scannerDeviceIdChanged(deviceId);
}

void AppController::setAppVersion(const QString &version)
{
    m_version = version;
    emit appVersionChanged(version);
}

void AppController::setFixtureConnectState(int state)
{
    appLog(QString("setFixtureConnectState : state: %1").arg(state),LogColor::COLOR_INFO, false);
    if(state != m_fixtureConnectState)
    {
        m_fixtureConnectState = state;
        if(m_fixtureConnectState == RequestResult::SUCCESS){
            appLog(QString("[提示]夹具设备连接成功! ..."), LogColor::COLOR_SUCCESS);
        }else if( m_fixtureConnectState == RequestResult::TIMEOUT){
            appLog(QString("[提示]夹具设备连接超时..."), LogColor::COLOR_TIPS);
        }else if( m_connectState == RequestResult::FAILED){
            appLog(QString("[提示]夹具设备连接失败..."), LogColor::COLOR_TIPS);
        }else if( m_connectState == RequestResult::TESTING) {
            appLog(QString("[提示]夹具设备连接中..."), LogColor::COLOR_TIPS);
        }
        emit fixtureConnectStateChanged(state);
    }

}

void AppController::setConnectState(int state, const QString& deviceID, const QString & sw, const QString & hw )
{
    m_deviceId = deviceID;
    m_sw = sw;
    m_hw = hw;
    appLog(QString("setConnectState : state: %1,  deviceID:%2, sw:%3, hw:%4").arg(state).arg(deviceID, sw, hw),LogColor::COLOR_INFO, false);
    if(state != m_connectState)
    {
        m_connectState = state;
        if(m_connectState == RequestResult::SUCCESS){
            appLog(QString("[提示]待测设备连接成功! ..."), LogColor::COLOR_SUCCESS);
        }else if( m_connectState == RequestResult::TIMEOUT){
            appLog(QString("[提示]待测设备连接超时..."), LogColor::COLOR_TIPS);
        }else if( m_connectState == RequestResult::FAILED){
            appLog(QString("[提示]待测设备连接失败..."), LogColor::COLOR_TIPS);
        }else if( m_connectState == RequestResult::TESTING) {
            appLog(QString("[提示]待测设备连接中..."), LogColor::COLOR_TIPS);
        }
        emit connectStateChanged(state, deviceID, sw, hw);
    }
}

void AppController::setPowerOn(int state, const QString& mcuAcc,  const QString& mcuOn, const QString& g9x,  const QString& g9xError, const QString & ec20,  const QString & ec20Error, const QString & mcu, const QString & mcuError)
{
    m_taskTimeoutCounter = 0;
    m_powerOnState = state;
    emit powerOnChanged(m_powerOnState);
    appLog(QString("Power on state changed [%1]").arg(state), LogColor::COLOR_INFO, false);
    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]开机测试通过 ...[MCU_ACC:%1] [MCU_ON:%2] [G9X:%3] [EC20:%4] [MCU:%5]").arg(mcuAcc, mcuOn, g9x, ec20, mcu), LogColor::COLOR_SUCCESS, true);
    } else if(state == RequestResult::FAILED) {
        appLog(QString("[测试项]开机测试测试失败 ...[MCU_ACC:%1] [MCU_ON:%2] [G9X:%3 error:%4] [EC20:%5 error:%6] [MCU:%7 error:%8]").arg(mcuAcc, mcuOn, g9x, g9xError).arg(ec20, ec20Error).arg(mcu, mcuError), LogColor::COLOR_FAILED, true);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动开机测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]开机测试超时执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }
    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            canNetworkTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }
}

void AppController::setStandbyTestState(int state)
{
    m_taskTimeoutCounter = 0;
    m_standbyState = state;
    emit standbyTestStateChanged(state);
    appLog(QString("Standby state changed [%1]").arg(state), LogColor::COLOR_INFO, false);
    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]待机测试通过 ..."), LogColor::COLOR_SUCCESS, true);
    }else if(state == RequestResult::FAILED){
        appLog(QString("[测试项]待机测试失败 ...[%1]").arg(state), LogColor::COLOR_FAILED, true);
    }else if(state == RequestResult::TESTING){
        appLog(QString("[测试项]启动待机测试 ..."), LogColor::COLOR_TEST);
    }else if(state == RequestResult::TIMEOUT){
        appLog(QString("[测试项]待机测试超时执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }
    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS) {
            setAutoTestState(RequestResult::SUCCESS);
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)){
            setAutoTestState(RequestResult::FAILED);
        }
    }
}

void AppController::setAccAwakenTestState(int state,  const QString& mcuAcc,  const QString& mcuOn, const QString &g9x, const QString &ec20, const QString &mcu, const QString &g9xError, const QString &ec20Error, const QString &mcuError)
{
    m_taskTimeoutCounter = 0;
    m_accAwakenState = state;
    emit accAwakenTestStateChanged(state);
    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]ACC/ING唤醒测试通过 ... [MCU_ACC:%1] [MCU_ON:%2] [G9X:%3] [EC20:%4] [MCU:%5]").arg(mcuAcc, mcuOn, g9x, ec20, mcu), LogColor::COLOR_SUCCESS, true);
    }else if(state == RequestResult::FAILED) {
        appLog(QString("[测试项]ACC/ING唤醒测试失败 ...[MCU_ACC:%1] [MCU_ON:%2] [G9X:%3 error:%4] [EC20:%5 error:%6] [MCU:%7 error:%8]").arg(mcuAcc, mcuOn, g9x, g9xError).arg(ec20, ec20Error).arg(mcu, mcuError), LogColor::COLOR_FAILED, true);
    } else if(state == RequestResult::TESTING){
        appLog(QString("[测试项]启动ACC/ING唤醒测试 ..."), LogColor::COLOR_TEST);
    }else if(state == RequestResult::TIMEOUT){
        appLog(QString("[测试项]ACC/ING唤醒测试超时执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }

}

void AppController::setMsgAwakenTestState(int state,  const QString& mcuAcc,  const QString& mcuOn, const QString &g9x, const QString &ec20, const QString &mcu, const QString &g9xError, const QString &ec20Error, const QString &mcuError)
{
    m_taskTimeoutCounter = 0;
    m_msgAwakenState = state;
    emit msgAwakenTestStateChanged(state);
    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]短信唤醒测试通过 ... [MCU_ACC:%1] [MCU_ON:%2] [G9X:%3] [EC20:%4] [MCU:%5]").arg(mcuAcc, mcuOn, g9x, ec20, mcu), LogColor::COLOR_SUCCESS, true);
    }else if (state == RequestResult::FAILED) {
        appLog(QString("[测试项]短信唤醒测试失败 ...[MCU_ACC:%1] [MCU_ON:%2] [G9X:%3 error:%4] [EC20:%5 error:%6] [MCU:%7 error:%8]").arg(mcuAcc, mcuOn, g9x, g9xError).arg(ec20, ec20Error).arg(mcu, mcuError), LogColor::COLOR_FAILED, true);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动短信唤醒测试 ..."), LogColor::COLOR_TEST);
    }else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]短信唤醒超时执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }

}

void AppController::setConnect4GG9XTestState(int state, const QString& eth, const QString& uart, const QString& error)
{
    m_taskTimeoutCounter = 0;
    m_connect4GG9xState = state;
    emit connect4GG9XTestStateChanged(state);
    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]4G/G9X通信测试通过 ... [ETH:%1] [UART:%2]").arg(eth, uart), LogColor::COLOR_SUCCESS, true);
    } else if (state == RequestResult::FAILED) {
        appLog(QString("[测试项]4G/G9X通信测试失败 ...[ETH:%1] [UART:%2] [Error:%3]").arg(eth, uart, error), LogColor::COLOR_FAILED, true);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动4G/G9X通信测试 ..."), LogColor::COLOR_TEST);
    }else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]4G/G9X通信测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }
    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            wifiConnectTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }
}

void AppController::setUsbNetWorkTestState(int state, const QString& error)
{
    m_taskTimeoutCounter = 0;
    m_usbNetWorkState = state;
    emit usbNetWorkTestStateChanged(state);

    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]USB网卡测试通过 ..."), LogColor::COLOR_SUCCESS, true);
    }else if (state == RequestResult::FAILED){
        appLog(QString("[测试项]USB网卡测试失败 ...[Error:%1]").arg(error), LogColor::COLOR_FAILED, true);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动USB网卡测试 ..."), LogColor::COLOR_TEST);
    }else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]USB网卡测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }

    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            sdCardTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }

}

void AppController::setWifiTestState(int state)
{
    m_taskTimeoutCounter = 0;
    m_wifiState = state;
    emit wifiTestStateChanged(state);
    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]WIFI连接测试通过 ..."), LogColor::COLOR_SUCCESS, true);
    } else if (state == RequestResult::FAILED){
        appLog(QString("[测试项]WIFI连接测试失败 ..."), LogColor::COLOR_FAILED, true);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动WIFI连接测试 ..."), LogColor::COLOR_TEST);
    }else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]WIFI连接测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }
    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            dialNetworkTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }

}

void AppController::setBackupBatteryTestState(int state)
{
    m_taskTimeoutCounter = 0;
    m_bakupBatteryState = state;
    emit backupBatteryTestStateChanged(state);
    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]备用电源测试通过 ..."), LogColor::COLOR_SUCCESS, true);
    } else if (state == RequestResult::FAILED) {
        appLog(QString("[测试项]备用电源测试失败 ..."), LogColor::COLOR_FAILED, true);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动备用电池通信测试 ..."), LogColor::COLOR_TEST);
    }else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]备用电池通信测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }
    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            batteryChargeTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }

}

void AppController::setSdCardTestState(int state, const QString& error)
{
    m_taskTimeoutCounter = 0;
    m_sdCardState = state;
    emit sdCardTestStateChanged(state);

    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]SD卡测试通过 ..."), LogColor::COLOR_SUCCESS, true);
    }else if (state == RequestResult::FAILED) {
        appLog(QString("[测试项]SD卡测试失败 ...[Error:%1]").arg(error), LogColor::COLOR_FAILED, true);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动SD卡测试 ..."), LogColor::COLOR_TEST);
    }else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]SD卡测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }
    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            hsmChipIdTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }
}

void AppController::setHsmEncryptionTestState(int state, const QString& chipId , const QString& error)
{
    m_taskTimeoutCounter = 0;
    m_hsmEncryptionState = state;
    emit hsmEncryptionTestStateChanged(state);
    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]HSM加密测试通过 ...[ID:%1]").arg(chipId), LogColor::COLOR_SUCCESS, true);
    } else if (state == RequestResult::FAILED) {
        appLog(QString("[测试项]HSM加密测试失败 ...[ID:%1][Error:%2]").arg(chipId).arg(error), LogColor::COLOR_FAILED, true);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动HSM加密测试 ..."), LogColor::COLOR_TEST);
    }else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]HSM加密测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }

}

void AppController::setHsmChipIdTestState(int state, const QString &chipId, const QString &error)
{
    m_taskTimeoutCounter = 0;
    m_hsmChipState = state;
    emit hsmChipIdTestStateChanged(state);
    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]HSM芯片ID测试通过 ...[ID:%1]").arg(chipId), LogColor::COLOR_SUCCESS, true);
    } else if (state == RequestResult::FAILED) {
        appLog(QString("[测试项]HSM芯片ID测试失败 ...[ID:%1][Error:%2]").arg(chipId).arg(error), LogColor::COLOR_FAILED, true);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动HSM芯片ID测试 ..."), LogColor::COLOR_TEST);
    }else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]HSM芯片ID测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }

    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            adcTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }
}

void AppController::setWatchDogTestState(int state, const QString& g9xError, const QString & ec20Error, const QString & mcuError)
{
    m_taskTimeoutCounter = 0;
    m_watchDogState = state;
    emit watchDogTestStateChanged(state);
    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]硬件看门狗测试通过 ..."), LogColor::COLOR_SUCCESS, true);
    } else if (state == RequestResult::FAILED){
        appLog(QString("[测试项]硬件看门狗测试失败 ... [G9X error:%1] [EC20 error:%2] [MCU error:%3]").arg(g9xError, ec20Error, mcuError), LogColor::COLOR_FAILED, true);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动硬件看门狗测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]硬件看门狗测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }

    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            standbyTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }

}

void AppController::setWatchDogTestStateEx(int state)
{
    m_taskTimeoutCounter = 0;
    m_watchDogState = state;
    emit watchDogTestStateChanged(state);
    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]硬件看门狗测试通过 ..."), LogColor::COLOR_SUCCESS, true);
    } else if (state == RequestResult::FAILED){
        appLog(QString("[测试项]硬件看门狗测试失败 ... "), LogColor::COLOR_FAILED, true);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动硬件看门狗测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]硬件看门狗测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }
}

void AppController::setHwSettingTestState(int state, const QString& hw, const QString& error )
{
    m_taskTimeoutCounter = 0;
    m_hwSettingState = state;
    emit  hwSettingTestStateChanged(state, hw);

    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]设置硬件版本号测试通过 ..."), LogColor::COLOR_SUCCESS, true);
        m_hw = hw;
    } else if (state == RequestResult::FAILED){
        appLog(QString("[测试项]设置硬件版本号测试失败 ... [Error:%1]").arg(error), LogColor::COLOR_FAILED, true);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动设置硬件版本号测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]设置硬件版本号测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }

    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            deviceIdSettingTest(m_deviceId);
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }
}

void AppController::setDeviceIdSettingTestState(int state, const QString& deviceId, const QString& error)
{
    m_taskTimeoutCounter = 0;
    m_deviceIdSettingState = state;
    emit deviceIdSettingTestStateChanged(state, deviceId);

    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]设置设备ID测试通过 ..."), LogColor::COLOR_SUCCESS, true);
        m_deviceId = deviceId;
    } else if (state == RequestResult::FAILED) {
        appLog(QString("[测试项]设置设备ID测试失败 ... [Error:%1]").arg(error), LogColor::COLOR_FAILED, true);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动设置设备ID号测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]设置设备ID号测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }

    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            powerOnTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }
}

void AppController::setExportState(bool state)
{
    m_exportState = state;
    emit exportStateChanged(state, m_reportPath);
}

void AppController::setCanTestState(int state, const QString& can1, const QString& can2, const QString& can3, const QString& can4, const QString& can5, const QString& can6, const QString& error){
    m_taskTimeoutCounter = 0;
    m_canNetworkState = state;
    emit canTestStateChanged(state);

    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]CAN测试通过![can1:%1 can2:%2 can3:%3 can4:%4 can5:%5 can6:%6]").arg(can1, can2, can3, can4, can5, can6), LogColor::COLOR_SUCCESS);
    } else if (state == RequestResult::FAILED){
        appLog(QString("[测试项]CAN测试失败![can1:%1 can2:%2 can3:%3 can4:%4 can5:%5 can6:%6][error:%7]").arg(can1, can2, can3, can4, can5, can6, error), LogColor::COLOR_FAILED);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动CAN测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]CAN测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }

    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            searchSatelliteTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }

}

void AppController::setT1TestState(int state, const QString& t11, const QString& t12, const QString& t13, const QString& t14, const QString& error)
{
    m_taskTimeoutCounter = 0;
    m_t1NetworkState = state;
    emit t1TestStateChanged(state);

    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]T1网络测试通过![通道1:%1 通道2:%2 通道3:%3 通道4:%4]").arg(t11, t12, t13, t14), LogColor::COLOR_SUCCESS);
    } else if (state == RequestResult::FAILED) {
        appLog(QString("[测试项]T1网络测试失败![通道1:%1 通道2:%2 通道3:%3 通道4:%4][error:%5]").arg(t11, t12, t13, t14, error), LogColor::COLOR_FAILED);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动T1网络测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]T1网络测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }

    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            linTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }
}

void AppController::setDialTestState(int state, const QString& error)
{
    m_taskTimeoutCounter = 0;
    m_dialNetworkState = state;
    emit dialTestStateChanged(state);

    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]拨号上网测试通过"), LogColor::COLOR_SUCCESS);
    } else if (state == RequestResult::FAILED){
        appLog(QString("[测试项]拨号上网测试失败! [error:%1]").arg(error), LogColor::COLOR_FAILED);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动拨号上网测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]拨号上网测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }

    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            t1NetworkTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }

}

void AppController::setSearchSatelliteTestState(int state, const QString& starNum, const QString& error)
{
    m_taskTimeoutCounter = 0;
    m_searchSatelliteTestState = state;
    emit searchSatelliteTestStateChanged(state);

    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]搜星定位测试通过![star number:%1]").arg(starNum), LogColor::COLOR_SUCCESS);
    }else if (state == RequestResult::FAILED){
        appLog(QString("[测试项]搜星定位测试失败![star number:%1] [error:%2]").arg(starNum, error), LogColor::COLOR_FAILED);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动搜星定位测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]搜星定位测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }
    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            ioTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }
}

void AppController::setHighLevelState(int state, const QString& gpio1, const QString& gpio2, const QString& gpio3, const QString& gpio4, const QString &error)
{
    m_highTestState = state;
    emit highLevelStateChanged(state);

    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]高电平测试通过! [第1路:%1] [第2路:%2] [第3路：%3] [第4路:%4]").arg(gpio1, gpio2, gpio3, gpio4), LogColor::COLOR_SUCCESS);
    }else if (state == RequestResult::FAILED){
        appLog(QString("[测试项]高电平测试失败! [第1路:%1] [第2路:%2] [第3路：%3] [第4路:%4] [error:%5]").arg(gpio1, gpio2, gpio3, gpio4).arg(error), LogColor::COLOR_FAILED);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动高电平测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]高电平测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }

}

void AppController::setLowLevelState(int state, const QString& gpio1, const QString& gpio2, const QString& gpio3, const QString& gpio4, const QString &error)
{
    m_lowTestState = state;
    emit lowLevelStateChanged(state);

    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]低电平测试通过![第1路:%1] [第2路:%2] [第3路：%3] [第4路:%4]").arg(gpio1, gpio2, gpio3, gpio4), LogColor::COLOR_SUCCESS);
    }else if (state == RequestResult::FAILED){
        appLog(QString("[测试项]低电平测试失败! [第1路:%1] [第2路:%2] [第3路：%3] [第4路:%4] [error:%5]").arg(gpio1, gpio2, gpio3, gpio4).arg(error), LogColor::COLOR_FAILED);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动低电平测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]低电平测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }
}

void AppController::setAdcTestState(int state, const QString &voltage, const QString& error)
{
    m_adcTestState = state;
    emit adcTestStateChanged(state);

    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]ADC测试通过! [voltage:%1 mv]").arg(voltage), LogColor::COLOR_SUCCESS);
    }else if (state == RequestResult::FAILED){
        appLog(QString("[测试项]ADC测试失败! [voltage:%1 mv] [error: %2]").arg(voltage, error), LogColor::COLOR_FAILED);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动ADC测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]ADC测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }

    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            antennaConnectTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }
}

void AppController::setAntennaOpenState(int state, const QString &error)
{
    m_antennaOpenTestState = state;
    emit antennaOpenStateChanged(state);

    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]天线开路测试通过!"), LogColor::COLOR_SUCCESS);
    }else if (state == RequestResult::FAILED){
        appLog(QString("[测试项]天线开路测试失败! [error:%1]").arg(error), LogColor::COLOR_FAILED);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动天线开路测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]天线开路测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }
}

void AppController::setAntennaShortState(int state, const QString &error)
{
    m_antennaShortTestState = state;
    emit antennaShortStateChanged(state);

    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]天线短路测试通过!"), LogColor::COLOR_SUCCESS);
    }else if (state == RequestResult::FAILED){
        appLog(QString("[测试项]天线短路测试失败! [error:%1]").arg(error), LogColor::COLOR_FAILED);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动天线短路测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]天线短路测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }
    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            watchDogTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }

}

void AppController::setAntennaConnectState(int state, const QString &error)
{
    m_antennaConnectTestState = state;
    emit antennaConnectStateChanged(state);

    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]天线连接测试通过!"), LogColor::COLOR_SUCCESS);
    }else if (state == RequestResult::FAILED){
        appLog(QString("[测试项]天线连接测试失败! [error:%1]").arg(error), LogColor::COLOR_FAILED);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动天线连接测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]天线连接测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }

    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            antennaShortTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }
}

void AppController::setLinState(int state, const QString &error)
{
    m_linTestState = state;
    emit linStateChanged(state);

    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]LIN测试通过!"), LogColor::COLOR_SUCCESS);
    }else if (state == RequestResult::FAILED){
        appLog(QString("[测试项]LIN测试失败! [error:%1]").arg(error), LogColor::COLOR_FAILED);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动LIN测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]LIN测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }

    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            usbNetworkTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }
}

void AppController::setBatteryChargeTestState(int state, const QString& error)
{
    m_batteryChargeTestState = state;
    emit batteryChargeTestStateChanged(state);

    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]备用电池充电测试通过!"), LogColor::COLOR_SUCCESS);
    }else if (state == RequestResult::FAILED){
        appLog(QString("[测试项]备用电池充电测试失败! [error:%1]").arg(error), LogColor::COLOR_FAILED);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动备用电池充电测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]备用电池充电测试执行超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }
    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            connect4GG9XTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }
}

void AppController::setIoTestState(int state, const QString &error)
{
    m_ioTestState = state;
    emit ioTestStateChanged(state);

    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]IO测试通过!"), LogColor::COLOR_SUCCESS);
    }else if (state == RequestResult::FAILED){
        appLog(QString("[测试项]IO测试失败! [error:%1]").arg(error), LogColor::COLOR_FAILED);
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动IO测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        appLog(QString("[测试项]IO测试超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }
    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS || m_appSettings->getAutoTest()) {
            backupBatteryTest();
        }else if((state == RequestResult::FAILED || state == RequestResult::TIMEOUT)&& !m_appSettings->getAutoTest()){
            setAutoTestState(RequestResult::FAILED);
        }
    }
}

void AppController::setSingleTest(bool enable)
{
    m_bSingleTest = enable;
    emit singleTestChanged(enable);

    if(enable) {
        appLog(QString("[提示]单项测试已开启!..."), LogColor::COLOR_SUCCESS);
    }else {
        appLog(QString("[提示]密码错误,单项测试已关闭!..."), LogColor::COLOR_WARNING);
    }
}

void AppController::setAutoTestState(int state, const QString& error)
{
    m_autoTestState = state;
    emit autoTestStateChanged(state);

    if(state == RequestResult::SUCCESS) {
        appLog(QString("[测试项]自动化测试完成!..."), LogColor::COLOR_TIPS);
        exportReport(m_appSettings->getReportPath());
    }else if (state == RequestResult::FAILED){
        appLog(QString("[测试项]自动化测试失败! [error:%1]").arg(error), LogColor::COLOR_FAILED);
        exportReport(m_appSettings->getReportPath());
    } else if(state == RequestResult::TESTING) {
        appLog(QString("[测试项]启动自动化测试 ..."), LogColor::COLOR_TEST);
    } else if(state == RequestResult::TIMEOUT) {
        exportReport(m_appSettings->getReportPath());
        appLog(QString("[测试项]自动化测试超时失败,请检查设备或网络连接 ..."), LogColor::COLOR_FAILED);
    }
}

AppController::AppController(QObject *parent)
    : QObject{parent},
    m_heartBeatCounter(0),
    m_heartBeatCounterFixture(0),
    m_taskTimeoutCounter(0),
    m_powerOnState(RequestResult::UNTEST),
    m_standbyState(RequestResult::UNTEST),
    m_accAwakenState(RequestResult::UNTEST),
    m_msgAwakenState(RequestResult::UNTEST),
    m_connect4GG9xState(RequestResult::UNTEST),
    m_usbNetWorkState(RequestResult::UNTEST),
    m_wifiState(RequestResult::UNTEST),
    m_bakupBatteryState(RequestResult::UNTEST),
    m_sdCardState(RequestResult::UNTEST),
    m_hsmEncryptionState(RequestResult::UNTEST),
    m_hsmChipState(RequestResult::UNTEST),
    m_watchDogState(RequestResult::UNTEST),
    m_hwSettingState(RequestResult::UNTEST),
    m_deviceIdSettingState(RequestResult::UNTEST),
    m_connectState(RequestResult::UNTEST),
    m_fixtureConnectState(RequestResult::UNTEST),
    m_dialNetworkState(RequestResult::UNTEST),
    m_t1NetworkState(RequestResult::UNTEST),
    m_canNetworkState(RequestResult::UNTEST),
    m_linTestState(RequestResult::UNTEST),
    m_highTestState(RequestResult::UNTEST),
    m_lowTestState(RequestResult::UNTEST),
    m_adcTestState(RequestResult::UNTEST),
    m_antennaConnectTestState(RequestResult::UNTEST),
    m_antennaOpenTestState(RequestResult::UNTEST),
    m_antennaShortTestState(RequestResult::UNTEST),
    m_searchSatelliteTestState(RequestResult::UNTEST),
    m_batteryChargeTestState(RequestResult::UNTEST),
    m_ioTestState(RequestResult::UNTEST),
    m_autoTestState(RequestResult::UNTEST),
    m_bWatchDogTesting(false),
    m_bAccAwakenTesting(false),
    m_bMsgAwakenTesting(false),
    m_reportPath(""),
    m_reportDir(""),
    m_exportState(false),
    m_deviceId(UNKNOWN_MESSAGE),
    m_sw(UNKNOWN_MESSAGE),
    m_hw(UNKNOWN_MESSAGE),
    m_serverIP(UNKNOWN_MESSAGE),
    m_serverPort(0)
{
    bool bSuccess = true;
    do {
        //appLog("Application init...");

        m_logModel = QSharedPointer<LogModel>::create(this);
        if(!m_logModel){
            logError("Create logModel failed");
            bSuccess = false;
            break;
        }
        m_threadPool = QSharedPointer<QThreadPool>::create(this);
        if(!m_threadPool){
            logError("Create logModel failed");
            bSuccess = false;
            break;
        }
        m_threadPool->setMaxThreadCount(MAX_THREAD_POOL_COUNT);
        m_msgWorker = QSharedPointer<MessageWorker>::create(this);
        if(!m_msgWorker) {
            logError("Create message worker failed");
            bSuccess = false;
            break;
        }
        m_msgWorker->start();

//        m_autoTestService = QSharedPointer<AutoTestService>::create(this);
//        if(!m_autoTestService) {
//            logError("Create auto test service failed");
//            bSuccess = false;
//            break;
//        }
//        connect(m_autoTestService.get(), &AutoTestService::autoTestFinished, this, &AppController::handleAutoTest);
        if(initSocketTimer()){
            appLog(QString("Init socket monitor timer failed"), LogColor::COLOR_FAILED,false);
        }
        if(!initTestDeviceServer()){
            appLog(QString("Init test device server failed"), LogColor::COLOR_FAILED,false);
            bSuccess = false;
            break;
        }

        if(!initFixtureDeviceServer()) {
            appLog(QString("Init fixture device server failed"), LogColor::COLOR_FAILED,false);
            appLog(QString("夹具设备初始化失败..."), LogColor::COLOR_FAILED);
        }

        if(!initExportWork()) {
            appLog(QString("Init export worker failed"), LogColor::COLOR_FAILED,false);
            bSuccess = false;
            break;
        }

        if(!initSeriallScannerTimer()) {
            appLog(QString("Init scanner serial timer failed"), LogColor::COLOR_FAILED,false);
        }

        connectServer();
        connectFixtureServer();
    }while (0);
    if(bSuccess){
        appLog("GWTool调试工具初始化成功! ...", LogColor::COLOR_SUCCESS);
    }else {
        appLog("GWTool调试工具初始化失败! ...", LogColor::COLOR_FAILED);
    }
}

AppController::~AppController()
{
    //disconnect(this, 0, 0, 0);
    if(m_socketTimer->isActive())
        m_socketTimer->stop();
//    if(m_connectTimeOutCheck->isActive())
//        m_connectTimeOutCheck->stop();
    m_clientSocket->abort();
    if(m_msgWorker->isRunning()) {
        m_msgWorker->stop();
        m_msgWorker->quit();
        m_msgWorker->wait();
    }
    m_threadPool->waitForDone();
    if(m_exportWorker->isRunning()){
        m_exportWorker->quit();
        m_exportWorker->wait();
    }
}

QSharedPointer<Message> AppController::getMessage()
{
    QMutexLocker locker(&m_msgQueueMutex);
    QSharedPointer<Message> msg = nullptr;
    if (m_msgQueue.size() > 0)
        msg = m_msgQueue.dequeue();
    return msg;
}

void AppController::starProcess(MessageProcessor* msgProcessor)
{
    m_threadPool->start(msgProcessor);
}

bool AppController::checkThreadPoolIdle()
{
    if(m_threadPool->activeThreadCount() == MAX_THREAD_POOL_COUNT) {
        return false;
    }else {
        return true;
    }
}

QAbstractListModel *AppController::logModel() const
{
    return m_logModel.get();
}

void AppController::appLog(const QString& logMessage, LogColor logLevel, bool bShowOnUI)
{

    if(logMessage.isEmpty())
        return;
    QString logColor = "white";
    QDateTime time = QDateTime::currentDateTime();
    switch (logLevel) {
    case LogColor::COLOR_INFO:
        logInfo(logMessage.toStdString().c_str());
        logColor = "lightgray";
        break;
    case LogColor::COLOR_DEBUG:
        logDebug(logMessage.toStdString().c_str());
        break;
    case LogColor::COLOR_WARNING:
        logWarn(logMessage.toStdString().c_str());
        logColor = "yellow";
        break;
    case LogColor::COLOR_ERROR:
    case LogColor::COLOR_FAILED:
        logError(logMessage.toStdString().c_str());
        logColor = "#ff8080";
        break;
    case LogColor::COLOR_SUCCESS:
        logInfo(logMessage.toStdString().c_str());
        logColor = "#00ff00";
        break;
    case LogColor::COLOR_TEST:
        logInfo(logMessage.toStdString().c_str());
        logColor = "#45c5d5";
        break;
    case COLOR_TIPS:
        logInfo(logMessage.toStdString().c_str());
        logColor = "#ff6aad";
        break;
    default:
        break;
    }
    if(bShowOnUI)
         m_logModel->appendData(time.toString("yyyy-MM-dd hh:mm:ss zzz : ") + logMessage, logColor);
#ifdef QT_DEBUG
        qDebug() << logMessage ;
#endif
    emit logModelChanged(m_logModel->rowCount());
}

void AppController::handleHeartBeatCounter()
{

    if(m_connectState == RequestResult::TESTING || m_connectState == RequestResult::FAILED || m_connectState == RequestResult::TIMEOUT) {
       setConnectState(RequestResult::SUCCESS, m_deviceId, m_sw, m_hw);
    }else {
       m_heartBeatCounter =  0;
    }
    //appLog("Get heart beat from server ...", LogColor::COLOR_WARNING);
    if(m_bWatchDogTesting) {
         requestWatchDog(TEST_STEP_02);
    }
//    if(m_bAccAwakenTesting) {
//         requestAccAwaken(TEST_STEP_02);
//    }
//    if(m_bMsgAwakenTesting) {
//         requestMsgAwaken(TEST_STEP_02);
    //    }
}

void AppController::handleFixtureHeartBeatCounter()
{

    if(m_fixtureConnectState == RequestResult::TESTING || m_fixtureConnectState == RequestResult::FAILED || m_fixtureConnectState == RequestResult::TIMEOUT) {
        setFixtureConnectState(RequestResult::SUCCESS);
    }else {
        m_heartBeatCounterFixture = 0;
    }
}

void AppController::handleAccAwaken(int state,  const QString& mcuAcc,  const QString& mcuOn, const QString &g9x, const QString &ec20, const QString &mcu, const QString &g9xError, const QString &ec20Error, const QString &mcuError)
{
    setAccAwakenTestState(state, mcuAcc, mcuOn, g9x, ec20, mcu, g9xError, ec20Error, mcuError);
    m_bAccAwakenTesting = false;
}

void AppController::handleMsgAwaken(int state,  const QString& mcuAcc,  const QString& mcuOn, const QString &g9x, const QString &ec20, const QString &mcu, const QString &g9xError, const QString &ec20Error, const QString &mcuError)
{
    setMsgAwakenTestState(state, mcuAcc, mcuOn,  g9x, ec20, mcu, g9xError, ec20Error, mcuError);
    m_bMsgAwakenTesting = false;
}

void AppController::handle4GG9XConnect(int state, const QString& eth, const QString& uart, const QString& error)
{
    setConnect4GG9XTestState(state, eth, uart, error);
    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS) {
            wifiConnectTest();
        }else {
            if(m_autoTestState == RequestResult::TESTING){
                setAutoTestState(RequestResult::FAILED);
            }
        }
    }
}

void AppController::handleUsbNetwork(int state, const QString &error)
{
    setUsbNetWorkTestState(state, error);
    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS) {
            sdCardTest();
        }else {
            if(m_autoTestState == RequestResult::TESTING){
                setAutoTestState(RequestResult::FAILED);
            }
        }
    }
}

void AppController::handleWifiConnect(int state)
{
    setWifiTestState(state);
    if(m_autoTestState == RequestResult::TESTING){
        if(state == RequestResult::SUCCESS) {
            dialNetworkTest();
        }else {
            if(m_autoTestState == RequestResult::TESTING){
                setAutoTestState(RequestResult::FAILED);
            }
        }
    }
}

void AppController::handleBackupBattery(int state)
{
    setBackupBatteryTestState(state);
}

void AppController::handleBackupBatteryFixture(int state, const QString &cmdResult, const QString &mpuError, const QString &mcuError)
{
    if(cmdResult == "true") {
        if(state == RequestResult::SUCCESS){
            requestBackupBattery();
        }else {
            setBackupBatteryTestState(RequestResult::FAILED);
        }
    }else if(cmdResult == "false") {
        if(state == RequestResult::SUCCESS){
            setBackupBatteryTestState(state);
            batteryChargeTest();
        }else {
            setBackupBatteryTestState(RequestResult::FAILED);
        }
    }
}

void AppController::handleSDCard(int state, const QString& error)
{
    setSdCardTestState(state, error);
}

void AppController::handleHsmEncryption(int state, const QString& chipId, const QString &error)
{
    setHsmEncryptionTestState(state, chipId, error);

}

void AppController::handleHsmChipId(int state, const QString &chipId, const QString &error)
{
    setHsmChipIdTestState(state, chipId, error);
}

void AppController::handleWatchDog(int state, const QString& g9xError, const QString & ec20Error, const QString & mcuError)
{
    setWatchDogTestState(state, g9xError, ec20Error, mcuError);

    m_bWatchDogTesting = false;
}

void AppController::handleHwSetting(int state, const QString& hw, const QString &error)
{
    appLog(QString("handleHwSetting state:%1 hw:%2 error:%3").arg(state).arg(hw, error),LogColor::COLOR_INFO, false);
    setHwSettingTestState(state, hw, error);
}

void AppController::handleDeviceIdSetting(int state, const QString& deviceId, const QString &error)
{
    appLog(QString("handleDeviceIdSetting state:%1 deviceId:%2 error:%3").arg(state).arg(deviceId, error),LogColor::COLOR_INFO, false);
    setDeviceIdSettingTestState(state, deviceId, error);
}

void AppController::handleExportExcel(bool state)
{
    appLog(QString("Export excel file %1").arg(state), LogColor::COLOR_DEBUG, false);
    if(state == RequestResult::SUCCESS) {
        appLog(QString("导出报告成功![%1]").arg(m_reportPath), LogColor::COLOR_SUCCESS);
    }else {
        appLog(QString("导出报告失败![%1]").arg(m_reportPath), LogColor::COLOR_FAILED);
    }
    emit exportStateChanged(state, m_reportPath);
}

void AppController::handleExportLog(bool state)
{
    if(state == RequestResult::SUCCESS) {
        appLog(QString("导出日志成功![%1]").arg(m_logPath), LogColor::COLOR_SUCCESS);
    }else {
        appLog(QString("导出日志失败![%1]").arg(m_logPath), LogColor::COLOR_FAILED);
    }
}

void AppController::handleDialUp(int state, const QString& error)
{
    appLog(QString("handleDialUp state:%1...").arg(state),LogColor::COLOR_INFO, false);
    setDialTestState(state, error);
}

void AppController::handleT1(int state, const QString &t11, const QString &t12, const QString &t13, const QString &t14, const QString &error)
{
    appLog(QString("handleT1 state:%1 t11:%2 t12:%3 t13:%4 t14:%5 error:%6...").arg(state).arg(t11, t12, t13, t14, error),LogColor::COLOR_INFO, false);
    setT1TestState(state, t11, t12, t13, t14, error);
}

void AppController::handleCan(int state, const QString &can1, const QString &can2, const QString &can3, const QString &can4, const QString &can5, const QString &can6, const QString& error)
{
    appLog(QString("handleCan state:%1 can1:%2 can2:%3 can3:%4 can4:%5 can5:%6 can6:%7 error:%8...").arg(state).arg(can1, can2, can3, can4, can5, can6, error),LogColor::COLOR_INFO, false);
    if(state == RequestResult::SUCCESS){
        requestCanFixture("false");
    }else {
        setCanTestState(state, can1, can2, can3, can4, can5, can6, error);
    }

}

void AppController::handleCanFixture(int state, const QString &activeResult, const QString &error)
{
    if(activeResult == "true") {
        if(state == RequestResult::SUCCESS){
            requestCan();
        }else {
            setCanTestState(RequestResult::FAILED);
        }
    }else if(activeResult == "false") {
        setCanTestState(state);
    }

}

void AppController::handleSearchSatellite(int state, const QString &starNum, const QString &error)
{
    appLog(QString("handleSearchSatellite state:%1 starNumber:%2 error:%3...").arg(state).arg(starNum, error),LogColor::COLOR_INFO, false);
    setSearchSatelliteTestState(state, starNum, error);
}

void AppController::handleLin(int state, const QString &error)
{
    appLog(QString("handleLin state:%1 error:%2...").arg(state).arg(error),LogColor::COLOR_INFO, false);
    setLinState(state, error);
}

void AppController::handleLinFixture(int state, const QString &activeResult, const QString &error)
{
    if(activeResult == "true") {
        if(state == RequestResult::SUCCESS){
            requestLin();
        }else {
            setLinState(RequestResult::FAILED);
        }
    }else if(activeResult == "false") {
        if(state == RequestResult::SUCCESS){
            setLinState(state);
            usbNetworkTest();
        }else {
            setLinState(RequestResult::FAILED);
        }
    }
}

void AppController::handleLevel(int state, int levelType, const QString &gpio1, const QString &gpio2, const QString &gpio3, const QString &gpio4, const QString& accIo, const QString& doipIo, const QString& onIo, const QString &error)
{
    appLog(QString("handleLevel state:%1 levelType: %2 error:%3 gpio1:%4, gpio2:%5, gpio3:%6, gpio4:%7, accIo:%8, doipIo:%9 ,onIo:%10...").arg(state, levelType).arg(error).arg(gpio1, gpio2, gpio3, gpio4, accIo, doipIo, onIo),LogColor::COLOR_INFO, false);
    if (levelType == 0) {
        //setHighLevelState(state, gpio1, gpio2, gpio3, gpio4, error);
        if(state == RequestResult::SUCCESS) {
            requestLowLevelFromFixture();
        }else {
            setIoTestState(state, QString("gpio1:%1, gpio2:%2, gpio3:%3, gpio4:%4, accIo:%5, doipIo:%6 ,onIo:%7").arg(gpio1, gpio2, gpio3, gpio4, accIo, doipIo, onIo));
        }
    }else if (levelType == 1){
        //setLowLevelState(state, gpio1, gpio2, gpio3, gpio4, error);
        if(state == RequestResult::SUCCESS) {
            requestEc20GPIO3FromDevice();
        }else {
            setIoTestState(state, QString("gpio1:%1, gpio2:%2, gpio3:%3, gpio4:%4, accIo:%5, doipIo:%6 ,onIo:%7").arg(gpio1, gpio2, gpio3, gpio4, accIo, doipIo, onIo));
        }
    }
}

void AppController::handleAdc(int state, const QString &voltage, const QString &error)
{
    appLog(QString("handleAntenna state:%1 voltage: %2 error:%3...").arg(state).arg(voltage, error),LogColor::COLOR_INFO, false);
    setAdcTestState(state, voltage, error);
}

void AppController::handleAntenna(int state, int antennaType, const QString &error)
{
    appLog(QString("handleAntenna state:%1 antennaType: %2 error:%3...").arg(state, antennaType).arg(error),LogColor::COLOR_INFO, false);
    if (antennaType == 0) {
        setAntennaConnectState(state, error);
    } else if (antennaType == 1) {
        setAntennaOpenState(state, error);
    } else if (antennaType == 2) {
        setAntennaShortState(state, error);
    }
}

void AppController::handleAntenaFixture(int state, const QString &cmdResult, const QString& mpuError, const QString& mcuError)
{
    appLog(QString("handleAntenaFixture state:%1 mpc error:%2 mcu error:%3...[cmdResult:%4]").arg(state).arg(mpuError, mcuError, cmdResult),LogColor::COLOR_INFO, false);
    if(cmdResult == "true") {
        if(state == RequestResult::SUCCESS){
            requestAntennaShort();
        }else {
            setAntennaShortState(RequestResult::FAILED);
        }
    }else if(cmdResult == "false") {
        if(state == RequestResult::SUCCESS){
            setAntennaShortState(state);
            watchDogTest();
        }else {
            setAntennaShortState(RequestResult::FAILED);
        }
    }
}

void AppController::handleBatteryCharge(int state, const QString &error)
{
    appLog(QString("handleBatteryCharge state:%1 error:%2...").arg(state).arg(error),LogColor::COLOR_INFO, false);
    setBatteryChargeTestState(state, error);
}

void AppController::handleFixturePowerControl(int state, const QString& retAcc, const QString& retOn, const QString& retKl30, const QString &mpuError, const QString &mcuError)
{
    appLog(QString("handleFixturePowerControl state:%1 mpu error:%2 mcu error:%3 retAcc %4 retOn %5 retKl30 %6 ...").arg(state).arg(mpuError, mcuError, retAcc, retOn, retKl30),LogColor::COLOR_INFO, false);
    if(state == RequestResult::SUCCESS && retAcc == "off" && retOn == "off" && retKl30 == "off" ) {
        //requestCheckElecControl();
        requestStandby();

//        std::future<bool> result = std::async([&](){
//            static int timeOutCounter = 0;
//            bool bChecking = true;
//            while( timeOutCounter <= TIMEOUT_REBOOT || m_connectState != RequestResult::TIMEOUT){
//                if(timeOutCounter > TIMEOUT_REBOOT){
//                    return false;
//                }
//                if(m_connectState == RequestResult::TIMEOUT){
//                    return true;
//                }
//                std::this_thread::sleep_for(chrono::seconds(1));
//                timeOutCounter ++;
//            }
//            return false;
//        });

//        bool ret = result.get();
//        if(ret){
//            requestCheckElecControl();
//        }else {
//            setStandbyTestState(RequestResult::FAILED);
//            if(m_autoTestState == RequestResult::TESTING){
//                setAutoTestState(RequestResult::FAILED);
//            }
//        }
    }else {
        setStandbyTestState(RequestResult::FAILED);
    }
}

void AppController::handleFixtureStandByElecControl(int state, const QString &mpuError, const QString &mcuError)
{
    setStandbyTestState(state);
}

void AppController::handleIoTestDeviceResult(int state, const QString &ec20High, const QString &ec20Low, const QString &g9xHigh, const QString &g9xLow, const QString& error)
{
    if(state == RequestResult::SUCCESS) {
        requestHighLevelFromFixture();
    }else {
        setIoTestState(state, QString("ec20High:%1, ec20Low:%2, g9xHigh:%3, g9xLow:%4 error:%5").arg(ec20High, ec20Low, g9xHigh, g9xLow, error));
    }
}

void AppController::handleHighLevelFixtureResult(int state, const QString &mpuError, const QString &mcuError)
{
    if(state == RequestResult::SUCCESS) {
        requestHighLevel();
    }else {
        setIoTestState(state, QString("mpuError:%1 mcuError:%2").arg(mpuError, mcuError));
        appLog(QString("handleHighLevelFixtureResult state:%1  mpuError:%2 mcuError: %3 ").arg(state).arg(mpuError, mcuError),LogColor::COLOR_INFO, false);
    }
}

void AppController::handleLowLevelFixtureResult(int state, const QString &mpuError, const QString &mcuError)
{
    if(state == RequestResult::SUCCESS) {
        requestLowLevel();
    }else {
        setIoTestState(state);
        appLog(QString("handleLowLevelFixtureResult state:%1  mpuError:%2 mcuError: %3 ").arg(state).arg(mpuError, mcuError),LogColor::COLOR_INFO, false);
    }
}

void AppController::handleEc20GPIO3DeviceResult(int state, const QString &error)
{
    if(state == RequestResult::SUCCESS) {
        requestG9SysWake1FromFixture();
    }else {
        setIoTestState(state, error);
        appLog(QString("handleEc20GPIO3DeviceResult state:%1  Error:%2").arg(state).arg(error),LogColor::COLOR_INFO, false);
    }
}

void AppController::handleG9SysWake1FixtureResult(int state, const QString &g9SysWake1, const QString &mpuError, const QString &mcuError)
{
    if(state == RequestResult::SUCCESS) {
        requestG9SysWake0FromFixture();
    }else {
        setIoTestState(state, QString("g9SysWake1:%1 mpuError:%2 mcuError:%3").arg(g9SysWake1, mpuError, mcuError));
        appLog(QString("handleG9SysWake1FixtureResult state:%1  g9SysWake1:%2 mpuError:%3 mcuError:%4").arg(state).arg(g9SysWake1, mpuError, mcuError),LogColor::COLOR_INFO, false);
    }
}

void AppController::handleG9SysWake0FixtureResult(int state, const QString &g9SysWake0State, const QString &mpuError, const QString &mcuError)
{
    if(state == RequestResult::SUCCESS) {
//        if(wakeup == "acc"){
//            requestG9SysWake0FromFixture("on");
//        }else if (wakeup == "acc") {
//            requestG9SysWake0FromFixture("doip");
//        }else if (wakeup == "doip") {
//            requestG9SysWake0FromFixture("can1");
//        }else if (wakeup == "can1") {
//            requestG9SysWake0FromFixture("can2");
//        }else if (wakeup == "can2") {
//            requestG9SysWake0FromFixture("can3");
//        }else if (wakeup == "can3") {
//            requestG9SysWake0FromFixture("can4");
//        }else if (wakeup == "can4") {
//            requestG9SysWake0FromFixture("can5");
//        }else if (wakeup == "can5") {
//            requestG9SysWake0FromFixture("can6");
//        }else if (wakeup == "can6") {
//            setIoTestState(state);
//            return;
//        }
        setIoTestState(state);
    }else {
        setIoTestState(state, QString("G9_SYS_WAKE0:%1 mpuError:%3 mcuError:%3").arg(g9SysWake0State, mpuError, mcuError));
        appLog(QString("handleG9SysWake1FixtureResult state:%1  wakeup:%2 mpuError:%3 mcuError:%4").arg(state).arg(g9SysWake0State, mpuError, mcuError),LogColor::COLOR_INFO, false);
    }

}

void AppController::handleG9SysWake0CtlFixtureResult(int state, const QString &mpuError, const QString &mcuError)
{
    if(state == RequestResult::SUCCESS) {
        setIoTestState(state);
    }else {
        setIoTestState(state, QString("mpuError:%1 mcuError%2").arg(mpuError, mcuError));
        appLog(QString("handleG9SysWake1FixtureResult state:%1 mpuError:%2 mcuError:%3").arg(state).arg(mpuError, mcuError),LogColor::COLOR_INFO, false);
    }
}

void AppController::handleAutoTest(int state, const QString &error)
{
    m_autoTestState = state;
    setAutoTestState(state, error);
}

void AppController::resetAllTestState()
{
    m_powerOnState = RequestResult::UNTEST;
    setPowerOn(RequestResult::UNTEST);

    m_standbyState = RequestResult::UNTEST;
    setStandbyTestState(RequestResult::UNTEST);

    m_msgAwakenState = RequestResult::UNTEST;
    setAccAwakenTestState(RequestResult::UNTEST);

    m_msgAwakenState = RequestResult::UNTEST;
    setMsgAwakenTestState(RequestResult::UNTEST);

    m_connect4GG9xState = RequestResult::UNTEST;
    setConnect4GG9XTestState(RequestResult::UNTEST);

    m_usbNetWorkState = RequestResult::UNTEST;
    setUsbNetWorkTestState(RequestResult::UNTEST);

    m_wifiState = RequestResult::UNTEST;
    setWifiTestState(RequestResult::UNTEST);

    m_dialNetworkState = RequestResult::UNTEST;
    setDialTestState(RequestResult::UNTEST);

    m_t1NetworkState = RequestResult::UNTEST;
    setT1TestState(RequestResult::UNTEST);

    m_canNetworkState = RequestResult::UNTEST;
    setCanTestState(RequestResult::UNTEST);

    m_linTestState = RequestResult::UNTEST;
    setLinState(RequestResult::UNTEST);

    m_lowTestState = RequestResult::UNTEST;
    setLowLevelState(RequestResult::UNTEST);

    m_highTestState = RequestResult::UNTEST;
    setHighLevelState(RequestResult::UNTEST);

    m_adcTestState = RequestResult::UNTEST;
    setAdcTestState(RequestResult::UNTEST);

    m_antennaConnectTestState = RequestResult::UNTEST;
    setAntennaConnectState(RequestResult::UNTEST);

    m_antennaOpenTestState = RequestResult::UNTEST;
    setAntennaOpenState(RequestResult::UNTEST);

    m_antennaShortTestState = RequestResult::UNTEST;
    setAntennaShortState(RequestResult::UNTEST);

    m_bakupBatteryState = RequestResult::UNTEST;
    setBackupBatteryTestState(RequestResult::UNTEST);

    m_hsmChipState = RequestResult::UNTEST;
    setHsmChipIdTestState(RequestResult::UNTEST);

    m_watchDogState = RequestResult::UNTEST;
    setWatchDogTestStateEx(RequestResult::UNTEST);

    m_hwSettingState = RequestResult::UNTEST;
    setHwSettingTestState(RequestResult::UNTEST, m_hw);

    m_deviceIdSettingState = RequestResult::UNTEST;
    setDeviceIdSettingTestState(RequestResult::UNTEST, m_deviceId);

    m_sdCardState = RequestResult::UNTEST;
    setSdCardTestState(RequestResult::UNTEST);

    m_searchSatelliteTestState = RequestResult::UNTEST;
    setSearchSatelliteTestState(RequestResult::UNTEST);

    m_batteryChargeTestState = RequestResult::UNTEST;
    setBatteryChargeTestState(RequestResult::UNTEST);

    m_ioTestState = RequestResult::UNTEST;
    setIoTestState(RequestResult::UNTEST);

}

bool AppController::checkEnableSingleTest()
{
    if(!m_bSingleTest) {
        appLog("[提示]请点击单项测试按钮开启功能 ...",LogColor::COLOR_TIPS);
        emit singleTestChanged(m_bSingleTest);
    }
    return m_bSingleTest;
}

bool AppController::initExportWork()
{
    m_exportWorker = QSharedPointer<ExportWorker>::create(this);
    if(!m_exportWorker) {
        return false;
    }
    connect(m_exportWorker.get(), &ExportWorker::exportExcelFinished, this, &AppController::handleExportExcel);
    connect(m_exportWorker.get(), &ExportWorker::exportLogFinished, this, &AppController::handleExportLog);
    return true;
}

bool AppController::initSocketTimer()
{
    m_socketTimer = QSharedPointer<QTimer>::create(this);
    if(!m_socketTimer){
        logError("Create Socket Monitor Timer failed");
        return false;
    }

    connect(m_socketTimer.get(), SIGNAL(timeout()), this, SLOT(handleSocketTimeOut()));
    m_socketTimer->setInterval(TIMEOUT_INTERVAL);
    m_socketTimer->start();
    return true;
}

bool AppController::initSeriallScannerTimer()
{
    appLog(QString("[提示]等待连接扫码枪设备 ..."), LogColor::COLOR_TIPS);
    m_serialScannerTimer = QSharedPointer<QTimer>::create(this);
    if(!m_serialScannerTimer){
        logError("Create Serial sanner Monitor Timer failed");
        return false;
    }

    connect(m_serialScannerTimer.get(), SIGNAL(timeout()), this, SLOT(handleSerialScannerTimeOut()));
    m_serialScannerTimer->setInterval(TIMEOUT_SERIAL_SCANNER);
    m_serialScannerTimer->start();
    return true;
}

bool AppController::initTestDeviceServer()
{
    m_clientSocket = QSharedPointer<QUdpSocket>::create(this);
    if(!m_clientSocket){
        logError("Create Socket failed");
        return false;
    }
    if(!m_clientSocket->bind(QHostAddress::AnyIPv4, GWTOOL_TEST_DEVICE_PORT)) {
        appLog("Bind socket failed...");
        return false;
    }
    m_clientSocket->setSocketOption(QAbstractSocket::LowDelayOption, 1);
    connect(m_clientSocket.data(), &QUdpSocket::readyRead, this, &AppController::handleReadyRead);
    //connect(m_clientSocket.data(), QOverload<QAbstractSocket::SocketError>::of(&QUdpSocket::errorOccurred), this, &AppController::handleError);

//    m_connectTimeOutCheck = QSharedPointer<QTimer>::create(this);
//    if(!m_connectTimeOutCheck) {
//        logError("Create connect  check Timer failed");
//        return false;
//    }
//    m_connectTimeOutCheck->setInterval(TIMEOUT_CONNECTION);
//    connect(m_connectTimeOutCheck.get(), SIGNAL(timeout()), this, SLOT(handleConnectTimeOut()));

    return true;
}

bool AppController::initFixtureDeviceServer()
{
    if(m_fixtureClientSocket){
        m_fixtureClientSocket->close();
        m_fixtureClientSocket = nullptr;
    }
    m_fixtureClientSocket = QSharedPointer<QUdpSocket>::create(this);
    if(!m_fixtureClientSocket) {
        appLog("Create fixture Socket failed ...",LogColor::COLOR_FAILED,false);
        return false;
    }
    if(!m_fixtureClientSocket->bind(QHostAddress::AnyIPv4, GWTOOL_FIXTURE_DEVICE_PORT)) {
        appLog("Bind fixture socket failed ...",LogColor::COLOR_FAILED,false);
        return false;
    }

    m_fixtureClientSocket->setSocketOption(QAbstractSocket::LowDelayOption, 1);
    connect(m_fixtureClientSocket.data(), &QUdpSocket::readyRead, this, &AppController::handleReadyReadFixture);

    return true;
}

bool AppController::initScannerSerialPort()
{
    m_serialPort.setPortName(SERIAL_PORT_NAME);
    m_serialPort.setBaudRate(QSerialPort::Baud9600);
    m_serialPort.setDataBits(QSerialPort::Data8);
    m_serialPort.setParity(QSerialPort::NoParity);
    m_serialPort.setStopBits(QSerialPort::OneStop);
    m_serialPort.setFlowControl(QSerialPort::NoFlowControl);
    if (m_serialPort.open(QIODevice::ReadWrite)) {

        m_scannerSerialReader = QSharedPointer<ScannerSerialReader>::create(&m_serialPort, this);
        QObject::connect(m_scannerSerialReader.get(), &ScannerSerialReader::newDataAvailable, [&](const QByteArray &data){
            qDebug() << "Received data: " << data;
            QString varValue = QString::fromUtf8(data);
            if(varValue.startsWith("V", Qt::CaseInsensitive)) {
                appLog(QString("[扫码枪]版本号:%1...").arg(varValue), LogColor::COLOR_TIPS);
                m_hw = varValue;
                emit scannerHwChanged(varValue);
            }else if(varValue.startsWith("ZL", Qt::CaseInsensitive)) {
                appLog(QString("[扫码枪]设备号:%1...").arg(varValue), LogColor::COLOR_TIPS);
                m_deviceId = varValue;
                emit scannerDeviceIdChanged(varValue);
            } else {
                appLog(QString("[扫码枪]未识别的信息:%1...").arg(varValue), LogColor::COLOR_TIPS);
            }
        });
        appLog("[提示]扫码枪连接成功...", LogColor::COLOR_SUCCESS);
        return true;
    }
    appLog("[提示]扫码枪未连接...", LogColor::COLOR_TIPS);
    return false;
}

void AppController::handleConnected(int state, const QString& deviceID, const QString & sw, const QString & hw)
{
    appLog(QString("handleConnected state:%1 deviceId:%2 sw:%3 hw:%4").arg(state).arg(deviceID, sw, hw),LogColor::COLOR_INFO, false);

    if(state == RequestResult::SUCCESS){
        m_handShakeOkTestDevice  = true;
    }else {
        m_handShakeOkTestDevice  = false;
    }
    setConnectState(state, deviceID, sw, hw);
}

void AppController::handleFixtureConnected(int state)
{
    if(state == RequestResult::SUCCESS){
        m_handShakeOKFixture  = true;
    }else {
        m_handShakeOKFixture  = false;
    }
    appLog(QString("handleConnected state:%1").arg(state),LogColor::COLOR_INFO, false);
    setFixtureConnectState(state);
}

void AppController::handleDisConnected()
{
    appLog("Server is disconnected ...");
    m_socketTimer->stop();
}

void AppController::handleReadyRead()
{
    QByteArray data; // = m_clientSocket->readAll();
    data.resize(m_clientSocket->pendingDatagramSize());
    quint16 port;
    m_clientSocket->readDatagram(data.data(), data.size(), &m_serverAddr, &port);
    /// Process the received data.
    QSharedPointer<Message> msg = QSharedPointer<Message>::create();
    memcpy(msg.get(), data.data(), data.size());
    QMutexLocker locker(&m_msgQueueMutex);
    m_msgQueue.enqueue(msg);
}

void AppController::handleReadyReadFixture()
{
    QByteArray data; // = m_clientSocket->readAll();
    data.resize(m_fixtureClientSocket->pendingDatagramSize());
    quint16 port;
    m_fixtureClientSocket->readDatagram(data.data(), data.size(), &m_fixtureServerAddr, &port);
    /// Process the received data.
    QSharedPointer<Message> msg = QSharedPointer<Message>::create();
    //qDebug()<<"data"<<data;
    memcpy(msg.get(), data.data(), data.size());
    QMutexLocker locker(&m_msgQueueMutex);
    m_msgQueue.enqueue(msg);
}

void AppController::handleError(QAbstractSocket::SocketError error)
{
    const QMetaObject &metaObject = QAbstractSocket::staticMetaObject;
    int enumIndex = metaObject.indexOfEnumerator("SocketError");
    QMetaEnum socketErrorEnum = metaObject.enumerator(enumIndex);
    const char *errorString = socketErrorEnum.valueToKey(error);

    if (errorString) {
         appLog(QString("Socket error: %1").arg(errorString));
    } else {
         appLog(QString("Unknown socket error"));
    }
}

void AppController::handleSocketTimeOut()
{
    if(!handleSpecialTest()) return;

    handleHandshakeWithTestDevice();

    hanldeHeartBeatWithTestDevice();

    handleHandshakeWithFixtureDevice();

    hanldeHeartBeatWithFixtureDevice();


    if(checkExistTaskRunning()){
        m_taskTimeoutCounter++;
    }

    if(m_taskTimeoutCounter > TIMEOUT_TASK) {
        appLog(" It's time out to test a task ! please check your device !", LogColor::COLOR_WARNING, false);
        if(checkExistTaskRunning()){
            setTaskFailed();
        }
    }
    if(m_handShakeOkTestDevice){
        requestHeartBeatTestDevice();
    }
    if(m_handShakeOKFixture){
        requestHeartBeatFixture();
    }

    //appLog("This is a heart beat messsage...");
}

void AppController::handleConnectTimeOut()
{
    setConnectState(RequestResult::TIMEOUT);
}

void AppController::handleSerialScannerTimeOut()
{
    QList<QSerialPortInfo> serialPortList = QSerialPortInfo::availablePorts();

    // 遍历串口列表
    bool bFind = false;
    foreach (const QSerialPortInfo &serialPortInfo, serialPortList) {
        if (serialPortInfo.portName() == SERIAL_PORT_NAME) {
            if (!serialPortInfo.isNull()) {
                appLog("Serial port is connected.", LogColor::COLOR_INFO, false);
            } else {
                appLog("Serial port is disconnected.", LogColor::COLOR_INFO, false);
            }
            bFind = true;
            if(!m_serialScannerConnect){
                m_serialScannerConnect = initScannerSerialPort();
            }
            break; // 找到指定串口后结束遍历
        }
    }
    if(!bFind){
        m_serialPort.close();
        if(m_serialScannerConnect)
            appLog("[提示]扫码枪未连接...", LogColor::COLOR_TIPS, false);
        m_serialScannerConnect = false;
    }
}

void AppController::handleMessage(int result, QString msg)
{
    if (!msg.isEmpty()) {
        //appLog(QString("Socket data info: %1 [result:%2]").arg(msg).arg(result), LogColor::COLOR_INFO, false);
    } else {
        appLog(QString("Unknown socket error  [result:%1]").arg(result), LogColor::COLOR_INFO, false);
    }
}

void AppController::handleHandshakeWithTestDevice()
{
    if(!m_handShakeOkTestDevice){
//        if( (m_connectState == RequestResult::FAILED || m_connectState == RequestResult::TIMEOUT) && m_handshakeWithTestDeviceCounter > TIMEOUT_HAND_SHAKE) {
//            requestConnect();
//            m_handshakeWithFixtureDeviceCounter = 0;
//        }else if((m_connectState == RequestResult::FAILED || m_connectState == RequestResult::TIMEOUT) && m_handshakeWithTestDeviceCounter <= TIMEOUT_HAND_SHAKE) {
//            m_handshakeWithTestDeviceCounter++;
//        }
        static int timeoutCounter = TIMEOUT_HAND_SHAKE;
        //if(m_connectState != RequestResult::SUCCESS) {
            if(timeoutCounter >= TIMEOUT_HAND_SHAKE){
                //initTestDeviceServer();
                requestConnect();
                //setConnectState(RequestResult::TESTING);
                timeoutCounter = 0;
            }
            timeoutCounter++;
        //}
    }
}

void AppController::hanldeHeartBeatWithTestDevice()
{
    if(!m_handShakeOkTestDevice) return;
    m_heartBeatCounter++;
    if(m_heartBeatCounter > TIMEOUT_HEART_BEAT) {
        setConnectState(RequestResult::TIMEOUT);
        appLog(" It's time out to connect with server ! please check your test device !", LogColor::COLOR_WARNING, false);
        if(checkExistTaskRunning()){
            setTaskFailed();
        }
        m_heartBeatCounter = 0;
        appLog(QString("待测设备连接超时,等待连接中..."), LogColor::COLOR_WARNING, false);
        m_handShakeOkTestDevice = false;
        //requestConnect();
    }
}

void AppController::handleHandshakeWithFixtureDevice()
{
    if(!m_handShakeOKFixture){
//        if( (m_fixtureConnectState == RequestResult::FAILED || m_fixtureConnectState == RequestResult::TIMEOUT) && m_handshakeWithFixtureDeviceCounter > TIMEOUT_HAND_SHAKE) {
//            requestFixtureConnect();
//            m_handshakeWithFixtureDeviceCounter = 0;
//        }else if((m_fixtureConnectState == RequestResult::FAILED || m_fixtureConnectState == RequestResult::TIMEOUT) && m_handshakeWithFixtureDeviceCounter <= TIMEOUT_HAND_SHAKE) {
//            m_handshakeWithFixtureDeviceCounter++;
//        }
        static int timeoutCounterFixture = TIMEOUT_HAND_SHAKE;
        //if(m_handShakeOKFixture != RequestResult::SUCCESS) {
            if(timeoutCounterFixture >= TIMEOUT_HAND_SHAKE){
                //initFixtureDeviceServer();
                requestFixtureConnect();
                //setFixtureConnectState(RequestResult::TESTING);
                timeoutCounterFixture = 0;
            }
            timeoutCounterFixture++;
        //}
    }
}

void AppController::hanldeHeartBeatWithFixtureDevice()
{
    if(!m_handShakeOKFixture) return;
    m_heartBeatCounterFixture++;
    if(m_heartBeatCounterFixture > TIMEOUT_HEART_BEAT) {
        setFixtureConnectState(RequestResult::TIMEOUT);
        appLog(" It's time out to connect with server ! please check your fiture device !", LogColor::COLOR_WARNING, false);
        if(checkExistTaskRunning()){
            setTaskFailed();
        }
        m_heartBeatCounterFixture = 0;
        appLog(QString("夹具设备连接超时,等待连接中..."), LogColor::COLOR_WARNING,false);
        m_handShakeOKFixture = false;
        //requestFixtureConnect();
    }
}

bool AppController::handleSpecialTest()
{
    if(m_bWatchDogTesting == RequestResult::TESTING/* || m_standbyState == RequestResult::TESTING|| m_bAccAwakenTesting || m_bMsgAwakenTesting*/) {
        m_taskTimeoutCounter = 0;
        m_rebootCounter++;
        if(m_rebootCounter > TIMEOUT_REBOOT) {
            appLog(QString("rebootCounter : %1").arg(m_rebootCounter), LogColor::COLOR_INFO, false);
            requestHeartBeatTestDevice();
            requestHeartBeatFixture();
            m_rebootCounter = 0;
        }
        return false;
    }


    if(m_standbyState == RequestResult::TESTING){
        static int standByCounter = 0;

        if(standByCounter > TIMEOUT_STANDBY) {
            if(m_connectState == RequestResult::TIMEOUT) {
                //setStandbyTestState(RequestResult::SUCCESS);
                requestCheckElecControl();
                standByCounter = 0;
            }
        }
        standByCounter++;
    }
    return true;
}

void AppController::handlePowerOn(int state,  const QString& mcuAcc,  const QString& mcuOn, const QString &g9x, const QString &ec20, const QString &mcu, const QString &g9xError, const QString &ec20Error, const QString &mcuError)
{
    setPowerOn(state, mcuAcc, mcuOn, g9x, g9xError,ec20, ec20Error, mcu, mcuError);
}

void AppController::sendData(Message &msg, uint8_t serverType)
{
    msg.crc = crc32(msg.payload, MESSAGE_PAYLOAD_MAX_SIZE);

    if(serverType == ServerType::SERVER_TEST_DEVICE) {
        if(m_clientSocket) {
            qint64 sended = m_clientSocket->writeDatagram((const char*)&msg, sizeof(msg), QHostAddress(m_serverIP), m_serverPort);
            appLog(QString("Send data size %1 [m_serverAddr:%2]").arg(sended).arg(m_serverIP), LogColor::COLOR_INFO, false);
        }else {

        }
    }else if(serverType == ServerType::SERVER_FIXTURE_DEVICE){
        if(m_fixtureClientSocket) {
            qint64 sended = m_fixtureClientSocket->writeDatagram((const char*)&msg, sizeof(msg), QHostAddress(m_fixtureServerIP), m_fixtureServerPort);
            appLog(QString("Send data size %1 [m_fixtureServerAddr:%2]").arg(sended).arg(m_fixtureServerIP), LogColor::COLOR_INFO, false);
        }
    }

}

bool AppController::checkConnect()
{
    if(m_connectState != RequestResult::SUCCESS) {
        appLog("设备未连接 ...", LogColor::COLOR_WARNING);
        return false;
    }
    return true;
}

bool AppController::checkSingleTest(bool enableSingleTest)
{
    if(m_autoTestState == RequestResult::TESTING) return true;
    if(!enableSingleTest){
        if(!checkEnableSingleTest()){
            return false;
        }
    }
    return true;
}

bool AppController::commomRequestWithoutPayload(uint16_t serviceId, uint16_t cmdId, uint8_t serverType, uint8_t msgType, uint32_t head)
{
    QString type = QString("msgType:%1").arg(msgType);
    QString info = QString("[Socket data info]Send message:serverid:%1, cmdid:%2 ").arg(serviceId, cmdId) + type;
    //appLog(info, LogColor::COLOR_DEBUG, false);
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.head = head;
    msg.serviceID = serviceId;
    msg.cmdID = cmdId;
    msg.messageType = msgType;
    msg.payloadLength = 0;

    sendData(msg, serverType);
    return true;
}

bool AppController::commomRequestWithPayload(QJsonObject jsPayload, uint16_t serviceId, uint16_t cmdId, uint8_t serverType, uint8_t msgType, uint32_t head)
{
    QString type = QString("msgType:%1").arg(msgType);
    QString info = QString("[Socket data info]Send message:serverid:%1, cmdid:%2 ").arg(serviceId, cmdId) + type;
    appLog(info, LogColor::COLOR_DEBUG, false);
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.head = head;
    msg.serviceID = serviceId;
    msg.cmdID = cmdId;
    msg.messageType = msgType;

    try {
        QJsonDocument jsDoc(jsPayload);
        QByteArray byteArray = jsDoc.toJson(QJsonDocument::Compact);
        msg.payloadLength = byteArray.length();
        memcpy(msg.payload, reinterpret_cast<const uint8_t*>(byteArray.data()), msg.payloadLength);
    } catch (const std::exception& e) {
        appLog(QString("Handle message error %1").arg(e.what()), LogColor::COLOR_ERROR, false);
    }

    sendData(msg, serverType);
    return true;
}

void AppController::requestFixtureConnect()
{
    commomRequestWithoutPayload(SERVICE_ID_FIXTURE_COMMUNICAT_MANAGER, CMD_ID_FIXTURE_HAND_SHAKE, ServerType::SERVER_FIXTURE_DEVICE);
}

void AppController::requestConnect()
{
    commomRequestWithoutPayload(SERVICE_ID_COMMUNICATION_MANAGER, CMD_ID_HAND_SHAKE);
}

void AppController::requestHeartBeatTestDevice()
{
    commomRequestWithoutPayload(SERVICE_ID_COMMUNICATION_MANAGER, CMD_ID_HEART_BEAT);
}

void AppController::requestHeartBeatFixture()
{
    commomRequestWithoutPayload(SERVICE_ID_FIXTURE_COMMUNICAT_MANAGER, CMD_ID_FIXTURE_HEART_BEAT, ServerType::SERVER_FIXTURE_DEVICE);
}

void AppController::requestPowerOn()
{
    commomRequestWithoutPayload(SERVICE_ID_POWER_TEST, CMD_ID_POWER_ON_TEST);
}

void AppController::requestCheckElecControl()
{
    commomRequestWithoutPayload(SERVICE_ID_FIXTURE_CHECK_MANAGER, CMD_ID_FIXTURE_CHECK_STANDBY_ELEC, ServerType::SERVER_FIXTURE_DEVICE);
}

void AppController::requestStandbyControl(bool onSwitch)
{
    QJsonObject jsonObj;
    QJsonObject jsArray;
    QJsonObject jsAcc, jsOn, jsKl30;
    QJsonObject ctrlCmdObject;
    if(onSwitch) {
        ctrlCmdObject["acc"] = "on";
        ctrlCmdObject["on"] = "on";
        ctrlCmdObject["kl30"] = "on";
    }else {
        ctrlCmdObject["acc"] = "off";
        ctrlCmdObject["on"] = "off";
        ctrlCmdObject["kl30"] = "off";
    }
    jsonObj["ctrl_cmd"] = ctrlCmdObject;
    //QJsonDocument jsonDoc = QJsonDocument(jsonObj);
    //qDebug() << jsonDoc.toJson();
    commomRequestWithPayload(jsonObj, SERVICE_ID_FIXTURE_CONTROL_MANAGER, CMD_ID_FIXTURE_POWER_CONTROL, ServerType::SERVER_FIXTURE_DEVICE);
}

void AppController::requestStandby()
{
    commomRequestWithoutPayload(SERVICE_ID_POWER_TEST, CMD_ID_STANDBY_TEST);
}

void AppController::requestAccAwaken(const QString& step)
{
    QJsonObject jsObj;
    jsObj.insert("cmd_step", QJsonValue::fromVariant(step));
    commomRequestWithPayload(jsObj,SERVICE_ID_POWER_TEST, CMD_ID_ACC_AWAKEN_TEST);
}

void AppController::requestMsgAwaken(const QString& step)
{
    QJsonObject jsObj;
    jsObj.insert("cmd_step", QJsonValue::fromVariant(step));
    commomRequestWithPayload(jsObj, SERVICE_ID_POWER_TEST, CMD_ID_MSG_AWAKEN_TEST);
}

void AppController::request4gg9xConnect()
{
    commomRequestWithoutPayload(SERVICE_ID_COMMUNICATION_TEST, CMD_ID_4G_G9X_TEST);
}

void AppController::requestUsbNetwork()
{
    commomRequestWithoutPayload(SERVICE_ID_COMMUNICATION_TEST, CMD_ID_USB_NETWORK_CARD_TEST);
}

void AppController::requestWifiConnect()
{
    commomRequestWithoutPayload(SERVICE_ID_COMMUNICATION_TEST, CMD_ID_WIFI_TEST);
}

void AppController::requestBackupBattery()
{
    commomRequestWithoutPayload(SERVICE_ID_POWER_TEST, CMD_ID_BACKUP_BATTERY_TEST);
}

void AppController::requestBackupBatteryFixture(const QString &active)
{
    QJsonObject jsonObj;
    QJsonObject ctrlCmdObject;
    ctrlCmdObject["switch"] = active;
    jsonObj["ctrl_cmd"] = ctrlCmdObject;
    commomRequestWithPayload(jsonObj, SERVICE_ID_FIXTURE_CONTROL_MANAGER, CMD_ID_FIXTURE_BACKUP_BATTERY_CONTROL, ServerType::SERVER_FIXTURE_DEVICE);
}

void AppController::requestSdCard()
{
    commomRequestWithoutPayload(SERVICE_ID_EXTERNAL_STORAGE_TEST, CMD_ID_SD_CARD_TEST);
}

void AppController::requestHsmEncryption()
{
    commomRequestWithoutPayload(SERVICE_ID_HSM_TEST, CMD_ID_HSM_ENCRYPTION_TEST);
}

void AppController::requestHsmChipId()
{
    commomRequestWithoutPayload(SERVICE_ID_HSM_TEST, CMD_ID_HSM_CHIP_ID_TEST);
}

void AppController::requestWatchDog(const QString& step)
{
    QJsonObject jsObj;
    jsObj.insert("cmd_step", QJsonValue::fromVariant(step));

    commomRequestWithPayload(jsObj, SERVICE_ID_POWER_TEST, CMD_ID_WATCH_DOG_TEST);
}

void AppController::requestSetHw(const QString &hw)
{
    QJsonObject jsObj;
    jsObj.insert("hardware_version", QJsonValue::fromVariant(hw));
    commomRequestWithPayload(jsObj, SERVICE_ID_OFFLINE_SETTING, CMD_ID_SET_HW_TEST);
}

void AppController::requestSetDeviceId(const QString &deviceId)
{
    QJsonObject jsObj;
    jsObj.insert("deviceId", QJsonValue::fromVariant(deviceId));
    commomRequestWithPayload(jsObj, SERVICE_ID_OFFLINE_SETTING, CMD_ID_SET_DEVICE_ID_TEST);
}

void AppController::requestCan()
{
    commomRequestWithoutPayload(SERVICE_ID_COMMUNICATION_TEST, CMD_ID_CAN_TEST);
}

void AppController::requestCanFixture(const QString &active)
{
    QJsonObject jsonObj;
    QJsonObject ctrlCmdObject;
    ctrlCmdObject["active"] = active;
    jsonObj["ctrl_cmd"] = ctrlCmdObject;
    commomRequestWithPayload(jsonObj, SERVICE_ID_FIXTURE_CONTROL_MANAGER, CMD_ID_FIXTURE_CAN_CONTROL, ServerType::SERVER_FIXTURE_DEVICE);
}

void AppController::requestT1()
{
    commomRequestWithoutPayload(SERVICE_ID_COMMUNICATION_TEST, CMD_ID_T1_NETWORK_TEST);
}

void AppController::requestDial()
{
    commomRequestWithoutPayload(SERVICE_ID_COMMUNICATION_TEST, CMD_ID_DIAL_UP_TEST);
}

void AppController::requestSearchSatellite()
{
    commomRequestWithoutPayload(SERVICE_ID_GNSS_TEST, CMD_ID_SEARCH_SATELLITE_TEST);
}

void AppController::requestHighLevel()
{
    commomRequestWithoutPayload(SERVICE_ID_IO_TEST, CMD_ID_HIGH_LEVELS_TEST);
}

void AppController::requestLowLevel()
{
    commomRequestWithoutPayload(SERVICE_ID_IO_TEST, CMD_ID_LOW_LEVELS_TEST);
}

void AppController::requestAdc()
{
    commomRequestWithoutPayload(SERVICE_ID_IO_TEST, CMD_ID_ADC_TEST);
}

void AppController::requestAntennaConnect()
{
    commomRequestWithoutPayload(SERVICE_ID_ANTENNA_TEST, CMD_ID_ANTENNA_CONNECT_TEST);
}

void AppController::requestAntennaOpen()
{
    commomRequestWithoutPayload(SERVICE_ID_ANTENNA_TEST, CMD_ID_ANTENNA_OPEN_TEST);
}

void AppController::requestAntennaShort()
{
    commomRequestWithoutPayload(SERVICE_ID_ANTENNA_TEST, CMD_ID_ANTENNA_SHORT_TEST);
}

void AppController::requestAntennaShortFixture(const QString &shortCmd)
{
    QJsonObject jsonObj;
    QJsonObject ctrlCmdObject;
    ctrlCmdObject["short"] = shortCmd;
    jsonObj["ctrl_cmd"] = ctrlCmdObject;
    commomRequestWithPayload(jsonObj, SERVICE_ID_FIXTURE_CONTROL_MANAGER, CMD_ID_FIXTURE_ANTENNA_CONTROL, ServerType::SERVER_FIXTURE_DEVICE);
}

void AppController::requestLin()
{
    commomRequestWithoutPayload(SERVICE_ID_COMMUNICATION_TEST, CMD_ID_LIN_TEST);
}

void AppController::requestLinFixture(const QString &active)
{
    QJsonObject jsonObj;
    QJsonObject ctrlCmdObject;
    ctrlCmdObject["active"] = active;
    jsonObj["ctrl_cmd"] = ctrlCmdObject;
    commomRequestWithPayload(jsonObj, SERVICE_ID_FIXTURE_CONTROL_MANAGER, CMD_ID_FIXTURE_LIN_CONTROL, ServerType::SERVER_FIXTURE_DEVICE);
}

void AppController::requestBatteryCharge()
{
    commomRequestWithoutPayload(SERVICE_ID_POWER_TEST, CMD_ID_BAKUP_BATTERY_CHARGE_TEST);
}

void AppController::requestIoTestFromTestDevice()
{
    commomRequestWithoutPayload(SERVICE_ID_IO_TEST, CMD_ID_CONNECT_IO_TEST);
}

void AppController::requestHighLevelFromFixture()
{
    QJsonObject jsonObj;
    QJsonObject ctrlCmdObject;
    ctrlCmdObject["io_ctrl"] = "high";
    jsonObj["ctrl_cmd"] = ctrlCmdObject;
    commomRequestWithPayload(jsonObj, SERVICE_ID_FIXTURE_CONTROL_MANAGER, CMD_ID_FIXTURE_IO_CONTROL, ServerType::SERVER_FIXTURE_DEVICE);
}

void AppController::requestLowLevelFromFixture()
{
    QJsonObject jsonObj;
    QJsonObject ctrlCmdObject;
    ctrlCmdObject["io_ctrl"] = "low";
    jsonObj["ctrl_cmd"] = ctrlCmdObject;
    commomRequestWithPayload(jsonObj, SERVICE_ID_FIXTURE_CONTROL_MANAGER, CMD_ID_FIXTURE_IO_CONTROL, ServerType::SERVER_FIXTURE_DEVICE);
}

void AppController::requestEc20GPIO3FromDevice()
{
    QJsonObject jsonObj;
    jsonObj["ctrl_cmd"] = "high";
    commomRequestWithPayload(jsonObj, SERVICE_ID_CONTROL_MANAGE, CMD_ID_EC20_GPIO3_LEVEL);
}

void AppController::requestG9SysWake1FromFixture()
{
    commomRequestWithoutPayload(SERVICE_ID_FIXTURE_CHECK_MANAGER, CMD_ID_FIXTURE_CHECK_G9_SYS_WAKE1, ServerType::SERVER_FIXTURE_DEVICE);
}

void AppController::requestG9SysWake0FromFixture()
{
    commomRequestWithoutPayload(SERVICE_ID_FIXTURE_CHECK_MANAGER, CMD_ID_FIXTURE_G9_SYS_WAKE0_CONTROL, ServerType::SERVER_FIXTURE_DEVICE);
}

void AppController::exportTestResult(QXlsx::Document& xlsx, const QString &colunm, int state, int& successCounter, int& failedCounter, int& untestCounter)
{
    if(state == RequestResult::SUCCESS) {
        xlsx.write(colunm, QString("通过"), m_formatResultSuccess);
        successCounter++;
    }else if(state == RequestResult::UNTEST){
        xlsx.write(colunm, QString("未测试"), m_formatUnTest);
        untestCounter++;
    }else {
        xlsx.write(colunm, QString("失败"), m_formatResultFailed);
        failedCounter++;
    }
}

bool AppController::checkExistTaskRunning()
{
    //if(m_autoTestState == RequestResult::TESTING) return true;
    if( m_powerOnState == RequestResult::TESTING ||
        m_standbyState == RequestResult::TESTING ||
        m_accAwakenState == RequestResult::TESTING ||
        m_msgAwakenState == RequestResult::TESTING ||
        m_connect4GG9xState == RequestResult::TESTING ||
        m_usbNetWorkState == RequestResult::TESTING ||
        m_wifiState == RequestResult::TESTING ||
        m_dialNetworkState == RequestResult::TESTING ||
        m_t1NetworkState == RequestResult::TESTING ||
        m_canNetworkState == RequestResult::TESTING ||
        m_linTestState == RequestResult::TESTING ||
        m_lowTestState == RequestResult::TESTING ||
        m_highTestState == RequestResult::TESTING ||
        m_adcTestState == RequestResult::TESTING ||
        m_antennaConnectTestState == RequestResult::TESTING ||
        m_antennaOpenTestState == RequestResult::TESTING ||
        m_antennaShortTestState == RequestResult::TESTING ||
        m_bakupBatteryState == RequestResult::TESTING ||
        m_hsmEncryptionState == RequestResult::TESTING ||
        m_hsmChipState == RequestResult::TESTING ||
        m_hsmChipState == RequestResult::TESTING ||
        m_watchDogState == RequestResult::TESTING ||
        m_hwSettingState == RequestResult::TESTING ||
        m_deviceIdSettingState == RequestResult::TESTING ||
        m_sdCardState == RequestResult::TESTING ||
        m_searchSatelliteTestState == RequestResult::TESTING ||
        m_batteryChargeTestState == RequestResult::TESTING ||
        m_ioTestState == RequestResult::TESTING
        ) {

        return true;
    }
    return false;
}

void AppController::setTaskFailed()
{
    if( m_powerOnState == RequestResult::TESTING ) {
        setPowerOn(RequestResult::TIMEOUT);
    }
    if( m_standbyState == RequestResult::TESTING ) {
        setStandbyTestState(RequestResult::TIMEOUT);
    }
    if( m_accAwakenState == RequestResult::TESTING ) {
        setAccAwakenTestState(RequestResult::TIMEOUT);
    }
    if( m_msgAwakenState == RequestResult::TESTING ) {
        setMsgAwakenTestState(RequestResult::TIMEOUT);
    }
    if( m_connect4GG9xState == RequestResult::TESTING ) {
        setConnect4GG9XTestState(RequestResult::TIMEOUT);
    }
    if( m_usbNetWorkState == RequestResult::TESTING ) {
        setUsbNetWorkTestState(RequestResult::TIMEOUT);
    }
    if( m_wifiState == RequestResult::TESTING ) {
        setWifiTestState(RequestResult::TIMEOUT);
    }
    if( m_dialNetworkState == RequestResult::TESTING ) {
        setDialTestState(RequestResult::TIMEOUT);
    }
    if( m_t1NetworkState == RequestResult::TESTING ) {
        setT1TestState(RequestResult::TIMEOUT);
    }
    if( m_canNetworkState == RequestResult::TESTING ) {
        setCanTestState(RequestResult::TIMEOUT);
    }
    if( m_linTestState == RequestResult::TESTING ) {
        setLinState(RequestResult::TIMEOUT);
    }
    if( m_lowTestState == RequestResult::TESTING ) {
        setLowLevelState(RequestResult::TIMEOUT);
    }
    if( m_highTestState == RequestResult::TESTING ) {
        setHighLevelState(RequestResult::TIMEOUT);
    }
    if( m_adcTestState == RequestResult::TESTING ) {
        setAdcTestState(RequestResult::TIMEOUT);
    }
    if( m_antennaConnectTestState == RequestResult::TESTING ) {
        setAntennaConnectState(RequestResult::TIMEOUT);
    }
    if( m_antennaOpenTestState == RequestResult::TESTING ) {
        setAntennaOpenState(RequestResult::TIMEOUT);
    }
    if( m_antennaShortTestState == RequestResult::TESTING ) {
        setAntennaShortState(RequestResult::TIMEOUT);
    }
    if( m_bakupBatteryState == RequestResult::TESTING ) {
        setBackupBatteryTestState(RequestResult::TIMEOUT);
    }
    if( m_hsmEncryptionState == RequestResult::TESTING ) {
        setHsmEncryptionTestState(RequestResult::TIMEOUT);
    }
    if( m_hsmChipState == RequestResult::TESTING ) {
        setHsmChipIdTestState(RequestResult::TIMEOUT);
    }
    if( m_watchDogState == RequestResult::TESTING ) {
        setWatchDogTestStateEx(RequestResult::TIMEOUT);
    }
    if( m_hwSettingState == RequestResult::TESTING ) {
        setHwSettingTestState(RequestResult::TIMEOUT);
    }
    if( m_deviceIdSettingState == RequestResult::TESTING ) {
        setDeviceIdSettingTestState(RequestResult::TIMEOUT);
    }
    if( m_sdCardState == RequestResult::TESTING ) {
        setSdCardTestState(RequestResult::TIMEOUT);
    }
    if( m_searchSatelliteTestState == RequestResult::TESTING ) {
        setSearchSatelliteTestState(RequestResult::TIMEOUT);
    }
    if( m_batteryChargeTestState == RequestResult::TESTING ) {
        setBatteryChargeTestState(RequestResult::TIMEOUT);
    }
    if(m_ioTestState == RequestResult::TESTING) {
        setIoTestState(RequestResult::TIMEOUT);
    }

}

bool AppController::initAutoTest()
{
    if(!m_autoTestService) return false;

    std::function<bool(void)> autoHwSettingTest = std::bind(&AppController::hwSettingTest, this, m_hw);
    m_autoTestService->AppendTask(SERVICE_ID_OFFLINE_SETTING, CMD_ID_SET_HW_TEST, autoHwSettingTest);

    std::function<bool(void)> autoDeviceIdSettingTest = std::bind(&AppController::deviceIdSettingTest, this, m_deviceId);
    m_autoTestService->AppendTask(SERVICE_ID_OFFLINE_SETTING, CMD_ID_SET_DEVICE_ID_TEST, autoDeviceIdSettingTest);

    std::function<bool(void)> autoPowerOnTest = std::bind(&AppController::powerOnTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_POWER_TEST, CMD_ID_POWER_ON_TEST, autoPowerOnTest);

    std::function<bool(void)> autoCanNetworkTest = std::bind(&AppController::canNetworkTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_COMMUNICATION_TEST, CMD_ID_CAN_TEST, autoCanNetworkTest);

    std::function<bool(void)> autosearchSatelliteTest = std::bind(&AppController::searchSatelliteTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_GNSS_TEST, CMD_ID_SEARCH_SATELLITE_TEST, autosearchSatelliteTest);

    std::function<bool(void)> autoIoTest = std::bind(&AppController::ioTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_IO_TEST, CMD_ID_CONNECT_IO_TEST, autoIoTest);

    std::function<bool(void)> autoBackupBatteryTest = std::bind(&AppController::backupBatteryTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_POWER_TEST, CMD_ID_BACKUP_BATTERY_TEST, autoBackupBatteryTest);

    std::function<bool(void)> autoBatteryChargeTest = std::bind(&AppController::batteryChargeTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_POWER_TEST, CMD_ID_BAKUP_BATTERY_CHARGE_TEST, autoBatteryChargeTest);

    std::function<bool(void)> autoConnect4GG9XTest = std::bind(&AppController::connect4GG9XTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_COMMUNICATION_TEST, CMD_ID_4G_G9X_TEST, autoConnect4GG9XTest);

    std::function<bool(void)> autoWifiConnectTest = std::bind(&AppController::wifiConnectTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_COMMUNICATION_TEST, CMD_ID_WIFI_TEST, autoWifiConnectTest);

    std::function<bool(void)> autoDialNetworkTest = std::bind(&AppController::dialNetworkTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_COMMUNICATION_TEST, CMD_ID_DIAL_UP_TEST, autoDialNetworkTest);

    std::function<bool(void)> autoT1NetworkTest = std::bind(&AppController::t1NetworkTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_COMMUNICATION_TEST, CMD_ID_T1_NETWORK_TEST, autoT1NetworkTest);

    std::function<bool(void)> autoLinTest = std::bind(&AppController::linTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_COMMUNICATION_TEST, CMD_ID_LIN_TEST, autoLinTest);

    std::function<bool(void)> autoUsbNetworkTest = std::bind(&AppController::usbNetworkTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_COMMUNICATION_TEST, CMD_ID_USB_NETWORK_CARD_TEST, autoUsbNetworkTest);

    std::function<bool(void)> autoSdCardTest = std::bind(&AppController::sdCardTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_EXTERNAL_STORAGE_TEST, CMD_ID_SD_CARD_TEST, autoSdCardTest);

    std::function<bool(void)> autoHsmChipIdTest = std::bind(&AppController::hsmChipIdTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_HSM_TEST, CMD_ID_HSM_CHIP_ID_TEST, autoHsmChipIdTest);

    std::function<bool(void)> autoAdcTest = std::bind(&AppController::adcTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_IO_TEST, CMD_ID_ADC_TEST, autoAdcTest);

    std::function<bool(void)> autoAntennaConnectTest = std::bind(&AppController::antennaConnectTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_ANTENNA_TEST, CMD_ID_ANTENNA_CONNECT_TEST, autoAntennaConnectTest);

    std::function<bool(void)> autoAntennaShortTest = std::bind(&AppController::antennaShortTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_ANTENNA_TEST, CMD_ID_ANTENNA_SHORT_TEST, autoAntennaShortTest);

    std::function<bool(void)> autoWatchDogTest = std::bind(&AppController::watchDogTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_POWER_TEST, CMD_ID_WATCH_DOG_TEST, autoWatchDogTest);

    std::function<bool(void)> autoStandbyTest = std::bind(&AppController::standbyTest, this);
    m_autoTestService->AppendTask(SERVICE_ID_POWER_TEST, CMD_ID_STANDBY_TEST, autoPowerOnTest);

    return true;
}

void AppController::AppendTask(uint8_t serviceId, uint8_t cmdId, std::function<bool ()> func)
{
//    AutoTestTask autoTestTask;
//    autoTestTask.m_taskId = m_autoTestList.size();
//    autoTestTask.m_serviceId = serviceId;
//    autoTestTask.m_cmdId = cmdId;
//    autoTestTask.m_func = func;

//    m_autoTestList.push_back(autoTestTask);

//    printf("add task count : %d", autoTestTask.m_taskId);
}

void AppController::runAutoTest()
{
//    QString errorMsg = "";
//    while(m_running) {
//        std::unique_lock<std::mutex> lock(m_cvMutex);
//        if(exeOneTask()){
//            if(m_cv.wait_for(lock, std::chrono::seconds(AUTO_TEST_TASK_TIMEOUT)) == std::cv_status::timeout) {
//                printf("Execute task timeout ! [id:%d]", m_currentTaskId);
//                //errorMsg = QString("Execute task timeout ! [id:%1] [serverid:%2] [cmdid:%3]").arg(m_currentTaskId, m_autoTestList[m_currentTaskId].m_serviceId, m_autoTestList[m_currentTaskId].m_cmdId);
//                m_running = false;
//                m_autoTestState = 2;
//            }
//            m_currentTaskId++;
//            if(m_currentTaskId >= m_autoTestList.size()) {
//                m_running = false;
//                m_autoTestState = 0;
//            }
//        }else {
//            printf("Auto test task error ! [id:%d]", m_currentTaskId);
//            //errorMsg = QString("Execute task timeout ! [id:%1] [serverid:%2] [cmdid:%3]").arg(m_currentTaskId, m_autoTestList[m_currentTaskId].m_serviceId, m_autoTestList[m_currentTaskId].m_cmdId);
//            m_autoTestState = 1;
//        }
//    }
//    printf("Auto test execute end ...");
//    emit setAutoTestState(m_autoTestState, errorMsg);
}

bool AppController::exeOneTask()
{
//    if(m_autoTestList.size() <= 0 || m_currentTaskId >= m_autoTestList.size())
//        return false;
//    if(m_autoTestList[m_currentTaskId].m_func){
//        m_autoTestList[m_currentTaskId].m_func();
//    }else {
//        printf("task func error [id:%d]", m_currentTaskId);
//    }
    return true;
}

bool AppController::exportExcel()
{
    int successCounter = 0, failedCounter = 0, unTestCounter = 0;
    QXlsx::Document xlsx;
    xlsx.setColumnWidth(1, 3, 20.0);
    xlsx.renameSheet("Sheet1", "测试报告");

    QXlsx::Format format, formatTitle, formatService, formatFeature;
    format.setHorizontalAlignment(Format::AlignHCenter);
    format.setVerticalAlignment(Format::AlignVCenter);
    format.setFontBold(true);
    format.setFontSize(20);
    format.setFontColor(QColor(Qt::white));
    format.setPatternBackgroundColor(QColor("#668f32"));

    formatTitle.setHorizontalAlignment(Format::AlignHCenter);
    formatTitle.setVerticalAlignment(Format::AlignVCenter);
    formatTitle.setFontBold(true);
    formatTitle.setFontSize(14);
    formatTitle.setPatternBackgroundColor(QColor("#00aaff"));

    formatService.setHorizontalAlignment(Format::AlignHCenter);
    formatService.setVerticalAlignment(Format::AlignVCenter);
    formatService.setFontBold(true);
    formatService.setFontSize(12);

    formatFeature.setHorizontalAlignment(Format::AlignHCenter);
    formatFeature.setVerticalAlignment(Format::AlignVCenter);
    formatFeature.setFontSize(12);

    m_formatResultSuccess.setHorizontalAlignment(Format::AlignHCenter);
    m_formatResultSuccess.setVerticalAlignment(Format::AlignVCenter);
    m_formatResultSuccess.setFontSize(10);
    m_formatResultSuccess.setFontBold(true);
    m_formatResultSuccess.setFontColor(QColor("#00FF00"));

    m_formatResultFailed.setHorizontalAlignment(Format::AlignHCenter);
    m_formatResultFailed.setVerticalAlignment(Format::AlignVCenter);
    m_formatResultFailed.setFontSize(10);
    m_formatResultFailed.setFontBold(true);
    m_formatResultFailed.setFontColor(QColor("#FF0000"));

    m_formatUnTest.setHorizontalAlignment(Format::AlignHCenter);
    m_formatUnTest.setVerticalAlignment(Format::AlignVCenter);
    m_formatUnTest.setFontSize(10);
    m_formatUnTest.setFontBold(true);
    m_formatUnTest.setFontColor(QColor("#666666"));

    m_formatNormal.setHorizontalAlignment(Format::AlignHCenter);
    m_formatNormal.setVerticalAlignment(Format::AlignVCenter);
    m_formatNormal.setFontSize(10);
    m_formatNormal.setFontBold(true);
    m_formatNormal.setFontColor(QColor("#0000FF"));

    xlsx.write("A1", "德创网关测试报告", format);
    xlsx.mergeCells("A1:C3");
    xlsx.write("A4", "服务名称", formatTitle);
    xlsx.write("B4", "测试项目", formatTitle);
    xlsx.write("C4", "测试结果", formatTitle);

    xlsx.write("A5", "下线配置", formatService);
    xlsx.mergeCells("A5:A6");
    xlsx.write("B5", "硬件版本号配置", formatFeature);
    xlsx.write("B6", "设备ID号配置", formatFeature);
    exportTestResult(xlsx, "C5", m_hwSettingState, successCounter, failedCounter, unTestCounter);
    exportTestResult(xlsx, "C6", m_deviceIdSettingState, successCounter, failedCounter, unTestCounter);

    xlsx.write("A7", "电源测试", formatService);
    xlsx.mergeCells("A7:A11");
    xlsx.write("B7", "开机测试", formatFeature);
    xlsx.write("B8", "待机测试", formatFeature);
    xlsx.write("B9", "备用电池测试", formatFeature);
    xlsx.write("B10", "硬件看门狗测试", formatFeature);
    xlsx.write("B11", "备用电池充电测试", formatFeature);

    exportTestResult(xlsx, "C7", m_powerOnState, successCounter, failedCounter, unTestCounter);
    exportTestResult(xlsx, "C8", m_standbyState, successCounter, failedCounter, unTestCounter);
    exportTestResult(xlsx, "C9", m_bakupBatteryState, successCounter, failedCounter, unTestCounter);
    exportTestResult(xlsx, "C10", m_watchDogState, successCounter, failedCounter, unTestCounter);
    exportTestResult(xlsx, "C11", m_batteryChargeTestState, successCounter, failedCounter, unTestCounter);

    xlsx.write("A12", "通信测试", formatService);
    xlsx.mergeCells("A12:A18");
    xlsx.write("B12", "4G和G9x通信测试", formatFeature);
    xlsx.write("B13", "WIFI测试", formatFeature);
    xlsx.write("B14", "拨号上网测试", formatFeature);
    xlsx.write("B15", "T1网络测试", formatFeature);
    xlsx.write("B16", "LIN测试", formatFeature);
    xlsx.write("B17", "USB测试", formatFeature);
    xlsx.write("B18", "CAN测试", formatFeature);


    exportTestResult(xlsx, "C12", m_connect4GG9xState, successCounter, failedCounter, unTestCounter);
    exportTestResult(xlsx, "C13", m_wifiState, successCounter, failedCounter, unTestCounter);
    exportTestResult(xlsx, "C14", m_dialNetworkState, successCounter, failedCounter, unTestCounter);
    exportTestResult(xlsx, "C15", m_t1NetworkState, successCounter, failedCounter, unTestCounter);
    exportTestResult(xlsx, "C16", m_linTestState, successCounter, failedCounter, unTestCounter);
    exportTestResult(xlsx, "C17", m_usbNetWorkState, successCounter, failedCounter, unTestCounter);
    exportTestResult(xlsx, "C18", m_canNetworkState, successCounter, failedCounter, unTestCounter);

    xlsx.write("A19", "I/O测试", formatService);
    xlsx.mergeCells("A19:A20");
    xlsx.write("B19", "ADC测试", formatFeature);
    xlsx.write("B20", "连接IO测试", formatFeature);
    exportTestResult(xlsx, "C19", m_adcTestState, successCounter, failedCounter, unTestCounter);
    exportTestResult(xlsx, "C20", m_ioTestState, successCounter, failedCounter, unTestCounter);

    xlsx.write("A21", "天线测试", formatService);
    xlsx.mergeCells("A21:A22");
    xlsx.write("B21", "天线接入测试", formatFeature);
    xlsx.write("B22", "天线短路测试", formatFeature);
    exportTestResult(xlsx, "C21", m_antennaConnectTestState, successCounter, failedCounter, unTestCounter);
    exportTestResult(xlsx, "C22", m_antennaShortTestState, successCounter, failedCounter, unTestCounter);


    xlsx.write("A23", "GNSS测试", formatService);
    xlsx.write("B23", "搜星定位测试", formatFeature);
    exportTestResult(xlsx, "C23", m_searchSatelliteTestState, successCounter, failedCounter, unTestCounter);

    xlsx.write("A24", "外挂存储测试", formatService);
    xlsx.write("B24", "SD卡测试", formatFeature);
    exportTestResult(xlsx, "C24", m_sdCardState, successCounter, failedCounter, unTestCounter);

    xlsx.write("A25", "HSM测试", formatService);
    //xlsx.mergeCells("A27:A28");
    //xlsx.write("B27", "HSM加密测试", formatFeature);
    xlsx.write("B25", "HSM芯片ID测试", formatFeature);
    exportTestResult(xlsx, "C25", m_hsmChipState, successCounter, failedCounter, unTestCounter);
    //exportTestResult(xlsx, "C27", m_hsmChipState, successCounter, failedCounter, unTestCounter);

//    xlsx.write("A28", "下线配置测试", formatService);
//    xlsx.mergeCells("A28:A29");
//    xlsx.write("B28", "设备ID测试", formatFeature);
//    xlsx.write("B29", "硬件版本号测试", formatFeature);

//    exportTestResult(xlsx, "C28", m_deviceIdSettingState, successCounter, failedCounter, unTestCounter);
//    exportTestResult(xlsx, "C29", m_hwSettingState, successCounter, failedCounter, unTestCounter);

    QXlsx::Format formatSumary;
    formatSumary.setHorizontalAlignment(Format::AlignHCenter);
    formatSumary.setVerticalAlignment(Format::AlignVCenter);
    formatSumary.setFontBold(true);
    formatSumary.setFontSize(20);
    formatSumary.setFontColor(QColor(Qt::white));
    formatSumary.setPatternBackgroundColor(QColor("#668f32"));
    xlsx.write("A26", "测试汇总", format);
    xlsx.mergeCells("A26:C28");
    xlsx.write("B29", "条数", formatService);
    xlsx.write("A30", "测试通过", formatService);
    xlsx.write("A31", "测试失败", formatService);
    xlsx.write("A32", "已测试条数", formatService);
    xlsx.write("A33", "未测试条数", formatService);
    xlsx.write("A34", "测试通过率", formatService);
    xlsx.write("B30", successCounter, m_formatResultSuccess);
    xlsx.write("B31", failedCounter, m_formatResultFailed);
    xlsx.write("B32", successCounter+failedCounter, m_formatNormal);
    xlsx.write("B33", unTestCounter, m_formatNormal);
    if((successCounter+failedCounter) == 0) {
        xlsx.write("B34", "0%", m_formatNormal);
    }else {
        xlsx.write("B34", QString("%1%").arg(successCounter*100 / (successCounter + failedCounter) ), m_formatNormal);
    }

    xlsx.write("A35", "图形统计", format);
    xlsx.mergeCells("A35:C37");

    Chart *pieChart = xlsx.insertChart(38, 0, QSize(400, 300));
    pieChart->setChartType(Chart::CT_BarChart);
    pieChart->setChartLegend(Chart::Top);
    pieChart->setChartTitle("统计结果");
    pieChart->addSeries(CellRange("A29:B31"), NULL, true, true, true);

    QDateTime dateTime = QDateTime::currentDateTime();
    xlsx.write("A55", "设备信息", format);
    xlsx.mergeCells("A55:C57");
    xlsx.write("A58", "设备ID", formatService);
    xlsx.write("A59", "软件版本号", formatService);
    xlsx.write("A60", "硬件版本号", formatService);
    xlsx.write("A61", "待测设备IP地址", formatService);
    xlsx.write("A62", "待测设备IP端口", formatService);
    xlsx.write("A63", "夹具设备IP地址", formatService);
    xlsx.write("A64", "夹具设备IP端口", formatService);
    xlsx.write("A65", "报告日期", formatService);
    xlsx.write("B58", m_deviceId, m_formatNormal);
    xlsx.mergeCells("B58:C58");
    xlsx.write("B59", m_sw, m_formatNormal);
    xlsx.mergeCells("B59:C59");
    xlsx.write("B60", m_hw, m_formatNormal);
    xlsx.mergeCells("B60:C60");
    xlsx.write("B61", m_serverIP, m_formatNormal);
    xlsx.mergeCells("B61:C61");
    QString port = UNKNOWN_MESSAGE;
    if(m_serverPort != 0){
        port = std::to_string(m_serverPort).c_str();
    }
    xlsx.write("B62", port, m_formatNormal);
    xlsx.mergeCells("B62:C62");
    xlsx.write("B63", m_fixtureServerIP, m_formatNormal);
    xlsx.mergeCells("B63:C63");
    QString portFixture = UNKNOWN_MESSAGE;
    if(m_fixtureServerPort != 0){
        portFixture = std::to_string(m_fixtureServerPort).c_str();
    }
    xlsx.write("B64", portFixture, m_formatNormal);
    xlsx.mergeCells("B64:C64");
    xlsx.write("B65", dateTime.toString("yyyy年MM月dd日 hh:mm:ss"), m_formatNormal);
    xlsx.mergeCells("B65:C65");

    if(xlsx.saveAs(m_reportPath)){
        return RequestResult::SUCCESS;
    }else {
        return RequestResult::FAILED;
    }
}

bool AppController::exportLog()
{
    QDir exeDir = QDir::currentPath();
    QDateTime dateTime = QDateTime::currentDateTime();
    QString logFile = exeDir.filePath( QString("GWToolApp.log"));
    QString targetFile = m_reportDir.filePath( dateTime.toString("网关测试日志_yyyyMMdd_hhmmss_zzz") + QString(".log"));
    targetFile.replace("\\", "/");
    m_logPath = targetFile;
    if(QFile::exists(logFile)){
        if(QFile::exists(targetFile))
            QFile::remove(targetFile);
        if(QFile::copy(logFile, targetFile)) {
            return RequestResult::SUCCESS;
        }
    }
    return RequestResult::FAILED;
}

void AppController::handleHeartBeat()
{

}

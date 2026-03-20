/**
 * @file  		CommonDefine.h
* @brief    	Define common style , struct , macro here.
* @details
* @author		xuqiang
* @email		xu.qiang@zlingsmart.com
* @date			2023-08-10
* @version		V0.0.1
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
#ifndef COMMONDEFINE_H
#define COMMONDEFINE_H
#include <stdint.h>

#define READ_BUFFER_MAX_SIZE                    (2048U)
#define MESSAGE_MIN_SIZE                        13
#define MESSAGE_PAYLOAD_MAX_SIZE                512
#define MESSAGE_HEAD                            0xFFFF1100

///@brief SERVICE ID
#define SERVICE_ID_COMMUNICATION_MANAGER        0x0001
#define SERVICE_ID_POWER_TEST                   0x0002
#define SERVICE_ID_COMMUNICATION_TEST           0x0003
#define SERVICE_ID_IO_TEST                      0x0004
#define SERVICE_ID_ANTENNA_TEST                 0x0005
#define SERVICE_ID_GNSS_TEST                    0x0006
#define SERVICE_ID_EXTERNAL_STORAGE_TEST        0x0007
#define SERVICE_ID_HSM_TEST                     0x0008
#define SERVICE_ID_OFFLINE_SETTING              0x0009
#define SERVICE_ID_CONTROL_MANAGE               0x000A

///@brief CMD ID
#define CMD_ID_HAND_SHAKE                       0x01
#define CMD_ID_HEART_BEAT                       0x02
#define CMD_ID_POWER_ON_TEST                    0x01
#define CMD_ID_STANDBY_TEST                     0x02
#define CMD_ID_ACC_AWAKEN_TEST                  0x03
#define CMD_ID_MSG_AWAKEN_TEST                  0x04
#define CMD_ID_BACKUP_BATTERY_TEST              0x05
#define CMD_ID_WATCH_DOG_TEST                   0x06
#define CMD_ID_BAKUP_BATTERY_CHARGE_TEST        0x07
#define CMD_ID_4G_G9X_TEST                      0x01
#define CMD_ID_WIFI_TEST                        0x02
#define CMD_ID_DIAL_UP_TEST                     0x03
#define CMD_ID_T1_NETWORK_TEST                  0x04
#define CMD_ID_CAN_TEST                         0x05
#define CMD_ID_LIN_TEST                         0x06
#define CMD_ID_USB_NETWORK_CARD_TEST            0x07
#define CMD_ID_LOW_LEVELS_TEST                  0x01
#define CMD_ID_HIGH_LEVELS_TEST                 0x02
#define CMD_ID_ADC_TEST                         0x03
#define CMD_ID_CONNECT_IO_TEST                  0x04
#define CMD_ID_ANTENNA_CONNECT_TEST             0x01
#define CMD_ID_ANTENNA_OPEN_TEST                0x02
#define CMD_ID_ANTENNA_SHORT_TEST               0x03
#define CMD_ID_SEARCH_SATELLITE_TEST            0x01
#define CMD_ID_SD_CARD_TEST                     0x01
#define CMD_ID_HSM_ENCRYPTION_TEST              0x01
#define CMD_ID_HSM_CHIP_ID_TEST                 0x02
#define CMD_ID_SET_DEVICE_ID_TEST               0x01
#define CMD_ID_SET_HW_TEST                      0x02
#define CMD_ID_EC20_GPIO3_LEVEL                 0x01

///@brief SERVICE ID
#define SERVICE_ID_FIXTURE_COMMUNICAT_MANAGER   0x0020
#define SERVICE_ID_FIXTURE_CONTROL_MANAGER      0x0021
#define SERVICE_ID_FIXTURE_CHECK_MANAGER        0x0022

///@brief CMD ID
#define CMD_ID_FIXTURE_HAND_SHAKE               0x01
#define CMD_ID_FIXTURE_HEART_BEAT               0x02
#define CMD_ID_FIXTURE_POWER_CONTROL            0x01
#define CMD_ID_FIXTURE_IO_CONTROL               0x02
#define CMD_ID_FIXTURE_G9_SYS_WAKE0_CONTROL     0x03
#define CMD_ID_FIXTURE_BACKUP_BATTERY_CONTROL   0x04
#define CMD_ID_FIXTURE_ANTENNA_CONTROL          0x05
#define CMD_ID_FIXTURE_CAN_CONTROL              0x06
#define CMD_ID_FIXTURE_LIN_CONTROL              0x07
#define CMD_ID_FIXTURE_CHECK_STANDBY_ELEC       0x01
#define CMD_ID_FIXTURE_CHECK_G9_SYS_WAKE1       0x02
#define CMD_ID_FIXTURE_CHECK_G9_SYS_WAKE0       0x03



///@brief besiness step
#define TEST_STEP_01                            "step01"
#define TEST_STEP_02                            "step02"

///@brief Message HEAD
#define MESSAHE_HEAD                            0xFFFF1100

///@brief SERVER Type
enum  ServerType {
    SERVER_TEST_DEVICE = 0,
    SERVER_FIXTURE_DEVICE
};

///@brief Message Type
enum MessageType {
    REQUEST_TYPE = 0,
    RESPONSE_TYPE,
    NOTIFY_TYPE
};

///@brief Recievied message from server
typedef struct _SerialMessage
{
    uint8_t m_buffer[READ_BUFFER_MAX_SIZE];
    uint32_t m_length;

}SerialMessage;

///@brief the index of Proctocol
typedef enum _ProtocolIndex {
    MESSAGE_INDEX_HEAD1,
    MESSAGE_INDEX_HEAD2,
    MESSAGE_INDEX_HEAD3,
    MESSAGE_INDEX_HEAD4,
}_ProtocolIndex;

///@brief Protocol Message Class. here just for test .
#pragma pack(1)
typedef struct _Message {
    uint32_t head;
    uint16_t serviceID;
    uint8_t cmdID;
    uint8_t messageType;
    uint16_t serialNum;
    uint16_t payloadLength;
    uint8_t payload[MESSAGE_PAYLOAD_MAX_SIZE];
    uint32_t crc;
}Message;
#pragma pack()

///@brief TIMEROUT
#define TIMEOUT_INTERVAL                1000
#define TIMEOUT_CONNECTION              10000
#define TIMEOUT_HEART_BEAT              5
#define TIMEOUT_HAND_SHAKE              5
#define TIMEOUT_REBOOT                  15
#define TIMEOUT_TASK                    30
#define TIMEOUT_STANDBY                 10
#define TIMEOUT_SERIAL_SCANNER          5000

///@brief Test Task Timeout
#define TASK_WATCH_DOG_TIMEOUT          5000

///@brief Request resyult from linux
enum RequestResult {
    SUCCESS = 0,
    FAILED,
    DISCONNECT,
    TESTING,
    TIMEOUT,
    UNTEST,
    UNKNOWN,
};

///@brief LOG color
enum LogColor {
    COLOR_INFO = 0,
    COLOR_DEBUG,
    COLOR_WARNING,
    COLOR_ERROR,
    COLOR_SUCCESS,
    COLOR_FAILED,
    COLOR_TEST,
    COLOR_TIPS,
};

#define UNKNOWN_MESSAGE                 "未知"

#define MAX_THREAD_POOL_COUNT           8

///@brief v2.0
#define TEST_DEVICE_SERVER_IP           "192.168.225.100"
#define FIXTURE_SERVER_IP               "192.168.222.100"
#define TEST_DEVICEE_SERVER_PORT        "35600"
#define FIXTURE_SERVER_PORT             "35600"
#define SERIAL_PORT_NAME                "COM122"
#define GWTOOL_TEST_DEVICE_PORT         12312
#define GWTOOL_FIXTURE_DEVICE_PORT      12313

#define SETTINGS_COMPANY_NAME           "zlingsmart"
#define SETTINGS_APP_NAME               "GWTool"
#define SETTINGS_VALUE_REPORT_PATH      "Settings/ReportPath"
#define SETTINGS_VALUE_AUTOTEST_END     "Settings/AutoTest"
///@brief password
#define SINGLE_TEST_PASS_WORD           "zl123"

#endif // COMMONDEFINE_H

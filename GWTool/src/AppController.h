/**
 * @file       AppController.h
* @brief    	Handle All the bessiness
* @details  	contain the tcp/ip socket communitation and task logic.
*               Due to the non-universal definition of the protocol, there is a lot of redundant code.
* @author		xuqiang
* @email		xu.qiang@zlingsmart.com
* @date        2023-08-09
* @version     V0.0.1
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
#ifndef APPCONTROLLER_H
#define APPCONTROLLER_H

#include <QObject>
#include <QQmlApplicationEngine>
#include <QtNetwork/QTcpSocket>
#include <QtNetwork/QUdpSocket>
#include <QtSerialPort/QSerialPort>
#include <QtSerialPort/QSerialPortInfo>
#include <QSharedPointer>
#include <QThreadPool>
#include <QRunnable>
#include <QMutex>
#include <QQueue>
#include <QMutexLocker>
#include <QTimer>
#include <QAtomicInt>
#include <QDir>
#include <xlsxdocument.h>
#include <QSettings>
#include "CommonDefine.h"
#include "LogModel.h"
#include "ExportWorker.h"
#include "AutoTestService.h"
#include "ScannerSerialReader.h"

class ExportWorker;
class MessageWorker;
class MessageProcessor;
class SettingsWrapper;
class AppController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString appVersion READ appVersion WRITE setAppVersion NOTIFY appVersionChanged FINAL)
    Q_PROPERTY(int fixtureConnectState READ fixtureConnectState WRITE setFixtureConnectState NOTIFY fixtureConnectStateChanged FINAL)
    Q_PROPERTY(int connectState READ connectState WRITE setConnectState NOTIFY connectStateChanged FINAL)
    Q_PROPERTY(QAbstractListModel* logModel READ logModel NOTIFY logModelChanged FINAL)
    Q_PROPERTY(int powerOn READ powerOn WRITE setPowerOn NOTIFY powerOnChanged FINAL)
    Q_PROPERTY(int standbyTestState READ standbyTestState WRITE setStandbyTestState NOTIFY standbyTestStateChanged FINAL)
    Q_PROPERTY(int accAwakenTestState READ accAwakenTestState WRITE setAccAwakenTestState NOTIFY accAwakenTestStateChanged FINAL)
    Q_PROPERTY(int msgAwakenTestState READ msgAwakenTestState WRITE setMsgAwakenTestState NOTIFY msgAwakenTestStateChanged FINAL)
    Q_PROPERTY(int connect4GG9XTestState READ connect4GG9XTestState WRITE setConnect4GG9XTestState NOTIFY connect4GG9XTestStateChanged FINAL) 
    Q_PROPERTY(int usbNetWorkTestState READ usbNetWorkTestState WRITE setUsbNetWorkTestState NOTIFY usbNetWorkTestStateChanged FINAL)
    Q_PROPERTY(int wifiTestState READ wifiTestState WRITE setWifiTestState NOTIFY wifiTestStateChanged FINAL)
    Q_PROPERTY(int backupBatteryTestState READ backupBatteryTestState WRITE setBackupBatteryTestState NOTIFY backupBatteryTestStateChanged FINAL)
    Q_PROPERTY(int sdCardTestState READ sdCardTestState WRITE setSdCardTestState NOTIFY sdCardTestStateChanged FINAL)
    Q_PROPERTY(int hsmEncryptionTestState READ hsmEncryptionTestState WRITE setHsmEncryptionTestState NOTIFY hsmEncryptionTestStateChanged FINAL)
    Q_PROPERTY(int hsmChipIdTestState READ hsmChipIdTestState WRITE setHsmChipIdTestState NOTIFY hsmChipIdTestStateChanged FINAL)
    Q_PROPERTY(int watchDogTestState READ watchDogTestState WRITE setWatchDogTestState NOTIFY watchDogTestStateChanged FINAL)
    Q_PROPERTY(int hwSettingTestState READ hwSettingTestState WRITE setHwSettingTestState NOTIFY hwSettingTestStateChanged FINAL)
    Q_PROPERTY(int deviceIdSettingTestState READ deviceIdSettingTestState WRITE setDeviceIdSettingTestState NOTIFY deviceIdSettingTestStateChanged FINAL)
    Q_PROPERTY(bool exportState READ exportState WRITE setExportState NOTIFY exportStateChanged FINAL)
    Q_PROPERTY(int canTestState READ canTestState WRITE setCanTestState NOTIFY canTestStateChanged FINAL)
    Q_PROPERTY(int t1TestState READ t1TestState WRITE setT1TestState NOTIFY t1TestStateChanged FINAL)
    Q_PROPERTY(int dialTestState READ dialTestState WRITE setDialTestState NOTIFY dialTestStateChanged FINAL)
    Q_PROPERTY(int searchSatelliteTestState READ searchSatelliteTestState WRITE setSearchSatelliteTestState NOTIFY searchSatelliteTestStateChanged FINAL)
    Q_PROPERTY(int highLevelState READ highLevelState WRITE setHighLevelState NOTIFY highLevelStateChanged FINAL)
    Q_PROPERTY(int lowLevelState READ lowLevelState WRITE setLowLevelState NOTIFY lowLevelStateChanged FINAL)
    Q_PROPERTY(int adcTestState READ adcTestState WRITE setAdcTestState NOTIFY adcTestStateChanged FINAL)
    Q_PROPERTY(int antennaConnectState READ antennaConnectState WRITE setAntennaConnectState NOTIFY antennaConnectStateChanged FINAL)
    Q_PROPERTY(int antennaOpenState READ antennaOpenState WRITE setAntennaOpenState NOTIFY antennaOpenStateChanged FINAL)
    Q_PROPERTY(int antennaShortState READ antennaShortState WRITE setAntennaShortState NOTIFY antennaShortStateChanged FINAL)
    Q_PROPERTY(int linState READ linState WRITE setLinState NOTIFY linStateChanged FINAL)
    Q_PROPERTY(int batteryChargeTestState READ batteryChargeTestState WRITE setBatteryChargeTestState NOTIFY batteryChargeTestStateChanged FINAL)
    Q_PROPERTY(int ioTestState READ ioTestState WRITE setIoTestState NOTIFY ioTestStateChanged FINAL)
    Q_PROPERTY(bool singleTest READ singleTest WRITE setSingleTest NOTIFY singleTestChanged FINAL)
    Q_PROPERTY(int autoTestState READ autoTestState WRITE setAutoTestState NOTIFY autoTestStateChanged FINAL)
    Q_PROPERTY(QString scannerHw READ scannerHw WRITE setScannerHw NOTIFY scannerHwChanged FINAL)
    Q_PROPERTY(QString scannerDeviceId READ scannerDeviceId WRITE setScannerDeviceId NOTIFY scannerDeviceIdChanged FINAL)
public:
    static AppController& getInstance();
    /**
    * @brief Init qml engine context
    * @param[in] engine the qml engine.
    * @return false: failed; true : success
    */
    void initQMLEngineContext(QQmlEngine* engine);
signals:
    void scannerHwChanged(const QString& hw);
    void scannerDeviceIdChanged(const QString& deviceId);
    void appVersionChanged(const QString& version);
    void connectStateChanged(int state, const QString& deviceId, const QString & sw, const QString & hw);
    void fixtureConnectStateChanged(int state);
    void logModelChanged(int value);
    void powerOnChanged(int state);
    void standbyTestStateChanged(int state);
    void accAwakenTestStateChanged(int state);
    void msgAwakenTestStateChanged(int state);
    void connect4GG9XTestStateChanged(int state);
    void usbNetWorkTestStateChanged(int state);
    void wifiTestStateChanged(int state);
    void backupBatteryTestStateChanged(int state);
    void sdCardTestStateChanged(int state);
    void hsmEncryptionTestStateChanged(int state);
    void hsmChipIdTestStateChanged(int state);
    void watchDogTestStateChanged(int state);
    void hwSettingTestStateChanged(int state, const QString& hw);
    void deviceIdSettingTestStateChanged(int state, const QString& deviceId);
    void exportStateChanged(bool state, const QString& savePath);
    void canTestStateChanged(int state);
    void t1TestStateChanged(int state);
    void dialTestStateChanged(int state);
    void searchSatelliteTestStateChanged(int state);
    void highLevelStateChanged(int state);
    void lowLevelStateChanged(int state);
    void adcTestStateChanged(int state);
    void antennaConnectStateChanged(int state);
    void antennaOpenStateChanged(int state);
    void antennaShortStateChanged(int state);
    void linStateChanged(int state);
    void batteryChargeTestStateChanged(int state);
    void ioTestStateChanged(int state);
    void singleTestChanged(bool enable);
    void autoTestStateChanged(int state);
private:
    /**
    * @brief Connect the server
    * @detail QML should input server IP and Port.
    * @param[in] ip the server ip.
    * @param[in] port the server port.
    * @return false: failed; true : success
    */
    bool connectServer(const QString& ip = TEST_DEVICE_SERVER_IP, const QString & port = FIXTURE_SERVER_PORT );

    /**
    * @brief Connect the fiture server
    * @detail use default server IP and Port.
    * @param[in] ip the server ip.
    * @param[in] port the server port.
    * @return false: failed; true : success
    */
    bool connectFixtureServer(const QString& ip = FIXTURE_SERVER_IP, const QString & port = FIXTURE_SERVER_PORT );
public:
    /**
    * @brief Proactively disconnect.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool disConnectServer();
    /**
    * @brief Power on Test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool powerOnTest(void);
    /**
    * @brief Standby Test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool standbyTest();
    /**
    * @brief acc/ing awaken Test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool accAwakenTest();
    /**
    * @brief short message awaken Test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool msgAwakenTest();
    /**
    * @brief Connect 4G and G9x Test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool connect4GG9XTest();
    /**
    * @brief The USB network Test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool usbNetworkTest();
    /**
    * @brief Connect WIFI Test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool wifiConnectTest();

    /**
    * @brief Backup battery Test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool backupBatteryTest();

    /**
    * @brief SD card Test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool sdCardTest();

    /**
    * @brief HSM encryption Test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool hsmEncryptionTest();

    /**
    * @brief HSM chip id Test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool hsmChipIdTest();
    /**
    * @brief Watch dog Test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool watchDogTest();

    /**
    * @brief Hardware setting Test.
    * @param[in] hw :  the hardware version.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool hwSettingTest(const QString& hw);

    /**
    * @brief Device ID setting Test.
    * @param[in] deviceId :  the device id .
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool deviceIdSettingTest(const QString& deviceId);

    /**
    * @brief Export the test result.
    * @param[in] savePath :  the export file save path .
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool exportReport(const QString& savePath);
    /**
    * @brief can Test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool canNetworkTest();
    /**
    * @brief T1 Test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool t1NetworkTest();
    /**
    * @brief Dail Test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool dialNetworkTest();
    /**
    * @brief GNSS search satellite test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool searchSatelliteTest();
    /**
    * @brief high level test.
    * @return void
    */
    Q_INVOKABLE bool highLevelTest();
    /**
    * @brief low level test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool lowLevelTest();

    /**
    * @brief adb i/o test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool adcTest();
    /**
    * @brief antenna  connect test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool antennaConnectTest();

    /**
    * @brief antenna  open test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool antennaOpenTest();

    /**
    * @brief antenna  short test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool antennaShortTest();
    /**
    * @brief lin test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool linTest();

    /**
    * @brief The backup battery charge test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool batteryChargeTest();

    /**
    * @brief The io test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool ioTest();

    /**
    * @brief The single test.
    * @param[in] pwd :  the password.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool singleTestCheck(const QString& pwd);
    /**
    * @brief The auto test.
    * @return false: failed; true : success
    */
    Q_INVOKABLE bool autoTest();
public:
    QString appVersion();
    int fixtureConnectState();
    int connectState();
    int powerOn();
    int standbyTestState();
    int accAwakenTestState();
    int msgAwakenTestState();
    int connect4GG9XTestState();
    int usbNetWorkTestState();
    int wifiTestState();
    int backupBatteryTestState();
    int sdCardTestState();
    int hsmEncryptionTestState();
    int hsmChipIdTestState();
    int watchDogTestState();
    int hwSettingTestState();
    int deviceIdSettingTestState();
    bool exportState();
    int canTestState();
    int t1TestState();
    int dialTestState();
    int searchSatelliteTestState();
    int highLevelState();
    int lowLevelState();
    int adcTestState();
    int antennaConnectState();
    int antennaOpenState();
    int antennaShortState();
    int linState();
    int batteryChargeTestState();
    int ioTestState();
    bool singleTest();
    int autoTestState();
    QString scannerDeviceId();
    QString scannerHw();
    void setScannerHw(const QString& hw);
    void setScannerDeviceId(const QString& deviceId);
    /**
    * @brief set application's version.
    * @param[in] version :  the application version.
    * @return void
    */
    void setAppVersion(const QString& version);

    /**
    * @brief set connect the server status.
    * @param[in] state :  the connection status, ref<ConnectStatus>.
    * @return void
    */
    void setFixtureConnectState(int state);
    /**
    * @brief set connect the server status.
    * @param[in] state :  the connection status, ref<ConnectStatus>.
    * @param[in] deviceID : the device ID.
    * @param[in] sw : the software ID.
    * @param[in] hw : the hardware ID.
    * @return void
    */
    void setConnectState(int state, const QString& deviceID = UNKNOWN_MESSAGE, const QString & sw = UNKNOWN_MESSAGE, const QString & hw = UNKNOWN_MESSAGE );
    /**
    * @brief set power on status.
    * @param[in] state :  the status of power on.
    * @param[in] mcuAcc : the mcuAcc infomation.
    * @param[in] mcuOn : the mcuOn infomation .
    * @param[in] g9x : the g9x infomation.
    * @param[in] g9xError : the g9xError infomation.
    * @param[in] ...
    * @return void
    */
    void setPowerOn(int state, const QString& mcuAcc= UNKNOWN_MESSAGE,  const QString& mcuOn= UNKNOWN_MESSAGE, const QString& g9x = UNKNOWN_MESSAGE,  const QString& g9xError = UNKNOWN_MESSAGE, const QString & ec20 = UNKNOWN_MESSAGE,  const QString & ec20Error = UNKNOWN_MESSAGE, const QString & mcu = UNKNOWN_MESSAGE, const QString & mcuError = UNKNOWN_MESSAGE);
    /**
    * @brief set standby status.
    * @param[in] state :  the status of standby test.
    * @return void
    */
    void setStandbyTestState(int state);
    /**
    * @brief set acc awaken test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setAccAwakenTestState(int state, const QString& mcuAcc= UNKNOWN_MESSAGE,  const QString& mcuOn= UNKNOWN_MESSAGE, const QString& g9x = UNKNOWN_MESSAGE,  const QString& g9xError = UNKNOWN_MESSAGE, const QString & ec20 = UNKNOWN_MESSAGE,  const QString & ec20Error = UNKNOWN_MESSAGE, const QString & mcu = UNKNOWN_MESSAGE, const QString & mcuError = UNKNOWN_MESSAGE);

    /**
    * @brief Set short message awaken test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setMsgAwakenTestState(int state, const QString& mcuAcc= UNKNOWN_MESSAGE,  const QString& mcuOn= UNKNOWN_MESSAGE, const QString& g9x = UNKNOWN_MESSAGE,  const QString& g9xError = UNKNOWN_MESSAGE, const QString & ec20 = UNKNOWN_MESSAGE,  const QString & ec20Error = UNKNOWN_MESSAGE, const QString & mcu = UNKNOWN_MESSAGE, const QString & mcuError = UNKNOWN_MESSAGE);
    /**
    * @brief Set 4G and G9X connect test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setConnect4GG9XTestState(int state, const QString& eth= UNKNOWN_MESSAGE, const QString& uart= UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);
    /**
    * @brief Set USB network test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setUsbNetWorkTestState(int state, const QString& error = UNKNOWN_MESSAGE);
    /**
    * @brief Set WIFI connect test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setWifiTestState(int state);
    /**
    * @brief Set backup battery test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setBackupBatteryTestState(int state);
    /**
    * @brief Set SD card test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setSdCardTestState(int state, const QString& error = UNKNOWN_MESSAGE);
    /**
    * @brief Set HSM encryption test status.
    * @param[in] state :  the status of  test result.
    * @param[in] state :  the chipId of  test result.
    * @param[in] error :  the error info of  test result.
    * @return void
    */
    void setHsmEncryptionTestState(int state, const QString& chipId = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);


    /**
    * @brief Set HSM chip id test status.
    * @param[in] state :  the status of  test result.
    * @param[in] state :  the chipId of  test result.
    * @param[in] error :  the error info of  test result.
    * @return void
    */
    void setHsmChipIdTestState(int state, const QString& chipId = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);
    /**
    * @brief Set watch dog test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setWatchDogTestState(int state, const QString& g9xError = UNKNOWN_MESSAGE, const QString & ec20Error = UNKNOWN_MESSAGE, const QString & mcuError = UNKNOWN_MESSAGE);

    /**
    * @brief Set watch dog test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setWatchDogTestStateEx(int state);
    /**
    * @brief Set Hardware version setting test status.
    * @param[in] state :  the status of  test result.
    * @param[in] hw : the hardware version.
    * @return void
    */
    void setHwSettingTestState(int state, const QString& hw = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE );
    /**
    * @brief Set device ID setting test status.
    * @param[in] state :  the status of  test result.
    * @param[in] deviceId : the device ID.
    * @return void
    */
    void setDeviceIdSettingTestState(int state, const QString& deviceId = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set export report test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setExportState(bool state);
    /**
    * @brief Set can test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setCanTestState(int state, const QString& can1 = UNKNOWN_MESSAGE, const QString& can2 = UNKNOWN_MESSAGE, const QString& can3 = UNKNOWN_MESSAGE, const QString& can4 = UNKNOWN_MESSAGE, const QString& can5 = UNKNOWN_MESSAGE, const QString& can6 = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set T1 test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setT1TestState(int state, const QString& t11 = UNKNOWN_MESSAGE, const QString& t12 = UNKNOWN_MESSAGE, const QString& t13 = UNKNOWN_MESSAGE, const QString& t14 = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set dial test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setDialTestState(int state, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set search satellite test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setSearchSatelliteTestState(int state, const QString& starNum = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);
    /**
    * @brief Set high level test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setHighLevelState(int state, const QString& gpio1 = UNKNOWN_MESSAGE, const QString& gpio2 = UNKNOWN_MESSAGE, const QString& gpio3 = UNKNOWN_MESSAGE, const QString& gpio4 = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set low level test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setLowLevelState(int state, const QString& gpio1 = UNKNOWN_MESSAGE, const QString& gpio2 = UNKNOWN_MESSAGE, const QString& gpio3 = UNKNOWN_MESSAGE, const QString& gpio4 = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set adc test status.
    * @param[in] state :  the status of  test result.
    * @param[in] voltage : voltage unit is mv.
    * @return void
    */
    void setAdcTestState(int state, const QString& voltage = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);
    /**
    * @brief Set antenna test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setAntennaConnectState(int state, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set antenna test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setAntennaOpenState(int state, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set antenna test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setAntennaShortState(int state, const QString& error = UNKNOWN_MESSAGE);
    /**
    * @brief Set LIN test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setLinState(int state, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set battery charge test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void setBatteryChargeTestState(int state, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set battery charge test status.
    * @param[in] state :  the status of  test result.
    * @param[in] error :  the error message of  test result.
    * @return void
    */
    void setIoTestState(int state, const QString& error = UNKNOWN_MESSAGE);
    /**
    * @brief Set single test status.
    * @param[in] enable :  the enable of  single test.
    * @return void
    */
    void setSingleTest(bool enable);
    /**
    * @brief Set auto test status.
    * @param[in] state :  the state of  single test.
    * @param[in] error : the error infomation.
    * @return void
    */
    void setAutoTestState(int state, const QString& error = UNKNOWN_MESSAGE);
public:
    explicit AppController(QObject *parent = nullptr);
    ~AppController();
public:

    /**
    * @brief get message from queue.
    * @return false: failed; true : success
    */
    QSharedPointer<Message> getMessage();

    /**
    * @brief Use the threadpool to process message.
    * @param[in] msgProcessor the message process object
    * @return void
    */
    void starProcess(MessageProcessor* msgProcessor);

    /**
    * @brief check whether threadpool has idle thread.
    * @return true:exist false:do not exist
    */
    bool checkThreadPoolIdle();
public:

    /**
    * @brief Get the log model pointer
    * @return model pointer
    */
    QAbstractListModel* logModel() const;

    /**
    * @brief append log message to UI.
    * @param[in] logLevel the log level
    * @param[in] log the message
    * @param[in] bShowOnUI to show the log on UI
    * @return void
    */
    Q_INVOKABLE void appLog(const QString& logMessage, LogColor logLevel = COLOR_INFO, bool bShowOnUI = true);
public:
    /**
    * @brief export the excel file.
    * @return true: success / false : failed
    */
    bool exportExcel();
    /**
    * @brief export the log file.
    * @return true: success / false : failed
    */
    bool exportLog();
public slots:
    ///@brief handle network.
    void handleConnected(int state, const QString& deviceID, const QString & sw, const QString & hw);
    void handleFixtureConnected(int state);
    void handleDisConnected();
    void handleReadyRead();
    void handleReadyReadFixture();
    void handleError(QAbstractSocket::SocketError error);
    void handleSocketTimeOut();
    void handleConnectTimeOut();
    void handleSerialScannerTimeOut();
    void handleMessage(int result, QString msg);
    void handleHandshakeWithTestDevice();
    void hanldeHeartBeatWithTestDevice();
    void handleHandshakeWithFixtureDevice();
    void hanldeHeartBeatWithFixtureDevice();
    /**
    * @brief Handle with special test task .
    * @return true : continue false: end
    */
    bool handleSpecialTest();

    /**
    * @brief Handle with Power on logic.
    * @param[in] state the response test state
    * @param[in] g9x :  the status of  g9x result.
    * @param[in] g9xError :  the error message of  g9x result.
    * @param[in] ec20 :  the status of  ec20 result.
    * @param[in] ec20Error :  the error message of  ec20 result.
    * @param[in] mcu :  the status of  mcu result.
    * @param[in] mcuError :  the error message of  mcu result.
    * @return void
    */
    void handlePowerOn(int state, const QString& mcuAcc= UNKNOWN_MESSAGE,  const QString& mcuOn= UNKNOWN_MESSAGE, const QString& g9x = UNKNOWN_MESSAGE, const QString & ec20 = UNKNOWN_MESSAGE, const QString & mcu = UNKNOWN_MESSAGE,  const QString& g9xError = UNKNOWN_MESSAGE,  const QString & ec20Error = UNKNOWN_MESSAGE, const QString & mcuError = UNKNOWN_MESSAGE);

    /**
    * @brief Set the heart beat counter value --
    * @return void
    */
    void handleHeartBeatCounter();

    /**
    * @brief Set the heart beat counter value --
    * @return void
    */
    void handleFixtureHeartBeatCounter();
    /**
    * @brief Set ACC/ING awaken test status.
    * @param[in] state :  the status of  test result.
    * @param[in] g9x :  the status of  g9x result.
    * @param[in] g9xError :  the error message of  g9x result.
    * @param[in] ec20 :  the status of  ec20 result.
    * @param[in] ec20Error :  the error message of  ec20 result.
    * @param[in] mcu :  the status of  mcu result.
    * @param[in] mcuError :  the error message of  mcu result.
    * @return void
    */
    void handleAccAwaken(int state, const QString& mcuAcc= UNKNOWN_MESSAGE,  const QString& mcuOn= UNKNOWN_MESSAGE, const QString& g9x = UNKNOWN_MESSAGE, const QString & ec20 = UNKNOWN_MESSAGE, const QString & mcu = UNKNOWN_MESSAGE,  const QString& g9xError = UNKNOWN_MESSAGE,  const QString & ec20Error = UNKNOWN_MESSAGE, const QString & mcuError = UNKNOWN_MESSAGE);

    /**
    * @brief Set short message awaken test status.
    * @param[in] state :  the status of  test result.
    * @param[in] g9x :  the status of  g9x result.
    * @param[in] g9xError :  the error message of  g9x result.
    * @param[in] ec20 :  the status of  ec20 result.
    * @param[in] ec20Error :  the error message of  ec20 result.
    * @param[in] mcu :  the status of  mcu result.
    * @param[in] mcuError :  the error message of  mcu result.
    * @return void
    */
    void handleMsgAwaken(int state, const QString& mcuAcc= UNKNOWN_MESSAGE,  const QString& mcuOn= UNKNOWN_MESSAGE, const QString& g9x = UNKNOWN_MESSAGE, const QString & ec20 = UNKNOWN_MESSAGE, const QString & mcu = UNKNOWN_MESSAGE,  const QString& g9xError = UNKNOWN_MESSAGE,  const QString & ec20Error = UNKNOWN_MESSAGE, const QString & mcuError = UNKNOWN_MESSAGE);

    /**
    * @brief Set 4G and G9x connection test status.
    * @param[in] state :  the status of  test result.
    * @param[in] eth :  the status of  'eth_comm' result.
    * @param[in] uart :  the status of  'uart_comm' result.
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handle4GG9XConnect(int state, const QString& eth, const QString& uart, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set USB network connection test status.
    * @param[in] state :  the status of  test result.
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handleUsbNetwork(int state, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set WiFi test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void handleWifiConnect(int state);

    /**
    * @brief Set Backup Battery test status.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void handleBackupBattery(int state);
    /**
    * @brief Set Backup Battery test status with fixture.
    * @param[in] state :  the status of  test result.
    * @return void
    */
    void handleBackupBatteryFixture(int state, const QString& cmdResult, const QString& mpuError = UNKNOWN_MESSAGE, const QString& mcuError = UNKNOWN_MESSAGE);

    /**
    * @brief Set SD Card test status.
    * @param[in] state :  the status of  test result.
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handleSDCard(int state, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Handle hsm encyption test result.
    * @param[in] state :  the status of  test result.
    * @param[in] chipId :  the chipId of  test result.
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handleHsmEncryption(int state, const QString& chipId = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Handle hsm chip test result.
    * @param[in] state :  the status of  test result.
    * @param[in] chipId :  the chipId of  test result.
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handleHsmChipId(int state, const QString& chipId = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);
    /**
    * @brief Set watch dog test status.
    * @param[in] state :  the status of  test result.
    * @param[in] g9xError :  the status of  error message result.
    * @param[in] ec20Error :  the status of  error message result.
    * @param[in] mcuError :  the status of  error message result.
    * @return void
    */
    void handleWatchDog(int state, const QString& g9xError = UNKNOWN_MESSAGE, const QString & ec20Error = UNKNOWN_MESSAGE, const QString & mcuError = UNKNOWN_MESSAGE);

    /**
    * @brief Set Hardware version setting test status.
    * @param[in] state :  the status of  test result.
    * @param[in] hw :  the hardware number.
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handleHwSetting(int state, const QString& hw = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set Device ID setting test status.
    * @param[in] state :  the status of  test result.
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handleDeviceIdSetting(int state, const QString& deviceId = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Handle the export excel besiness.
    * @param[in] state :  the status of  test result.true:success/false:failed
    * @return void
    */
    void handleExportExcel(bool state);

    /**
    * @brief Handle the export log besiness.
    * @param[in] state :  the status of  test result.true:success/false:failed
    * @return void
    */
    void handleExportLog(bool state);
    /**
    * @brief Handle dialup besiness.
    * @param[in] state :  the status of  test result.true:success/false:failed
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handleDialUp(int state, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Handle dialup besiness.
    * @param[in] state :  the status of  test result.true:success/false:failed
    * @param[in] t11 :  the status of  t11  result.
    * @param[in] t12 :  the status of  t12  result.
    * @param[in] t13 :  the status of  t13  result.
    * @param[in] t14 :  the status of  t14  result.
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handleT1(int state, const QString& t11 = UNKNOWN_MESSAGE, const QString& t12 = UNKNOWN_MESSAGE, const QString& t13 = UNKNOWN_MESSAGE, const QString& t14 = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);
    /**
    * @brief Handle dialup besiness.
    * @param[in] state :  the status of  test result.true:success/false:failed
    * @param[in] can1 :  the status of  can1  result.
    * @param[in] can2 :  the status of  can2  result.
    * @param[in] can3 :  the status of  can3  result.
    * @param[in] can4 :  the status of  can4  result.
    * @param[in] can5 :  the status of  can5  result.
    * @param[in] can6 :  the status of  can6  result.
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handleCan(int state, const QString& can1 = UNKNOWN_MESSAGE, const QString& can2 = UNKNOWN_MESSAGE, const QString& can3 = UNKNOWN_MESSAGE, const QString& can4 = UNKNOWN_MESSAGE, const QString& can5 = UNKNOWN_MESSAGE, const QString& can6 = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);
    /**
    * @brief Handle can with fixture besiness.
    * @param[in] state :  the status of  test result.true:success/false:failed
    * @param[in] activeResult :  the status of  ctrl_cmd_return  result.
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handleCanFixture(int state, const QString& activeResult = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);
    /**
    * @brief Handle dialup besiness.
    * @param[in] state :  the status of  test result.true:success/false:failed
    * @param[in] starNum :  the number of  star  result.
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handleSearchSatellite(int state, const QString& starNum = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set Lin  test status.
    * @param[in] state :  the status of  test result.
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handleLin(int state, const QString& error = UNKNOWN_MESSAGE);
    /**
    * @brief Handle lin with fixture besiness.
    * @param[in] state :  the status of  test result.true:success/false:failed
    * @param[in] activeResult :  the status of  ctrl_cmd_return  result.
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handleLinFixture(int state, const QString& activeResult = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set Lin  test status.
    * @param[in] state :  the status of  test result.
    * @param[in] levelType :  the type of  level test: 0:high level / 1:low level.
    * @param[in] gpio1 :  the status of  gpio1 test result.
    * @param[in] gpio2 :  the status of  gpio2 test result.
    * @param[in] gpio3 :  the status of  gpio3 test result.
    * @param[in] gpio4 :  the status of  gpio4 test result.
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handleLevel(int state, int levelType, const QString& gpio1 = UNKNOWN_MESSAGE, const QString& gpio2 = UNKNOWN_MESSAGE, const QString& gpio3 = UNKNOWN_MESSAGE, const QString& gpio4 = UNKNOWN_MESSAGE, const QString& accIo = UNKNOWN_MESSAGE, const QString& doipIo = UNKNOWN_MESSAGE, const QString& onIo = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set adc  test status.
    * @param[in] state :  the status of  test result.
    * @param[in] voltage :  the voltage of  adc test.
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handleAdc(int state, const QString& voltage = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set Lin  test status.
    * @param[in] state :  the status of  test result.
    * @param[in] antennaType :  the type of  level test: 0:connect/ 1:open/ 2:short.
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handleAntenna(int state, int antennaType, const QString& error = UNKNOWN_MESSAGE);
    /**
    * @brief Set Antenna short test status.
    * @param[in] state :  the status of  test result.
    * @param[in] cmdResult :  the type of  level test::short true/false.
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handleAntenaFixture(int state, const QString& cmdResult, const QString& mpuError = UNKNOWN_MESSAGE, const QString& mcuError = UNKNOWN_MESSAGE);

    /**
    * @brief Set backup battery charge  test status.
    * @param[in] state :  the status of  test result.
    * @param[in] error :  the status of  error message result.
    * @return void
    */
    void handleBatteryCharge(int state, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set fixture power controller.
    * @param[in] state :  the status of  test result.
    * @param[in] mpuError :  the status of mpu error message result.
    * @param[in] mcuError :  the status of mcu error message result.
    * @return void
    */
    void handleFixturePowerControl(int state, const QString& retAcc = UNKNOWN_MESSAGE, const QString& retOn = UNKNOWN_MESSAGE, const QString& retKl30 = UNKNOWN_MESSAGE, const QString& mpuError = UNKNOWN_MESSAGE, const QString& mcuError = UNKNOWN_MESSAGE);

    /**
    * @brief Set fixture standby electronic controller.
    * @param[in] state :  the status of  test result.
    * @param[in] mpuError :  the status of mpu error message result.
    * @param[in] mcuError :  the status of mcu error message result.
    * @return void
    */
    void handleFixtureStandByElecControl(int state, const QString& mpuError = UNKNOWN_MESSAGE, const QString& mcuError = UNKNOWN_MESSAGE);

    /**
    * @brief Set fixture standby electronic controller.
    * @param[in] state :  the status of  test result.
    * @param[in] ec20High :  the status of ec20 hight message result.
    * @param[in] ec20Low :  the status of ec20 low message result.
    * @param[in] g9xHigh :  the status of g9x high message result.
    * @param[in] g9xLow :  the status of g9x low message result.
    * @return void
    */
    void handleIoTestDeviceResult(int state, const QString& ec20High = UNKNOWN_MESSAGE,  const QString& ec20Low = UNKNOWN_MESSAGE,  const QString& g9xHigh = UNKNOWN_MESSAGE, const QString& g9xLow = UNKNOWN_MESSAGE, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set fixture standby electronic controller.
    * @param[in] state :  the status of  test result.
    * @param[in] mpuError :  the status of mpuError  message result.
    * @param[in] mcuError :  the status of mcuError  message result.
    * @return void
    **/
    void handleHighLevelFixtureResult(int state, const QString& mpuError = UNKNOWN_MESSAGE, const QString& mcuError = UNKNOWN_MESSAGE);

    /**
    * @brief Set fixture standby electronic controller.
    * @param[in] state :  the status of  test result.
    * @param[in] mpuError :  the status of mpuError  message result.
    * @param[in] mcuError :  the status of mcuError  message result.
    * @return void
    **/
    void handleLowLevelFixtureResult(int state, const QString& mpuError = UNKNOWN_MESSAGE, const QString& mcuError = UNKNOWN_MESSAGE);

    /**
    * @brief Set fixture ec20 gpio3 controller.
    * @param[in] state :  the status of  test result.
    * @param[in] error :  the status of Error  message result.
    * @return void
    **/
    void handleEc20GPIO3DeviceResult(int state, const QString& error = UNKNOWN_MESSAGE);

    /**
    * @brief Set fixture G9_sys_wake1 controller.
    * @param[in] state :  the status of  test result.
    * @param[in] error :  the status of Error  message result.
    * @return void
    **/
    void handleG9SysWake1FixtureResult(int state, const QString& g9SysWake1 = UNKNOWN_MESSAGE, const QString& mpuError = UNKNOWN_MESSAGE, const QString& mcuError = UNKNOWN_MESSAGE);

    /**
    * @brief Set fixture G9_sys_wake10 controller.
    * @param[in] state :  the status of  test result.
    * @param[in] g9SysWake0State :  the status of g9SysWake0State  message result. acc/on/doip/can1/can2/can3/can4/can5/can6
    * @param[in] mpuError :  the status of mpuError  message result.
    * @param[in] mcuError :  the status of mcuError  message result.
    * @return void
    **/
    void handleG9SysWake0FixtureResult(int state, const QString& g9SysWake0State = UNKNOWN_MESSAGE, const QString& mpuError = UNKNOWN_MESSAGE, const QString& mcuError = UNKNOWN_MESSAGE);

    /**
    * @brief Set fixture G9_sys_wake10 controller.
    * @param[in] state :  the status of  test result.
    * @param[in] mpuError :  the status of mpuError  message result.
    * @param[in] mcuError :  the status of mcuError  message result.
    * @return void
    **/
    void handleG9SysWake0CtlFixtureResult(int state, const QString& mpuError = UNKNOWN_MESSAGE, const QString& mcuError = UNKNOWN_MESSAGE);

    /**
    * @brief Set fixture G9_sys_wake10 controller.
    * @param[in] state :  the status of  test result.
    * @param[in] error :  the status of error  message result.
    * @return void
    **/
    void handleAutoTest(int state, const QString& error = UNKNOWN_MESSAGE);
private:
    /**
    * @brief Reset all the test state.
    * @return void .
    */
    void resetAllTestState();
    /**
    * @brief Check Single test switch is opened.
    * @return true: open false: unopen.
    */
    bool checkEnableSingleTest();
    /**
    * @brief Initilise the export work.
    * @return true : success false: failed.
    */
    bool initExportWork();
    /**
    * @brief Initilise the socket time which can monitor handshake heartbeat and so on.
    * @return true : success false: failed.
    */
    bool initSocketTimer();
    /**
    * @brief Initilise the serial time which can monitor handshake heartbeat and so on.
    * @return true : success false: failed.
    */
    bool initSeriallScannerTimer();
    /**
    * @brief Initilise the test device server.
    * @return true : success false: failed.
    */
    bool initTestDeviceServer();

    /**
    * @brief Initilise the fixture device server.
    * @return true : success false: failed.
    */
    bool initFixtureDeviceServer();

    /**
    * @brief Initilise the scanner serial port device.
    * @return true : success false: failed.
    */
    bool initScannerSerialPort();
    /**
    * @brief Send data to server.
    * @param[in] msg the message that will be send.
    * @param[in] serverType: ref<ServerType>.
    * @return void
    */
    void sendData(Message& msg, uint8_t serverType = ServerType::SERVER_TEST_DEVICE);
    /**
    * @brief check the network.
    * @return void
    */
    bool checkConnect();
    /**
    * @brief check the network.
    * @param[in] enableSingleTest : true is enable false: do not.
    * @return void
    */
    bool checkSingleTest(bool enableSingleTest = false);
    /**
    * @brief A common API to send request message without payload.
    * @param[in] serviceId the message that will be send.
    * @param[in] cmdId: the message idthat will be send.
    * @param[in] serverType: ref<ServerType>.
    * @param[in] msgType: the message type that will be send.
    * @param[in] head : the message head that will be send.
    * @return void
    */
    bool commomRequestWithoutPayload(uint16_t serviceId, uint16_t cmdId, uint8_t serverType = ServerType::SERVER_TEST_DEVICE,  uint8_t msgType = MessageType::REQUEST_TYPE, uint32_t head = MESSAHE_HEAD);

    /**
    * @brief A common API to send request message with payload.
    * @param[in] jsPayload : the message payload that will be send.
    * @param[in] serviceId the message that will be send.
    * @param[in] cmdId: the message idthat will be send.
    * @param[in] serverType: ref<ServerType>.
    * @param[in] msgType: the message type that will be send.
    * @param[in] head : the message head that will be send.
    * @return void
    */
    bool commomRequestWithPayload(QJsonObject jsPayload, uint16_t serviceId, uint16_t cmdId, uint8_t serverType = ServerType::SERVER_TEST_DEVICE, uint8_t msgType = MessageType::REQUEST_TYPE, uint32_t head = MESSAHE_HEAD);
    /**
    * @brief request connect to server,and send data to server.
    * @return void
    */
    void requestFixtureConnect();
    void requestConnect();
    void requestHeartBeatTestDevice();
    void requestHeartBeatFixture();
    void requestPowerOn();
    void requestCheckElecControl();
    void requestStandbyControl(bool onSwitch = true);
    void requestStandby();
    void requestAccAwaken(const QString& step);
    void requestMsgAwaken(const QString& step);
    void request4gg9xConnect();
    void requestUsbNetwork();
    void requestWifiConnect();
    void requestBackupBattery();
    void requestBackupBatteryFixture(const QString& active);
    void requestSdCard();
    void requestHsmEncryption();
    void requestHsmChipId();
    void requestWatchDog(const QString& step);
    void requestSetHw(const QString& hw);
    void requestSetDeviceId(const QString& deviceId);
    void requestCan();
    void requestCanFixture(const QString& active);
    void requestT1();
    void requestDial();
    void requestSearchSatellite();
    void requestHighLevel();
    void requestLowLevel();
    void requestAdc();
    void requestAntennaConnect();
    void requestAntennaOpen();
    void requestAntennaShort();
    void requestAntennaShortFixture(const QString& shortCmd);
    void requestLin();
    void requestLinFixture(const QString& active);
    void requestBatteryCharge();
    void requestIoTestFromTestDevice();
    void requestHighLevelFromFixture();
    void requestLowLevelFromFixture();
    void requestEc20GPIO3FromDevice();
    void requestG9SysWake1FromFixture();
    void requestG9SysWake0FromFixture();
private:
    /**
    * @brief Handle the export test result.
    * @param[in] xlsx : the xlsx file you need to write.
    * @param[in] colunm : the colum you need to write.
    * @param[in] state :  the status of  test result.true:success/false:failed
    * @param[out] successCounter : the counter of success.
    * @param[out] failedCounter : the counter of failed.
    * @param[out] unTestCounter : the counter of untest.
    * @return void
    */
    void exportTestResult( QXlsx::Document& xlsx, const QString& colunm, int state, int& successCounter, int& failedCounter, int& untestCounter);
    /**
    * @brief Check whether have a test task is running.
    * @return true: exist / false : none
    */
    bool checkExistTaskRunning();
    /**
    * @brief Set running task failed.
    */
    void setTaskFailed();

    /**
    * @brief Initilize the auto test enviromment.
    * @return true: success / false : failed
    */
    bool initAutoTest();
    /**
    * @brief Append the tasks.
    * @param[in] serviceId :  the service id
    * @param[in] cmdId :  the cmd id
    * @param[in] &func :  the test function
    * @return false: failed; true : success
    */
    void AppendTask(uint8_t serviceId, uint8_t cmdId, std::function<bool(void)> func);

    /**
    * @brief Run auto test.
    * @return void
    */
    void runAutoTest();

    /**
    * @brief The backup battery charge test.
    * @return false: failed; true : success
    */
    bool exeOneTask();
private:
    /// Be related to udp/ip socket
    QHostAddress m_serverAddr;
    QString m_serverIP; /// server's ip address.
    quint16 m_serverPort; /// server's ip port.
    QSharedPointer<QUdpSocket> m_clientSocket; /// socket as client.
    QHostAddress m_fixtureServerAddr;
    QString m_fixtureServerIP; /// server's ip address.
    quint16 m_fixtureServerPort; /// server's ip PORT.
    QSharedPointer<QUdpSocket> m_fixtureClientSocket; /// socket as client.
    QString m_deviceId = QString("未知");
    QString m_sw = QString("未知");
    QString m_hw = QString("未知");
    int m_fixtureConnectState;
    int m_connectState; /// socket connect state. ref<ConnectStatus>
    int m_powerOnState; /// the state of power on.
    int m_standbyState; /// the state of standby test.
    int m_accAwakenState; /// the state of acc awaken test.
    int m_msgAwakenState; /// the state of msg awaken test.
    int m_connect4GG9xState; /// the state of 4g and g9x connection test.
    int m_usbNetWorkState; /// the state of usb network test.
    int m_wifiState; /// the state of wifi connect test.
    int m_dialNetworkState; /// dial to connect to network;
    int m_t1NetworkState; /// T1 network test
    int m_canNetworkState; /// can test.
    int m_linTestState; /// lin test.
    int m_lowTestState; /// LOW test.
    int m_adcTestState; /// adc io test.
    int m_highTestState; /// Hight test.
    int m_antennaConnectTestState; /// antenna connect test.
    int m_antennaOpenTestState; /// antenna  open test.
    int m_antennaShortTestState; /// antenna short test.
    int m_bakupBatteryState; /// the state of bakup battery test.
    int m_sdCardState; /// the state of SD card test.
    int m_hsmEncryptionState; /// the state of HSM encryption test.
    int m_hsmChipState; /// the state of HSM chip test.
    int m_watchDogState; /// the state of watch dog test.
    int m_hwSettingState; /// the state of hardware setting test.
    int m_deviceIdSettingState; /// the state of device id setting test.
    int m_searchSatelliteTestState; /// search satellite test.
    int m_batteryChargeTestState; /// the backup battery charge test.
    int m_ioTestState; /// the state of io test.
    int m_autoTestState; /// the state of auto test.
    QString m_scannerDeviceId; /// canner text
    QString m_scannerHw; ///canner text

    QSharedPointer<QTimer> m_socketTimer; /// the timer for heart beat.
    QSharedPointer<QTimer> m_connectTimeOutCheck; /// the timer for connection timeout check.
    QSharedPointer<QTimer> m_serialScannerTimer;
    ///@brief handle received heart beat..
    void handleHeartBeat();
    QAtomicInt m_heartBeatCounter;
    QAtomicInt m_heartBeatCounterFixture;
    QAtomicInt m_rebootCounter;
    QAtomicInt m_taskTimeoutCounter;
    QAtomicInt m_handshakeWithTestDeviceCounter = 0;
    QAtomicInt m_handshakeWithFixtureDeviceCounter = 0;
    bool m_handShakeOkTestDevice = false;
    bool m_heartBeatOkTestDevice = false;
    bool m_handShakeOKFixture = false;
    bool m_heartBeatOkFixture = false;
    bool m_serialScannerConnect = false;
private:
    /// Be related to Message.
    QQueue<QSharedPointer<Message>> m_msgQueue; /// message queue.
    QMutex m_msgQueueMutex; /// message mutex.
    QSharedPointer<MessageWorker> m_msgWorker;
    QSharedPointer<QThreadPool> m_threadPool;
    QSharedPointer<AutoTestService> m_autoTestService;
private:
    /// Be related to log
    QSharedPointer<LogModel> m_logModel;
    QMutex m_logMutex; /// log mutex.
private:
    /// To handle watch dog specially.
    bool m_bWatchDogTesting;
    bool m_bAccAwakenTesting;
    bool m_bMsgAwakenTesting;
private:
    /// To handle export
    QString m_reportPath;
    QString m_logPath;
    QDir m_reportDir;
    QSharedPointer<ExportWorker> m_exportWorker;
    bool m_exportState;
    QXlsx::Format m_formatResultSuccess;
    QXlsx::Format m_formatResultFailed;
    QXlsx::Format m_formatUnTest;
    QXlsx::Format m_formatNormal;
private:
    QString m_version;
    std::mutex m_autoTestMutex;
private:
    QSerialPort m_serialPort;
    QSharedPointer<ScannerSerialReader> m_scannerSerialReader;
    /// password
    bool m_bSingleTest = false;
private:
    QSharedPointer<SettingsWrapper> m_appSettings;
//    std::vector<AutoTestTask> m_autoTestList;
//    uint8_t m_currentTaskId = 0;
//    uint8_t m_taskCount = 0;
//    std::condition_variable m_cv;
//    std::mutex m_cvMutex;
//    /// keep test state 0: success, 1: failed, 2: timeout.
//    //uint8_t m_autoTestState = 0;
//    bool m_running = true;
//    AppController* m_appController;
};

#endif // APPCONTROLLER_H

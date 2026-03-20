import QtQuick 6.2
import QtQuick.Layouts

Rectangle {
    color: "#8df9fbfb"
    border.width: 2
    width: 800
    height:600
    id: root
    property int spaceValue: 20
    property string bkColor: "#2e2f30"
    property string loadingState: "loading"
    property string okState: "ok"
    property string errorState: "error"
    property string blockState: "block"
    property string borderColor: "#666666"
    property int spaceItem: 14
    property int leftMarginValue: 10
    ColumnLayout {
        id: columnLayout
        anchors.fill: parent
        spacing: 0
        Rectangle {
            id: rowLayout7
            Layout.fillHeight: true
            Layout.fillWidth: true
            color: bkColor
            border.color: borderColor
            Row {
                id: row1
                anchors.fill: parent
                Layout.fillHeight: true
                Layout.fillWidth: true
                spacing: 10
                Rectangle {
                    id: editHw
                    width: 140
                    height: 25
                    color: "#2e2f30"
                    border.color: "#656666"
                    border.width: 2
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    anchors.leftMargin: spaceItem

                    TextInput {
                        id: textEditHW
                        anchors.fill: parent
                        text: qsTr("输入硬件版本号")
                        anchors.verticalCenter: parent.verticalCenter
                        font.pixelSize: 12
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        maximumLength: 16
                        onFocusChanged: {
                            if( text === qsTr("输入硬件版本号")){
                                text = qsTr("")
                            }
                            else if(text === qsTr(""))
                                text = qsTr("输入硬件版本号")
                            if(!focus) {
                                if(text === qsTr(""))
                                text = qsTr("输入硬件版本号")
                                editHw.border.color = "#656666"
                                color = "white"
                            }else {
                                editHw.border.color =  "#1d545c"
                                color = "red"
                            }
                        }
                        color: "white"
                    }
                }

                ZLButton {
                    id: zLButtonHwSetting
                    text: qsTr("硬件版本号测试")
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: spaceValue
                    anchors.left: editHw.right
                    onClicked: {
                        textEditHW.focus = false
                        onClicked: {
                            if(app.hwSettingTest(textEditHW.text)){
                                zLTestStatusHwSetting.state = loadingState
                            }
                        }
                    }
                }

                ZLTestStatus {
                    id: zLTestStatusHwSetting
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: zLButtonHwSetting.right
                    anchors.leftMargin: spaceValue
                }

                Rectangle {
                    id: editDeviceID
                    width: 140
                    height: 25
                    color: "#2e2f30"
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: zLTestStatusHwSetting.right
                    anchors.leftMargin: spaceItem
                    border.color: "#656666"
                    border.width: 2
                    TextInput {
                        id: textEditDeviceID
                        anchors.fill: parent
                        text: qsTr("输入设备ID号")
                        anchors.verticalCenter: parent.verticalCenter
                        font.pixelSize: 12
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        maximumLength: 16
                        onFocusChanged: {
                            if( text === qsTr("输入设备ID号")){
                                text = qsTr("")
                            }
                            else if(text === qsTr(""))
                                text = qsTr("输入设备ID号")
                            if(!focus) {
                                if(text === qsTr(""))
                                text = qsTr("输入设备ID号")
                                editDeviceID.border.color = "#656666"
                                color = "white"
                            }else {
                                editDeviceID.border.color =  "#1d545c"
                                color = "red"
                            }
                        }
                        color: "white"
                    }
                }

                ZLButton {
                    id: zLButtonDeviceIDSetting
                    text: qsTr("设备ID号测试")
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: spaceValue
                    anchors.left: editDeviceID.right
                    onClicked: {
                        textEditDeviceID.focus = false
                        if(app.deviceIdSettingTest(textEditDeviceID.text)){
                            zLTestStatusDeviceIDSetting.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: zLTestStatusDeviceIDSetting
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: zLButtonDeviceIDSetting.right
                    anchors.leftMargin: spaceValue
                }
            }
        }
        Rectangle{
            id: rowLayout
            Layout.fillWidth:true
            Layout.fillHeight: true
            color: bkColor
            border.color: borderColor//21e1c0
            border.width: 1


            Row {
                id: row
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.leftMargin: leftMarginValue

                Layout.fillHeight: true
                Layout.fillWidth: true
                spacing: spaceItem
                ZLButton {
                    id: zLButton
                    text: qsTr("开机测试")
                    anchors.verticalCenter: parent.verticalCenter
                    //anchors.left: parent.left
                    //anchors.leftMargin: spaceValue
                    onClicked: {
                        if(app.powerOnTest()) {
                            testStatus.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: testStatus
                    anchors.verticalCenter: parent.verticalCenter
                    //anchors.left: zLButton.right
                    //anchors.leftMargin: spaceValue
                }


                ZLButton {
                    id: zLButton4_CAN
                    text: qsTr("CAN测试")
                    anchors.verticalCenter: parent.verticalCenter
                    onClicked: {
                        if(app.canNetworkTest()){
                            zLTestStatus4_can.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: zLTestStatus4_can
                    anchors.verticalCenter: parent.verticalCenter
                }

                ZLButton {
                    id: zLButton_search
                    text: qsTr("搜星定位测试")
                    anchors.verticalCenter: parent.verticalCenter
                    onClicked: {
                        if(app.searchSatelliteTest()){
                            zLTestStatus_search.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: zLTestStatus_search
                    anchors.verticalCenter: parent.verticalCenter
                }




                ZLButton {
                    id: zLButton2
                    text: qsTr("IO测试")
                    anchors.verticalCenter: parent.verticalCenter
                   // anchors.left: zLTestStatus.right
                   // anchors.leftMargin: spaceValue
                    onClicked: {
                        if(app.ioTest()){
                            zLTestStatus1.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: zLTestStatus1
                    anchors.verticalCenter: parent.verticalCenter
                    //anchors.left: zLButton2.right
                    //anchors.leftMargin: spaceValue
                }

//                ZLButton {
//                    id: zLButtonMsg
//                    text: qsTr("短信唤醒测试")
//                    anchors.verticalCenter: parent.verticalCenter
//                    //anchors.left: zLTestStatus1.right
//                    //anchors.leftMargin: spaceValue
//                    onClicked: {
//                        if(app.msgAwakenTest()){
//                            zLTestStatusMsg.state = loadingState
//                        }
//                    }
//                }

//                ZLTestStatus {
//                    id: zLTestStatusMsg
//                    anchors.verticalCenter: parent.verticalCenter
//                    //anchors.left: zLButtonMsg.right
//                    //anchors.leftMargin: spaceValue
//                }

                ZLButton {
                    id: zLButton3
                    text: qsTr("备用电池测试")
                    anchors.verticalCenter: parent.verticalCenter
                    //anchors.left: zLTestStatusMsg.right
                    //anchors.leftMargin: spaceValue
                    onClicked: {
                        if(app.backupBatteryTest()){
                            zLTestStatusBackupBattery.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: zLTestStatusBackupBattery
                    anchors.verticalCenter: parent.verticalCenter
                    //anchors.left: zLButton3.right
                    //anchors.leftMargin: spaceValue
                }

                ZLButton {
                    id: zLButton5
                    text: qsTr("备电充电测试")
                    anchors.verticalCenter: parent.verticalCenter
                    //anchors.left: zLTestStatusWatchDog.right
                    //anchors.leftMargin: spaceValue
                    onClicked: {
                        if(app.batteryChargeTest()){
                            zLTestStatusBatteryCharge.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: zLTestStatusBatteryCharge
                    anchors.verticalCenter: parent.verticalCenter
                    //anchors.left: zLButton5.right
                    anchors.leftMargin: spaceValue
                }

            }

        }

        Rectangle {
            id: rowLayout1
            Layout.fillHeight: true
            Layout.fillWidth: true
            color: bkColor
            border.color: borderColor
            Row {
                anchors.fill: parent
                Layout.fillHeight: true
                Layout.fillWidth: true
                spacing: spaceItem
                anchors.leftMargin: leftMarginValue

                ZLButton {
                    id: zLButton_4g
                    text: qsTr("4G/G9X测试")
                    anchors.verticalCenter: parent.verticalCenter

                    onClicked: {
                        if(app.connect4GG9XTest()){
                            testStatus_4g.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: testStatus_4g
                    anchors.verticalCenter: parent.verticalCenter

                }

                ZLButton {
                    id: zLButton1_wifi
                    text: qsTr("WIFI测试")
                    anchors.verticalCenter: parent.verticalCenter

                    onClicked: {
                        if(app.wifiConnectTest()){
                            zLTestStatus_wifi.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: zLTestStatus_wifi
                    anchors.verticalCenter: parent.verticalCenter

                }

                ZLButton {
                    id: zLButton2_dail
                    text: qsTr("拨号测试")
                    anchors.verticalCenter: parent.verticalCenter

                    onClicked: {
                        if(app.dialNetworkTest()){
                            zLTestStatus1_dial.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: zLTestStatus1_dial
                    anchors.verticalCenter: parent.verticalCenter

                }

                ZLButton {
                    id: zLButton3_TI
                    text: qsTr("TI网络测试")
                    anchors.verticalCenter: parent.verticalCenter

                    onClicked: {
                        if(app.t1NetworkTest()){
                            console.log("start T1 test ...")
                            zLTestStatus2_TI.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: zLTestStatus2_TI
                    anchors.verticalCenter: parent.verticalCenter

                }

                ZLButton {
                    id: zLButton4_LIN
                    text: qsTr("LIN测试")
                    anchors.verticalCenter: parent.verticalCenter

                    onClicked: {
                        if(app.linTest()){
                            zLTestStatus4_LIN.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: zLTestStatus4_LIN
                    anchors.verticalCenter: parent.verticalCenter

                }

                ZLButton {
                    id: zLButton4_USB
                    text: qsTr("USB网卡测试")
                    anchors.verticalCenter: parent.verticalCenter

                    onClicked: {
                        if(app.usbNetworkTest()){
                            zLTestStatus4_USB.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: zLTestStatus4_USB
                    anchors.verticalCenter: parent.verticalCenter

                }
            }
        }

        Rectangle {
            id: rowLayout5
            Layout.fillHeight: true
            Layout.fillWidth: true
            color: bkColor
            border.color: borderColor
            Row {
                anchors.fill: parent
                Layout.fillHeight: true
                Layout.fillWidth: true
                anchors.leftMargin: leftMarginValue
                spacing: spaceItem
                ZLButton {
                    id: zLButton_sd
                    text: qsTr("SD卡测试")
                    anchors.verticalCenter: parent.verticalCenter
                    onClicked: {
                        if(app.sdCardTest()){
                            zLTestStatus_sd.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: zLTestStatus_sd
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
        }

        Rectangle {
            id: rowLayout6
            Layout.fillHeight: true
            Layout.fillWidth: true
            color: bkColor
            border.color: borderColor
            Row {
                anchors.fill: parent
                Layout.fillHeight: true
                Layout.fillWidth: true
                anchors.leftMargin: leftMarginValue
                spacing: spaceItem
                ZLButton {
                    id: zLButton_hsm
                    text: qsTr("HSM芯片ID测试")
                    anchors.verticalCenter: parent.verticalCenter
                    onClicked: {
                        if(app.hsmChipIdTest()){
                            zLTestStatus_hsm.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: zLTestStatus_hsm
                    anchors.verticalCenter: parent.verticalCenter
                }

//                ZLButton {
//                    id: zLButton_hsmChip
//                    text: qsTr("HSM芯片ID测试")
//                    anchors.verticalCenter: parent.verticalCenter
//                    anchors.left: zLTestStatus_hsm.right
//                    anchors.leftMargin: spaceValue
//                    onClicked: {
//                        app.appLog("功能暂时未开放 ...", 2)
//                    }
//                }

//                ZLTestStatus {
//                    id: zLTestStatus_hsmChip
//                    anchors.verticalCenter: parent.verticalCenter
//                    anchors.left: zLButton_hsmChip.right
//                    anchors.leftMargin: spaceValue
//                }
            }
        }

        Rectangle {
            id: rowLayout2
            Layout.fillHeight: true
            Layout.fillWidth: true
            color: bkColor
            border.color: borderColor
            Row {
                anchors.fill: parent
                Layout.fillHeight: true
                Layout.fillWidth: true
                spacing: spaceItem
                anchors.leftMargin: leftMarginValue
                ZLButton {
                    id: zLButton_high
                    text: qsTr("ADC测试")
                    anchors.verticalCenter: parent.verticalCenter
                    onClicked: {
                        if(app.adcTest()){
                            zLTestStatus_adc.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: zLTestStatus_adc
                    anchors.verticalCenter: parent.verticalCenter
                }

//                ZLButton {
//                    id: zLButton_low
//                    text: qsTr("低电平测试")
//                    anchors.verticalCenter: parent.verticalCenter
//                    anchors.left: zLTestStatus_high.right
//                    anchors.leftMargin: spaceValue
//                    onClicked: {
//                        if(app.lowLevelTest()){
//                            zLTestStatus_low.state = loadingState
//                        }
//                    }
//                }

//                ZLTestStatus {
//                    id: zLTestStatus_low
//                    anchors.verticalCenter: parent.verticalCenter
//                    anchors.left: zLButton_low.right
//                    anchors.leftMargin: spaceValue
//                }
            }
        }

        Rectangle {
            id: rowLayout3
            Layout.fillHeight: true
            Layout.fillWidth: true
            color: bkColor
            border.color: borderColor
            Row {
                anchors.fill: parent
                Layout.fillHeight: true
                Layout.fillWidth: true
                anchors.leftMargin: leftMarginValue
                spacing: spaceItem
                ZLButton {
                    id: zLButton_ant
                    text: qsTr("天线接入测试")
                    anchors.verticalCenter: parent.verticalCenter
                    onClicked: {
                        if(app.antennaConnectTest()){
                            zLTestStatus_ant.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: zLTestStatus_ant
                    anchors.verticalCenter: parent.verticalCenter
                }

//                ZLButton {
//                    id: zLButton_open
//                    text: qsTr("天线开路测试")
//                    anchors.verticalCenter: parent.verticalCenter
//                    anchors.left: zLTestStatus_ant.right
//                    anchors.leftMargin: spaceValue
//                    onClicked: {
//                        if(app.antennaOpenTest()){
//                            zLTestStatus_open.state = loadingState
//                        }
//                    }
//                }

//                ZLTestStatus {
//                    id: zLTestStatus_open
//                    anchors.verticalCenter: parent.verticalCenter
//                    anchors.left: zLButton_open.right
//                    anchors.leftMargin: spaceValue
//                }

                ZLButton {
                    id: zLButton_short
                    text: qsTr("天线短路测试")
                    anchors.verticalCenter: parent.verticalCenter
                    onClicked: {
                        if(app.antennaShortTest()){
                            zLButton_short.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: zLTestStatus_short
                    anchors.verticalCenter: parent.verticalCenter
                }

            }
        }

        Rectangle {
            id: rowLayout4
            Layout.fillHeight: true
            Layout.fillWidth: true
            color: bkColor
            border.color: borderColor
            Row {
                anchors.fill: parent
                Layout.fillHeight: true
                Layout.fillWidth: true
                spacing: spaceItem
                anchors.leftMargin: leftMarginValue
                ZLButton {
                    id: zLButton4
                    text: qsTr("硬件看门狗")
                    anchors.verticalCenter: parent.verticalCenter
                   // anchors.left: zLTestStatusBackupBattery.right
                    //anchors.leftMargin: spaceValue
                    onClicked: {
                        if(app.watchDogTest()){
                            zLTestStatusWatchDog.state = loadingState
                        }
                    }
                }

                ZLTestStatus {
                    id: zLTestStatusWatchDog
                    anchors.verticalCenter: parent.verticalCenter
                    //anchors.left: zLButton4.right
                    //anchors.leftMargin: spaceValue
                }

                ZLButton {
                    id: zLBtnStandBy
                    text: qsTr("待机测试")
                    anchors.verticalCenter: parent.verticalCenter
                    //anchors.left: testStatus.right
                   // anchors.leftMargin: spaceValue
                    onClicked: {
                        if(app.standbyTest()) {
                            zLTestStatus.state = loadingState
                            //subStandbyTest.open()
                            //app.standbyTest();
                        }

                    }
                }

                ZLTestStatus {
                    id: zLTestStatus
                    anchors.verticalCenter: parent.verticalCenter
                    //anchors.left: zLBtnStandBy.right
                    //anchors.leftMargin: spaceValue
                }

            }
        }



    }

    SubStandbyTest {
        id: subStandbyTest
    }
    SubAwakenTest {
        id: subawakenTest
    }

    Connections {
        target: app
        onPowerOnChanged: {
            console.log("onPowerOnChanged " + state)
            stateFunc(testStatus, state)
        }
        onStandbyTestStateChanged: {
            console.log("onStandbyTestStateChanged value " + state)
            stateFunc(zLTestStatus, state)
        }

        onIoTestStateChanged: {
            console.log("onIoAwakenTestStateChanged value " + state)
            stateFunc(zLTestStatus1, state)
        }
        onMsgAwakenTestStateChanged: {
            console.log("onaccAwakenTestStateChanged value " + state)
            stateFunc(zLTestStatusMsg, state)
        }
        onConnect4GG9XTestStateChanged: {
            console.log("onConnect4GG9XTestStateChanged value " + state)
            stateFunc(testStatus_4g, state)
        }
        onUsbNetWorkTestStateChanged: {
            console.log("onUsbNetWorkTestStateChanged value " + state)
            stateFunc(zLTestStatus4_USB, state)
        }
        onWifiTestStateChanged: {
            console.log("onWifiTestStateChanged value " + state)
            stateFunc(zLTestStatus_wifi, state)
        }
        onBackupBatteryTestStateChanged: {
            console.log("onBackupBatteryTestStateChanged value " + state)
            stateFunc(zLTestStatusBackupBattery, state)
        }
        onSdCardTestStateChanged: {
            console.log("onSdCardTestStateChanged value " + state)
            stateFunc(zLTestStatus_sd, state)
        }
        onHsmChipIdTestStateChanged: {
            console.log("onHsmEncryptionTestStateChanged value " + state)
            stateFunc(zLTestStatus_hsm, state)
        }
        onWatchDogTestStateChanged: {
            console.log("onWatchDogTestStateChanged value " + state)
            stateFunc(zLTestStatusWatchDog, state)
        }
        onHwSettingTestStateChanged: {
            console.log("onHwSettingTestStateChanged value " + state + " hw: "+ hw)
            stateFunc(zLTestStatusHwSetting, state)
            if(state === 5 ){
                textEditHW.text = hw
            }
        }
        onScannerHwChanged : {
            textEditHW.text = hw
        }

        onScannerDeviceIdChanged: {
            textEditDeviceID.text = deviceId
        }

        onDeviceIdSettingTestStateChanged: {
            console.log("onDeviceIdSettingTestStateChanged value " + state + "deviceId:" + deviceId)
            stateFunc(zLTestStatusDeviceIDSetting, state)
            if(state === 5) {
                textEditDeviceID.text = deviceId
            }
        }
        onCanTestStateChanged: {
            stateFunc(zLTestStatus4_can, state)
        }
        onT1TestStateChanged: {
            stateFunc(zLTestStatus2_TI, state)
        }
        onDialTestStateChanged: {
            stateFunc(zLTestStatus1_dial, state)
        }
        onSearchSatelliteTestStateChanged: {
            stateFunc(zLTestStatus_search, state)
        }
        onAdcTestStateChanged: {
            stateFunc(zLTestStatus_adc, state)
        }
        onLowLevelStateChanged: {
            stateFunc(zLTestStatus_low, state)
        }
        onLinStateChanged: {
            stateFunc(zLTestStatus4_LIN, state)
        }
        onAntennaConnectStateChanged: {
            stateFunc(zLTestStatus_ant, state)
        }
        onAntennaOpenStateChanged: {
            stateFunc(zLTestStatus_open, state)
        }
        onAntennaShortStateChanged: {
            stateFunc(zLTestStatus_short, state)
        }
        onBatteryChargeTestStateChanged: {
            stateFunc(zLTestStatusBatteryCharge, state)
        }
    }

    function stateFunc( btnTest,  state) {
        if(state === 0) {
            btnTest.state = "ok"
        } else if(state === 1 || state === 4) {
            btnTest.state = "error"
        } else if (state === 2) {
            btnTest.state = "error"
            //rectServer.btnShake.start()

        } else if (state === 3) {
            console.log("btnTest--state : " + state)
            btnTest.state = "loading"
            //rectServer.btnShake.start()

        }else {
            btnTest.state = "block"
        }
    }
}

import QtQuick 6.2
import QtQuick.Controls 6.2
Rectangle {
    color: "#1d545c"
    width: 800
    height: 80
    //property alias btnShake: shakeAnimation
    Row {
        id: rootRow
        topPadding: 4
        //anchors.verticalCenter: parent.verticalCenter
        spacing: 4
        Column {
            //anchors.fill: parent
            //spacing: 8
            id: columnItem
            Row {
                leftPadding: 10
                topPadding: 2
                spacing: 2
                //anchors.verticalCenter: parent.verticalCenter

                Label {
                    id: labelIP
                    x: 10
                    text: qsTr("待测设备服务器地址：")
                    anchors.verticalCenter: parent.verticalCenter
                    //font.pointSize: 11
                    color: "white"
                    font.pixelSize: 12 // 设置初始字体大小
                    onScaleChanged: {
                        labelIP.font.pixelSize = Math.max(12, labelIP.width * labelIP.scale) // 确保字体大小至少为12像素
                    }

                }

                ZLIPInput {
                    id: zLIPInput
                    height: 30
                    anchors.verticalCenter: parent.verticalCenter
                    ipText: "192.168.225.100"
                    width: 200
                }

                Label {
                    id: labelPort
                    text: qsTr("待测设备服务器端口：")
                    color: "white"
                    font.pointSize: 11
                    anchors.verticalCenter: parent.verticalCenter
                    font.pixelSize: 12 // 设置初始字体大小
                    onScaleChanged: {
                        labelPort.font.pixelSize = Math.max(12, labelPort.width * labelPort.scale) // 确保字体大小至少为12像素
                    }
                }
                Rectangle {
                    id: rectanglePort
                    width: 80
                    height: 30
                    color: "white"
                    border.color: "#656666"
                    border.width: 2
                    anchors.verticalCenter: parent.verticalCenter
                    TextInput {
                        id: textEditPort
                        anchors.fill: parent
                        text: qsTr("35600")
                        anchors.verticalCenter: parent.verticalCenter
                        //font.pixelSize: 12
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        validator: RegularExpressionValidator {
                            regularExpression: /^\d{0,6}$/
                        }
                        font.pixelSize: 12 // 设置初始字体大小
                        onScaleChanged: {
                            textEditPort.font.pixelSize = Math.max(12, textEditPort.width * textEditPort.scale) // 确保字体大小至少为12像素
                        }
                        onFocusChanged: {
                            if( text === qsTr("输入端口号")){
                                text = qsTr("")
                            }
                            else if(text === qsTr(""))
                                text = qsTr("输入端口号")
                            if(!focus) {
                                if(text === qsTr(""))
                                text = qsTr("输入端口号")
                                rectanglePort.border.color = "#656666"
                                color = "#00aaff"
                            }else {
                                rectanglePort.border.color =  "#00ffff"
                                color = "red"
                            }
                        }
                        color: "#00aaff"
                    }
                }

                Label {
                    id: labelConnecttate
                    text: qsTr("待测设备连接状态：")
                    color: "white"
                    font.pointSize: 11
                    anchors.verticalCenter: parent.verticalCenter
                    font.pixelSize: 12 // 设置初始字体大小
                    onScaleChanged: {
                        labelConnecttate.font.pixelSize = Math.max(12, labelConnecttate.width * labelConnecttate.scale) // 确保字体大小至少为12像素
                    }
                }

                ZLLinkStatus {
                    id: testStatus
                    anchors.verticalCenter: parent.verticalCenter
                    y: 5
                    state: "error"
                }
            }
            Row {
                leftPadding: 10
                topPadding: 0
                spacing: 2
                //anchors.verticalCenter: parent.verticalCenter

                Label {
                    id: labelFixtureIP
                    x: 10
                    text: qsTr("夹具设备服务器地址：")
                    anchors.verticalCenter: parent.verticalCenter
                    //font.pointSize: 11
                    color: "white"
                    font.pixelSize: 12 // 设置初始字体大小
                    onScaleChanged: {
                        labelFixtureIP.font.pixelSize = Math.max(12, labelFixtureIP.width * labelFixtureIP.scale) // 确保字体大小至少为12像素
                    }

                }

                ZLIPInput {
                    id: zLFixtureIPInput
                    height: 30
                    anchors.verticalCenter: parent.verticalCenter
                    ipText: "192.168.222.100"
                    width: 200
                }

                Label {
                    id: labelFiturePort
                    text: qsTr("夹具设备服务器端口：")
                    color: "white"
                    font.pointSize: 11
                    anchors.verticalCenter: parent.verticalCenter
                    font.pixelSize: 12 // 设置初始字体大小
                    onScaleChanged: {
                        labelFiturePort.font.pixelSize = Math.max(12, labelFiturePort.width * labelFiturePort.scale) // 确保字体大小至少为12像素
                    }
                }
                Rectangle {
                    id: rectangleFixturePort
                    width: 80
                    height: 30
                    color: "white"
                    border.color: "#656666"
                    border.width: 2
                    anchors.verticalCenter: parent.verticalCenter
                    TextInput {
                        id: textFixtureEditPort
                        anchors.fill: parent
                        text: qsTr("35600")
                        anchors.verticalCenter: parent.verticalCenter
                        //font.pixelSize: 12
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        validator: RegularExpressionValidator {
                            regularExpression: /^\d{0,6}$/
                        }
                        font.pixelSize: 12 // 设置初始字体大小
                        onScaleChanged: {
                            textFixtureEditPort.font.pixelSize = Math.max(12, textFixtureEditPort.width * textFixtureEditPort.scale) // 确保字体大小至少为12像素
                        }
                        onFocusChanged: {
                            if( text === qsTr("输入端口号")){
                                text = qsTr("")
                            }
                            else if(text === qsTr(""))
                                text = qsTr("输入端口号")
                            if(!focus) {
                                if(text === qsTr(""))
                                text = qsTr("输入端口号")
                                rectangleFixturePort.border.color = "#656666"
                                color = "#00aaff"
                            }else {
                                rectangleFixturePort.border.color =  "#00ffff"
                                color = "red"
                            }
                        }
                        color: "#00aaff"
                    }
                }

                Label {
                    id: labelFixtureConnecttate
                    text: qsTr("夹具设备连接状态：")
                    color: "white"
                    font.pointSize: 11
                    anchors.verticalCenter: parent.verticalCenter
                    font.pixelSize: 12 // 设置初始字体大小
                    onScaleChanged: {
                        labelFixtureConnecttate.font.pixelSize = Math.max(12, labelFixtureConnecttate.width * labelFixtureConnecttate.scale) // 确保字体大小至少为12像素
                    }
                }

                ZLLinkStatus {
                    id: testFixtureStatus
                    anchors.verticalCenter: parent.verticalCenter
                    y: 5
                    state: "error"
                }
            }
        }

        Column {
            anchors.margins: 12
            spacing: 10
            anchors.verticalCenter: parent.verticalCenter

            Row {
                anchors.leftMargin: 6
                spacing: 5

                Label {
                    id: label
                    text: qsTr("   I D: ")
                    anchors.verticalCenter: parent.verticalCenter
                    //font.pointSize: 11
                    color: "white"
                    font.pixelSize: 12 // 设置初始字体大小
                    onScaleChanged: {
                        label.font.pixelSize = Math.max(12, label.width * label.scale) // 确保字体大小至少为12像素
                    }
                }

                Label {
                    id: labelDeviceID
                    text: qsTr("未知")
                    anchors.verticalCenter: parent.verticalCenter
                    color: "#00ffff"
                    width: 140
                    elide: Text.ElideRight
                    font.pixelSize: 7 // 设置初始字体大小
                    onScaleChanged: {
                        labelDeviceID.font.pixelSize = Math.max(7, labelDeviceID.width * labelDeviceID.scale) // 确保字体大小至少为12像素
                    }

                }
            }
            Row {
                anchors.topMargin: 5
                spacing: 5
                Label {
                    id: labelVersion
                    text: qsTr("   SW: ")
                    //font.pointSize: 8
                    color: "white"
                    font.pixelSize: 12 // 设置初始字体大小
                    anchors.verticalCenter: parent.verticalCenter
                    onScaleChanged: {
                        labelVersion.font.pixelSize = Math.max(12, labelVersion.width * labelVersion.scale) // 确保字体大小至少为12像素
                    }

                }

                Label {
                    id: labelVer
                    text: qsTr("未知")
                    //font.pointSize: 7
                    color: "#00ffff"
                    width: 140
                    elide: Text.ElideRight
                    font.pixelSize: 7 // 设置初始字体大小
                    anchors.verticalCenter: parent.verticalCenter
                    onScaleChanged: {
                        labelVer.font.pixelSize = Math.max(7, labelVer.width * labelVer.scale) // 确保字体大小至少为12像素
                    }
                }
            }

            Row {
                anchors.margins: 10
                spacing: 5
                Label {
                    id: labelHardwareVersion
                    text: qsTr("   HW: ")
                    //font.pointSize: 8
                    color: "white"
                    font.pixelSize: 12 // 设置初始字体大小
                    anchors.verticalCenter: parent.verticalCenter
                    onScaleChanged: {
                        labelHardwareVersion.font.pixelSize = Math.max(12, labelHardwareVersion.width * labelHardwareVersion.scale) // 确保字体大小至少为12像素
                    }
                }

                Label {
                    id: labelHardwareVer
                    text: qsTr("未知")
                    anchors.verticalCenter: parent.verticalCenter
                    //font.pointSize: 7
                    color: "#00ffff"
                    width: 140
                    elide: Text.ElideRight
                    font.pixelSize: 7 // 设置初始字体大小
                    onScaleChanged: {
                        labelHardwareVer.font.pixelSize = Math.max(7, labelHardwareVer.width * labelHardwareVer.scale) // 确保字体大小至少为12像素
                    }
                }
            }
        }


    }

    Column {
        anchors.right: parent.right
        anchors.rightMargin: 15
        Row {
            spacing: 10
            ZLButton {
                id: button
                height: 40
                text: qsTr("自动化测试")
                anchors.verticalCenter: parent.verticalCenter
               // anchors.right: autoTestStatus.left
                icon.color: "#60f9e3e3"
                //anchors.rightMargin: 20
                //disable: true
                onClicked: {
                    if(app.autoTest()){
                        autoTestStatus.state = "loading"
                    }
                }
            }

            ZLTestStatus {
                id: autoTestStatus
                anchors.verticalCenter: parent.verticalCenter
                //anchors.rightMargin: 15
                //anchors.right: parent.right
                y: 5
            }
        }
        Row {
            spacing: 10
            ZLButton {
                id: btnSingleTest
                height: 40
                text: qsTr("解锁单项测试")
                anchors.verticalCenter: parent.verticalCenter
                icon.color: "#60f9e3e3"
                onClicked: {
                    pwDlg.open()
                }
            }

            ZLLockStatus {
                id: autoTestStatus2
                anchors.verticalCenter: parent.verticalCenter
                state: "lock"
                y: 5
            }
        }
    }

    PassWord {
        id: pwDlg
    }

    PropertyAnimation {
        id: shakeAnimation
        property int originVal
        target: btnSingleTest
        property: "rotation"
        from: originVal - 10
        to: originVal + 10
        duration: 60
        easing.type: Easing.InOutQuad
        loops: 5
        onFinished: target["rotation"] = originVal

    }

    Connections {
        target: app
        onConnectStateChanged: {
            console.log("onConnectStateChanged value " + state)
            console.log("onConnectStateChanged deviceID " + deviceId)
            if(state === 0) {
                testStatus.state = "ok"
                labelDeviceID.text = deviceId
                labelVer.text = sw
                labelHardwareVer.text = hw
            }else {
                testStatus.state = "error"
                labelDeviceID.text = qsTr("未知")
                labelVer.text = qsTr("未知")
                labelHardwareVer.text = qsTr("未知")
            }
        }
        onHwSettingTestStateChanged: {
            console.log("HW " + hw)
            labelHardwareVer.text = hw
        }
        onDeviceIdSettingTestStateChanged: {
            console.log("deviceId " + deviceId)
            labelDeviceID.text = deviceId
        }
        onFixtureConnectStateChanged : {
            if(state === 0) {
                testFixtureStatus.state = "ok"
            }else {
                testFixtureStatus.state = "error"
            }
        }
        onSingleTestChanged : {
            if(enable) {
                autoTestStatus2.state = "unlock"

            }else {
                autoTestStatus2.state = "lock"
                shakeAnimation.start()
            }
        }
        onAutoTestStateChanged: {
            if(state === 0) {
                autoTestStatus.state = "ok"
            }else {
                autoTestStatus.state = "error"
            }
        }
    }
}

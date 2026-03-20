import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts

//关于PT-Tool的密码弹窗
Popup {
    id: root
    modal: true
    width: 320
    height: 150
    anchors.centerIn: Overlay.overlay
    background:Rectangle {
        id: backGround
        color: "white"
        Rectangle{
            id: titleRect
            width: parent.width
            height: 25
            //color: "#57b9fc"
            color:"gray"
            anchors.left: backGround.left
           Row {
               spacing: 2
               anchors.fill: parent
               Image {
                   id: iconClock
                   width: 24
                   height: 24
                   source: "images/unlock_32.png"
               }
               Label {
                   id: label
                   x: 8
                   y: 5
                   text: qsTr("开启单项测试")
                   font.family: "Arial"
               }

           }


        }
    }
    contentItem: Rectangle{
        color: "#00000000"
        Column{
            id: column
            spacing: 2
            anchors.centerIn: parent
            Row {
                id: row
                spacing: 20
                height: 50
                anchors.left: parent.left
                anchors.leftMargin: 15
                Label {
                    id: labelVersion
                    text: qsTr("请输入密码:")
                    anchors.verticalCenter: parent.verticalCenter
                    font.pointSize: 8
                    font.bold: true

                }
                Rectangle {
                    id: rectanglePort
                    width: 100
                    height: 30
                    color: "white"
                    border.color: "#656666"
                    border.width: 2
                    anchors.verticalCenter: parent.verticalCenter
                    TextInput {
                        id: textEditPort
                        anchors.fill: parent
                        text: qsTr("")
                        anchors.verticalCenter: parent.verticalCenter
                        //font.pixelSize: 12
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        echoMode:TextInput.PasswordEchoOnEdit
                        maximumLength: 12
                        font.pixelSize: 12 // 设置初始字体大小
                        onScaleChanged: {
                            textEditPort.font.pixelSize = Math.max(12, textEditPort.width * textEditPort.scale) // 确保字体大小至少为12像素
                        }
                        onFocusChanged: {
                            if(!focus) {
                                rectanglePort.border.color = "#656666"
                                color = "#00aaff"
                            }else {
                                rectanglePort.border.color =  "#00ffff"
                                color = "red"
                            }
                        }
                        onAccepted: {
                            if(!focus) {
                                if(text === qsTr(""))
                                rectanglePort.border.color = "#656666"
                                color = "#00aaff"
                            }else {
                                rectanglePort.border.color =  "#00ffff"
                                color = "red"
                            }
                            focus = false
                        }

                        color: "#00aaff"
                    }
                }
            }

            Row {
                spacing: 50
                height: 50
                Button {
                    id: btnCancel
                    width: 87
                    height: 40
                    text: qsTr("取消")
                    anchors.verticalCenter: parent.verticalCenter
                    onClicked: {
                        root.close()
                    }
                }
                Button {
                    id: btnOk
                    width: 87
                    height: 40
                    text: qsTr("确定")
                    anchors.verticalCenter: parent.verticalCenter
                    onClicked: {
                        console.log(textEditPort.text)
                        app.singleTestCheck(textEditPort.text)
                        root.close()
                    }
                }
            }
        }
    }

}


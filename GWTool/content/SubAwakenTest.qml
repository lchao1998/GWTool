import QtQuick 2.15
import QtQuick.Controls 2.15

Popup {
    id: root
    modal: true
    width: 600
    height: 300
    parent: Overlay.overlay
    anchors.centerIn: parent
    background:Rectangle {
        id: backGround
        //color: "blue"
        Rectangle{
            id: titleRect
            width: 600
            height: 25
            color: "white"
            anchors.left: backGround.left

            Image {
                id: name
                x: 3
                y: 2
                source: "images/logo.ico"
                width: 20
                height: 20
            }

            Label {
                id: label
                x: 27
                y: 4
                text: qsTr("唤醒测试页面")
                //font.bold: true
                color: "black"
            }
        }
        Rectangle{
            id:contentRect
            width: 600
            height: 275
            color: "lightgray"
            anchors.top: titleRect.bottom

            Rectangle {
                id: rectangle
                x: 212
                y: 53
                width: 176
                height: 154
                color: "#ffffff"

                ZLButton {
                    x: 8
                    y: 0
                    width: 120
                    height: 40
                    id: btnSuccess
                    text: qsTr("ACC/ING唤醒测试")
                    onClicked: {
                        app.setStandbyTestState(0)
                        root.close()
                    }
                }

                ZLTestStatus {
                    id: accTestState
                    x: 132
                    y: 5
                }

                Label {
                    id: label2
                    x: 8
                    y: 58
                    text: qsTr("G9X：")
                }


                Label {
                    id: label3
                    x: 8
                    y: 89
                    text: qsTr("EC20：")
                }


                Label {
                    id: label4
                    x: 8
                    y: 120
                    text: qsTr("MCU：")
                }

                ZLSwitch {
                    id: switch1
                    x: 71
                    y: 46
                    text: qsTr("OFF")
                }


                ZLSwitch {
                    id: switch2
                    x: 71
                    y: 77
                    text: qsTr("OFF")
                }


                ZLSwitch {
                    id: switch3
                    x: 71
                    y: 108
                    text: qsTr("OFF")
                    onCheckedChanged: {
                        if(switch3.checked){
                            console.log("ON")
                            switch2.checked = true

                        }else {
                            console.log("OFF")
                        }
                    }
                }
            }
        }
    }



    Label {
        id: label1
        x: 215
        y: 31
        text: qsTr("请人工选择测试按钮")
        font.pointSize: 14
        font.bold: true
    }




    Button {
        id: button
        x: 475
        y: 245
        width: 87
        height: 40
        text: qsTr("关闭")
        onClicked: {
            root.close()
        }
    }

}


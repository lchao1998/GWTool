import QtQuick 2.15
import QtQuick.Controls 2.15

// standby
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
                text: qsTr("待机测试页面")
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

            ZLButton {
                x: 179
                y: 104
                id: btnSuccess
                text: qsTr("测试成功")
                onClicked: {
                    app.setStandbyTestState(0)
                    root.close()
                }
            }

            ZLButton {
                x: 340
                y: 104
                id: btnFailed
                text:qsTr("测试失败")
                onClicked: {
                    app.setStandbyTestState(1)
                    root.close()
                }
            }
        }
    }

    Label {
        id: label1
        x: 215
        y: 70
        text: qsTr("请人工确认待机结果")
        font.pointSize: 14
        font.bold: true
    }


    Button {
        id: button
        x: 490
        y: 231
        width: 87
        height: 40
        text: qsTr("关闭")
        onClicked: {
            app.setStandbyTestState(2)
            root.close()
        }
    }

}


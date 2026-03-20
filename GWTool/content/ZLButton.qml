

/*
This is a UI file (.ui.qml) that is intended to be edited in Qt Design Studio only.
It is supposed to be strictly declarative and only uses a subset of QML. If you edit
this file manually, you might introduce QML code that is not supported by Qt Design Studio.
Check out https://doc.qt.io/qtcreator/creator-quick-ui-forms.html for details on .ui.qml files.
*/
import QtQuick 2.15
import QtQuick.Controls 2.15

Button {
    id: control

    implicitWidth: 100
    implicitHeight: 40
    leftPadding: 4
    rightPadding: 4

    text: "My Button"
    property alias textColor:textItem.color

    property string normalPic : "images/btn_normal.png"
    property string hoverPic : "images/btn_hover.png"
    property string pressPic : "images/btn_press.png"
    property string disablePic : "images/btn_disable.png"
    property bool disable: false

    background: Image {
        id: backgroundImg
        source: normalPic
    }

    contentItem: textItem
    Text {
        id: textItem
        text: control.text
        //font.family: "Arial"
        font.pixelSize: 12 // 设置初始字体大小
        onScaleChanged: {
            textItem.font.pixelSize = Math.max(12, textItem.width * textItem.scale) // 确保字体大小至少为12像素
        }
        opacity: enabled ? 1.0 : 0.3
        color: "#FFFFFF"
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    MouseArea {
        id: mouseArea
        hoverEnabled: true
        anchors.fill: parent
        onEntered: {
            if(disable) return
            control.state = "hover"
            //console.log("onEntered " + control.state)
        }
        onExited: {
            if(disable) return
            control.state = "normal"
            //console.log("onExited " + control.state)
        }
        onPressed: {
            if(disable) return
            control.state = "press"
            //console.log("onPressed " + control.state)
        }
        onReleased: {
            if(disable) return
            control.state = "normal"
            //console.log("onReleased " + control.state)
        }
        onClicked: {
            control.onClicked()
            //console.log(" mouse onClicked " + control.state)
        }
    }

    states: [
        State {
            name: "normal"
            PropertyChanges {
                target: backgroundImg
                source: normalPic

            }

            PropertyChanges {
                target: textItem
                color: "#FFFFFF"
            }
        },
        State {
            name: "hover"
            PropertyChanges {
                target: backgroundImg
                source: hoverPic
            }

            PropertyChanges {
                target: textItem
                color: "#1838ff"
            }
        },
        State {
            name: "press"
            PropertyChanges {
                target: textItem
                color: "#b4bce9"
            }

            PropertyChanges {
                target: backgroundImg
                source: pressPic
            }
        },
        State {
            when: control.disable
            name: "disable"
            PropertyChanges {
                target: textItem
                color: "#828282"
            }

            PropertyChanges {
                target: backgroundImg
                source: disablePic
            }
        }
    ]
}

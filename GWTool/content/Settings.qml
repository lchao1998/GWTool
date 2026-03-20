import QtQuick 2.15
import QtQuick.Controls 2.15
import Qt.labs.platform 1.0

//设置页面弹窗
Popup {
    id: root
    modal: true
    width: 600
    height: 350
    parent: Overlay.overlay
    property string reportPathKey: "Settings/ReportPath"
    property string autoTestKey: "Settings/AutoTest"
    background:Rectangle {
        id: backGround
        color: "gray"
        Rectangle{
            id: titleRect
            width: parent.width
            height: 25
            //color: "#57b9fc"
            color:"white"
            anchors.left: backGround.left
           Row {
               spacing: 2
               anchors.fill: parent
               Image {
                   id: iconClock
                   width: 24
                   height: 24
                   source: "images/settings_48.png"
               }
               Label {
                   id: label
                   x: 8
                   y: 5
                   text: qsTr("参数配置")
                   font.family: "Arial"
               }
           }
        }
    }
    contentItem: Rectangle{
        anchors.margins: 40
        anchors.topMargin: 40
        anchors.fill: parent
        color: "#00000000"

        Column{
            id: column
            spacing: 2
            anchors.centerIn: parent
            anchors.fill: parent
            property int rectHeigh: 100
            Rectangle {
                height: 100
                width: parent.width
                color: "#b8b8b8"
                id: rectPath
                radius: 5

                Label {
                    id: labelVersion
                    text: qsTr("请选择报告保存路径:")
                    font.pointSize: 10
                    font.bold: true
                    visible: true
                    color: "black"
                    anchors.topMargin: 10
                    anchors.top: rectPath.top
                    anchors.left: rectPath.left
                    anchors.leftMargin: 5

                }
                Rectangle {
                    id: rectanglePath
                    anchors.top: labelVersion.bottom
                    anchors.left: rectPath.left
                    anchors.leftMargin: 5
                    anchors.topMargin: 30
                    width: 400
                    height: 30
                    color: "black"
                    border.color: "#656666"
                    border.width: 2
                    MouseArea {
                        id: mouseArea
                        anchors.fill: rectanglePath
                        property bool entered: false
                        hoverEnabled: true
                        propagateComposedEvents: true

                        onEntered: {
                            entered = true
                        }
                        onExited: {
                            entered = false
                        }

                        ToolTip {
                            id: tooltip
                            visible: parent.entered

                            text: textEditPath.text;
                            delay: 2000

                        }
                    }
                    TextInput {
                        id: textEditPath
                        height: rectanglePath.height
                        width: rectanglePath.width -8
                        anchors.left: rectanglePath.left
                        verticalAlignment: TextInput.AlignVCenter
                        horizontalAlignment: TextInput.AlignLeft
                        anchors.leftMargin: 4
                        selectByMouse: true
                        text: qsTr("")
                        font.pixelSize: 12 // 设置初始字体大小
                        clip: true


                        onScaleChanged: {
                            textEditPath.font.pixelSize = Math.max(12, textEditPath.width * textEditPath.scale) // 确保字体大小至少为12像素
                        }
                        onFocusChanged: {
                            if(!focus) {
                                rectanglePath.border.color = "#656666"
                                color = "#00aaff"
                            }else {
                                rectanglePath.border.color =  "#00ffff"
                                color = "red"
                            }
                        }
                        onAccepted: {
                            if(!focus) {
                                if(text === qsTr(""))
                                rectanglePath.border.color = "#656666"
                                color = "#00aaff"
                            }else {
                                rectanglePath.border.color =  "#00ffff"
                                color = "red"
                            }
                            focus = false
                        }

                        color: "#00aaff"
                        Component.onCompleted: {

                            if(textEditPath.text.trim() === ""){
                                var reportParh = appSettings.getValue(reportPathKey)
                                textEditPath.text = reportParh
                            }
                            console.log("Text component has completed loading." + textEditPath.text)
                        }
                    }
                }
                ZLButton {
                    text: qsTr("选择路径")
                    height: 40
                    width: 100
                    anchors {
                        verticalCenter: rectanglePath.verticalCenter
                        left: rectanglePath.right
                        leftMargin: 10
                    }

                    onClicked: {
                        folderLogPath.open()
                    }

                    onPressed: {
                        this.checked = true
                    }

                    onReleased: {
                        this.checked = false
                    }
                }

                    FolderDialog {
                        id: folderLogPath
                        folder: StandardPaths.standardLocations(
                                    StandardPaths.PicturesLocation)[0]
                        onAccepted: {
                            console.log("user choose folder:",
                                        folderLogPath.folder)
                            var tmpPath = String(folderLogPath.folder)
                            if (Qt.platform.os === "windows") {
                                tmpPath = tmpPath.substr(8)
                            }
                            console.log("user choose:", tmpPath)
                            folderLogPath.folder = tmpPath
                            if (folderLogPath.folder !== null) {
                                textEditPath.text = folderLogPath.folder

                            }
                        }
                    }
                }

            Rectangle {
                height: 100
                width: parent.width
                color: "#b8b8b8"
                id: rectAutoTest
                radius: 5

                Label {
                    id: labelAutoTest
                    text: qsTr("请选择测试方式:")
                    font.pointSize: 10
                    font.bold: true
                    visible: true
                    color: "black"
                    anchors.topMargin: 10
                    anchors.top: rectAutoTest.top
                    anchors.left: rectAutoTest.left
                    anchors.leftMargin: 5

                }
                CheckBox {
                    checked: false
                    text: qsTr("一键到底")
                    anchors.topMargin: 10
                    anchors.top: labelAutoTest.bottom
                    anchors.left: rectAutoTest.left
                    anchors.leftMargin: 5
                    id:checkBox
                    //文本
                    contentItem: Text {
                        id: text
                        text: checkBox.text //文本内容
                        font: checkBox.font //字体大小
                        opacity: enabled ? 1.0 : 0.3 //文本透明度
                        color: checkBox.checked ? "#148014" : "#00aaff" //文本颜色
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: checkBox.indicator.width + checkBox.spacing
                    }
                    Component.onCompleted: {
                        var reportParh = appSettings.getValue(autoTestKey)
                        if(reportParh === "true") {
                            checkBox.checked = true
                        }else {
                            checkBox.checked = false
                        }
                    }

                }
            }
            Rectangle {
                height: rectHeigh
                width: parent.width
                color: "gray"
                id: rectBtn
                anchors.top: rectPath.bottom
                anchors.topMargin: 140
                ZLButton {
                    id: cancelBtn
                    text: qsTr("取消")
                    anchors.left: rectBtn.left
                    anchors.leftMargin: 40
                    onClicked: {
                        root.close()
                    }
                }

                ZLButton {
                    id:okBtn
                    text: qsTr("设置")
                    anchors.right: rectBtn.right
                    anchors.rightMargin: 40
                    onClicked: {
                        appSettings.setValue(reportPathKey, textEditPath.text)
                        if(checkBox.checked === true) {
                            appSettings.setValue(autoTestKey, "true")
                        }else {
                            appSettings.setValue(autoTestKey, "false")
                        }
                        root.close()
                    }
                }
            }
        }
    }
}


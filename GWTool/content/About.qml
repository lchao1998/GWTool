import QtQuick 2.15
import QtQuick.Controls 2.15

//关于PT-Tool的相关信息弹窗
Popup {
    id: root
    modal: true
    width: 600
    height: 300
    parent: Overlay.overlay
    background:Rectangle {
        id: backGround
        //color: "blue"
        Rectangle{
            id: titleRect
            width: 600
            height: 25
            color: "white"
            anchors.left: backGround.left

            Label {
                id: label
                x: 8
                y: 5
                text: qsTr("关于GWTool")
                font.bold: true
            }
        }
        Rectangle{
            id:contentRect
            width: 600
            height: 275
            color: "lightgray"
            anchors.top: titleRect.bottom
        }
    }

    //公司图标
    Image {
        id: image
        x: 24
        y: 63
        width: 100
        height: 100
        source: "images/zl.png"
        fillMode: Image.Stretch
    }

    //GWTool版本
    Label {
        id: labelVersion
        x: 151
        y:20
        text: app.appVeriosn === "" ? qsTr("GWTool 未知") :  qsTr("GWTool  ") + app.appVersion
        font.pointSize: 14
        font.bold: true
    }

    //PT-Tool简介
    Label {
        id: label2
        x: 151
        y: 60
        text: qsTr("GWTool是一款网关调试测试工具,支持自动化测试以及数据导出。")
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.WordWrap
        width: 420
    }

    Label {
        id: label3
        x: 151
        y: 90
        text: qsTr("Based on Qt 6.5.2（MGW,X86_64）Community.\nThis software is licensed under the LGPL (Lesser General Public License)3.0. Any use, copying, modification, and distribution of this software must comply with the LGPL3.0 license agreement.")
        wrapMode: Text.WordWrap
        width: 420
    }

    Label {
        id: label4
        x: 151
        y: 184
        text: qsTr("Copyright 2023-2026 The ZlingSmart Company Ltd. All Rights reserved.")
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.WordWrap
        width: 420
    }


    Button {
        id: button
        x: 490
        y: 231
        width: 87
        height: 40
        text: qsTr("关闭")
        onClicked: {
            root.close()
        }
    }

   Connections {
        target: app
        onAppVersionChanged: {
            labelVersion.text = qsTr("GWTool  " + appVersion)
        }
   }

}


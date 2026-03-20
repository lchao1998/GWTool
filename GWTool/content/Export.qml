import QtQuick 2.15
import QtQuick.Controls 2.15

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
                text: qsTr("导出页面")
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

    Label {
        text: qsTr("敬请期待中...")
        font.pointSize: 16
        anchors.verticalCenter: parent.verticalCenter
        font.italic: true
        anchors.horizontalCenter: parent.horizontalCenter

    }
    Button {
        id: buttonExport
        x: 400
        y: 231
        width: 87
        height: 40
        text: qsTr("导出")
        onClicked: {
            app.exportExporter(qsTr("d:\\chart.xlsx"));
            root.close()
        }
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
}

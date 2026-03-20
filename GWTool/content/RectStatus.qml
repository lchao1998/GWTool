import QtQuick 6.2
import QtQuick.Controls 6.2

Rectangle {

    Column {
        anchors.fill: parent
        spacing: 5
        Rectangle {
            id: rectLog
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: 20
            Label {
                id: lableLog
                text: qsTr("程序输出")
                anchors.left: parent.left
                anchors.leftMargin: 5
                color: "white"
            }
            color: "#666666"
        }
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: rectLog.bottom
            anchors.bottom: parent.bottom
            color: "#2e2f30"
            border.color: "#caf7ff"
            ListView {
                id: listView
                anchors.fill: parent
                anchors.margins: 4
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                orientation: ListView.Vertical
                ScrollBar.vertical: ScrollBar {
                    id: scrollBar
                    visible: true
                    policy: ScrollBar.AlwaysOn
                    onActiveChanged: {
                        active =  true
                    }
                    background: Rectangle {

                        color: "gray"
                    }
                }

                highlightRangeMode: ListView.ApplyRange
                highlight: Rectangle {
                    id: hl
                    color: "blue"
                    radius: 5
                }
                focus: true
                model: logModel
                delegate: Rectangle {
                    id: rectItem
                    width: parent.width
                    height: 20
                    color:  "#2e2f30"
                    Text {
                        anchors.fill: parent
                        text: logMessage
                        //wrapMode: Text.WordWrap
                        color: logColor
                    }
                    anchors.margins: 4

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true

                        onClicked: {
                            listView.currentIndex = index
                        }
                        onEntered: {
                            rectItem.color = "gray"
                        }
                        onExited: {
                            rectItem.color = "#2e2f30"
                        }
                    }
                }
            }
        }
    }


    Connections {
        target: app
        onLogModelChanged : {
            listView.currentIndex = value - 1
        }
    }

}

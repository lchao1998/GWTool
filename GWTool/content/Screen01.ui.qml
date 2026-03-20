

/*
This is a UI file (.ui.qml) that is intended to be edited in Qt Design Studio only.
It is supposed to be strictly declarative and only uses a subset of QML. If you edit
this file manually, you might introduce QML code that is not supported by Qt Design Studio.
Check out https://doc.qt.io/qtcreator/creator-quick-ui-forms.html for details on .ui.qml files.
*/
import QtQuick 6.2
import QtQuick.Controls 6.2
import GWTool
import QtQuick.Layouts

Rectangle {
    id: mainPage
    anchors.fill: parent

    ColumnLayout {
        id: columnLayout
        anchors.fill: parent
        spacing: 1
        RectTool {
            id: rectTool
            Layout.fillWidth: true
            height: 40
            color: "red"
        }

        RectServer {
            id: rectServer
            Layout.fillWidth: true
            height: 80
        }

        RectContent {
            id: rectContent
            Layout.fillWidth: true
            Layout.fillHeight: true
            height: 200
            color: "lightgray"
        }

        RectStatus {
            id: rectStatus
            color: "blue"
            Layout.fillWidth: true
            height: 200
        }
    }
}

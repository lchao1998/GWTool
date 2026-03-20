import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Dialogs

Rectangle {
    width: 1920
    height: 1080
    smooth: false

    //应用程序左上角菜单栏
    MenuBar {
        id: menu
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.leftMargin: 0
        anchors.topMargin: 0
        contentWidth: parent.width
        background: Rectangle {
            color: "lightgray"//"#ffE0E0E0"
        }

        Menu {
            title: qsTr("导出(E)")
            Action {
                id: menuSetting
                text: qsTr("导出报告")
                onTriggered: exportDlg.open()
            }
        }
        Menu {
            title: qsTr("设置(S)")
            Action {
                text: qsTr("参数配置")
                onTriggered: {

                    settings.open()
                }
            }
        }
        Menu {
            title: qsTr("帮助(H)")
            Action {
                text: qsTr("关于 GWTool")
                onTriggered: {

                    aboutPage.open()
                }
            }
        }
    }

    //关于PT-Tool的相关介绍
    About {
        id: aboutPage
        anchors.centerIn: parent
    }
    Export {
        id: exportPage
         anchors.centerIn: parent
    }

    Settings {
        id: settings
        anchors.centerIn: parent
    }

    FolderDialog {
        id: exportDlg
        title: qsTr("选择导出报告保存路径")
        acceptLabel: qsTr("确定")
        rejectLabel: qsTr("取消")
        currentFolder: StandardPaths.standardLocations(StandardPaths.DocumentsLocation)[0]
        onAccepted: {
            console.log("save path " + exportDlg.currentFolder)
            app.exportReport(exportDlg.currentFolder)
        }
        onRejected: {
            console.log("Cancled")
        }
    }
}

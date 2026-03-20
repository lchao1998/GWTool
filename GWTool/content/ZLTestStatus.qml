import QtQuick 6.2

Rectangle {
    id: statusImgRect
    width: 40
    height: 40
    //anchors.left: statusTxt.right
    //anchors.leftMargin: 6
    color: "#00000000"
    Image {
        id: imageState
        anchors.fill: parent
        fillMode: Image.PreserveAspectFit
        source: "images/block.png"
        visible: true
    }
    ZLLoading {
        id: loading
        itemSize: 1
        itemCount: 6
        itemExpand: 6
        implicitHeight: 30
        implicitWidth: 30
        running: true
        visible: false
    }
    states: [
        State {
            name: "ok"
            PropertyChanges {
                target: imageState
                source: "images/pass.png"
            }
            PropertyChanges {
                target: loading
                visible: false
            }
        },
        State {
            name: "error"
            PropertyChanges {
                target: imageState
                source: "images/fail.png"
            }
            PropertyChanges {
                target: loading
                visible: false
            }
        },
        State {
            name: "block"
            PropertyChanges {
                target: imageState
                source: "images/block.png"
            }
            PropertyChanges {
                target: loading
                visible: false
            }
        },
        State {
            name: "loading"
            PropertyChanges {
                target: imageState
                visible: false
            }
            PropertyChanges {
                target: loading
                visible: true
            }
        }
    ]
    visible: true
}

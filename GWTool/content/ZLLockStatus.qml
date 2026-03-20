import QtQuick 2.15
import QtQuick.Controls 2.15

Rectangle {
    width: 36
    height: 36
    //anchors.left: statusTxt.right
    //anchors.leftMargin: 6
    color: "#00000000"
    Image {
        id: imageState
        anchors.fill: parent
        fillMode: Image.PreserveAspectFit
        source: "images/lock.png"
        visible: true
    }

    states: [
        State {
            name: "lock"
            PropertyChanges {
                target: imageState
                source: "images/lock.png"

            }
        },
        State {
            name: "unlock"
            PropertyChanges {
                target: imageState
                source: "images/unlock.png"

            }
        }

    ]
}

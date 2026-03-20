import QtQuick 6.2

import QtQuick 2.15
import QtQuick.Controls 2.15

Rectangle {
    id: control

    width: 300
    height: 40
    color: "white"
    border.color: "black"
    property int _itemWidth: (width - 3 * style.width) / 4
    property string ipText: ""
    property bool flag: false
    property string textCOlor: "#00aaff"

    Text {
        id: style
        visible: false
        text: "."
        font {
            pixelSize: 16
            family: "Microsoft Yahei"
        }
        color: textCOlor // "#d411aa"
    }

    Row {
        id:row
        spacing: 0
        anchors.verticalCenter: parent.verticalCenter
        Repeater {
            id: repeater
            model: 7

            //每一段的编辑框
            TextInput {
                id: iPInput
                height: control.height
                width: (index % 2 == 1) ? style.width : control._itemWidth
                enabled: (index % 2 == 0)
                text: (index % 2 == 1) ? style.text : ""
                font: style.font
                color: style.color
                //向前移动，如删除时
                //cursorLeft=true光标在左侧
                signal gotoPrev(bool cursorLeft)
                //向后移动，如已输入三个数字
                signal gotoNext(bool cursorLeft)

                //到上一段
                onGotoPrev: {
                    if (index % 2 == 0 && index - 2 >= 0) {
                        let item = repeater.itemAt(index - 2)
                        item.forceActiveFocus()
                        item.cursorPosition = cursorLeft ? 0 : item.text.length
                        console.log("item.cursorPosition=" + item.cursorPosition)
                    }
                }

                //到下一段
                onGotoNext: {
                    if (index % 2 == 0 && index + 2 < 7) {
                        let item = repeater.itemAt(index + 2)
                        item.forceActiveFocus()
                        item.cursorPosition = cursorLeft ? 0 : item.text.length
                        console.log("item.cursorPosition=" + item.cursorPosition)
                    }
                }

                selectByMouse: true
                //inputMask: "999"
                validator: RegularExpressionValidator {
                    regularExpression: /^(\d|[1-9]\d|1\d\d|2[0-4]\d|25[0-5])$/
                }
                verticalAlignment: TextInput.AlignVCenter
                horizontalAlignment: TextInput.AlignHCenter

                onTextChanged: {
                    if (text.length >= 3) {
                        iPInput.gotoNext(true)
                    }

                    if(flag)
                    {
                        ipText = ""
                        for (var i = 0; i <= 6; i++)
                        {
                           ipText += repeater.itemAt(i).text
                        }
                        console.log("dak="+ipText)
                    }
                }

                Keys.enabled: true
                Keys.onPressed: {
                    event.accepted = false
                    switch (event.key) {
                    case Qt.Key_Tab:
                    case Qt.Key_Period:
                        iPInput.gotoNext(false)
                        break
                    case Qt.Key_Left:
                        if (cursorPosition === 0) {
                            iPInput.gotoPrev(false)
                        }
                        break
                    case Qt.Key_Right:
                        if (cursorPosition === text.length) {
                            iPInput.gotoNext(true)
                        }
                        break
//                    case Qt.Key_Backspace:
//                        if (cursorPosition === 1 && text.length <= 1) {
//                            iPInput.gotoPrev(false)
//                        }
//                        break
                    }
                }
            }
        }
    }
    Component.onCompleted: {
        var count1 = 0
        var count2 = 0

        for(var j =0; j < ipText.length; j++)
        {
            if(ipText[j] === ".")
            {
                count2 ++
            }
        }

        for(var i=0; i < count2; i++)
        {
            repeater.itemAt(2*i).text = ipText.substring(count1,ipText.indexOf(".",count1))
            count1 = ipText.indexOf(".",count1) + 1
        }
         repeater.itemAt(2*count2).text = ipText.substring(count1,ipText.length)
        flag = true
    }
}

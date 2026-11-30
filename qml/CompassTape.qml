pragma ComponentBehavior: Bound
import QtQuick

Rectangle {
    id: tape

    required property real heading
    required property bool available
    required property bool held
    property bool manual: false

    readonly property int roundedHeading: Math.round(heading) % 360
    readonly property string bearingText: available ? ("00" + roundedHeading).slice(-3) + "°" : "—"
    readonly property string caption: manual ? qsTr("MANUAL HEADING")
                                              : !available ? qsTr("COMPASS UNAVAILABLE")
                                                : held ? qsTr("MAGNETIC · HELD") : qsTr("MAGNETIC")

    height: 76
    radius: 8
    border.width: 1
    border.color: "#9b7850"
    gradient: Gradient {
        GradientStop { position: 0.0; color: "#29231a" }
        GradientStop { position: 0.36; color: "#15130f" }
        GradientStop { position: 1.0; color: "#201a13" }
    }
    Accessible.name: manual ? qsTr("Manual heading %1").arg(bearingText)
                            : available ? qsTr("Magnetic heading %1").arg(bearingText)
                                        : qsTr("Compass unavailable")
    Accessible.description: held ? qsTr("Last valid heading") : ""

    Text {
        id: captionLabel
        anchors.horizontalCenter: parent.horizontalCenter
        y: 6
        text: tape.caption
        color: "#dcc49a"
        font.pixelSize: 10
        font.letterSpacing: 1.5
    }

    Item {
        id: dialScale
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 11
        anchors.rightMargin: 11
        y: 22
        height: 40
        clip: true
        visible: tape.available
        readonly property real pixelsPerDegree: Math.max(2.5, width / 130)
        readonly property int firstTick: Math.floor(tape.heading / 5) * 5 - 80

        Repeater {
            model: 33
            Item {
                id: graduation
                required property int index
                readonly property int degrees: dialScale.firstTick + index * 5
                readonly property int bearing: (degrees + 360) % 360
                readonly property bool numbered: bearing % 30 === 0
                x: dialScale.width / 2 + (degrees - tape.heading) * dialScale.pixelsPerDegree
                width: 0
                height: dialScale.height

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 24
                    width: graduation.numbered ? 2 : 1
                    height: graduation.numbered ? 12 : (graduation.bearing % 10 === 0 ? 8 : 5)
                    color: "#d9c59e"
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 5
                    visible: graduation.numbered
                    text: {
                        switch (graduation.bearing) {
                        case 0: return qsTr("N")
                        case 90: return qsTr("E")
                        case 180: return qsTr("S")
                        case 270: return qsTr("W")
                        default: return graduation.bearing / 10
                        }
                    }
                    color: "#f3e3bc"
                    font.family: "serif"
                    font.pixelSize: 15
                    font.bold: true
                }
            }
        }
    }

    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 23
        width: 60
        height: 34
        radius: 4
        color: "#1d160e"
        border.color: tape.held ? "#aa8459" : "#e5b372"

        Text {
            anchors.centerIn: parent
            text: tape.bearingText
            color: "#ffdda2"
            font.family: "monospace"
            font.pixelSize: 21
            font.bold: true
        }
    }

    Text {
        visible: tape.available
        anchors.horizontalCenter: parent.horizontalCenter
        y: 54
        text: "▴"
        color: "#f4aa52"
        font.pixelSize: 19
    }
}

import QtCore
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import AIHorizon

ApplicationWindow {
    id: app
    required property string releaseNotes
    readonly property string diagnosticsTitle: Qt.platform.os === "windows"
                                               ? qsTr("Attitude readout") : qsTr("Sensor diagnostics")

    width: 900
    height: 650
    visible: true
    title: qsTr("AIHorizon")
    color: "#0e141f"

    palette.window: "#172130"
    palette.windowText: "#edf3fc"
    palette.base: "#111a27"
    palette.text: "#edf3fc"
    palette.button: "#233246"
    palette.buttonText: "#edf3fc"
    palette.highlight: "#62c7e3"
    palette.highlightedText: "#0e141f"

    Settings {
        id: preferences
        category: "releaseNotes"
        property string lastShownVersion
    }

    Component.onCompleted: {
        if (releaseNotes.length > 0 && preferences.lastShownVersion !== Qt.application.version)
            whatsNew.open()
    }

    header: ToolBar {
        contentHeight: 56
        background: Rectangle { color: "#172130" }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 18
            anchors.rightMargin: 8

            Label {
                text: app.title
                font.pixelSize: 20
                font.weight: Font.DemiBold
                Layout.fillWidth: true
            }

            ToolButton {
                id: optionsButton
                text: "⋮"
                font.pixelSize: 26
                Layout.preferredWidth: 48
                Layout.preferredHeight: 48
                Accessible.name: qsTr("View options")
                onClicked: options.open()

                Menu {
                    id: options
                    x: optionsButton.width - width
                    y: optionsButton.height

                    MenuItem {
                        text: app.diagnosticsTitle
                        implicitHeight: 48
                        font.pixelSize: 15
                        checkable: true
                        checked: horizon.diagnosticsVisible
                        onTriggered: horizon.diagnosticsVisible = checked
                    }
                    MenuItem {
                        text: qsTr("What’s New")
                        implicitHeight: 48
                        font.pixelSize: 15
                        enabled: app.releaseNotes.length > 0
                        onTriggered: whatsNew.open()
                    }
                    MenuItem {
                        text: qsTr("Privacy policy")
                        implicitHeight: 48
                        font.pixelSize: 15
                        onTriggered: Qt.openUrlExternally("https://enthusiastic-coder.github.io/app-policies/")
                    }
                }
            }
        }
    }

    HorizonView {
        id: horizon
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: compassTape.visible ? compassTape.top : parent.bottom
        focus: true
        Accessible.name: qsTr("Artificial horizon")
    }

    Rectangle {
        id: statusPanel
        visible: horizon.status.length > 0
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: compassTape.visible ? compassTape.top : parent.bottom
        anchors.bottomMargin: 16
        width: Math.min(statusLabel.implicitWidth + 28, parent.width - 32)
        height: statusLabel.implicitHeight + 18
        radius: 10
        color: "#db172130"

        Label {
            id: statusLabel
            anchors.fill: parent
            anchors.margins: 9
            text: horizon.status
            font.pixelSize: 14
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            wrapMode: Text.Wrap
        }
    }

    CompassTape {
        id: compassTape
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 10
        width: Math.min(640, parent.width - 24)
        heading: horizon.magneticHeading
        available: horizon.headingAvailable
        held: horizon.headingHeld
        manual: Qt.platform.os === "windows"
    }

    Pane {
        id: diagnosticsPanel
        visible: horizon.diagnosticsVisible
        padding: 12
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 12
        width: Math.min(340, parent.width - 24)
        height: Math.min(diagnosticsColumn.implicitHeight + 2 * padding,
                         Math.max(0, horizon.height - 24 - (statusPanel.visible ? statusPanel.height + 16 : 0)))
        background: Rectangle {
            radius: 12
            color: "#ed172130"
            border.color: "#3d536d"
        }

        ScrollView {
            anchors.fill: parent
            contentWidth: availableWidth
            clip: true

            ColumnLayout {
                id: diagnosticsColumn
                width: parent.width

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: app.diagnosticsTitle
                        font.weight: Font.DemiBold
                        Layout.fillWidth: true
                    }
                    ToolButton {
                        text: "×"
                        font.pixelSize: 20
                        Layout.preferredWidth: 44
                        Layout.preferredHeight: 44
                        Accessible.name: qsTr("Hide %1").arg(app.diagnosticsTitle)
                        onClicked: {
                            horizon.diagnosticsVisible = false
                            horizon.forceActiveFocus()
                        }
                    }
                }
                Repeater {
                    model: horizon.diagnostics
                    Label {
                        required property string modelData
                        text: modelData
                        font.pixelSize: 14
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                    }
                }
            }
        }
    }

    Dialog {
        id: whatsNew
        title: qsTr("What’s New")
        modal: true
        anchors.centerIn: Overlay.overlay
        width: Math.min(560, app.width - 32)
        height: Math.min(470, app.height - 32)
        onOpened: preferences.lastShownVersion = Qt.application.version
        onClosed: horizon.forceActiveFocus()

        footer: DialogButtonBox {
            Button {
                text: qsTr("Close")
                implicitHeight: 48
                font.pixelSize: 15
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }
        }

        ScrollView {
            anchors.fill: parent
            contentWidth: availableWidth
            clip: true

            Label {
                width: whatsNew.availableWidth
                text: "# " + app.title + " " + Qt.application.version + "\n\n" + app.releaseNotes
                textFormat: Text.MarkdownText
                font.pixelSize: 15
                wrapMode: Text.Wrap
            }
        }
    }
}

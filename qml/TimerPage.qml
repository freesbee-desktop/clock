pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Clock

Item {
    id: root

    required property ClockController controller

    property int customHours: 0
    property int customMinutes: 15
    property int customSeconds: 0

    function openCustomDialog(): void {
        const cur = root.controller.timerTotalSeconds
        customHours = Math.floor(cur / 3600)
        customMinutes = Math.floor((cur % 3600) / 60)
        customSeconds = cur % 60
        customLabelField.text = root.controller.timerLabel
        customTimerDialog.open()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 28
        anchors.rightMargin: 28
        anchors.topMargin: 18
        anchors.bottomMargin: 20
        spacing: 16

        Item { Layout.fillHeight: true }

        // Circular Progress Ring
        Item {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 224
            Layout.preferredHeight: 224

            Canvas {
                id: ringCanvas
                anchors.fill: parent

                readonly property real prog: root.controller.timerProgress
                readonly property color trackColor: Theme.surfaceVariant
                readonly property color accentColor: Theme.primary

                onProgChanged: requestPaint()
                onTrackColorChanged: requestPaint()
                onAccentColorChanged: requestPaint()

                onPaint: {
                    const ctx = getContext("2d")
                    const w = width
                    const h = height
                    const cx = w / 2
                    const cy = h / 2
                    const r = Math.min(w, h) / 2 - 10
                    ctx.clearRect(0, 0, w, h)

                    // Background track
                    ctx.beginPath()
                    ctx.arc(cx, cy, r, 0, Math.PI * 2)
                    ctx.strokeStyle = trackColor
                    ctx.lineWidth = 9
                    ctx.stroke()

                    // Active progress arc from 12 o'clock clockwise
                    if (prog > 0.001) {
                        const start = -Math.PI / 2
                        const end = start + Math.PI * 2 * prog
                        ctx.beginPath()
                        ctx.arc(cx, cy, r, start, end)
                        ctx.strokeStyle = accentColor
                        ctx.lineWidth = 9
                        ctx.lineCap = "round"
                        ctx.stroke()
                    }
                }
            }

            ColumnLayout {
                anchors.centerIn: parent
                width: parent.width - 36
                spacing: 4

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    visible: root.controller.timerLabel !== ""
                    text: root.controller.timerLabel
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font.family: Theme.fontFamily
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    color: Theme.textSecondary
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: root.controller.timerText
                    textFormat: Text.PlainText
                    font.family: Theme.fontFamilyMono
                    font.pixelSize: 42
                    font.weight: Font.Bold
                    color: Theme.textPrimary
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: root.controller.timerEndsAtText
                    textFormat: Text.PlainText
                    font.family: Theme.fontFamily
                    font.pixelSize: 11
                    color: Theme.textDisabled
                }
            }
        }

        // Symmetrical Controls Row
        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 12

            Button {
                Layout.preferredWidth: 96
                text: qsTr("Reset")
                variant: Button.Variant.Neutral
                size: Button.Size.Md
                onClicked: root.controller.resetTimer()
            }

            Button {
                Layout.preferredWidth: 136
                text: root.controller.timerRunning ? qsTr("Pause") : qsTr("Start")
                variant: Button.Variant.Filled
                size: Button.Size.Md
                onClicked: root.controller.toggleTimer()
            }

            Button {
                Layout.preferredWidth: 96
                text: qsTr("+1 min")
                variant: Button.Variant.Neutral
                size: Button.Size.Md
                onClicked: root.controller.addOneMinute()
            }
        }

        Item { Layout.fillHeight: true }

        // Quick Presets Row
        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 8

            Repeater {
                model: [
                    { sec: 60,   text: qsTr("1 min"),  label: qsTr("1 min") },
                    { sec: 300,  text: qsTr("5 min"),  label: qsTr("5 min") },
                    { sec: 600,  text: qsTr("10 min"), label: qsTr("10 min") },
                    { sec: 900,  text: qsTr("15 min"), label: qsTr("15 min") },
                    { sec: 1500, text: qsTr("25 min"), label: qsTr("Pomodoro") },
                    { sec: 2700, text: qsTr("45 min"), label: qsTr("45 min") }
                ]

                delegate: Rectangle {
                    id: presetPill
                    required property var modelData
                    readonly property bool active: root.controller.timerTotalSeconds === Number(modelData.sec)

                    Layout.preferredWidth: 78
                    Layout.preferredHeight: 30
                    radius: Theme.radiusMd
                    color: active ? Theme.primarySubtle : (pHover.hovered ? Theme.hover : Theme.surface)
                    border.color: active ? Theme.primary : Theme.border
                    border.width: 1

                    Text {
                        anchors.centerIn: parent
                        text: String(presetPill.modelData.text)
                        font.family: Theme.fontFamilyMono
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                        color: presetPill.active ? Theme.primary : Theme.textSecondary
                    }

                    HoverHandler { id: pHover; cursorShape: Qt.PointingHandCursor }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.controller.setTimerPreset(Number(presetPill.modelData.sec), String(presetPill.modelData.label))
                    }
                }
            }
        }
    }

    // ---------------------------------------------------------------- Custom Timer Dialog
    Dialog {
        id: customTimerDialog
        title: qsTr("Custom Timer")

        ColumnLayout {
            width: parent.width
            spacing: 14

            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 10

                ColumnLayout {
                    spacing: 4
                    Text { Layout.alignment: Qt.AlignHCenter; text: qsTr("Hours"); font.pixelSize: 11; color: Theme.textDisabled }
                    Button { Layout.alignment: Qt.AlignHCenter; text: "+"; variant: Button.Variant.Neutral; size: Button.Size.Sm; onClicked: root.customHours = (root.customHours + 1) % 24 }
                    Text { Layout.alignment: Qt.AlignHCenter; text: root.customHours < 10 ? ("0" + root.customHours) : String(root.customHours); font.family: Theme.fontFamilyMono; font.pixelSize: 24; font.weight: Font.Bold; color: Theme.textPrimary }
                    Button { Layout.alignment: Qt.AlignHCenter; text: "−"; variant: Button.Variant.Neutral; size: Button.Size.Sm; onClicked: root.customHours = (root.customHours + 23) % 24 }
                }

                Text { text: ":"; font.family: Theme.fontFamilyMono; font.pixelSize: 24; color: Theme.textSecondary }

                ColumnLayout {
                    spacing: 4
                    Text { Layout.alignment: Qt.AlignHCenter; text: qsTr("Minutes"); font.pixelSize: 11; color: Theme.textDisabled }
                    Button { Layout.alignment: Qt.AlignHCenter; text: "+"; variant: Button.Variant.Neutral; size: Button.Size.Sm; onClicked: root.customMinutes = (root.customMinutes + 1) % 60 }
                    Text { Layout.alignment: Qt.AlignHCenter; text: root.customMinutes < 10 ? ("0" + root.customMinutes) : String(root.customMinutes); font.family: Theme.fontFamilyMono; font.pixelSize: 24; font.weight: Font.Bold; color: Theme.textPrimary }
                    Button { Layout.alignment: Qt.AlignHCenter; text: "−"; variant: Button.Variant.Neutral; size: Button.Size.Sm; onClicked: root.customMinutes = (root.customMinutes + 59) % 60 }
                }

                Text { text: ":"; font.family: Theme.fontFamilyMono; font.pixelSize: 24; color: Theme.textSecondary }

                ColumnLayout {
                    spacing: 4
                    Text { Layout.alignment: Qt.AlignHCenter; text: qsTr("Seconds"); font.pixelSize: 11; color: Theme.textDisabled }
                    Button { Layout.alignment: Qt.AlignHCenter; text: "+"; variant: Button.Variant.Neutral; size: Button.Size.Sm; onClicked: root.customSeconds = (root.customSeconds + 1) % 60 }
                    Text { Layout.alignment: Qt.AlignHCenter; text: root.customSeconds < 10 ? ("0" + root.customSeconds) : String(root.customSeconds); font.family: Theme.fontFamilyMono; font.pixelSize: 24; font.weight: Font.Bold; color: Theme.textPrimary }
                    Button { Layout.alignment: Qt.AlignHCenter; text: "−"; variant: Button.Variant.Neutral; size: Button.Size.Sm; onClicked: root.customSeconds = (root.customSeconds + 59) % 60 }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 34
                radius: Theme.radiusMd
                color: Theme.surface
                border.color: customLabelField.activeFocus ? Theme.primary : Theme.border
                border.width: 1

                TextInput {
                    id: customLabelField
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    verticalAlignment: Text.AlignVCenter
                    color: Theme.textPrimary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                    clip: true
                    selectByMouse: true

                    Text {
                        anchors.fill: parent
                        verticalAlignment: Text.AlignVCenter
                        visible: customLabelField.text.length === 0
                        text: qsTr("Optional label (e.g. Coffee, Pomodoro)")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                        color: Theme.textDisabled
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Item { Layout.fillWidth: true }
                Button {
                    text: qsTr("Cancel")
                    variant: Button.Variant.Neutral
                    size: Button.Size.Sm
                    onClicked: customTimerDialog.close()
                }
                Button {
                    text: qsTr("Set Timer")
                    variant: Button.Variant.Filled
                    size: Button.Size.Sm
                    onClicked: {
                        const total = root.customHours * 3600 + root.customMinutes * 60 + root.customSeconds
                        if (total > 0)
                            root.controller.setTimerPreset(total, customLabelField.text)
                        customTimerDialog.close()
                    }
                }
            }
        }
    }
}

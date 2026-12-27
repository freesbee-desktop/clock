pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Clock

Item {
    id: root

    required property ClockController controller

    readonly property color greenPillBg: Theme.dark ? Qt.rgba(52 / 255, 211 / 255, 153 / 255, 0.16) : Theme.successSubtle
    readonly property color greenPillFg: Theme.dark ? "#6EE7B7" : "#047857"
    readonly property color amberPillBg: Theme.dark ? Qt.rgba(245 / 255, 196 / 255, 0, 0.18) : Qt.rgba(217 / 255, 119 / 255, 6 / 255, 0.14)
    readonly property color amberPillFg: Theme.dark ? "#FCD34D" : "#B45309"

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 32
        anchors.rightMargin: 32
        anchors.topMargin: 24
        anchors.bottomMargin: 20
        spacing: 18

        // Big monospace stopwatch readout
        Text {
            Layout.alignment: Qt.AlignHCenter
            text: root.controller.stopwatchText
            textFormat: Text.PlainText
            font.family: Theme.fontFamilyMono
            font.pixelSize: 54
            font.weight: Font.Bold
            color: Theme.textPrimary
        }

        // Transport buttons
        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 12

            Button {
                Layout.preferredWidth: 96
                text: qsTr("Reset")
                variant: Button.Variant.Neutral
                size: Button.Size.Md
                enabled: root.controller.stopwatchHasElapsed
                onClicked: root.controller.resetStopwatch()
            }

            Button {
                Layout.preferredWidth: 136
                text: root.controller.stopwatchRunning ? qsTr("Pause") : qsTr("Start")
                variant: Button.Variant.Filled
                size: Button.Size.Md
                onClicked: root.controller.toggleStopwatch()
            }

            Button {
                Layout.preferredWidth: 96
                text: qsTr("Lap")
                variant: Button.Variant.Neutral
                size: Button.Size.Md
                enabled: root.controller.stopwatchHasElapsed
                onClicked: root.controller.lapStopwatch()
            }
        }

        // Laps card
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.radiusLg
            color: Theme.surface
            border.color: Theme.border
            border.width: 1
            clip: true

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 34
                    color: Theme.surface

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 18
                        anchors.rightMargin: 18
                        spacing: 10

                        Text {
                            Layout.minimumWidth: 160
                            Layout.preferredWidth: 160
                            Layout.maximumWidth: 160
                            text: qsTr("Lap")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textDisabled
                        }

                        Text {
                            Layout.fillWidth: true
                            text: qsTr("Split")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textDisabled
                        }

                        Text {
                            Layout.minimumWidth: 100
                            Layout.preferredWidth: 100
                            Layout.maximumWidth: 100
                            horizontalAlignment: Text.AlignRight
                            text: qsTr("Total")
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: Theme.textDisabled
                        }
                    }

                    Divider {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                    }
                }

                ListView {
                    id: lapList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    model: root.controller.stopwatchLaps
                    boundsBehavior: Flickable.StopAtBounds

                    delegate: ColumnLayout {
                        id: lapRow
                        required property var modelData
                        readonly property string tag: String(modelData.tag)

                        width: lapList.width
                        spacing: 0

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 40
                            Layout.leftMargin: 18
                            Layout.rightMargin: 18
                            spacing: 10

                            RowLayout {
                                Layout.minimumWidth: 160
                                Layout.preferredWidth: 160
                                Layout.maximumWidth: 160
                                spacing: 8

                                Text {
                                    text: String(lapRow.modelData.label)
                                    textFormat: Text.PlainText
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 13
                                    color: Theme.textPrimary
                                }

                                Rectangle {
                                    visible: lapRow.tag !== ""
                                    Layout.preferredWidth: tagLbl.implicitWidth + 12
                                    Layout.preferredHeight: 18
                                    radius: 5
                                    color: lapRow.tag === "fastest" ? root.greenPillBg : root.amberPillBg

                                    Text {
                                        id: tagLbl
                                        anchors.centerIn: parent
                                        text: lapRow.tag === "fastest" ? qsTr("Fastest") : qsTr("Slowest")
                                        font.family: Theme.fontFamily
                                        font.pixelSize: 10
                                        font.weight: Font.DemiBold
                                        color: lapRow.tag === "fastest" ? root.greenPillFg : root.amberPillFg
                                    }
                                }

                                Item { Layout.fillWidth: true }
                            }

                            Text {
                                Layout.fillWidth: true
                                text: String(lapRow.modelData.splitText)
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 13
                                color: lapRow.tag === "fastest" ? root.greenPillFg
                                     : lapRow.tag === "slowest" ? root.amberPillFg
                                     : Theme.textPrimary
                            }

                            Text {
                                Layout.minimumWidth: 100
                                Layout.preferredWidth: 100
                                Layout.maximumWidth: 100
                                horizontalAlignment: Text.AlignRight
                                text: String(lapRow.modelData.totalText)
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 13
                                color: Theme.textSecondary
                            }
                        }

                        Divider {
                            Layout.fillWidth: true
                            Layout.leftMargin: 18
                            Layout.rightMargin: 18
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        visible: lapList.count === 0
                        text: qsTr("Press Lap (L) while running to record split times.")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                        color: Theme.textDisabled
                    }
                }
            }
        }
    }
}

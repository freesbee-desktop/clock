pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Clock

Item {
    id: root

    required property ClockController controller

    property string editingAlarmId: ""
    property int formHour: 7
    property int formMinute: 0
    property int formDaysMask: 0x1F

    function openNewAlarmDialog(): void {
        editingAlarmId = ""
        formHour = 7
        formMinute = 0
        formDaysMask = 0x1F
        labelField.text = ""
        alarmDialog.open()
    }

    function openEditAlarmDialog(alarmData: var): void {
        editingAlarmId = String(alarmData.id)
        formHour = Number(alarmData.hour)
        formMinute = Number(alarmData.minute)
        formDaysMask = Number(alarmData.daysMask)
        labelField.text = String(alarmData.label)
        alarmDialog.open()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Empty state
        Item {
            visible: root.controller.alarms.length === 0
            Layout.fillWidth: true
            Layout.fillHeight: true

            ColumnLayout {
                anchors.centerIn: parent
                width: Math.min(parent.width - 48, 380)
                spacing: 10

                Icon {
                    Layout.alignment: Qt.AlignHCenter
                    name: Icons.bell
                    size: 36
                    color: Theme.textDisabled
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: qsTr("No Alarms Set")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textLg
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }

                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: qsTr("Create an alarm to receive a desktop notification and gentle alert while Clock is open.")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                    color: Theme.textSecondary
                }

                Button {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("New Alarm")
                    iconName: Icons.plus
                    variant: Button.Variant.Filled
                    size: Button.Size.Sm
                    onClicked: root.openNewAlarmDialog()
                }
            }
        }

        // Alarm list
        ListView {
            id: alarmList
            visible: root.controller.alarms.length > 0
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            topMargin: 18
            bottomMargin: 16
            spacing: 12
            model: root.controller.alarms
            boundsBehavior: Flickable.StopAtBounds

            delegate: Item {
                id: aCard
                required property var modelData
                readonly property bool enabledFlag: Boolean(modelData.enabled)

                width: alarmList.width
                height: 88

                Rectangle {
                    anchors.fill: parent
                    anchors.leftMargin: 22
                    anchors.rightMargin: 22
                    radius: Theme.radiusLg
                    color: Theme.surface
                    border.color: Theme.border
                    border.width: 1

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 20
                        anchors.rightMargin: 18
                        spacing: 16

                        Text {
                            Layout.minimumWidth: 112
                            Layout.preferredWidth: 112
                            text: String(aCard.modelData.timeText)
                            textFormat: Text.PlainText
                            font.family: Theme.fontFamilyMono
                            font.pixelSize: 28
                            font.weight: Font.Bold
                            color: aCard.enabledFlag ? Theme.textPrimary : Theme.textDisabled
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 3

                            Text {
                                Layout.fillWidth: true
                                text: String(aCard.modelData.label)
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                font.family: Theme.fontFamily
                                font.pixelSize: 14
                                font.weight: Font.DemiBold
                                color: aCard.enabledFlag ? Theme.textPrimary : Theme.textSecondary
                            }

                            Text {
                                Layout.fillWidth: true
                                text: String(aCard.modelData.daysText)
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                font.family: Theme.fontFamily
                                font.pixelSize: 12
                                color: aCard.enabledFlag ? Theme.textSecondary : Theme.textDisabled
                            }
                        }

                        // Edit & Delete icons on hover
                        Row {
                            visible: aHover.hovered
                            spacing: 4

                            Rectangle {
                                width: 28
                                height: 28
                                radius: 6
                                color: edHover.hovered ? Theme.hover : "transparent"

                                Icon {
                                    anchors.centerIn: parent
                                    name: Icons.pencilSimple
                                    size: 14
                                    color: Theme.textSecondary
                                }
                                HoverHandler { id: edHover; cursorShape: Qt.PointingHandCursor }
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: root.openEditAlarmDialog(aCard.modelData)
                                }
                            }

                            Rectangle {
                                width: 28
                                height: 28
                                radius: 6
                                color: delHover.hovered ? Theme.hover : "transparent"

                                Icon {
                                    anchors.centerIn: parent
                                    name: Icons.trash
                                    size: 14
                                    color: Theme.textSecondary
                                }
                                HoverHandler { id: delHover; cursorShape: Qt.PointingHandCursor }
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: root.controller.deleteAlarm(String(aCard.modelData.id))
                                }
                            }
                        }

                        // Pill toggle switch
                        Rectangle {
                            Layout.preferredWidth: 46
                            Layout.preferredHeight: 26
                            radius: 13
                            color: aCard.enabledFlag ? Theme.primary : Theme.surfaceVariant

                            Rectangle {
                                x: aCard.enabledFlag ? parent.width - width - 3 : 3
                                anchors.verticalCenter: parent.verticalCenter
                                width: 20
                                height: 20
                                radius: 10
                                color: aCard.enabledFlag ? (Theme.dark ? "#0F1722" : "#FFFFFF") : Theme.textSecondary
                            }

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.controller.toggleAlarm(String(aCard.modelData.id))
                            }
                        }
                    }

                    HoverHandler { id: aHover }
                }
            }
        }

        // Bottom note
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            color: Theme.background

            Text {
                anchors.left: parent.left
                anchors.leftMargin: 22
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Alarms ring with a desktop notification while Clock is open.")
                font.family: Theme.fontFamily
                font.pixelSize: 11
                color: Theme.textDisabled
            }
        }
    }

    // ---------------------------------------------------------------- New / Edit Alarm Dialog
    Dialog {
        id: alarmDialog
        title: root.editingAlarmId === "" ? qsTr("New Alarm") : qsTr("Edit Alarm")

        ColumnLayout {
            width: parent.width
            spacing: 14

            // Hour & Minute steppers
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 12

                ColumnLayout {
                    spacing: 4
                    Button {
                        Layout.alignment: Qt.AlignHCenter
                        text: "+"
                        variant: Button.Variant.Neutral
                        size: Button.Size.Sm
                        onClicked: root.formHour = (root.formHour + 1) % 24
                    }
                    Text {
                        Layout.alignment: Qt.AlignHCenter
                        text: root.formHour < 10 ? ("0" + root.formHour) : String(root.formHour)
                        font.family: Theme.fontFamilyMono
                        font.pixelSize: 28
                        font.weight: Font.Bold
                        color: Theme.textPrimary
                    }
                    Button {
                        Layout.alignment: Qt.AlignHCenter
                        text: "−"
                        variant: Button.Variant.Neutral
                        size: Button.Size.Sm
                        onClicked: root.formHour = (root.formHour + 23) % 24
                    }
                }

                Text {
                    text: ":"
                    font.family: Theme.fontFamilyMono
                    font.pixelSize: 28
                    font.weight: Font.Bold
                    color: Theme.textSecondary
                }

                ColumnLayout {
                    spacing: 4
                    Button {
                        Layout.alignment: Qt.AlignHCenter
                        text: "+"
                        variant: Button.Variant.Neutral
                        size: Button.Size.Sm
                        onClicked: root.formMinute = (root.formMinute + 1) % 60
                    }
                    Text {
                        Layout.alignment: Qt.AlignHCenter
                        text: root.formMinute < 10 ? ("0" + root.formMinute) : String(root.formMinute)
                        font.family: Theme.fontFamilyMono
                        font.pixelSize: 28
                        font.weight: Font.Bold
                        color: Theme.textPrimary
                    }
                    Button {
                        Layout.alignment: Qt.AlignHCenter
                        text: "−"
                        variant: Button.Variant.Neutral
                        size: Button.Size.Sm
                        onClicked: root.formMinute = (root.formMinute + 59) % 60
                    }
                }
            }

            // Label input
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 34
                radius: Theme.radiusMd
                color: Theme.surface
                border.color: labelField.activeFocus ? Theme.primary : Theme.border
                border.width: 1

                TextInput {
                    id: labelField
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
                        visible: labelField.text.length === 0
                        text: qsTr("Alarm label (e.g. Wake up, Standup)")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                        color: Theme.textDisabled
                    }
                }
            }

            // Repeat day chips
            RowLayout {
                Layout.fillWidth: true
                spacing: 4

                Repeater {
                    model: [
                        { bit: 0, lbl: qsTr("Mon") },
                        { bit: 1, lbl: qsTr("Tue") },
                        { bit: 2, lbl: qsTr("Wed") },
                        { bit: 3, lbl: qsTr("Thu") },
                        { bit: 4, lbl: qsTr("Fri") },
                        { bit: 5, lbl: qsTr("Sat") },
                        { bit: 6, lbl: qsTr("Sun") }
                    ]

                    delegate: Rectangle {
                        id: dayChip
                        required property var modelData
                        readonly property bool on: (root.formDaysMask & (1 << Number(modelData.bit))) !== 0

                        Layout.fillWidth: true
                        Layout.preferredHeight: 30
                        radius: Theme.radiusSm
                        color: on ? Theme.primarySubtle : Theme.surface
                        border.color: on ? Theme.primary : Theme.border
                        border.width: 1

                        Text {
                            anchors.centerIn: parent
                            text: String(dayChip.modelData.lbl)
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            font.weight: Font.DemiBold
                            color: dayChip.on ? Theme.primary : Theme.textSecondary
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.formDaysMask = root.formDaysMask ^ (1 << Number(dayChip.modelData.bit))
                        }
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
                    onClicked: alarmDialog.close()
                }
                Button {
                    text: qsTr("Save")
                    variant: Button.Variant.Filled
                    size: Button.Size.Sm
                    onClicked: {
                        if (root.editingAlarmId === "")
                            root.controller.addAlarm(root.formHour, root.formMinute, labelField.text, root.formDaysMask)
                        else
                            root.controller.updateAlarm(root.editingAlarmId, root.formHour, root.formMinute, labelField.text, root.formDaysMask)
                        alarmDialog.close()
                    }
                }
            }
        }
    }
}

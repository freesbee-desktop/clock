pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Clock

Item {
    id: root

    required property ClockController controller

    signal quitRequested()
    signal aboutRequested()

    property string activeTab: root.controller.initialTab

    readonly property var windowMenus: [
        {
            label: qsTr("File"),
            items: [
                {
                    label: qsTr("Add City…"),
                    shortcut: "Ctrl+N",
                    action: function() {
                        root.activeTab = "world"
                        worldPage.openAddCityDialog()
                    }
                },
                {
                    label: qsTr("New Alarm…"),
                    action: function() {
                        root.activeTab = "alarms"
                        alarmsPage.openNewAlarmDialog()
                    }
                },
                { separator: true },
                {
                    label: qsTr("Quit"),
                    shortcut: "Ctrl+Q",
                    action: function() { root.quitRequested() }
                }
            ]
        },
        {
            label: qsTr("View"),
            items: [
                {
                    label: qsTr("World Clock"),
                    shortcut: "Ctrl+1",
                    action: function() { root.activeTab = "world" }
                },
                {
                    label: qsTr("Alarms"),
                    shortcut: "Ctrl+2",
                    action: function() { root.activeTab = "alarms" }
                },
                {
                    label: qsTr("Stopwatch"),
                    shortcut: "Ctrl+3",
                    action: function() { root.activeTab = "stopwatch" }
                },
                {
                    label: qsTr("Timer"),
                    shortcut: "Ctrl+4",
                    action: function() { root.activeTab = "timer" }
                },
                { separator: true },
                {
                    label: root.controller.use24Hour ? qsTr("12-Hour Format") : qsTr("24-Hour Format"),
                    action: function() { root.controller.use24Hour = !root.controller.use24Hour }
                },
                {
                    label: Theme.dark ? qsTr("Light Mode") : qsTr("Dark Mode"),
                    action: function() { Theme.dark = !Theme.dark }
                }
            ]
        },
        {
            label: qsTr("Help"),
            items: [
                {
                    label: qsTr("About Clock"),
                    action: function() { root.aboutRequested() }
                }
            ]
        }
    ]

    // Keyboard shortcuts
    Shortcut { sequence: "Ctrl+1"; onActivated: root.activeTab = "world" }
    Shortcut { sequence: "Ctrl+2"; onActivated: root.activeTab = "alarms" }
    Shortcut { sequence: "Ctrl+3"; onActivated: root.activeTab = "stopwatch" }
    Shortcut { sequence: "Ctrl+4"; onActivated: root.activeTab = "timer" }
    Shortcut {
        sequence: "Ctrl+N"
        onActivated: {
            if (root.activeTab === "world")
                worldPage.openAddCityDialog()
            else if (root.activeTab === "alarms")
                alarmsPage.openNewAlarmDialog()
            else if (root.activeTab === "timer")
                timerPage.openCustomDialog()
        }
    }
    Shortcut {
        sequence: "Space"
        onActivated: {
            if (root.activeTab === "stopwatch")
                root.controller.toggleStopwatch()
            else if (root.activeTab === "timer")
                root.controller.toggleTimer()
        }
    }
    Shortcut {
        sequence: "L"
        onActivated: {
            if (root.activeTab === "stopwatch")
                root.controller.lapStopwatch()
        }
    }
    Shortcut {
        sequence: "R"
        onActivated: {
            if (root.activeTab === "stopwatch")
                root.controller.resetStopwatch()
            else if (root.activeTab === "timer")
                root.controller.resetTimer()
        }
    }
    Shortcut { sequence: "Ctrl+Q"; onActivated: root.quitRequested() }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ---------------------------------------------------------------- macOS-style Top Segmented Bar
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 54
            color: Theme.panel

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                spacing: 12

                // Balance spacer on the left when there is room
                Item {
                    Layout.fillWidth: true
                    Layout.preferredWidth: actionBtn.visible ? actionBtn.implicitWidth : 0
                    Layout.minimumWidth: 0
                }

                // Segmented tabs (auto-sized to fit localized labels without overlap)
                Rectangle {
                    Layout.preferredWidth: segRow.implicitWidth + 8
                    Layout.preferredHeight: 32
                    radius: Theme.radiusMd
                    color: Theme.background
                    border.color: Theme.border
                    border.width: 1

                    RowLayout {
                        id: segRow
                        anchors.fill: parent
                        anchors.margins: 3
                        spacing: 2

                        Repeater {
                            model: [
                                { id: "world",     label: qsTr("World Clock") },
                                { id: "alarms",    label: qsTr("Alarms") },
                                { id: "stopwatch", label: qsTr("Stopwatch") },
                                { id: "timer",     label: qsTr("Timer") }
                            ]

                            delegate: Rectangle {
                                id: segTab
                                required property var modelData
                                readonly property bool active: root.activeTab === String(modelData.id)

                                Layout.preferredWidth: Math.max(88, segLbl.implicitWidth + 22)
                                Layout.fillHeight: true
                                radius: Theme.radiusSm
                                color: active ? (Theme.dark ? Theme.primarySubtle : Theme.surface)
                                     : segHover.hovered ? Theme.hover : "transparent"
                                border.color: active ? (Theme.dark ? Theme.primary : Theme.border) : "transparent"
                                border.width: active ? 1 : 0

                                Text {
                                    id: segLbl
                                    anchors.centerIn: parent
                                    text: String(segTab.modelData.label)
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 12
                                    font.weight: segTab.active ? Font.DemiBold : Font.Normal
                                    color: segTab.active ? (Theme.dark ? Theme.primary : Theme.textPrimary) : Theme.textSecondary
                                }

                                HoverHandler { id: segHover; cursorShape: Qt.PointingHandCursor }
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: root.activeTab = String(segTab.modelData.id)
                                }
                            }
                        }
                    }
                }

                Item {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                }

                // Right contextual action button
                Button {
                    id: actionBtn
                    visible: root.activeTab === "world" || root.activeTab === "alarms" || root.activeTab === "timer"
                    text: root.activeTab === "world" ? qsTr("Add City")
                        : root.activeTab === "alarms" ? qsTr("New Alarm")
                        : qsTr("Custom…")
                    iconName: root.activeTab === "timer" ? Icons.hourglass : Icons.plus
                    variant: Button.Variant.Neutral
                    size: Button.Size.Sm
                    onClicked: {
                        if (root.activeTab === "world")
                            worldPage.openAddCityDialog()
                        else if (root.activeTab === "alarms")
                            alarmsPage.openNewAlarmDialog()
                        else if (root.activeTab === "timer")
                            timerPage.openCustomDialog()
                    }
                }
            }

            Divider {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
            }
        }

        // ---------------------------------------------------------------- Active Alert Banner
        Rectangle {
            visible: root.controller.alertActive
            Layout.fillWidth: true
            Layout.preferredHeight: 46
            color: Theme.primarySubtle

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 14
                spacing: 10

                Icon {
                    name: Icons.bellRinging
                    size: 16
                    color: Theme.primary
                }

                Text {
                    text: root.controller.alertTitle
                    textFormat: Text.PlainText
                    font.family: Theme.fontFamily
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }

                Text {
                    Layout.fillWidth: true
                    text: root.controller.alertSubtitle
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font.family: Theme.fontFamilyMono
                    font.pixelSize: 12
                    color: Theme.textSecondary
                }

                Button {
                    visible: root.controller.alertCanSnooze
                    text: qsTr("Snooze (+9m)")
                    variant: Button.Variant.Neutral
                    size: Button.Size.Sm
                    onClicked: root.controller.snoozeAlert()
                }

                Button {
                    text: qsTr("Dismiss")
                    variant: Button.Variant.Filled
                    size: Button.Size.Sm
                    onClicked: root.controller.dismissAlert()
                }
            }

            Divider {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
            }
        }

        // ---------------------------------------------------------------- Content Stack
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            WorldClockPage {
                id: worldPage
                anchors.fill: parent
                visible: root.activeTab === "world"
                controller: root.controller
            }

            AlarmsPage {
                id: alarmsPage
                anchors.fill: parent
                visible: root.activeTab === "alarms"
                controller: root.controller
            }

            StopwatchPage {
                id: stopwatchPage
                anchors.fill: parent
                visible: root.activeTab === "stopwatch"
                controller: root.controller
            }

            TimerPage {
                id: timerPage
                anchors.fill: parent
                visible: root.activeTab === "timer"
                controller: root.controller
            }
        }
    }
}

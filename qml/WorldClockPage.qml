pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Clock

Item {
    id: root

    required property ClockController controller

    readonly property color cyanPillBg: Theme.dark ? Qt.rgba(56 / 255, 189 / 255, 248 / 255, 0.16) : Theme.infoSubtle
    readonly property color cyanPillFg: Theme.dark ? "#7DD3FC" : "#0369A1"

    function openAddCityDialog(): void {
        citySearchInput.text = ""
        citySearchResults = root.controller.searchCities("")
        addCityDialog.open()
        Qt.callLater(function() { citySearchInput.forceActiveFocus() })
    }

    property var citySearchResults: []

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: width
            contentHeight: Math.max(height, worldGrid.implicitHeight + 36)
            boundsBehavior: Flickable.StopAtBounds

            GridLayout {
                id: worldGrid
                x: 20
                y: 18
                width: parent.width - 40
                columns: 2
                columnSpacing: 14
                rowSpacing: 14

                Repeater {
                    model: root.controller.worldClocks

                    delegate: Rectangle {
                        id: cityCard
                        required property var modelData
                        required property int index
                        readonly property bool isLocal: Boolean(modelData.isLocal)
                        // What moves with the clock, from worldTimes: the
                        // card itself stays while the time changes.
                        readonly property var live: root.controller.worldTimes[index] ?? ({})

                        Layout.fillWidth: true
                        Layout.preferredHeight: 144
                        radius: Theme.radiusLg
                        color: Theme.surface
                        border.color: (isLocal && Theme.dark) ? Theme.primary : Theme.border
                        border.width: 1

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 16
                            spacing: 14

                            // Minimalist analog mini-clock (daytime light vs nighttime dark face)
                            Canvas {
                                id: miniDial
                                Layout.preferredWidth: 64
                                Layout.preferredHeight: 64
                                Layout.minimumWidth: 64
                                Layout.minimumHeight: 64

                                readonly property int hr: Number(cityCard.live.hour)
                                readonly property int mn: Number(cityCard.live.minute)
                                readonly property bool dayFace: Boolean(cityCard.live.isDaytime)

                                onHrChanged: requestPaint()
                                onMnChanged: requestPaint()
                                onDayFaceChanged: requestPaint()

                                onPaint: {
                                    const ctx = getContext("2d")
                                    const w = width
                                    const h = height
                                    const cx = w / 2
                                    const cy = h / 2
                                    const r = Math.min(w, h) / 2 - 2
                                    ctx.clearRect(0, 0, w, h)

                                    const bg = dayFace ? "#EEF2F7" : "#111C2C"
                                    const ring = dayFace ? "#CBD5E1" : "#334763"
                                    const hand = dayFace ? "#14283D" : "#F1F5F9"
                                    const tick = dayFace ? "#94A3B8" : "#475569"

                                    ctx.beginPath()
                                    ctx.arc(cx, cy, r, 0, Math.PI * 2)
                                    ctx.fillStyle = bg
                                    ctx.fill()
                                    ctx.lineWidth = 1.8
                                    ctx.strokeStyle = ring
                                    ctx.stroke()

                                    // 12 ticks
                                    for (let k = 0; k < 12; ++k) {
                                        const ang = (k * 30 - 90) * Math.PI / 180
                                        const r1 = r - (k % 3 === 0 ? 6 : 3.5)
                                        const r2 = r - 2
                                        ctx.beginPath()
                                        ctx.moveTo(cx + r1 * Math.cos(ang), cy + r1 * Math.sin(ang))
                                        ctx.lineTo(cx + r2 * Math.cos(ang), cy + r2 * Math.sin(ang))
                                        ctx.strokeStyle = tick
                                        ctx.lineWidth = k % 3 === 0 ? 1.8 : 1
                                        ctx.stroke()
                                    }

                                    // Hour hand
                                    const hAng = (((hr % 12) + mn / 60.0) * 30 - 90) * Math.PI / 180
                                    ctx.beginPath()
                                    ctx.moveTo(cx, cy)
                                    ctx.lineTo(cx + r * 0.48 * Math.cos(hAng), cy + r * 0.48 * Math.sin(hAng))
                                    ctx.strokeStyle = hand
                                    ctx.lineWidth = 3
                                    ctx.lineCap = "round"
                                    ctx.stroke()

                                    // Minute hand
                                    const mAng = (mn * 6 - 90) * Math.PI / 180
                                    ctx.beginPath()
                                    ctx.moveTo(cx, cy)
                                    ctx.lineTo(cx + r * 0.72 * Math.cos(mAng), cy + r * 0.72 * Math.sin(mAng))
                                    ctx.strokeStyle = hand
                                    ctx.lineWidth = 2.2
                                    ctx.lineCap = "round"
                                    ctx.stroke()

                                    // Center pivot
                                    ctx.beginPath()
                                    ctx.arc(cx, cy, 3, 0, Math.PI * 2)
                                    ctx.fillStyle = "#F5B700"
                                    ctx.fill()
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                spacing: 2

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 6

                                    Text {
                                        Layout.fillWidth: true
                                        text: String(cityCard.modelData.city)
                                        textFormat: Text.PlainText
                                        elide: Text.ElideRight
                                        font.family: Theme.fontFamily
                                        font.pixelSize: 15
                                        font.weight: Font.Bold
                                        color: Theme.textPrimary
                                    }

                                    // Remove button for non-local cities
                                    Rectangle {
                                        visible: !cityCard.isLocal && cardHover.hovered
                                        Layout.preferredWidth: 22
                                        Layout.preferredHeight: 22
                                        radius: 6
                                        color: rmHover.hovered ? Theme.hover : "transparent"

                                        Icon {
                                            anchors.centerIn: parent
                                            name: Icons.x
                                            size: 12
                                            color: Theme.textSecondary
                                        }

                                        HoverHandler { id: rmHover; cursorShape: Qt.PointingHandCursor }
                                        MouseArea {
                                            anchors.fill: parent
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: root.controller.removeCity(String(cityCard.modelData.id))
                                        }
                                    }
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: String(cityCard.live.subtitle)
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 11
                                    color: Theme.textSecondary
                                }

                                Text {
                                    Layout.fillWidth: true
                                    Layout.topMargin: 2
                                    text: String(cityCard.live.timeText)
                                    textFormat: Text.PlainText
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 26
                                    font.weight: Font.Bold
                                    color: (cityCard.isLocal && Theme.dark) ? Theme.primary : Theme.textPrimary
                                }

                                Item { Layout.fillHeight: true }

                                Rectangle {
                                    Layout.preferredWidth: offLbl.implicitWidth + 14
                                    Layout.preferredHeight: 20
                                    radius: 5
                                    color: cityCard.isLocal ? root.cyanPillBg : Theme.panel

                                    Text {
                                        id: offLbl
                                        anchors.centerIn: parent
                                        text: String(cityCard.live.offsetText)
                                        textFormat: Text.PlainText
                                        font.family: Theme.fontFamily
                                        font.pixelSize: 10
                                        font.weight: Font.DemiBold
                                        color: cityCard.isLocal ? root.cyanPillFg : Theme.textSecondary
                                    }
                                }
                            }
                        }

                        HoverHandler { id: cardHover }
                    }
                }
            }
        }

        // Bottom info & 24h toggle bar
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            color: Theme.background

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 20
                anchors.rightMargin: 20

                Text {
                    text: root.controller.use24Hour
                        ? qsTr("Offline IANA time zones · 24-hour format")
                        : qsTr("Offline IANA time zones · 12-hour format")
                    font.family: Theme.fontFamily
                    font.pixelSize: 11
                    color: Theme.textDisabled
                }

                Item { Layout.fillWidth: true }

                Button {
                    text: root.controller.use24Hour ? qsTr("Switch to 12h") : qsTr("Switch to 24h")
                    variant: Button.Variant.Ghost
                    size: Button.Size.Sm
                    onClicked: root.controller.use24Hour = !root.controller.use24Hour
                }
            }
        }
    }

    // ---------------------------------------------------------------- Add City Dialog
    Dialog {
        id: addCityDialog
        title: qsTr("Add City")

        ColumnLayout {
            width: parent.width
            spacing: 10

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 34
                radius: Theme.radiusMd
                color: Theme.surface
                border.color: citySearchInput.activeFocus ? Theme.primary : Theme.border
                border.width: 1

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    spacing: 6

                    Icon {
                        name: Icons.magnifyingGlass
                        size: 14
                        color: Theme.textDisabled
                    }

                    TextInput {
                        id: citySearchInput
                        Layout.fillWidth: true
                        color: Theme.textPrimary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                        clip: true
                        selectByMouse: true
                        onTextChanged: root.citySearchResults = root.controller.searchCities(text)

                        Text {
                            anchors.fill: parent
                            verticalAlignment: Text.AlignVCenter
                            visible: citySearchInput.text.length === 0
                            text: qsTr("Search city, country, or time zone…")
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textSm
                            color: Theme.textDisabled
                        }
                    }
                }
            }

            ListView {
                id: cityResultList
                Layout.fillWidth: true
                Layout.preferredHeight: 240
                clip: true
                model: root.citySearchResults
                boundsBehavior: Flickable.StopAtBounds

                delegate: Item {
                    id: resRow
                    required property var modelData
                    width: cityResultList.width
                    height: 44

                    Rectangle {
                        anchors.fill: parent
                        anchors.topMargin: 1
                        anchors.bottomMargin: 1
                        radius: Theme.radiusSm
                        color: resHover.hovered ? Theme.hover : "transparent"
                    }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        spacing: 10

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 1

                            Text {
                                Layout.fillWidth: true
                                text: String(resRow.modelData.city)
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                font.family: Theme.fontFamily
                                font.pixelSize: 13
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                            }
                            Text {
                                Layout.fillWidth: true
                                text: String(resRow.modelData.country) + " · " + String(resRow.modelData.timeZoneId)
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                font.family: Theme.fontFamily
                                font.pixelSize: 11
                                color: Theme.textDisabled
                            }
                        }

                        Text {
                            text: String(resRow.modelData.timeText)
                            textFormat: Text.PlainText
                            font.family: Theme.fontFamilyMono
                            font.pixelSize: 13
                            color: Theme.textSecondary
                        }
                    }

                    HoverHandler { id: resHover; cursorShape: Qt.PointingHandCursor }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            root.controller.addCity(
                                String(resRow.modelData.timeZoneId),
                                String(resRow.modelData.city),
                                String(resRow.modelData.country)
                            )
                            addCityDialog.close()
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                Button {
                    text: qsTr("Close")
                    variant: Button.Variant.Neutral
                    size: Button.Size.Sm
                    onClicked: addCityDialog.close()
                }
            }
        }
    }
}

pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI
import Freesbee.Clock

FreesbeeWindow {
    id: win

    required property ClockController controller

    width: 760
    height: 520
    minimumWidth: 680
    minimumHeight: 460
    visible: true
    title: qsTr("Clock")
    appName: qsTr("Clock")
    helpPage: "clock"

    Component.onCompleted: {
        if (win.controller.startDark)
            Theme.dark = true
    }

    ClockView {
        id: view
        anchors.fill: parent
        controller: win.controller
        onQuitRequested: Qt.quit()
        onAboutRequested: aboutDialog.open()
    }

    menus: view.windowMenus

    AboutDialog {
        id: aboutDialog
        controller: win.controller
    }
}

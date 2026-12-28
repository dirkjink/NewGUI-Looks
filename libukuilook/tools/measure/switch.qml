// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

// UKUI's switches, off, on and both disabled, saved as a picture. They exist
// only in its Qt Quick style.
import QtQuick
import QtQuick.Window
import org.ukui.qqc2style.private as Ukui

Window {
    id: window

    readonly property bool dark: Qt.application.arguments.indexOf("dark") >= 0

    width: 400
    height: 60
    visible: true

    Rectangle {
        id: area

        anchors.fill: parent
        color: window.dark ? "#2E2E2E" : "#F6F6F6"

        Row {
            x: 10
            y: 10
            spacing: 20

            Ukui.Switch { checked: false }
            Ukui.Switch { checked: true }
            Ukui.Switch { enabled: false }
            Ukui.Switch { enabled: false; checked: true }
        }
    }

    // after the animation of the first frames
    Timer {
        interval: 1500
        running: true
        onTriggered: area.grabToImage(result => {
            result.saveToFile("/out/switch-" + (window.dark ? "dark" : "light") + ".png")
            Qt.quit()
        })
    }
}

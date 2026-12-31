import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import "playlistparser.js" as Parser

ApplicationWindow {
    id: window

    required property QtObject controller
    property int currentTrack: -1
    property string inputError: ""
    readonly property bool canControl: !controller.busy && !controller.scanning && controller.device !== ""
    readonly property color ink: "#202531"
    readonly property color muted: "#526075"
    readonly property color edge: "#d8dfe8"
    readonly property color accent: "#3454aa"

    title: qsTr("LCast")
    width: 820
    height: 610
    minimumWidth: 620
    minimumHeight: 510
    visible: true
    color: "#f2f5f9"

    palette.windowText: ink
    palette.text: ink
    palette.buttonText: ink
    palette.window: color
    palette.base: "white"
    palette.button: "#e9edf4"
    palette.highlight: accent
    palette.highlightedText: "white"

    function acceptBrowserStream(url) {
        address.text = url
        inputError = ""
        showNormal()
        raise()
        requestActivate()
        address.forceActiveFocus()
        return address.text === url
    }

    function enqueue(sources) {
        const previousCount = queue.count
        for (const raw of sources) {
            const input = Parser.mediaUrlForCasting(String(raw))
            for (const source of controller.inputs(input)) {
                if (Parser.classifyMediaUrl(source) === "playlist") {
                    const parsed = Parser.parseM3U(controller.playlistText(source))
                    if (parsed.kind === "playlist") {
                        for (const entry of parsed.entries) {
                            const url = controller.playlistEntry(source, entry.url)
                            if (url)
                                queue.append({ source: url, label: entry.title, runtime: entry.duration })
                        }
                    }
                    continue
                }
                queue.append({ source: source, label: Parser.baseName(source), runtime: "" })
            }
        }
        inputError = previousCount === queue.count
            ? qsTr("Choose a media file, folder, M3U playlist or HTTP(S) link.") : ""
        if (previousCount === 0 && queue.count > 0)
            tracks.currentIndex = 0
        return queue.count > previousCount
    }

    function playTrack(index) {
        if (index >= 0 && index < queue.count && controller.cast(queue.get(index).source)) {
            currentTrack = index
            tracks.currentIndex = index
            inputError = ""
        }
    }

    ListModel { id: queue }

    Connections {
        target: window.controller
        function onTrackFinished() { window.playTrack(window.currentTrack + 1) }
    }

    FileDialog {
        id: files
        title: qsTr("Add media files")
        fileMode: FileDialog.OpenFiles
        onAccepted: window.enqueue(selectedFiles)
    }

    FolderDialog {
        id: folder
        title: qsTr("Add a media folder")
        onAccepted: window.enqueue([selectedFolder])
    }

    Dialog {
        id: diagnostic
        title: qsTr("Connection check")
        width: Math.min(window.width - 48, 560)
        height: Math.min(window.height - 48, 300)
        anchors.centerIn: parent
        modal: true
        standardButtons: Dialog.Close
        contentItem: ScrollView {
            TextArea {
                readOnly: true
                selectByMouse: true
                wrapMode: Text.Wrap
                text: window.controller.diagnostic
            }
        }
    }

    component ActionButton: Button {
        id: action
        property bool primary: false
        implicitHeight: 36
        leftPadding: 13
        rightPadding: 13
        background: Rectangle {
            radius: 7
            color: !action.enabled ? "#ebeff4" : action.primary
                ? (action.down ? "#253f89" : window.accent)
                : (action.down || action.hovered ? "#e1e8f4" : "white")
            border.color: action.visualFocus ? window.accent : action.primary ? color : window.edge
            border.width: action.visualFocus ? 2 : 1
        }
        contentItem: Label {
            text: action.text
            color: !action.enabled ? window.muted : action.primary ? "white" : window.ink
            font.weight: action.primary ? Font.DemiBold : Font.Normal
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Image {
                source: "qrc:/lcast.png"
                Layout.preferredWidth: 38
                Layout.preferredHeight: 38
                fillMode: Image.PreserveAspectFit
            }
            Label {
                text: qsTr("LCast")
                font.pixelSize: 26
                font.weight: Font.DemiBold
                color: window.ink
                Layout.fillWidth: true
            }
            ComboBox {
                id: receivers
                Layout.preferredWidth: Math.min(window.width * 0.30, 230)
                Accessible.name: qsTr("Chromecast")
                model: window.controller.devices
                currentIndex: window.controller.devices.indexOf(window.controller.device)
                displayText: currentIndex < 0 ? qsTr("Choose a Chromecast") : currentText
                enabled: !window.controller.busy && !window.controller.scanning && count > 0
                onActivated: window.controller.device = currentText
            }
            ActionButton {
                text: qsTr("Scan")
                enabled: !window.controller.scanning && !window.controller.busy
                onClicked: window.controller.scan(false)
            }
            ActionButton {
                text: qsTr("Check connection")
                enabled: !window.controller.busy && !window.controller.scanning
                onClicked: {
                    diagnostic.open()
                    window.controller.scan(true)
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            TextField {
                id: address
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                placeholderText: qsTr("Paste a YouTube or media link")
                Accessible.name: qsTr("Media link")
                function submit() {
                    if (window.enqueue([text]))
                        clear()
                }
                onAccepted: submit()
            }
            ActionButton {
                text: qsTr("Add link")
                enabled: address.text.trim().length > 0
                onClicked: address.submit()
            }
            ActionButton {
                text: qsTr("Add files…")
                onClicked: files.open()
            }
            ActionButton {
                text: qsTr("Add folder…")
                onClicked: folder.open()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "white"
            border.color: drop.containsDrag ? window.accent : window.edge
            radius: 10

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 13
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: qsTr("Queue")
                        font.pixelSize: 17
                        font.weight: Font.DemiBold
                        Layout.fillWidth: true
                    }
                    ActionButton {
                        text: qsTr("Remove")
                        enabled: tracks.currentIndex >= 0 && tracks.currentIndex < queue.count
                            && !window.controller.busy
                        onClicked: {
                            const index = tracks.currentIndex
                            if (index === window.currentTrack)
                                window.currentTrack = -1
                            else if (index < window.currentTrack)
                                window.currentTrack--
                            queue.remove(index)
                        }
                    }
                }

                ListView {
                    id: tracks
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    model: queue
                    clip: true
                    spacing: 2
                    ScrollBar.vertical: ScrollBar {}
                    Keys.onReturnPressed: window.playTrack(currentIndex)

                    delegate: ItemDelegate {
                        id: track
                        required property int index
                        required property string label
                        required property string runtime
                        width: tracks.width - 10
                        height: 42
                        highlighted: ListView.isCurrentItem
                        background: Rectangle {
                            radius: 6
                            color: track.highlighted ? "#e7eefb" : track.hovered ? "#f2f5fa" : "white"
                        }
                        contentItem: RowLayout {
                            Label {
                                text: track.label
                                color: track.index === window.currentTrack ? window.accent : window.ink
                                font.weight: track.index === window.currentTrack ? Font.DemiBold : Font.Normal
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            Label {
                                text: track.runtime
                                color: window.muted
                                visible: text.length > 0
                            }
                        }
                        onClicked: tracks.currentIndex = index
                        onDoubleClicked: window.playTrack(index)
                    }

                    Label {
                        anchors.centerIn: parent
                        text: qsTr("Drop files, folders or links here")
                        color: window.muted
                        visible: queue.count === 0
                    }
                }
            }
            DropArea {
                id: drop
                anchors.fill: parent
                onDropped: function(event) {
                    if (window.enqueue(event.hasUrls ? event.urls : [event.text]))
                        event.acceptProposedAction()
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            ActionButton {
                text: qsTr("Play selection")
                primary: true
                enabled: tracks.currentIndex >= 0 && window.canControl
                onClicked: window.playTrack(tracks.currentIndex)
            }
            ActionButton {
                text: window.controller.state === "PAUSED" ? qsTr("Resume") : qsTr("Pause")
                enabled: ["PLAYING", "PAUSED", "BUFFERING"].includes(window.controller.state) && window.canControl
                onClicked: window.controller.togglePause()
            }
            ActionButton {
                text: qsTr("Stop")
                enabled: window.canControl
                onClicked: window.controller.stop()
            }
            ActionButton {
                text: qsTr("Next")
                enabled: window.currentTrack >= 0 && window.currentTrack + 1 < queue.count
                    && window.canControl
                onClicked: window.playTrack(window.currentTrack + 1)
            }
            Item { Layout.fillWidth: true }
            Label { text: qsTr("Volume") }
            Slider {
                id: volume
                property real requestedValue: 0
                Layout.preferredWidth: 88
                from: 0
                to: 100
                stepSize: 1
                enabled: window.controller.volume >= 0 && (window.canControl || pressed)
                Accessible.name: qsTr("Volume")
                Binding on value {
                    when: !volume.pressed
                    value: Math.max(0, window.controller.volume)
                    restoreMode: Binding.RestoreNone
                }
                onMoved: requestedValue = value
                onPressedChanged: {
                    if (pressed)
                        requestedValue = value
                    else if (enabled && requestedValue !== window.controller.volume)
                        window.controller.setVolume(requestedValue)
                }
                Keys.onLeftPressed: window.controller.setVolume(value - 5)
                Keys.onRightPressed: window.controller.setVolume(value + 5)
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 9
            Label { text: Parser.formatDuration(progress.value); color: window.muted }
            Slider {
                id: progress
                property real requestedValue: 0
                Layout.fillWidth: true
                to: Math.max(1, window.controller.duration)
                stepSize: 1
                enabled: window.controller.duration > 0 && (window.canControl || pressed)
                Accessible.name: qsTr("Playback position")
                Binding on value {
                    when: !progress.pressed
                    value: window.controller.position
                    restoreMode: Binding.RestoreNone
                }
                onMoved: requestedValue = value
                onPressedChanged: {
                    if (pressed)
                        requestedValue = value
                    else if (enabled && Math.abs(requestedValue - window.controller.position) >= 1)
                        window.controller.seek(requestedValue)
                }
                Keys.onLeftPressed: window.controller.seek(value - 5)
                Keys.onRightPressed: window.controller.seek(value + 5)
            }
            Label {
                text: window.controller.duration > 0 ? Parser.formatDuration(window.controller.duration) : "—"
                color: window.muted
            }
        }

        Label {
            Layout.fillWidth: true
            color: window.muted
            text: window.inputError || window.controller.message || window.controller.discovery
            wrapMode: Text.Wrap
        }
    }

    Component.onCompleted: controller.scan(false)
}

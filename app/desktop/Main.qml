import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    visible: true
    width: 1280
    height: 820
    minimumWidth: 960
    minimumHeight: 640
    title: "GRUG Chat"
    color: "#10131a"

    property color backgroundColor: "#10131a"
    property color panelColor: "#171b24"
    property color cardColor: "#1c222d"
    property color borderColor: "#2a313c"
    property color textColor: "#f1f4f2"
    property color mutedColor: "#909ba5"
    property color accentColor: "#b9e769"

    function sendDraft(text) {
        if (!chat.ready || chat.busy || text.trim().length === 0)
            return
        chat.sendMessage(text)
        composer.clear()
    }

    Rectangle {
        anchors.fill: parent
        color: window.backgroundColor

        RowLayout {
            anchors.fill: parent
            spacing: 0

            Rectangle {
                Layout.preferredWidth: 250
                Layout.fillHeight: true
                color: window.panelColor

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 18

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 11
                        Rectangle {
                            Layout.preferredWidth: 38
                            Layout.preferredHeight: 38
                            radius: 13
                            color: window.accentColor
                            Text {
                                anchors.centerIn: parent
                                text: "G"
                                color: "#18210d"
                                font.pixelSize: 21
                                font.bold: true
                            }
                        }
                        ColumnLayout {
                            spacing: 1
                            Text {
                                text: "GRUG"
                                color: window.textColor
                                font.pixelSize: 17
                                font.bold: true
                                font.letterSpacing: 1.2
                            }
                            Text {
                                text: "YOUR LOCAL SIDEKICK"
                                color: window.mutedColor
                                font.pixelSize: 9
                                font.letterSpacing: 1.1
                            }
                        }
                        Item { Layout.fillWidth: true }
                    }

                    Button {
                        id: newChatButton
                        Layout.fillWidth: true
                        implicitHeight: 44
                        onClicked: chat.newChat()
                        background: Rectangle {
                            radius: 13
                            color: newChatButton.down ? "#303846" : "#242b36"
                            border.color: window.borderColor
                        }
                        contentItem: RowLayout {
                            spacing: 10
                            Text { text: "+"; color: window.accentColor; font.pixelSize: 22; Layout.leftMargin: 12 }
                            Text { text: "New chat"; color: window.textColor; font.pixelSize: 13; font.weight: Font.DemiBold }
                            Item { Layout.fillWidth: true }
                        }
                    }

                    Text {
                        Layout.topMargin: 10
                        text: "YOUR SPACE"
                        color: "#77828d"
                        font.pixelSize: 10
                        font.bold: true
                        font.letterSpacing: 1.3
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 42
                        radius: 12
                        color: "#212933"
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            spacing: 9
                            Rectangle { Layout.preferredWidth: 7; Layout.preferredHeight: 7; radius: 4; color: window.accentColor }
                            Text { text: "Local conversation"; color: window.textColor; font.pixelSize: 12 }
                            Item { Layout.fillWidth: true }
                        }
                    }

                    Item { Layout.fillHeight: true }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 100
                        radius: 16
                        color: "#1c2425"
                        border.color: "#34423a"
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 13
                            spacing: 7
                            RowLayout {
                                spacing: 7
                                Rectangle { Layout.preferredWidth: 7; Layout.preferredHeight: 7; radius: 4; color: chat.ready ? window.accentColor : "#e6b86b" }
                                Text { text: chat.ready ? "ON YOUR DEVICE" : "STARTING GRUG"; color: window.textColor; font.pixelSize: 10; font.bold: true; font.letterSpacing: 0.8 }
                            }
                            Text {
                                Layout.fillWidth: true
                                text: chat.status
                                color: "#9aa59f"
                                font.pixelSize: 10
                                wrapMode: Text.Wrap
                                maximumLineCount: 3
                            }
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        text: "Private by default. Your chats stay on this computer."
                        color: "#75808b"
                        font.pixelSize: 10
                        wrapMode: Text.Wrap
                        lineHeight: 1.2
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: window.backgroundColor

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 72
                        color: window.backgroundColor
                        border.color: window.borderColor
                        border.width: 1
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 30
                            anchors.rightMargin: 30
                            Text {
                                text: "Chat"
                                color: window.textColor
                                font.pixelSize: 18
                                font.weight: Font.DemiBold
                            }
                            Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: 19; color: window.borderColor }
                            Text { text: "A little local thinking space"; color: window.mutedColor; font.pixelSize: 12 }
                            Item { Layout.fillWidth: true }
                            Button {
                                text: "Save a memory"
                                onClicked: memoryDialog.open()
                                contentItem: Text { text: "Save a memory"; color: window.accentColor; font.pixelSize: 11; font.weight: Font.DemiBold; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                                background: Rectangle { radius: 11; color: "#20272b"; border.color: "#36413a" }
                            }
                        }
                    }

                    Item {
                        id: conversationArea
                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        ListView {
                            id: messagesView
                            anchors.fill: parent
                            anchors.leftMargin: 30
                            anchors.rightMargin: 30
                            anchors.topMargin: 20
                            anchors.bottomMargin: 10
                            clip: true
                            spacing: 5
                            model: chat.messages
                            delegate: Item {
                                id: messageItem
                                required property var modelData
                                width: messagesView.width
                                height: modelData.role === "notice" ? 38 : bubble.height + 14

                                Rectangle {
                                    id: bubble
                                    visible: modelData.role !== "notice"
                                    width: Math.min(messageText.implicitWidth + 30, messagesView.width * 0.78)
                                    height: messageText.implicitHeight + 25
                                    radius: 17
                                    color: modelData.role === "user" ? "#283329" : (modelData.role === "error" ? "#382526" : "#1b212b")
                                    border.color: modelData.role === "user" ? "#42503e" : window.borderColor
                                    anchors.top: parent.top
                                    anchors.right: modelData.role === "user" ? parent.right : undefined
                                    anchors.left: modelData.role === "user" ? undefined : parent.left

                                    Text {
                                        id: messageText
                                        anchors.fill: parent
                                        anchors.margins: 14
                                        text: modelData.text
                                        color: window.textColor
                                        font.pixelSize: 14
                                        lineHeight: 1.28
                                        wrapMode: Text.Wrap
                                        textFormat: Text.PlainText
                                    }
                                }
                                Text {
                                    visible: modelData.role === "notice"
                                    anchors.centerIn: parent
                                    text: modelData.text
                                    color: window.mutedColor
                                    font.pixelSize: 11
                                }
                            }
                            onCountChanged: Qt.callLater(() => positionViewAtEnd())
                            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                        }

                        ColumnLayout {
                            anchors.centerIn: parent
                            width: Math.min(parent.width - 80, 620)
                            spacing: 16
                            visible: chat.messages.length === 0

                            Rectangle {
                                Layout.alignment: Qt.AlignHCenter
                                Layout.preferredWidth: 60
                                Layout.preferredHeight: 60
                                radius: 22
                                color: "#25302a"
                                border.color: "#405043"
                                Text { anchors.centerIn: parent; text: "G"; color: window.accentColor; font.pixelSize: 31; font.bold: true }
                            }
                            Text {
                                Layout.fillWidth: true
                                text: "Hey. I'm GRUG."
                                color: window.textColor
                                font.pixelSize: 28
                                font.weight: Font.DemiBold
                                horizontalAlignment: Text.AlignHCenter
                            }
                            Text {
                                Layout.fillWidth: true
                                text: "A local helper for ideas, questions, and the occasional knotty problem. What's on your mind?"
                                color: window.mutedColor
                                font.pixelSize: 14
                                wrapMode: Text.Wrap
                                horizontalAlignment: Text.AlignHCenter
                            }
                            Flow {
                                Layout.fillWidth: true
                                Layout.topMargin: 7
                                spacing: 9
                                Repeater {
                                    model: ["Help me untangle an idea", "Explain something simply", "Let's solve a problem"]
                                    delegate: Button {
                                        required property string modelData
                                        text: modelData
                                        onClicked: sendDraft(modelData)
                                        contentItem: Text { text: modelData; color: "#c2cbd0"; font.pixelSize: 11; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; leftPadding: 11; rightPadding: 11 }
                                        background: Rectangle { radius: 16; color: "#1b2129"; border.color: window.borderColor }
                                    }
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.preferredWidth: Math.min(parent.width - 60, 780)
                        Layout.preferredHeight: 22
                        visible: chat.busy
                        spacing: 8
                        BusyIndicator { running: chat.busy; Layout.preferredWidth: 18; Layout.preferredHeight: 18 }
                        Text { text: "GRUG's thinking…"; color: window.mutedColor; font.pixelSize: 11 }
                        Item { Layout.fillWidth: true }
                    }

                    Rectangle {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.preferredWidth: Math.min(parent.width - 60, 780)
                        Layout.preferredHeight: Math.max(68, composer.implicitHeight + 28)
                        Layout.bottomMargin: 9
                        radius: 21
                        color: "#1a2029"
                        border.color: composer.activeFocus ? "#688449" : "#303844"

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 17
                            anchors.rightMargin: 10
                            anchors.topMargin: 8
                            anchors.bottomMargin: 8
                            spacing: 9

                            TextArea {
                                id: composer
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                Layout.maximumHeight: 120
                                enabled: chat.ready && !chat.busy
                                placeholderText: chat.ready ? "Message GRUG…" : "GRUG is waking up…"
                                placeholderTextColor: "#78838d"
                                color: window.textColor
                                font.pixelSize: 14
                                wrapMode: TextEdit.Wrap
                                selectByMouse: true
                                background: Item {}
                                Keys.onReturnPressed: function(event) {
                                    if ((event.modifiers & Qt.ShiftModifier) === 0) {
                                        sendDraft(composer.text)
                                        event.accepted = true
                                    }
                                }
                            }

                            Button {
                                id: sendButton
                                enabled: chat.ready && !chat.busy && composer.text.trim().length > 0
                                Layout.preferredWidth: 44
                                Layout.preferredHeight: 44
                                onClicked: sendDraft(composer.text)
                                background: Rectangle {
                                    radius: 15
                                    color: sendButton.enabled ? (sendButton.down ? "#a7d35e" : window.accentColor) : "#39413b"
                                }
                                contentItem: Text {
                                    text: "↑"
                                    color: sendButton.enabled ? "#18210d" : "#899188"
                                    font.pixelSize: 25
                                    font.bold: true
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }
                    }

                    Text {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.bottomMargin: 14
                        text: "GRUG is a small local model, so it can get things wrong. Saved memories are always your choice."
                        color: "#69747d"
                        font.pixelSize: 10
                    }
                }
            }
        }
    }

    Dialog {
        id: memoryDialog
        title: "Save a memory"
        modal: true
        anchors.centerIn: parent
        width: 430
        standardButtons: Dialog.Cancel
        background: Rectangle { color: window.panelColor; radius: 18; border.color: window.borderColor }
        contentItem: ColumnLayout {
            spacing: 12
            Label { text: "Keep a useful fact for future conversations. GRUG never saves ordinary chats automatically."; color: window.mutedColor; wrapMode: Text.Wrap; Layout.fillWidth: true }
            ComboBox { id: memoryCategory; Layout.fillWidth: true; model: ["semantic", "episodic", "procedural", "training"] }
            TextArea {
                id: memoryText
                Layout.fillWidth: true
                Layout.preferredHeight: 100
                placeholderText: "What should GRUG remember?"
                color: window.textColor
                wrapMode: TextEdit.Wrap
                background: Rectangle { color: "#121720"; radius: 10; border.color: window.borderColor }
            }
            Button {
                id: saveMemoryButton
                Layout.alignment: Qt.AlignRight
                text: "Save memory"
                enabled: memoryText.text.trim().length > 0 && chat.ready
                onClicked: {
                    chat.saveMemory(memoryCategory.currentText, memoryText.text)
                    memoryText.clear()
                    memoryDialog.close()
                }
                background: Rectangle { color: parent.enabled ? window.accentColor : "#39413b"; radius: 10 }
                contentItem: Text { text: "Save memory"; color: "#18210d"; font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; padding: 12 }
            }
        }
    }
}

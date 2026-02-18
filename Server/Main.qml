import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root
    width: 1000
    height: 700
    visible: true
    title: qsTr("Telemetry Server")

    header: ToolBar {
        RowLayout {
            anchors.fill: parent
            spacing: 10

            Button {
                text: "Start Server"
                onClicked: server.startListen(12345)
            }

            Button {
                text: "Stop Server"
                onClicked: server.stopListen()
            }

            Button {
                text: "Start Clients"
                onClicked: server.sendStartToAll()
            }

            Button {
                text: "Stop Clients"
                onClicked: server.sendStopToAll()
            }

            Button {
                text: "Settings"
                onClicked: settingsDialog.open()
            }

            Item {  Layout.fillWidth: true }

            Label {
                text: "Clients: " + clientModel.clientsCount
                Layout.alignment: Qt.AlignRight
            }
        }
    }

    Dialog {
            id: settingsDialog
            title: "Thresholds"
            modal: true
            standardButtons: Dialog.Ok | Dialog.Cancel

            // дефолты (можешь поменять)
            property double cpuVal: 80
            property double latVal: 150
            property double lossVal: 0.010

            contentItem: ColumnLayout {
                width: 380
                spacing: 10

                GroupBox {
                    title: "Critical thresholds"
                    Layout.fillWidth: true

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            Label { text: "CPU usage crit (%)"; Layout.preferredWidth: 190 }
                            TextField {
                                id: cpuField
                                Layout.fillWidth: true
                                text: settingsDialog.cpuVal.toString()
                                inputMethodHints: Qt.ImhFormattedNumbersOnly
                                placeholderText: "например 85"
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            Label { text: "Latency crit (ms)"; Layout.preferredWidth: 190 }
                            TextField {
                                id: latField
                                Layout.fillWidth: true
                                text: settingsDialog.latVal.toString()
                                inputMethodHints: Qt.ImhFormattedNumbersOnly
                                placeholderText: "например 120.5"
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            Label { text: "Packet loss crit (0..1)"; Layout.preferredWidth: 190 }
                            TextField {
                                id: lossField
                                Layout.fillWidth: true
                                text: settingsDialog.lossVal.toString()
                                inputMethodHints: Qt.ImhFormattedNumbersOnly
                                placeholderText: "например 0.01 = 1%"
                            }
                        }
                    }
                }

                Label {
                    text: "Подсказка: loss 0.01 = 1%"
                    opacity: 0.7
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }

            onAccepted: {
                const cpu = Number(cpuField.text)
                const lat = Number(latField.text)
                const loss = Number(lossField.text)

                if (isNaN(cpu) || isNaN(lat) || isNaN(loss)) {
                    settingsDialog.open()
                    return
                }

                if (cpu < 0 || cpu > 100 || lat < 0 || loss < 0 || loss > 1) {
                    settingsDialog.open()
                    return
                }

                server.setThresholds(cpu, lat, loss)

                settingsDialog.cpuVal = cpu
                settingsDialog.latVal = lat
                settingsDialog.lossVal = loss
            }
        }

    SplitView {
        anchors.fill: parent
        orientation: Qt.Vertical

        SplitView {
            orientation: Qt.Horizontal
            SplitView.fillWidth: true
            SplitView.fillHeight: true

            TableView {
                id: clientsTable
                clip: true
                SplitView.preferredWidth: 320
                SplitView.fillHeight: true

                model: clientModel

                columnWidthProvider: function (column) {
                    if (column === 0) return 140
                    if (column === 1) return 140
                    if (column === 2) return 100
                    return 120
                }

                rowHeightProvider: function (row) { return 30 }

                delegate: Rectangle {
                    implicitWidth: 100
                    implicitHeight: 30
                    border.color: "#2d2d2d"
                    color: (row % 2 === 0) ? "#1f1f1f" : "#242424"

                    Text {
                        anchors.fill: parent
                        anchors.margins: 8
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                        text: display
                        color: "white"
                    }
                }

            }

            TableView {
                id: dataTable
                SplitView.fillWidth: true
                SplitView.fillHeight: true
                clip: true
                model: dataModel

                columnWidthProvider: function (column) {
                    if (column === 0) return 140
                    if (column === 1) return 140
                    if (column === 2) return 520
                    if (column === 3) return 190
                    return 120
                }

                rowHeightProvider: function (row) { return 30 }

                delegate: Rectangle {
                    implicitWidth: 100
                    implicitHeight: 30
                    border.color: "#2d2d2d"
                    color: (row % 2 === 0) ? "#1f1f1f" : "#242424"

                    Text {
                        anchors.fill: parent
                        anchors.margins: 8
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                        text: display
                        color: "white"
                    }
                }

                function scrollToBottom() {
                    if (rows > 0) {
                        positionViewAtRow(rows - 1, TableView.AlignBottom)
                    }
                }

                Connections {
                    target: dataModel

                    function onRowsInserted() {
                        dataTable.scrollToBottom()
                    }

                    function onModelReset() {
                        dataTable.scrollToBottom()
                    }

                    function onLayoutChanged() {
                        dataTable.scrollToBottom()
                    }
                }
            }
        }

        ScrollView {
            id: logScroll
            SplitView.preferredHeight: 160
            clip: true

            TextArea {
                id: logView
                readOnly: true
                wrapMode: TextArea.Wrap
                text: logModel.text
                width: logScroll.availableWidth
                implicitHeight: contentHeight

                onTextChanged: Qt.callLater(function () {
                    var f = logScroll.contentItem
                    if (!f) return
                    f.contentY = Math.max(0, f.contentHeight - f.height)
                })
            }
        }

    }
}

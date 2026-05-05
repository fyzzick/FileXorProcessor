import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

Window {
    width: 300
    height: 550
    visible: true
    title: qsTr("XOR")

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 15
        spacing: 10

        // INPUT DIR
        RowLayout {
            spacing: 5

            TextField {
                id: inputDir
                Layout.fillWidth: true
            }

            Button {
                id: browseInput
                text: "Select input directory"
                onClicked: inputDialog.open()
            }

            FolderDialog {
                id: inputDialog
                title: "Select input folder"

                onAccepted: {
                    inputDir.text = selectedFolder.toString().replace("file:///", "")
                }
            }
        }

        // OUTPUT DIR
        RowLayout {
            spacing: 5

            TextField {
                id: outputDir
                Layout.fillWidth: true
            }

            Button {
                id: browseOutput
                text: "Select output directory"
                onClicked: outputDialog.open()
            }

            FolderDialog {
                id: outputDialog
                title: "Select output folder"

                onAccepted: {
                    outputDir.text = selectedFolder.toString().replace("file:///", "")
                }
            }
        }

        // FILE MASK
        TextField {
            id: fileMask
            text: "*.txt"
            placeholderText: "*.txt"
        }

        // DELETE INPUT FILES
        CheckBox {
            id: deleteFiles
            text: "Delete input files after processing"
        }

        //OVERWRITE OR ADDCOUNTER
        RowLayout {
            spacing: 5

            Text {
                text: "Duplicate mode: "
            }

            ComboBox {
                id: duplicateMode
                model: ["Add Counter", "Overwrite"]
            }
        }

        // RUN MODE
        RowLayout {
            spacing: 5

            Text {
                text: "Run mode: "
            }
            ComboBox {
                id: runMode
                model: ["SingleRun", "Timer"]
            }
        }

        // TIMER INTERVAL
        TextField {
            id: interval
            placeholderText: "Enter interval (ms)"
            text: "1000"
            enabled: runMode.currentText === "Timer"
            validator: IntValidator {
                bottom: 1
                top: 2147483647
            }
        }

        // XOR KEY
        TextField {
            id: xorKey
            placeholderText: "Enter xor key (8 bytes)"
            maximumLength: 8

            background: Rectangle {
                color: xorKey.text.length === 8 ? "white" : "#ffdddd"
            }
        }

        // START AND STOP BUTTONS
        RowLayout {
            spacing: 10

            Button {
                text: "Start"
                enabled: inputDir.text !== "" &&
                         outputDir.text !== "" &&
                         xorKey.text.length === 8 &&
                         (runMode.currentText !== "Timer" || interval.text !== "") &&
                         (inputDir.text !== outputDir.text || duplicateMode.currentText !== "Overwrite") &&
                         worker.isRunning === false

                onClicked: {
                    worker.startFromQml(
                                inputDir.text,
                                outputDir.text,
                                duplicateMode.currentText,
                                fileMask.text,
                                deleteFiles.checked,
                                runMode.currentText,
                                parseInt(interval.text),
                                xorKey.text
                                )
                }
            }

            Button {
                text: "Stop"
                enabled: worker.isRunning === true

                onClicked: {
                    worker.stop()
                }
            }
        }

        // PROGRESS
        ProgressBar {
            id: progressBar
            from: 0
            to: 1
            value: 0
            Layout.fillWidth: true
        }

        //LOG
        Flickable{
            id: flickable
            width: parent.width
            height: 200
            clip: true

            contentWidth: logArea.width
            contentHeight: logArea.height
            ScrollBar.vertical: ScrollBar {}

            Text {
                id: logArea
                wrapMode: Text.Wrap
                //text: ""
                width: flickable.width
                height: implicitHeight
            }
        }
    }

    Connections {
        target: worker

        function onStatusChanged(status){
            logArea.text += status + "\n"
        }

        function onErrorOccurred(error){
            logArea.text += "ERROR: " + error + "\n"
        }

        function onProgressChanged(current, total){
            progressBar.value = current / total
        }

        function onProcessingFinished(){
            logArea.text += "Finished" + "\n"
        }
    }
}

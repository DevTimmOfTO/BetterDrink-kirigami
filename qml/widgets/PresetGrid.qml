import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// A grid of one-tap preset drinks, plus a "Custom drink" button. Shared by
// the Sugar and Alcohol pages (sugar_preset_grid.dart, drink_preset_grid.dart).
ColumnLayout {
    id: root

    // [{name, volumeMl, icon, ...}]
    property var presets: []
    // Second line of each tile, e.g. "330 ml · 10.6 g/100ml".
    property var detailText: preset => ""

    signal presetChosen(var preset)
    signal customRequested()

    spacing: Kirigami.Units.mediumSpacing

    GridLayout {
        Layout.fillWidth: true
        columns: width > Kirigami.Units.gridUnit * 24 ? 3 : 2
        columnSpacing: Kirigami.Units.mediumSpacing
        rowSpacing: Kirigami.Units.mediumSpacing

        Repeater {
            model: root.presets

            Kirigami.AbstractCard {
                id: tile
                required property var modelData

                Layout.fillWidth: true
                Layout.preferredWidth: 1 // equal column widths
                showClickFeedback: true
                onClicked: root.presetChosen(modelData)

                Accessible.name: modelData.name
                Accessible.role: Accessible.Button

                contentItem: RowLayout {
                    spacing: Kirigami.Units.mediumSpacing

                    Kirigami.Icon {
                        source: tile.modelData.icon
                        isMask: true
                        color: Kirigami.Theme.highlightColor
                        implicitWidth: Kirigami.Units.iconSizes.smallMedium
                        implicitHeight: Kirigami.Units.iconSizes.smallMedium
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0

                        QQC2.Label {
                            Layout.fillWidth: true
                            text: tile.modelData.name
                            font.bold: true
                            elide: Text.ElideRight
                        }
                        QQC2.Label {
                            Layout.fillWidth: true
                            text: root.detailText(tile.modelData)
                            elide: Text.ElideRight
                            font: Kirigami.Theme.smallFont
                            color: Kirigami.Theme.disabledTextColor
                        }
                    }
                }
            }
        }
    }

    QQC2.Button {
        Layout.fillWidth: true
        text: i18nc("@action:button", "Custom drink")
        icon.name: "list-add"
        onClicked: root.customRequested()
    }
}

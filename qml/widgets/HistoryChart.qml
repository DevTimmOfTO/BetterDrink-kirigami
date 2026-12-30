import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// A bar chart for day-bucketed trend data (ml/day, g/day), with an
// optional dashed reference line such as the daily goal. Mirrors
// lib/widgets/history_chart.dart, built from plain Rectangles so it needs
// no charting dependency on Android. Hover or tap a bar for its value.
Item {
    id: root

    // [{date, label, value}], oldest first.
    property var points: []
    property string unit
    // Draws a dashed line at this value; 0 or less for none.
    property real goalLine: 0

    readonly property bool empty: points.every(point => point.value === 0)
    readonly property real maxValue: Math.max(goalLine, ...points.map(point => point.value), 1) * 1.2
    readonly property int labelEvery: Math.max(1, Math.ceil(points.length / 6))
    readonly property real plotHeight: Kirigami.Units.gridUnit * 8

    Layout.fillWidth: true
    implicitHeight: empty ? placeholder.implicitHeight : plotHeight + labelRow.height + Kirigami.Units.smallSpacing

    Kirigami.PlaceholderMessage {
        id: placeholder
        anchors.left: parent.left
        anchors.right: parent.right
        visible: root.empty
        icon.name: "office-chart-bar"
        text: i18nc("@info placeholder", "No data yet — log a few days to see your trend.")
    }

    Item {
        id: plot
        visible: !root.empty
        anchors.left: parent.left
        anchors.right: parent.right
        height: root.plotHeight

        Row {
            id: bars
            anchors.fill: parent
            spacing: Kirigami.Units.smallSpacing

            Repeater {
                model: root.points

                Item {
                    id: barSlot
                    required property var modelData
                    required property int index

                    width: (bars.width - bars.spacing * (root.points.length - 1)) / Math.max(1, root.points.length)
                    height: bars.height

                    Rectangle {
                        anchors.bottom: parent.bottom
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: Math.min(parent.width, Kirigami.Units.gridUnit * 1.1)
                        height: Math.max(barSlot.modelData.value > 0 ? 2 : 0, parent.height * barSlot.modelData.value / root.maxValue)
                        radius: Math.min(width / 3, Kirigami.Units.cornerRadius)
                        color: hover.hovered || tap.pressed ? Qt.lighter(Kirigami.Theme.highlightColor, 1.2) : Kirigami.Theme.highlightColor

                        Behavior on height {
                            NumberAnimation {
                                duration: Kirigami.Units.longDuration
                                easing.type: Easing.OutCubic
                            }
                        }
                    }

                    HoverHandler {
                        id: hover
                    }
                    TapHandler {
                        id: tap
                    }

                    QQC2.ToolTip.visible: hover.hovered || tap.pressed
                    QQC2.ToolTip.delay: 0
                    QQC2.ToolTip.text: i18nc("@info:tooltip chart bar: date, value and unit", "%1: %2 %3", barSlot.modelData.label, Math.round(barSlot.modelData.value), root.unit)
                }
            }
        }

        // Dashed goal line.
        Row {
            visible: root.goalLine > 0
            y: plot.height * (1 - root.goalLine / root.maxValue)
            width: parent.width
            spacing: Kirigami.Units.smallSpacing
            clip: true

            Repeater {
                model: Math.ceil(plot.width / (Kirigami.Units.smallSpacing * 3))
                Rectangle {
                    width: Kirigami.Units.smallSpacing * 2
                    height: 1
                    color: Kirigami.Theme.disabledTextColor
                }
            }
        }
    }

    Row {
        id: labelRow
        visible: !root.empty
        anchors.top: plot.bottom
        anchors.topMargin: Kirigami.Units.smallSpacing
        anchors.left: parent.left
        anchors.right: parent.right
        spacing: bars.spacing

        Repeater {
            model: root.points

            QQC2.Label {
                required property var modelData
                required property int index

                width: (labelRow.width - labelRow.spacing * (root.points.length - 1)) / Math.max(1, root.points.length)
                horizontalAlignment: Text.AlignHCenter
                text: index % root.labelEvery === 0 ? modelData.label : ""
                font: Kirigami.Theme.smallFont
                color: Kirigami.Theme.disabledTextColor
                // Lets a label spill over its narrow column instead of eliding.
                clip: false
                wrapMode: Text.NoWrap
            }
        }
    }
}

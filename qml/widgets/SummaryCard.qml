import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// A centered headline figure with an icon and an optional note underneath:
// today's water, today's sugar. Mirrors the _TodayTotalCard widgets in the
// Flutter reference's home and sugar screens.
Kirigami.AbstractCard {
    id: root

    property string iconSource
    property string heading
    property string note

    Layout.fillWidth: true

    contentItem: ColumnLayout {
        spacing: Kirigami.Units.smallSpacing

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: Kirigami.Units.mediumSpacing

            Kirigami.Icon {
                source: root.iconSource
                isMask: true
                color: Kirigami.Theme.highlightColor
                implicitWidth: Kirigami.Units.iconSizes.smallMedium
                implicitHeight: Kirigami.Units.iconSizes.smallMedium
            }

            Kirigami.Heading {
                level: 3
                text: root.heading
            }
        }

        QQC2.Label {
            Layout.fillWidth: true
            visible: root.note.length > 0
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: root.note
            font: Kirigami.Theme.smallFont
            color: Kirigami.Theme.disabledTextColor
        }
    }
}

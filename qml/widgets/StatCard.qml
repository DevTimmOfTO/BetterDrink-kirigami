import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// An icon with a small caption and a value: a streak counter, or an
// achievement (dimmed with a lock while it's still locked). Mirrors
// _StatCard in leaderboard_screen.dart and _AchievementCard in
// achievement_grid.dart.
Kirigami.AbstractCard {
    id: root

    property string iconSource
    property string caption
    property string value
    // Achievements: the value is the title and the caption a description.
    property bool achievementLayout: false
    property bool locked: false

    Layout.fillWidth: true
    Layout.preferredWidth: 1 // equal column widths in a GridLayout
    opacity: locked ? 0.55 : 1

    Accessible.name: achievementLayout ? i18nc("@info accessible achievement name and state", "%1, %2", value, locked ? i18nc("@info", "locked") : i18nc("@info", "unlocked")) : caption + " " + value

    contentItem: RowLayout {
        spacing: Kirigami.Units.mediumSpacing

        Kirigami.Icon {
            Layout.alignment: root.achievementLayout ? Qt.AlignTop : Qt.AlignVCenter
            source: root.locked ? "lock" : root.iconSource
            isMask: true
            color: root.locked ? Kirigami.Theme.disabledTextColor : Kirigami.Theme.highlightColor
            implicitWidth: Kirigami.Units.iconSizes.smallMedium
            implicitHeight: Kirigami.Units.iconSizes.smallMedium
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0

            QQC2.Label {
                Layout.fillWidth: true
                visible: !root.achievementLayout
                text: root.caption
                elide: Text.ElideRight
                font: Kirigami.Theme.smallFont
                color: Kirigami.Theme.disabledTextColor
            }
            QQC2.Label {
                Layout.fillWidth: true
                text: root.value
                font.bold: true
                wrapMode: Text.Wrap
            }
            QQC2.Label {
                Layout.fillWidth: true
                visible: root.achievementLayout
                text: root.caption
                wrapMode: Text.Wrap
                font: Kirigami.Theme.smallFont
                color: Kirigami.Theme.disabledTextColor
            }
        }
    }
}

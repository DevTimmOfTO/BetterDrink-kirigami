import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// A centered column for content that isn't a FormCard (the countdown
// ring, preset grids, charts), sized like FormCard's own column so
// everything on a page lines up: full width with a margin on a phone, at
// most 30 grid units wide on a desktop.
Item {
    id: root

    default property alias content: column.data
    property alias spacing: column.spacing

    Layout.fillWidth: true
    Layout.topMargin: Kirigami.Units.largeSpacing
    implicitHeight: column.implicitHeight

    ColumnLayout {
        id: column
        anchors.horizontalCenter: parent.horizontalCenter
        width: Math.min(root.width - Kirigami.Units.largeSpacing * 2, Kirigami.Units.gridUnit * 30)
        spacing: Kirigami.Units.largeSpacing
    }
}

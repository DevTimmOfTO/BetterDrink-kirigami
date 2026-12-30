import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard

// A FormCard of logged entries, newest first, each with a delete button and
// optionally an edit button. The Flutter reference swipes to delete
// (Dismissible); explicit buttons are the Breeze idiom and work the same
// with a mouse, a touchscreen or a keyboard.
//
// Shows the newest `collapsedCount` entries until "Show all" is pressed: a
// month of history otherwise pushes the trend chart below it out of reach.
FormCard.FormCard {
    id: root

    // Each item needs {id, title, subtitle} and may have {icon}.
    property var entries: []
    property string emptyText
    property bool editable: false
    property int collapsedCount: 8
    property bool expanded: false

    readonly property var shownEntries: expanded ? entries : entries.slice(0, collapsedCount)

    signal editRequested(var entry)
    signal deleteRequested(var entry)

    FormCard.FormPlaceholderMessageDelegate {
        visible: root.entries.length === 0
        text: root.emptyText
        icon.name: "view-calendar-day"
    }

    Repeater {
        model: root.shownEntries

        ColumnLayout {
            id: row
            required property var modelData
            required property int index

            Layout.fillWidth: true
            spacing: 0

            FormCard.FormDelegateSeparator {
                visible: row.index > 0
            }

            FormCard.AbstractFormDelegate {
                Layout.fillWidth: true
                background: null
                onClicked: if (root.editable) root.editRequested(row.modelData)

                contentItem: RowLayout {
                    spacing: Kirigami.Units.largeSpacing

                    Kirigami.Icon {
                        visible: (row.modelData.icon ?? "").length > 0
                        source: row.modelData.icon ?? ""
                        isMask: true
                        color: Kirigami.Theme.textColor
                        implicitWidth: Kirigami.Units.iconSizes.smallMedium
                        implicitHeight: Kirigami.Units.iconSizes.smallMedium
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0

                        QQC2.Label {
                            Layout.fillWidth: true
                            text: row.modelData.title
                            elide: Text.ElideRight
                        }
                        QQC2.Label {
                            Layout.fillWidth: true
                            text: row.modelData.subtitle
                            wrapMode: Text.Wrap
                            font: Kirigami.Theme.smallFont
                            color: Kirigami.Theme.disabledTextColor
                        }
                    }

                    QQC2.ToolButton {
                        visible: root.editable
                        icon.name: "document-edit"
                        display: QQC2.AbstractButton.IconOnly
                        text: i18nc("@action:button", "Edit amount")
                        QQC2.ToolTip.text: text
                        QQC2.ToolTip.visible: hovered
                        QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                        onClicked: root.editRequested(row.modelData)
                    }

                    QQC2.ToolButton {
                        icon.name: "edit-delete"
                        display: QQC2.AbstractButton.IconOnly
                        text: i18nc("@action:button", "Delete")
                        QQC2.ToolTip.text: text
                        QQC2.ToolTip.visible: hovered
                        QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                        onClicked: root.deleteRequested(row.modelData)
                    }
                }
            }
        }
    }

    FormCard.FormDelegateSeparator {
        visible: showAll.visible
    }
    FormCard.FormButtonDelegate {
        id: showAll
        visible: root.entries.length > root.collapsedCount
        text: root.expanded
            ? i18nc("@action:button", "Show fewer")
            : i18ncp("@action:button", "Show all (%1)", "Show all (%1)", root.entries.length)
        icon.name: root.expanded ? "collapse" : "expand"
        onClicked: root.expanded = !root.expanded
    }
}

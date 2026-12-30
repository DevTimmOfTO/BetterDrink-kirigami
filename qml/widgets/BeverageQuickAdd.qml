import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

import org.kde.betterdrink

// One row of drink-kind buttons (coffee, tea, water). Tapping one reveals
// that kind's serving sizes underneath; the panel folds away again after
// 30 seconds, after logging, or when its button is tapped again. Mirrors
// lib/widgets/beverage_quick_add.dart.
ColumnLayout {
    id: root

    signal add(int ml, string kind)

    property string openKind: ""
    readonly property var openKindInfo: Hydration.beverageKinds.find(k => k.key === openKind) ?? null

    spacing: Kirigami.Units.largeSpacing

    function toggle(kind) {
        if (openKind === kind) {
            collapse();
            return;
        }
        openKind = kind;
        autoCollapse.restart();
    }

    function collapse() {
        autoCollapse.stop();
        openKind = "";
    }

    function log(ml, kind) {
        root.add(ml, kind);
        collapse();
    }

    // So a stray tap doesn't leave the panel open indefinitely.
    Timer {
        id: autoCollapse
        interval: 30000
        onTriggered: root.collapse()
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: Kirigami.Units.mediumSpacing

        Repeater {
            model: Hydration.beverageKinds

            QQC2.Button {
                required property var modelData

                Layout.fillWidth: true
                Layout.preferredWidth: 1 // equal widths
                text: modelData.label
                icon.source: modelData.icon
                icon.color: checked ? Kirigami.Theme.highlightedTextColor : Kirigami.Theme.textColor
                checkable: true
                checked: root.openKind === modelData.key
                onClicked: root.toggle(modelData.key)
            }
        }
    }

    // Serving sizes for the selected kind.
    Kirigami.AbstractCard {
        id: panel
        Layout.fillWidth: true
        visible: opacity > 0
        opacity: root.openKind.length > 0 ? 1 : 0
        Layout.preferredHeight: root.openKind.length > 0 ? implicitHeight : 0

        Behavior on opacity {
            NumberAnimation {
                duration: Kirigami.Units.longDuration
            }
        }

        contentItem: ColumnLayout {
            spacing: Kirigami.Units.mediumSpacing

            Flow {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing

                Repeater {
                    model: root.openKind.length > 0 ? Hydration.servings(root.openKind) : []

                    Kirigami.Chip {
                        required property var modelData

                        text: i18nc("@action:button serving name and size", "%1 · %2 ml", modelData.label, modelData.volumeMl)
                        icon.source: root.openKindInfo ? root.openKindInfo.icon : ""
                        closable: false
                        checkable: false
                        onClicked: root.log(modelData.volumeMl, root.openKind)
                    }
                }

                Kirigami.Chip {
                    text: i18nc("@action:button", "Custom")
                    icon.name: "edit-entry"
                    closable: false
                    checkable: false
                    onClicked: {
                        // Stopped while the dialog is up so the panel isn't
                        // pulled away underneath it.
                        autoCollapse.stop();
                        customDialog.kind = root.openKind;
                        customDialog.title = i18nc("@title:dialog %1 is a drink kind", "Add %1", root.openKindInfo.label);
                        customDialog.open();
                    }
                }
            }

            QQC2.Label {
                Layout.fillWidth: true
                visible: text.length > 0
                text: root.openKindInfo ? root.openKindInfo.factorNote : ""
                wrapMode: Text.Wrap
                font: Kirigami.Theme.smallFont
                color: Kirigami.Theme.disabledTextColor
            }
        }
    }

    AmountDialog {
        id: customDialog
        property string kind
        onAmountConfirmed: ml => root.log(ml, kind)
        onRejected: autoCollapse.restart()
    }
}

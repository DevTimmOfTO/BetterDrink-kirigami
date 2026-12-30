import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard

import org.kde.betterdrink

// Turns the local streak into a copyable text code to send a friend
// through any app. The name is remembered so it needn't be retyped.
// Mirrors _ExportSheet in leaderboard_screen.dart.
FormCard.FormCardDialog {
    id: root

    title: i18nc("@title:dialog", "Share your streak")
    standardButtons: QQC2.Dialog.Close

    signal codeCopied()

    // Only codes a friend's app will accept are offered.
    readonly property string code: Leaderboard.streakCode(nameField.text)

    onOpened: {
        nameField.text = Leaderboard.ownDisplayName;
        nameField.forceActiveFocus();
    }

    FormCard.FormSectionText {
        text: i18nc("@info", "Generates a text code you can send a friend through any app. Nothing leaves this device unless you share it yourself.")
    }

    FormCard.FormTextFieldDelegate {
        id: nameField
        label: i18nc("@label:textbox", "Your name")
        maximumLength: Leaderboard.maxNameLength
    }

    FormCard.FormDelegateSeparator {
        visible: root.code.length > 0
    }

    FormCard.AbstractFormDelegate {
        Layout.fillWidth: true
        visible: root.code.length > 0
        background: null

        contentItem: RowLayout {
            spacing: Kirigami.Units.largeSpacing

            Kirigami.SelectableLabel {
                Layout.fillWidth: true
                text: root.code
                wrapMode: Text.WrapAnywhere
                font.family: "monospace"
            }

            QQC2.ToolButton {
                icon.name: "edit-copy"
                display: QQC2.AbstractButton.IconOnly
                text: i18nc("@action:button", "Copy code")
                QQC2.ToolTip.text: text
                QQC2.ToolTip.visible: hovered
                QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                onClicked: {
                    AppUtils.copyToClipboard(root.code);
                    Leaderboard.rememberDisplayName(nameField.text);
                    root.codeCopied();
                }
            }
        }
    }
}

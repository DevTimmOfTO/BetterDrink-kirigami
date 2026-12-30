import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard

import org.kde.betterdrink

// Decodes a pasted streak code and saves it as a friend snapshot. Mirrors
// _ImportSheet in leaderboard_screen.dart. Codes from the Flutter app work
// too: both use the same format.
FormCard.FormCardDialog {
    id: root

    title: i18nc("@title:dialog", "Add a friend")
    standardButtons: QQC2.Dialog.Save | QQC2.Dialog.Cancel

    signal invalidCode()

    // Set while reopening after a bad code, so the text isn't cleared.
    property bool reopening: false

    onOpened: {
        if (!reopening) {
            codeArea.text = "";
        }
        reopening = false;
        codeArea.forceActiveFocus();
    }

    // Reopened on a bad code so it can be fixed instead of pasted again.
    onAccepted: {
        if (!Leaderboard.importCode(codeArea.text)) {
            root.invalidCode();
            reopening = true;
            Qt.callLater(root.open);
        }
    }

    FormCard.FormSectionText {
        text: i18nc("@info", "Paste the code a friend shared with you.")
    }

    FormCard.FormTextAreaDelegate {
        id: codeArea
        label: i18nc("@label:textbox", "Code")
        placeholderText: i18nc("@info:placeholder", "Paste code here")
    }
}

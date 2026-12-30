import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard

// Asks for a whole number of millilitres: a custom amount to log, or the
// corrected amount of an existing entry. Mirrors the AlertDialogs in
// beverage_quick_add.dart and water_history_list.dart.
FormCard.FormCardDialog {
    id: root

    // Prefilled when the dialog opens (0 for an empty field).
    property int initialValue: 0
    property string acceptText: i18nc("@action:button", "Add")

    signal amountConfirmed(int ml)

    standardButtons: QQC2.Dialog.Ok | QQC2.Dialog.Cancel

    Component.onCompleted: standardButton(QQC2.Dialog.Ok).text = Qt.binding(() => root.acceptText)

    onOpened: {
        amountField.text = initialValue > 0 ? String(initialValue) : "";
        amountField.forceActiveFocus();
    }

    onAccepted: {
        const value = parseInt(amountField.text, 10);
        if (!isNaN(value) && value > 0) {
            root.amountConfirmed(value);
        }
    }

    FormCard.FormTextFieldDelegate {
        id: amountField
        label: i18nc("@label:textbox", "Amount (ml)")
        placeholderText: i18nc("@info:placeholder", "e.g. 330")
        inputMethodHints: Qt.ImhDigitsOnly
        validator: IntValidator {
            bottom: 1
            top: 10000
        }
        onAccepted: root.accept()
    }
}

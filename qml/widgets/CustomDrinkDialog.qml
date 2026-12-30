import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard

// Name, volume and one strength figure for a drink that isn't among the
// presets: % ABV on the Alcohol page, g/100 ml on the Sugar page. Mirrors
// _promptCustomDrink() in drink_preset_grid.dart / sugar_preset_grid.dart.
FormCard.FormCardDialog {
    id: root

    property string namePlaceholder
    property string strengthLabel
    property string strengthPlaceholder
    // Whether a strength of exactly 0 is acceptable (sugar-free yes, 0% ABV no).
    property bool allowZeroStrength: false

    signal drinkConfirmed(string name, real volumeMl, real strength)

    title: i18nc("@title:dialog", "Custom drink")
    standardButtons: QQC2.Dialog.Ok | QQC2.Dialog.Cancel

    Component.onCompleted: standardButton(QQC2.Dialog.Ok).text = i18nc("@action:button", "Add")

    // A plain non-negative decimal, accepting both "4.5" and "4,5" so it
    // works whatever the keyboard's decimal separator is. NaN otherwise.
    function tryParse(text) {
        const normalized = text.trim().replace(",", ".");
        return /^\d+(\.\d+)?$/.test(normalized) ? parseFloat(normalized) : NaN;
    }

    onOpened: {
        nameField.text = "";
        volumeField.text = "";
        strengthField.text = "";
        nameField.forceActiveFocus();
    }

    onAccepted: {
        const volume = tryParse(volumeField.text);
        const strength = tryParse(strengthField.text);
        const strengthOk = root.allowZeroStrength ? strength >= 0 : strength > 0;
        if (!isNaN(volume) && volume > 0 && !isNaN(strength) && strengthOk) {
            root.drinkConfirmed(nameField.text, volume, strength);
        }
    }

    FormCard.FormTextFieldDelegate {
        id: nameField
        label: i18nc("@label:textbox", "Name")
        placeholderText: root.namePlaceholder
    }

    FormCard.FormDelegateSeparator {}

    FormCard.FormTextFieldDelegate {
        id: volumeField
        label: i18nc("@label:textbox", "Volume (ml)")
        inputMethodHints: Qt.ImhDigitsOnly
        validator: IntValidator {
            bottom: 1
            top: 10000
        }
    }

    FormCard.FormDelegateSeparator {}

    FormCard.FormTextFieldDelegate {
        id: strengthField
        label: root.strengthLabel
        placeholderText: root.strengthPlaceholder
        inputMethodHints: Qt.ImhFormattedNumbersOnly
        onAccepted: root.accept()
    }
}

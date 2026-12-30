import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// kirigami-addons is a QML-only dependency here (no C++ types from it are
// used). FormCard is the standard Breeze idiom for a settings page:
// grouped delegates, as in System Settings and most KDE mobile apps.
import org.kde.kirigamiaddons.formcard as FormCard

import org.kde.betterdrink

// Settings: appearance (applied immediately, like a live preview), then
// reminders, daily goal and the alcohol profile, which are saved together
// with the Save button. Mirrors lib/screens/settings_screen.dart. Health
// Connect has no Linux counterpart and is left out.
FormCard.FormCardPage {
    id: root

    title: i18nc("@title:window", "Settings")

    // Save is also a header action, so it's reachable without scrolling
    // to the end of the page.
    actions: [
        Kirigami.Action {
            text: i18nc("@action:button", "Save")
            icon.name: "document-save"
            onTriggered: root.save()
        }
    ]

    // Edit buffer, seeded once from the stored values. Nothing else changes
    // these settings while the page is open, so there's no live state to
    // reconcile with in-progress edits.
    property int intervalValue: Hydration.intervalMinutes
    property date activeStartValue: minutesToDate(Hydration.activeStartMinutes)
    property date activeEndValue: minutesToDate(Hydration.activeEndMinutes)
    property string messageValue: Hydration.customMessage
    property int dailyGoalValue: Hydration.dailyGoalMl
    property bool showOnLockScreenValue: Hydration.showOnLockScreen
    property string sexValue: Alcohol.sex
    property int ageValue: Alcohol.age
    property int weightValue: Math.round(Alcohol.weightKg)

    readonly property var sexOptions: ["male", "female", "other"]
    readonly property var colorModes: ["system", "light", "dark"]

    function minutesToDate(minutesOfDay) {
        const date = new Date();
        date.setHours(Math.floor(minutesOfDay / 60), minutesOfDay % 60, 0, 0);
        return date;
    }

    function dateToMinutes(date) {
        return date.getHours() * 60 + date.getMinutes();
    }

    function save() {
        const start = dateToMinutes(activeStartValue);
        const end = dateToMinutes(activeEndValue);
        // Everything is validated before anything is saved.
        const error = Hydration.validateSettings(intervalValue, start, end, dailyGoalValue) || Alcohol.validateProfile(ageValue, weightValue);
        if (error.length > 0) {
            applicationWindow().showPassiveNotification(error);
            return;
        }
        Hydration.saveSettings(intervalValue, start, end, messageValue, dailyGoalValue, showOnLockScreenValue);
        Alcohol.saveProfile(sexValue, ageValue, weightValue);
        applicationWindow().showPassiveNotification(i18nc("@info", "Settings saved"));
    }

    // ---- Appearance --------------------------------------------------------

    FormCard.FormHeader {
        title: i18nc("@title:group", "Appearance")
    }
    FormCard.FormCard {
        FormCard.FormTextDelegate {
            text: i18nc("@label", "App style")
            description: Appearance.branded
                ? i18nc("@info", "BetterDrink's own teal colors and water-drop accents, in light or dark.")
                : i18nc("@info", "Follows your system's color scheme, like every other KDE app.")
        }
        FormCard.FormRadioSelectorDelegate {
            consistentWidth: true
            selectedIndex: Appearance.branded ? 1 : 0
            actions: [
                Kirigami.Action {
                    text: i18nc("@option:radio app style", "KDE")
                    onTriggered: Appearance.style = "kde"
                },
                Kirigami.Action {
                    text: i18nc("@option:radio app style", "BetterDrink")
                    onTriggered: Appearance.style = "betterdrink"
                }
            ]
        }

        FormCard.FormDelegateSeparator {
            visible: Appearance.colorSchemesSupported
        }
        FormCard.FormTextDelegate {
            visible: Appearance.colorSchemesSupported
            text: i18nc("@label", "Theme")
        }
        FormCard.FormRadioSelectorDelegate {
            visible: Appearance.colorSchemesSupported
            consistentWidth: true
            selectedIndex: root.colorModes.indexOf(Appearance.colorMode)
            actions: [
                Kirigami.Action {
                    text: i18nc("@option:radio theme", "System")
                    icon.name: "preferences-desktop-theme-global"
                    onTriggered: Appearance.colorMode = "system"
                },
                Kirigami.Action {
                    text: i18nc("@option:radio theme", "Light")
                    icon.name: "brightness-high"
                    onTriggered: Appearance.colorMode = "light"
                },
                Kirigami.Action {
                    text: i18nc("@option:radio theme", "Dark")
                    icon.name: "brightness-low"
                    onTriggered: Appearance.colorMode = "dark"
                }
            ]
        }
    }

    // ---- Reminders ---------------------------------------------------------

    FormCard.FormHeader {
        title: i18nc("@title:group", "Reminders")
    }
    FormCard.FormCard {
        FormCard.FormSpinBoxDelegate {
            label: i18nc("@label:spinbox", "Remind me every")
            from: 1
            to: 24 * 60
            value: root.intervalValue
            onValueChanged: root.intervalValue = value
            textFromValue: (value, locale) => i18ncp("@label spinbox value suffix", "%1 minute", "%1 minutes", value)
            valueFromText: (text, locale) => parseInt(text, 10)
        }

        FormCard.FormDelegateSeparator {}

        FormCard.FormDateTimeDelegate {
            text: i18nc("@label active hours start", "From")
            dateTimeDisplay: FormCard.FormDateTimeDelegate.DateTimeDisplay.Time
            value: root.activeStartValue
            onValueChanged: root.activeStartValue = value
        }
        FormCard.FormDelegateSeparator {}
        FormCard.FormDateTimeDelegate {
            text: i18nc("@label active hours end", "Until")
            dateTimeDisplay: FormCard.FormDateTimeDelegate.DateTimeDisplay.Time
            value: root.activeEndValue
            onValueChanged: root.activeEndValue = value
        }

        FormCard.FormDelegateSeparator {}

        FormCard.FormTextFieldDelegate {
            label: i18nc("@label:textbox", "Notification message")
            text: root.messageValue
            onTextEdited: root.messageValue = text
            placeholderText: Hydration.defaultMessage
        }

        FormCard.FormDelegateSeparator {
            visible: Hydration.lockScreenOptionSupported
        }
        FormCard.FormSwitchDelegate {
            visible: Hydration.lockScreenOptionSupported
            text: i18nc("@option:check", "Show on lock screen")
            description: i18nc("@info", "When off, a reminder that comes due while the screen is locked waits until you unlock it.")
            checked: root.showOnLockScreenValue
            onToggled: root.showOnLockScreenValue = checked
        }
    }
    FormCard.FormSectionText {
        text: i18nc("@info:usagetip", "Reminders only fire during the active hours, so you won't be woken up at night.")
    }

    // ---- Daily goal --------------------------------------------------------

    FormCard.FormHeader {
        title: i18nc("@title:group", "Daily hydration goal")
    }
    FormCard.FormCard {
        FormCard.FormSpinBoxDelegate {
            label: i18nc("@label:spinbox", "Goal")
            from: Hydration.minDailyGoalMl
            to: Hydration.maxDailyGoalMl
            stepSize: 100
            value: root.dailyGoalValue
            onValueChanged: root.dailyGoalValue = value
            textFromValue: (value, locale) => i18nc("@label spinbox value in millilitres", "%1 ml", value)
            valueFromText: (text, locale) => parseInt(text, 10)
        }
    }
    FormCard.FormSectionText {
        text: i18nc("@info", "Shown as a line on the Trends chart, and used for the goal achievements on the Leaderboard.")
    }

    // ---- Alcohol profile ---------------------------------------------------

    FormCard.FormHeader {
        title: i18nc("@title:group", "Alcohol profile")
    }
    FormCard.FormCard {
        FormCard.FormTextDelegate {
            text: i18nc("@label", "Sex")
        }
        FormCard.FormRadioSelectorDelegate {
            consistentWidth: true
            selectedIndex: root.sexOptions.indexOf(root.sexValue)
            actions: [
                Kirigami.Action {
                    text: i18nc("@option:radio", "Male")
                    onTriggered: root.sexValue = "male"
                },
                Kirigami.Action {
                    text: i18nc("@option:radio", "Female")
                    onTriggered: root.sexValue = "female"
                },
                Kirigami.Action {
                    text: i18nc("@option:radio", "Other")
                    onTriggered: root.sexValue = "other"
                }
            ]
        }

        FormCard.FormDelegateSeparator {}

        FormCard.FormSpinBoxDelegate {
            label: i18nc("@label:spinbox", "Age")
            from: 1
            to: 120
            value: root.ageValue
            onValueChanged: root.ageValue = value
            textFromValue: (value, locale) => i18ncp("@label spinbox value", "%1 year", "%1 years", value)
            valueFromText: (text, locale) => parseInt(text, 10)
        }

        FormCard.FormDelegateSeparator {}

        FormCard.FormSpinBoxDelegate {
            label: i18nc("@label:spinbox", "Weight")
            from: 20
            to: 300
            value: root.weightValue
            onValueChanged: root.weightValue = value
            textFromValue: (value, locale) => i18nc("@label spinbox value in kilograms", "%1 kg", value)
            valueFromText: (text, locale) => parseInt(text, 10)
        }
    }
    FormCard.FormSectionText {
        text: i18nc("@info", "Used only to personalize the blood-alcohol estimate on the Alcohol page — it never leaves your device.")
    }

    // A plain, full-width button rather than a FormButtonDelegate, whose
    // chevron reads as "opens another page".
    QQC2.Button {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: Kirigami.Units.largeSpacing
        Layout.bottomMargin: Kirigami.Units.gridUnit
        Layout.preferredWidth: Math.min(root.width - Kirigami.Units.largeSpacing * 2, Kirigami.Units.gridUnit * 30)
        text: i18nc("@action:button", "Save")
        icon.name: "document-save"
        onClicked: root.save()
    }
}

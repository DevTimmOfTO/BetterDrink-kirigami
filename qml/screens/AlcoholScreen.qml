import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard

import org.kde.betterdrink

import "../widgets" as Widgets

// Alcohol page: a permanent reminder that alcohol is a drug, a rough
// blood-alcohol estimate with its countdown to zero, one-tap logging,
// history and the 14-day trend. Mirrors lib/screens/alcohol_screen.dart.
//
// The estimate is informational only, never medical advice and never to be
// used to judge fitness to drive; the warning and disclaimer below are part
// of the feature, not decoration. Keep them in any change here.
FormCard.FormCardPage {
    id: root

    title: i18nc("@title:window", "Alcohol")

    actions: [
        Kirigami.Action {
            text: i18nc("@action:button", "Get help")
            icon.name: "help-contextual"
            onTriggered: helpDialog.open()
        }
    ]

    property int minuteTick: 0
    Timer {
        interval: 60000
        running: true
        repeat: true
        onTriggered: root.minuteTick++
    }

    Widgets.PageSection {
        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: true
            type: Kirigami.MessageType.Warning
            text: i18nc("@info", "Alcohol is a drug. It can be addictive and harmful to your health. Use “Get help” above if you'd like support.")
        }

        // Sober: nothing to count down.
        Kirigami.AbstractCard {
            Layout.fillWidth: true
            visible: Alcohol.currentBac <= 0

            contentItem: ColumnLayout {
                spacing: Kirigami.Units.smallSpacing

                Kirigami.Icon {
                    Layout.alignment: Qt.AlignHCenter
                    source: "checkmark"
                    color: Kirigami.Theme.positiveTextColor
                    implicitWidth: Kirigami.Units.iconSizes.large
                    implicitHeight: Kirigami.Units.iconSizes.large
                }
                Kirigami.Heading {
                    Layout.alignment: Qt.AlignHCenter
                    level: 3
                    text: i18nc("@info blood alcohol in permille", "%1‰ · sober", AppUtils.formatNumber(0, 1))
                }
                QQC2.Label {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    text: i18nc("@info", "Log a drink below to start tracking.")
                    font: Kirigami.Theme.smallFont
                    color: Kirigami.Theme.disabledTextColor
                }
            }
        }

        Widgets.CountdownRing {
            visible: Alcohol.currentBac > 0
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: Math.min(implicitWidth, parent.width)
            Layout.preferredHeight: Layout.preferredWidth
            fraction: Alcohol.ringTotalMsecs > 0 ? Alcohol.msecsToZero / Alcohol.ringTotalMsecs : 0
            timeLabel: AppUtils.formatHoursMinutes(Alcohol.msecsToZero)
            subLabel: i18nc("@info blood alcohol in permille", "%1‰ · until %2‰", AppUtils.formatNumber(Alcohol.currentBac, 2), AppUtils.formatNumber(0, 1))
        }

        QQC2.Label {
            Layout.fillWidth: true
            visible: Alcohol.currentBac > 0
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: i18nc("@info", "Estimate only — not medical advice. Never drive on alcohol.")
            font: Kirigami.Theme.smallFont
            color: Kirigami.Theme.disabledTextColor
        }
    }

    FormCard.FormHeader {
        title: i18nc("@title:group", "Log a drink")
    }

    Widgets.PageSection {
        Layout.topMargin: 0

        Widgets.PresetGrid {
            Layout.fillWidth: true
            presets: Alcohol.presets
            detailText: preset => i18nc("@info volume and alcohol strength", "%1 ml · %2%", preset.volumeMl, AppUtils.formatNumber(preset.abvPercent, 0))
            onPresetChosen: preset => Alcohol.addDrink(preset.name, preset.volumeMl, preset.abvPercent)
            onCustomRequested: customDialog.open()
        }
    }

    FormCard.FormHeader {
        title: i18nc("@title:group", "History")
    }

    Widgets.HistoryList {
        emptyText: i18nc("@info placeholder", "No drinks logged yet.")
        entries: {
            root.minuteTick;
            return Alcohol.drinks.map(drink => ({
                id: drink.id,
                title: drink.name,
                subtitle: i18nc("@info volume · strength · relative time", "%1 ml · %2% · %3", AppUtils.formatNumber(drink.volumeMl, 0), AppUtils.formatNumber(drink.abvPercent, 1), AppUtils.relativeTime(drink.timestamp))
            }));
        }
        onDeleteRequested: entry => Alcohol.removeDrink(entry.id)
    }

    FormCard.FormHeader {
        title: i18nc("@title:group", "Trends")
    }

    Widgets.PageSection {
        Layout.bottomMargin: Kirigami.Units.gridUnit

        Widgets.HistoryChart {
            points: Alcohol.trend
            unit: i18nc("@label unit grams", "g")
        }
    }

    Widgets.CustomDrinkDialog {
        id: customDialog
        namePlaceholder: i18nc("@info:placeholder", "e.g. IPA")
        strengthLabel: i18nc("@label:textbox", "Alcohol strength (% ABV)")
        strengthPlaceholder: i18nc("@info:placeholder", "e.g. 6.5")
        onDrinkConfirmed: (name, volumeMl, strength) => Alcohol.addDrink(name, volumeMl, strength)
    }

    Widgets.AlcoholHelpDialog {
        id: helpDialog
        onCopied: applicationWindow().showPassiveNotification(i18nc("@info", "Copied to clipboard"))
    }
}

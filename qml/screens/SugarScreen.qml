import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard

import org.kde.betterdrink

import "../widgets" as Widgets

// Sugar page: today's grams against the WHO guideline, one-tap logging for
// typical sugary drinks, history and the 14-day trend. Mirrors
// lib/screens/sugar_screen.dart.
FormCard.FormCardPage {
    id: root

    title: i18nc("@title:window", "Sugar")

    // Refreshes relative times in the history.
    property int minuteTick: 0
    Timer {
        interval: 60000
        running: true
        repeat: true
        onTriggered: root.minuteTick++
    }

    Widgets.PageSection {
        Widgets.SummaryCard {
            iconSource: "qrc:/icons/soda.svg"
            heading: i18nc("@info today's sugar total", "%1 g sugar today", AppUtils.formatNumber(Sugar.todayGrams, 0))
        }

        // An informational nudge, not medical advice.
        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: Sugar.overLimit
            type: Kirigami.MessageType.Information
            text: i18nc("@info", "You've passed the WHO-recommended daily sugar limit of %1 g.", AppUtils.formatNumber(Sugar.limitGrams, 0))
        }
    }

    FormCard.FormHeader {
        title: i18nc("@title:group", "Log a sugary drink")
    }

    Widgets.PageSection {
        Layout.topMargin: 0

        Widgets.PresetGrid {
            Layout.fillWidth: true
            presets: Sugar.presets
            detailText: preset => i18nc("@info volume and sugar content", "%1 ml · %2 g/100ml", preset.volumeMl, AppUtils.formatNumber(preset.sugarPer100ml, 1))
            onPresetChosen: preset => Sugar.addDrink(preset.name, preset.volumeMl, preset.sugarPer100ml)
            onCustomRequested: customDialog.open()
        }
    }

    FormCard.FormHeader {
        title: i18nc("@title:group", "History")
    }

    Widgets.HistoryList {
        emptyText: i18nc("@info placeholder", "No sugary drinks logged yet.")
        entries: {
            root.minuteTick;
            return Sugar.drinks.map(drink => ({
                id: drink.id,
                title: drink.name,
                subtitle: i18nc("@info volume · sugar content · relative time", "%1 ml · %2 g/100ml · %3", AppUtils.formatNumber(drink.volumeMl, 0), AppUtils.formatNumber(drink.sugarPer100ml, 1), AppUtils.relativeTime(drink.timestamp))
            }));
        }
        onDeleteRequested: entry => Sugar.removeDrink(entry.id)
    }

    FormCard.FormHeader {
        title: i18nc("@title:group", "Trends")
    }

    Widgets.PageSection {
        Layout.bottomMargin: Kirigami.Units.gridUnit

        Widgets.HistoryChart {
            points: Sugar.trend
            unit: i18nc("@label unit grams", "g")
        }
    }

    Widgets.CustomDrinkDialog {
        id: customDialog
        namePlaceholder: i18nc("@info:placeholder", "e.g. Iced coffee")
        strengthLabel: i18nc("@label:textbox", "Sugar content (g/100ml)")
        strengthPlaceholder: i18nc("@info:placeholder", "e.g. 8.5")
        allowZeroStrength: true
        onDrinkConfirmed: (name, volumeMl, strength) => Sugar.addDrink(name, volumeMl, strength)
    }
}

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard

import org.kde.betterdrink

import "../widgets" as Widgets

// Hydration page: countdown ring to the next reminder, today's credited
// intake, quick-add for coffee/tea/water, history and the 14-day trend.
// Mirrors lib/screens/home_screen.dart.
FormCard.FormCardPage {
    id: root

    title: i18nc("@title:window", "Hydration")

    // Drives the countdown live: Hydration.nextReminderAt only changes when
    // a reminder is (re)scheduled, so without a per-second tick the ring
    // would sit still between those events. Relative times in the history
    // ("5m ago") refresh off the same tick.
    property date now: new Date()
    Timer {
        interval: 1000
        running: root.visible || Qt.application.state === Qt.ApplicationActive
        repeat: true
        triggeredOnStart: true
        onTriggered: root.now = new Date()
    }

    readonly property int minuteTick: Math.floor(now.getTime() / 60000)

    readonly property bool hasSchedule: Hydration.nextReminderAt.getTime() > 0
    readonly property real remainingMs: hasSchedule ? Math.max(0, Hydration.nextReminderAt.getTime() - now.getTime()) : 0
    readonly property real totalMs: Hydration.intervalMinutes * 60 * 1000
    readonly property bool reminderDueNow: hasSchedule && remainingMs <= 0

    function formatRemaining(ms) {
        const totalSeconds = Math.floor(ms / 1000);
        const hours = Math.floor(totalSeconds / 3600);
        const minutes = Math.floor(totalSeconds / 60) % 60;
        const seconds = totalSeconds % 60;
        if (hours > 0) {
            return i18nc("@info countdown, hours and zero-padded minutes", "%1h %2m", hours, String(minutes).padStart(2, '0'));
        }
        return String(minutes).padStart(2, '0') + ":" + String(seconds).padStart(2, '0');
    }

    Widgets.PageSection {
        Widgets.CountdownRing {
            Layout.alignment: Qt.AlignHCenter
            // Never wider than the column, so it still fits a narrow phone.
            Layout.preferredWidth: Math.min(implicitWidth, parent.width)
            Layout.preferredHeight: Layout.preferredWidth
            // Can exceed 1 when a reminder was pulled to the next morning's
            // window start; the ring just shows full then.
            fraction: root.totalMs <= 0 ? 0 : root.remainingMs / root.totalMs
            timeLabel: root.reminderDueNow ? i18nc("@info countdown", "Now") : root.formatRemaining(root.remainingMs)
            subLabel: root.reminderDueNow ? i18nc("@info countdown subtitle", "reminder due") : i18nc("@info countdown subtitle", "until next reminder")
        }

        Widgets.SummaryCard {
            iconSource: "qrc:/icons/water.svg"
            heading: i18nc("@info today's credited total", "%1 ml today", Hydration.todayMl)
            // Coffee and tea count below their volume; spelled out so the
            // credited figure doesn't look like lost entries.
            note: Hydration.todayPouredMl !== Hydration.todayMl ? i18nc("@info", "from %1 ml of drinks", Hydration.todayPouredMl) : ""
        }

        Widgets.BeverageQuickAdd {
            Layout.fillWidth: true
            onAdd: (ml, kind) => Hydration.logDrink(ml, kind)
        }
    }

    FormCard.FormHeader {
        title: i18nc("@title:group", "History")
    }

    Widgets.HistoryList {
        editable: true
        emptyText: i18nc("@info placeholder", "No drinks logged yet.")
        entries: {
            root.minuteTick; // re-evaluates the relative times once a minute
            return Hydration.entries.map(entry => ({
                id: entry.id,
                icon: entry.icon,
                volumeMl: entry.volumeMl,
                title: i18nc("@item amount in millilitres", "%1 ml", entry.volumeMl),
                // Shows what actually counted, so a 250 ml coffee crediting
                // 200 ml isn't mistaken for a bug.
                subtitle: entry.creditedMl !== entry.volumeMl
                    ? i18nc("@info drink kind · relative time · credited amount", "%1 · %2 · %3 ml credited", entry.label, AppUtils.relativeTime(entry.timestamp), entry.creditedMl)
                    : i18nc("@info drink kind · relative time", "%1 · %2", entry.label, AppUtils.relativeTime(entry.timestamp))
            }));
        }
        onEditRequested: entry => {
            editDialog.entryId = entry.id;
            editDialog.initialValue = entry.volumeMl;
            editDialog.open();
        }
        onDeleteRequested: entry => Hydration.removeEntry(entry.id)
    }

    FormCard.FormHeader {
        title: i18nc("@title:group", "Trends")
    }

    Widgets.PageSection {
        Layout.bottomMargin: Kirigami.Units.gridUnit

        Widgets.HistoryChart {
            points: Hydration.trend
            unit: i18nc("@label unit", "ml")
            goalLine: Hydration.dailyGoalMl
        }
    }

    Widgets.AmountDialog {
        id: editDialog
        property string entryId
        title: i18nc("@title:dialog", "Edit amount")
        acceptText: i18nc("@action:button", "Save")
        onAmountConfirmed: ml => Hydration.editEntry(entryId, ml)
    }
}

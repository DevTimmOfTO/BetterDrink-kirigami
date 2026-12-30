import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard

import org.kde.betterdrink

import "../widgets" as Widgets

// Leaderboard page: current and best streak, achievements, and friends'
// streaks exchanged as text codes: no accounts, no backend, nothing synced
// automatically. Mirrors lib/screens/leaderboard_screen.dart.
FormCard.FormCardPage {
    id: root

    title: i18nc("@title:window", "Leaderboard")

    actions: [
        Kirigami.Action {
            text: i18nc("@action:button", "Share your streak")
            icon.name: "document-share"
            onTriggered: shareDialog.open()
        },
        Kirigami.Action {
            text: i18nc("@action:button", "Add a friend")
            icon.name: "list-add-user"
            onTriggered: addFriendDialog.open()
        }
    ]

    property int minuteTick: 0
    Timer {
        interval: 60000
        running: true
        repeat: true
        onTriggered: root.minuteTick++
    }

    FormCard.FormHeader {
        title: i18nc("@title:group", "Your streaks")
    }

    Widgets.PageSection {
        Layout.topMargin: 0

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: Kirigami.Units.mediumSpacing

            Widgets.StatCard {
                iconSource: "qrc:/icons/flame.svg"
                caption: i18nc("@label", "Current streak")
                value: i18ncp("@info streak length", "%1 day", "%1 days", Leaderboard.currentStreak)
            }
            Widgets.StatCard {
                iconSource: "qrc:/icons/trophy.svg"
                caption: i18nc("@label", "Best streak")
                value: i18ncp("@info streak length", "%1 day", "%1 days", Leaderboard.bestStreak)
            }
        }
    }

    FormCard.FormHeader {
        title: i18nc("@title:group", "Achievements")
    }

    Widgets.PageSection {
        Layout.topMargin: 0

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: Kirigami.Units.mediumSpacing
            rowSpacing: Kirigami.Units.mediumSpacing

            Repeater {
                model: Leaderboard.achievements

                Widgets.StatCard {
                    required property var modelData

                    Layout.fillHeight: true
                    achievementLayout: true
                    iconSource: modelData.icon
                    value: modelData.title
                    caption: modelData.description
                    locked: !modelData.unlocked
                }
            }
        }
    }

    FormCard.FormHeader {
        title: i18nc("@title:group", "Friends")
    }

    FormCard.FormSectionText {
        text: i18nc("@info", "Compare streaks by sharing a code — nothing here syncs automatically, so re-share to refresh.")
    }

    Widgets.HistoryList {
        Layout.bottomMargin: Kirigami.Units.gridUnit
        emptyText: i18nc("@info placeholder", "No friends imported yet.")
        entries: {
            root.minuteTick;
            return Leaderboard.friends.map(friendSnapshot => ({
                id: friendSnapshot.id,
                title: friendSnapshot.displayName,
                // Always says when it was imported, so stale data reads as stale.
                subtitle: i18nc("@info friend's streaks and when they were imported", "current: %1 · best: %2 · imported %3", friendSnapshot.currentStreak, friendSnapshot.bestStreak, AppUtils.relativeTime(friendSnapshot.importedAt))
            }));
        }
        onDeleteRequested: entry => Leaderboard.removeFriend(entry.id)
    }

    Widgets.ShareStreakDialog {
        id: shareDialog
        onCodeCopied: applicationWindow().showPassiveNotification(i18nc("@info", "Code copied"))
    }

    Widgets.AddFriendDialog {
        id: addFriendDialog
        onInvalidCode: applicationWindow().showPassiveNotification(i18nc("@info", "That code doesn't look right — check it and try again."))
    }
}

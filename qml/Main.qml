import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.notification as KNotify

import org.kde.betterdrink

// Root window. The Flutter reference switches its five tabs with a bottom
// NavigationBar; the Kirigami equivalent is a NavigationTabBar at the
// bottom on a phone, and a sidebar (GlobalDrawer) once the window is wide
// enough, as KDE's own convergent apps do. Pages come from a PagePool, so
// each keeps its state (scroll position, an open serving panel) while
// another is shown, like the Flutter app's IndexedStack.
Kirigami.ApplicationWindow {
    id: root

    title: i18nc("@title:window", "BetterDrink")

    width: Kirigami.Units.gridUnit * 24
    height: Kirigami.Units.gridUnit * 42
    minimumWidth: Kirigami.Units.gridUnit * 18
    minimumHeight: Kirigami.Units.gridUnit * 20

    readonly property bool wide: width >= Kirigami.Units.gridUnit * 40

    Kirigami.PagePool {
        id: pagePool
    }

    readonly property list<Kirigami.PagePoolAction> pageActions: [
        Kirigami.PagePoolAction {
            text: i18nc("@action:button navigation", "Hydration")
            icon.source: "qrc:/icons/water.svg"
            pagePool: pagePool
            page: Qt.resolvedUrl("screens/HydrationScreen.qml")
        },
        Kirigami.PagePoolAction {
            text: i18nc("@action:button navigation", "Sugar")
            icon.source: "qrc:/icons/soda.svg"
            pagePool: pagePool
            page: Qt.resolvedUrl("screens/SugarScreen.qml")
        },
        Kirigami.PagePoolAction {
            text: i18nc("@action:button navigation", "Alcohol")
            icon.source: "qrc:/icons/wine.svg"
            pagePool: pagePool
            page: Qt.resolvedUrl("screens/AlcoholScreen.qml")
        },
        Kirigami.PagePoolAction {
            // Shorter than the page's own title ("Leaderboard"), which
            // wraps onto two lines in a phone-width tab bar.
            text: i18nc("@action:button navigation, keep short", "Streaks")
            icon.source: "qrc:/icons/trophy.svg"
            pagePool: pagePool
            page: Qt.resolvedUrl("screens/LeaderboardScreen.qml")
        },
        Kirigami.PagePoolAction {
            text: i18nc("@action:button navigation", "Settings")
            icon.name: "settings-configure"
            pagePool: pagePool
            page: Qt.resolvedUrl("screens/SettingsScreen.qml")
        }
    ]

    // For tooling (see main.cpp's screenshot mode): shows page `index`.
    function showPage(index: int) {
        pageActions[index].trigger();
    }

    pageStack.initialPage: pagePool.loadPage(pageActions[0].page)
    pageStack.globalToolBar.style: Kirigami.ApplicationHeaderStyle.ToolBar
    pageStack.globalToolBar.showNavigationButtons: Kirigami.ApplicationHeaderStyle.NoNavigationButtons

    // Wide windows: a sidebar with the same destinations.
    globalDrawer: Kirigami.GlobalDrawer {
        enabled: root.wide
        modal: false
        collapsible: false
        handleVisible: false
        drawerOpen: root.wide
        width: Kirigami.Units.gridUnit * 12
        title: i18nc("@title:window", "BetterDrink")
        titleIcon: "org.kde.betterdrink"
        isMenu: false
        actions: root.pageActions
    }

    // Narrow windows and phones: a tab bar at the bottom.
    footer: Kirigami.NavigationTabBar {
        id: tabBar
        visible: !root.wide
        actions: root.pageActions

        // The BetterDrink style's accent stripe along the top edge, after
        // the Flutter app's Glass Deck style. Parented to the bar itself so
        // it overlays the bar rather than becoming one of its tabs.
        Rectangle {
            parent: tabBar
            anchors {
                top: parent.top
                left: parent.left
                right: parent.right
            }
            height: Math.round(Kirigami.Units.smallSpacing * 0.75)
            visible: Style.branded
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: Style.stripeColors[0] }
                GradientStop { position: 0.35; color: Style.stripeColors[1] }
                GradientStop { position: 0.7; color: Style.stripeColors[2] }
                GradientStop { position: 1.0; color: Style.stripeColors[3] }
            }
        }
    }

    Component.onCompleted: {
        // Arms the countdown, reusing a still-future stored reminder time.
        Hydration.ensureScheduled();

        // POST_NOTIFICATIONS (Android 13+): KNotification's own permission
        // flow. On desktop Linux checkPermission() just reports true.
        if (!KNotify.NotificationPermission.checkPermission()) {
            KNotify.NotificationPermission.requestPermission(function () {});
        }

        // No-op outside Android; see AndroidPermissions::requestExactAlarmPermission().
        AndroidPermissions.requestExactAlarmPermission();
    }

    // Shows the system notification when a reminder comes due. At window
    // level so it fires whichever page is visible.
    Connections {
        target: Hydration
        function onReminderDue() {
            reminderNotification.text = Hydration.notificationMessage;
            reminderNotification.sendEvent();
        }
    }

    Connections {
        target: Leaderboard
        function onAchievementsUnlocked(titles) {
            root.showPassiveNotification(i18nc("@info %1 is a list of achievement titles", "Achievement unlocked: %1", titles.join(", ")));
        }
    }

    KNotify.Notification {
        id: reminderNotification
        componentName: "betterdrink-kirigami"
        eventId: "reminder"
        title: i18nc("@title notification", "Stay hydrated 💧")
        iconName: "org.kde.betterdrink"

        // Rough edge: this callback calls straight back into Hydration, which
        // only works while the app process is alive (the only case this app
        // schedules for, see HydrationBackend::armTimer()). The Flutter
        // reference can re-enter a killed process through a background
        // isolate entry point; KNotification has no equivalent, so treat
        // "Drank it" as working only while the app runs.
        actions: [
            KNotify.NotificationAction {
                label: i18nc("@action:button notification", "Drank it 💧")
                onActivated: Hydration.logDrink(Hydration.quickConfirmMl, "water")
            }
        ]
    }
}

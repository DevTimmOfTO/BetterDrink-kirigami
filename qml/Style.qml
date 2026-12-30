pragma Singleton

import QtQuick

import org.kde.betterdrink

// The few colors and shapes the app's own widgets use beyond what the
// active KDE color scheme provides. With the default "KDE" style nearly
// everything comes from Kirigami.Theme, so the app looks like the rest of
// the system; the "BetterDrink" style additionally uses the Flutter app's
// logo colors for the countdown ring and an accent stripe, and rounder
// cards. (Its teal page and control colors come from the bundled color
// scheme, see AppearanceBackend.)
QtObject {
    readonly property bool branded: Appearance.branded

    // The water drop in data/org.kde.betterdrink.svg.
    readonly property color dropLight: "#7CE9EF"
    readonly property color dropMid: "#2BB6C4"
    readonly property color dropDeep: "#0E6E86"
    readonly property color deckDeep: "#134A57"

    // Drawn above the navigation bar in the BetterDrink style.
    readonly property var stripeColors: [dropLight, dropMid, dropDeep, deckDeep]
}

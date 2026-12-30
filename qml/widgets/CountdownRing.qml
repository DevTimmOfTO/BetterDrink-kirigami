import QtQuick
import org.kde.kirigami as Kirigami

import org.kde.betterdrink

// A depleting circular progress ring: starts full and shrinks toward zero
// as `fraction` approaches zero. Used for the reminder countdown on the
// Hydration page and the blood-alcohol countdown on the Alcohol page.
//
// The QML/Canvas counterpart of lib/widgets/countdown_ring.dart's
// CustomPainter: a track circle plus a swept, gradient-colored arc starting
// at 12 o'clock. With the KDE style it's colored from Kirigami.Theme, so it
// follows the system accent and light/dark scheme; the BetterDrink style
// uses the logo's water-drop gradient instead.
//
// Canvas is always CPU-rasterized, on every platform. Fine here, since it
// only repaints once a second; a continuously animating ring would want a
// QtQuick.Shapes rewrite for low-end phones.
Item {
    id: root

    property real fraction: 0.0 // 0..1: how much of the ring is still "full"
    property string timeLabel: ""
    property string subLabel: ""

    implicitWidth: Kirigami.Units.gridUnit * 14
    implicitHeight: implicitWidth

    readonly property real ringStrokeWidth: Kirigami.Units.gridUnit * 0.8

    Canvas {
        id: canvas
        anchors.fill: parent
        antialiasing: true

        property color trackColor: Kirigami.ColorUtils.tintWithAlpha(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, 0.1)
        property color progressStartColor: Style.branded ? Style.dropLight : Kirigami.Theme.highlightColor
        property color progressEndColor: Style.branded ? Style.dropDeep : Kirigami.Theme.positiveTextColor

        onTrackColorChanged: requestPaint()
        onProgressStartColorChanged: requestPaint()
        onProgressEndColorChanged: requestPaint()

        Connections {
            target: root
            function onFractionChanged() {
                canvas.requestPaint();
            }
        }

        onPaint: {
            const ctx = getContext("2d");
            ctx.reset();
            ctx.lineCap = "round";

            const cx = width / 2;
            const cy = height / 2;
            const radius = Math.min(width, height) / 2 - root.ringStrokeWidth / 2;

            ctx.beginPath();
            ctx.arc(cx, cy, radius, 0, 2 * Math.PI, false);
            ctx.strokeStyle = trackColor;
            ctx.lineWidth = root.ringStrokeWidth;
            ctx.stroke();

            if (root.fraction <= 0) {
                return;
            }

            // Starts at 12 o'clock and sweeps clockwise, like the Flutter
            // reference's drawArc(). createConicalGradient spans the whole
            // circle rather than just the arc, which looks close enough since
            // both start at the same angle.
            const startAngle = -Math.PI / 2;
            const sweep = 2 * Math.PI * Math.min(1, root.fraction);

            const gradient = ctx.createConicalGradient(cx, cy, startAngle);
            gradient.addColorStop(0, progressStartColor);
            gradient.addColorStop(1, progressEndColor);

            ctx.beginPath();
            ctx.arc(cx, cy, radius, startAngle, startAngle + sweep, false);
            ctx.strokeStyle = gradient;
            ctx.lineWidth = root.ringStrokeWidth;
            ctx.stroke();
        }
    }

    Column {
        anchors.centerIn: parent
        width: parent.width - root.ringStrokeWidth * 4
        spacing: Kirigami.Units.smallSpacing

        Kirigami.Heading {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            level: 1
            text: root.timeLabel
        }

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: root.subLabel
            color: Kirigami.Theme.disabledTextColor
            font: Kirigami.Theme.defaultFont
        }
    }
}

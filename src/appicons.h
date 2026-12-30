#pragma once

#include <QString>

// The app's own symbolic icons (icons/*.svg, compiled into the binary).
// Breeze has almost no drink icons, and Android has no icon theme at all
// (see the Android notes in README.md), so drinks and achievements use these;
// generic actions (edit, delete, settings) still use Breeze names.
// QML shows them with Kirigami.Icon { isMask: true }, which tints them
// with the current text or accent color like a Breeze symbolic icon.
inline QString appIcon(const char *name)
{
    return QStringLiteral("qrc:/icons/%1.svg").arg(QLatin1String(name));
}

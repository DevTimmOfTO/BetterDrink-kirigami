#pragma once

#include <QObject>
#include <QQmlEngine>

#include <KConfigGroup>

// App style and light/dark mode, exposed to QML as the `Appearance`
// singleton. The KDE counterpart of the Flutter reference's Appearance
// settings (lib/models/theme_preferences.dart), built on KDE color schemes
// rather than Material themes:
//
//  - style "kde" (the default) follows the system's color scheme, so the
//    app looks like every other KDE app; "betterdrink" switches to the
//    app's own teal color schemes (data/colorschemes/*.colors), taken from
//    the Flutter app's logo and seed color.
//  - colorMode "system", "light" or "dark". With the KDE style, light and
//    dark pick Breeze Light / Breeze Dark, the same way KDE apps such as
//    Kate or NeoChat offer a per-app color scheme.
//
// Color schemes are applied app-wide through KColorScheme, so every
// Kirigami and QtQuick Controls item follows them. That needs KDE's
// platform integration (Plasma desktop, Plasma Mobile); on Android the
// choice is stored but only the app's own widgets react to the style.
class AppearanceBackend : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Appearance)
    QML_SINGLETON

    Q_PROPERTY(QString style READ style WRITE setStyle NOTIFY appearanceChanged)
    Q_PROPERTY(QString colorMode READ colorMode WRITE setColorMode NOTIFY appearanceChanged)
    Q_PROPERTY(bool branded READ branded NOTIFY appearanceChanged)
    Q_PROPERTY(bool colorSchemesSupported READ colorSchemesSupported CONSTANT)

public:
    static AppearanceBackend *instance();
    static AppearanceBackend *create(QQmlEngine *, QJSEngine *);

    QString style() const;
    void setStyle(const QString &style);
    QString colorMode() const;
    void setColorMode(const QString &mode);
    bool branded() const;
    bool colorSchemesSupported() const;

    // Applies the stored choice. Called once at startup, before the QML
    // engine loads, so the first frame already has the right colors.
    void apply();

Q_SIGNALS:
    void appearanceChanged();

private:
    explicit AppearanceBackend(QObject *parent);

    KConfigGroup m_group;
};

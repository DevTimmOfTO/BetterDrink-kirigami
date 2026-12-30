#include "appearancebackend.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QModelIndex>
#include <QStandardPaths>
#include <QStyleHints>

#include "storage.h"

#ifdef BETTERDRINK_HAVE_COLORSCHEMES
#include <KColorScheme>
#include <KColorSchemeManager>
#include <KSharedConfig>
#endif

namespace
{

#ifdef BETTERDRINK_HAVE_COLORSCHEMES
// KConfig reads color schemes from real files, so the bundled ones are
// copied out of the binary's resources into the cache directory once.
QString bundledSchemePath(const QString &fileName)
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/colorschemes");
    const QString target = dir + QLatin1Char('/') + fileName;

    QFile source(QStringLiteral(":/colorschemes/") + fileName);
    if (!source.open(QIODevice::ReadOnly)) {
        return {};
    }
    const QByteArray contents = source.readAll();

    QFile existing(target);
    if (existing.open(QIODevice::ReadOnly) && existing.readAll() == contents) {
        return target;
    }
    existing.close();

    QDir().mkpath(dir);
    QFile out(target);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate) || out.write(contents) != contents.size()) {
        return {};
    }
    return target;
}

bool systemPrefersDark()
{
    const Qt::ColorScheme scheme = QGuiApplication::styleHints()->colorScheme();
    if (scheme != Qt::ColorScheme::Unknown) {
        return scheme == Qt::ColorScheme::Dark;
    }
    const KColorScheme system(QPalette::Active, KColorScheme::Window, KSharedConfig::openConfig(QStringLiteral("kdeglobals")));
    return system.background().color().lightness() < 128;
}

void activateSchemeFile(const QString &path)
{
    if (path.isEmpty()) {
        return;
    }
    // What KColorSchemeManager does for a scheme from its own list; done by
    // hand here because the bundled schemes aren't installed among the
    // system's (they'd show up in System Settings otherwise). Kirigami's
    // KDE platform theme reads KDE_COLOR_SCHEME_PATH to color its items.
    qApp->setProperty("KDE_COLOR_SCHEME_PATH", path);
    qApp->setPalette(KColorScheme::createApplicationPalette(KSharedConfig::openConfig(path, KConfig::SimpleConfig)));
}
#endif

}

AppearanceBackend *AppearanceBackend::instance()
{
    static AppearanceBackend *backend = new AppearanceBackend(QCoreApplication::instance());
    return backend;
}

AppearanceBackend *AppearanceBackend::create(QQmlEngine *, QJSEngine *)
{
    AppearanceBackend *backend = instance();
    QJSEngine::setObjectOwnership(backend, QJSEngine::CppOwnership);
    return backend;
}

AppearanceBackend::AppearanceBackend(QObject *parent)
    : QObject(parent)
    , m_group(Storage::group(QStringLiteral("Appearance")))
{
#ifdef BETTERDRINK_HAVE_COLORSCHEMES
    // "System" with the BetterDrink style picks its light or dark variant
    // to match the system, so follow the system when it switches.
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        if (colorMode() == QLatin1String("system") && branded()) {
            apply();
        }
    });
#endif
}

QString AppearanceBackend::style() const
{
    const QString stored = m_group.readEntry("Style", QStringLiteral("kde"));
    return stored == QLatin1String("betterdrink") ? stored : QStringLiteral("kde");
}

void AppearanceBackend::setStyle(const QString &style)
{
    if (style == this->style()) {
        return;
    }
    m_group.writeEntry("Style", style == QLatin1String("betterdrink") ? style : QStringLiteral("kde"));
    Storage::syncNow(m_group);
    apply();
    Q_EMIT appearanceChanged();
}

QString AppearanceBackend::colorMode() const
{
    const QString stored = m_group.readEntry("ColorMode", QStringLiteral("system"));
    return (stored == QLatin1String("light") || stored == QLatin1String("dark")) ? stored : QStringLiteral("system");
}

void AppearanceBackend::setColorMode(const QString &mode)
{
    if (mode == colorMode()) {
        return;
    }
    m_group.writeEntry("ColorMode", (mode == QLatin1String("light") || mode == QLatin1String("dark")) ? mode : QStringLiteral("system"));
    Storage::syncNow(m_group);
    apply();
    Q_EMIT appearanceChanged();
}

bool AppearanceBackend::branded() const
{
    return style() == QLatin1String("betterdrink");
}

bool AppearanceBackend::colorSchemesSupported() const
{
#ifdef BETTERDRINK_HAVE_COLORSCHEMES
    return true;
#else
    return false;
#endif
}

void AppearanceBackend::apply()
{
#ifdef BETTERDRINK_HAVE_COLORSCHEMES
    const QString mode = colorMode();
    if (branded()) {
        const bool dark = mode == QLatin1String("dark") || (mode == QLatin1String("system") && systemPrefersDark());
        activateSchemeFile(bundledSchemePath(dark ? QStringLiteral("BetterDrinkDark.colors") : QStringLiteral("BetterDrinkLight.colors")));
        return;
    }

    KColorSchemeManager *manager = KColorSchemeManager::instance();
    manager->setAutosaveChanges(false); // persisted in this app's own config instead
    if (mode == QLatin1String("light")) {
        manager->activateSchemeId(QStringLiteral("BreezeLight"));
    } else if (mode == QLatin1String("dark")) {
        manager->activateSchemeId(QStringLiteral("BreezeDark"));
    } else {
        manager->activateScheme(QModelIndex()); // the system's own scheme
    }
#endif
}

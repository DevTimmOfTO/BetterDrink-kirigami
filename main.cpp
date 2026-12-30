#include <functional>
#include <memory>

#include <QDir>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>

#ifdef Q_OS_ANDROID
#include <QGuiApplication>
#else
#include <QApplication>
#endif

#include <KAboutData>
#include <KLocalizedQmlContext>
#include <KLocalizedString>

#include "appearancebackend.h"

namespace
{

// Development aid: with BETTERDRINK_SCREENSHOT_DIR set, shows each page in
// turn, saves it as pageN.png in that directory, and quits (optionally at
// the window size in BETTERDRINK_SCREENSHOT_SIZE, as WIDTHxHEIGHT). Lets the UI be
// checked (and README screenshots be made) without clicking through it.
void runScreenshotMode(QQmlApplicationEngine &engine, const QString &dir)
{
    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
    if (!window) {
        return;
    }
    QDir().mkpath(dir);
    // Optional WIDTHxHEIGHT, e.g. a very tall window to capture whole pages.
    const QStringList size = qEnvironmentVariable("BETTERDRINK_SCREENSHOT_SIZE").split(QLatin1Char('x'));
    if (size.size() == 2) {
        window->resize(size[0].toInt(), size[1].toInt());
    }
    auto index = std::make_shared<int>(0);
    auto step = std::make_shared<std::function<void()>>();
    *step = [window, dir, index, step] {
        constexpr int pageCount = 5;
        if (*index >= pageCount) {
            QCoreApplication::quit();
            return;
        }
        QMetaObject::invokeMethod(window, "showPage", Q_ARG(int, *index));
        QTimer::singleShot(1500, window, [window, dir, index, step] {
            window->grabWindow().save(dir + QStringLiteral("/page%1.png").arg(*index));
            ++*index;
            (*step)();
        });
    };
    QTimer::singleShot(1500, window, *step);
}

}

// Bootstraps the QML engine: the C++ counterpart of lib/main.dart.
int main(int argc, char *argv[])
{
#ifdef Q_OS_ANDROID
    // KDE's touch-first QtQuick Controls style, as KDE's Android apps use.
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("org.kde.breeze"));
#else
    // QApplication rather than QGuiApplication: the KDE desktop style
    // (qqc2-desktop-style) draws QtQuick Controls with QStyle, which needs
    // it. Plasma and Plasma Mobile set their own style through the
    // environment; anywhere else, use KDE's desktop style rather than Qt's
    // plain default.
    QApplication app(argc, argv);
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }
#endif

    KLocalizedString::setApplicationDomain("betterdrink-kirigami");

    KAboutData aboutData(QStringLiteral("betterdrink-kirigami"),
                         i18n("BetterDrink"),
                         QStringLiteral("0.2.0"),
                         i18n("Stay hydrated, and keep an eye on sugar and alcohol."),
                         KAboutLicense::GPL_V3,
                         i18n("(c) 2026"));
    KAboutData::setApplicationData(aboutData);
    QGuiApplication::setDesktopFileName(QStringLiteral("org.kde.betterdrink"));
    QGuiApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("org.kde.betterdrink"), QIcon(QStringLiteral(":/org.kde.betterdrink.svg"))));

    // Before the engine loads, so the first frame has the chosen colors.
    AppearanceBackend::instance()->apply();

    QQmlApplicationEngine engine;
    KLocalization::setupLocalizedContext(&engine);
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        [] {
            QCoreApplication::exit(-1);
        },
        Qt::QueuedConnection);

    // Main.qml plus the QML_ELEMENT/QML_SINGLETON C++ types (Hydration,
    // Sugar, Alcohol, Leaderboard, Appearance, AppUtils, AndroidPermissions),
    // all registered under the module URI declared in CMakeLists.txt.
    engine.loadFromModule("org.kde.betterdrink", "Main");
    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    const QString screenshotDir = qEnvironmentVariable("BETTERDRINK_SCREENSHOT_DIR");
    if (!screenshotDir.isEmpty()) {
        runScreenshotMode(engine, screenshotDir);
    }

    return app.exec();
}

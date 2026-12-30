cmake_minimum_required(VERSION 3.16)

project(betterdrink-kirigami VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(ECM 6.0.0 REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)
include(KDECMakeSettings)
include(FeatureSummary)

# KF6Kirigami itself requires Qt6 >= 6.9 (its installed KF6KirigamiConfig.cmake
# calls find_dependency(Qt6Core 6.9.0)), so that floor is inherited here too.
set(QT_MIN_VERSION "6.9.0")
set(KF_MIN_VERSION "6.8.0") # KF6::I18nQml (KLocalization::setupLocalizedContext)

find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)
find_package(KF6 ${KF_MIN_VERSION} REQUIRED COMPONENTS
    CoreAddons   # KAboutData
    Config       # KConfig persistence in every backend
    I18n         # i18n(), and the po/ translations
    Kirigami     # QML import org.kde.kirigami
)

if(NOT ANDROID)
    # QApplication, which KDE's desktop QtQuick Controls style needs.
    find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Widgets)
    # App-wide KDE color schemes: Breeze Light/Dark and the bundled
    # BetterDrink schemes (src/appearancebackend.cpp).
    find_package(KF6 ${KF_MIN_VERSION} REQUIRED COMPONENTS ColorScheme)
    # Holding reminders back while the screen is locked
    # (src/screenlockwatcher.cpp). Optional: without it that setting is hidden.
    find_package(Qt6 ${QT_MIN_VERSION} COMPONENTS DBus)
endif()

# ---- The app's pure logic ---------------------------------------------------

# Scheduling, BAC/sugar math, trends, streaks, streak codes and entry JSON:
# plain Qt Core, no QML/KConfig, so the test suites in tests/ can link it
# without a GUI or a KDE runtime.
add_library(betterdrink_core STATIC
    src/core/hydrationmath.cpp
    src/core/entries.cpp
    src/core/calculators.cpp
    src/core/history.cpp
    src/core/streak.cpp
)
target_include_directories(betterdrink_core PUBLIC src/core)
target_link_libraries(betterdrink_core PUBLIC Qt6::Core)

# ---- The app ------------------------------------------------------------------

qt_add_executable(betterdrink-kirigami
    main.cpp
    src/storage.cpp
    src/screenlockwatcher.cpp
    src/hydrationbackend.cpp
    src/sugarbackend.cpp
    src/alcoholbackend.cpp
    src/leaderboardbackend.cpp
    src/appearancebackend.cpp
    src/apputils.cpp
    src/androidpermissions.cpp
)

# Current Qt defaults: the module lives under :/qt/qml/ (on the engine's
# default import path, so the binary finds it wherever it's run from), and
# each QML subdirectory gets its own qmldir.
qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

set_source_files_properties(qml/Style.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(betterdrink-kirigami
    URI org.kde.betterdrink
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/Style.qml
        qml/screens/HydrationScreen.qml
        qml/screens/SugarScreen.qml
        qml/screens/AlcoholScreen.qml
        qml/screens/LeaderboardScreen.qml
        qml/screens/SettingsScreen.qml
        qml/widgets/AddFriendDialog.qml
        qml/widgets/AlcoholHelpDialog.qml
        qml/widgets/AmountDialog.qml
        qml/widgets/BeverageQuickAdd.qml
        qml/widgets/CountdownRing.qml
        qml/widgets/CustomDrinkDialog.qml
        qml/widgets/HistoryChart.qml
        qml/widgets/HistoryList.qml
        qml/widgets/PageSection.qml
        qml/widgets/PresetGrid.qml
        qml/widgets/ShareStreakDialog.qml
        qml/widgets/StatCard.qml
        qml/widgets/SummaryCard.qml
)

# The app's own symbolic icons (see src/appicons.h), its logo for the window
# icon when it isn't installed, and the BetterDrink color schemes.
qt_add_resources(betterdrink-kirigami "assets"
    PREFIX "/"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        icons/beer.svg
        icons/bottle.svg
        icons/cocktail.svg
        icons/coffee.svg
        icons/energy.svg
        icons/flag.svg
        icons/flame.svg
        icons/juice.svg
        icons/shot.svg
        icons/soda.svg
        icons/sparkling.svg
        icons/tea.svg
        icons/trophy.svg
        icons/water.svg
        icons/wine.svg
)
qt_add_resources(betterdrink-kirigami "branding"
    PREFIX "/"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/data"
    FILES
        data/org.kde.betterdrink.svg
        data/colorschemes/BetterDrinkLight.colors
        data/colorschemes/BetterDrinkDark.colors
)

target_link_libraries(betterdrink-kirigami PRIVATE
    betterdrink_core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    KF6::CoreAddons
    KF6::ConfigCore
    KF6::I18n
    KF6::I18nQml
    KF6::Kirigami
)

target_include_directories(betterdrink-kirigami PRIVATE src)

if(NOT ANDROID)
    target_link_libraries(betterdrink-kirigami PRIVATE Qt6::Widgets KF6::ColorScheme)
    target_compile_definitions(betterdrink-kirigami PRIVATE BETTERDRINK_HAVE_COLORSCHEMES)
    if(TARGET Qt6::DBus)
        target_link_libraries(betterdrink-kirigami PRIVATE Qt6::DBus)
        target_compile_definitions(betterdrink-kirigami PRIVATE BETTERDRINK_HAVE_DBUS)
    endif()

    # Linux desktop and Linux phones (Plasma Mobile): install the binary plus
    # the files a Plasma session looks for. The .desktop file puts the app in
    # the launcher (its basename must match setDesktopFileName() in main.cpp),
    # the .notifyrc tells KNotification about the "reminder" event that
    # qml/Main.qml sends (componentName "betterdrink-kirigami"), and the
    # metainfo file is what Discover / app stores read.
    install(TARGETS betterdrink-kirigami ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
    install(FILES data/org.kde.betterdrink.desktop DESTINATION ${KDE_INSTALL_APPDIR})
    install(FILES data/betterdrink-kirigami.notifyrc DESTINATION ${KDE_INSTALL_KNOTIFYRCDIR})
    install(FILES data/org.kde.betterdrink.metainfo.xml DESTINATION ${KDE_INSTALL_METAINFODIR})
    install(FILES data/org.kde.betterdrink.svg
        DESTINATION ${KDE_INSTALL_FULL_ICONDIR}/hicolor/scalable/apps)
endif()

# Translations: po/<lang>/betterdrink-kirigami.po, compiled and installed
# by KI18n's standard macro (the same layout KDE's translation teams use).
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/po")
    ki18n_install(po)
endif()

if(ANDROID)
    # Notifications isn't linked from C++ on any platform: the reminder and
    # its "Drank it" action are QML (org.kde.notification), see
    # qml/Main.qml. It's find_package()'d here, Android-only, so its CMake
    # package registers the QML plugin target qt_import_qml_plugins() needs
    # to statically link it into the APK.
    find_package(KF6Notifications ${KF_MIN_VERSION} REQUIRED)

    # On Android the app is a loadable module, and KDECMakeSettings drops the
    # "lib" prefix from those (right for plugins); androiddeployqt and the
    # Java loader expect libbetterdrink-kirigami_<abi>.so.
    set_target_properties(betterdrink-kirigami PROPERTIES PREFIX "lib")

    # Qt 6.11 requires API 28 (Android 9) as the floor; target the API level
    # Google Play currently asks for.
    set_property(TARGET betterdrink-kirigami PROPERTY QT_ANDROID_MIN_SDK_VERSION 28)
    set_property(TARGET betterdrink-kirigami PROPERTY QT_ANDROID_TARGET_SDK_VERSION 35)

    # Tells androiddeployqt where the KDE QML modules (Kirigami, FormCard,
    # org.kde.notification, ...) are, so it bundles them into the APK.
    foreach(prefix IN LISTS CMAKE_PREFIX_PATH)
        if(IS_DIRECTORY "${prefix}/lib/qml")
            set_property(TARGET betterdrink-kirigami APPEND PROPERTY QT_QML_IMPORT_PATH "${prefix}/lib/qml")
        endif()
    endforeach()
    set_property(TARGET betterdrink-kirigami PROPERTY QT_ANDROID_PACKAGE_NAME "org.kde.betterdrink")
    # The package folder is a copy of android/ in the build tree, so the
    # build can add files to it: tools/android-build.sh puts the Breeze
    # icons collected below into its assets/, at the path Kirigami reads
    # them from on Android (assets:/qml/org/kde/kirigami/breeze-internal).
    # Qt 6 compiles QML modules into their libraries, so androiddeployqt
    # doesn't pick up loose files installed next to Kirigami's module.
    set(BETTERDRINK_ANDROID_PACKAGE_DIR "${CMAKE_BINARY_DIR}/android-package")
    file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/android/" DESTINATION "${BETTERDRINK_ANDROID_PACKAGE_DIR}")
    set_property(TARGET betterdrink-kirigami PROPERTY
        QT_ANDROID_PACKAGE_SOURCE_DIR "${BETTERDRINK_ANDROID_PACKAGE_DIR}")

    # Android has no icon theme, so the Breeze icons the QML names are
    # bundled into the APK (the app's own drink icons are already compiled
    # in, see qt_add_resources above). Keep this list in sync with the
    # icon.name / source: values used in qml/.
    kirigami_package_breeze_icons(ICONS
        checkmark
        document-edit
        document-save
        document-share
        edit-copy
        edit-delete
        edit-entry
        help-contextual
        list-add
        list-add-user
        lock
        office-chart-bar
        settings-configure
        view-calendar-day
    )

    # Statically links whichever QML plugins qmlimportscanner finds imported
    # from the QML_FILES above (QtQuick, Kirigami, org.kde.notification,
    # kirigami-addons' FormCard, ...) into the APK, as NeoChat and Tokodon
    # do. If a KDE QML type silently doesn't resolve on a device, start here.
    qt_import_qml_plugins(betterdrink-kirigami)
endif()

if(BUILD_TESTING AND NOT ANDROID)
    enable_testing()
    add_subdirectory(tests)
endif()

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)

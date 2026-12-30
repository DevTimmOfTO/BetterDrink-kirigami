#pragma once

#include <QObject>
#include <QQmlEngine>

// Android-only helper for the one permission KNotification's QML bindings
// don't already cover: SCHEDULE_EXACT_ALARM. POST_NOTIFICATIONS is instead
// requested from QML via org.kde.notification's NotificationPermission
// singleton (see qml/Main.qml), since that's KNotification's own runtime
// permission flow and there's no reason to duplicate it in hand-written JNI.
//
// On other platforms this class still exists (so QML can call it
// unconditionally) but every method is a no-op.
class AndroidPermissions : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit AndroidPermissions(QObject *parent = nullptr);

    // Opens Android's "Alarms & reminders" settings screen for this app so
    // the user can grant exact-alarm scheduling.
    //
    // Rough edge: as of Android 12 (API 31), SCHEDULE_EXACT_ALARM is granted
    // by default but can be revoked by the system/user; Android 13 (API 33)
    // tightened this further. There is no runtime permission *dialog* for
    // it like POST_NOTIFICATIONS gets — only this settings deep link
    // (ACTION_REQUEST_SCHEDULE_EXACT_ALARM). Unlike the Flutter reference
    // (flutter_local_notifications' requestExactAlarmsPermission(), which
    // wraps the same intent), this path is hand-rolled here since KF6 has
    // no equivalent wrapper, and it has not been exercised against a real
    // device from this environment — verify on-device before relying on it.
    Q_INVOKABLE void requestExactAlarmPermission();
};

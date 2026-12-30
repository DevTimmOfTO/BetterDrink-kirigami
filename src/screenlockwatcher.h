#pragma once

#include <QObject>

// Tracks whether the session's screen is locked, for the "Show on lock
// screen" setting: with it off, a reminder that comes due while locked is
// held back until the screen is unlocked.
//
// The Flutter reference does this with Android's notification visibility
// (VISIBILITY_SECRET). KNotification has no equivalent, so on Linux
// (Plasma desktop and Plasma Mobile) this asks the session's screen locker
// over D-Bus instead (org.freedesktop.ScreenSaver, which KDE's
// kscreenlocker implements). On Android, or without D-Bus, isSupported() is
// false and the setting is hidden.
class ScreenLockWatcher : public QObject
{
    Q_OBJECT

public:
    explicit ScreenLockWatcher(QObject *parent = nullptr);

    static bool isSupported();
    bool isLocked() const;

Q_SIGNALS:
    void unlocked();

private Q_SLOTS:
    void onActiveChanged(bool active);

private:
    bool m_locked = false;
};

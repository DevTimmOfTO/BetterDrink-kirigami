#include "screenlockwatcher.h"

#ifdef BETTERDRINK_HAVE_DBUS
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>

namespace
{
const QString screenSaverService = QStringLiteral("org.freedesktop.ScreenSaver");
const QString screenSaverPath = QStringLiteral("/ScreenSaver");
const QString screenSaverInterface = QStringLiteral("org.freedesktop.ScreenSaver");
}
#endif

ScreenLockWatcher::ScreenLockWatcher(QObject *parent)
    : QObject(parent)
{
#ifdef BETTERDRINK_HAVE_DBUS
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.connect(screenSaverService, screenSaverPath, screenSaverInterface, QStringLiteral("ActiveChanged"), this, SLOT(onActiveChanged(bool)));

    const QDBusMessage call = QDBusMessage::createMethodCall(screenSaverService, screenSaverPath, screenSaverInterface, QStringLiteral("GetActive"));
    const QDBusReply<bool> reply = bus.call(call, QDBus::Block, 500);
    m_locked = reply.isValid() && reply.value();
#endif
}

bool ScreenLockWatcher::isSupported()
{
#ifdef BETTERDRINK_HAVE_DBUS
    return QDBusConnection::sessionBus().isConnected();
#else
    return false;
#endif
}

bool ScreenLockWatcher::isLocked() const
{
    return m_locked;
}

void ScreenLockWatcher::onActiveChanged(bool active)
{
    const bool wasLocked = m_locked;
    m_locked = active;
    if (wasLocked && !active) {
        Q_EMIT unlocked();
    }
}

#include "storage.h"

#include <QCoreApplication>

DayWatcher *DayWatcher::instance()
{
    static DayWatcher *watcher = new DayWatcher(QCoreApplication::instance());
    return watcher;
}

DayWatcher::DayWatcher(QObject *parent)
    : QObject(parent)
    , m_today(QDate::currentDate())
{
    m_timer.setInterval(std::chrono::minutes(1));
    connect(&m_timer, &QTimer::timeout, this, [this] {
        const QDate today = QDate::currentDate();
        if (today != m_today) {
            m_today = today;
            Q_EMIT dayChanged();
        }
    });
    m_timer.start();
}

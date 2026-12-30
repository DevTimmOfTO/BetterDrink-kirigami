#pragma once

#include <QDate>
#include <QObject>
#include <QStringList>
#include <QTimer>

#include <KConfigGroup>
#include <KSharedConfig>
#include <kconfig_version.h>

#include "entries.h"
#include "history.h"

// KConfig-backed persistence shared by every backend. Each entry list is
// stored like the Flutter reference's shared_preferences string lists: one
// JSON object per list item, so a single corrupt item is skipped on load
// instead of losing the whole history (see BetterDrink::decodeJsonList()).
namespace Storage
{

// All of the app's state lives in its own config file
// (~/.config/betterdrink-kirigamirc on Linux), one group per backend.
inline KConfigGroup group(const QString &name)
{
    return KConfigGroup(KSharedConfig::openConfig(), name);
}

// Writes pending changes to disk now. KConfig 6.33 renamed sync() to
// syncNow(); both are supported since the Android toolchain may lag behind.
inline void syncNow(KConfigGroup &group)
{
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    group.syncNow();
#else
    group.sync();
#endif
}

// Every entry list keeps a 30-day window: older entries no longer affect
// a trend chart or the BAC estimate.
inline constexpr int retentionDays = 30;

template<typename T>
QList<T> loadEntries(const KConfigGroup &group, const char *key)
{
    const QList<T> decoded = BetterDrink::decodeJsonList<T>(group.readEntry(key, QStringList()));
    return BetterDrink::retainRecent(decoded, QDateTime::currentDateTime(), retentionDays);
}

template<typename T>
void saveEntries(KConfigGroup &group, const char *key, const QList<T> &entries)
{
    group.writeEntry(key, BetterDrink::encodeJsonList(entries));
    syncNow(group);
}

}

// Emits dayChanged() shortly after local midnight, so "today" totals,
// streaks and trend windows roll over even if the app sits open overnight
// without anything being logged. Polls once a minute instead of arming one
// long timer, since a timer on the monotonic clock doesn't advance while
// the device is suspended and would fire late after a night asleep.
class DayWatcher : public QObject
{
    Q_OBJECT

public:
    static DayWatcher *instance();

Q_SIGNALS:
    void dayChanged();

private:
    explicit DayWatcher(QObject *parent);

    QTimer m_timer;
    QDate m_today;
};

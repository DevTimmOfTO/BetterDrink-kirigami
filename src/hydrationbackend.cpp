#include "hydrationbackend.h"

#include <algorithm>
#include <chrono>

#include <QCoreApplication>
#include <QLocale>

#include <KLocalizedString>

#include "appicons.h"
#include "history.h"
#include "hydrationmath.h"
#include "leaderboardbackend.h"
#include "screenlockwatcher.h"
#include "storage.h"

using namespace BetterDrink;

namespace
{

// Older builds stored this literal as the message even when the user never
// changed it; treat it as "no custom message" so the default gets
// translated like every other string.
const QString legacyDefaultMessage = QStringLiteral("Time to drink some water \U0001F4A7");

QString beverageLabel(BeverageKind kind)
{
    switch (kind) {
    case BeverageKind::Water:
        return i18nc("@item drink kind", "Water");
    case BeverageKind::Coffee:
        return i18nc("@item drink kind", "Coffee");
    case BeverageKind::Tea:
        return i18nc("@item drink kind", "Tea");
    }
    return {};
}

QString beverageIcon(BeverageKind kind)
{
    switch (kind) {
    case BeverageKind::Water:
        return appIcon("water");
    case BeverageKind::Coffee:
        return appIcon("coffee");
    case BeverageKind::Tea:
        return appIcon("tea");
    }
    return {};
}

// Why a drink counts below its poured volume; empty for water. Only coffee
// is reliably caffeinated; herbal or fruit tea isn't, so tea points at
// logging those as water instead.
QString factorNote(BeverageKind kind)
{
    const int percent = qRound(hydrationFactor(kind) * 100);
    switch (kind) {
    case BeverageKind::Water:
        return {};
    case BeverageKind::Coffee:
        return i18nc("@info", "Coffee counts as %1% fluid — caffeine is mildly diuretic.", percent);
    case BeverageKind::Tea:
        return i18nc("@info", "Black and green tea count as %1% fluid — log herbal or fruit tea as water.", percent);
    }
    return {};
}

QVariantMap serving(const QString &label, int volumeMl)
{
    return {{QStringLiteral("label"), label}, {QStringLiteral("volumeMl"), volumeMl}};
}

}

HydrationBackend *HydrationBackend::instance()
{
    static HydrationBackend *backend = new HydrationBackend(QCoreApplication::instance());
    return backend;
}

HydrationBackend *HydrationBackend::create(QQmlEngine *, QJSEngine *)
{
    HydrationBackend *backend = instance();
    QJSEngine::setObjectOwnership(backend, QJSEngine::CppOwnership);
    return backend;
}

HydrationBackend::HydrationBackend(QObject *parent)
    : QObject(parent)
    , m_hydrationGroup(Storage::group(QStringLiteral("Hydration")))
    , m_settingsGroup(Storage::group(QStringLiteral("ReminderSettings")))
    , m_lockWatcher(new ScreenLockWatcher(this))
{
    m_reminderTimer.setSingleShot(true);
    connect(&m_reminderTimer, &QTimer::timeout, this, &HydrationBackend::handleReminderTimeout);

    connect(m_lockWatcher, &ScreenLockWatcher::unlocked, this, [this] {
        if (m_reminderHeldUntilUnlock) {
            m_reminderHeldUntilUnlock = false;
            Q_EMIT reminderDue();
        }
    });

    connect(DayWatcher::instance(), &DayWatcher::dayChanged, this, [this] {
        loadEntries(); // re-applies the retention window
        checkGoalOnDayChange();
        Q_EMIT entriesChanged();
    });

    loadEntries();
    checkGoalOnDayChange();
}

// ---- Settings ---------------------------------------------------------------

int HydrationBackend::intervalMinutes() const
{
    return m_settingsGroup.readEntry("IntervalMinutes", defaultIntervalMinutes);
}

int HydrationBackend::activeStartMinutes() const
{
    return m_settingsGroup.readEntry("ActiveStartMinutes", defaultActiveStartMinutes);
}

int HydrationBackend::activeEndMinutes() const
{
    return m_settingsGroup.readEntry("ActiveEndMinutes", defaultActiveEndMinutes);
}

QString HydrationBackend::notificationMessage() const
{
    const QString custom = customMessage();
    return custom.isEmpty() ? defaultMessage() : custom;
}

QString HydrationBackend::customMessage() const
{
    const QString stored = m_settingsGroup.readEntry("Message", QString()).trimmed();
    return stored == legacyDefaultMessage ? QString() : stored;
}

QString HydrationBackend::defaultMessage() const
{
    return i18nc("@info notification body", "Time to drink some water 💧");
}

int HydrationBackend::dailyGoalMl() const
{
    return m_settingsGroup.readEntry("DailyGoalMl", defaultDailyGoalMl);
}

bool HydrationBackend::showOnLockScreen() const
{
    return m_settingsGroup.readEntry("ShowOnLockScreen", true);
}

bool HydrationBackend::lockScreenOptionSupported() const
{
    return ScreenLockWatcher::isSupported();
}

QString HydrationBackend::validateSettings(int intervalMinutes, int activeStartMinutes, int activeEndMinutes, int dailyGoalMl) const
{
    if (intervalMinutes <= 0) {
        return i18nc("@info", "Enter a reminder interval in minutes");
    }
    if (activeStartMinutes >= activeEndMinutes) {
        return i18nc("@info", "Active start time must be before end time");
    }
    if (dailyGoalMl < minDailyGoalMlValue || dailyGoalMl > maxDailyGoalMlValue) {
        return i18nc("@info", "Enter a daily hydration goal between %1 and %2 ml", minDailyGoalMlValue, maxDailyGoalMlValue);
    }
    return {};
}

QString HydrationBackend::saveSettings(int intervalMinutes,
                                       int activeStartMinutes,
                                       int activeEndMinutes,
                                       const QString &message,
                                       int dailyGoalMl,
                                       bool showOnLockScreen)
{
    const QString error = validateSettings(intervalMinutes, activeStartMinutes, activeEndMinutes, dailyGoalMl);
    if (!error.isEmpty()) {
        return error;
    }

    m_settingsGroup.writeEntry("IntervalMinutes", intervalMinutes);
    m_settingsGroup.writeEntry("ActiveStartMinutes", activeStartMinutes);
    m_settingsGroup.writeEntry("ActiveEndMinutes", activeEndMinutes);
    m_settingsGroup.writeEntry("Message", message.trimmed());
    m_settingsGroup.writeEntry("DailyGoalMl", dailyGoalMl);
    m_settingsGroup.writeEntry("ShowOnLockScreen", showOnLockScreen);
    Storage::syncNow(m_settingsGroup);
    Q_EMIT settingsChanged();

    rescheduleFromNow();
    return {};
}

// ---- Entries ----------------------------------------------------------------

void HydrationBackend::loadEntries()
{
    if (!m_hydrationGroup.hasKey("Entries")) {
        migrateLegacyTotal();
    }
    m_entries = Storage::loadEntries<WaterEntry>(m_hydrationGroup, "Entries");
}

// Earlier builds kept a single running total for the day ("TodayMl") with
// no per-drink detail. Converted once into a synthetic entry so upgrading
// doesn't lose it, like HydrationService._migrateLegacyData() in the
// Flutter reference does for its own pre-entries format.
void HydrationBackend::migrateLegacyTotal()
{
    QList<WaterEntry> migrated;
    const int legacyMl = m_hydrationGroup.readEntry("TodayMl", 0);
    const QDate legacyDay = m_hydrationGroup.readEntry("LastResetDate", QDate());
    if (legacyMl > 0 && legacyDay.isValid()) {
        // Anchored at noon of that day (or now, if it was today) so it
        // can't land on the wrong side of midnight.
        const QDateTime when = legacyDay == QDate::currentDate() ? QDateTime::currentDateTime() : QDateTime(legacyDay, QTime(12, 0));
        migrated.append(WaterEntry{QStringLiteral("migrated_today"), legacyMl, when, BeverageKind::Water});
    }
    m_hydrationGroup.deleteEntry("TodayMl");
    Storage::saveEntries(m_hydrationGroup, "Entries", migrated);
}

void HydrationBackend::saveEntries()
{
    Storage::saveEntries(m_hydrationGroup, "Entries", m_entries);
    Q_EMIT entriesChanged();
}

QVariantList HydrationBackend::entries() const
{
    QVariantList list;
    list.reserve(m_entries.size());
    for (const WaterEntry &entry : m_entries) {
        list.append(QVariantMap{
            {QStringLiteral("id"), entry.id},
            {QStringLiteral("volumeMl"), entry.volumeMl},
            {QStringLiteral("creditedMl"), entry.creditedMl()},
            {QStringLiteral("kind"), beverageStorageKey(entry.kind)},
            {QStringLiteral("label"), beverageLabel(entry.kind)},
            {QStringLiteral("icon"), beverageIcon(entry.kind)},
            {QStringLiteral("timestamp"), entry.timestamp},
        });
    }
    return list;
}

int HydrationBackend::todayMl() const
{
    return creditedMlOn(m_entries, QDate::currentDate());
}

int HydrationBackend::todayPouredMl() const
{
    return pouredMlOn(m_entries, QDate::currentDate());
}

QVariantList HydrationBackend::trend() const
{
    QVariantList list;
    for (const ChartPoint &point : fillMissingDays(bucketWaterByDay(m_entries), trendWindowDays, QDate::currentDate())) {
        list.append(QVariantMap{
            {QStringLiteral("date"), point.date},
            {QStringLiteral("label"), QStringLiteral("%1/%2").arg(point.date.day()).arg(point.date.month())},
            {QStringLiteral("value"), point.value},
        });
    }
    return list;
}

QVariantList HydrationBackend::beverageKinds() const
{
    QVariantList list;
    for (const BeverageKind kind : {BeverageKind::Coffee, BeverageKind::Tea, BeverageKind::Water}) {
        list.append(QVariantMap{
            {QStringLiteral("key"), beverageStorageKey(kind)},
            {QStringLiteral("label"), beverageLabel(kind)},
            {QStringLiteral("icon"), beverageIcon(kind)},
            {QStringLiteral("factorNote"), factorNote(kind)},
        });
    }
    return list;
}

QVariantList HydrationBackend::servings(const QString &kind) const
{
    // Rough conventions, which is why "Custom" stays available beside them.
    switch (beverageFromStorageKey(kind)) {
    case BeverageKind::Coffee:
        return {serving(i18nc("@item serving size", "Espresso"), 60),
                serving(i18nc("@item serving size", "Cup"), 125),
                serving(i18nc("@item serving size", "Mug"), 250)};
    case BeverageKind::Tea:
        return {serving(i18nc("@item serving size", "Glass"), 200),
                serving(i18nc("@item serving size", "Mug"), 350),
                serving(i18nc("@item serving size", "Pot"), 500)};
    case BeverageKind::Water:
        return {serving(i18nc("@item serving size", "Glass"), 250),
                serving(i18nc("@item serving size", "Bottle"), 500),
                serving(i18nc("@item serving size", "Large bottle"), 750)};
    }
    return {};
}

void HydrationBackend::logDrink(int ml, const QString &kind)
{
    if (ml <= 0) {
        return;
    }
    // Runs the once-a-day goal check first, as HydrationService.logDrink()
    // does by way of loadEntries().
    checkGoalOnDayChange();

    m_entries.prepend(WaterEntry{newEntryId(), ml, QDateTime::currentDateTime(), beverageFromStorageKey(kind)});
    saveEntries();

    m_hydrationGroup.writeEntry("TotalDrinksLogged", totalDrinksLogged() + 1);
    Storage::syncNow(m_hydrationGroup);

    rescheduleFromNow();

    LeaderboardBackend *leaderboard = LeaderboardBackend::instance();
    leaderboard->recordDrink();
    leaderboard->checkAchievements(goalHitDays(), totalDrinksLogged());
}

void HydrationBackend::removeEntry(const QString &id)
{
    if (m_entries.removeIf([&id](const WaterEntry &entry) {
            return entry.id == id;
        })
        > 0) {
        saveEntries();
    }
}

void HydrationBackend::editEntry(const QString &id, int volumeMl)
{
    if (volumeMl <= 0) {
        return;
    }
    for (WaterEntry &entry : m_entries) {
        if (entry.id == id) {
            entry.volumeMl = volumeMl;
            saveEntries();
            return;
        }
    }
}

int HydrationBackend::goalHitDays() const
{
    return m_hydrationGroup.readEntry("GoalHitDays", 0);
}

int HydrationBackend::totalDrinksLogged() const
{
    return m_hydrationGroup.readEntry("TotalDrinksLogged", 0);
}

// Once per calendar day: if the previous checked day's credited total hit
// the goal, count it toward the goal-hit achievements. Run lazily whenever
// entries are touched, as in the Flutter reference.
void HydrationBackend::checkGoalOnDayChange()
{
    const QDate today = QDate::currentDate();
    const QDate lastChecked = m_hydrationGroup.readEntry("LastResetDate", QDate());
    if (lastChecked == today) {
        return;
    }
    if (lastChecked.isValid() && creditedMlOn(m_entries, lastChecked) >= dailyGoalMl()) {
        m_hydrationGroup.writeEntry("GoalHitDays", goalHitDays() + 1);
    }
    m_hydrationGroup.writeEntry("LastResetDate", today);
    Storage::syncNow(m_hydrationGroup);
}

// ---- Reminder schedule ------------------------------------------------------

QDateTime HydrationBackend::nextReminderAt() const
{
    return m_hydrationGroup.readEntry("NextReminderAt", QDateTime());
}

void HydrationBackend::ensureScheduled()
{
    const QDateTime stored = nextReminderAt();
    if (stored.isValid() && stored > QDateTime::currentDateTime()) {
        armTimer();
        return;
    }
    rescheduleFromNow();
}

void HydrationBackend::rescheduleFromNow()
{
    persistNextReminderAt(HydrationMath::computeNextReminder(QDateTime::currentDateTime(), intervalMinutes(), activeStartMinutes(), activeEndMinutes()));
    armTimer();
}

void HydrationBackend::persistNextReminderAt(const QDateTime &at)
{
    m_hydrationGroup.writeEntry("NextReminderAt", at);
    Storage::syncNow(m_hydrationGroup);
    Q_EMIT nextReminderAtChanged();
}

void HydrationBackend::armTimer()
{
    // Reminders only fire while this process is alive: KNotification has no
    // deferred-delivery API to hand a future time to (unlike the Flutter
    // reference's flutter_local_notifications, which schedules OS alarms
    // that survive the app being closed). See "Limitations" in README.md.
    //
    // Re-checked at least once a minute rather than armed once for the full
    // interval: a QTimer runs on the monotonic clock, which stands still
    // while the device is suspended, so one long timer would fire late
    // after the phone wakes up.
    using namespace std::chrono;
    const qint64 msecs = QDateTime::currentDateTime().msecsTo(nextReminderAt());
    m_reminderTimer.start(milliseconds(std::clamp<qint64>(msecs, 0, duration_cast<milliseconds>(minutes(1)).count())));
}

void HydrationBackend::handleReminderTimeout()
{
    const QDateTime now = QDateTime::currentDateTime();
    const QDateTime due = nextReminderAt();
    if (due.isValid() && due > now) {
        armTimer(); // just a once-a-minute re-check
        return;
    }

    // Keep the series going on its own, the way the Flutter reference's
    // batch of pre-scheduled reminders does: the next reminder follows on
    // from this one, not from the next drink, and occurrences missed while
    // the device slept are skipped rather than delivered in a burst.
    const QDateTime from = due.isValid() ? due : now;
    persistNextReminderAt(HydrationMath::nextReminderAfter(from, now, intervalMinutes(), activeStartMinutes(), activeEndMinutes()));
    armTimer();
    presentReminder();
}

void HydrationBackend::presentReminder()
{
    if (!showOnLockScreen() && m_lockWatcher->isLocked()) {
        m_reminderHeldUntilUnlock = true;
        return;
    }
    Q_EMIT reminderDue();
}

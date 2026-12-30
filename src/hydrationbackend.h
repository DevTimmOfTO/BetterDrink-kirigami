#pragma once

#include <QDateTime>
#include <QObject>
#include <QQmlEngine>
#include <QTimer>
#include <QVariantList>

#include <KConfigGroup>

#include "entries.h"

class ScreenLockWatcher;

// The Hydration page's state, exposed to QML as the `Hydration` singleton:
// logged drinks (water, coffee, tea), today's credited total, the 14-day
// trend, reminder settings and the countdown to the next reminder.
//
// C++ counterpart of these Flutter pieces, collapsed into one QObject since
// a Kirigami app has no Riverpod-style provider layer to split them across:
// lib/services/{hydration_service,settings_service}.dart,
// lib/providers/{hydration_provider,hydration_entries_provider,
// settings_provider}.dart and the scheduling half of
// lib/services/notification_service.dart.
class HydrationBackend : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Hydration)
    QML_SINGLETON

    Q_PROPERTY(int intervalMinutes READ intervalMinutes NOTIFY settingsChanged)
    Q_PROPERTY(int activeStartMinutes READ activeStartMinutes NOTIFY settingsChanged)
    Q_PROPERTY(int activeEndMinutes READ activeEndMinutes NOTIFY settingsChanged)
    // What the reminder actually says: the custom message, or the localized
    // default when none is set.
    Q_PROPERTY(QString notificationMessage READ notificationMessage NOTIFY settingsChanged)
    // The user's own message; empty when the default is used.
    Q_PROPERTY(QString customMessage READ customMessage NOTIFY settingsChanged)
    Q_PROPERTY(QString defaultMessage READ defaultMessage CONSTANT)
    Q_PROPERTY(int dailyGoalMl READ dailyGoalMl NOTIFY settingsChanged)
    Q_PROPERTY(int minDailyGoalMl READ minDailyGoalMl CONSTANT)
    Q_PROPERTY(int maxDailyGoalMl READ maxDailyGoalMl CONSTANT)
    Q_PROPERTY(bool showOnLockScreen READ showOnLockScreen NOTIFY settingsChanged)
    Q_PROPERTY(bool lockScreenOptionSupported READ lockScreenOptionSupported CONSTANT)

    // Newest first. Each item: {id, volumeMl, creditedMl, kind, label, icon, timestamp}.
    Q_PROPERTY(QVariantList entries READ entries NOTIFY entriesChanged)
    // Credited toward the goal (coffee and tea count below their volume)...
    Q_PROPERTY(int todayMl READ todayMl NOTIFY entriesChanged)
    // ...versus what was actually poured.
    Q_PROPERTY(int todayPouredMl READ todayPouredMl NOTIFY entriesChanged)
    // The last 14 days, oldest first. Each item: {date, label, value}.
    Q_PROPERTY(QVariantList trend READ trend NOTIFY entriesChanged)

    Q_PROPERTY(QDateTime nextReminderAt READ nextReminderAt NOTIFY nextReminderAtChanged)
    Q_PROPERTY(int quickConfirmMl READ quickConfirmMl CONSTANT)

    // Coffee, tea and water, in quick-add order. Each item: {key, label, icon, factorNote}.
    Q_PROPERTY(QVariantList beverageKinds READ beverageKinds CONSTANT)

public:
    static HydrationBackend *instance();
    static HydrationBackend *create(QQmlEngine *, QJSEngine *);

    // Mirrors ReminderSettings.defaults and its goal bounds in
    // lib/models/reminder_settings.dart.
    static constexpr int defaultIntervalMinutes = 60;
    static constexpr int defaultActiveStartMinutes = 8 * 60;
    static constexpr int defaultActiveEndMinutes = 22 * 60;
    static constexpr int defaultDailyGoalMl = 2000;
    static constexpr int minDailyGoalMlValue = 500;
    static constexpr int maxDailyGoalMlValue = 10000;

    // Amount logged by the notification's "Drank it" action, since the
    // notification has no room for an amount picker (_quickConfirmMl in
    // lib/services/notification_service.dart).
    static constexpr int quickConfirmMlValue = 250;

    // Trailing days shown in the Trends chart.
    static constexpr int trendWindowDays = 14;

    int intervalMinutes() const;
    int activeStartMinutes() const;
    int activeEndMinutes() const;
    QString notificationMessage() const;
    QString customMessage() const;
    QString defaultMessage() const;
    int dailyGoalMl() const;
    int minDailyGoalMl() const
    {
        return minDailyGoalMlValue;
    }
    int maxDailyGoalMl() const
    {
        return maxDailyGoalMlValue;
    }
    bool showOnLockScreen() const;
    bool lockScreenOptionSupported() const;
    QVariantList entries() const;
    int todayMl() const;
    int todayPouredMl() const;
    QVariantList trend() const;
    QDateTime nextReminderAt() const;
    int quickConfirmMl() const
    {
        return quickConfirmMlValue;
    }
    QVariantList beverageKinds() const;

    // Common serving sizes for a drink kind: [{label, volumeMl}]
    // (lib/data/beverage_servings.dart).
    Q_INVOKABLE QVariantList servings(const QString &kind) const;

    // Arms the countdown to the next reminder, reusing a still-future stored
    // time instead of resetting it on every launch. Call once at startup.
    Q_INVOKABLE void ensureScheduled();

    // Logs `ml` of `kind` now, counts it toward the streak and lifetime
    // total, restarts the countdown and checks for new achievements
    // (HydrationNotifier.logDrink() + HydrationService.logDrink()).
    Q_INVOKABLE void logDrink(int ml, const QString &kind = QStringLiteral("water"));

    Q_INVOKABLE void removeEntry(const QString &id);

    // Corrects an entry's amount. The drink kind is fixed at log time.
    Q_INVOKABLE void editEntry(const QString &id, int volumeMl);

    // Returns a user-facing error, or an empty string if the values are valid.
    Q_INVOKABLE QString validateSettings(int intervalMinutes, int activeStartMinutes, int activeEndMinutes, int dailyGoalMl) const;

    // Validates, persists and immediately reschedules, so changes take
    // effect right away. Returns validateSettings()'s error, if any.
    Q_INVOKABLE QString
    saveSettings(int intervalMinutes, int activeStartMinutes, int activeEndMinutes, const QString &message, int dailyGoalMl, bool showOnLockScreen);

    // Goal-hit day count and lifetime drink count, for achievements.
    int goalHitDays() const;
    int totalDrinksLogged() const;

Q_SIGNALS:
    void settingsChanged();
    void entriesChanged();
    void nextReminderAtChanged();

    // A reminder is due and should be shown now. QML owns presenting it
    // (qml/Main.qml), via KNotification's QML bindings.
    void reminderDue();

private:
    explicit HydrationBackend(QObject *parent);

    void loadEntries();
    void migrateLegacyTotal();
    void saveEntries();
    void checkGoalOnDayChange();
    void rescheduleFromNow();
    void armTimer();
    void handleReminderTimeout();
    void presentReminder();
    void persistNextReminderAt(const QDateTime &at);

    KConfigGroup m_hydrationGroup;
    KConfigGroup m_settingsGroup;
    QList<BetterDrink::WaterEntry> m_entries;
    QTimer m_reminderTimer;
    ScreenLockWatcher *m_lockWatcher = nullptr;
    bool m_reminderHeldUntilUnlock = false;
};

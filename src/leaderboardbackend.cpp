#include "leaderboardbackend.h"

#include <QCoreApplication>

#include <KLocalizedString>

#include "appicons.h"
#include "calculators.h"
#include "storage.h"

using namespace BetterDrink;

namespace
{

struct AchievementText {
    QString title;
    QString description;
    QString icon;
};

AchievementText achievementText(AchievementId id)
{
    switch (id) {
    case AchievementId::Streak3:
        return {i18nc("@title achievement", "3-day streak"), i18nc("@info achievement", "Log a drink on 3 days in a row."), appIcon("flame")};
    case AchievementId::Streak7:
        return {i18nc("@title achievement", "7-day streak"), i18nc("@info achievement", "Log a drink on 7 days in a row."), appIcon("flame")};
    case AchievementId::Streak30:
        return {i18nc("@title achievement", "30-day streak"), i18nc("@info achievement", "Log a drink on 30 days in a row."), appIcon("flame")};
    case AchievementId::GoalHit5:
        return {i18nc("@title achievement", "Goal getter"), i18nc("@info achievement", "Hit your daily hydration goal 5 times."), appIcon("flag")};
    case AchievementId::GoalHit30:
        return {i18nc("@title achievement", "Goal master"), i18nc("@info achievement", "Hit your daily hydration goal 30 times."), appIcon("flag")};
    case AchievementId::DrinksLogged50:
        return {i18nc("@title achievement", "Well hydrated"), i18nc("@info achievement", "Log 50 drinks in total."), appIcon("water")};
    }
    return {};
}

QSet<AchievementId> unlockedFrom(const QStringList &keys)
{
    QSet<AchievementId> unlocked;
    for (const QString &key : keys) {
        // Ids that no longer exist (removed in an update) are dropped.
        if (const auto id = achievementFromStorageKey(key)) {
            unlocked.insert(*id);
        }
    }
    return unlocked;
}

}

LeaderboardBackend *LeaderboardBackend::instance()
{
    static LeaderboardBackend *backend = new LeaderboardBackend(QCoreApplication::instance());
    return backend;
}

LeaderboardBackend *LeaderboardBackend::create(QQmlEngine *, QJSEngine *)
{
    LeaderboardBackend *backend = instance();
    QJSEngine::setObjectOwnership(backend, QJSEngine::CppOwnership);
    return backend;
}

LeaderboardBackend::LeaderboardBackend(QObject *parent)
    : QObject(parent)
    , m_streakGroup(Storage::group(QStringLiteral("Leaderboard")))
    , m_friendsGroup(Storage::group(QStringLiteral("Friends")))
{
    m_friends = decodeJsonList<FriendSnapshot>(m_friendsGroup.readEntry("Snapshots", QStringList()));

    // The displayed streak drops to 0 the day after a missed day.
    connect(DayWatcher::instance(), &DayWatcher::dayChanged, this, &LeaderboardBackend::streakChanged);
}

StreakState LeaderboardBackend::streakState() const
{
    return StreakState{
        m_streakGroup.readEntry("CurrentStreak", 0),
        m_streakGroup.readEntry("BestStreak", 0),
        m_streakGroup.readEntry("LastDate", QDate()),
    };
}

int LeaderboardBackend::currentStreak() const
{
    return effectiveCurrentStreak(streakState(), QDate::currentDate());
}

int LeaderboardBackend::bestStreak() const
{
    return streakState().best;
}

void LeaderboardBackend::recordDrink()
{
    const StreakState next = BetterDrink::recordDrink(streakState(), QDate::currentDate());
    m_streakGroup.writeEntry("CurrentStreak", next.current);
    m_streakGroup.writeEntry("BestStreak", next.best);
    m_streakGroup.writeEntry("LastDate", next.lastDate);
    Storage::syncNow(m_streakGroup);
    Q_EMIT streakChanged();
}

QVariantList LeaderboardBackend::achievements() const
{
    const QSet<AchievementId> unlocked = unlockedFrom(m_streakGroup.readEntry("UnlockedAchievements", QStringList()));
    QVariantList list;
    for (const AchievementId id : allAchievements()) {
        const AchievementText text = achievementText(id);
        list.append(QVariantMap{
            {QStringLiteral("id"), achievementStorageKey(id)},
            {QStringLiteral("title"), text.title},
            {QStringLiteral("description"), text.description},
            {QStringLiteral("icon"), text.icon},
            {QStringLiteral("unlocked"), unlocked.contains(id)},
        });
    }
    return list;
}

void LeaderboardBackend::checkAchievements(int goalHitDays, int totalDrinksLogged)
{
    const StreakState streak = streakState();
    const QSet<AchievementId> already = unlockedFrom(m_streakGroup.readEntry("UnlockedAchievements", QStringList()));
    const QSet<AchievementId> earned = evaluateAchievements(streak.current, streak.best, goalHitDays, totalDrinksLogged);
    const QSet<AchievementId> fresh = earned - already;
    if (fresh.isEmpty()) {
        return;
    }

    QStringList keys;
    QStringList titles;
    for (const AchievementId id : allAchievements()) {
        if (already.contains(id) || earned.contains(id)) {
            keys.append(achievementStorageKey(id));
        }
        if (fresh.contains(id)) {
            titles.append(achievementText(id).title);
        }
    }
    m_streakGroup.writeEntry("UnlockedAchievements", keys);
    Storage::syncNow(m_streakGroup);
    Q_EMIT achievementsChanged();
    Q_EMIT achievementsUnlocked(titles);
}

QVariantList LeaderboardBackend::friends() const
{
    QVariantList list;
    for (const FriendSnapshot &snapshot : m_friends) {
        list.append(QVariantMap{
            {QStringLiteral("id"), snapshot.id},
            {QStringLiteral("displayName"), snapshot.displayName},
            {QStringLiteral("currentStreak"), snapshot.currentStreak},
            {QStringLiteral("bestStreak"), snapshot.bestStreak},
            {QStringLiteral("importedAt"), snapshot.importedAt},
        });
    }
    return list;
}

QString LeaderboardBackend::ownDisplayName() const
{
    return m_friendsGroup.readEntry("OwnDisplayName", QString());
}

void LeaderboardBackend::rememberDisplayName(const QString &name)
{
    m_friendsGroup.writeEntry("OwnDisplayName", name.trimmed());
    Storage::syncNow(m_friendsGroup);
    Q_EMIT ownDisplayNameChanged();
}

QString LeaderboardBackend::streakCode(const QString &name) const
{
    const QString trimmed = name.trimmed();
    // Only offer codes a friend's app will accept.
    if (!isValidStreakName(trimmed)) {
        return {};
    }
    return encodeStreakCode(trimmed, currentStreak(), bestStreak(), QDateTime::currentDateTime());
}

bool LeaderboardBackend::importCode(const QString &code)
{
    StreakSnapshot snapshot;
    if (!decodeStreakCode(code, QDateTime::currentDateTime(), &snapshot)) {
        return false;
    }
    m_friends.prepend(FriendSnapshot{newEntryId(), snapshot.displayName, snapshot.currentStreak, snapshot.bestStreak, QDateTime::currentDateTime()});
    m_friendsGroup.writeEntry("Snapshots", encodeJsonList(m_friends));
    Storage::syncNow(m_friendsGroup);
    Q_EMIT friendsChanged();
    return true;
}

void LeaderboardBackend::removeFriend(const QString &id)
{
    if (m_friends.removeIf([&id](const FriendSnapshot &snapshot) {
            return snapshot.id == id;
        })
        > 0) {
        m_friendsGroup.writeEntry("Snapshots", encodeJsonList(m_friends));
        Storage::syncNow(m_friendsGroup);
        Q_EMIT friendsChanged();
    }
}

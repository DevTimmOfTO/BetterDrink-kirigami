#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QVariantList>

#include <KConfigGroup>

#include "entries.h"
#include "streak.h"

// The Leaderboard page's state, exposed to QML as the `Leaderboard`
// singleton: the drink-logging streak, achievements, and friends' streaks
// imported from share codes. Entirely local: "sharing" is copying a text
// code into any chat app and pasting a friend's code back, never a sync.
//
// Mirrors lib/services/{leaderboard_service,achievement_service,
// friends_service,streak_code}.dart and their providers.
class LeaderboardBackend : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Leaderboard)
    QML_SINGLETON

    Q_PROPERTY(int currentStreak READ currentStreak NOTIFY streakChanged)
    Q_PROPERTY(int bestStreak READ bestStreak NOTIFY streakChanged)
    // The full catalog. Each item: {id, title, description, icon, unlocked}.
    Q_PROPERTY(QVariantList achievements READ achievements NOTIFY achievementsChanged)
    // Most recently imported first. Each item: {id, displayName, currentStreak, bestStreak, importedAt}.
    Q_PROPERTY(QVariantList friends READ friends NOTIFY friendsChanged)
    // The name last used in a share code, remembered so it needn't be retyped.
    Q_PROPERTY(QString ownDisplayName READ ownDisplayName NOTIFY ownDisplayNameChanged)
    Q_PROPERTY(int maxNameLength READ maxNameLength CONSTANT)

public:
    static LeaderboardBackend *instance();
    static LeaderboardBackend *create(QQmlEngine *, QJSEngine *);

    int currentStreak() const;
    int bestStreak() const;
    QVariantList achievements() const;
    QVariantList friends() const;
    QString ownDisplayName() const;
    int maxNameLength() const
    {
        return BetterDrink::maxStreakNameLength;
    }

    // A share code for `name` and the current streak, or an empty string if
    // the name isn't one a friend's app would accept.
    Q_INVOKABLE QString streakCode(const QString &name) const;
    Q_INVOKABLE void rememberDisplayName(const QString &name);

    // Decodes and saves a friend's code. False if it's malformed.
    Q_INVOKABLE bool importCode(const QString &code);
    Q_INVOKABLE void removeFriend(const QString &id);

    // Called by HydrationBackend whenever a drink is logged.
    void recordDrink();

    // Unlocks whatever the stats now qualify for and announces anything
    // new through achievementsUnlocked().
    void checkAchievements(int goalHitDays, int totalDrinksLogged);

Q_SIGNALS:
    void streakChanged();
    void achievementsChanged();
    void friendsChanged();
    void ownDisplayNameChanged();

    // Titles of achievements unlocked just now, for a passive notification.
    void achievementsUnlocked(const QStringList &titles);

private:
    explicit LeaderboardBackend(QObject *parent);

    BetterDrink::StreakState streakState() const;

    KConfigGroup m_streakGroup;
    KConfigGroup m_friendsGroup;
    QList<BetterDrink::FriendSnapshot> m_friends;
};

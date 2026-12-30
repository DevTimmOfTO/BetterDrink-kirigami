#include "calculators.h"

#include <algorithm>
#include <cmath>

namespace BetterDrink
{

QString sexStorageKey(Sex sex)
{
    switch (sex) {
    case Sex::Male:
        return QStringLiteral("male");
    case Sex::Female:
        return QStringLiteral("female");
    case Sex::Other:
        return QStringLiteral("other");
    }
    return QStringLiteral("other");
}

Sex sexFromStorageKey(const QString &key)
{
    if (key == QLatin1String("male")) {
        return Sex::Male;
    }
    if (key == QLatin1String("female")) {
        return Sex::Female;
    }
    return Sex::Other;
}

double gramsOfAlcohol(double volumeMl, double abvPercent)
{
    return volumeMl * (abvPercent / 100.0) * ethanolDensityGPerMl;
}

double widmarkFactor(Sex sex)
{
    switch (sex) {
    case Sex::Male:
        return 0.68;
    case Sex::Female:
        return 0.55;
    case Sex::Other:
        return 0.615; // midpoint, used when sex isn't specified
    }
    return 0.615;
}

double estimateBac(const QList<AlcoholEntry> &drinks, const QDateTime &at, const UserProfile &profile)
{
    const double r = widmarkFactor(profile.sex);
    const double bodyWeightKg = profile.weightKg <= 0 ? 1.0 : profile.weightKg;

    double total = 0.0;
    for (const AlcoholEntry &drink : drinks) {
        if (drink.timestamp > at) {
            continue;
        }
        const double grams = gramsOfAlcohol(drink.volumeMl, drink.abvPercent);
        const double peak = grams / (bodyWeightKg * r);
        const double hoursSince = drink.timestamp.msecsTo(at) / 3600000.0;
        const double remaining = peak - eliminationRatePerHour * hoursSince;
        if (remaining > 0) {
            total += remaining;
        }
    }
    return total;
}

qint64 msecsToZeroBac(double bac)
{
    if (bac <= 0) {
        return 0;
    }
    return std::llround(bac / eliminationRatePerHour * 3600000.0);
}

double gramsOfSugar(double volumeMl, double sugarPer100ml)
{
    return volumeMl * sugarPer100ml / 100.0;
}

QList<AchievementId> allAchievements()
{
    return {
        AchievementId::Streak3,
        AchievementId::Streak7,
        AchievementId::Streak30,
        AchievementId::GoalHit5,
        AchievementId::GoalHit30,
        AchievementId::DrinksLogged50,
    };
}

QString achievementStorageKey(AchievementId id)
{
    switch (id) {
    case AchievementId::Streak3:
        return QStringLiteral("streak3");
    case AchievementId::Streak7:
        return QStringLiteral("streak7");
    case AchievementId::Streak30:
        return QStringLiteral("streak30");
    case AchievementId::GoalHit5:
        return QStringLiteral("goalHit5");
    case AchievementId::GoalHit30:
        return QStringLiteral("goalHit30");
    case AchievementId::DrinksLogged50:
        return QStringLiteral("drinksLogged50");
    }
    return {};
}

std::optional<AchievementId> achievementFromStorageKey(const QString &key)
{
    const auto all = allAchievements();
    const auto it = std::find_if(all.cbegin(), all.cend(), [&key](AchievementId id) {
        return achievementStorageKey(id) == key;
    });
    if (it == all.cend()) {
        return std::nullopt;
    }
    return *it;
}

QSet<AchievementId> evaluateAchievements(int currentStreak, int bestStreak, int goalHitDays, int totalDrinksLogged)
{
    const int longestStreak = std::max(currentStreak, bestStreak);
    QSet<AchievementId> unlocked;
    if (longestStreak >= 3) {
        unlocked.insert(AchievementId::Streak3);
    }
    if (longestStreak >= 7) {
        unlocked.insert(AchievementId::Streak7);
    }
    if (longestStreak >= 30) {
        unlocked.insert(AchievementId::Streak30);
    }
    if (goalHitDays >= 5) {
        unlocked.insert(AchievementId::GoalHit5);
    }
    if (goalHitDays >= 30) {
        unlocked.insert(AchievementId::GoalHit30);
    }
    if (totalDrinksLogged >= 50) {
        unlocked.insert(AchievementId::DrinksLogged50);
    }
    return unlocked;
}

}

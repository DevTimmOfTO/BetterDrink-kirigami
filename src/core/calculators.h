#pragma once

#include <QDateTime>
#include <QList>
#include <QSet>
#include <QString>

#include "entries.h"

// Pure calculators for the Sugar, Alcohol and Leaderboard pages. Mirrors
// lib/services/{alcohol_calculator,sugar_calculator,achievement_rules}.dart.
namespace BetterDrink
{

// ---- Alcohol -------------------------------------------------------------

// Biological sex, used only to pick a Widmark distribution factor.
enum class Sex {
    Male,
    Female,
    Other,
};

QString sexStorageKey(Sex sex);
Sex sexFromStorageKey(const QString &key); // falls back to Other

struct UserProfile {
    Sex sex = Sex::Other;
    int age = 30;
    double weightKg = 70;
};

// Average density of pure ethanol, in grams per millilitre.
inline constexpr double ethanolDensityGPerMl = 0.789;

// Average alcohol elimination rate, in permille BAC per hour: the
// population average used by the classic Widmark formula.
inline constexpr double eliminationRatePerHour = 0.15;

double gramsOfAlcohol(double volumeMl, double abvPercent);

// Widmark distribution factor: the fraction of body weight alcohol
// effectively distributes into.
double widmarkFactor(Sex sex);

// Estimated blood alcohol concentration (permille) at `at`, using the
// Widmark formula. Each drink is absorbed instantly at its own timestamp
// and then eliminated at a constant rate; a drink's contribution never goes
// negative on its own.
//
// A rough estimate for informational purposes only. Not medical advice,
// and never to be used to judge fitness to drive.
double estimateBac(const QList<AlcoholEntry> &drinks, const QDateTime &at, const UserProfile &profile);

// Milliseconds until `bac` (permille) reaches zero at the elimination rate.
qint64 msecsToZeroBac(double bac);

// ---- Sugar ---------------------------------------------------------------

double gramsOfSugar(double volumeMl, double sugarPer100ml);

// WHO's recommended daily limit for free sugars: under 10% of a roughly
// 2000 kcal adult diet, about 50 g/day. An informational guideline only.
inline constexpr double recommendedDailySugarLimitG = 50;

// ---- Achievements --------------------------------------------------------

// Every achievement in the catalog. Persisted by storageKey(), which
// matches the Flutter reference's AchievementId enum names.
enum class AchievementId {
    Streak3,
    Streak7,
    Streak30,
    GoalHit5,
    GoalHit30,
    DrinksLogged50,
};

QList<AchievementId> allAchievements();
QString achievementStorageKey(AchievementId id);
std::optional<AchievementId> achievementFromStorageKey(const QString &key);

// Which achievements should be unlocked given the current stats.
QSet<AchievementId> evaluateAchievements(int currentStreak, int bestStreak, int goalHitDays, int totalDrinksLogged);

}

inline size_t qHash(BetterDrink::AchievementId id, size_t seed = 0) noexcept
{
    return qHash(static_cast<int>(id), seed);
}

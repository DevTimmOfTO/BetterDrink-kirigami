#include <QTest>

#include "calculators.h"
#include "history.h"

using namespace BetterDrink;

// Mirrors test/alcohol_calculator_test.dart, test/sugar_calculator_test.dart
// and test/achievement_rules_test.dart from the Flutter reference.
class TestCalculators : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    // alcohol_calculator_test.dart
    void gramsOfAlcoholFromVolumeAndAbv();
    void bacAtMomentOfSingleDrinkEqualsPeak();
    void bacDecaysToZeroOnceEliminated();
    void bacSumsMultipleDrinks();
    void timeToZeroForNonPositiveBac();
    void timeToZeroAtEliminationRate();

    // sugar_calculator_test.dart
    void gramsOfSugarFromVolumeAndConcentration();
    void bucketSugarSumsSameDay();

    // achievement_rules_test.dart
    void unlocksNothingBelowThresholds();
    void streakUsesHigherOfCurrentAndBest();
    void goalHitAt5And30();
    void drinksLoggedAt50();
    void unlocksEverythingAtOnce();
    void achievementKeysRoundTrip();
};

namespace
{
const UserProfile maleProfile{Sex::Male, 30, 80};

AlcoholEntry beer(const QString &id, double volumeMl, const QDateTime &timestamp)
{
    return AlcoholEntry{id, QStringLiteral("Beer"), volumeMl, 5, timestamp};
}

QDateTime at(int day, int hour, int minute = 0)
{
    return QDateTime(QDate(2026, 1, day), QTime(hour, minute));
}
}

void TestCalculators::gramsOfAlcoholFromVolumeAndAbv()
{
    QVERIFY(qAbs(gramsOfAlcohol(500, 5) - 19.725) < 0.001);
}

void TestCalculators::bacAtMomentOfSingleDrinkEqualsPeak()
{
    const AlcoholEntry drink = beer(QStringLiteral("1"), 500, at(1, 20));
    const double expectedPeak = gramsOfAlcohol(500, 5) / (80 * widmarkFactor(Sex::Male));
    QVERIFY(qAbs(estimateBac({drink}, drink.timestamp, maleProfile) - expectedPeak) < 0.0001);
}

void TestCalculators::bacDecaysToZeroOnceEliminated()
{
    const AlcoholEntry drink = beer(QStringLiteral("1"), 330, at(1, 20));
    QCOMPARE(estimateBac({drink}, drink.timestamp.addSecs(24 * 3600), maleProfile), 0.0);
}

void TestCalculators::bacSumsMultipleDrinks()
{
    const AlcoholEntry first = beer(QStringLiteral("1"), 500, at(1, 20));
    const AlcoholEntry second = beer(QStringLiteral("2"), 500, at(1, 20, 30));
    const QDateTime when = at(1, 20, 30);

    const double combined = estimateBac({first, second}, when, maleProfile);
    const double firstAlone = estimateBac({first}, when, maleProfile);
    const double secondAlone = estimateBac({second}, when, maleProfile);
    QVERIFY(qAbs(combined - (firstAlone + secondAlone)) < 0.0001);
}

void TestCalculators::timeToZeroForNonPositiveBac()
{
    QCOMPARE(msecsToZeroBac(0), 0);
    QCOMPARE(msecsToZeroBac(-1), 0);
}

void TestCalculators::timeToZeroAtEliminationRate()
{
    const qint64 minutes = msecsToZeroBac(0.3) / 60000;
    QVERIFY(qAbs(minutes - 120) <= 1);
}

void TestCalculators::gramsOfSugarFromVolumeAndConcentration()
{
    QVERIFY(qAbs(gramsOfSugar(330, 10.6) - 34.98) < 0.001);
}

void TestCalculators::bucketSugarSumsSameDay()
{
    const QList<SugarEntry> drinks{
        {QStringLiteral("1"), QStringLiteral("Cola"), 330, 10.6, at(1, 9)},
        {QStringLiteral("2"), QStringLiteral("Lemonade"), 330, 9, at(1, 15)},
        {QStringLiteral("3"), QStringLiteral("Cola"), 330, 10.6, at(2, 9)},
    };
    const auto buckets = bucketSugarByDay(drinks);
    QVERIFY(qAbs(buckets.value(QStringLiteral("2026-01-01")) - (34.98 + 29.7)) < 0.001);
    QVERIFY(qAbs(buckets.value(QStringLiteral("2026-01-02")) - 34.98) < 0.001);
}

void TestCalculators::unlocksNothingBelowThresholds()
{
    QVERIFY(evaluateAchievements(1, 1, 0, 1).isEmpty());
}

void TestCalculators::streakUsesHigherOfCurrentAndBest()
{
    const QSet<AchievementId> expected{AchievementId::Streak3, AchievementId::Streak7};
    QCOMPARE(evaluateAchievements(2, 7, 0, 0), expected);
}

void TestCalculators::goalHitAt5And30()
{
    const QSet<AchievementId> expected{AchievementId::GoalHit5, AchievementId::GoalHit30};
    QCOMPARE(evaluateAchievements(0, 0, 30, 0), expected);
}

void TestCalculators::drinksLoggedAt50()
{
    QVERIFY(!evaluateAchievements(0, 0, 0, 49).contains(AchievementId::DrinksLogged50));
    QVERIFY(evaluateAchievements(0, 0, 0, 50).contains(AchievementId::DrinksLogged50));
}

void TestCalculators::unlocksEverythingAtOnce()
{
    const auto all = allAchievements();
    QCOMPARE(evaluateAchievements(30, 30, 30, 50), QSet<AchievementId>(all.cbegin(), all.cend()));
}

void TestCalculators::achievementKeysRoundTrip()
{
    // The stored keys are the Flutter app's enum names, so its unlock list
    // stays readable here.
    QCOMPARE(achievementStorageKey(AchievementId::DrinksLogged50), QStringLiteral("drinksLogged50"));
    for (const AchievementId id : allAchievements()) {
        QCOMPARE(achievementFromStorageKey(achievementStorageKey(id)), std::optional<AchievementId>(id));
    }
    QVERIFY(!achievementFromStorageKey(QStringLiteral("removedInAnUpdate")).has_value());
}

QTEST_GUILESS_MAIN(TestCalculators)
#include "calculators_test.moc"

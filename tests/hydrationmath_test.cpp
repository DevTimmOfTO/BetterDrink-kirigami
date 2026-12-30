#include <QTest>

#include "hydrationmath.h"

using namespace HydrationMath;

// Mirrors test/reminder_scheduler_test.dart from the Flutter reference
// implementation case-for-case, so the two scheduling implementations can
// be checked against each other directly.
class TestHydrationMath : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void keepsReminderInsideActiveWindow();
    void pushesLateNightReminderToNextWindowStart();
    void pushesEarlyMorningReminderUpToWindowStart();
    void treatsActiveEndBoundaryAsExclusive();
    void batchChainsOccurrences();
    void batchKeepsChainingAcrossWindowGap();
    void nextReminderAfterSkipsMissedOccurrences();
    void detectsNewDay();
};

namespace
{
constexpr int activeStart = 8 * 60; // 08:00
constexpr int activeEnd = 22 * 60; // 22:00

QDateTime at(int day, int hour, int minute = 0)
{
    return QDateTime(QDate(2026, 1, day), QTime(hour, minute));
}
}

void TestHydrationMath::keepsReminderInsideActiveWindow()
{
    QCOMPARE(computeNextReminder(at(1, 10), 45, activeStart, activeEnd), at(1, 10, 45));
}

void TestHydrationMath::pushesLateNightReminderToNextWindowStart()
{
    // 21:30 + 60 minutes = 22:30, which is past the 22:00 cutoff.
    QCOMPARE(computeNextReminder(at(1, 21, 30), 60, activeStart, activeEnd), at(2, 8));
}

void TestHydrationMath::pushesEarlyMorningReminderUpToWindowStart()
{
    // Simulates the app being opened at 3am after being closed overnight.
    QCOMPARE(computeNextReminder(at(1, 3), 30, activeStart, activeEnd), at(1, 8));
}

void TestHydrationMath::treatsActiveEndBoundaryAsExclusive()
{
    QCOMPARE(computeNextReminder(at(1, 21), 60, activeStart, activeEnd), at(2, 8));
}

void TestHydrationMath::batchChainsOccurrences()
{
    const QList<QDateTime> expected{at(1, 11), at(1, 12), at(1, 13), at(1, 14), at(1, 15)};
    QCOMPARE(computeReminderBatch(at(1, 10), 60, activeStart, activeEnd, 5), expected);
}

void TestHydrationMath::batchKeepsChainingAcrossWindowGap()
{
    // Last occurrence before the cutoff is 21:00; the next one jumps to the
    // following day's window start rather than stopping.
    const QList<QDateTime> expected{at(1, 21), at(2, 8), at(2, 9)};
    QCOMPARE(computeReminderBatch(at(1, 20), 60, activeStart, activeEnd, 3), expected);
}

void TestHydrationMath::nextReminderAfterSkipsMissedOccurrences()
{
    // The 11:00 reminder fires late, at 13:20 (e.g. the phone slept through
    // it): the countdown resumes at 14:00, not 12:00.
    QCOMPARE(nextReminderAfter(at(1, 11), at(1, 13, 20), 60, activeStart, activeEnd), at(1, 14));
    // On time: simply the next occurrence.
    QCOMPARE(nextReminderAfter(at(1, 11), at(1, 11), 60, activeStart, activeEnd), at(1, 12));
}

void TestHydrationMath::detectsNewDay()
{
    QVERIFY(isNewDay(QDate(), QDate(2026, 1, 1)));
    QVERIFY(!isNewDay(QDate(2026, 1, 1), QDate(2026, 1, 1)));
    QVERIFY(isNewDay(QDate(2026, 1, 1), QDate(2026, 1, 2)));
}

QTEST_GUILESS_MAIN(TestHydrationMath)
#include "hydrationmath_test.moc"

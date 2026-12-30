#include <QTest>

#include "calculators.h"
#include "history.h"

using namespace BetterDrink;

// Mirrors test/history_aggregator_test.dart, test/date_key_test.dart and
// test/json_list_test.dart from the Flutter reference.
class TestHistory : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    // date_key_test.dart
    void dateKeyIsZeroPadded();
    void dateKeyIgnoresTimeOfDay();

    // history_aggregator_test.dart: bucketWaterByDay
    void waterSumsSameDay();
    void waterSeparatesDays();
    void waterEmpty();
    void waterCreditsCoffeeAndTeaBelowVolume();

    // history_aggregator_test.dart: BeverageKind
    void waterCreditedInFull();
    void creditedVolumeRoundsToWholeMl();
    void unknownKindFallsBackToWater();
    void waterEntryRoundTripsThroughJson();
    void legacyEntryDecodesAsWater();

    // history_aggregator_test.dart: bucketDrinksByDay
    void drinksSumSameDay();
    void drinksSeparateDays();
    void drinksEmpty();

    // history_aggregator_test.dart: fillMissingDays
    void fillReturnsDaysEndingTodayOldestFirst();
    void fillUsesZeroForMissingDays();

    // json_list_test.dart
    void decodesEveryValidEntryInOrder();
    void skipsCorruptEntries();
    void emptyWhenNothingValid();

    // Retention + today's totals
    void retainRecentDropsOldAndSortsNewestFirst();
    void todayTotalsCreditedAndPoured();
};

namespace
{
QDateTime at(int day, int hour, int minute = 0)
{
    return QDateTime(QDate(2026, 1, day), QTime(hour, minute));
}

WaterEntry water(const QString &id, int volumeMl, const QDateTime &timestamp, BeverageKind kind = BeverageKind::Water)
{
    return WaterEntry{id, volumeMl, timestamp, kind};
}

QString toJsonString(const QJsonObject &object)
{
    return QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact));
}

const FriendSnapshot alex{QStringLiteral("1"), QStringLiteral("Alex"), 3, 7, QDateTime(QDate(2026, 1, 1), QTime(0, 0))};
}

void TestHistory::dateKeyIsZeroPadded()
{
    QCOMPARE(dateKey(QDate(2026, 1, 5)), QStringLiteral("2026-01-05"));
    QCOMPARE(dateKey(QDate(2026, 12, 31)), QStringLiteral("2026-12-31"));
}

void TestHistory::dateKeyIgnoresTimeOfDay()
{
    QCOMPARE(dateKey(QDateTime(QDate(2026, 3, 7), QTime(23, 59)).date()), QStringLiteral("2026-03-07"));
}

void TestHistory::waterSumsSameDay()
{
    const auto buckets = bucketWaterByDay({water(QStringLiteral("1"), 250, at(1, 8)), water(QStringLiteral("2"), 500, at(1, 14))});
    QCOMPARE(buckets, (QMap<QString, double>{{QStringLiteral("2026-01-01"), 750}}));
}

void TestHistory::waterSeparatesDays()
{
    const auto buckets = bucketWaterByDay({water(QStringLiteral("1"), 250, at(1, 8)), water(QStringLiteral("2"), 250, at(2, 8))});
    QCOMPARE(buckets.keys(), (QStringList{QStringLiteral("2026-01-01"), QStringLiteral("2026-01-02")}));
}

void TestHistory::waterEmpty()
{
    QVERIFY(bucketWaterByDay({}).isEmpty());
}

void TestHistory::waterCreditsCoffeeAndTeaBelowVolume()
{
    const auto buckets = bucketWaterByDay({
        water(QStringLiteral("1"), 250, at(1, 8), BeverageKind::Coffee),
        water(QStringLiteral("2"), 200, at(1, 10), BeverageKind::Tea),
        water(QStringLiteral("3"), 500, at(1, 14)),
    });
    // 250 * 0.8 + 200 * 0.9 + 500 * 1.0
    QCOMPARE(buckets, (QMap<QString, double>{{QStringLiteral("2026-01-01"), 880}}));
}

void TestHistory::waterCreditedInFull()
{
    QCOMPARE(hydrationMl(BeverageKind::Water, 500), 500);
}

void TestHistory::creditedVolumeRoundsToWholeMl()
{
    // 125 * 0.8 = 100 exactly; 175 * 0.9 = 157.5 rounds up.
    QCOMPARE(hydrationMl(BeverageKind::Coffee, 125), 100);
    QCOMPARE(hydrationMl(BeverageKind::Tea, 175), 158);
}

void TestHistory::unknownKindFallsBackToWater()
{
    QCOMPARE(beverageFromStorageKey(QString()), BeverageKind::Water);
    QCOMPARE(beverageFromStorageKey(QStringLiteral("nonsense")), BeverageKind::Water);
    QCOMPARE(beverageFromStorageKey(QStringLiteral("coffee")), BeverageKind::Coffee);
}

void TestHistory::waterEntryRoundTripsThroughJson()
{
    const WaterEntry entry = water(QStringLiteral("1"), 125, at(1, 8), BeverageKind::Tea);
    const auto restored = WaterEntry::fromJson(entry.toJson());
    QVERIFY(restored.has_value());
    QCOMPARE(restored->kind, BeverageKind::Tea);
    QCOMPARE(restored->volumeMl, 125);
    QCOMPARE(restored->timestamp, entry.timestamp);
}

void TestHistory::legacyEntryDecodesAsWater()
{
    const QJsonObject legacy{
        {QStringLiteral("id"), QStringLiteral("1")},
        {QStringLiteral("volumeMl"), 250},
        {QStringLiteral("timestamp"), at(1, 8).toMSecsSinceEpoch()},
    };
    const auto restored = WaterEntry::fromJson(legacy);
    QVERIFY(restored.has_value());
    QCOMPARE(restored->kind, BeverageKind::Water);
    QCOMPARE(restored->creditedMl(), 250);
}

void TestHistory::drinksSumSameDay()
{
    const auto buckets = bucketDrinksByDay({
        {QStringLiteral("1"), QStringLiteral("Beer"), 500, 5, at(1, 20)},
        {QStringLiteral("2"), QStringLiteral("Wine"), 150, 12, at(1, 22)},
    });
    const double expected = gramsOfAlcohol(500, 5) + gramsOfAlcohol(150, 12);
    QCOMPARE(buckets.size(), 1);
    QVERIFY(qAbs(buckets.value(QStringLiteral("2026-01-01")) - expected) < 0.0001);
}

void TestHistory::drinksSeparateDays()
{
    const auto buckets = bucketDrinksByDay({
        {QStringLiteral("1"), QStringLiteral("Beer"), 500, 5, at(1, 20)},
        {QStringLiteral("2"), QStringLiteral("Beer"), 500, 5, at(2, 20)},
    });
    QCOMPARE(buckets.keys(), (QStringList{QStringLiteral("2026-01-01"), QStringLiteral("2026-01-02")}));
}

void TestHistory::drinksEmpty()
{
    QVERIFY(bucketDrinksByDay({}).isEmpty());
}

void TestHistory::fillReturnsDaysEndingTodayOldestFirst()
{
    const auto points = fillMissingDays({}, 3, QDate(2026, 1, 10));
    QCOMPARE(points.size(), 3);
    QCOMPARE(points[0].date, QDate(2026, 1, 8));
    QCOMPARE(points[1].date, QDate(2026, 1, 9));
    QCOMPARE(points[2].date, QDate(2026, 1, 10));
}

void TestHistory::fillUsesZeroForMissingDays()
{
    const auto points = fillMissingDays({{QStringLiteral("2026-01-09"), 42.0}}, 3, QDate(2026, 1, 10));
    QCOMPARE(points[0].value, 0.0);
    QCOMPARE(points[1].value, 42.0);
    QCOMPARE(points[2].value, 0.0);
}

void TestHistory::decodesEveryValidEntryInOrder()
{
    const QString raw = toJsonString(alex.toJson());
    const auto decoded = decodeJsonList<FriendSnapshot>({raw, raw});
    QCOMPARE(decoded.size(), 2);
    QCOMPARE(decoded.first().displayName, QStringLiteral("Alex"));
    QCOMPARE(decoded.first().importedAt, QDateTime(QDate(2026, 1, 1), QTime(0, 0)));
}

void TestHistory::skipsCorruptEntries()
{
    const QString valid = toJsonString(alex.toJson());
    QJsonObject wrongType = alex.toJson();
    wrongType.insert(QStringLiteral("currentStreak"), QStringLiteral("three"));

    const QStringList raw{
        valid,
        QStringLiteral("{not json"),
        QStringLiteral("[1, 2, 3]"), // valid JSON, but not an object
        QStringLiteral("\"just a string\""),
        toJsonString({{QStringLiteral("id"), QStringLiteral("2")}, {QStringLiteral("displayName"), QStringLiteral("Sam")}}), // missing fields
        toJsonString(wrongType),
        valid,
    };
    const auto decoded = decodeJsonList<FriendSnapshot>(raw);
    QCOMPARE(decoded.size(), 2);
    for (const FriendSnapshot &friendSnapshot : decoded) {
        QCOMPARE(friendSnapshot.displayName, QStringLiteral("Alex"));
    }
}

void TestHistory::emptyWhenNothingValid()
{
    QVERIFY(decodeJsonList<WaterEntry>({}).isEmpty());
    QVERIFY(decodeJsonList<WaterEntry>({QString(), QStringLiteral("null")}).isEmpty());
}

void TestHistory::retainRecentDropsOldAndSortsNewestFirst()
{
    const QDateTime now = at(31, 12);
    const auto kept = retainRecent<WaterEntry>(
        {
            water(QStringLiteral("old"), 250, now.addDays(-31)),
            water(QStringLiteral("a"), 250, now.addDays(-2)),
            water(QStringLiteral("b"), 250, now.addSecs(-60)),
        },
        now,
        30);
    QCOMPARE(kept.size(), 2);
    QCOMPARE(kept[0].id, QStringLiteral("b"));
    QCOMPARE(kept[1].id, QStringLiteral("a"));
}

void TestHistory::todayTotalsCreditedAndPoured()
{
    const QList<WaterEntry> entries{
        water(QStringLiteral("1"), 250, at(5, 8), BeverageKind::Coffee),
        water(QStringLiteral("2"), 500, at(5, 12)),
        water(QStringLiteral("3"), 1000, at(4, 12)),
    };
    QCOMPARE(creditedMlOn(entries, QDate(2026, 1, 5)), 700);
    QCOMPARE(pouredMlOn(entries, QDate(2026, 1, 5)), 750);
}

QTEST_GUILESS_MAIN(TestHistory)
#include "history_test.moc"

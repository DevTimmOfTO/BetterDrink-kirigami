#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>

#include "streak.h"

using namespace BetterDrink;

// Mirrors test/streak_code_test.dart and test/leaderboard_service_test.dart
// from the Flutter reference.
class TestStreak : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    // leaderboard_service_test.dart (plus the rest of recordDrink's rules)
    void continuesYesterdaysStreak();
    void sameDayDrinkChangesNothing();
    void gapResetsToOne();
    void firstEverDrinkStartsAtOne();
    void effectiveStreakIsZeroAfterMissedDay();

    // streak_code_test.dart
    void roundTripsSnapshot();
    void trimsSurroundingWhitespace();
    void rejectsGarbage();
    void rejectsBase64ThatIsNotJson();
    void acceptsNormalCodeAndTrimsName();
    void countsEmojiAsOneCharacter();
    void rejectsBlankAndOverLongNames();
    void rejectsControlAndBidiCharacters();
    void rejectsImpossibleStreakValues();
    void rejectsAsOfOutOfRange();
    void rejectsNonIntegerValues();
    void rejectsOversizedInput();
    void isValidNameMatchesExport();
    void decodesFlutterGeneratedCode();
};

namespace
{
const QDateTime validationNow(QDate(2026, 6, 1), QTime(12, 0));

bool decodeWith(StreakSnapshot *out, const QString &name = QStringLiteral("Alex"), int current = 3, int best = 7, const QDateTime &asOf = validationNow)
{
    return decodeStreakCode(encodeStreakCode(name, current, best, asOf), validationNow, out);
}

bool accepts(const QString &name = QStringLiteral("Alex"), int current = 3, int best = 7, const QDateTime &asOf = validationNow)
{
    return decodeWith(nullptr, name, current, best, asOf);
}
}

void TestStreak::continuesYesterdaysStreak()
{
    // The Flutter test's scenario: an existing 15-day streak (best 20) whose
    // last drink was yesterday is extended, not reset.
    const QDate today(2026, 3, 10);
    const StreakState next = recordDrink(StreakState{15, 20, today.addDays(-1)}, today);
    QCOMPARE(next.current, 16);
    QCOMPARE(next.best, 20);
    QCOMPARE(next.lastDate, today);
}

void TestStreak::sameDayDrinkChangesNothing()
{
    const QDate today(2026, 3, 10);
    const StreakState next = recordDrink(StreakState{4, 9, today}, today);
    QCOMPARE(next.current, 4);
    QCOMPARE(next.best, 9);
}

void TestStreak::gapResetsToOne()
{
    const QDate today(2026, 3, 10);
    const StreakState next = recordDrink(StreakState{4, 9, today.addDays(-2)}, today);
    QCOMPARE(next.current, 1);
    QCOMPARE(next.best, 9);
}

void TestStreak::firstEverDrinkStartsAtOne()
{
    const StreakState next = recordDrink(StreakState{}, QDate(2026, 3, 10));
    QCOMPARE(next.current, 1);
    QCOMPARE(next.best, 1);
}

void TestStreak::effectiveStreakIsZeroAfterMissedDay()
{
    const QDate today(2026, 3, 10);
    QCOMPARE(effectiveCurrentStreak(StreakState{5, 5, today}, today), 5);
    QCOMPARE(effectiveCurrentStreak(StreakState{5, 5, today.addDays(-1)}, today), 5);
    QCOMPARE(effectiveCurrentStreak(StreakState{5, 5, today.addDays(-2)}, today), 0);
    QCOMPARE(effectiveCurrentStreak(StreakState{}, today), 0);
}

void TestStreak::roundTripsSnapshot()
{
    const QDateTime asOf(QDate(2026, 1, 1), QTime(12, 30));
    StreakSnapshot decoded;
    QVERIFY(decodeStreakCode(encodeStreakCode(QStringLiteral("Alex"), 5, 12, asOf), QDateTime::currentDateTime(), &decoded));
    QCOMPARE(decoded.displayName, QStringLiteral("Alex"));
    QCOMPARE(decoded.currentStreak, 5);
    QCOMPARE(decoded.bestStreak, 12);
    QCOMPARE(decoded.asOf, asOf);
}

void TestStreak::trimsSurroundingWhitespace()
{
    const QString code = encodeStreakCode(QStringLiteral("Sam"), 1, 1, QDateTime(QDate(2026, 1, 1), QTime(0, 0)));
    StreakSnapshot decoded;
    QVERIFY(decodeStreakCode(QStringLiteral("  ") + code + QStringLiteral("\n"), QDateTime::currentDateTime(), &decoded));
    QCOMPARE(decoded.displayName, QStringLiteral("Sam"));
}

void TestStreak::rejectsGarbage()
{
    QVERIFY(!decodeStreakCode(QStringLiteral("not a real code"), QDateTime::currentDateTime(), nullptr));
    QVERIFY(!decodeStreakCode(QString(), QDateTime::currentDateTime(), nullptr));
}

void TestStreak::rejectsBase64ThatIsNotJson()
{
    // Decodes to the plain text "hello world", not JSON.
    QVERIFY(!decodeStreakCode(QStringLiteral("aGVsbG8gd29ybGQ="), QDateTime::currentDateTime(), nullptr));
}

void TestStreak::acceptsNormalCodeAndTrimsName()
{
    StreakSnapshot snapshot;
    QVERIFY(decodeWith(&snapshot, QStringLiteral("  Alex  ")));
    QCOMPARE(snapshot.displayName, QStringLiteral("Alex"));
}

void TestStreak::countsEmojiAsOneCharacter()
{
    const QString family = QStringLiteral("👨‍👩‍👧");
    QVERIFY(accepts(QString(maxStreakNameLength - 1, QLatin1Char('A')) + family));
    QVERIFY(!accepts(QString(maxStreakNameLength, QLatin1Char('A')) + family));
}

void TestStreak::rejectsBlankAndOverLongNames()
{
    QVERIFY(!accepts(QStringLiteral("   ")));
    QVERIFY(!accepts(QString(maxStreakNameLength + 1, QLatin1Char('A'))));
}

void TestStreak::rejectsControlAndBidiCharacters()
{
    for (const char16_t codeUnit : {0x00, 0x0A, 0x1B, 0x85, 0x2028, 0x202E, 0x2066}) {
        const QString name = QStringLiteral("Al") + QChar(codeUnit) + QStringLiteral("ex");
        QVERIFY2(!accepts(name), qPrintable(QStringLiteral("U+%1").arg(int(codeUnit), 0, 16)));
    }
}

void TestStreak::rejectsImpossibleStreakValues()
{
    QVERIFY(!accepts(QStringLiteral("Alex"), -1, 7));
    QVERIFY(!accepts(QStringLiteral("Alex"), 8, 7));
    QVERIFY(!accepts(QStringLiteral("Alex"), 0, maxStreakDays + 1));
    QVERIFY(accepts(QStringLiteral("Alex"), maxStreakDays, maxStreakDays));
    QVERIFY(accepts(QStringLiteral("Alex"), 0, 0));
}

void TestStreak::rejectsAsOfOutOfRange()
{
    QVERIFY(!accepts(QStringLiteral("Alex"), 3, 7, QDateTime(QDate(2019, 12, 31), QTime(0, 0))));
    QVERIFY(!accepts(QStringLiteral("Alex"), 3, 7, validationNow.addDays(2)));
    QVERIFY(accepts(QStringLiteral("Alex"), 3, 7, validationNow.addSecs(23 * 3600)));
}

void TestStreak::rejectsNonIntegerValues()
{
    const QJsonObject payload{
        {QStringLiteral("n"), QStringLiteral("Alex")},
        {QStringLiteral("c"), QStringLiteral("3")},
        {QStringLiteral("b"), 7},
        {QStringLiteral("t"), validationNow.toMSecsSinceEpoch()},
    };
    const QString code = QString::fromLatin1(QJsonDocument(payload).toJson(QJsonDocument::Compact).toBase64(QByteArray::Base64UrlEncoding));
    QVERIFY(!decodeStreakCode(code, validationNow, nullptr));
}

void TestStreak::rejectsOversizedInput()
{
    QVERIFY(!decodeStreakCode(QString(5000, QLatin1Char('A')), validationNow, nullptr));
}

void TestStreak::isValidNameMatchesExport()
{
    QVERIFY(isValidStreakName(QStringLiteral("Sam")));
    QVERIFY(!isValidStreakName(QString()));
    QVERIFY(isValidStreakName(QString(maxStreakNameLength, QLatin1Char('A'))));
    QVERIFY(!isValidStreakName(QString(maxStreakNameLength + 1, QLatin1Char('A'))));
}

void TestStreak::decodesFlutterGeneratedCode()
{
    // What the Flutter app's encodeStreakCode() produces for
    // {"n":"Alex","c":5,"b":12,"t":1767267000000} (Dart keeps insertion
    // order; this implementation sorts keys). Friend codes work across both.
    const QString flutterCode = QString::fromLatin1(QByteArrayLiteral("{\"n\":\"Alex\",\"c\":5,\"b\":12,\"t\":1767267000000}").toBase64(QByteArray::Base64UrlEncoding));
    StreakSnapshot decoded;
    QVERIFY(decodeStreakCode(flutterCode, validationNow, &decoded));
    QCOMPARE(decoded.displayName, QStringLiteral("Alex"));
    QCOMPARE(decoded.currentStreak, 5);
    QCOMPARE(decoded.bestStreak, 12);
}

QTEST_GUILESS_MAIN(TestStreak)
#include "streak_test.moc"

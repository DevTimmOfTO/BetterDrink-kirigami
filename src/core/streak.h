#pragma once

#include <QDate>
#include <QDateTime>
#include <QString>

// Streak bookkeeping for the Leaderboard page, and the share codes friends
// exchange to compare streaks. Mirrors lib/services/leaderboard_service.dart
// (as a pure function rather than a stateful singleton) and
// lib/services/streak_code.dart.
namespace BetterDrink
{

struct StreakState {
    int current = 0;
    int best = 0;
    QDate lastDate; // last day a drink was logged; invalid if never
};

// Applies one logged drink on `today`: a second drink on the same day
// changes nothing, a drink the day after the last one extends the streak,
// and anything later starts over at 1.
StreakState recordDrink(StreakState state, const QDate &today);

// The streak as it stands on `today`. The stored counter only changes when
// a drink is logged, so after a missed day it would still show the old
// streak until the next drink resets it; this reports 0 instead, which is
// what "the streak resets if you miss a day" promises.
int effectiveCurrentStreak(const StreakState &state, const QDate &today);

// ---- Streak share codes -----------------------------------------------------

struct StreakSnapshot {
    QString displayName;
    int currentStreak = 0;
    int bestStreak = 0;
    QDateTime asOf;
};

// Longest display name a code may carry, in user-perceived characters
// (grapheme clusters), so an emoji counts as one.
inline constexpr int maxStreakNameLength = 30;

// Highest streak, in days, a code may claim.
inline constexpr int maxStreakDays = 10000;

// Not blank, at most maxStreakNameLength characters after trimming, and
// free of control, line-separator and bidi-override characters.
bool isValidStreakName(const QString &name);

// Packs a snapshot into a copyable text code: base64url of a small JSON
// object. Purely local; the same format as the Flutter app's codes, so the
// two apps can exchange them.
QString encodeStreakCode(const QString &displayName, int currentStreak, int bestStreak, const QDateTime &asOf);

// Inverse of encodeStreakCode(). Codes come from other people, so this
// never throws and validates the payload: a valid name,
// 0 <= current <= best <= maxStreakDays, and asOf between 2020 and one day
// after `now`. Returns false on anything malformed.
bool decodeStreakCode(const QString &code, const QDateTime &now, StreakSnapshot *out);

}

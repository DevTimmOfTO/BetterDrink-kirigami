#include "streak.h"

#include <algorithm>
#include <cmath>

#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QTextBoundaryFinder>

namespace BetterDrink
{

StreakState recordDrink(StreakState state, const QDate &today)
{
    if (state.lastDate == today) {
        return state; // already counted today
    }
    if (state.lastDate.isValid() && state.lastDate == today.addDays(-1)) {
        state.current += 1;
    } else {
        state.current = 1;
    }
    state.best = std::max(state.best, state.current);
    state.lastDate = today;
    return state;
}

int effectiveCurrentStreak(const StreakState &state, const QDate &today)
{
    if (!state.lastDate.isValid() || state.lastDate < today.addDays(-1)) {
        return 0;
    }
    return state.current;
}

namespace
{

// Longer than any code encodeStreakCode() produces for a valid name, so
// huge pasted text is rejected before it's decoded.
constexpr int maxCodeLength = 2000;

int graphemeCount(const QString &text)
{
    QTextBoundaryFinder finder(QTextBoundaryFinder::Grapheme, text);
    int count = 0;
    while (finder.toNextBoundary() != -1) {
        ++count;
    }
    return count;
}

const QRegularExpression &forbiddenNameChars()
{
    // Control characters and line/paragraph separators break the layout;
    // bidi overrides and isolates can make a name display as different
    // text than it contains.
    static const QRegularExpression re(QStringLiteral("[\\x{0000}-\\x{001F}\\x{007F}-\\x{009F}\\x{2028}\\x{2029}\\x{202A}-\\x{202E}\\x{2066}-\\x{2069}]"));
    return re;
}

bool readJsonInt(const QJsonObject &json, const QString &key, qint64 *out)
{
    const QJsonValue value = json.value(key);
    if (!value.isDouble()) {
        return false;
    }
    const double d = value.toDouble();
    if (!std::isfinite(d) || std::floor(d) != d) {
        return false;
    }
    *out = static_cast<qint64>(d);
    return true;
}

}

bool isValidStreakName(const QString &name)
{
    const QString trimmed = name.trimmed();
    return !trimmed.isEmpty() && graphemeCount(trimmed) <= maxStreakNameLength && !forbiddenNameChars().match(trimmed).hasMatch();
}

QString encodeStreakCode(const QString &displayName, int currentStreak, int bestStreak, const QDateTime &asOf)
{
    const QJsonObject json{
        {QStringLiteral("n"), displayName},
        {QStringLiteral("c"), currentStreak},
        {QStringLiteral("b"), bestStreak},
        {QStringLiteral("t"), asOf.toMSecsSinceEpoch()},
    };
    const QByteArray bytes = QJsonDocument(json).toJson(QJsonDocument::Compact);
    return QString::fromLatin1(bytes.toBase64(QByteArray::Base64UrlEncoding));
}

bool decodeStreakCode(const QString &code, const QDateTime &now, StreakSnapshot *out)
{
    const QString trimmedCode = code.trimmed();
    if (trimmedCode.isEmpty() || trimmedCode.size() > maxCodeLength) {
        return false;
    }

    const auto decoded = QByteArray::fromBase64Encoding(trimmedCode.toLatin1(), QByteArray::Base64UrlEncoding | QByteArray::AbortOnBase64DecodingErrors);
    if (!decoded) {
        return false;
    }

    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(*decoded, &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        return false;
    }
    const QJsonObject json = doc.object();

    const QJsonValue nameValue = json.value(QStringLiteral("n"));
    qint64 current = 0;
    qint64 best = 0;
    qint64 millis = 0;
    if (!nameValue.isString() || !readJsonInt(json, QStringLiteral("c"), &current) || !readJsonInt(json, QStringLiteral("b"), &best)
        || !readJsonInt(json, QStringLiteral("t"), &millis)) {
        return false;
    }

    const QString name = nameValue.toString().trimmed();
    const QDateTime asOf = QDateTime::fromMSecsSinceEpoch(millis);
    const QDateTime earliestAsOf(QDate(2020, 1, 1), QTime(0, 0));
    const QDateTime latestAsOf = now.addDays(1);

    if (!isValidStreakName(name) || current < 0 || current > best || best > maxStreakDays || asOf < earliestAsOf || asOf > latestAsOf) {
        return false;
    }

    if (out) {
        *out = StreakSnapshot{name, static_cast<int>(current), static_cast<int>(best), asOf};
    }
    return true;
}

}

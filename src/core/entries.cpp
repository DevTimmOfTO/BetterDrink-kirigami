#include "entries.h"

#include <chrono>
#include <cmath>

#include <QJsonValue>

namespace BetterDrink
{

namespace
{

// Dart's `json['x'] as int`: present, numeric and integral. QJsonValue
// stores every number as a double, so integrality is checked explicitly.
std::optional<qint64> readInt(const QJsonObject &json, const QString &key)
{
    const QJsonValue value = json.value(key);
    if (!value.isDouble()) {
        return std::nullopt;
    }
    const double d = value.toDouble();
    if (!std::isfinite(d) || std::floor(d) != d) {
        return std::nullopt;
    }
    return static_cast<qint64>(d);
}

// Dart's `(json['x'] as num).toDouble()`.
std::optional<double> readNumber(const QJsonObject &json, const QString &key)
{
    const QJsonValue value = json.value(key);
    if (!value.isDouble() || !std::isfinite(value.toDouble())) {
        return std::nullopt;
    }
    return value.toDouble();
}

std::optional<QString> readString(const QJsonObject &json, const QString &key)
{
    const QJsonValue value = json.value(key);
    if (!value.isString()) {
        return std::nullopt;
    }
    return value.toString();
}

std::optional<QDateTime> readTimestamp(const QJsonObject &json, const QString &key)
{
    const auto millis = readInt(json, key);
    if (!millis) {
        return std::nullopt;
    }
    return QDateTime::fromMSecsSinceEpoch(*millis);
}

}

double hydrationFactor(BeverageKind kind)
{
    switch (kind) {
    case BeverageKind::Water:
        return 1.0;
    case BeverageKind::Coffee:
        return 0.8;
    case BeverageKind::Tea:
        return 0.9;
    }
    return 1.0;
}

int hydrationMl(BeverageKind kind, int volumeMl)
{
    // Dart's double.round() rounds half away from zero, as std::lround does.
    return static_cast<int>(std::lround(volumeMl * hydrationFactor(kind)));
}

QString beverageStorageKey(BeverageKind kind)
{
    switch (kind) {
    case BeverageKind::Water:
        return QStringLiteral("water");
    case BeverageKind::Coffee:
        return QStringLiteral("coffee");
    case BeverageKind::Tea:
        return QStringLiteral("tea");
    }
    return QStringLiteral("water");
}

BeverageKind beverageFromStorageKey(const QString &key)
{
    if (key == QLatin1String("coffee")) {
        return BeverageKind::Coffee;
    }
    if (key == QLatin1String("tea")) {
        return BeverageKind::Tea;
    }
    return BeverageKind::Water;
}

QJsonObject WaterEntry::toJson() const
{
    return {
        {QStringLiteral("id"), id},
        {QStringLiteral("volumeMl"), volumeMl},
        {QStringLiteral("timestamp"), timestamp.toMSecsSinceEpoch()},
        {QStringLiteral("kind"), beverageStorageKey(kind)},
    };
}

std::optional<WaterEntry> WaterEntry::fromJson(const QJsonObject &json)
{
    const auto id = readString(json, QStringLiteral("id"));
    const auto volume = readNumber(json, QStringLiteral("volumeMl"));
    const auto timestamp = readTimestamp(json, QStringLiteral("timestamp"));
    if (!id || !volume || !timestamp) {
        return std::nullopt;
    }
    // "kind" is optional: entries from before drink kinds have none.
    const QJsonValue kind = json.value(QStringLiteral("kind"));
    if (!kind.isUndefined() && !kind.isNull() && !kind.isString()) {
        return std::nullopt;
    }
    return WaterEntry{*id, static_cast<int>(*volume), *timestamp, beverageFromStorageKey(kind.toString())};
}

QJsonObject SugarEntry::toJson() const
{
    return {
        {QStringLiteral("id"), id},
        {QStringLiteral("name"), name},
        {QStringLiteral("volumeMl"), volumeMl},
        {QStringLiteral("sugarPer100ml"), sugarPer100ml},
        {QStringLiteral("timestamp"), timestamp.toMSecsSinceEpoch()},
    };
}

std::optional<SugarEntry> SugarEntry::fromJson(const QJsonObject &json)
{
    const auto id = readString(json, QStringLiteral("id"));
    const auto name = readString(json, QStringLiteral("name"));
    const auto volume = readNumber(json, QStringLiteral("volumeMl"));
    const auto sugar = readNumber(json, QStringLiteral("sugarPer100ml"));
    const auto timestamp = readTimestamp(json, QStringLiteral("timestamp"));
    if (!id || !name || !volume || !sugar || !timestamp) {
        return std::nullopt;
    }
    return SugarEntry{*id, *name, *volume, *sugar, *timestamp};
}

QJsonObject AlcoholEntry::toJson() const
{
    return {
        {QStringLiteral("id"), id},
        {QStringLiteral("name"), name},
        {QStringLiteral("volumeMl"), volumeMl},
        {QStringLiteral("abvPercent"), abvPercent},
        {QStringLiteral("timestamp"), timestamp.toMSecsSinceEpoch()},
    };
}

std::optional<AlcoholEntry> AlcoholEntry::fromJson(const QJsonObject &json)
{
    const auto id = readString(json, QStringLiteral("id"));
    const auto name = readString(json, QStringLiteral("name"));
    const auto volume = readNumber(json, QStringLiteral("volumeMl"));
    const auto abv = readNumber(json, QStringLiteral("abvPercent"));
    const auto timestamp = readTimestamp(json, QStringLiteral("timestamp"));
    if (!id || !name || !volume || !abv || !timestamp) {
        return std::nullopt;
    }
    return AlcoholEntry{*id, *name, *volume, *abv, *timestamp};
}

QJsonObject FriendSnapshot::toJson() const
{
    return {
        {QStringLiteral("id"), id},
        {QStringLiteral("displayName"), displayName},
        {QStringLiteral("currentStreak"), currentStreak},
        {QStringLiteral("bestStreak"), bestStreak},
        {QStringLiteral("importedAt"), importedAt.toMSecsSinceEpoch()},
    };
}

std::optional<FriendSnapshot> FriendSnapshot::fromJson(const QJsonObject &json)
{
    const auto id = readString(json, QStringLiteral("id"));
    const auto name = readString(json, QStringLiteral("displayName"));
    const auto current = readInt(json, QStringLiteral("currentStreak"));
    const auto best = readInt(json, QStringLiteral("bestStreak"));
    const auto importedAt = readTimestamp(json, QStringLiteral("importedAt"));
    if (!id || !name || !current || !best || !importedAt) {
        return std::nullopt;
    }
    return FriendSnapshot{*id, *name, static_cast<int>(*current), static_cast<int>(*best), *importedAt};
}

QString newEntryId()
{
    using namespace std::chrono;
    static qint64 last = 0;
    qint64 micros = duration_cast<microseconds>(system_clock::now().time_since_epoch()).count();
    // Two entries logged within the same microsecond (e.g. a scripted
    // double tap) would otherwise collide; ids only need to be unique.
    if (micros <= last) {
        micros = last + 1;
    }
    last = micros;
    return QString::number(micros);
}

}

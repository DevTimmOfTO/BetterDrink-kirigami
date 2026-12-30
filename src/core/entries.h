#pragma once

#include <optional>

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

// Plain data records persisted by the backends, one JSON object per entry.
// Mirrors lib/models/{water_entry,sugar_entry,drink_entry,friend_snapshot}.dart
// in the Flutter reference, down to the JSON keys, so an entry list written
// by one implementation decodes in the other.
namespace BetterDrink
{

// A kind of non-alcoholic drink loggable on the Hydration page. Coffee and
// tea are credited below their poured volume, since caffeine is mildly
// diuretic: a pragmatic tracking convention, not a clinical measure
// (lib/models/beverage_kind.dart).
enum class BeverageKind {
    Water,
    Coffee,
    Tea,
};

double hydrationFactor(BeverageKind kind);

// Millilitres credited toward the daily goal for `volumeMl` poured.
int hydrationMl(BeverageKind kind, int volumeMl);

// Stable identifier written to storage ("water", "coffee", "tea").
QString beverageStorageKey(BeverageKind kind);

// Resolves a stored key, falling back to water: entries logged before
// drink kinds existed have no key at all and were all water.
BeverageKind beverageFromStorageKey(const QString &key);

struct WaterEntry {
    QString id;
    int volumeMl = 0; // poured, not credited
    QDateTime timestamp;
    BeverageKind kind = BeverageKind::Water;

    int creditedMl() const
    {
        return hydrationMl(kind, volumeMl);
    }

    QJsonObject toJson() const;
    static std::optional<WaterEntry> fromJson(const QJsonObject &json);
};

struct SugarEntry {
    QString id;
    QString name;
    double volumeMl = 0;
    double sugarPer100ml = 0; // grams per 100 ml, the sugar analogue of ABV%
    QDateTime timestamp;

    QJsonObject toJson() const;
    static std::optional<SugarEntry> fromJson(const QJsonObject &json);
};

struct AlcoholEntry {
    QString id;
    QString name;
    double volumeMl = 0;
    double abvPercent = 0;
    QDateTime timestamp;

    QJsonObject toJson() const;
    static std::optional<AlcoholEntry> fromJson(const QJsonObject &json);
};

// A friend's shared streak, imported from a streak code. A point-in-time
// copy, not live data.
struct FriendSnapshot {
    QString id;
    QString displayName;
    int currentStreak = 0;
    int bestStreak = 0;
    QDateTime importedAt;

    QJsonObject toJson() const;
    static std::optional<FriendSnapshot> fromJson(const QJsonObject &json);
};

// Decodes a list stored as one JSON object string per entry. An entry that
// isn't valid JSON, isn't an object, or doesn't have the expected fields and
// types is skipped instead of failing the whole list, so one corrupt entry
// can't make a whole history disappear (lib/services/json_list.dart).
template<typename T>
QList<T> decodeJsonList(const QStringList &raw)
{
    QList<T> result;
    result.reserve(raw.size());
    for (const QString &entry : raw) {
        const QJsonDocument doc = QJsonDocument::fromJson(entry.toUtf8());
        if (!doc.isObject()) {
            continue;
        }
        if (const auto decoded = T::fromJson(doc.object())) {
            result.append(*decoded);
        }
    }
    return result;
}

template<typename T>
QStringList encodeJsonList(const QList<T> &entries)
{
    QStringList result;
    result.reserve(entries.size());
    for (const T &entry : entries) {
        result.append(QString::fromUtf8(QJsonDocument(entry.toJson()).toJson(QJsonDocument::Compact)));
    }
    return result;
}

// A new, practically unique entry id (microseconds since the epoch, like
// the Flutter reference's DateTime.now().microsecondsSinceEpoch).
QString newEntryId();

}

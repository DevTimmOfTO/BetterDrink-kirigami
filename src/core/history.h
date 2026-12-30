#pragma once

#include <algorithm>

#include <QDate>
#include <QList>
#include <QMap>
#include <QString>

#include "entries.h"

// Day-bucketing for the Trends charts and today's totals. Mirrors
// lib/services/history_aggregator.dart and lib/services/date_key.dart.
namespace BetterDrink
{

// `YYYY-MM-DD`, zero-padded, ignoring the time of day.
QString dateKey(const QDate &date);

// Credited hydration ml per day: coffee and tea count at their reduced
// factor, so the chart matches what the daily goal is measured against.
QMap<QString, double> bucketWaterByDay(const QList<WaterEntry> &entries);

// Grams of pure alcohol per day.
QMap<QString, double> bucketDrinksByDay(const QList<AlcoholEntry> &drinks);

// Grams of sugar per day.
QMap<QString, double> bucketSugarByDay(const QList<SugarEntry> &drinks);

struct ChartPoint {
    QDate date;
    double value = 0;
};

// The last `days` days ending on `today`, oldest first, with zeros filled
// in for days without data: ready for direct chart consumption.
QList<ChartPoint> fillMissingDays(const QMap<QString, double> &buckets, int days, const QDate &today);

// Today's totals on the Hydration page.
int creditedMlOn(const QList<WaterEntry> &entries, const QDate &day);
int pouredMlOn(const QList<WaterEntry> &entries, const QDate &day);

// Drops entries older than `retentionDays` before `now` and sorts newest
// first: every entry list in the app keeps a 30-day window.
template<typename T>
QList<T> retainRecent(QList<T> entries, const QDateTime &now, int retentionDays)
{
    const QDateTime cutoff = now.addDays(-retentionDays);
    entries.removeIf([&cutoff](const T &entry) {
        return entry.timestamp <= cutoff;
    });
    std::sort(entries.begin(), entries.end(), [](const T &a, const T &b) {
        return a.timestamp > b.timestamp;
    });
    return entries;
}

}

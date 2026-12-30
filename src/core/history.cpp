#include "history.h"

#include "calculators.h"

namespace BetterDrink
{

QString dateKey(const QDate &date)
{
    return date.toString(QStringLiteral("yyyy-MM-dd"));
}

QMap<QString, double> bucketWaterByDay(const QList<WaterEntry> &entries)
{
    QMap<QString, double> buckets;
    for (const WaterEntry &entry : entries) {
        buckets[dateKey(entry.timestamp.date())] += entry.creditedMl();
    }
    return buckets;
}

QMap<QString, double> bucketDrinksByDay(const QList<AlcoholEntry> &drinks)
{
    QMap<QString, double> buckets;
    for (const AlcoholEntry &drink : drinks) {
        buckets[dateKey(drink.timestamp.date())] += gramsOfAlcohol(drink.volumeMl, drink.abvPercent);
    }
    return buckets;
}

QMap<QString, double> bucketSugarByDay(const QList<SugarEntry> &drinks)
{
    QMap<QString, double> buckets;
    for (const SugarEntry &drink : drinks) {
        buckets[dateKey(drink.timestamp.date())] += gramsOfSugar(drink.volumeMl, drink.sugarPer100ml);
    }
    return buckets;
}

QList<ChartPoint> fillMissingDays(const QMap<QString, double> &buckets, int days, const QDate &today)
{
    QList<ChartPoint> points;
    points.reserve(days);
    for (int i = days - 1; i >= 0; --i) {
        const QDate day = today.addDays(-i);
        points.append(ChartPoint{day, buckets.value(dateKey(day), 0.0)});
    }
    return points;
}

int creditedMlOn(const QList<WaterEntry> &entries, const QDate &day)
{
    int total = 0;
    for (const WaterEntry &entry : entries) {
        if (entry.timestamp.date() == day) {
            total += entry.creditedMl();
        }
    }
    return total;
}

int pouredMlOn(const QList<WaterEntry> &entries, const QDate &day)
{
    int total = 0;
    for (const WaterEntry &entry : entries) {
        if (entry.timestamp.date() == day) {
            total += entry.volumeMl;
        }
    }
    return total;
}

}

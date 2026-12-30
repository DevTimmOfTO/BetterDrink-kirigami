#include "sugarbackend.h"

#include <QCoreApplication>

#include <KLocalizedString>

#include "appicons.h"
#include "calculators.h"
#include "history.h"
#include "storage.h"

using namespace BetterDrink;

namespace
{
constexpr int trendWindowDays = 14;

QVariantMap preset(const QString &name, double volumeMl, double sugarPer100ml, const QString &icon)
{
    return {
        {QStringLiteral("name"), name},
        {QStringLiteral("volumeMl"), volumeMl},
        {QStringLiteral("sugarPer100ml"), sugarPer100ml},
        {QStringLiteral("icon"), icon},
    };
}
}

SugarBackend *SugarBackend::instance()
{
    static SugarBackend *backend = new SugarBackend(QCoreApplication::instance());
    return backend;
}

SugarBackend *SugarBackend::create(QQmlEngine *, QJSEngine *)
{
    SugarBackend *backend = instance();
    QJSEngine::setObjectOwnership(backend, QJSEngine::CppOwnership);
    return backend;
}

SugarBackend::SugarBackend(QObject *parent)
    : QObject(parent)
    , m_group(Storage::group(QStringLiteral("Sugar")))
{
    m_drinks = Storage::loadEntries<SugarEntry>(m_group, "Drinks");
    connect(DayWatcher::instance(), &DayWatcher::dayChanged, this, [this] {
        m_drinks = Storage::loadEntries<SugarEntry>(m_group, "Drinks");
        Q_EMIT drinksChanged();
    });
}

QVariantList SugarBackend::drinks() const
{
    QVariantList list;
    for (const SugarEntry &drink : m_drinks) {
        list.append(QVariantMap{
            {QStringLiteral("id"), drink.id},
            {QStringLiteral("name"), drink.name},
            {QStringLiteral("volumeMl"), drink.volumeMl},
            {QStringLiteral("sugarPer100ml"), drink.sugarPer100ml},
            {QStringLiteral("grams"), gramsOfSugar(drink.volumeMl, drink.sugarPer100ml)},
            {QStringLiteral("timestamp"), drink.timestamp},
        });
    }
    return list;
}

double SugarBackend::todayGrams() const
{
    const QDate today = QDate::currentDate();
    double total = 0;
    for (const SugarEntry &drink : m_drinks) {
        if (drink.timestamp.date() == today) {
            total += gramsOfSugar(drink.volumeMl, drink.sugarPer100ml);
        }
    }
    return total;
}

bool SugarBackend::overLimit() const
{
    return todayGrams() > recommendedDailySugarLimitG;
}

double SugarBackend::limitGrams() const
{
    return recommendedDailySugarLimitG;
}

QVariantList SugarBackend::trend() const
{
    QVariantList list;
    for (const ChartPoint &point : fillMissingDays(bucketSugarByDay(m_drinks), trendWindowDays, QDate::currentDate())) {
        list.append(QVariantMap{
            {QStringLiteral("date"), point.date},
            {QStringLiteral("label"), QStringLiteral("%1/%2").arg(point.date.day()).arg(point.date.month())},
            {QStringLiteral("value"), point.value},
        });
    }
    return list;
}

QVariantList SugarBackend::presets() const
{
    // Rough, commonly cited averages: real products vary by brand.
    return {
        preset(i18nc("@item drink", "Cola"), 330, 10.6, appIcon("soda")),
        preset(i18nc("@item drink", "Lemonade"), 330, 9, appIcon("soda")),
        preset(i18nc("@item drink", "Energy drink"), 250, 11, appIcon("energy")),
        preset(i18nc("@item drink", "Orange juice"), 250, 9, appIcon("juice")),
        preset(i18nc("@item drink", "Iced tea"), 330, 8, appIcon("soda")),
        preset(i18nc("@item drink", "Sports drink"), 500, 6, appIcon("bottle")),
    };
}

bool SugarBackend::addDrink(const QString &name, double volumeMl, double sugarPer100ml)
{
    if (!(volumeMl > 0) || !(sugarPer100ml >= 0)) {
        return false;
    }
    const QString trimmed = name.trimmed();
    m_drinks.prepend(SugarEntry{newEntryId(), trimmed.isEmpty() ? i18nc("@item default drink name", "Drink") : trimmed, volumeMl, sugarPer100ml,
                                QDateTime::currentDateTime()});
    save();
    return true;
}

void SugarBackend::removeDrink(const QString &id)
{
    if (m_drinks.removeIf([&id](const SugarEntry &drink) {
            return drink.id == id;
        })
        > 0) {
        save();
    }
}

void SugarBackend::save()
{
    Storage::saveEntries(m_group, "Drinks", m_drinks);
    Q_EMIT drinksChanged();
}

#include "alcoholbackend.h"

#include <algorithm>

#include <QCoreApplication>

#include <KLocalizedString>

#include "appicons.h"
#include "history.h"
#include "storage.h"

using namespace BetterDrink;

namespace
{
constexpr int trendWindowDays = 14;

QVariantMap preset(const QString &name, double volumeMl, double abvPercent, const QString &icon)
{
    return {
        {QStringLiteral("name"), name},
        {QStringLiteral("volumeMl"), volumeMl},
        {QStringLiteral("abvPercent"), abvPercent},
        {QStringLiteral("icon"), icon},
    };
}
}

AlcoholBackend *AlcoholBackend::instance()
{
    static AlcoholBackend *backend = new AlcoholBackend(QCoreApplication::instance());
    return backend;
}

AlcoholBackend *AlcoholBackend::create(QQmlEngine *, QJSEngine *)
{
    AlcoholBackend *backend = instance();
    QJSEngine::setObjectOwnership(backend, QJSEngine::CppOwnership);
    return backend;
}

AlcoholBackend::AlcoholBackend(QObject *parent)
    : QObject(parent)
    , m_group(Storage::group(QStringLiteral("Alcohol")))
{
    m_drinks = Storage::loadEntries<AlcoholEntry>(m_group, "Drinks");

    m_bacTicker.setInterval(std::chrono::seconds(30));
    connect(&m_bacTicker, &QTimer::timeout, this, &AlcoholBackend::bacChanged);
    m_bacTicker.start();

    connect(DayWatcher::instance(), &DayWatcher::dayChanged, this, [this] {
        m_drinks = Storage::loadEntries<AlcoholEntry>(m_group, "Drinks");
        Q_EMIT drinksChanged();
    });
}

QVariantList AlcoholBackend::drinks() const
{
    QVariantList list;
    for (const AlcoholEntry &drink : m_drinks) {
        list.append(QVariantMap{
            {QStringLiteral("id"), drink.id},
            {QStringLiteral("name"), drink.name},
            {QStringLiteral("volumeMl"), drink.volumeMl},
            {QStringLiteral("abvPercent"), drink.abvPercent},
            {QStringLiteral("grams"), gramsOfAlcohol(drink.volumeMl, drink.abvPercent)},
            {QStringLiteral("timestamp"), drink.timestamp},
        });
    }
    return list;
}

QVariantList AlcoholBackend::trend() const
{
    QVariantList list;
    for (const ChartPoint &point : fillMissingDays(bucketDrinksByDay(m_drinks), trendWindowDays, QDate::currentDate())) {
        list.append(QVariantMap{
            {QStringLiteral("date"), point.date},
            {QStringLiteral("label"), QStringLiteral("%1/%2").arg(point.date.day()).arg(point.date.month())},
            {QStringLiteral("value"), point.value},
        });
    }
    return list;
}

QVariantList AlcoholBackend::presets() const
{
    // Rough, commonly cited averages: real drinks vary a lot by brand and pour.
    return {
        preset(i18nc("@item drink", "Beer"), 500, 5, appIcon("beer")),
        preset(i18nc("@item drink", "Small beer"), 330, 5, appIcon("beer")),
        preset(i18nc("@item drink", "Wine"), 150, 12, appIcon("wine")),
        preset(i18nc("@item drink", "Sparkling wine"), 100, 11, appIcon("sparkling")),
        preset(i18nc("@item drink", "Shot / spirit"), 40, 40, appIcon("shot")),
        preset(i18nc("@item drink", "Mixed drink"), 300, 8, appIcon("cocktail")),
        preset(i18nc("@item drink", "Cocktail"), 200, 15, appIcon("cocktail")),
    };
}

UserProfile AlcoholBackend::profile() const
{
    return UserProfile{
        sexFromStorageKey(m_group.readEntry("Sex", QStringLiteral("other"))),
        m_group.readEntry("Age", 30),
        m_group.readEntry("WeightKg", 70.0),
    };
}

QString AlcoholBackend::sex() const
{
    return sexStorageKey(profile().sex);
}

int AlcoholBackend::age() const
{
    return profile().age;
}

double AlcoholBackend::weightKg() const
{
    return profile().weightKg;
}

double AlcoholBackend::currentBac() const
{
    return estimateBac(m_drinks, QDateTime::currentDateTime(), profile());
}

qint64 AlcoholBackend::msecsToZero() const
{
    return msecsToZeroBac(currentBac());
}

qint64 AlcoholBackend::ringTotalMsecs() const
{
    if (m_drinks.isEmpty()) {
        return 0;
    }
    // m_drinks is newest first, so this is the estimate right after the
    // latest drink: the session's peak (alcohol_screen.dart's peakBac).
    const double peak = estimateBac(m_drinks, m_drinks.first().timestamp, profile());
    return msecsToZeroBac(std::max(peak, currentBac()));
}

bool AlcoholBackend::addDrink(const QString &name, double volumeMl, double abvPercent)
{
    if (!(volumeMl > 0) || !(abvPercent > 0)) {
        return false;
    }
    const QString trimmed = name.trimmed();
    m_drinks.prepend(AlcoholEntry{newEntryId(), trimmed.isEmpty() ? i18nc("@item default drink name", "Drink") : trimmed, volumeMl, abvPercent,
                                  QDateTime::currentDateTime()});
    save();
    return true;
}

void AlcoholBackend::removeDrink(const QString &id)
{
    if (m_drinks.removeIf([&id](const AlcoholEntry &drink) {
            return drink.id == id;
        })
        > 0) {
        save();
    }
}

QString AlcoholBackend::validateProfile(int age, double weightKg) const
{
    if (age <= 0 || !(weightKg > 0)) {
        return i18nc("@info", "Enter a valid age and weight");
    }
    return {};
}

QString AlcoholBackend::saveProfile(const QString &sex, int age, double weightKg)
{
    const QString error = validateProfile(age, weightKg);
    if (!error.isEmpty()) {
        return error;
    }
    m_group.writeEntry("Sex", sexStorageKey(sexFromStorageKey(sex)));
    m_group.writeEntry("Age", age);
    m_group.writeEntry("WeightKg", weightKg);
    Storage::syncNow(m_group);
    Q_EMIT profileChanged();
    Q_EMIT bacChanged();
    return {};
}

void AlcoholBackend::save()
{
    Storage::saveEntries(m_group, "Drinks", m_drinks);
    Q_EMIT drinksChanged();
    Q_EMIT bacChanged();
}

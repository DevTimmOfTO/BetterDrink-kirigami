#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QVariantList>

#include <KConfigGroup>

#include "entries.h"

// The Sugar page's state, exposed to QML as the `Sugar` singleton: logged
// sugary drinks, today's grams against the WHO guideline, and the 14-day
// trend. A near-twin of hydration tracking, minus reminders and streaks.
// Mirrors lib/services/sugar_service.dart and lib/providers/sugar_provider.dart.
class SugarBackend : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Sugar)
    QML_SINGLETON

    // Newest first. Each item: {id, name, volumeMl, sugarPer100ml, grams, timestamp}.
    Q_PROPERTY(QVariantList drinks READ drinks NOTIFY drinksChanged)
    Q_PROPERTY(double todayGrams READ todayGrams NOTIFY drinksChanged)
    // True once today's logged drinks alone pass the WHO guideline: an
    // informational nudge, not medical advice.
    Q_PROPERTY(bool overLimit READ overLimit NOTIFY drinksChanged)
    Q_PROPERTY(double limitGrams READ limitGrams CONSTANT)
    // The last 14 days, oldest first. Each item: {date, label, value}.
    Q_PROPERTY(QVariantList trend READ trend NOTIFY drinksChanged)
    // One-tap presets with typical serving and sugar content:
    // [{name, volumeMl, sugarPer100ml, icon}] (lib/data/typical_sugar_drinks.dart).
    Q_PROPERTY(QVariantList presets READ presets CONSTANT)

public:
    static SugarBackend *instance();
    static SugarBackend *create(QQmlEngine *, QJSEngine *);

    QVariantList drinks() const;
    double todayGrams() const;
    bool overLimit() const;
    double limitGrams() const;
    QVariantList trend() const;
    QVariantList presets() const;

    // Returns false (and logs nothing) for a non-positive volume or a
    // negative sugar content. An empty name becomes "Drink".
    Q_INVOKABLE bool addDrink(const QString &name, double volumeMl, double sugarPer100ml);
    Q_INVOKABLE void removeDrink(const QString &id);

Q_SIGNALS:
    void drinksChanged();

private:
    explicit SugarBackend(QObject *parent);
    void save();

    KConfigGroup m_group;
    QList<BetterDrink::SugarEntry> m_drinks;
};

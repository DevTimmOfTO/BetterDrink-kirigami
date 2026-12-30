#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QTimer>
#include <QVariantList>

#include <KConfigGroup>

#include "calculators.h"
#include "entries.h"

// The Alcohol page's state, exposed to QML as the `Alcohol` singleton:
// logged drinks, a rough Widmark blood-alcohol estimate with its countdown
// to zero, the 14-day trend, and the profile (sex, age, weight) that
// personalizes the estimate.
//
// The estimate is for personal, informational use only. It is not medical
// advice and must never be used to judge fitness to drive; the QML keeps a
// permanent warning and disclaimer next to it.
//
// Mirrors lib/services/alcohol_service.dart, lib/providers/{alcohol_provider,
// profile_provider}.dart and the overview logic in alcohol_screen.dart.
class AlcoholBackend : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Alcohol)
    QML_SINGLETON

    // Newest first. Each item: {id, name, volumeMl, abvPercent, grams, timestamp}.
    Q_PROPERTY(QVariantList drinks READ drinks NOTIFY drinksChanged)
    // The last 14 days of grams of alcohol, oldest first: [{date, label, value}].
    Q_PROPERTY(QVariantList trend READ trend NOTIFY drinksChanged)
    // [{name, volumeMl, abvPercent, icon}] (lib/data/typical_drinks.dart).
    Q_PROPERTY(QVariantList presets READ presets CONSTANT)

    // "male", "female" or "other".
    Q_PROPERTY(QString sex READ sex NOTIFY profileChanged)
    Q_PROPERTY(int age READ age NOTIFY profileChanged)
    Q_PROPERTY(double weightKg READ weightKg NOTIFY profileChanged)

    // Permille, refreshed every 30 seconds since it depends on elapsed time.
    Q_PROPERTY(double currentBac READ currentBac NOTIFY bacChanged)
    // Time left until the estimate reaches zero.
    Q_PROPERTY(qint64 msecsToZero READ msecsToZero NOTIFY bacChanged)
    // The countdown ring's full span: the time this session's peak would
    // take to reach zero. Using the peak rather than the current value
    // means a drink logged mid-session extends the ring instead of snapping
    // it back to full, which would suggest a fresh countdown.
    Q_PROPERTY(qint64 ringTotalMsecs READ ringTotalMsecs NOTIFY bacChanged)

public:
    static AlcoholBackend *instance();
    static AlcoholBackend *create(QQmlEngine *, QJSEngine *);

    QVariantList drinks() const;
    QVariantList trend() const;
    QVariantList presets() const;
    QString sex() const;
    int age() const;
    double weightKg() const;
    double currentBac() const;
    qint64 msecsToZero() const;
    qint64 ringTotalMsecs() const;

    // Returns false (and logs nothing) for a non-positive volume or
    // strength. An empty name becomes "Drink".
    Q_INVOKABLE bool addDrink(const QString &name, double volumeMl, double abvPercent);
    Q_INVOKABLE void removeDrink(const QString &id);

    // Returns a user-facing error, or an empty string if valid.
    Q_INVOKABLE QString validateProfile(int age, double weightKg) const;
    Q_INVOKABLE QString saveProfile(const QString &sex, int age, double weightKg);

Q_SIGNALS:
    void drinksChanged();
    void profileChanged();
    void bacChanged();

private:
    explicit AlcoholBackend(QObject *parent);
    void save();
    BetterDrink::UserProfile profile() const;

    KConfigGroup m_group;
    QList<BetterDrink::AlcoholEntry> m_drinks;
    QTimer m_bacTicker;
};

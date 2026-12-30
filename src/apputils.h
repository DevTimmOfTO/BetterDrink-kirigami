#pragma once

#include <QDateTime>
#include <QObject>
#include <QQmlEngine>

// Small helpers QML can't do on its own, exposed as the `AppUtils` singleton.
class AppUtils : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit AppUtils(QObject *parent = nullptr);

    Q_INVOKABLE void copyToClipboard(const QString &text) const;

    // "just now", "5m ago", "2h ago", or "D.M. HH:mm" once it's more than a
    // day old (lib/services/relative_time.dart).
    Q_INVOKABLE QString relativeTime(const QDateTime &time) const;

    // A number in the user's locale with a fixed number of decimals.
    Q_INVOKABLE QString formatNumber(double value, int decimals) const;

    // "1h 05m" or "42m": a countdown to a time that's minutes or hours away.
    Q_INVOKABLE QString formatHoursMinutes(qint64 msecs) const;
};

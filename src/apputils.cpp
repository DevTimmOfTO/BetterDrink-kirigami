#include "apputils.h"

#include <algorithm>

#include <QClipboard>
#include <QGuiApplication>
#include <QLocale>

#include <KLocalizedString>

AppUtils::AppUtils(QObject *parent)
    : QObject(parent)
{
}

void AppUtils::copyToClipboard(const QString &text) const
{
    QGuiApplication::clipboard()->setText(text);
}

QString AppUtils::relativeTime(const QDateTime &time) const
{
    const qint64 secs = time.secsTo(QDateTime::currentDateTime());
    if (secs < 60) {
        return i18nc("@info relative time", "just now");
    }
    if (secs < 3600) {
        return i18ncp("@info relative time, abbreviated minutes", "%1m ago", "%1m ago", secs / 60);
    }
    if (secs < 86400) {
        return i18ncp("@info relative time, abbreviated hours", "%1h ago", "%1h ago", secs / 3600);
    }
    return time.toString(QStringLiteral("d.M. HH:mm"));
}

QString AppUtils::formatNumber(double value, int decimals) const
{
    return QLocale().toString(value, 'f', decimals);
}

QString AppUtils::formatHoursMinutes(qint64 msecs) const
{
    const qint64 totalMinutes = std::max<qint64>(msecs, 0) / 60000;
    const qint64 hours = totalMinutes / 60;
    const qint64 minutes = totalMinutes % 60;
    if (hours > 0) {
        return i18nc("@info duration, hours and zero-padded minutes", "%1h %2m", hours, QStringLiteral("%1").arg(minutes, 2, 10, QLatin1Char('0')));
    }
    return i18nc("@info duration in minutes", "%1m", minutes);
}

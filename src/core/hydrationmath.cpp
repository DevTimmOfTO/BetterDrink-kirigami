#include "hydrationmath.h"

namespace HydrationMath
{

namespace
{

QDateTime atMinutesOfDay(const QDate &day, int minutesOfDay)
{
    return QDateTime(day, QTime(minutesOfDay / 60, minutesOfDay % 60));
}

QDateTime clampToActiveWindow(const QDateTime &candidate, int activeStartMinutes, int activeEndMinutes)
{
    const int candidateMinutes = candidate.time().hour() * 60 + candidate.time().minute();

    if (candidateMinutes < activeStartMinutes) {
        return atMinutesOfDay(candidate.date(), activeStartMinutes);
    }
    if (candidateMinutes >= activeEndMinutes) {
        return atMinutesOfDay(candidate.date().addDays(1), activeStartMinutes);
    }
    return candidate;
}

}

QDateTime computeNextReminder(const QDateTime &from, int intervalMinutes, int activeStartMinutes, int activeEndMinutes)
{
    const QDateTime candidate = from.addSecs(qint64(intervalMinutes) * 60);
    return clampToActiveWindow(candidate, activeStartMinutes, activeEndMinutes);
}

QList<QDateTime> computeReminderBatch(const QDateTime &from, int intervalMinutes, int activeStartMinutes, int activeEndMinutes, int count)
{
    QList<QDateTime> times;
    times.reserve(count);
    QDateTime current = from;
    for (int i = 0; i < count; ++i) {
        current = computeNextReminder(current, intervalMinutes, activeStartMinutes, activeEndMinutes);
        times.append(current);
    }
    return times;
}

QDateTime nextReminderAfter(const QDateTime &from, const QDateTime &now, int intervalMinutes, int activeStartMinutes, int activeEndMinutes)
{
    QDateTime current = computeNextReminder(from, intervalMinutes, activeStartMinutes, activeEndMinutes);
    // Bounded so a nonsensical interval can never spin forever; a year of
    // one-minute reminders is far more than any real gap.
    for (int guard = 0; current <= now && guard < 525600; ++guard) {
        current = computeNextReminder(current, intervalMinutes, activeStartMinutes, activeEndMinutes);
    }
    if (current <= now) {
        current = computeNextReminder(now, intervalMinutes, activeStartMinutes, activeEndMinutes);
    }
    return current;
}

bool isNewDay(const QDate &lastDate, const QDate &date)
{
    return !lastDate.isValid() || lastDate != date;
}

}

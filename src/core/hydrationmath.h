#pragma once

#include <QDate>
#include <QDateTime>
#include <QList>

// Pure, stateless scheduling math shared by HydrationBackend and its tests.
//
// This mirrors lib/services/reminder_scheduler.dart from the Flutter
// reference implementation (github.com/DevTimmOfTO/BetterDrink) function-for-function, including
// its assumption that activeStartMinutes < activeEndMinutes (a same-day
// waking window such as 8:00-22:00, not one that wraps past midnight).
namespace HydrationMath
{

// Adds intervalMinutes to `from`, then clamps the result into the
// [activeStartMinutes, activeEndMinutes) window (minutes since midnight) if
// it would otherwise land outside it: a candidate before the window is
// pulled forward to the window's start on the same day; a candidate at or
// after the window's end is pushed to the window's start on the next day.
QDateTime computeNextReminder(const QDateTime &from,
                               int intervalMinutes,
                               int activeStartMinutes,
                               int activeEndMinutes);

// The next `count` reminder times, each chained off the previous one via
// computeNextReminder(). Mirrors computeReminderBatch() in the Flutter
// reference, which schedules the whole batch with the OS up front so the
// series keeps firing even if one reminder is missed. Here the in-process
// timer instead re-arms itself from each fired reminder (see
// HydrationBackend::handleReminderTimeout()), which walks the same chain.
QList<QDateTime> computeReminderBatch(const QDateTime &from,
                                      int intervalMinutes,
                                      int activeStartMinutes,
                                      int activeEndMinutes,
                                      int count);

// The first reminder in the chain starting at `from` that lies strictly
// after `now`. Used when the timer fires late (the process was suspended,
// or the phone slept through one or more reminders), so the countdown
// resumes from the next real occurrence instead of one already in the past.
QDateTime nextReminderAfter(const QDateTime &from,
                            const QDateTime &now,
                            int intervalMinutes,
                            int activeStartMinutes,
                            int activeEndMinutes);

// True when `date` is not the same day as `lastDate` (or lastDate is
// invalid, i.e. nothing has been stored yet).
bool isNewDay(const QDate &lastDate, const QDate &date);

}

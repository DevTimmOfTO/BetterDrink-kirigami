#!/usr/bin/env python3
"""Writes a BetterDrink config file full of plausible sample data.

Usage: sample-data.py <path to betterdrink-kirigamirc>

Two weeks of water/coffee/tea, a few sugary drinks, a recent beer (so the
blood-alcohol countdown is running), a streak with some achievements and
one imported friend: enough to see every page with content. Used by
run-test.sh; the format matches what the backends in src/ read and write.
"""

import datetime
import json
import random
import sys


def ms(moment):
    return int(moment.timestamp() * 1000)


def kconfig_list(items):
    # A KConfig string list: comma-separated, commas and backslashes escaped.
    return ",".join(item.replace("\\", "\\\\").replace(",", "\\,") for item in items)


def kconfig_date(day):
    # How KConfig stores a QDate.
    return f"{day.year},{day.month},{day.day}"


def compact(obj):
    return json.dumps(obj, separators=(",", ":"))


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)

    now = datetime.datetime.now()
    rng = random.Random(4)

    water = []
    schedule = [(8, 250, "water"), (10, 250, "coffee"), (13, 500, "water"), (16, 350, "tea"), (19, 500, "water")]
    for days_ago in range(13, -1, -1):
        day = now - datetime.timedelta(days=days_ago)
        for hour, ml, kind in schedule:
            if rng.random() < 0.25:
                continue
            moment = day.replace(hour=hour, minute=rng.randint(0, 59), second=0, microsecond=0)
            if moment > now:
                continue
            water.append({"id": f"w{len(water)}", "volumeMl": ml, "timestamp": ms(moment), "kind": kind})
    water.append({"id": "w-recent", "volumeMl": 250, "timestamp": ms(now - datetime.timedelta(minutes=12)), "kind": "coffee"})
    water.sort(key=lambda e: e["timestamp"], reverse=True)

    sugar = [
        {"id": f"s{i}", "name": name, "volumeMl": ml, "sugarPer100ml": grams,
         "timestamp": ms(now - datetime.timedelta(days=days, hours=hours))}
        for i, (name, ml, grams, days, hours) in enumerate([
            ("Cola", 330, 10.6, 0, 1), ("Energy drink", 250, 11, 0, 3), ("Orange juice", 250, 9, 1, 2),
            ("Cola", 330, 10.6, 3, 4), ("Iced tea", 330, 8, 5, 2)])
    ]
    alcohol = [
        {"id": f"a{i}", "name": name, "volumeMl": ml, "abvPercent": abv,
         "timestamp": ms(now - datetime.timedelta(days=days, minutes=minutes))}
        for i, (name, ml, abv, days, minutes) in enumerate([
            ("Beer", 500, 5, 0, 40), ("Wine", 150, 12, 2, 0), ("Beer", 330, 5, 4, 0)])
    ]
    friends = [{"id": "f1", "displayName": "Alex", "currentStreak": 5, "bestStreak": 12,
                "importedAt": ms(now - datetime.timedelta(hours=3))}]

    yesterday = (now - datetime.timedelta(days=1)).date()
    config = f"""[Alcohol]
Age=30
Drinks={kconfig_list([compact(d) for d in alcohol])}
Sex=male
WeightKg=80

[Friends]
OwnDisplayName=Sam
Snapshots={kconfig_list([compact(f) for f in friends])}

[Hydration]
Entries={kconfig_list([compact(e) for e in water])}
GoalHitDays=6
LastResetDate={kconfig_date(now.date())}
TotalDrinksLogged=44

[Leaderboard]
BestStreak=9
CurrentStreak=6
LastDate={kconfig_date(yesterday)}
UnlockedAchievements=streak3,streak7,goalHit5

[Sugar]
Drinks={kconfig_list([compact(d) for d in sugar])}
"""
    with open(sys.argv[1], "w", encoding="utf-8") as out:
        out.write(config)


if __name__ == "__main__":
    main()

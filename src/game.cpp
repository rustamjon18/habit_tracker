// game.cpp

#include "game.h"

#include "datetime.h"
#include "habit.h"

// ----- level tables: two arrays with a fixed size, so plain arrays fit here -----
static const int MAX_LEVEL = 10;
// LEVEL_XP[i] = XP needed to reach level i + 1
static const int LEVEL_XP[MAX_LEVEL] = {0, 100, 250, 450, 700, 1000, 1400, 1900, 2500, 3200};
static const std::string LEVEL_TITLES[MAX_LEVEL] = {
    "Beginner", "Starter", "Apprentice", "Achiever", "Committed",
    "Disciplined", "Veteran", "Master", "Champion", "Legend"};

int maxLevel() { return MAX_LEVEL; }

int levelForXp(int xp) {
    int level = 1;
    for (int i = 1; i < MAX_LEVEL; i++) {
        if (xp >= LEVEL_XP[i]) level = i + 1;
    }
    return level;
}

std::string titleForLevel(int level) {
    if (level < 1) level = 1;
    if (level > MAX_LEVEL) level = MAX_LEVEL;
    return LEVEL_TITLES[level - 1];
}

int levelStartXp(int level) {
    if (level < 1) level = 1;
    if (level > MAX_LEVEL) level = MAX_LEVEL;
    return LEVEL_XP[level - 1];
}

int nextLevelXp(int level) {
    if (level >= MAX_LEVEL) return -1;
    if (level < 1) level = 1;
    return LEVEL_XP[level];
}

void addPoints(Player& player, int amount, const std::string& reason, std::vector<Event>& events) {
    player.xp += amount;
    player.coins += amount;
    events.push_back({"xp", reason, amount});
    events.push_back({"coins", reason, amount});

    int newLevel = levelForXp(player.xp);
    while (player.level < newLevel) {
        player.level++;
        events.push_back({"level_up", titleForLevel(player.level), player.level});
    }
}

void countDueAndDone(const std::vector<Habit>& habits, const std::string& date, int& due, int& done) {
    due = 0;
    done = 0;
    for (const Habit& h : habits) {
        if (isDueOn(h, date)) {
            due++;
            if (isDoneOn(h, date)) done++;
        }
    }
}

void closePastDays(AppData& data, std::vector<Event>& events) {
    Player& p = data.player;
    std::string today = todayString();

    // First run ever: there is nothing in the past to check.
    if (p.lastClosedDate.empty()) {
        p.lastClosedDate = addDays(today, -1);
        return;
    }

    std::string day = addDays(p.lastClosedDate, 1);
    while (daysBetween(day, today) > 0) {  // while 'day' is before today
        int due, done;
        countDueAndDone(data.habits, day, due, done);

        // A day without any due habit is a rest day: nothing is gained or lost.
        if (due > 0) {
            if (p.lastSilverDate != day && p.silverStreak > 0) {
                events.push_back({"silver_lost",
                                  "Silver streak lost: no habit was done on " + day,
                                  p.silverStreak});
                p.silverStreak = 0;
            }
            if (p.lastGoldenDate != day && p.goldenStreak > 0) {
                events.push_back({"golden_lost",
                                  "Golden streak lost: not every habit was done on " + day,
                                  p.goldenStreak});
                p.goldenStreak = 0;
            }
        }
        p.lastClosedDate = day;
        day = addDays(day, 1);
    }
}

void updateStreaksForToday(AppData& data, std::vector<Event>& events) {
    Player& p = data.player;
    std::string today = todayString();
    int due, done;
    countDueAndDone(data.habits, today, due, done);

    // Silver: at least one habit done today (counted once per day).
    if (done >= 1 && p.lastSilverDate != today) {
        p.silverStreak++;
        if (p.silverStreak > p.bestSilver) p.bestSilver = p.silverStreak;
        p.lastSilverDate = today;
        events.push_back({"silver", "At least one habit done today", p.silverStreak});
    }

    // Golden: every habit that is due today is done (counted once per day).
    if (due > 0 && done == due && p.lastGoldenDate != today) {
        p.goldenStreak++;
        if (p.goldenStreak > p.bestGolden) p.bestGolden = p.goldenStreak;
        p.lastGoldenDate = today;
        events.push_back({"golden", "Every habit of the day is done!", p.goldenStreak});

        addPoints(p, DAY_BONUS, "Golden day bonus", events);
        if (p.goldenStreak % 7 == 0) {
            events.push_back({"bonus", "Perfect week: 7 golden days!", WEEK_BONUS});
            addPoints(p, WEEK_BONUS, "Week bonus", events);
        }
        if (p.goldenStreak % 30 == 0) {
            events.push_back({"bonus", "Perfect month: 30 golden days!", MONTH_BONUS});
            addPoints(p, MONTH_BONUS, "Month bonus", events);
        }
        if (p.goldenStreak == 365) {
            events.push_back({"achievement", "A whole year of consistency!", 365});
            addPoints(p, YEAR_BONUS, "Year bonus", events);
        }
    }
}

void refresh(AppData& data, std::vector<Event>& events) {
    closePastDays(data, events);
    updateStreaksForToday(data, events);
}

int perfectDayIncome(const std::vector<Habit>& habits) {
    int weekTotal = 0;
    int activeDays = 0;
    bool dayHasHabit[7] = {false, false, false, false, false, false, false};

    for (const Habit& h : habits) {
        for (int d = 0; d < 7; d++) {
            if (h.days[d]) {
                weekTotal += basePoints(h.difficulty);
                dayHasHabit[d] = true;
            }
        }
    }
    for (int d = 0; d < 7; d++) {
        if (dayHasHabit[d]) {
            weekTotal += DAY_BONUS;
            activeDays++;
        }
    }
    if (activeDays == 0) return 0;
    return weekTotal / activeDays;
}

Result completeHabit(AppData& data, int id, std::vector<Event>& events) {
    std::string today = todayString();

    int index = findHabitIndexById(data.habits, id);
    if (index < 0) return failure("That habit does not exist anymore.");

    Habit& h = data.habits[index];
    if (!isDueOn(h, today)) return failure("This habit is not due today.");
    if (isDoneOn(h, today)) return failure("You already completed this habit today.");

    h.lastCompleted = today;
    addPoints(data.player, basePoints(h.difficulty), h.name, events);
    updateStreaksForToday(data, events);
    return success();
}

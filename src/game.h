// game.h
// XP, levels, titles, streaks, bonuses and completing habits.
// No printing here: things that happen are returned as a list of Event.

#ifndef GAME_H
#define GAME_H

#include <string>
#include <vector>

#include "data.h"

// Bonus XP (the same amount is also given as coins).
const int DAY_BONUS = 20;      // all of a day's habits done (golden day)
const int WEEK_BONUS = 100;    // every 7th golden day
const int MONTH_BONUS = 300;   // every 30th golden day
const int YEAR_BONUS = 1000;   // 365 golden days: the top achievement

int maxLevel();
int levelForXp(int xp);
std::string titleForLevel(int level);
int levelStartXp(int level);   // XP at which this level begins
int nextLevelXp(int level);    // XP needed for the next level, -1 at the maximum level

// Gives XP and the same number of coins, and records level-ups.
void addPoints(Player& player, int amount, const std::string& reason, std::vector<Event>& events);

// How many habits are due on a date, and how many of those are done.
void countDueAndDone(const std::vector<Habit>& habits, const std::string& date, int& due, int& done);

// Checks the days that passed since the last run and resets streaks that were broken.
void closePastDays(AppData& data, std::vector<Event>& events);

// Updates silver/golden streaks for today (safe to call many times).
void updateStreaksForToday(AppData& data, std::vector<Event>& events);

// closePastDays + updateStreaksForToday.
void refresh(AppData& data, std::vector<Event>& events);

// Coins earned on an average "perfect day" with the current habits (0 if no habits).
int perfectDayIncome(const std::vector<Habit>& habits);

// Marks a habit as done today and gives the rewards.
Result completeHabit(AppData& data, int id, std::vector<Event>& events);

#endif

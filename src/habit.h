// habit.h
// Habit rules (due, done, points) and the actions that change habits.
// No printing and no keyboard input here: the console and the web server both use it.

#ifndef HABIT_H
#define HABIT_H

#include <string>
#include <vector>

#include "data.h"

// ----- rules -----
int basePoints(int difficulty);                         // XP for completing: 10 / 20 / 30
std::string difficultyName(int difficulty);             // "Easy" / "Medium" / "Hard"
bool isDueOn(const Habit& h, const std::string& date);  // is the habit planned for this date?
bool isDoneOn(const Habit& h, const std::string& date);
bool canPostpone(const Habit& h, const std::string& today);
std::string scheduleText(const Habit& h);               // "Mon Wed Fri" or "Every day"
int findHabitIndexById(const std::vector<Habit>& habits, int id);  // -1 if not found
bool parseDays(const std::string& text, bool days[7]);  // "1-3-5" -> days array

// ----- actions -----
Result addHabit(AppData& data, const std::string& name, const std::string& icon,
                int difficulty, const bool days[7]);
Result updateHabit(AppData& data, int id, const std::string& name, const std::string& icon,
                   int difficulty, const bool days[7]);
Result deleteHabit(AppData& data, int id);
Result postponeHabit(AppData& data, int id);  // moves a habit from today to tomorrow

#endif

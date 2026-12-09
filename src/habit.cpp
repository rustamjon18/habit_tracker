// habit.cpp

#include "habit.h"

#include "datetime.h"
#include "textutil.h"

// ======================= rules =======================

int basePoints(int difficulty) {
    switch (difficulty) {
        case 1: return 10;
        case 2: return 20;
        default: return 30;
    }
}

std::string difficultyName(int difficulty) {
    switch (difficulty) {
        case 1: return "Easy";
        case 2: return "Medium";
        default: return "Hard";
    }
}

bool isDoneOn(const Habit& h, const std::string& date) {
    return h.lastCompleted == date;
}

bool isDueOn(const Habit& h, const std::string& date) {
    if (h.postponedTo == date) return true;   // it was moved to this day
    int weekday = weekdayIndex(date);
    // planned for this weekday, and not moved away from this exact date
    return h.days[weekday] && h.postponedFrom != date;
}

// A habit can be moved if it is due today, not done yet, and not already a moved habit.
// (That last rule means a habit can only be moved once.)
bool canPostpone(const Habit& h, const std::string& today) {
    return isDueOn(h, today) && !isDoneOn(h, today) && h.postponedTo != today;
}

std::string scheduleText(const Habit& h) {
    int count = 0;
    std::string text;
    for (int i = 0; i < 7; i++) {
        if (h.days[i]) {
            if (count > 0) text += " ";
            text += weekdayName(i);
            count++;
        }
    }
    return (count == 7) ? "Every day" : text;
}

int findHabitIndexById(const std::vector<Habit>& habits, int id) {
    for (int i = 0; i < static_cast<int>(habits.size()); i++) {
        if (habits[i].id == id) return i;
    }
    return -1;
}

// Accepts "1-3-5", "1,3,5", "1 3 5" or "135". 1 = Monday ... 7 = Sunday.
// "bool days[7]" is really a pointer to the caller's array, so the function fills it in place.
bool parseDays(const std::string& text, bool days[7]) {
    bool result[7] = {false, false, false, false, false, false, false};
    bool any = false;

    for (char c : text) {
        if (c >= '1' && c <= '7') {
            result[c - '1'] = true;
            any = true;
        } else if (c != '-' && c != ',' && c != ' ') {
            return false;  // any other character is invalid
        }
    }
    if (!any) return false;

    for (int i = 0; i < 7; i++) days[i] = result[i];
    return true;
}

// ======================= actions =======================

// Checks the values of a habit before it is created or changed.
static Result validateHabitFields(const std::string& name, const std::string& icon,
                                  int difficulty, const bool days[7]) {
    if (trimText(name).empty()) return failure("Please give the habit a name.");
    if (name.size() > 100) return failure("The name is too long (maximum 100 characters).");
    if (icon.size() > 32) return failure("That icon is not valid.");
    if (difficulty < 1 || difficulty > 3) return failure("Difficulty must be 1, 2 or 3.");

    bool anyDay = false;
    for (int i = 0; i < 7; i++) {
        if (days[i]) anyDay = true;
    }
    if (!anyDay) return failure("Choose at least one day of the week.");

    return success();
}

Result addHabit(AppData& data, const std::string& name, const std::string& icon,
                int difficulty, const bool days[7]) {
    Result check = validateHabitFields(name, icon, difficulty, days);
    if (!check.ok) return check;

    Habit h;
    h.id = data.nextHabitId++;
    h.name = trimText(name);
    h.icon = icon;
    h.difficulty = difficulty;
    for (int i = 0; i < 7; i++) h.days[i] = days[i];

    data.habits.push_back(h);  // add to the end of the vector
    return success();
}

Result updateHabit(AppData& data, int id, const std::string& name, const std::string& icon,
                   int difficulty, const bool days[7]) {
    int index = findHabitIndexById(data.habits, id);
    if (index < 0) return failure("That habit does not exist anymore.");

    Result check = validateHabitFields(name, icon, difficulty, days);
    if (!check.ok) return check;

    Habit& h = data.habits[index];  // a reference: changing h changes the real habit
    h.name = trimText(name);
    h.icon = icon;
    h.difficulty = difficulty;
    for (int i = 0; i < 7; i++) h.days[i] = days[i];
    return success();
}

Result deleteHabit(AppData& data, int id) {
    int index = findHabitIndexById(data.habits, id);
    if (index < 0) return failure("That habit does not exist anymore.");

    data.habits.erase(data.habits.begin() + index);
    return success();
}

Result postponeHabit(AppData& data, int id) {
    int index = findHabitIndexById(data.habits, id);
    if (index < 0) return failure("That habit does not exist anymore.");

    std::string today = todayString();
    Habit& h = data.habits[index];
    if (!canPostpone(h, today)) {
        return failure("This habit cannot be moved (it must be due today, not done, and not moved already).");
    }

    h.postponedFrom = today;
    h.postponedTo = addDays(today, 1);
    return success();
}

// AI assistance: written with the help of Claude (Anthropic). Author: Rustamjon Qosimjonov.
// data.h
// All the data types of the program in one place.

#ifndef DATA_H
#define DATA_H

#include <string>
#include <vector>

// One habit the user wants to build.
struct Habit {
    int id = 0;                    // unique number, never reused
    std::string name;
    std::string icon;              // an emoji chosen in the web page ("" = default)
    int difficulty = 1;            // 1 = easy, 2 = medium, 3 = hard
    // Fixed array of 7 flags: days[0] = Monday ... days[6] = Sunday.
    bool days[7] = {false, false, false, false, false, false, false};
    std::string lastCompleted;     // date "YYYY-MM-DD" of the last completion, "" if never
    std::string postponedFrom;     // the day the habit was moved away from ("" if none)
    std::string postponedTo;       // the day the habit was moved to ("" if none)
};

// The user's progress.
struct Player {
    int xp = 0;
    int level = 1;
    int coins = 0;
    int silverStreak = 0;          // days with at least one habit done
    int goldenStreak = 0;          // days with ALL due habits done
    int bestSilver = 0;
    int bestGolden = 0;
    std::string lastSilverDate;    // last day counted for the silver streak
    std::string lastGoldenDate;    // last day counted for the golden streak
    std::string lastClosedDate;    // last day that has been checked for missed habits
};

// A reward the user created for himself, bought with coins.
struct Reward {
    int id = 0;
    std::string name;
    std::string description;
    std::string photo;             // file name inside the uploads folder ("" = no photo)
    int cost = 0;
    int timesBought = 0;
};

// Everything the program saves and loads.
struct AppData {
    Player player;
    std::vector<Habit> habits;     // vector = resizable array
    std::vector<Reward> rewards;
    int nextHabitId = 1;
    int nextRewardId = 1;
};

// One thing that happened because of an action. The console prints it,
// the web page shows it as a pop-up.
// type: "xp", "coins", "silver", "golden", "silver_lost", "golden_lost",
//       "bonus", "level_up", "achievement", "spent"
struct Event {
    std::string type;
    std::string text;
    int amount = 0;
};

// The result of an action that can fail (for example "name is empty").
struct Result {
    bool ok = true;
    std::string message;           // the error text when ok is false
};

inline Result success() { return Result(); }

inline Result failure(const std::string& message) {
    Result r;
    r.ok = false;
    r.message = message;
    return r;
}

#endif

// main_console.cpp
// Entry point of the CONSOLE version of SmallWins.
// Loads data, shows the menu, saves after every action.

#include <iostream>

#include "console_ui.h"
#include "data.h"
#include "datetime.h"
#include "game.h"
#include "habit.h"
#include "input.h"
#include "storage.h"

static const std::string SAVE_FILE = "habits.json";

static void showMenu(const AppData& data) {
    const Player& p = data.player;
    std::string today = todayString();
    std::cout << "\n=== SmallWins ===  " << today << " (" << weekdayName(weekdayIndex(today)) << ")\n"
              << "Level " << p.level << " " << titleForLevel(p.level) << " | " << p.xp << " XP | "
              << p.coins << " coins | Silver " << p.silverStreak << " | Golden " << p.goldenStreak << "\n"
              << "1. Add a habit\n"
              << "2. Complete today's habits\n"
              << "3. View profile, level and streaks\n"
              << "4. Edit or delete a habit\n"
              << "5. Move a habit to tomorrow\n"
              << "6. Reward shop\n"
              << "7. View all habits\n"
              << "9. Demo: jump to the next day (for testing streaks)\n"
              << "0. Save and exit\n";
}

int main() {
    AppData data;
    loadData(data, SAVE_FILE);

    std::vector<Event> events;  // things that happened, printed after each step

    std::cout << "Welcome to SmallWins!\n";
    closePastDays(data, events);
    printEvents(events);

    bool running = true;
    while (running) {
        showMenu(data);
        int choice = readInt("Choose an option: ", 0, 9);

        events.clear();
        closePastDays(data, events);  // in case midnight passed while the menu was open
        printEvents(events);

        switch (choice) {
            case 1: addHabitFlow(data); break;
            case 2: completeFlow(data); break;
            case 3: showProfile(data); break;
            case 4: editOrDeleteFlow(data); break;
            case 5: postponeFlow(data); break;
            case 6: shopMenu(data); break;
            case 7: listHabits(data.habits); break;
            case 9:
                setDayOffset(getDayOffset() + 1);
                events.clear();
                closePastDays(data, events);
                printEvents(events);
                std::cout << "Time travel! Today is now " << todayString() << ".\n";
                break;
            case 0:
                running = false;
                break;
            default:
                std::cout << "That option does not exist.\n";
                break;
        }

        events.clear();
        updateStreaksForToday(data, events);  // harmless if nothing changed
        printEvents(events);
        if (!saveData(data, SAVE_FILE)) {
            std::cout << "Warning: could not save to " << SAVE_FILE << "!\n";
        }
    }

    std::cout << "Progress saved. Goodbye!\n";
    return 0;
}

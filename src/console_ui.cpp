// AI assistance: written with the help of Claude (Anthropic). Author: Rustamjon Qosimjonov.
// console_ui.cpp

#include "console_ui.h"

#include <iomanip>
#include <iostream>

#include "datetime.h"
#include "game.h"
#include "habit.h"
#include "input.h"
#include "shop.h"

void printEvents(const std::vector<Event>& events) {
    for (const Event& e : events) {
        if (e.type == "xp") {
            std::cout << "  +" << e.amount << " XP (" << e.text << ")\n";
        } else if (e.type == "coins") {
            std::cout << "  +" << e.amount << " coins\n";
        } else if (e.type == "level_up") {
            std::cout << "  *** LEVEL UP! Level " << e.amount << ": " << e.text << " ***\n";
        } else if (e.type == "silver") {
            std::cout << "  Silver streak: " << e.amount << " day(s)\n";
        } else if (e.type == "golden") {
            std::cout << "  GOLDEN DAY! Golden streak: " << e.amount << " day(s)\n";
        } else {
            std::cout << "  " << e.text << "\n";
        }
    }
}

// ======================= small helpers =======================

static int askDifficulty() {
    std::cout << "Difficulty: 1 = Easy (+10 XP), 2 = Medium (+20 XP), 3 = Hard (+30 XP)\n";
    return readInt("Choose difficulty (1-3): ", 1, 3);
}

static void askDays(bool days[7]) {
    std::cout << "Days of the week: 1=Mon 2=Tue 3=Wed 4=Thu 5=Fri 6=Sat 7=Sun\n"
              << "Example: 1-3-5 for Mon, Wed, Fri. Use 1-2-3-4-5-6-7 for every day.\n";
    while (true) {
        std::string text = readNonEmptyLine("Days: ");
        if (parseDays(text, days)) return;
        std::cout << "Invalid days. Use numbers 1-7 separated by '-' (for example 1-3-5).\n";
    }
}

// ======================= habits =======================

void listHabits(const std::vector<Habit>& habits) {
    if (habits.empty()) {
        std::cout << "You have no habits yet. Add one from the main menu.\n";
        return;
    }
    std::cout << "\n" << std::left << std::setw(5) << "ID" << std::setw(26) << "Name"
              << std::setw(10) << "Level" << "Days\n";
    for (const Habit& h : habits) {
        std::cout << std::left << std::setw(5) << h.id << std::setw(26) << h.name
                  << std::setw(10) << difficultyName(h.difficulty) << scheduleText(h) << "\n";
    }
}

void addHabitFlow(AppData& data) {
    std::cout << "\n--- Add a habit ---\n";
    std::string name = readNonEmptyLine("Habit name: ");
    int difficulty = askDifficulty();
    bool days[7];
    askDays(days);

    Result r = addHabit(data, name, "", difficulty, days);
    if (r.ok) std::cout << "Added \"" << name << "\".\n";
    else std::cout << r.message << "\n";
}

void editOrDeleteFlow(AppData& data) {
    std::cout << "\n--- Edit or delete a habit ---\n";
    listHabits(data.habits);
    if (data.habits.empty()) return;

    int id = readInt("Habit ID (0 = back): ", 0, data.nextHabitId);
    if (id == 0) return;

    int index = findHabitIndexById(data.habits, id);
    if (index < 0) {
        std::cout << "There is no habit with that ID.\n";
        return;
    }

    // Copies of the current values, so we can change just one of them.
    Habit h = data.habits[index];
    std::cout << "1. Rename\n2. Change difficulty\n3. Change days\n4. Delete\n0. Back\n";
    int choice = readInt("Choose: ", 0, 4);

    Result r = success();
    switch (choice) {
        case 1:
            h.name = readNonEmptyLine("New name: ");
            r = updateHabit(data, id, h.name, h.icon, h.difficulty, h.days);
            break;
        case 2:
            h.difficulty = askDifficulty();
            r = updateHabit(data, id, h.name, h.icon, h.difficulty, h.days);
            break;
        case 3:
            askDays(h.days);
            r = updateHabit(data, id, h.name, h.icon, h.difficulty, h.days);
            break;
        case 4:
            if (readYesNo("Delete \"" + h.name + "\"?")) r = deleteHabit(data, id);
            else return;
            break;
        default:
            return;
    }
    std::cout << (r.ok ? "Done.\n" : r.message + "\n");
}

void postponeFlow(AppData& data) {
    std::string today = todayString();

    std::cout << "\n--- Move a habit to tomorrow ---\n";
    int eligible = 0;
    for (const Habit& h : data.habits) {
        if (canPostpone(h, today)) {
            std::cout << "ID " << h.id << ": " << h.name << "\n";
            eligible++;
        }
    }
    if (eligible == 0) {
        std::cout << "No habit can be moved today (it must be due, not done, and not moved already).\n";
        return;
    }

    int id = readInt("ID of the habit to move (0 = back): ", 0, data.nextHabitId);
    if (id == 0) return;

    Result r = postponeHabit(data, id);
    if (r.ok) std::cout << "Moved to tomorrow. Do it tomorrow, or tomorrow's golden streak will be lost.\n";
    else std::cout << r.message << "\n";
}

void completeFlow(AppData& data) {
    std::string today = todayString();

    while (true) {
        std::cout << "\n--- Today's habits (" << today << ", "
                  << weekdayName(weekdayIndex(today)) << ") ---\n";
        int due = 0, pending = 0;
        for (const Habit& h : data.habits) {
            if (!isDueOn(h, today)) continue;
            due++;
            bool done = isDoneOn(h, today);
            if (!done) pending++;
            std::cout << (done ? "[x] " : "[ ] ") << "ID " << h.id << ": " << h.name
                      << " (" << difficultyName(h.difficulty) << ", +"
                      << basePoints(h.difficulty) << " XP)\n";
        }

        if (due == 0) {
            if (data.habits.empty()) std::cout << "You have no habits yet. Add one first.\n";
            else std::cout << "Nothing is due today. Enjoy your rest day!\n";
            return;
        }
        if (pending == 0) {
            std::cout << "All of today's habits are done. Great job!\n";
            return;
        }

        int id = readInt("ID of the habit you completed (0 = back): ", 0, data.nextHabitId);
        if (id == 0) return;

        std::vector<Event> events;
        Result r = completeHabit(data, id, events);
        if (r.ok) printEvents(events);
        else std::cout << r.message << "\n";
    }
}

// ======================= profile =======================

void showProfile(const AppData& data) {
    const Player& p = data.player;

    std::cout << "\n=== Profile ===\n";
    std::cout << "Level " << p.level << ": " << titleForLevel(p.level) << "\n";
    std::cout << "Total XP: " << p.xp << "\n";

    int next = nextLevelXp(p.level);
    if (next > 0) {
        int from = levelStartXp(p.level);
        int percent = (p.xp - from) * 100 / (next - from);
        std::string bar;
        for (int i = 0; i < 10; i++) bar += (i < percent / 10) ? '#' : '-';
        std::cout << "Next level: [" << bar << "] " << percent << "% (" << p.xp << "/" << next << " XP)\n";
    } else {
        std::cout << "Maximum level reached!\n";
    }

    std::cout << "Coins: " << p.coins << "\n";
    std::cout << "Silver streak: " << p.silverStreak << " day(s) (best " << p.bestSilver
              << ") - at least one habit done\n";
    std::cout << "Golden streak: " << p.goldenStreak << " day(s) (best " << p.bestGolden
              << ") - all habits done\n";
    std::cout << "Next week bonus in " << (7 - p.goldenStreak % 7) << " golden day(s)\n";
    if (p.bestGolden >= 365) std::cout << "Achievement: a whole year of consistency!\n";

    int due, done;
    countDueAndDone(data.habits, todayString(), due, done);
    std::cout << "Today: " << done << " of " << due << " habits done\n";
}

// ======================= reward shop =======================

static void showRewards(const AppData& data) {
    if (data.rewards.empty()) {
        std::cout << "No rewards yet. Add something you would like to give yourself.\n";
        return;
    }
    int income = perfectDayIncome(data.habits);
    for (const Reward& r : data.rewards) {
        std::cout << "ID " << r.id << ": " << r.name << " - " << r.cost << " coins";
        if (income > 0) {
            std::cout << " (about " << std::fixed << std::setprecision(1)
                      << static_cast<double>(r.cost) / income << " perfect days)";
        }
        std::cout << " [bought " << r.timesBought << "x]\n";
        if (!r.description.empty()) std::cout << "      " << r.description << "\n";
    }
}

static void addRewardFlow(AppData& data) {
    std::cout << "\n--- Add a reward ---\n";
    std::string name = readNonEmptyLine("Reward (for example: a cake, a movie night): ");
    std::string description = readLine("Description (optional, press Enter to skip): ");

    int income = perfectDayIncome(data.habits);
    int cost = 0;
    if (income > 0) {
        std::cout << "On a perfect day you earn about " << income << " coins.\n"
                  << "Hint: a small treat ~1-2 days, a medium reward ~7 days, a big one ~20-30 days.\n";
        int days = readInt("How many days of effort should it cost? (0 = type the price yourself): ", 0, 365);
        cost = days * income;
    }
    if (cost == 0) cost = readInt("Price in coins: ", 1, 1000000);

    Result r = addReward(data, name, description, cost, "");
    if (r.ok) std::cout << "Added \"" << name << "\" for " << cost << " coins.\n";
    else std::cout << r.message << "\n";
}

void shopMenu(AppData& data) {
    while (true) {
        std::cout << "\n=== Reward shop === (balance: " << data.player.coins << " coins)\n"
                  << "1. View rewards\n2. Add a reward\n3. Buy a reward\n4. Delete a reward\n0. Back\n";
        int choice = readInt("Choose: ", 0, 4);

        if (choice == 0) return;
        if (choice == 1) showRewards(data);
        if (choice == 2) addRewardFlow(data);

        if (choice == 3 || choice == 4) {
            if (data.rewards.empty()) {
                std::cout << "There are no rewards yet.\n";
                continue;
            }
            showRewards(data);
            int id = readInt("Reward ID (0 = back): ", 0, data.nextRewardId);
            if (id == 0) continue;

            if (choice == 3) {
                std::vector<Event> events;
                Result r = buyReward(data, id, events);
                if (r.ok) std::cout << events.back().text << " Coins left: " << data.player.coins << "\n";
                else std::cout << r.message << "\n";
            } else {
                std::string photo;
                Result r = deleteReward(data, id, photo);
                std::cout << (r.ok ? "Deleted.\n" : r.message + "\n");
            }
        }
    }
}

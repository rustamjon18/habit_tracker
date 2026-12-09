// storage.cpp

#include "storage.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>

#include "datetime.h"
#include "json.hpp"

using json = nlohmann::json;

bool loadData(AppData& data, const std::string& filename) {
    std::ifstream in(filename);
    if (!in) return true;  // no file yet: first run, start empty

    try {
        json j = json::parse(in);

        setDayOffset(j.value("dayOffset", 0));
        data.nextHabitId = j.value("nextHabitId", 1);
        data.nextRewardId = j.value("nextRewardId", 1);

        if (j.contains("player")) {
            const json& pj = j["player"];
            Player& p = data.player;
            p.xp = pj.value("xp", 0);
            p.level = pj.value("level", 1);
            p.coins = pj.value("coins", 0);
            p.silverStreak = pj.value("silverStreak", 0);
            p.goldenStreak = pj.value("goldenStreak", 0);
            p.bestSilver = pj.value("bestSilver", 0);
            p.bestGolden = pj.value("bestGolden", 0);
            p.lastSilverDate = pj.value("lastSilverDate", std::string(""));
            p.lastGoldenDate = pj.value("lastGoldenDate", std::string(""));
            p.lastClosedDate = pj.value("lastClosedDate", std::string(""));
        }

        if (j.contains("habits")) {
            for (const json& hj : j["habits"]) {
                Habit h;
                h.id = hj.value("id", 0);
                h.name = hj.value("name", std::string(""));
                h.icon = hj.value("icon", std::string(""));
                h.difficulty = std::max(1, std::min(3, hj.value("difficulty", 1)));
                h.lastCompleted = hj.value("lastCompleted", std::string(""));
                h.postponedFrom = hj.value("postponedFrom", std::string(""));
                h.postponedTo = hj.value("postponedTo", std::string(""));
                for (int day : hj.value("days", std::vector<int>{})) {
                    if (day >= 1 && day <= 7) h.days[day - 1] = true;
                }
                data.habits.push_back(h);
                if (h.id >= data.nextHabitId) data.nextHabitId = h.id + 1;
            }
        }

        if (j.contains("rewards")) {
            for (const json& rj : j["rewards"]) {
                Reward r;
                r.id = rj.value("id", 0);
                r.name = rj.value("name", std::string(""));
                r.description = rj.value("description", std::string(""));
                r.photo = rj.value("photo", std::string(""));
                r.cost = rj.value("cost", 0);
                r.timesBought = rj.value("timesBought", 0);
                if (r.id == 0) r.id = data.nextRewardId++;  // rewards saved by an older version
                if (r.id >= data.nextRewardId) data.nextRewardId = r.id + 1;
                data.rewards.push_back(r);
            }
        }
        return true;
    } catch (const json::exception& e) {
        // The file exists but is not valid. Keep a copy and start fresh.
        in.close();
        std::string backup = filename + ".bak";
        std::remove(backup.c_str());
        std::rename(filename.c_str(), backup.c_str());
        std::cout << "The save file was damaged. It was kept as " << backup
                  << " and a new one will be started.\n";
        data = AppData();
        setDayOffset(0);
        return false;
    }
}

bool saveData(const AppData& data, const std::string& filename) {
    json j;
    j["dayOffset"] = getDayOffset();
    j["nextHabitId"] = data.nextHabitId;
    j["nextRewardId"] = data.nextRewardId;

    const Player& p = data.player;
    j["player"] = {{"xp", p.xp},
                   {"level", p.level},
                   {"coins", p.coins},
                   {"silverStreak", p.silverStreak},
                   {"goldenStreak", p.goldenStreak},
                   {"bestSilver", p.bestSilver},
                   {"bestGolden", p.bestGolden},
                   {"lastSilverDate", p.lastSilverDate},
                   {"lastGoldenDate", p.lastGoldenDate},
                   {"lastClosedDate", p.lastClosedDate}};

    j["habits"] = json::array();
    for (const Habit& h : data.habits) {
        std::vector<int> days;  // the days array becomes a list like [1,3,5]
        for (int i = 0; i < 7; i++) {
            if (h.days[i]) days.push_back(i + 1);
        }
        json hj;
        hj["id"] = h.id;
        hj["name"] = h.name;
        hj["icon"] = h.icon;
        hj["difficulty"] = h.difficulty;
        hj["days"] = days;
        hj["lastCompleted"] = h.lastCompleted;
        hj["postponedFrom"] = h.postponedFrom;
        hj["postponedTo"] = h.postponedTo;
        j["habits"].push_back(hj);
    }

    j["rewards"] = json::array();
    for (const Reward& r : data.rewards) {
        json rj;
        rj["id"] = r.id;
        rj["name"] = r.name;
        rj["description"] = r.description;
        rj["photo"] = r.photo;
        rj["cost"] = r.cost;
        rj["timesBought"] = r.timesBought;
        j["rewards"].push_back(rj);
    }

    std::ofstream out(filename);
    if (!out) return false;
    out << j.dump(2, ' ', false, json::error_handler_t::replace) << "\n";  // dump(2) = pretty print
    return static_cast<bool>(out);
}

// main_web.cpp
// Entry point of the WEB version of SmallWins.
// This program is a small web server: the browser page asks it for data and sends it actions,
// and all the rules (XP, levels, streaks, coins) are still C++ code from the core files.

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>

#include "httplib.h"
#include "json.hpp"

#include "data.h"
#include "datetime.h"
#include "game.h"
#include "habit.h"
#include "shop.h"
#include "storage.h"
#include "textutil.h"

using json = nlohmann::json;
namespace fs = std::filesystem;

static const std::string SAVE_FILE = "habits.json";
static const std::string UPLOADS_DIR = "uploads";
static const int PORT = 8080;

static AppData g_data;                   // the one copy of all the data
static std::mutex g_mutex;               // only one request may touch g_data at a time
static std::vector<Event> g_pendingEvents;  // events from startup, shown on the first page load

// ======================= turning data into JSON =======================

static json eventsToJson(const std::vector<Event>& events) {
    json list = json::array();
    for (const Event& e : events) {
        list.push_back({{"type", e.type}, {"text", e.text}, {"amount", e.amount}});
    }
    return list;
}

// Builds everything the page needs to draw itself.
static json stateToJson(const AppData& data) {
    const Player& p = data.player;
    std::string today = todayString();
    std::string tomorrow = addDays(today, 1);
    int due, done;
    countDueAndDone(data.habits, today, due, done);
    int income = perfectDayIncome(data.habits);

    json j;
    j["today"] = today;
    j["weekday"] = weekdayIndex(today);
    j["todayDue"] = due;
    j["todayDone"] = done;
    j["perfectDayIncome"] = income;

    json player;
    player["xp"] = p.xp;
    player["level"] = p.level;
    player["title"] = titleForLevel(p.level);
    player["maxLevel"] = maxLevel();
    player["levelStartXp"] = levelStartXp(p.level);
    player["nextLevelXp"] = nextLevelXp(p.level);  // -1 at the maximum level
    player["coins"] = p.coins;
    player["silverStreak"] = p.silverStreak;
    player["goldenStreak"] = p.goldenStreak;
    player["bestSilver"] = p.bestSilver;
    player["bestGolden"] = p.bestGolden;
    player["weekBonusIn"] = 7 - p.goldenStreak % 7;
    j["player"] = player;

    j["habits"] = json::array();
    for (const Habit& h : data.habits) {
        bool dueToday = isDueOn(h, today);

        json hj;
        hj["id"] = h.id;
        hj["name"] = h.name;
        hj["icon"] = h.icon;
        hj["difficulty"] = h.difficulty;
        hj["difficultyName"] = difficultyName(h.difficulty);
        hj["points"] = basePoints(h.difficulty);
        hj["days"] = json::array();
        for (int i = 0; i < 7; i++) hj["days"].push_back(h.days[i]);
        hj["schedule"] = scheduleText(h);
        hj["dueToday"] = dueToday;
        hj["doneToday"] = dueToday && isDoneOn(h, today);
        hj["movedAway"] = (h.postponedFrom == today && h.postponedTo == tomorrow);
        hj["movedHere"] = (h.postponedTo == today);
        hj["canPostpone"] = canPostpone(h, today);

        // For habits that are not due today: when are they due next?
        std::string nextDue;
        if (!dueToday) {
            for (int i = 1; i <= 7; i++) {
                std::string day = addDays(today, i);
                if (isDueOn(h, day)) {
                    nextDue = (i == 1) ? "Tomorrow" : weekdayName(weekdayIndex(day));
                    break;
                }
            }
        }
        hj["nextDue"] = nextDue;
        j["habits"].push_back(hj);
    }

    j["rewards"] = json::array();
    for (const Reward& r : data.rewards) {
        json rj;
        rj["id"] = r.id;
        rj["name"] = r.name;
        rj["description"] = r.description;
        rj["photo"] = r.photo.empty() ? "" : "/uploads/" + r.photo;
        rj["cost"] = r.cost;
        rj["timesBought"] = r.timesBought;
        if (income > 0) rj["perfectDays"] = std::round(static_cast<double>(r.cost) / income * 10.0) / 10.0;
        else rj["perfectDays"] = nullptr;
        j["rewards"].push_back(rj);
    }
    return j;
}

// ======================= sending answers =======================

static void sendJson(httplib::Response& res, const json& j, int status) {
    res.status = status;
    // "replace" swaps any invalid UTF-8 byte for a placeholder instead of throwing an error
    res.set_content(j.dump(-1, ' ', false, json::error_handler_t::replace),
                    "application/json; charset=utf-8");
}

// Every answer has the same shape: ok, error, events (pop-ups) and the full new state.
static void reply(httplib::Response& res, bool ok, const std::string& error,
                  const std::vector<Event>& events, int status) {
    json j;
    j["ok"] = ok;
    j["error"] = error;
    j["events"] = eventsToJson(events);
    j["state"] = stateToJson(g_data);
    sendJson(res, j, status);
}

// The steps shared by every action: lock, close past days, run the action,
// update the streaks, save the file, send the new state.
template <typename Action>
static void handleAction(const httplib::Request& req, httplib::Response& res,
                         bool needsBody, Action action) {
    std::lock_guard<std::mutex> lock(g_mutex);
    std::vector<Event> events;

    json body = json::object();
    if (needsBody) {
        body = json::parse(req.body, nullptr, false);  // false = do not throw on bad JSON
        if (body.is_discarded() || !body.is_object()) {
            reply(res, false, "The request was not understood.", events, 400);
            return;
        }
    }

    refresh(g_data, events);  // first catch up on days that passed
    Result result;
    try {
        result = action(body, events);
    } catch (const json::exception&) {
        result = failure("Some of the data was not valid.");
    }
    refresh(g_data, events);  // then update today's streaks

    if (!saveData(g_data, SAVE_FILE)) {
        result = failure("Could not save to " + SAVE_FILE + ".");
    }
    reply(res, result.ok, result.message, events, result.ok ? 200 : 400);
}

// ======================= helpers for the routes =======================

// Reads "days": [1,3,5] from the request into the 7-flag array.
static void readDays(const json& body, bool days[7]) {
    for (int i = 0; i < 7; i++) days[i] = false;
    std::vector<int> list = body.value("days", std::vector<int>{});
    for (int d : list) {
        if (d >= 1 && d <= 7) days[d - 1] = true;
    }
}

// Checks the photo sent by the page ("data:image/jpeg;base64,....") and decodes it.
static Result decodePhoto(const std::string& dataUrl, int rewardId,
                          std::string& fileName, std::string& bytes) {
    const std::string marker = ";base64,";
    if (dataUrl.rfind("data:image/", 0) != 0) return failure("The photo must be an image.");

    std::size_t markerPosition = dataUrl.find(marker);
    if (markerPosition == std::string::npos) return failure("The photo data is not valid.");

    std::string type = dataUrl.substr(11, markerPosition - 11);  // "data:image/" has 11 characters
    std::string extension;
    if (type == "jpeg" || type == "jpg") extension = "jpg";
    else if (type == "png") extension = "png";
    else if (type == "webp") extension = "webp";
    else if (type == "gif") extension = "gif";
    else return failure("Please use a JPG, PNG, WEBP or GIF photo.");

    if (!base64Decode(dataUrl.substr(markerPosition + marker.size()), bytes)) {
        return failure("The photo data is not valid.");
    }
    if (bytes.empty() || bytes.size() > 5 * 1024 * 1024) {
        return failure("The photo is too large (maximum 5 MB).");
    }

    fileName = "reward_" + std::to_string(rewardId) + "." + extension;
    return success();
}

static bool isSafeFileName(const std::string& name) {
    return !name.empty() && name.find('/') == std::string::npos &&
           name.find('\\') == std::string::npos && name.find("..") == std::string::npos;
}

static void deletePhotoFile(const std::string& fileName) {
    if (!isSafeFileName(fileName)) return;
    std::error_code ignored;
    fs::remove(fs::path(UPLOADS_DIR) / fileName, ignored);
}

static std::string readTextFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return "";
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

static void openBrowser(const std::string& url) {
#ifdef _WIN32
    std::string command = "start \"\" \"" + url + "\"";
#elif defined(__APPLE__)
    std::string command = "open \"" + url + "\"";
#else
    std::string command = "xdg-open \"" + url + "\" >/dev/null 2>&1 &";
#endif
    int ignored = std::system(command.c_str());
    (void)ignored;  // opening the browser is a convenience; it does not matter if it fails
}

// ======================= main =======================

int main() {
    loadData(g_data, SAVE_FILE);
    refresh(g_data, g_pendingEvents);  // streaks broken while the program was closed
    saveData(g_data, SAVE_FILE);

    std::error_code ignored;
    fs::create_directories(UPLOADS_DIR, ignored);

    httplib::Server server;
    server.set_payload_max_length(8 * 1024 * 1024);
    server.set_default_headers({{"Cache-Control", "no-store"}});

    // A crash inside a route becomes an error answer instead of closing the program.
    server.set_exception_handler([](const httplib::Request&, httplib::Response& res, std::exception_ptr) {
        res.status = 500;
        res.set_content("{\"ok\":false,\"error\":\"Server error.\"}", "application/json");
    });

    // ----- static files: the page itself and the reward photos -----
    if (!server.set_mount_point("/uploads", "./" + UPLOADS_DIR) ||
        !server.set_mount_point("/", "./web")) {
        std::cout << "Could not find the 'web' folder. Run this program from the SmallWins folder.\n";
        return 1;
    }

    // ----- the hidden demo page -----
    server.Get("/time-machine", [](const httplib::Request&, httplib::Response& res) {
        std::string page = readTextFile("secret/time-machine.html");
        if (page.empty()) {
            res.status = 404;
            res.set_content("secret/time-machine.html not found", "text/plain");
            return;
        }
        res.set_content(page, "text/html; charset=utf-8");
    });

    // ----- read everything -----
    server.Get("/api/state", [](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(g_mutex);
        std::vector<Event> events = g_pendingEvents;  // startup events are delivered once
        g_pendingEvents.clear();
        refresh(g_data, events);
        saveData(g_data, SAVE_FILE);
        reply(res, true, "", events, 200);
    });

    // ----- habits -----
    server.Post("/api/habits", [](const httplib::Request& req, httplib::Response& res) {
        handleAction(req, res, true, [](json& body, std::vector<Event>&) {
            bool days[7];
            readDays(body, days);
            return addHabit(g_data, body.value("name", std::string("")),
                            body.value("icon", std::string("")), body.value("difficulty", 1), days);
        });
    });

    server.Put(R"(/api/habits/(\d{1,9}))", [](const httplib::Request& req, httplib::Response& res) {
        int id = std::stoi(req.matches[1].str());
        handleAction(req, res, true, [id](json& body, std::vector<Event>&) {
            bool days[7];
            readDays(body, days);
            return updateHabit(g_data, id, body.value("name", std::string("")),
                               body.value("icon", std::string("")), body.value("difficulty", 1), days);
        });
    });

    server.Delete(R"(/api/habits/(\d{1,9}))", [](const httplib::Request& req, httplib::Response& res) {
        int id = std::stoi(req.matches[1].str());
        handleAction(req, res, false, [id](json&, std::vector<Event>&) {
            return deleteHabit(g_data, id);
        });
    });

    server.Post(R"(/api/habits/(\d{1,9})/complete)", [](const httplib::Request& req, httplib::Response& res) {
        int id = std::stoi(req.matches[1].str());
        handleAction(req, res, false, [id](json&, std::vector<Event>& events) {
            return completeHabit(g_data, id, events);
        });
    });

    server.Post(R"(/api/habits/(\d{1,9})/postpone)", [](const httplib::Request& req, httplib::Response& res) {
        int id = std::stoi(req.matches[1].str());
        handleAction(req, res, false, [id](json&, std::vector<Event>&) {
            return postponeHabit(g_data, id);
        });
    });

    // ----- rewards -----
    server.Post("/api/rewards", [](const httplib::Request& req, httplib::Response& res) {
        handleAction(req, res, true, [](json& body, std::vector<Event>&) -> Result {
            std::string photoData = body.value("photo", std::string(""));
            std::string photoFile, photoBytes;

            if (!photoData.empty()) {
                Result decoded = decodePhoto(photoData, g_data.nextRewardId, photoFile, photoBytes);
                if (!decoded.ok) return decoded;

                std::error_code ignoredError;
                fs::create_directories(UPLOADS_DIR, ignoredError);
                std::ofstream out(fs::path(UPLOADS_DIR) / photoFile, std::ios::binary);
                if (!out) return failure("The photo could not be stored.");
                out.write(photoBytes.data(), static_cast<std::streamsize>(photoBytes.size()));
            }

            Result added = addReward(g_data, body.value("name", std::string("")),
                                     body.value("description", std::string("")),
                                     body.value("cost", 0), photoFile);
            if (!added.ok && !photoFile.empty()) deletePhotoFile(photoFile);  // do not keep an orphan file
            return added;
        });
    });

    server.Post(R"(/api/rewards/(\d{1,9})/buy)", [](const httplib::Request& req, httplib::Response& res) {
        int id = std::stoi(req.matches[1].str());
        handleAction(req, res, false, [id](json&, std::vector<Event>& events) {
            return buyReward(g_data, id, events);
        });
    });

    server.Delete(R"(/api/rewards/(\d{1,9}))", [](const httplib::Request& req, httplib::Response& res) {
        int id = std::stoi(req.matches[1].str());
        handleAction(req, res, false, [id](json&, std::vector<Event>&) {
            std::string photo;
            Result result = deleteReward(g_data, id, photo);
            if (result.ok) deletePhotoFile(photo);
            return result;
        });
    });

    // ----- secret demo tools (used by the /time-machine page) -----
    server.Post("/api/secret/next-day", [](const httplib::Request& req, httplib::Response& res) {
        handleAction(req, res, false, [](json&, std::vector<Event>&) {
            setDayOffset(getDayOffset() + 1);
            return success();
        });
    });

    server.Post("/api/secret/wipe", [](const httplib::Request& req, httplib::Response& res) {
        handleAction(req, res, false, [](json&, std::vector<Event>&) {
            g_data = AppData();
            setDayOffset(0);
            std::error_code ignoredError;
            fs::remove_all(UPLOADS_DIR, ignoredError);
            fs::create_directories(UPLOADS_DIR, ignoredError);
            return success();
        });
    });

    // ----- start -----
    // 127.0.0.1 means "this computer only": nobody else on the network can open it.
    if (!server.bind_to_port("127.0.0.1", PORT)) {
        std::cout << "Could not start: port " << PORT << " is already in use.\n"
                  << "Close the other SmallWins window (or the program using that port) and try again.\n";
        return 1;
    }

    std::string url = "http://localhost:" + std::to_string(PORT);
    std::cout << "SmallWins is running at " << url << "\n"
              << "Your browser should open by itself. Keep this window open while you use the app.\n"
              << "Press Ctrl+C (or close this window) to stop.\n";
    openBrowser(url);

    server.listen_after_bind();  // waits for requests until the program is stopped
    return 0;
}

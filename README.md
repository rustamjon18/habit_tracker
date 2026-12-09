# SmallWins: a gamified habit tracker in C++

SmallWins turns small daily actions into visible progress. You create habits, tick them off,
and earn **XP, coins, levels, titles and two kinds of streaks**. Rewards you invent for yourself
(a cake, a movie night, new shoes) can be bought with the coins you earn.

It is a **C++ program that works offline**: no account, no internet, no subscription.
All progress is saved to a single file, `habits.json`.

The project has **two programs that share one C++ core** (the rules):

| Program | What it is | Start it with |
|---|---|---|
| **Web version** | A small C++ web server. You use it in your browser at `http://localhost:8080` | `smallwins_web` |
| **Console version** | A text menu in the terminal, no browser needed | `smallwins_console` |

> **Note on AI use.** The C++ code was written with the help of an AI assistant (Claude by Anthropic),
> and the web page (HTML, CSS, JavaScript in the `web` folder) was generated with AI to make the
> demo clearer. The assessed part of the project
> is the C++ backend in `src/`.

## Screenshots

| Dashboard | Level-up page | Reward shop |
|---|---|---|
| ![Dashboard](docs/screenshots/dashboard.png) | ![Level-up](docs/screenshots/level-up.png) | ![Rewards](docs/screenshots/rewards.png) |



## Features

- **Habits** with a name, an emoji icon (web), a difficulty (Easy, Medium, Hard) and **chosen weekdays**
  (for example Mon, Wed, Fri). Add, edit and delete them.
- **Move a habit to tomorrow** (once per habit). Today can still be a golden day, but tomorrow you must do it.
- **XP and levels**: 10 levels with titles from *Beginner* to *Legend*.
- **Two streaks**
  - **Silver streak**: counts a day when at least one due habit is done.
  - **Golden streak**: counts a day when *all* due habits are done.
  - A day with no habits due is a rest day: nothing is gained or lost.
- **Bonuses**: golden day, perfect week (every 7th golden day), perfect month (every 30th), and a top achievement at 365.
- **Coins and a reward shop**: you create rewards (name, description, photo) and set the price.
  The program helps with a **"days of effort" price helper** that converts days into coins.
- **Autosave** after every action, and safe handling of invalid input or a damaged save file.
- **Level-up page** and pop-ups for every change (web version).

## How it works

```mermaid
flowchart LR
    A[Browser page] -->|HTTP request| B[main_web.cpp<br/>web server]
    B --> C[C++ core<br/>habit, game, shop]
    C --> D[(habits.json)]
    C --> B
    B -->|JSON answer| A
```

The **core** (`habit`, `game`, `shop`, `storage`, `datetime`) never prints anything. It changes the data and
returns a `Result` plus a list of `Event` structs ("+20 XP", "silver streak 3", "level up").
The console version prints those events, and the web server sends them to the page as JSON, which shows them as pop-ups.

## Project structure

```
SmallWins/
├── src/                  C++ source code
│   ├── data.h            data types: Habit, Player, Reward, AppData, Event, Result
│   ├── datetime.*        dates as "YYYY-MM-DD", weekdays, days between dates
│   ├── textutil.*        trimming text, base64 decoding (reward photos)
│   ├── habit.*           habit rules (due, done, points) and add/edit/delete/move
│   ├── game.*            XP, levels, streaks, bonuses, completing habits
│   ├── shop.*            rewards: add, buy, delete
│   ├── storage.*         save and load habits.json
│   ├── input.*           safe keyboard input (console)
│   ├── console_ui.*      text screens (console)
│   ├── main_console.cpp  entry point of the console version
│   └── main_web.cpp      entry point of the web version (server and routes)
├── third_party/          json.hpp (nlohmann/json), httplib.h (cpp-httplib)
├── web/                  the web page: index.html, style.css, app.js
├── secret/               time-machine.html (hidden demo page)
├── uploads/              reward photos (created by the program)
├── docs/screenshots/     screenshots used in this README
├── build_web.bat / .sh
└── build_console.bat / .sh
```

## Requirements

- A C++17 compiler: **g++ 9 or newer** (on Windows: MinGW-w64 / MSYS2 with POSIX threads).
- Nothing else to install. The two libraries are single header files already in `third_party/`:
  - [nlohmann/json](https://github.com/nlohmann/json) (MIT licence) for the JSON file.
  - [cpp-httplib](https://github.com/yhirose/cpp-httplib) (MIT licence) for the web server.
- A web browser (web version only).

## Build and run

**Always start the program from the project folder** (it looks for `web`, `secret`, `uploads` and `habits.json` there).

### Windows (PowerShell, inside the project folder)

```powershell
.\build_web.bat          # builds smallwins_web.exe (20-40 seconds)
.\smallwins_web.exe      # starts the server and opens your browser
```

```powershell
.\build_console.bat      # builds smallwins_console.exe
.\smallwins_console.exe
```

In *Command Prompt* the same commands work without the `.\` in front.

### Linux and macOS

```bash
./build_web.sh && ./smallwins_web
./build_console.sh && ./smallwins_console
```

### Manual build command (web version)

```bash
g++ -std=c++17 -O1 -pthread -Isrc -Ithird_party src/main_web.cpp src/datetime.cpp src/habit.cpp \
    src/game.cpp src/shop.cpp src/storage.cpp src/textutil.cpp -o smallwins_web
```
(On Windows add `-lws2_32`.)

### Using it

- **Web version**: open `http://localhost:8080` (it opens by itself). Everything saves automatically,
  so you can close the tab at any time. Stop the program with `Ctrl+C` or by closing its window.
- **Console version**: choose a menu number. `0` saves and exits.
- Do not run both versions at the same time: they share `habits.json`.
- Hidden demo page for testing streaks: `http://localhost:8080/time-machine` (jump to the next day, or wipe all data).

## Sample session (console version)

The typed input is shown right after each prompt. It includes two invalid inputs (`abc` as a menu choice and `9` as a difficulty),
which are rejected and asked again.

```text
Welcome to SmallWins!
=== SmallWins ===  2026-12-09 (Wed)
Level 1 Beginner | 0 XP | 0 coins | Silver 0 | Golden 0
1. Add a habit
2. Complete today's habits
3. View profile, level and streaks
4. Edit or delete a habit
5. Move a habit to tomorrow
6. Reward shop
7. View all habits
9. Demo: jump to the next day (for testing streaks)
0. Save and exit
Choose an option: abc
Please enter a whole number.
Choose an option: 1
--- Add a habit ---
Habit name: Read 20 pages
Difficulty: 1 = Easy (+10 XP), 2 = Medium (+20 XP), 3 = Hard (+30 XP)
Choose difficulty (1-3): 9
Please enter a number from 1 to 3.
Choose difficulty (1-3): 2
Days of the week: 1=Mon 2=Tue 3=Wed 4=Thu 5=Fri 6=Sat 7=Sun
Example: 1-3-5 for Mon, Wed, Fri. Use 1-2-3-4-5-6-7 for every day.
Days: 1-2-3-4-5-6-7
Added "Read 20 pages".
   ... (menu shown again) ...
Choose an option: 2
--- Today's habits (2026-12-09, Wed) ---
[ ] ID 1: Read 20 pages (Medium, +20 XP)
ID of the habit you completed (0 = back): 1
  +20 XP (Read 20 pages)
  +20 coins
  Silver streak: 1 day(s)
  GOLDEN DAY! Golden streak: 1 day(s)
  +20 XP (Golden day bonus)
  +20 coins
--- Today's habits (2026-12-09, Wed) ---
[x] ID 1: Read 20 pages (Medium, +20 XP)
All of today's habits are done. Great job!
   ... (menu shown again) ...
Choose an option: 3
=== Profile ===
Level 1: Beginner
Total XP: 40
Next level: [####------] 40% (40/100 XP)
Coins: 40
Silver streak: 1 day(s) (best 1) - at least one habit done
Golden streak: 1 day(s) (best 1) - all habits done
Next week bonus in 6 golden day(s)
Today: 1 of 1 habits done
   ... (menu shown again) ...
Choose an option: 0
Progress saved. Goodbye!
```

## Rules

| Habit difficulty | XP and coins |
|---|---|
| Easy | 10 |
| Medium | 20 |
| Hard | 30 |

- **Bonuses** (XP and coins): golden day +20, every 7th golden day +100, every 30th +300, 365 golden days +1000.
- **Levels** (XP needed): 1 Beginner 0 · 2 Starter 100 · 3 Apprentice 250 · 4 Achiever 450 · 5 Committed 700 ·
  6 Disciplined 1000 · 7 Veteran 1400 · 8 Master 1900 · 9 Champion 2500 · 10 Legend 3200.
- **Streaks** are checked when the program starts and after every action: if a day with due habits passed
  without a done habit, the silver streak resets; if not every due habit was done, the golden streak resets.
- **Price helper**: a "perfect day" is a day on which you complete everything due. The program computes the
  average coins of a perfect day, so a reward that costs "5 days of effort" is priced as 5 times that amount.

## C++ concepts used

Structs and `std::vector`, fixed arrays (`days[7]`, level tables), functions split into modules (`.h` and `.cpp`),
strings and dates (`<ctime>`), references and `const`, file handling (`ifstream`, `ofstream`) with JSON,
`switch` and loops, input validation (`cin.fail`), `std::mutex` for the web server, lambdas, and `std::filesystem`.

## Data file

`habits.json` is created on the first run. Short example:

```json
{
  "player": { "xp": 40, "level": 1, "coins": 40, "silverStreak": 1, "goldenStreak": 1 },
  "habits": [
    { "id": 1, "name": "Read 20 pages", "difficulty": 2, "days": [1,2,3,4,5,6,7], "lastCompleted": "2026-12-09" }
  ],
  "rewards": []
}
```

## Web API (used by the page)

| Method and path | What it does |
|---|---|
| `GET /api/state` | Everything the page needs to draw itself |
| `POST /api/habits` | Add a habit |
| `PUT /api/habits/{id}` | Edit a habit |
| `DELETE /api/habits/{id}` | Delete a habit |
| `POST /api/habits/{id}/complete` | Complete a habit |
| `POST /api/habits/{id}/postpone` | Move a habit to tomorrow |
| `POST /api/rewards` | Add a reward (with optional photo) |
| `POST /api/rewards/{id}/buy` | Buy a reward |
| `DELETE /api/rewards/{id}` | Delete a reward |

Every answer has the same shape: `ok`, `error`, `events` (pop-ups) and the new `state`.

## Testing

The core rules and every server route were tested with scripted inputs: valid and invalid input, completing a habit twice,
moving a habit, skipping days with the demo tool to break streaks, buying with too few coins, a damaged `habits.json`,
and photo upload and deletion. The web page was checked in a simulated browser. The full test table is in the project report.

## Troubleshooting

| Problem | Fix |
|---|---|
| PowerShell says the `.bat` or `.exe` is not recognized | Put `.\` in front: `.\build_web.bat` |
| `g++` is not recognized | Install a C++ compiler (MSYS2 / MinGW-w64) and reopen the terminal |
| "port 8080 is already in use" | Close the other SmallWins window and start again |
| "Could not find the 'web' folder" | Start the program from the project folder |

## Author

**Rustamjon Qosimjonov**, team *Small Wins*, Computer Programming (CS-1), Central Asian University.

## Future improvements

Statistics and charts, reminders, editing rewards, export and import of data, unit tests for the core,
and packing the web page inside the program.

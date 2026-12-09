#!/bin/sh
echo "Building SmallWins (console version)..."
g++ -std=c++17 -Wall -Wextra -Isrc -Ithird_party src/main_console.cpp src/console_ui.cpp src/input.cpp src/datetime.cpp src/habit.cpp src/game.cpp src/shop.cpp src/storage.cpp src/textutil.cpp -o smallwins_console && echo "BUILD OK. Start it with: ./smallwins_console"

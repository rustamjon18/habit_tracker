#!/bin/sh
echo "Building SmallWins (web version)..."
g++ -std=c++17 -O1 -Wall -Wextra -pthread -Isrc -Ithird_party src/main_web.cpp src/datetime.cpp src/habit.cpp src/game.cpp src/shop.cpp src/storage.cpp src/textutil.cpp -o smallwins_web && echo "BUILD OK. Start it with: ./smallwins_web"

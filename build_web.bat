@echo off
echo Building SmallWins (web version)... this takes 20-40 seconds.
g++ -std=c++17 -O1 -Wall -Wextra -D_WIN32_WINNT=0x0A00 -Isrc -Ithird_party src/main_web.cpp src/datetime.cpp src/habit.cpp src/game.cpp src/shop.cpp src/storage.cpp src/textutil.cpp -o smallwins_web -lws2_32
if errorlevel 1 (
  echo.
  echo BUILD FAILED. Read the error text above.
) else (
  echo.
  echo BUILD OK. Start it with:  .\smallwins_web.exe
)

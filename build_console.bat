@echo off
echo Building SmallWins (console version)... this takes 15-30 seconds.
g++ -std=c++17 -Wall -Wextra -Isrc -Ithird_party src/main_console.cpp src/console_ui.cpp src/input.cpp src/datetime.cpp src/habit.cpp src/game.cpp src/shop.cpp src/storage.cpp src/textutil.cpp -o smallwins_console
if errorlevel 1 (
  echo.
  echo BUILD FAILED. Read the error text above.
) else (
  echo.
  echo BUILD OK. Start it with:  .\smallwins_console.exe
)

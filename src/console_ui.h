// AI assistance: written with the help of Claude (Anthropic). Author: Rustamjon Qosimjonov.
// console_ui.h
// The text screens of the console version. They only talk to the user;
// all the rules live in the core files.

#ifndef CONSOLE_UI_H
#define CONSOLE_UI_H

#include <vector>

#include "data.h"

void printEvents(const std::vector<Event>& events);
void listHabits(const std::vector<Habit>& habits);
void addHabitFlow(AppData& data);
void editOrDeleteFlow(AppData& data);
void postponeFlow(AppData& data);
void completeFlow(AppData& data);
void showProfile(const AppData& data);
void shopMenu(AppData& data);

#endif

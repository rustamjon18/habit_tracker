// input.h
// Declarations of the functions that read user input safely.

#ifndef INPUT_H
#define INPUT_H

#include <string>

// Keeps asking until the user types a whole number between minValue and maxValue.
int readInt(const std::string& prompt, int minValue, int maxValue);

// Keeps asking until the user types something that is not empty or only spaces.
std::string readNonEmptyLine(const std::string& prompt);

// Reads one line. The line may be empty (used for optional text).
std::string readLine(const std::string& prompt);

// Keeps asking until the user types y/yes or n/no. Returns true for yes.
bool readYesNo(const std::string& prompt);

#endif

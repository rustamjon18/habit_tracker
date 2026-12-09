// input.cpp
// Definitions of the functions declared in input.h.

#include "input.h"

#include <iostream>
#include <cctype>
#include <limits>

int readInt(const std::string& prompt, int minValue, int maxValue) {
    int value;

    while (true) {
        std::cout << prompt;
        std::cin >> value;

        // The user typed something that is not a number (for example "abc").
        if (std::cin.fail()) {
            std::cin.clear();  // reset cin's error state so it can be used again
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');  // throw away the bad line
            std::cout << "Please enter a whole number.\n";
            continue;  // go back to the top of the loop and ask again
        }

        // Throw away anything left on the line (like the Enter key press).
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        // It is a number, but is it inside the allowed range?
        if (value < minValue || value > maxValue) {
            std::cout << "Please enter a number from " << minValue
                      << " to " << maxValue << ".\n";
            continue;
        }

        return value;  // valid input: leave the function and give the value back
    }
}

std::string readNonEmptyLine(const std::string& prompt) {
    std::string line;

    while (true) {
        std::cout << prompt;
        std::getline(std::cin, line);

        // find_first_not_of finds the first character that is NOT a space or tab.
        // If there is none, the line is empty or only spaces, so npos is returned.
        if (line.find_first_not_of(" \t") != std::string::npos) {
            return line;
        }

        std::cout << "This cannot be empty. Please try again.\n";
    }
}

bool readYesNo(const std::string& prompt) {
    while (true) {
        std::string answer = readNonEmptyLine(prompt + " (y/n): ");

        // Convert to lower case so "Y", "Yes" and "yes" all work.
        for (char& c : answer) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }

        if (answer == "y" || answer == "yes") return true;
        if (answer == "n" || answer == "no") return false;

        std::cout << "Please type y or n.\n";
    }
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

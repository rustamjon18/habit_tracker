// datetime.cpp

#include "datetime.h"

#include <cmath>
#include <ctime>

static int dayOffset = 0;  // only used by the demo "jump to next day" option

static const char* WEEKDAY_NAMES[7] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};

// Turns "2026-11-26" into a std::tm (the C time structure).
// Hour 12 is used so daylight-saving changes can never shift the date.
static std::tm makeTm(const std::string& date) {
    std::tm t = {};
    t.tm_year = std::stoi(date.substr(0, 4)) - 1900;  // tm_year counts from 1900
    t.tm_mon = std::stoi(date.substr(5, 2)) - 1;      // tm_mon is 0-11
    t.tm_mday = std::stoi(date.substr(8, 2));
    t.tm_hour = 12;
    t.tm_isdst = -1;                                  // let the system decide
    return t;
}

// Turns a std::tm back into "YYYY-MM-DD".
static std::string formatDate(const std::tm& t) {
    char buffer[16];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", &t);
    return std::string(buffer);
}

std::string addDays(const std::string& date, int n) {
    std::tm t = makeTm(date);
    t.tm_mday += n;   // may become 35, -3 ... mktime fixes it
    std::mktime(&t);  // normalizes the date (handles months and years)
    return formatDate(t);
}

std::string todayString() {
    std::time_t now = std::time(nullptr);
    std::tm local = {};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    return addDays(formatDate(local), dayOffset);
}

int weekdayIndex(const std::string& date) {
    std::tm t = makeTm(date);
    std::mktime(&t);               // fills in tm_wday (0 = Sunday ... 6 = Saturday)
    return (t.tm_wday + 6) % 7;    // shift so that 0 = Monday ... 6 = Sunday
}

std::string weekdayName(int index) {
    return WEEKDAY_NAMES[index];
}

int daysBetween(const std::string& from, const std::string& to) {
    std::tm a = makeTm(from);
    std::tm b = makeTm(to);
    std::time_t ta = std::mktime(&a);
    std::time_t tb = std::mktime(&b);
    return static_cast<int>(std::lround(std::difftime(tb, ta) / 86400.0));  // 86400 s = 1 day
}

void setDayOffset(int offset) { dayOffset = offset; }
int getDayOffset() { return dayOffset; }

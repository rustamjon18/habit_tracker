// datetime.h
// Date helpers. Dates are text in the form "YYYY-MM-DD".

#ifndef DATETIME_H
#define DATETIME_H

#include <string>

std::string todayString();                                    // today's date (plus the demo offset)
std::string addDays(const std::string& date, int n);          // date + n days (n can be negative)
int weekdayIndex(const std::string& date);                    // 0 = Mon ... 6 = Sun
std::string weekdayName(int index);                           // "Mon" ... "Sun"
int daysBetween(const std::string& from, const std::string& to);  // to - from, in days

// Demo/testing tool: shifts "today" forward by some days so streaks can be tested quickly.
void setDayOffset(int offset);
int getDayOffset();

#endif

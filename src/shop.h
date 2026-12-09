// shop.h
// Rewards the user creates for himself and buys with coins. No printing here.

#ifndef SHOP_H
#define SHOP_H

#include <string>
#include <vector>

#include "data.h"

int findRewardIndexById(const std::vector<Reward>& rewards, int id);  // -1 if not found

Result addReward(AppData& data, const std::string& name, const std::string& description,
                 int cost, const std::string& photo);
Result buyReward(AppData& data, int id, std::vector<Event>& events);
// On success, photoToDelete holds the photo file name (so the caller can delete the file).
Result deleteReward(AppData& data, int id, std::string& photoToDelete);

#endif

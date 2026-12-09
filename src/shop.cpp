// shop.cpp

#include "shop.h"

#include "textutil.h"

int findRewardIndexById(const std::vector<Reward>& rewards, int id) {
    for (int i = 0; i < static_cast<int>(rewards.size()); i++) {
        if (rewards[i].id == id) return i;
    }
    return -1;
}

Result addReward(AppData& data, const std::string& name, const std::string& description,
                 int cost, const std::string& photo) {
    std::string cleanName = trimText(name);
    if (cleanName.empty()) return failure("Please give the reward a name.");
    if (cleanName.size() > 100) return failure("The name is too long (maximum 100 characters).");
    if (description.size() > 500) return failure("The description is too long (maximum 500 characters).");
    if (cost < 1 || cost > 1000000) return failure("The price must be between 1 and 1,000,000 coins.");

    Reward r;
    r.id = data.nextRewardId++;
    r.name = cleanName;
    r.description = trimText(description);
    r.photo = photo;
    r.cost = cost;
    data.rewards.push_back(r);
    return success();
}

Result buyReward(AppData& data, int id, std::vector<Event>& events) {
    int index = findRewardIndexById(data.rewards, id);
    if (index < 0) return failure("That reward does not exist anymore.");

    Reward& r = data.rewards[index];
    if (data.player.coins < r.cost) {
        return failure("Not enough coins. You need " + std::to_string(r.cost - data.player.coins) + " more.");
    }

    data.player.coins -= r.cost;
    r.timesBought++;
    events.push_back({"spent", "Enjoy your " + r.name + "! You earned it.", r.cost});
    return success();
}

Result deleteReward(AppData& data, int id, std::string& photoToDelete) {
    int index = findRewardIndexById(data.rewards, id);
    if (index < 0) return failure("That reward does not exist anymore.");

    photoToDelete = data.rewards[index].photo;
    data.rewards.erase(data.rewards.begin() + index);
    return success();
}

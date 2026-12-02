#pragma once

#include <cstddef>
#include <string>

namespace warva {

struct PlayerProfile {
    static constexpr std::size_t maxNameLength = 22;
    static constexpr int expPerLevel = 100;
    static constexpr int expPerOrder = 20;
    static constexpr int expPerWin = 50;

    std::string name;
    int totalExp = 0;

    int level() const { return 1 + totalExp / expPerLevel; }
    int levelExp() const { return totalExp % expPerLevel; }

    static bool acceptsNameCharacter(unsigned int character);
    static std::string trimName(const std::string& name);
    void addExp(int amount);
    void load();
    void save() const;
    static int loadVolume();
    static void saveVolume(int volume);
};

} // namespace warva

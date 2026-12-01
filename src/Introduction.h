#pragma once

#include "PlayerProfile.h"
#include <string>

namespace warva {

enum class Page { Shift, Title, Credits, Settings, CharacterSelect, Introduction, Guide, Pause, Build };

struct Introduction {
    enum class Beat { Welcome, Name, Assignment, Ready };

    static constexpr float buttonX = 939.0f;
    static constexpr float buttonY = 603.0f;
    static constexpr float buttonWidth = 190.0f;
    static constexpr float buttonHeight = 48.0f;

    Beat beat = Beat::Welcome;
    std::string name;
    float elapsed = 0.0f;
    bool buttonHovered = false;
    bool nameRequired = false;
};

} // namespace warva

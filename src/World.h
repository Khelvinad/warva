#pragma once

#include "Iso.h"

#include <glm/glm.hpp>

#include <vector>

namespace warva {

class Input;

struct Character {
    int id = 0;
    int variant = 0; // 0 = player/staff, 1 = student, 2 = cook, 3 = customer
    bool player = false;
    bool moving = false;
    int facing = 1;          // 1 = right, -1 = left
    glm::vec2 position{0.0f}; // continuous tile coordinates
    glm::vec2 target{0.0f};
};

struct Table {
    glm::vec2 position{0.0f}; // tile coordinates
};

enum class PropKind {
    Counter,
    Plant,
    Barrel,
    Crate,
};

struct Prop {
    PropKind kind = PropKind::Plant;
    glm::vec2 position{0.0f};
    int variant = 0;
    bool blocking = true;
    glm::vec2 halfExtents{0.3f, 0.3f};
};

struct Renderable {
    enum class Kind {
        Character,
        Table,
        Prop,
    };

    Kind kind = Kind::Character;
    PropKind propKind = PropKind::Plant;
    glm::vec2 foot{0.0f};
    int variant = 0;
    int id = 0;
    float layer = 1.0f;
};

class World {
public:
    World();

    // Reads mouse/keyboard state and applies commands. Called once per frame,
    // before the fixed-step update, so a click is never lost.
    void handleInput(Input& input);
    void update(float dt);

    const std::vector<Character>& characters() const { return characters_; }
    const std::vector<Table>& tables() const { return tables_; }
    const std::vector<Prop>& props() const { return props_; }

    int gridWidth() const { return gridWidth_; }
    int gridHeight() const { return gridHeight_; }
    float elapsed() const { return elapsed_; }

    bool hoverValid() const { return hoverValid_; }
    bool hoverBlocked() const { return hoverBlocked_; }
    int hoverX() const { return hoverX_; }
    int hoverY() const { return hoverY_; }
    int hoveredTable() const { return hoveredTable_; }

    // Returns drawables sorted by foot screen Y, then layer, then id.
    std::vector<Renderable> renderables() const;

private:
    bool inBounds(int x, int y) const;
    bool occupied(int x, int y, int ignoreCharacterId) const;
    bool canStandAt(const glm::vec2& position, int ignoreCharacterId) const;

    int gridWidth_ = 14;
    int gridHeight_ = 14;
    float elapsed_ = 0.0f;
    std::vector<Character> characters_;
    std::vector<Table> tables_;
    std::vector<Prop> props_;
    int hoverX_ = -1;
    int hoverY_ = -1;
    int hoveredTable_ = -1;
    bool hoverValid_ = false;
    bool hoverBlocked_ = false;
    ScreenPoint moveAxis_{0.0f, 0.0f};
    bool sprint_ = false;
    int nextId_ = 0;
};

} // namespace warva

#include "World.h"

#include "Input.h"

#include <algorithm>
#include <cmath>

namespace warva {
namespace {

constexpr float kPlayerRadius = 0.30f;
constexpr float kCharacterRadius = 0.42f;
constexpr float kWalkSpeed = 3.4f;
constexpr float kSprintSpeed = 5.4f;

bool insideRect(const glm::vec2& point, const glm::vec2& center,
                const glm::vec2& halfExtents) {
    return std::fabs(point.x - center.x) <= halfExtents.x &&
           std::fabs(point.y - center.y) <= halfExtents.y;
}

} // namespace

World::World() {
    Character player;
    player.id = nextId_++;
    player.variant = 0;
    player.player = true;
    player.position = {5.5f, 6.2f};
    player.target = player.position;
    characters_.push_back(player);

    Character student;
    student.id = nextId_++;
    student.variant = 1;
    student.position = {8.6f, 4.7f};
    student.target = student.position;
    student.facing = -1;
    characters_.push_back(student);

    Character cook;
    cook.id = nextId_++;
    cook.variant = 2;
    cook.position = {4.3f, 1.2f};
    cook.target = cook.position;
    cook.facing = -1;
    characters_.push_back(cook);

    Character customer;
    customer.id = nextId_++;
    customer.variant = 3;
    customer.position = {9.2f, 7.0f};
    customer.target = customer.position;
    customer.facing = -1;
    characters_.push_back(customer);

    // Tables are placed on whole tiles so hovering and collision stay simple.
    tables_.push_back({{8.0f, 3.0f}});
    tables_.push_back({{2.0f, 5.0f}});
    tables_.push_back({{10.0f, 6.0f}});
    tables_.push_back({{3.0f, 8.0f}});
    tables_.push_back({{8.0f, 8.0f}});
    tables_.push_back({{5.0f, 10.0f}});

    props_.push_back({PropKind::Counter, {2.2f, 1.6f}, 0, true, {1.5f, 0.75f}});
    props_.push_back({PropKind::Plant, {0.3f, 3.2f}, 0, true, {0.35f, 0.35f}});
    props_.push_back({PropKind::Plant, {13.2f, 3.0f}, 1, true, {0.35f, 0.35f}});
    props_.push_back({PropKind::Plant, {11.3f, 5.0f}, 1, true, {0.35f, 0.35f}});
    props_.push_back({PropKind::Plant, {10.7f, 10.6f}, 2, true, {0.35f, 0.35f}});
    props_.push_back({PropKind::Plant, {12.5f, 12.3f}, 0, true, {0.35f, 0.35f}});
    props_.push_back({PropKind::Plant, {0.4f, 10.5f}, 1, true, {0.35f, 0.35f}});
    props_.push_back({PropKind::Plant, {2.4f, 12.6f}, 2, true, {0.35f, 0.35f}});
    props_.push_back({PropKind::Plant, {6.5f, 0.3f}, 0, true, {0.35f, 0.35f}});
    props_.push_back({PropKind::Barrel, {0.5f, 5.3f}, 0, true, {0.30f, 0.30f}});
    props_.push_back({PropKind::Barrel, {11.0f, 8.8f}, 0, true, {0.30f, 0.30f}});
    props_.push_back({PropKind::Barrel, {13.0f, 6.8f}, 0, true, {0.30f, 0.30f}});
    props_.push_back({PropKind::Barrel, {4.6f, 12.6f}, 0, true, {0.30f, 0.30f}});
    props_.push_back({PropKind::Crate, {5.2f, 0.5f}, 0, true, {0.40f, 0.40f}});
    props_.push_back({PropKind::Crate, {0.8f, 7.6f}, 1, true, {0.40f, 0.40f}});
    props_.push_back({PropKind::Crate, {12.8f, 10.4f}, 1, true, {0.40f, 0.40f}});
    props_.push_back({PropKind::Crate, {1.2f, 12.0f}, 0, true, {0.40f, 0.40f}});
    props_.push_back({PropKind::Crate, {0.9f, 0.4f}, 0, true, {0.40f, 0.40f}});
}

void World::handleInput(Input& input) {
    const ScreenPoint mouse = input.mouseVirtual();
    int tileX = -1;
    int tileY = -1;
    if (insideVirtualScreen(mouse.x, mouse.y)) {
        screenToTile(mouse.x, mouse.y, tileX, tileY);
    }

    hoverValid_ = inBounds(tileX, tileY);
    hoverX_ = tileX;
    hoverY_ = tileY;

    Character& player = characters_.front();
    hoverBlocked_ = hoverValid_ && occupied(tileX, tileY, player.id);

    hoveredTable_ = -1;
    if (hoverValid_) {
        for (std::size_t i = 0; i < tables_.size(); ++i) {
            if (static_cast<int>(tables_[i].position.x) == tileX &&
                static_cast<int>(tables_[i].position.y) == tileY) {
                hoveredTable_ = static_cast<int>(i);
                break;
            }
        }
    }

    moveAxis_ = input.moveAxis();
    sprint_ = input.sprint();

    if (input.consumeClick() && hoverValid_ && !hoverBlocked_) {
        const glm::vec2 target{static_cast<float>(tileX),
                               static_cast<float>(tileY)};
        if (canStandAt(target, player.id)) {
            player.target = target;
            player.moving = true;
        }
    }
}

void World::update(float dt) {
    elapsed_ += dt;

    Character& player = characters_.front();
    const float axisLength =
        std::sqrt(moveAxis_.x * moveAxis_.x + moveAxis_.y * moveAxis_.y);

    if (axisLength > 0.01f) {
        // Convert the screen-space WASD axis into tile space:
        // W moves up-screen, D moves right-screen, and diagonals are normalised.
        glm::vec2 direction{moveAxis_.x + moveAxis_.y,
                            -moveAxis_.x + moveAxis_.y};
        const float length = glm::length(direction);
        if (length > 0.0001f) direction /= length;

        const float speed = sprint_ ? kSprintSpeed : kWalkSpeed;
        const glm::vec2 delta = direction * speed * dt;
        const glm::vec2 previous = player.position;

        // Resolve each axis separately so the player slides along tables and
        // walls instead of sticking to them.
        const glm::vec2 tryX{player.position.x + delta.x, player.position.y};
        if (canStandAt(tryX, player.id)) player.position.x = tryX.x;
        const glm::vec2 tryY{player.position.x, player.position.y + delta.y};
        if (canStandAt(tryY, player.id)) player.position.y = tryY.y;

        const glm::vec2 moved = player.position - previous;
        player.moving = glm::length(moved) > 0.0001f;
        player.target = player.position;

        if (moveAxis_.x > 0.01f) player.facing = 1;
        if (moveAxis_.x < -0.01f) player.facing = -1;
        return;
    }

    if (!player.moving) return;

    const glm::vec2 delta = player.target - player.position;
    const float distance = glm::length(delta);
    constexpr float kSpeedTilesPerSecond = 3.4f;
    const float step = kSpeedTilesPerSecond * dt;

    if (distance <= step || distance < 0.0001f) {
        player.position = player.target;
        player.moving = false;
        return;
    }

    const glm::vec2 next = player.position + (delta / distance) * step;
    if (!canStandAt(next, player.id)) {
        player.moving = false;
        return;
    }

    player.position = next;
    const float screenDeltaX = (delta.x - delta.y) * (kTileWidth * 0.5f);
    if (screenDeltaX > 0.001f) player.facing = 1;
    if (screenDeltaX < -0.001f) player.facing = -1;
}

std::vector<Renderable> World::renderables() const {
    std::vector<Renderable> result;
    result.reserve(characters_.size() + tables_.size() + props_.size());

    for (std::size_t i = 0; i < characters_.size(); ++i) {
        const Character& character = characters_[i];
        result.push_back({Renderable::Kind::Character, PropKind::Plant,
                          character.position, character.variant,
                          static_cast<int>(i), 1.0f});
    }
    for (std::size_t i = 0; i < tables_.size(); ++i) {
        result.push_back({Renderable::Kind::Table, PropKind::Plant,
                          tables_[i].position, 0, static_cast<int>(i), 1.0f});
    }
    for (std::size_t i = 0; i < props_.size(); ++i) {
        const Prop& prop = props_[i];
        result.push_back({Renderable::Kind::Prop, prop.kind, prop.position,
                          prop.variant, static_cast<int>(i), 0.9f});
    }

    // Painter's algorithm: objects lower on screen are drawn later. Layer and
    // id keep the order stable when two objects share the same foot line.
    std::sort(result.begin(), result.end(), [](const Renderable& a, const Renderable& b) {
        const ScreenPoint aFoot = tileToScreen(a.foot.x, a.foot.y);
        const ScreenPoint bFoot = tileToScreen(b.foot.x, b.foot.y);
        if (aFoot.y != bFoot.y) return aFoot.y < bFoot.y;
        if (a.layer != b.layer) return a.layer < b.layer;
        return a.id < b.id;
    });
    return result;
}

bool World::inBounds(int x, int y) const {
    return x >= 0 && x < gridWidth_ && y >= 0 && y < gridHeight_;
}

bool World::occupied(int x, int y, int ignoreCharacterId) const {
    const glm::vec2 tileCenter{static_cast<float>(x), static_cast<float>(y)};

    for (const Table& table : tables_) {
        if (insideRect(tileCenter, table.position, {0.62f, 0.62f})) return true;
    }

    for (const Prop& prop : props_) {
        if (!prop.blocking) continue;
        if (insideRect(tileCenter, prop.position, prop.halfExtents)) return true;
    }

    for (const Character& character : characters_) {
        if (character.id == ignoreCharacterId) continue;
        if (static_cast<int>(std::round(character.position.x)) == x &&
            static_cast<int>(std::round(character.position.y)) == y) {
            return true;
        }
    }
    return false;
}

bool World::canStandAt(const glm::vec2& position, int ignoreCharacterId) const {
    if (position.x < kPlayerRadius || position.y < kPlayerRadius ||
        position.x > static_cast<float>(gridWidth_) - 1.0f - kPlayerRadius ||
        position.y > static_cast<float>(gridHeight_) - 1.0f - kPlayerRadius) {
        return false;
    }

    for (const Table& table : tables_) {
        if (insideRect(position, table.position, {0.66f, 0.66f})) return false;
    }

    for (const Prop& prop : props_) {
        if (!prop.blocking) continue;
        if (insideRect(position, prop.position,
                       prop.halfExtents + glm::vec2{kPlayerRadius})) {
            return false;
        }
    }

    for (const Character& character : characters_) {
        if (character.id == ignoreCharacterId) continue;
        if (glm::length(position - character.position) < kCharacterRadius) {
            return false;
        }
    }

    return true;
}

} // namespace warva

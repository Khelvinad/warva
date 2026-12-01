#include "World.h"

#include "Input.h"

#include <algorithm>
#include <cmath>

namespace warva {
namespace {

constexpr float kStaffSpeed = 3.7f;
constexpr float kCustomerSpeed = 2.5f;
constexpr float kPatience = 16.0f;
constexpr float kCookTime = 3.0f;
constexpr float kEatTime = 2.6f;
constexpr float kParkingWait = 0.9f;
constexpr float kParkingDialog = 3.2f;
constexpr float kArriveRadius = 0.06f;

glm::vec2 tableSpot(const glm::vec2& table) { return table + glm::vec2{0.0f, 0.95f}; }

void faceHeading(Character& character, const glm::vec2& delta) {
    if (glm::length(delta) > 0.0001f) {
        character.heading = std::atan2(delta.x, delta.y);
        if (std::fabs(delta.x) > 0.02f) character.facing = delta.x > 0.0f ? 1 : -1;
    }
}

} // namespace

World::World() { restart(); }

void World::restart() {
    elapsed_ = 0.0f;
    characters_.clear();
    tables_.clear();
    props_.clear();

    result_ = ShiftResult::Playing;
    timeLeft_ = shiftLength_;
    coins_ = 0;
    reputation_ = kMaxReputation;
    served_ = 0;
    lostCustomers_ = 0;
    spawnTimer_ = 1.5f;
    hoveredCustomer_ = -1;
    servingCustomer_ = -1;
    toast_.clear();
    toastTimer_ = 0.0f;
    parkingDialogTimer_ = 0.0f;
    introTimer_ = 0.0f;
    hoveredTable_ = -1;
    hoverValid_ = false;
    hoverBlocked_ = false;

    Character staff;
    staff.id = nextId_++;
    staff.variant = 0;
    staff.player = true;
    staff.color = 0;
    staff.position = staffHome_;
    staff.target = staffHome_;
    staff.state = CustomerState::Seated;
    characters_.push_back(staff);

    tables_.push_back({{8.0f, 4.6f}, -1});
    tables_.push_back({{4.2f, 7.6f}, -1});
    tables_.push_back({{9.6f, 9.2f}, -1});

    // The warung building itself is drawn by the 3D scene; this prop keeps the
    // legacy 2D layout code compiling and marks the counter footprint.
    props_.push_back({PropKind::Counter, {2.6f, 1.9f}, 0, true, {1.6f, 0.6f}});
    props_.push_back({PropKind::Plant, {0.7f, 3.4f}, 0, true, {0.35f, 0.35f}});
    props_.push_back({PropKind::Plant, {1.0f, 9.6f}, 1, true, {0.35f, 0.35f}});
    props_.push_back({PropKind::Plant, {11.8f, 12.2f}, 2, true, {0.35f, 0.35f}});
    props_.push_back({PropKind::Barrel, {6.6f, 1.2f}, 0, true, {0.30f, 0.30f}});
    props_.push_back({PropKind::Barrel, {12.6f, 6.4f}, 0, true, {0.30f, 0.30f}});
    props_.push_back({PropKind::Crate, {0.9f, 6.2f}, 0, true, {0.40f, 0.40f}});
    props_.push_back({PropKind::Crate, {5.8f, 12.6f}, 1, true, {0.40f, 0.40f}});
    props_.push_back({PropKind::Motorcycle, {12.1f, 10.4f}, 0, true,
                      {0.55f, 0.30f}});
}

void World::handleInput(Input& input) {
    const ScreenPoint mouse = input.mouseVirtual();
    hoverValid_ = false;
    hoveredTable_ = -1;
    hoveredCustomer_ = -1;
    hoverBlocked_ = false;

    glm::vec2 ground{0.0f};
    glm::vec2 clickTile{0.0f};
    bool overGround = false;
    if (camera_.groundPoint(mouse, aspect(), ground)) {
        const glm::vec2 tile = ground + glm::vec2{kGridCenter};
        clickTile = tile;
        overGround = true;
        hoverX_ = static_cast<int>(std::floor(tile.x));
        hoverY_ = static_cast<int>(std::floor(tile.y));
        hoverValid_ = hoverX_ >= 0 && hoverY_ >= 0 &&
                      hoverX_ < gridWidth_ && hoverY_ < gridHeight_;

        for (std::size_t i = 0; i < tables_.size(); ++i) {
            if (glm::length(tile - tables_[i].position) < 0.75f) {
                hoveredTable_ = static_cast<int>(i);
                break;
            }
        }
        hoveredCustomer_ = customerAt(tile, 0.85f);
    }

    // Always consume the click, even when the cursor is above the horizon.
    if (input.consumeClick() && result_ == ShiftResult::Playing && overGround) {
        handleServeClick(clickTile);
    }
}

void World::handleServeClick(const glm::vec2& tilePoint) {
    const int index = customerAt(tilePoint, 0.9f);
    if (index < 0) return;

    const Character* customer = findCharacter(index);
    if (customer == nullptr || customer->state != CustomerState::OrderReady) {
        return;
    }
    if (staffBusy()) {
        setToast("PELAYAN MASIH JALAN", 1.4f);
        return;
    }
    startServe(*customer);
}

void World::update(float dt) {
    if (dt <= 0.0f) return;
    elapsed_ += dt;
    introTimer_ += dt;
    if (toastTimer_ > 0.0f) {
        toastTimer_ = std::max(0.0f, toastTimer_ - dt);
    }
    if (parkingDialogTimer_ > 0.0f) {
        parkingDialogTimer_ = std::max(0.0f, parkingDialogTimer_ - dt);
    }

    if (result_ != ShiftResult::Playing) return;

    timeLeft_ -= dt;
    if (timeLeft_ <= 0.0f) {
        timeLeft_ = 0.0f;
        result_ = coins_ >= coinTarget_ ? ShiftResult::Won : ShiftResult::Lost;
        setToast(result_ == ShiftResult::Won ? "SHIFT BERHASIL!" : "SHIFT GAGAL!",
                 4.0f);
        return;
    }

    Character& staff = characters_.front();

    // Staff finish a serve the moment they reach the customer.
    if (servingCustomer_ >= 0) {
        const Character* customer = findCharacter(servingCustomer_);
        if (customer == nullptr || customer->state != CustomerState::OrderReady) {
            servingCustomer_ = -1;
            staff.target = staffHome_;
            staff.moving = true;
        } else if (glm::length(staff.position - servePoint_) <= kArriveRadius) {
            finishServe();
        }
    }

    moveCharacter(staff, kStaffSpeed, dt);

    // Spawn new customers while there is room to seat them.
    spawnTimer_ -= dt;
    if (spawnTimer_ <= 0.0f) {
        if (freeTable() >= 0) {
            spawnCustomer();
            spawnTimer_ = nextSpawnDelay();
        } else {
            spawnTimer_ = 0.8f;
        }
    }

    for (std::size_t i = 0; i < characters_.size(); ++i) {
        Character& customer = characters_[i];
        if (customer.player) continue;

        switch (customer.state) {
        case CustomerState::WalkingIn: {
            const Table& table = tables_[static_cast<std::size_t>(customer.seat)];
            if (moveCharacter(customer, kCustomerSpeed, dt)) {
                customer.state = CustomerState::Seated;
                customer.patience = kPatience;
                customer.cookLeft = kCookTime;
                customer.position = tableSpot(table.position);
                customer.target = customer.position;
            }
            break;
        }
        case CustomerState::Seated: {
            customer.cookLeft -= dt;
            customer.patience -= dt;
            if (customer.patience <= 0.0f) {
                reputation_ = std::max(0, reputation_ - 1);
                ++lostCustomers_;
                beginLeaving(customer, true);
                setToast("PELANGGAN PERGI! -1 REPUTASI", 2.4f);
                if (reputation_ <= 0) {
                    result_ = ShiftResult::Lost;
                    setToast("REPUTASI HABIS", 4.0f);
                }
            } else if (customer.cookLeft <= 0.0f) {
                customer.cookLeft = 0.0f;
                customer.state = CustomerState::OrderReady;
            }
            break;
        }
        case CustomerState::OrderReady: {
            customer.patience -= dt;
            if (customer.patience <= 0.0f) {
                reputation_ = std::max(0, reputation_ - 1);
                ++lostCustomers_;
                beginLeaving(customer, true);
                setToast("PESANAN TERLAMBAT! -1 REPUTASI", 2.4f);
                if (reputation_ <= 0) {
                    result_ = ShiftResult::Lost;
                    setToast("REPUTASI HABIS", 4.0f);
                }
            }
            break;
        }
        case CustomerState::Eating: {
            customer.eatLeft -= dt;
            if (customer.eatLeft <= 0.0f) {
                beginLeaving(customer, false);
            }
            break;
        }
        case CustomerState::Leaving: {
            if (!customer.parkingVisit) {
                // Every customer leaving the warung stops at the attendant.
                if (moveCharacter(customer, kCustomerSpeed, dt)) {
                    customer.parkingVisit = true;
                    customer.parkingWait = kParkingWait;
                    parkingDialogTimer_ = kParkingDialog;
                }
            } else if (customer.parkingWait > 0.0f) {
                customer.parkingWait -= dt;
                if (customer.parkingWait <= 0.0f) {
                    customer.target = entrance_;
                    customer.moving = true;
                }
            } else {
                moveCharacter(customer, kCustomerSpeed, dt);
            }
            break;
        }
        }
    }

    // Retire customers that reached the street after visiting the attendant.
    characters_.erase(
        std::remove_if(characters_.begin() + 1, characters_.end(),
                       [](const Character& c) {
                           return c.state == CustomerState::Leaving &&
                                  c.parkingVisit && c.parkingWait <= 0.0f &&
                                  glm::length(c.position - c.target) <= kArriveRadius;
                       }),
        characters_.end());
}

void World::startServe(const Character& customer) {
    servingCustomer_ = customer.id;
    const glm::vec2 toHome = staffHome_ - customer.position;
    const float len = glm::length(toHome);
    const glm::vec2 dir = len > 0.001f ? toHome / len : glm::vec2{0.0f, -1.0f};
    servePoint_ = customer.position + dir * 0.95f;

    Character& staff = characters_.front();
    staff.target = servePoint_;
    staff.moving = true;
}

void World::finishServe() {
    Character* customer = findCharacter(servingCustomer_);
    if (customer != nullptr) {
        customer->state = CustomerState::Eating;
        customer->eatLeft = kEatTime;
        customer->patience = kPatience;
        coins_ += kOrderValue;
        ++served_;
        setToast("PESANAN DIANTAR  +" + std::to_string(kOrderValue) + " KOIN", 2.0f);
        if (coins_ >= coinTarget_) {
            result_ = ShiftResult::Won;
            setToast("TARGET TERCAPAI!", 4.0f);
        }
    }
    servingCustomer_ = -1;

    Character& staff = characters_.front();
    staff.target = staffHome_;
    staff.moving = true;
}

void World::beginLeaving(Character& customer, bool angry) {
    if (customer.seat >= 0 &&
        customer.seat < static_cast<int>(tables_.size())) {
        Table& table = tables_[static_cast<std::size_t>(customer.seat)];
        if (table.guestId == customer.id) table.guestId = -1;
    }
    customer.seat = -1;
    customer.leavingAngry = angry;
    customer.state = CustomerState::Leaving;
    customer.parkingVisit = false;
    customer.parkingWait = 0.0f;
    customer.target = parkingAttendant_;
    customer.moving = true;
}

void World::spawnCustomer() {
    const int seat = freeTable();
    if (seat < 0) return;

    Character customer;
    customer.id = nextId_++;
    customer.variant = 3;
    // Deterministic visual selection from unique id; no additional calls
    // to the simulation RNG (keeps the existing gameplay RNG sequence).
    const unsigned visualRoll = (static_cast<unsigned>(customer.id) * 2654435761u) >> 27;
    customer.npcStyle = visualRoll == 0 ? NpcStyle::Pocong :
                        visualRoll == 1 ? NpcStyle::Kuntilanak :
                        visualRoll < 6 ? NpcStyle::AnakSkena :
                        visualRoll < 10 ? NpcStyle::AnakMotor :
                        visualRoll < 14 ? NpcStyle::IbuDaster :
                        visualRoll < 17 ? NpcStyle::IbuHijab :
                        visualRoll < 20 ? NpcStyle::AnakMuda :
                        visualRoll < 23 ? NpcStyle::Mahasiswa :
                        visualRoll < 26 ? NpcStyle::BapakTetangga :
                        visualRoll < 29 ? NpcStyle::Ojol : NpcStyle::PekerjaKantoran;
    customer.color = static_cast<int>(std::uniform_int_distribution<int>(0, 3)(rng_));
    customer.position = entrance_;
    customer.target = tableSpot(tables_[static_cast<std::size_t>(seat)].position);
    customer.state = CustomerState::WalkingIn;
    customer.seat = seat;
    customer.moving = true;
    customer.patience = kPatience;
    customer.heading = -2.35f;
    characters_.push_back(customer);
    tables_[static_cast<std::size_t>(seat)].guestId = customer.id;
}

bool World::moveCharacter(Character& character, float speed, float dt) {
    const glm::vec2 delta = character.target - character.position;
    const float distance = glm::length(delta);
    if (distance <= kArriveRadius) {
        character.position = character.target;
        character.moving = false;
        return true;
    }

    const glm::vec2 direction = delta / distance;
    const float step = std::min(distance, speed * dt);
    character.position += direction * step;
    character.moving = true;
    character.walkPhase += step * 5.5f;
    faceHeading(character, direction);
    return false;
}

bool World::staffReturning() const {
    if (characters_.empty()) return false;
    const Character& staff = characters_.front();
    return servingCustomer_ < 0 && staff.moving &&
           glm::length(staff.target - staffHome_) <= kArriveRadius;
}

const Character* World::findCharacter(int id) const {
    for (const Character& character : characters_) {
        if (character.id == id) return &character;
    }
    return nullptr;
}

Character* World::findCharacter(int id) {
    for (Character& character : characters_) {
        if (character.id == id) return &character;
    }
    return nullptr;
}

int World::customerAt(const glm::vec2& tilePoint, float radius) const {
    int best = -1;
    float bestDistance = radius;
    for (const Character& character : characters_) {
        if (character.player) continue;
        if (character.state != CustomerState::Seated &&
            character.state != CustomerState::OrderReady) {
            continue;
        }
        const float distance = glm::length(tilePoint - character.position);
        if (distance <= bestDistance) {
            bestDistance = distance;
            best = character.id;
        }
    }
    return best;
}

int World::freeTable() const {
    for (std::size_t i = 0; i < tables_.size(); ++i) {
        if (tables_[i].guestId < 0) return static_cast<int>(i);
    }
    return -1;
}

float World::nextSpawnDelay() {
    return std::uniform_real_distribution<float>(5.0f, 8.0f)(rng_);
}

void World::setToast(const std::string& message, float seconds) {
    toast_ = message;
    toastTimer_ = seconds;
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

    std::sort(result.begin(), result.end(), [](const Renderable& a, const Renderable& b) {
        const ScreenPoint aFoot = tileToScreen(a.foot.x, a.foot.y);
        const ScreenPoint bFoot = tileToScreen(b.foot.x, b.foot.y);
        if (aFoot.y != bFoot.y) return aFoot.y < bFoot.y;
        if (a.layer != b.layer) return a.layer < b.layer;
        return a.id < b.id;
    });
    return result;
}

float World::patienceMax() const { return kPatience; }

} // namespace warva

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
constexpr float kParkingWait = 1.65f;
constexpr float kVehicleSpeed = 6.0f;
constexpr float kPedestrianAisleZ = 6.75f;
constexpr float kVehicleDoorOffset = 0.77f;
constexpr float kArriveRadius = 0.06f;

glm::vec2 tableSpot(const glm::vec2& table) { return table + glm::vec2{0.0f, 0.95f}; }

glm::vec2 vehicleWaypoint(int bay, int waypoint) {
    const glm::vec2 spot = kParkingBays[static_cast<std::size_t>(bay)];
    switch (waypoint) {
    case 0: return {kParkingSideRoadX, kStreetZ};
    case 1: return {kParkingSideRoadX, kParkingDrivewayZ};
    case 2: return {spot.x, kParkingDrivewayZ};
    default: return spot;
    }
}

glm::vec2 vehicleDoor(const Vehicle& vehicle) {
    return kParkingBays[static_cast<std::size_t>(vehicle.bay)] +
           glm::vec2{kVehicleDoorOffset, 0.0f};
}

glm::vec2 vehicleBoardingPoint(const Vehicle& vehicle) {
    return vehicle.position + glm::vec2{vehicle.car ? 0.51f : 0.0f, 0.0f};
}

glm::vec2 pedestrianAisle(const Vehicle& vehicle) {
    return {vehicleDoor(vehicle).x, kPedestrianAisleZ};
}

void walkTo(Character& customer, CustomerState state, const glm::vec2& destination) {
    customer.state = state;
    customer.target = destination;
    customer.moving = true;
}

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
    vehicles_.clear();

    result_ = ShiftResult::Playing;
    closingResult_ = ShiftResult::Playing;
    timeLeft_ = shiftLength_;
    coins_ = 0;
    parkingIncome_ = 0;
    reputation_ = kMaxReputation;
    served_ = 0;
    lostCustomers_ = 0;
    spawnTimer_ = 1.5f;
    hoveredCustomer_ = -1;
    servingCustomer_ = -1;
    toast_.clear();
    toastTimer_ = 0.0f;
    parkingDialogTimer_ = 0.0f;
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
    if (input.consumeClick() && result_ == ShiftResult::Playing && !closing() && overGround) {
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
    if (toastTimer_ > 0.0f) {
        toastTimer_ = std::max(0.0f, toastTimer_ - dt);
    }
    if (parkingDialogTimer_ > 0.0f) {
        parkingDialogTimer_ = std::max(0.0f, parkingDialogTimer_ - dt);
    }

    if (result_ != ShiftResult::Playing) return;

    if (!closing()) {
        timeLeft_ = std::max(0.0f, timeLeft_ - dt);
        if (timeLeft_ == 0.0f) beginClosing(ShiftResult::Lost);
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

    updateVehicles(dt);
    for (std::size_t i = 1; i < characters_.size(); ++i) {
        Character& customer = characters_[i];
        if (Vehicle* vehicle = findVehicle(customer.vehicleId))
            updateCustomer(customer, *vehicle, dt);
    }

    characters_.erase(
        std::remove_if(characters_.begin() + 1, characters_.end(),
                       [this](const Character& customer) {
                           const Vehicle* vehicle = findVehicle(customer.vehicleId);
                           return vehicle && vehicle->state == VehicleState::Exited;
                       }),
        characters_.end());
    vehicles_.erase(std::remove_if(vehicles_.begin(), vehicles_.end(),
                                  [](const Vehicle& vehicle) {
                                      return vehicle.state == VehicleState::Exited;
                                  }),
                    vehicles_.end());

    if (closing()) {
        if (vehicles_.empty()) result_ = closingResult_;
        return;
    }

    spawnTimer_ -= dt;
    if (spawnTimer_ <= 0.0f && !vehicleLaneBusy()) {
        const int seat = freeTable();
        const int bay = freeParkingBay();
        if (seat >= 0 && bay >= 0) {
            spawnCustomer(seat, bay);
            spawnTimer_ = nextSpawnDelay();
        }
    }
}

void World::updateVehicles(float dt) {
    for (Vehicle& vehicle : vehicles_) {
        if (vehicle.state != VehicleState::DrivingIn &&
            vehicle.state != VehicleState::DrivingOut) continue;

        const bool arriving = vehicle.state == VehicleState::DrivingIn;
        const glm::vec2 target = vehicleWaypoint(vehicle.bay, vehicle.waypoint);
        const glm::vec2 delta = target - vehicle.position;
        const float distance = glm::length(delta);
        if (distance > 0.001f && (arriving || vehicle.waypoint != 2)) {
            const float targetHeading = std::atan2(delta.x, delta.y);
            const float turn = std::remainder(targetHeading - vehicle.heading, 6.2831853f);
            vehicle.heading += std::clamp(turn, -8.0f * dt, 8.0f * dt);
        }
        if (distance > kVehicleSpeed * dt) {
            vehicle.position += delta / distance * (kVehicleSpeed * dt);
            continue;
        }
        vehicle.position = target;
        if (arriving && vehicle.waypoint == 3) vehicle.state = VehicleState::Parked;
        else if (!arriving && vehicle.waypoint == 0) vehicle.state = VehicleState::Exited;
        else vehicle.waypoint += arriving ? 1 : -1;
    }
}

void World::updateCustomer(Character& customer, Vehicle& vehicle, float dt) {
    switch (customer.state) {
    case CustomerState::RidingIn:
    case CustomerState::RidingOut:
        customer.position = vehicle.position;
        customer.heading = vehicle.heading;
        if (vehicle.state == VehicleState::Parked) {
            customer.position = vehicleBoardingPoint(vehicle);
            walkTo(customer, CustomerState::Dismounting, vehicleDoor(vehicle));
        }
        break;
    case CustomerState::Dismounting:
        if (moveCharacter(customer, 1.9f, dt)) {
            if (closing()) beginLeaving(customer, vehicle, false);
            else walkTo(customer, CustomerState::WalkingFromParking, pedestrianAisle(vehicle));
        }
        break;
    case CustomerState::WalkingFromParking:
        if (moveCharacter(customer, kCustomerSpeed, dt))
            walkTo(customer, CustomerState::WalkingIn,
                   tableSpot(tables_[static_cast<std::size_t>(customer.seat)].position));
        break;
    case CustomerState::WalkingIn:
        if (moveCharacter(customer, kCustomerSpeed, dt)) {
            customer.state = CustomerState::Seated;
            customer.patience = kPatience;
            customer.cookLeft = kCookTime;
            faceHeading(customer, {0.0f, -1.0f});
        }
        break;
    case CustomerState::Seated:
    case CustomerState::OrderReady:
        customer.patience -= dt;
        if (customer.patience <= 0.0f) {
            setToast(customer.state == CustomerState::OrderReady
                         ? "PESANAN TERLAMBAT! -1 REPUTASI"
                         : "PELANGGAN PERGI! -1 REPUTASI", 2.4f);
            --reputation_;
            ++lostCustomers_;
            beginLeaving(customer, vehicle, false);
            if (reputation_ == 0) beginClosing(ShiftResult::Lost);
        } else if (customer.state == CustomerState::Seated) {
            customer.cookLeft -= dt;
            if (customer.cookLeft <= 0.0f) customer.state = CustomerState::OrderReady;
        }
        break;
    case CustomerState::Eating:
        customer.eatLeft -= dt;
        if (customer.eatLeft <= 0.0f) beginLeaving(customer, vehicle, true);
        break;
    case CustomerState::WalkingToAttendant:
        if (moveCharacter(customer, kCustomerSpeed, dt)) {
            customer.state = CustomerState::PayingParking;
            customer.parkingWait = kParkingWait;
            parkingDialogTimer_ = kParkingWait;
            faceHeading(customer, parkingAttendant_ - customer.position);
        }
        break;
    case CustomerState::PayingParking:
        customer.parkingWait -= dt;
        if (customer.parkingWait <= 0.0f) {
            parkingIncome_ += kParkingFee;
            setToast("PARKIR +Rp2.000", 2.2f);
            walkTo(customer, CustomerState::WalkingToParking, pedestrianAisle(vehicle));
        }
        break;
    case CustomerState::WalkingToParking:
        if (moveCharacter(customer, kCustomerSpeed, dt))
            walkTo(customer, CustomerState::WalkingToVehicle, vehicleDoor(vehicle));
        break;
    case CustomerState::WalkingToVehicle:
        if (moveCharacter(customer, kCustomerSpeed, dt))
            walkTo(customer, CustomerState::Mounting, vehicleBoardingPoint(vehicle));
        break;
    case CustomerState::Mounting:
        if (moveCharacter(customer, 1.9f, dt)) {
            customer.heading = vehicle.heading;
            if (!vehicleLaneBusy()) {
                vehicle.waypoint = 2;
                vehicle.state = VehicleState::DrivingOut;
                customer.state = CustomerState::RidingOut;
            }
        }
        break;
    }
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
        if (coins_ >= coinTarget_) beginClosing(ShiftResult::Won);
    }
    servingCustomer_ = -1;

    Character& staff = characters_.front();
    staff.target = staffHome_;
    staff.moving = true;
}

void World::beginLeaving(Character& customer, const Vehicle& vehicle, bool payParking) {
    if (customer.seat >= 0 &&
        customer.seat < static_cast<int>(tables_.size())) {
        Table& table = tables_[static_cast<std::size_t>(customer.seat)];
        if (table.guestId == customer.id) table.guestId = -1;
    }
    customer.seat = -1;
    if (payParking) {
        const float offset = (static_cast<float>(vehicle.bay) - 1.0f) * 0.72f;
        walkTo(customer, CustomerState::WalkingToAttendant,
               parkingAttendant_ + glm::vec2{offset, 1.06f});
    } else if (customer.state == CustomerState::Dismounting) {
        walkTo(customer, CustomerState::Mounting, vehicleBoardingPoint(vehicle));
    } else {
        walkTo(customer, CustomerState::WalkingToParking, pedestrianAisle(vehicle));
    }
}

void World::beginClosing(ShiftResult result) {
    closingResult_ = result;
    servingCustomer_ = -1;
    Character& staff = characters_.front();
    staff.target = staffHome_;
    staff.moving = true;
    for (std::size_t i = 1; i < characters_.size(); ++i) {
        Character& customer = characters_[i];
        if (customer.seat >= 0 && customer.state != CustomerState::Eating &&
            customer.state != CustomerState::RidingIn &&
            customer.state != CustomerState::Dismounting) {
            if (const Vehicle* vehicle = findVehicle(customer.vehicleId))
                beginLeaving(customer, *vehicle, false);
        }
    }
}

void World::spawnCustomer(int seat, int bay) {
    Vehicle vehicle;
    vehicle.id = nextId_++;
    vehicle.bay = bay;
    vehicle.car = bay == 1;
    vehicle.position = vehicleWaypoint(bay, 0);
    vehicle.heading = 3.14159265f;
    vehicles_.push_back(vehicle);

    Character customer;
    customer.id = nextId_++;
    customer.variant = 3;
    customer.color = static_cast<int>(std::uniform_int_distribution<int>(0, 3)(rng_));
    customer.position = vehicle.position;
    customer.heading = vehicle.heading;
    customer.state = CustomerState::RidingIn;
    customer.seat = seat;
    customer.vehicleId = vehicle.id;
    characters_.push_back(customer);
    tables_[static_cast<std::size_t>(seat)].guestId = customer.id;
}

Vehicle* World::findVehicle(int id) {
    for (Vehicle& vehicle : vehicles_) {
        if (vehicle.id == id) return &vehicle;
    }
    return nullptr;
}

int World::freeParkingBay() const {
    for (std::size_t bay = 0; bay < kParkingBays.size(); ++bay) {
        if (std::none_of(vehicles_.begin(), vehicles_.end(), [bay](const Vehicle& vehicle) {
                return static_cast<std::size_t>(vehicle.bay) == bay;
            })) return static_cast<int>(bay);
    }
    return -1;
}

bool World::vehicleLaneBusy() const {
    return std::any_of(vehicles_.begin(), vehicles_.end(), [](const Vehicle& vehicle) {
        return vehicle.state == VehicleState::DrivingIn || vehicle.state == VehicleState::DrivingOut;
    });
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

#pragma once

#include "Camera.h"
#include "Iso.h"

#include <glm/glm.hpp>

#include <array>
#include <random>
#include <string>
#include <vector>

namespace warva {

class Input;

constexpr int kGridSize = 14;
constexpr float kGridCenter = static_cast<float>(kGridSize) * 0.5f;
inline constexpr std::array<glm::vec2, 3> kParkingBays{{
    {10.25f, 2.4f}, {11.85f, 2.4f}, {13.45f, 2.4f}
}};
constexpr float kParkingDrivewayZ = 4.55f;
constexpr float kParkingSideRoadX = 16.3f;
constexpr float kStreetZ = 15.6f;

// Tile coordinates run from 0..kGridSize on both axes. World space centres the
// board on the origin and uses metres, with Y pointing up.
inline glm::vec3 tileToWorld(const glm::vec2& tile, float elevation = 0.0f) {
    return {tile.x - kGridCenter, elevation, tile.y - kGridCenter};
}

enum class ShiftResult {
    Playing,
    Won,
    Lost,
};

enum class CustomerState {
    RidingIn,
    Dismounting,
    WalkingFromParking,
    WalkingIn,
    Seated,
    OrderReady,
    Eating,
    WalkingToAttendant,
    PayingParking,
    WalkingToParking,
    WalkingToVehicle,
    Mounting,
    RidingOut,
};

struct Character {
    int id = 0;
    int variant = 0; // 0 = player/staff, 3 = customer
    bool player = false;
    bool moving = false;
    int facing = 1;          // 1 = right, -1 = left
    glm::vec2 position{0.0f}; // continuous tile coordinates
    glm::vec2 target{0.0f};

    // Simplified service loop state.
    int color = 0; // palette pick for the 3D character
    int seat = -1; // table index, -1 when not seated
    CustomerState state = CustomerState::Seated;
    float patience = 0.0f;
    float cookLeft = 0.0f;
    float eatLeft = 0.0f;
    float walkPhase = 0.0f;
    float heading = 0.0f; // radians, 0 = +Z

    int vehicleId = -1;
    float parkingWait = 0.0f;

    bool inVehicle() const {
        return state == CustomerState::RidingIn || state == CustomerState::RidingOut ||
               (state == CustomerState::Mounting && !moving);
    }
};

enum class VehicleState {
    DrivingIn,
    Parked,
    DrivingOut,
    Exited,
};

struct Vehicle {
    int id = 0;
    int bay = 0;
    bool car = false;
    glm::vec2 position{0.0f}; // tile coordinates
    int waypoint = 1;
    VehicleState state = VehicleState::DrivingIn;
    float heading = 0.0f; // radians, 0 = +Z
};

struct Table {
    glm::vec2 position{0.0f}; // tile coordinates
    int guestId = -1;         // character id, -1 when free
};

enum class PropKind {
    Counter,
    Plant,
    Barrel,
    Crate,
    Motorcycle,
    Car,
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
    int playerChoice() const { return playerChoice_; }
    void selectPlayer(int choice) { playerChoice_ = choice == 1 ? 1 : 0; }

    // Starts a fresh 90 second shift. Called by the constructor and whenever
    // the player starts the game from the main menu.
    void restart();

    // Reads mouse/keyboard state and applies commands. Called once per frame,
    // before the fixed-step update, so a click is never lost.
    void handleInput(Input& input);
    void update(float dt);

    const Camera& camera() const { return camera_; }
    float aspect() const { return kVirtualWidth / kVirtualHeight; }

    const std::vector<Character>& characters() const { return characters_; }
    const std::vector<Table>& tables() const { return tables_; }
    const std::vector<Prop>& props() const { return props_; }
    const std::vector<Vehicle>& vehicles() const { return vehicles_; }

    int gridWidth() const { return gridWidth_; }
    int gridHeight() const { return gridHeight_; }
    float elapsed() const { return elapsed_; }

    bool hoverValid() const { return hoverValid_; }
    bool hoverBlocked() const { return hoverBlocked_; }
    int hoverX() const { return hoverX_; }
    int hoverY() const { return hoverY_; }
    int hoveredTable() const { return hoveredTable_; }

    // Simplified shift state used by the HUD.
    ShiftResult result() const { return result_; }
    bool closing() const { return closingResult_ != ShiftResult::Playing; }
    float timeLeft() const { return timeLeft_; }
    float shiftLength() const { return shiftLength_; }
    int coins() const { return coins_; }
    int parkingIncome() const { return parkingIncome_; }
    int coinTarget() const { return coinTarget_; }
    int reputation() const { return reputation_; }
    int maxReputation() const { return kMaxReputation; }
    int served() const { return served_; }
    int lostCustomers() const { return lostCustomers_; }
    int orderValue() const { return kOrderValue; }
    float patienceMax() const;

    int hoveredCustomer() const { return hoveredCustomer_; }
    int servingCustomer() const { return servingCustomer_; }
    bool staffBusy() const { return servingCustomer_ >= 0 || staffReturning(); }

    const std::string& toast() const { return toast_; }
    float toastTimer() const { return toastTimer_; }

    // The attendant collects a fee from each customer who finishes eating.
    const glm::vec2& parkingAttendant() const { return parkingAttendant_; }
    float parkingDialogTimer() const { return parkingDialogTimer_; }

    // Returns drawables sorted by foot screen Y, then layer, then id. Kept for
    // the legacy 2D pass; the 3D scene sorts with the depth buffer instead.
    std::vector<Renderable> renderables() const;

private:
    static constexpr int kMaxReputation = 3;
    static constexpr int kOrderValue = 20;
    static constexpr int kParkingFee = 2000;

    void handleServeClick(const glm::vec2& tilePoint);
    int customerAt(const glm::vec2& tilePoint, float radius) const;
    Character* findCharacter(int id);
    const Character* findCharacter(int id) const;
    Vehicle* findVehicle(int id);
    int freeTable() const;
    int freeParkingBay() const;
    bool vehicleLaneBusy() const;
    void spawnCustomer(int seat, int bay);
    void updateVehicles(float dt);
    void updateCustomer(Character& customer, Vehicle& vehicle, float dt);
    void startServe(const Character& customer);
    void finishServe();
    void beginLeaving(Character& customer, const Vehicle& vehicle, bool payParking);
    void beginClosing(ShiftResult result);
    bool moveCharacter(Character& character, float speed, float dt);
    bool staffReturning() const;
    void setToast(const std::string& message, float seconds = 2.2f);
    float nextSpawnDelay();

    Camera camera_;
    int gridWidth_ = kGridSize;
    int gridHeight_ = kGridSize;
    int playerChoice_ = 0;
    float elapsed_ = 0.0f;
    std::vector<Character> characters_;
    std::vector<Table> tables_;
    std::vector<Prop> props_;
    std::vector<Vehicle> vehicles_;

    // Legacy hover data still consumed by the old 2D helpers.
    int hoverX_ = -1;
    int hoverY_ = -1;
    int hoveredTable_ = -1;
    bool hoverValid_ = false;
    bool hoverBlocked_ = false;

    // Shift state.
    ShiftResult result_ = ShiftResult::Playing;
    ShiftResult closingResult_ = ShiftResult::Playing;
    float shiftLength_ = 90.0f;
    float timeLeft_ = 90.0f;
    int coinTarget_ = 100;
    int coins_ = 0;
    int parkingIncome_ = 0;
    int reputation_ = kMaxReputation;
    int served_ = 0;
    int lostCustomers_ = 0;
    float spawnTimer_ = 1.2f;
    int hoveredCustomer_ = -1;
    int servingCustomer_ = -1;
    glm::vec2 servePoint_{0.0f};
    glm::vec2 staffHome_{3.2f, 3.4f};
    glm::vec2 parkingAttendant_{11.0f, 5.4f};
    float parkingDialogTimer_ = 0.0f;
    std::string toast_;
    float toastTimer_ = 0.0f;

    std::mt19937 rng_{20240501u};
    int nextId_ = 0;
};

} // namespace warva

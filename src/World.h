#pragma once

#include "Camera.h"
#include "Iso.h"
#include "ModularMap.h"
#include "Economy.h"
#include "Progression.h"
#include "ParkingQueue.h"
#include "ShiftHUD.h"
#include "Feedback.h"

#include <glm/glm.hpp>

#include <random>
#include <deque>
#include <string>
#include <vector>

namespace warva {

class Input;

constexpr int kGridSize = map::size;
constexpr float kGridCenter = static_cast<float>(kGridSize) * 0.5f;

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
    ParkingHandoff, // customer waits while attendant parks the vehicle
    WaitingTable,
    RidingIn,  // motorcycle drives in from the street; rider still on it
    WalkingIn,
    Ordering,
    Seated,
    OrderReady,
    Eating,
    PayingBill,
    Leaving,
    Mounting,  // back at the parked bike, about to ride out
    RidingOut,
};

enum class CustomerMood { Calm, Happy, Impatient };
inline const char* customerMoodName(CustomerMood mood) {
    switch (mood) {
    case CustomerMood::Happy: return "SENANG";
    case CustomerMood::Impatient: return "GELISAH";
    default: return "TENANG";
    }
}

inline bool sittingAtTable(CustomerState state) {
    return state == CustomerState::Ordering || state == CustomerState::Seated ||
           state == CustomerState::OrderReady || state == CustomerState::Eating ||
           state == CustomerState::PayingBill;
}

enum class NpcStyle { Legacy, AnakSkena, Pocong, Kuntilanak, AnakMotor, IbuDaster, IbuHijab, AnakMuda, Mahasiswa, BapakTetangga, Ojol, PekerjaKantoran };

enum class Dish { NasiGoreng, MieGoreng, Sate, Kopi, KopiGulaJawa };
inline bool isDrink(Dish dish) { return dish == Dish::Kopi || dish == Dish::KopiGulaJawa; }
inline const char* dishName(Dish d){switch(d){case Dish::NasiGoreng:return "NASI GORENG";case Dish::MieGoreng:return "MIE GORENG";case Dish::Sate:return "SATE AYAM";case Dish::KopiGulaJawa:return "KOPI GULA JAWA";default:return "KOPI";}}
inline int dishPrice(Dish d){switch(d){case Dish::NasiGoreng:return 20;case Dish::MieGoreng:return 16;case Dish::Sate:return 25;case Dish::KopiGulaJawa:return 14;default:return 10;}}
inline float dishCook(Dish d){switch(d){case Dish::NasiGoreng:return 4.f;case Dish::MieGoreng:return 3.f;case Dish::Sate:return 6.f;case Dish::KopiGulaJawa:return 3.f;default:return 2.f;}}

struct Character {
    Dish dish=Dish::NasiGoreng;
    int id = 0;
    NpcStyle npcStyle = NpcStyle::Legacy;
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
    bool leavingAngry = false;
    float patience = 0.0f;
    float cookLeft = 0.0f;
    float eatLeft = 0.0f;
    float orderOrBillLeft = 0.0f;
    int kitchenTicket = -1;
    int mealTip = 0;
    bool autoDelivered = false;
    bool satisfiedWithService = false;
    float walkPhase = 0.0f;
    float heading = 0.0f; // radians, 0 = +Z

    // Leaving customers stop at the parking attendant before heading home.
    bool parkingVisit = false;
    float parkingWait = 0.0f;

    // Their own motorcycle, used on the way in and on the way out.
    int vehicleId = -1;
    glm::vec2 vehicleSpot{0.0f};
    float mountWait = 0.0f;
    std::vector<map::Point> route;
    glm::vec2 routeTarget{-100.f};
    int slot = -1;
    int driveStage = 0;
    int queueIndex=-1;
    bool cookStarted=false,orderTaken=false,queuedVehicle=false;
    bool pedestrian=false;int pedestrianLeg=0,pedestrianSide=1,waitingPoint=-1;
    bool car = false;
    int parkingFee = 2;
    CustomerMood mood = CustomerMood::Calm;
    bool specialRequest = false;
};

enum class VehicleState {
    DrivingIn,
    Parked,
    DrivingOut,
};

struct Vehicle {
    int id = 0;
    int queueIndex=-1;
    int slot = -1;
    bool car = false;
    glm::vec2 position{0.0f}; // tile coordinates
    glm::vec2 target{0.0f};
    VehicleState state = VehicleState::DrivingIn;
    float heading = 0.0f; // radians, 0 = +Z
};

enum class Tableware { None, Cup, Plate };

struct Table {
    glm::vec2 position{0.0f}; // tile coordinates
    int guestId = -1;         // character id, -1 when free
    Tableware dirty = Tableware::None;
    float dirtiedAt = 0.0f;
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
    void newGame();
    const economy::State& inventory() const{return economy_;}
    economy::Report dailyReport() const{return economy_.report();}
    bool supplierOpen() const{return supplierOpen_||managementOpen_;}
    bool managementOpen()const{return managementOpen_;}
    const progression::State& progress()const{return progress_;}
    progression::Weather weather()const{return weather_;}
    float rainIntensity()const{return rain_;}
    float heatIntensity()const{return heat_;}
    progression::Event currentEvent()const{
        if(buildActive_||closing()||result_!=ShiftResult::Playing)return progression::Event::None;
        const auto special=progression::event(day_,elapsed_);
        if(special!=progression::Event::None)return special;
        return weather_==progression::Weather::Hujan?progression::Event::Rain:progression::Event::None;
    }
    float daylight()const{return buildActive_?.8f:progression::daylight(elapsed_,shiftLength_)*progression::weatherDaylight(weather_);}
    float dayPhase()const{return buildActive_?0.f:std::clamp(elapsed_/std::max(1.f,shiftLength_),0.f,1.f);}
    int clockMinutes()const{return 8*60+static_cast<int>(dayPhase()*13*60);}
    int dayPeriodIndex()const{int h=clockMinutes()/60;return h<11?0:h<15?1:h<18?2:3;}
    const char* dayPeriod()const{static const char* names[]={"PAGI","SIANG","SORE","MALAM"};return names[dayPeriodIndex()];}
    const std::string& banner()const{return banner_;}
    float bannerTimer()const{return bannerTimer_;}
    float bannerDuration()const{return bannerDuration_;}
    float cookSeconds(const Character& c)const{return c.cookLeft/(progress_.cookRate()*progression::eventCookRate(currentEvent()));}
    int todayTips()const{return todayTips_;}
    int combo()const{return combo_;}
    int bestCombo()const{return bestCombo_;}
    float comboTimer()const{return comboTimer_;}
    std::string objective()const {
        if (day_ == 1 && served_ == 0) return "TUTORIAL: AMBIL PESANAN DAN ANTAR";
        if (dirtyTables() > 0) return "BERSIHKAN MEJA AGAR WARUNG TETAP CEPAT";
        if (kitchenWaiting() > 0) return "PRIORITASKAN PESANAN YANG SUDAH SIAP";
        return "KEJAR TARGET " + std::to_string(coinTarget_) + " KOIN";
    }
    int cookingCount()const{int n=0;for(const auto& c:characters_)n+=!c.player&&c.state==CustomerState::Seated&&c.cookStarted;return n;}
    bool isRegular(const Character& c)const{return progress_.regular(static_cast<int>(c.npcStyle));}
    void openSupplier();
    void closeSupplier(){supplierOpen_=false;managementOpen_=false;buildMessage_="PERSIAPAN WARUNG";}
    bool canOpenBusiness() const{return !supplierOpen_&&!managementOpen_&&economy_.availableMenus()>0;}
    void warnNoStock(){buildMessage_="STOK HABIS - BELI BAHAN DI SUPPLIER";}
    bool saveBusiness(bool nextDay=false) const;
    void manualSave(){ if(saveBusiness()) setToast("PROGRES TERSIMPAN",1.6f); else setToast("GAGAL SIMPAN - COBA LAGI",3.0f); }
    void checkpointNextDay(){if(!saveBusiness(true))setToast("GAGAL SIMPAN - COBA R",4.f);}
    bool hasBusinessSave() const;
    bool loadBusiness();
    void beginBuild();
    void endBuild();
    bool buildActive() const{return buildActive_;}
    void buildClick(float x,float y);
    void buildPointer(float x,float y,bool down,bool clicked);
    bool buildPreviewShown() const{return previewShown_;}
    map::Point buildPreviewPoint() const{return previewPoint_;}
    const std::string& buildPreviewError() const{return previewError_;}
    int buildSelection() const{return buildSelection_;}
    const std::string& buildMessage() const{return buildMessage_;}
    bool expand(bool parking);
    int day() const { return day_; }
    int wallet() const { return wallet_; }
    int parkingUsed() const { int n=0;for(const auto& v:vehicles_)n+=v.slot>=0;return n; }
    int parkingCapacity() const { return layout_.slotCount(); }
    int parkingLost() const { return parkingLost_; }
    bool parkingFull() const { return parkingUsed() >= parkingCapacity(); }
    int parkingWaiting() const { return static_cast<int>(parkingQueue_.size()); }
    int parkingPaid() const { return parkingPaid_; }
    int parkingWaitLeft() const { return static_cast<int>(std::ceil(parkingQueue_.oldestWaitLeft())); }
    bool parkingQueueEnabled() const { return allowParkingQueue_; }
    void toggleParkingPolicy();
    const map::Layout& layout() const { return layout_; }
    int layoutRevision() const { return layoutRevision_; }
    bool parkingFocus() const { return parkingFocus_; }
    void toggleCamera();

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
    bool closing() const { return closingResult_ != ShiftResult::Playing && result_ == ShiftResult::Playing; }
    int parkingIncome() const { return economy_.today.parking * 1000; }
    int parkingRate(bool car)const{return car?economy_.carRate:economy_.motorRate;}
    int parkingCars()const{int n=0;for(const auto& v:vehicles_)n+=v.car&&v.slot>=0;return n;}
    int parkingMotors()const{return parkingUsed()-parkingCars();}
    int motorCapacity()const{return layout_.moreParking?3:2;}
    int parkingDialogFee()const{return parkingDialogFee_;}
    bool queuedCar(int i)const{auto* c=parkingQueue_.at(static_cast<std::size_t>(i));return c&&c->car;}
    void cycleParkingRate(bool car);
    float timeLeft() const { return timeLeft_; }
    float shiftLength() const { return shiftLength_; }
    int coins() const { return coins_; }
    int coinTarget() const { return coinTarget_; }
    int reputation() const { return reputation_; }
    int maxReputation() const { return kMaxReputation; }
    int served() const { return served_; }
    int lostCustomers() const { return lostCustomers_; }
    int orderValue() const { return kOrderValue; }
    float patienceMax() const;

    int hoveredCustomer() const { return hoveredCustomer_; }
    int servingCustomer() const { return servingCustomer_; }
    int cleaningTable() const { return cleaningTable_; }
    bool wipingTable() const { return cleaningTable_ >= 0 && cleaningLeft_ < kCleanSeconds; }
    float cleaningProgress() const { return 1.f - cleaningLeft_ / kCleanSeconds; }
    int dirtyTables() const;
    bool deliveryQueued(int customerId) const;
    bool staffReturning() const;
    bool staffBusy() const { return servingCustomer_ >= 0 || (!characters_.empty() && characters_.front().moving); }
    shift_ui::Panel shiftPanel() const { return shiftPanel_; }

    const std::string& toast() const { return toast_; }
    float toastTimer() const { return toastTimer_; }

    // Parking attendant: customers say "MAS 2 RIBU MAS" here on their way out.
    const glm::vec2& parkingAttendant() const { return valetWorker_.position; }
    float parkingWorkerHeading()const{return valetWorker_.heading;}
    bool parkingWorkerMoving()const{return valetPhase_==1||valetPhase_==3;}
    bool parkingWorkerRiding()const{return valetPhase_==2;}
    bool parkingWorkerInCar()const{const auto* c=findCharacter(valetCustomer_);return valetPhase_==2&&c&&c->car;}
    const char* parkingWorkerStatus()const{return valetPhase_==1?"AMBIL KENDARAAN":valetPhase_==2?"MEMARKIR":valetPhase_==3?"KEMBALI KE POS":parkingClerk_>=0?"LAYANI BAYAR":"SIAGA";}
    int queuedSpot(int i)const{auto* c=parkingQueue_.at(static_cast<std::size_t>(i));return c?c->queueIndex:i;}
    const Character* cookingOrder()const{return cookingId_>=0?findCharacter(cookingId_):nullptr;}
    int kitchenWaiting()const{int n=0;for(const auto& c:characters_)if(!c.player&&c.state==CustomerState::Seated&&c.orderTaken&&!c.cookStarted)++n;return n;}
    float parkingDialogTimer() const { return parkingDialogTimer_; }

    // Returns drawables sorted by foot screen Y, then layer, then id. Kept for
    // the legacy 2D pass; the 3D scene sorts with the depth buffer instead.
    std::vector<Renderable> renderables() const;

private:
    friend struct WorldMergeTest;
    static constexpr int kMaxReputation = 3;
    static constexpr int kOrderValue = 20;
    static constexpr float kCleanSeconds = 1.05f;

    void handleServeClick(const glm::vec2& tilePoint);
    int customerAt(const glm::vec2& tilePoint, float radius) const;
    Character* findCharacter(int id);
    const Character* findCharacter(int id) const;
    Vehicle* findVehicle(int id);
    int freeTable() const;
    void spawnCustomer();
    float pedestrianEdge(int side) const;
    void startPedestrian(Character& c);
    void updatePedestrian(Character& c,float dt);
    glm::vec2 waitingPoint(int i) const;
    int freeWaitingPoint() const;
    void startServe(const Character& customer);
    void finishServe();
    void takeOrder(Character& customer);
    void settleBill(Character& customer);
    void updateStaff(float dt);
    void beginLeaving(Character& customer, bool angry);
    bool moveCharacter(Character& character, float speed, float dt);
    void setToast(const std::string& message, float seconds = 2.2f);
    float nextSpawnDelay();

    void drive(Character& customer, float dt);
    int freeParkingSlot(bool car=false) const;
    void processParkingQueue();
    ParkingQueue<Character> parkingQueue_;
    bool allowParkingQueue_ = true;
    int parkingPaid_ = 0, parkingClerk_ = -1;
    map::Layout layout_;
    economy::State economy_;
    progression::State progress_{};
    bool managementOpen_=false,autoService_=false;
    bool takingOrder_=false,returningOrder_=false;
    glm::vec2 servePoint_{};
    int todayTips_=0;
    void managementClick(float x,float y);
    int parkingDialogFee_=2;
    Character valetWorker_{};
    int valetPhase_=0,valetStage_=0,valetCustomer_=-1,valetQueueIndex_=-1,cookingId_=-1;
    void resetValet();
    void updateValet(float dt);
    void updateKitchen();
    bool supplierOpen_=false;
    void supplierClick(float x,float y);
    bool buildActive_=false;
    int buildSelection_=-1;
    std::string buildMessage_;
    void syncFurniture();
    void buildPlace(map::Point p);
    bool buildGround(float x,float y,map::Point& p) const;
    int buildTableAt(float x,float y) const;
    Camera buildPreviousCamera_;
    bool previewShown_=false, dragging_=false;
    int previewSelection_=-1;
    float dragX_=0, dragY_=0;
    map::Point previewPoint_{};
    std::string previewError_;
    int layoutRevision_ = 0, day_ = 0, wallet_ = 0, parkingLost_ = 0, activeDriver_ = -1;
    bool parkingFocus_ = false;
    Camera camera_;
    int gridWidth_ = kGridSize;
    int gridHeight_ = kGridSize;
    int playerChoice_ = 0;
    float elapsed_ = 0.0f;
    progression::Weather weather_ = progression::Weather::Cerah;
    float rain_ = 0.0f;
    float heat_ = 0.0f;
    int previousDayPeriod_ = 0;
    std::string banner_;
    float bannerTimer_ = 0.0f;
    float bannerDuration_ = 0.0f;
    progression::Event previousEvent_ = progression::Event::None;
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
    float closingLeft_ = 0.0f;
    void beginClosing(ShiftResult result);
    // The visual day/night cycle covers the same duration as the playable shift.
    float shiftLength_ = 90.0f;
    float timeLeft_ = 90.0f;
    int coinTarget_ = 100;
    int coins_ = 0;
    int combo_ = 0;
    int bestCombo_ = 0;
    float comboTimer_ = 0.0f;
    int reputation_ = kMaxReputation;
    int served_ = 0;
    int lostCustomers_ = 0;
    float spawnTimer_ = 1.2f;
    int hoveredCustomer_ = -1;
    int servingCustomer_ = -1;
    std::deque<int> deliveryQueue_;
    int cleaningTable_ = -1;
    float cleaningLeft_ = 0.f;
    int nextKitchenTicket_ = 0;
    shift_ui::Panel shiftPanel_ = shift_ui::Panel::None;
    glm::vec2 staffHome_{map::home.x,map::home.z};
    glm::vec2 entrance_{map::entrance.x,map::entrance.z};
    glm::vec2 parkingAttendant_{map::attendant.x,map::attendant.z};
    float parkingDialogTimer_ = 0.0f;
    std::string toast_;
    float toastTimer_ = 0.0f;
    float introTimer_ = 0.0f;

    std::mt19937 rng_{20240501u};
    int nextId_ = 0;
};

} // namespace warva

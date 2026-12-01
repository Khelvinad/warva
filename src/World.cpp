#include "World.h"

#include "Input.h"

#include <algorithm>
#include <cmath>

namespace warva {
namespace {

constexpr float kStaffSpeed = 3.7f;
constexpr float kCustomerSpeed = 2.5f;
constexpr float kPatience = 25.0f;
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
    ++day_; ++layoutRevision_; elapsed_=0; introTimer_=0;
    characters_.clear(); tables_.clear(); props_.clear(); vehicles_.clear();
    parkingQueue_.clear(); parkingClerk_=-1; parkingPaid_=0;
    closingResult_=ShiftResult::Playing; closingLeft_=0.f;
    result_=ShiftResult::Playing; timeLeft_=shiftLength_; coins_=0; reputation_=kMaxReputation;
    served_=lostCustomers_=parkingLost_=0; activeDriver_=-1; spawnTimer_=1.5f; hoveredCustomer_=servingCustomer_=-1;
    toast_.clear(); toastTimer_=parkingDialogTimer_=0; hoveredTable_=-1; hoverValid_=hoverBlocked_=false;
    parkingFocus_=true; toggleCamera();
    Character staff; staff.id=nextId_++; staff.player=true; staff.position=staff.target=staffHome_;
    characters_.push_back(staff);
    for(int i=0;i<layout_.tableCount();++i) tables_.push_back({{map::tables[i].x,map::tables[i].z},-1});
}

void World::newGame(){layout_={};day_=wallet_=nextId_=0;allowParkingQueue_=true;rng_.seed(20240501u);restart();}

bool World::expand(bool parking){
    if(result_==ShiftResult::Playing)return false;
    bool& flag=parking?layout_.moreParking:layout_.moreDining;
    const int cost=parking?map::parkingPrice:map::diningPrice;
    if(flag){setToast("LAHAN SUDAH DIMILIKI");return false;}
    if(wallet_<cost){setToast("SALDO BELUM CUKUP");return false;}
    wallet_-=cost;flag=true;setToast("LAHAN DIBELI - AKTIF BESOK");return true;
}

void World::toggleCamera(){
    parkingFocus_=!parkingFocus_;
    // Default framing includes dining, entrance and the parking bays; TAB zooms to parking.
    camera_.target=parkingFocus_?glm::vec3{6,0,3.8f}:glm::vec3{.1f,0,2.2f};
    camera_.eye=camera_.target+(parkingFocus_?glm::vec3{11,17,17}:glm::vec3{14,22,22});
}


void World::handleInput(Input& input) {
    const ScreenPoint mouse = input.mouseVirtual();
    const auto inside=[&](float x0,float y0,float x1,float y1){return mouse.x>=x0&&mouse.x<=x1&&mouse.y>=y0&&mouse.y<=y1;};
    if(result_!=ShiftResult::Playing){
        if(input.consumeClick()){
            if(inside(380,465,900,492))expand(true);
            else if(inside(380,495,900,522))expand(false);
            else if(inside(480,535,800,570))restart();
        }
        return;
    }
    if (closing()) {
        input.consumeClick(); hoveredCustomer_=-1; hoveredTable_=-1;
        hoverValid_=hoverBlocked_=false; return;
    }
    // UI clicks are consumed here, never propagated to customer picking.
    if(inside(440,20,840,150)){
        hoveredCustomer_=-1;hoveredTable_=-1;hoverValid_=hoverBlocked_=false;
        if(input.consumeClick()&&inside(454,118,826,143))toggleParkingPolicy();
        return;
    }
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
        for(const auto& c:characters_)if(!c.player&&c.state==CustomerState::OrderReady){
            auto foot=camera_.project(tileToWorld(c.position),aspect());
            auto head=camera_.project(tileToWorld(c.position,2.5f),aspect());
            if(std::abs(mouse.x-foot.x)<42 && mouse.y>=head.y-65 && mouse.y<=foot.y+12){hoveredCustomer_=c.id;break;}
        }
    }

    // Always consume the click, even when the cursor is above the horizon.
    if (input.consumeClick() && result_ == ShiftResult::Playing && overGround) {
        if(const auto* c=findCharacter(hoveredCustomer_);c&&c->state==CustomerState::OrderReady)handleServeClick(c->position);
        else handleServeClick(clickTile);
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

    if (!closing()) {
        timeLeft_ = std::max(0.f, timeLeft_ - dt);
        if (timeLeft_ <= 0.f)
            beginClosing(coins_ >= coinTarget_ ? ShiftResult::Won : ShiftResult::Lost);
    }
    if (closing()) {
        closingLeft_ -= dt;
        // Let served guests eat and vehicles finish entering/exiting.
        // Unserved guests leave without reputation penalty or parking fee.
        for (auto& customer : characters_) {
            if (customer.player) continue;
            if (customer.state == CustomerState::WalkingIn ||
                customer.state == CustomerState::Seated ||
                customer.state == CustomerState::OrderReady)
                beginLeaving(customer, true);
        }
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

    const int expired=parkingQueue_.tick(dt);
    if(expired>0){parkingLost_+=expired;setToast("ANTREAN PARKIR - PELANGGAN PERGI",2.f);}
    // Spawn new customers while there is room to seat them.
    spawnTimer_ -= dt;
    if (!closing() && spawnTimer_ <= 0.0f) {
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
                customer.cookLeft = dishCook(customer.dish);
                customer.position = tableSpot(table.position);
                customer.target = customer.position;
                customer.heading = 3.14159265f;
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
                    beginClosing(ShiftResult::Lost);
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
                    beginClosing(ShiftResult::Lost);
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
        case CustomerState::RidingIn:
        case CustomerState::RidingOut:
            if(customer.driveStage<4){
                if(activeDriver_==-1)activeDriver_=customer.id;
                if(activeDriver_==customer.id)drive(customer,dt);
            }
            break;
        case CustomerState::Leaving: {
            if(customer.vehicleId<0){moveCharacter(customer,kCustomerSpeed,dt);break;}
            if(customer.leavingAngry && !customer.parkingVisit){
                if(parkingClerk_==customer.id) parkingClerk_=-1;
                customer.state=CustomerState::Mounting;
                customer.target=customer.vehicleSpot+glm::vec2{0,1.3f};
                break;
            }
            if(!customer.parkingVisit){
                // Each occupied bay has a distinct waiting point. The clerk serves
                // one customer at a time; the queue never occupies a vehicle lane.
                if(parkingClerk_==customer.id){
                    if(moveCharacter(customer,kCustomerSpeed,dt)){
                        customer.parkingVisit=true;customer.parkingWait=kParkingWait;
                        parkingDialogTimer_=kParkingDialog;
                    }
                }else if(moveCharacter(customer,kCustomerSpeed,dt)&&parkingClerk_==-1){
                    parkingClerk_=customer.id;customer.target={map::pay.x,map::pay.z};
                }
            }else if(customer.parkingWait>0){
                customer.parkingWait-=dt;
                if(customer.parkingWait<=0){
                    if (!customer.leavingAngry) ++parkingPaid_;
                    if(parkingClerk_==customer.id)parkingClerk_=-1;
                    customer.state=CustomerState::Mounting;
                    customer.target=customer.vehicleSpot+glm::vec2{0,1.3f};
                }
            }
            break;
        }
        case CustomerState::Mounting:
            if(moveCharacter(customer,kCustomerSpeed,dt)){
                if(auto* v=findVehicle(customer.vehicleId)){v->state=VehicleState::DrivingOut;customer.position=v->position;customer.state=CustomerState::RidingOut;customer.driveStage=0;}
            }
            break;
        }
    }

    // Release ownership only after the vehicle actually leaves the road.
    for(const auto& c:characters_)if(c.state==CustomerState::RidingOut&&c.driveStage==4)
        vehicles_.erase(std::remove_if(vehicles_.begin(),vehicles_.end(),[&](const Vehicle& v){return v.id==c.vehicleId;}),vehicles_.end());
    characters_.erase(std::remove_if(characters_.begin()+1,characters_.end(),[](const Character& c){
        return (c.state==CustomerState::RidingOut&&c.driveStage==4)||
            (c.state==CustomerState::Leaving&&c.vehicleId<0&&!c.moving&&glm::length(c.position-c.target)<=kArriveRadius);
    }),characters_.end());
    if (!closing()) processParkingQueue();
    else if (characters_.size() == 1 && vehicles_.empty()) {
        result_=closingResult_;
        setToast(result_ == ShiftResult::Won ? "SHIFT BERHASIL!" : "SHIFT GAGAL!",4.f);
    } else if (closingLeft_ <= 0.f) {
        // Fail-safe only: a broken route must not trap the player forever.
        characters_.erase(characters_.begin()+1,characters_.end());
        vehicles_.clear(); for (auto& table : tables_) table.guestId=-1;
        parkingClerk_=activeDriver_=servingCustomer_=-1;
        result_=closingResult_;
        setToast("PENUTUPAN: BATAS WAKTU JALUR",4.f);
    }
}

void World::beginClosing(ShiftResult result) {
    if (closing()) return;
    closingResult_=result; closingLeft_=90.f;
    parkingQueue_.clear(); servingCustomer_=-1;
    characters_.front().target=staffHome_; characters_.front().moving=true;
    setToast("WARUNG TUTUP - PELANGGAN PULANG",4.f);
}

void World::startServe(const Character& customer) {
    servingCustomer_ = customer.id;
    servePoint_ = customer.position + glm::vec2{0.0f,0.85f};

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
        const int price=dishPrice(customer->dish);
        coins_ += price;
        wallet_ += price;
        ++served_;
        setToast("PESANAN DIANTAR  +" + std::to_string(price) + " KOIN", 2.0f);
        // The day continues until closing time even after reaching the target.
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
    // Waiting points: x=14.5,13.4,12.3,11.2; all on the pedestrian plaza.
    customer.target = customer.vehicleId>=0 ? glm::vec2{map::pay.x-1.1f*float(customer.slot+1),map::pay.z} : entrance_;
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
    customer.dish=static_cast<Dish>(visualRoll%4);
    const bool ghost=customer.npcStyle==NpcStyle::Pocong||customer.npcStyle==NpcStyle::Kuntilanak;
    const bool motor=!ghost&&(customer.npcStyle==NpcStyle::AnakMotor||customer.npcStyle==NpcStyle::Ojol||visualRoll%3!=0);
    if(motor){
        // A new arrival is queued before a bay or table is reserved.
        const bool full=freeParkingSlot()<0;
        if(full&&!allowParkingQueue_){++parkingLost_;setToast("PARKIR PENUH - PELANGGAN BATAL",1.8f);return;}
        customer.seat=-1;
        if(!parkingQueue_.push(std::move(customer))){++parkingLost_;setToast("ANTREAN PARKIR PENUH",2.f);return;}
        if(full)setToast("PARKIR PENUH - PELANGGAN ANTRE",2.f);
        processParkingQueue();
        return;
    }
    characters_.push_back(customer);
    tables_[static_cast<std::size_t>(seat)].guestId = customer.id;
}

int World::freeParkingSlot() const {
    for(int i=0;i<layout_.slotCount();++i){
        bool used=false;
        for(const auto& v:vehicles_) if(v.slot==i){used=true;break;}
        if(!used) return i;
    }
    return -1;
}

void World::toggleParkingPolicy(){
    if(result_!=ShiftResult::Playing || closing()) return;
    allowParkingQueue_=!allowParkingQueue_;
    setToast(allowParkingQueue_?"PARKIR: IZINKAN ANTRE":"PARKIR: TOLAK JIKA PENUH",1.6f);
}

void World::processParkingQueue(){
    if(parkingQueue_.empty()||result_!=ShiftResult::Playing||closing()||activeDriver_!=-1)return;
    // Departures and previously admitted riders have priority on the shared lane.
    for(const auto& c:characters_)
        if(c.state==CustomerState::RidingIn||c.state==CustomerState::RidingOut)return;
    const int slot=freeParkingSlot(), seat=freeTable();
    if(slot<0||seat<0)return;
    Character customer;
    if(!parkingQueue_.pop(customer))return;
    customer.seat=seat;
    customer.target=tableSpot(tables_[seat].position);
    customer.slot=slot;customer.vehicleId=customer.id;
    customer.vehicleSpot={map::slots[slot].x,map::slots[slot].z};
    customer.state=CustomerState::RidingIn;
    customer.position={23.5f,21.5f};customer.driveStage=0;customer.moving=true;
    Vehicle v;v.id=customer.id;v.slot=slot;v.position=customer.position;
    vehicles_.push_back(v);
    tables_[seat].guestId=customer.id;
    characters_.push_back(std::move(customer));
}

bool World::moveCharacter(Character& character,float speed,float dt){
    if(glm::length(character.position-character.target)<=kArriveRadius){character.position=character.target;character.moving=false;return true;}
    if(glm::length(character.routeTarget-character.target)>.001f || character.route.empty()){
        auto blocks=layout_.obstacles();
        character.route=map::route({character.position.x,character.position.y},{character.target.x,character.target.y},blocks);
        character.routeTarget=character.target;
        if(character.route.empty()){character.moving=false;return false;}
    }
    float budget=speed*dt;
    while(budget>0 && !character.route.empty()){
        auto p=character.route.front();glm::vec2 next{p.x,p.z};auto delta=next-character.position;float d=glm::length(delta);
        if(d<.001f){character.route.erase(character.route.begin());continue;}
        float step=std::min(d,budget);character.position+=delta/d*step;faceHeading(character,delta);
        character.walkPhase+=step*5.5f;budget-=step;
        if(step>=d-.0001f){character.position=next;character.route.erase(character.route.begin());}
    }
    character.moving=!character.route.empty();return !character.moving;
}

Vehicle* World::findVehicle(int id){for(auto& v:vehicles_)if(v.id==id)return &v;return nullptr;}

void World::drive(Character& c,float dt){
    auto* v=findVehicle(c.vehicleId);if(!v)return;
    const bool leaving=c.state==CustomerState::RidingOut;
    const glm::vec2 slot=c.vehicleSpot, aisle{22.1f,slot.y+2.7f};
    // Separated vehicle lane, one entry/exit at the road, no diagonal cuts through bays.
    const glm::vec2 pointsIn[]={{22.1f,21.5f},aisle,{slot.x,aisle.y},slot};
    const glm::vec2 pointsOut[]={{slot.x,aisle.y},aisle,{22.1f,21.5f},{23.5f,21.5f}};
    const auto target=leaving?pointsOut[c.driveStage]:pointsIn[c.driveStage];
    auto d=target-v->position;float len=glm::length(d), step=std::min(len,4.f*dt);
    if(len>.001f){v->heading=std::atan2(d.x,d.y);v->position+=d/len*step;}
    c.position=v->position;c.heading=v->heading;c.moving=true;
    if(len<=step+.001f){v->position=target;c.position=target;if(++c.driveStage==4){
        activeDriver_=-1;
        if(leaving){c.moving=false;v->state=VehicleState::DrivingOut;}
        else {v->state=VehicleState::Parked;c.state=CustomerState::WalkingIn;c.position=slot+glm::vec2{0,1.3f};c.target=tableSpot(tables_[c.seat].position);}
    }}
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
    return std::uniform_real_distribution<float>(7.0f, 9.0f)(rng_);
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

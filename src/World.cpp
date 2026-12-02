#include "World.h"
#include "TycoonSave.h"
#include "TycoonUI.h"

#include "Input.h"

#include <algorithm>
#include <cmath>

namespace warva {
namespace {

constexpr float kStaffSpeed = 3.7f;
constexpr float kCustomerSpeed = 2.5f;
constexpr float kPatience = 25.0f;
constexpr float kOrderSeconds = 1.15f;
constexpr float kBillSeconds = 1.10f;
constexpr float kParkingWait = 0.9f;
constexpr float kParkingDialog = 3.2f;
constexpr float kArriveRadius = 0.06f;

glm::vec2 tableSpot(const glm::vec2& table) { return table + glm::vec2{0.0f, 0.95f}; }

glm::vec2 serviceSpot(const Table& table) { return table.position + glm::vec2{0.f, 1.8f}; }

void faceHeading(Character& character, const glm::vec2& delta) {
    if (glm::length(delta) > 0.0001f) {
        character.heading = std::atan2(delta.x, delta.y);
        if (std::fabs(delta.x) > 0.02f) character.facing = delta.x > 0.0f ? 1 : -1;
    }
}

} // namespace

World::World() { restart(); }

void World::restart() {
    buildActive_=false; supplierOpen_=false; managementOpen_=false;autoService_=false;takingOrder_=returningOrder_=false;todayTips_=0; ++day_; ++layoutRevision_; elapsed_=0; introTimer_=0;
    weather_=progression::weather(day_);
    rain_=weather_==progression::Weather::Hujan?1.0f:0.0f;
    heat_=weather_==progression::Weather::Panas?1.0f:0.0f;
    previousDayPeriod_=0;
    banner_=std::string("PAGI TELAH TIBA  -  CUACA ") + progression::weatherName(weather_);
    bannerDuration_=4.0f;
    bannerTimer_=bannerDuration_;
    previousEvent_=weather_==progression::Weather::Hujan ? progression::Event::Rain : progression::Event::None;
    if(economy_.today.day!=0&&economy_.today.day!=day_)economy_=economy_.checkpoint(true);
    economy_.startDay(day_);economy_.specialUnlocked=progress_.special();coinTarget_=progress_.target();
    characters_.clear(); tables_.clear(); props_.clear(); vehicles_.clear();
    parkingQueue_.clear(); parkingClerk_=-1; parkingPaid_=0; cookingId_=-1; resetValet();
    closingResult_=ShiftResult::Playing; closingLeft_=0.f;
    result_=ShiftResult::Playing; timeLeft_=shiftLength_; coins_=0; reputation_=kMaxReputation;
    combo_=0; comboTimer_=0.0f;
    served_=lostCustomers_=parkingLost_=0; activeDriver_=-1; spawnTimer_=1.5f; hoveredCustomer_=servingCustomer_=-1;
    deliveryQueue_.clear(); cleaningTable_=-1; cleaningLeft_=0.f;
    nextKitchenTicket_=0; shiftPanel_=shift_ui::Panel::None;
    toast_.clear(); toastTimer_=parkingDialogTimer_=0; hoveredTable_=-1; hoverValid_=hoverBlocked_=false;
    parkingFocus_=true; toggleCamera();
    Character staff; staff.id=nextId_++; staff.player=true; staff.position=staff.target=staffHome_;
    characters_.push_back(staff);
    for(auto p:layout_.furniture) tables_.push_back({{p.x,p.z},-1});
}

void World::newGame(){layout_={};economy_={};progress_={};day_=nextId_=0;wallet_=economy::initialCash;allowParkingQueue_=true;rng_.seed(20240501u);restart();}

bool World::expand(bool parking){
    if(result_==ShiftResult::Playing)return false;
    bool& flag=parking?layout_.moreParking:layout_.moreDining;
    const int cost=parking?map::parkingPrice:map::diningPrice;
    if(flag){setToast("LAHAN SUDAH DIMILIKI");return false;}
    if(wallet_<cost){setToast("SALDO BELUM CUKUP");return false;}
    wallet_-=cost;flag=true;
    if(!saveBusiness(true)){wallet_+=cost;flag=false;setToast("GAGAL SIMPAN - BATAL");return false;}
    setToast("LAHAN DIBELI - AKTIF BESOK");return true;
}


bool World::saveBusiness(bool nextDay) const {
    return tycoon::write({layout_,day_+(nextDay?1:0),wallet_,playerChoice_,allowParkingQueue_,economy_.checkpoint(nextDay),progress_});
}
bool World::hasBusinessSave() const { tycoon::Save s;return tycoon::read(s); }
bool World::loadBusiness(){
    tycoon::Save s;if(!tycoon::read(s))return false;
    layout_=s.layout;economy_=s.inventory;progress_=s.progression;day_=s.day-1;wallet_=s.wallet;playerChoice_=s.choice;allowParkingQueue_=s.queue;
    nextId_=0;rng_.seed(20240501u+static_cast<unsigned>(s.day));restart();return true;
}
void World::beginBuild(){
    supplierOpen_=false;managementOpen_=false;
    if(!buildActive_)buildPreviousCamera_=camera_;
    camera_.target={.5f,0,-3.5f};camera_.eye=camera_.target+glm::vec3{8,26,13};
    buildActive_=true;buildSelection_=-1;previewShown_=false;dragging_=false;buildMessage_=saveBusiness()?"PERSIAPAN - PROGRES TERSIMPAN":"GAGAL SIMPAN - CEK FOLDER DATA";}
void World::endBuild(){
    supplierOpen_=false;managementOpen_=false;
    if(buildActive_)camera_=buildPreviousCamera_;
    buildActive_=false;previewShown_=false;dragging_=false;buildSelection_=-1;
}
bool World::buildGround(float x,float y,map::Point& p) const {
    if(!build_ui::onMap(x,y))return false;
    glm::vec2 ground{0.f};
    if(!camera_.groundPoint({x,y},aspect(),ground))return false;
    float tx=ground.x+kGridCenter,tz=ground.y+kGridCenter;
    if(!std::isfinite(tx)||!std::isfinite(tz)||tx<0||tz<0||tx>map::size||tz>map::size)return false;
    p={std::round(tx*2.f)*.5f,std::round(tz*2.f)*.5f};return true;
}
int World::buildTableAt(float x,float y) const {
    if(!build_ui::onMap(x,y))return -1;
    // Project the actual 3D tabletop, not its ground-level footprint.
    int hit=-1;float best=1e9f;
    for(int i=0;i<layout_.tableCount();++i){
        auto p=layout_.furniture[i];
        auto center=camera_.project(tileToWorld({p.x,p.z},.815f),aspect());
        const glm::vec2 corners[]={camera_.project(tileToWorld({p.x-.60f,p.z-.60f},.815f),aspect()),
          camera_.project(tileToWorld({p.x+.60f,p.z-.60f},.815f),aspect()),
          camera_.project(tileToWorld({p.x+.60f,p.z+.60f},.815f),aspect()),
          camera_.project(tileToWorld({p.x-.60f,p.z+.60f},.815f),aspect())};
        bool pos=false,neg=false;
        for(int j=0;j<4;++j){auto a=corners[j],b=corners[(j+1)%4];float dx=b.x-a.x,dy=b.y-a.y;
            float cross=dx*(y-a.y)-dy*(x-a.x),tol=4.f*std::hypot(dx,dy);
            pos|=cross>tol;neg|=cross< -tol;}
        if(pos&&neg)continue;
        float distance=std::hypot(x-center.x,y-center.y);if(distance<best){best=distance;hit=i;}
    }
    return hit;
}

void World::syncFurniture(){
    tables_.clear();for(auto p:layout_.furniture)tables_.push_back({{p.x,p.z},-1});++layoutRevision_;
}
void World::buildPlace(map::Point p){
    if(buildSelection_==-1)return;
    auto candidate=layout_;const bool buying=buildSelection_==-2;
    if(buying){if(wallet_<tycoon::buyPrice||candidate.tableCount()>=candidate.tableCapacity()){buildMessage_="SALDO / KAPASITAS TIDAK CUKUP";return;}candidate.furniture.push_back(p);}
    else if(buildSelection_>=0&&buildSelection_<candidate.tableCount())candidate.furniture[buildSelection_]=p;else return;
    if(const char* error=tycoon::layoutError(candidate)){buildMessage_=error;return;}
    auto before=layout_;int money=wallet_;layout_=candidate;if(buying)wallet_-=tycoon::buyPrice;
    if(!saveBusiness()){layout_=before;wallet_=money;buildMessage_="GAGAL SIMPAN - PERUBAHAN DIBATALKAN";return;}
    syncFurniture();buildSelection_=-1;buildMessage_=buying?"MEJA DIBELI - TERSIMPAN":"MEJA DIPINDAH - TERSIMPAN";
}
void World::buildClick(float x,float y){
    if(!buildActive_)return;
    using namespace build_ui;
    previewShown_=false;
    if(button(x,y,buyY)){
        if(layout_.tableCount()>=layout_.tableCapacity()){buildMessage_="KAPASITAS PENUH - PERLU LAHAN";return;}
        if(wallet_<tycoon::buyPrice){buildMessage_="SALDO BELUM CUKUP";return;}
        buildSelection_=-2;buildMessage_="PILIH POSISI HIJAU UNTUK MEJA BARU";return;
    }
    if(button(x,y,sellY)){
        if(buildSelection_<0||buildSelection_>=layout_.tableCount()){buildMessage_="PILIH MEJA DAHULU";return;}
        if(layout_.tableCount()<=1){buildMessage_="MINIMAL SATU MEJA";return;}
        auto candidate=layout_;candidate.furniture.erase(candidate.furniture.begin()+buildSelection_);
        if(const char* error=tycoon::layoutError(candidate)){buildMessage_=error;return;}
        auto before=layout_;int money=wallet_;layout_=candidate;wallet_+=tycoon::sellPrice;
        if(!saveBusiness()){layout_=before;wallet_=money;buildMessage_="GAGAL SIMPAN - PERUBAHAN DIBATALKAN";return;}
        syncFurniture();buildSelection_=-1;buildMessage_="MEJA TERJUAL +12 KOIN";return;
    }
    if(button(x,y,cancelY)){buildSelection_=-1;buildMessage_="PILIH MEJA ATAU BELI";return;}
    if(!onMap(x,y))return;
    int hit=buildTableAt(x,y);
    if(hit>=0&&buildSelection_!=-2){buildSelection_=hit;buildMessage_="GESER MEJA ATAU KLIK POSISI HIJAU";return;}
    if(buildSelection_==-1){buildMessage_="PILIH MEJA ATAU BELI";return;}
    map::Point p;if(buildGround(x,y,p))buildPlace(p);else buildMessage_="PILIH LANTAI WARUNG";
}
void World::buildPointer(float x,float y,bool down,bool clicked){
    if(!buildActive_)return;
    if(managementOpen_){if(clicked)managementClick(x,y);return;}
    if(supplierOpen_){if(clicked)supplierClick(x,y);return;}
    if(clicked&&build_ui::inside(x,y,920,446,1256,474)){
        managementOpen_=true;buildSelection_=-1;previewShown_=dragging_=false;buildMessage_="PILIH UPGRADE USAHA";return;
    }
    if(clicked&&build_ui::button(x,y,394)){openSupplier();return;}
    if(clicked&&build_ui::inside(x,y,920,478,1256,514)){cycleParkingRate(false);return;}
    if(clicked&&build_ui::inside(x,y,920,520,1256,556)){cycleParkingRate(true);return;}
    using namespace build_ui;
    if(clicked){
        dragging_=buildTableAt(x,y)>=0&&buildSelection_!=-2;
        dragX_=x;dragY_=y;buildClick(x,y);
    }
    if(dragging_&&!down){
        dragging_=false;
        map::Point p;if(std::hypot(x-dragX_,y-dragY_)>8.f&&buildGround(x,y,p)){buildPlace(p);previewShown_=false;}
    }
    if(buildSelection_==-1||!onMap(x,y)){previewShown_=false;return;}
    map::Point p;if(!buildGround(x,y,p)){previewShown_=false;return;}
    if(previewShown_&&previewSelection_==buildSelection_&&p.x==previewPoint_.x&&p.z==previewPoint_.z)return;
    previewShown_=true;previewPoint_=p;previewSelection_=buildSelection_;
    auto candidate=layout_;
    if(buildSelection_==-2){if(wallet_<tycoon::buyPrice||candidate.tableCount()>=candidate.tableCapacity()){previewError_="SALDO / KAPASITAS TIDAK CUKUP";return;}candidate.furniture.push_back(p);}
    else if(buildSelection_>=0&&buildSelection_<candidate.tableCount())candidate.furniture[buildSelection_]=p;else{previewShown_=false;return;}
    const char* error=tycoon::layoutError(candidate);previewError_=error?error:"";
}


void World::managementClick(float x,float y){
    using namespace build_ui;
    if(!buildActive_||!managementOpen_)return;
    if(inside(x,y,930,604,1100,650)){closeSupplier();return;}
    for(int role=0;role<3;++role){
        const float row=480.f+role*40.f;
        if(!inside(x,y,805,row,1100,row+38))continue;
        auto before=progress_;int cash=wallet_;
        if(!progress_.hire(role,wallet_)){buildMessage_="PEKERJA SUDAH DIMILIKI / SALDO KURANG";return;}
        if(!saveBusiness()){progress_=before;wallet_=cash;buildMessage_="GAGAL SIMPAN - HIRE DIBATALKAN";return;}
        buildMessage_=std::string("PEKERJA BERGABUNG: ")+progression::State::staffNames[role];return;
    }
    if(inside(x,y,760,530,1100,574)){
        if(!progress_.assistant){buildMessage_="ASISTEN BELUM DIMILIKI";return;}
        auto before=progress_;progress_.autoServe=!progress_.autoServe;
        if(!saveBusiness()){progress_=before;buildMessage_="GAGAL SIMPAN";return;}
        buildMessage_=progress_.autoServe?"AUTO LAYANAN AKTIF":"AUTO LAYANAN NONAKTIF";return;
    }
    for(int i=0;i<4;++i){float row=154+i*88.f;if(!inside(x,y,805,row,1100,row+58))continue;
        auto before=progress_;int cash=wallet_;
        if(!progress_.buy(i,wallet_)){buildMessage_="UPGRADE TERKUNCI / SALDO KURANG / DIMILIKI";return;}
        if(!saveBusiness()){progress_=before;wallet_=cash;buildMessage_="GAGAL SIMPAN - TRANSAKSI BATAL";return;}
        buildMessage_="UPGRADE BERHASIL - TERSIMPAN";return;
    }
}

void World::openSupplier(){
    if(!buildActive_)return;
    supplierOpen_=true;buildSelection_=-1;previewShown_=false;dragging_=false;
    buildMessage_="BELI STOK SATUAN ATAU PAKET 5";
}
void World::supplierClick(float x,float y){
    using namespace build_ui;
    if(!supplierOpen_||!buildActive_)return;
    if(inside(x,y,930,604,1100,650)){closeSupplier();return;}
    if(inside(x,y,930,550,1100,592)&&economy_.aidRecipe(wallet_)>=0){
        auto before=economy_;economy_.aid(wallet_);
        if(!saveBusiness()){economy_=before;buildMessage_="GAGAL SIMPAN - BANTUAN BATAL";return;}
        buildMessage_="BANTUAN: BAHAN UNTUK SATU MENU";return;
    }
    for(int i=0;i<economy::count;++i){
        float y0=158+i*54.f;int qty=0;
        if(inside(x,y,765,y0,910,y0+42))qty=1;
        if(inside(x,y,930,y0,1100,y0+42))qty=5;
        if(!qty)continue;
        auto before=economy_;int money=wallet_;
        if(!economy_.buy(i,qty,wallet_)){buildMessage_="SALDO TIDAK CUKUP / STOK PENUH";return;}
        if(!saveBusiness()){economy_=before;wallet_=money;buildMessage_="GAGAL SIMPAN - PEMBELIAN BATAL";return;}
        buildMessage_=std::string(economy::names[i])+" +"+std::to_string(qty)+" - TERSIMPAN";return;
    }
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
    hoverValid_ = false;
    hoveredTable_ = -1;
    hoveredCustomer_ = -1;
    hoverBlocked_ = false;

    using namespace shift_ui;
    const auto over = [&](const Rect& rect) { return rect.contains(mouse.x, mouse.y); };
    if (over(top) || over(bottom) || (shiftPanel_ != Panel::None && over(drawer))) {
        if (input.consumeClick()) {
            Panel selected = Panel::None;
            if (over(kitchen)) selected = Panel::Kitchen;
            else if (over(parkingTab)) selected = Panel::Parking;
            else if (over(shift)) selected = Panel::Shift;
            if (selected != Panel::None) shiftPanel_ = shiftPanel_ == selected ? Panel::None : selected;
            else if (over(dismiss)) shiftPanel_ = Panel::None;
            else if (shiftPanel_ == Panel::Parking && over(parkingPolicy)) toggleParkingPolicy();
        }
        return;
    }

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
    if (!deliveryQueued(customer->id)) deliveryQueue_.push_back(customer->id);
}

void World::update(float dt) {
    if (dt <= 0.0f) return;
    elapsed_ += dt;
    introTimer_ += dt;
    if (bannerTimer_ > 0.0f) bannerTimer_ = std::max(0.0f, bannerTimer_ - dt);
    const int period = dayPeriodIndex();
    const bool periodChanged = period != previousDayPeriod_;
    if (periodChanged) {
        static constexpr const char* periodNames[] = {"PAGI", "SIANG", "SORE", "MALAM"};
        banner_ = std::string(periodNames[period]) + " TELAH TIBA";
        bannerDuration_ = 3.5f;
        bannerTimer_ = bannerDuration_;
        previousDayPeriod_ = period;
    }
    const float weatherPulse = 0.5f + 0.5f * std::sin(elapsed_ * 2.2f);
    rain_ = weather_ == progression::Weather::Hujan ? 0.78f + 0.18f * weatherPulse : 0.0f;
    heat_ = weather_ == progression::Weather::Panas ? 0.72f + 0.20f * weatherPulse : 0.0f;
    const auto activeEvent = currentEvent();
    if (activeEvent != previousEvent_) {
        if (!periodChanged && activeEvent != progression::Event::None && activeEvent != progression::Event::Rain) {
            banner_ = std::string("EVENT: ") + progression::name(activeEvent);
            bannerDuration_ = 3.2f;
            bannerTimer_ = bannerDuration_;
            setToast(progression::description(activeEvent), 2.8f);
        }
        previousEvent_ = activeEvent;
    }
    if (toastTimer_ > 0.0f) {
        toastTimer_ = std::max(0.0f, toastTimer_ - dt);
    }
    if (comboTimer_ > 0.0f) {
        comboTimer_ = std::max(0.0f, comboTimer_ - dt);
        if (comboTimer_ <= 0.0f) combo_ = 0;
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
            if (customer.player || customer.pedestrianLeg != 0) continue;
            if (customer.state == CustomerState::WaitingTable || customer.state == CustomerState::WalkingIn ||
                customer.state == CustomerState::Ordering || customer.state == CustomerState::Seated ||
                customer.state == CustomerState::OrderReady)
                beginLeaving(customer, true);
        }
    }

    updateValet(dt);
    // Valet tickets represent vehicles already handed over; their owners are dining.
    // Spawn new customers while there is room to seat them.
    spawnTimer_ -= dt * progression::arrivalRate(currentEvent()) *
                   progression::weatherArrival(weather_);
    if (!closing() && spawnTimer_ <= 0.0f) {
        if(economy_.availableMenus()==0){
            spawnTimer_=4.f;setToast("STOK HABIS - TUNGGU SHIFT BERAKHIR",2.f);
        } else if (characters_.size()<tables_.size()+static_cast<std::size_t>(layout_.slotCount())+3 ) {
            spawnCustomer();
            spawnTimer_ = nextSpawnDelay();
        } else {
            spawnTimer_ = 0.8f;
        }
    }

    for (std::size_t i = 0; i < characters_.size(); ++i) {
        Character& customer = characters_[i];
        if (customer.player) continue;
        if (customer.pedestrianLeg != 0) { updatePedestrian(customer,dt); continue; }

        const auto& moodTrait = progression::trait(static_cast<int>(customer.npcStyle));
        if (customer.patience < moodTrait.patience * .45f) customer.mood = CustomerMood::Impatient;
        else if (customer.patience > moodTrait.patience * .78f) customer.mood = CustomerMood::Happy;
        else customer.mood = CustomerMood::Calm;

        switch (customer.state) {
        case CustomerState::ParkingHandoff:
            break; // attendant is moving the vehicle; customer waits off the lane
        case CustomerState::WaitingTable: {
            const int seat=freeTable();
            if(seat>=0){customer.waitingPoint=-1;customer.seat=seat;tables_[seat].guestId=customer.id;customer.state=CustomerState::WalkingIn;customer.target=tableSpot(tables_[seat].position);customer.moving=true;}
            else {moveCharacter(customer,kCustomerSpeed,dt);customer.patience-=dt;if(customer.patience<=0.f){++lostCustomers_;beginLeaving(customer,true);setToast("MEJA PENUH - PELANGGAN PULANG",2.f);}}
            break;
        }
        case CustomerState::WalkingIn: {
            const Table& table = tables_[static_cast<std::size_t>(customer.seat)];
            if (moveCharacter(customer, kCustomerSpeed, dt)) {
                customer.state = CustomerState::Ordering;
                customer.orderOrBillLeft = kOrderSeconds;
                customer.position = tableSpot(table.position);
                customer.target = customer.position;
                customer.heading = 3.14159265f;
            }
            break;
        }
        case CustomerState::Ordering:
            customer.orderOrBillLeft -= dt;
            if (customer.orderOrBillLeft <= 0.f) takeOrder(customer);
            break;
        case CustomerState::Seated: {
            if(customer.cookStarted)customer.cookLeft -= dt*progress_.cookRate()*progression::eventCookRate(currentEvent());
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
            } else if (customer.cookStarted && customer.cookLeft <= 0.0f) {
                if(cookingId_==customer.id)cookingId_=-1;
                customer.cookLeft = 0.0f;
                customer.state = CustomerState::OrderReady;
                feedback::orderReady();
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
                customer.state = CustomerState::PayingBill;
                customer.orderOrBillLeft = kBillSeconds;
            }
            break;
        }
        case CustomerState::PayingBill:
            customer.orderOrBillLeft -= dt;
            if (customer.orderOrBillLeft <= 0.f) settleBill(customer);
            break;
        case CustomerState::RidingIn:
        case CustomerState::RidingOut:
            if(customer.driveStage<4){
                if(activeDriver_==-1)activeDriver_=customer.id;
                if(activeDriver_==customer.id)drive(customer,dt);
            }
            break;
        case CustomerState::Leaving: {
            if(customer.vehicleId>=0){
                const auto* v=findVehicle(customer.vehicleId);
                if(v&&v->state==VehicleState::DrivingIn)break;
                if(v&&v->slot<0){customer.state=CustomerState::Mounting;customer.target=customer.vehicleSpot+glm::vec2{0,1.35f};customer.moving=true;break;}
            }
            if(customer.vehicleId<0){
                if(moveCharacter(customer,kCustomerSpeed,dt)&&customer.pedestrian){customer.pedestrianLeg=3;customer.target={map::entrance.x,25.15f};customer.moving=true;}
                break;
            }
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
                        parkingDialogTimer_=kParkingDialog;parkingDialogFee_=customer.parkingFee;
                    }
                }else if(moveCharacter(customer,kCustomerSpeed,dt)&&parkingClerk_==-1&&valetPhase_==0){
                    parkingClerk_=customer.id;customer.target={map::pay.x,map::pay.z};
                }
            }else if(customer.parkingWait>0){
                customer.parkingWait-=dt;
                if(customer.parkingWait<=0){
                    if (!customer.leavingAngry) {++parkingPaid_;economy_.paidParking(wallet_,customer.parkingFee);}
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
    updateKitchen();
    updateStaff(dt);

    // Release ownership only after the vehicle actually leaves the road.
    for(const auto& c:characters_)if(c.state==CustomerState::RidingOut&&c.driveStage==4)
        vehicles_.erase(std::remove_if(vehicles_.begin(),vehicles_.end(),[&](const Vehicle& v){return v.id==c.vehicleId;}),vehicles_.end());
    characters_.erase(std::remove_if(characters_.begin()+1,characters_.end(),[](const Character& c){
        return (c.state==CustomerState::RidingOut&&c.driveStage==4)||
            (c.state==CustomerState::Leaving&&c.vehicleId<0&&c.pedestrianLeg==0&&!c.pedestrian&&!c.moving&&glm::length(c.position-c.target)<=kArriveRadius);
    }),characters_.end());
    if (!closing()) processParkingQueue();
    else if (characters_.size() == 1 && vehicles_.empty() && dirtyTables() == 0) {
        result_ = reputation_ > 0 && coins_ >= coinTarget_ ? ShiftResult::Won : ShiftResult::Lost;
        setToast(result_ == ShiftResult::Won ? "SHIFT BERHASIL!" : "SHIFT GAGAL!",4.f);
    } else if (closingLeft_ <= 0.f) {
        // Fail-safe only: a broken route must not trap the player forever.
        characters_.erase(characters_.begin()+1,characters_.end());
        vehicles_.clear(); parkingQueue_.clear();
        for (auto& table : tables_) { table.guestId=-1; table.dirty=Tableware::None; }
        cleaningTable_=-1;
        parkingClerk_=activeDriver_=servingCustomer_=cookingId_=-1;resetValet();
        result_=closingResult_;
        setToast("PENUTUPAN: BATAS WAKTU JALUR",4.f);
    }
}

void World::beginClosing(ShiftResult result) {
    if (closing()) return;
    closingResult_=result; closingLeft_=90.f;
    servingCustomer_=-1;
    deliveryQueue_.clear(); shiftPanel_=shift_ui::Panel::None;
    setToast("WARUNG TUTUP - PELANGGAN PULANG",4.f);
}

void World::startServe(const Character& customer) {
    autoService_=false;
    servingCustomer_ = customer.id;

    Character& staff = characters_.front();
    staff.target = serviceSpot(tables_[customer.seat]);
    staff.moving = true;
}

void World::finishServe() {
    Character* customer = findCharacter(servingCustomer_);
    if (customer != nullptr) {
        customer->state = CustomerState::Eating;
        const int style = static_cast<int>(customer->npcStyle);
        const auto& trait = progression::trait(style);
        customer->mealTip = progression::tip(trait, customer->patience, isRegular(*customer),
            static_cast<unsigned>(customer->id) + static_cast<unsigned>(day_) * 4099u);
        if (customer->mealTip && progress_.level() >= 4) ++customer->mealTip;
        customer->satisfiedWithService = customer->patience >= trait.patience * .40f;
        customer->autoDelivered = autoService_;
        customer->eatLeft = trait.eat;
    }
    servingCustomer_ = -1;
}

void World::takeOrder(Character& customer) {
    const int dish = economy_.choose(static_cast<int>(customer.dish));
    if (!economy_.consume(dish)) {
        ++economy_.today.stockLost;
        beginLeaving(customer, true);
        setToast("MENU HABIS - PELANGGAN PULANG", 2.f);
        return;
    }
    customer.dish = static_cast<Dish>(dish);
    customer.kitchenTicket = nextKitchenTicket_++;
    customer.patience = progression::trait(static_cast<int>(customer.npcStyle)).patience +
                        (isRegular(customer) ? progress_.regularBonus() : 0.f);
    customer.cookLeft = dishCook(customer.dish);
    customer.cookStarted = false;
    customer.orderTaken = true;
    customer.state = CustomerState::Seated;
}

void World::settleBill(Character& customer) {
    const int price = dishPrice(customer.dish);
    const int tip = customer.mealTip + (customer.specialRequest && customer.satisfiedWithService ? 2 : 0);
    coins_ += price;
    economy_.sold(price, wallet_);
    economy_.today.food += tip;
    todayTips_ += tip;
    wallet_ = std::min(economy::maxMoney, wallet_ + tip);
    if (customer.autoDelivered) {
        economy_.today.overhead += 2;
        wallet_ = std::max(0, wallet_ - 2);
    }
    const int oldLevel = progress_.level();
    progress_.servedGuest(static_cast<int>(customer.npcStyle), customer.satisfiedWithService);
    economy_.specialUnlocked = progress_.special();
    ++served_;
    ++combo_;
    bestCombo_ = std::max(bestCombo_, combo_);
    comboTimer_ = 9.0f;
    const std::string comboText = combo_ >= 3 ? " | COMBO X" + std::to_string(combo_) : "";
    setToast(progress_.level() > oldLevel ? "LEVEL USAHA NAIK!" :
             "BAYAR +" + std::to_string(price) + " K" + (tip ? " | TIP +" + std::to_string(tip) : "") +
             (customer.specialRequest ? " | REQUEST BERES" : "") + comboText, 2.f);
    beginLeaving(customer, false);
}

int World::dirtyTables() const {
    return static_cast<int>(std::count_if(tables_.begin(), tables_.end(), [](const Table& table) {
        return table.dirty != Tableware::None;
    }));
}

bool World::deliveryQueued(int customerId) const {
    return servingCustomer_ == customerId ||
           std::find(deliveryQueue_.begin(), deliveryQueue_.end(), customerId) != deliveryQueue_.end();
}

void World::updateStaff(float dt) {
    Character& staff = characters_.front();
    if (servingCustomer_ >= 0) {
        const Character* customer = findCharacter(servingCustomer_);
        if (customer && customer->state == CustomerState::OrderReady) {
            if (moveCharacter(staff, kStaffSpeed, dt)) finishServe();
            return;
        }
        servingCustomer_ = -1;
    }

    if (cleaningTable_ >= 0) {
        Table& table = tables_[cleaningTable_];
        if (moveCharacter(staff, kStaffSpeed, dt)) {
            faceHeading(staff, table.position - staff.position);
            cleaningLeft_ = std::max(0.f, cleaningLeft_ - dt * (progress_.cleanerStaff ? 1.8f : 1.0f));
            if (cleaningLeft_ == 0.f) {
                table.dirty = Tableware::None;
                cleaningTable_ = -1;
            }
        }
        return;
    }

    // Finish the active job first. A dirty table takes priority over new trips.
    for (int i = 0; i < static_cast<int>(tables_.size()); ++i) {
        if (tables_[i].dirty != Tableware::None &&
            (cleaningTable_ < 0 || tables_[i].dirtiedAt < tables_[cleaningTable_].dirtiedAt))
            cleaningTable_ = i;
    }
    if (cleaningTable_ >= 0) {
        staff.target = serviceSpot(tables_[cleaningTable_]);
        staff.moving = true;
        cleaningLeft_ = kCleanSeconds;
        return;
    }

    while (!deliveryQueue_.empty()) {
        const auto* customer = findCharacter(deliveryQueue_.front());
        deliveryQueue_.pop_front();
        if (customer && customer->state == CustomerState::OrderReady) {
            startServe(*customer);
            return;
        }
    }
    if (!closing() && progress_.autoServe) {
        const Character* selected = nullptr;
        for (const auto& customer : characters_) {
            if (!customer.player && customer.state == CustomerState::OrderReady &&
                (!selected || customer.patience < selected->patience)) selected = &customer;
        }
        if (selected) {
            startServe(*selected);
            autoService_ = true;
            return;
        }
    }

    staff.target = staffHome_;
    moveCharacter(staff, kStaffSpeed, dt);
}

void World::beginLeaving(Character& customer, bool angry) {
    if(angry&&!closing())progress_.lostGuest(static_cast<int>(customer.npcStyle));
    if(cookingId_==customer.id)cookingId_=-1;
    // If a guest leaves before valet allocation, return their vehicle from staging.
    if(customer.queuedVehicle){
        for(int i=0;i<parkingWaiting();++i){const auto* q=parkingQueue_.at(i);if(!q||q->id!=customer.id)continue;
            Character ticket;if(!parkingQueue_.popAt(i,ticket))break;
            customer.slot=-1;customer.vehicleId=customer.id;customer.vehicleSpot={parking::queueX(ticket.queueIndex),parking::queueZ};
            Vehicle v;v.id=customer.id;v.slot=-1;v.queueIndex=ticket.queueIndex;v.car=customer.car;v.position=customer.vehicleSpot;v.state=VehicleState::Parked;vehicles_.push_back(v);break;
        }
        customer.queuedVehicle=false;
    }

    if (customer.seat >= 0 &&
        customer.seat < static_cast<int>(tables_.size())) {
        Table& table = tables_[static_cast<std::size_t>(customer.seat)];
        if (table.guestId == customer.id) {
            table.guestId = -1;
            if (!angry && customer.state == CustomerState::PayingBill) {
                table.dirty = isDrink(customer.dish) ? Tableware::Cup : Tableware::Plate;
                table.dirtiedAt = elapsed_;
            }
        }
    }
    customer.seat = -1;customer.waitingPoint=-1;
    customer.leavingAngry = angry;
    customer.state = CustomerState::Leaving;
    customer.parkingVisit = false;
    customer.parkingWait = 0.0f;
    // Waiting points: x=14.5,13.4,12.3,11.2; all on the pedestrian plaza.
    customer.target = customer.vehicleId>=0 ? glm::vec2{map::pay.x-1.1f*float(customer.slot+1),map::pay.z} : entrance_;
    customer.moving = true;
}

// Walk outside the buildable grid on a sidewalk, then use ordinary A* inside.
float World::pedestrianEdge(int side) const {
    float x=side<0?-4.f:28.f;
    for(int i=0;i<28;++i,x+=side*2.f){
        auto p=camera_.project(tileToWorld({x,25.15f},1.2f),aspect());
        if(p.x< -95.f||p.x>kVirtualWidth+95.f||p.y< -95.f||p.y>kVirtualHeight+95.f)return x;
    }
    return x;
}
glm::vec2 World::waitingPoint(int i) const {return {10.4f+1.15f*float(i),18.15f};}
int World::freeWaitingPoint() const {
    bool used[3]={false,false,false};
    for(const auto& c:characters_)if(c.state==CustomerState::WaitingTable&&c.waitingPoint>=0&&c.waitingPoint<3)used[c.waitingPoint]=true;
    for(int i=0;i<3;++i)if(!used[i])return i;
    return -1;
}
void World::startPedestrian(Character& c){
    c.pedestrian=true;c.pedestrianSide=(c.id%2)?-1:1;c.pedestrianLeg=1;
    c.seat=-1;c.state=CustomerState::WalkingIn;
    c.position={pedestrianEdge(c.pedestrianSide),25.15f};
    c.target={map::entrance.x,25.15f};c.route.clear();c.moving=true;
}
void World::updatePedestrian(Character& c,float dt){
    auto delta=c.target-c.position;float distance=glm::length(delta);
    float step=std::min(distance,(c.pedestrianLeg==1||c.pedestrianLeg==4?4.f:3.f)*dt);
    if(distance>.001f){c.position+=delta/distance*step;faceHeading(c,delta);c.walkPhase+=step*5.5f;}
    c.moving=true;if(distance>step+.001f)return;c.position=c.target;
    switch(c.pedestrianLeg){
    case 1:c.pedestrianLeg=2;c.target=entrance_;break;
    case 2:{
        c.pedestrianLeg=0;c.route.clear();
        if(closing()){beginLeaving(c,true);break;}
        int seat=freeTable();
        if(seat>=0){c.seat=seat;tables_[seat].guestId=c.id;c.state=CustomerState::WalkingIn;c.target=tableSpot(tables_[seat].position);}
        else {int point=freeWaitingPoint();if(point<0){++lostCustomers_;beginLeaving(c,true);break;}
            c.waitingPoint=point;c.state=CustomerState::WaitingTable;c.target=waitingPoint(point);c.patience=35.f;}
        break;
    }
    case 3:c.pedestrianLeg=4;c.target={pedestrianEdge(c.pedestrianSide),25.15f};break;
    case 4:c.pedestrianLeg=0;c.pedestrian=false;c.moving=false;break;
    default:c.pedestrianLeg=0;break;
    }
}

void World::spawnCustomer() {
    const int seat = freeTable();

    Character customer;
    customer.id = nextId_++;
    customer.variant = 3;
    // Deterministic visual selection from unique id; no additional calls
    // to the simulation RNG (keeps the existing gameplay RNG sequence).
    const unsigned roll=progression::hash(static_cast<unsigned>(customer.id)+static_cast<unsigned>(day_)*4099u);
    unsigned visualRoll=(static_cast<unsigned>(customer.id)*2654435761u)>>27;
    if(visualRoll<2&&currentEvent()!=progression::Event::Haunted&&roll%4!=0)visualRoll=2+roll%30;
    if(currentEvent()==progression::Event::Haunted&&roll%3==0)visualRoll=roll%2;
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
    customer.target = seat>=0?tableSpot(tables_[static_cast<std::size_t>(seat)].position):entrance_;
    customer.state = CustomerState::WalkingIn;
    customer.seat = seat;
    customer.moving = true;
    customer.patience = kPatience;
    customer.heading = -2.35f;
    const auto& trait=progression::trait(static_cast<int>(customer.npcStyle));
    customer.patience=trait.patience+(isRegular(customer)?progress_.regularBonus():0.f);
    customer.mood = customer.patience >= 30.f ? CustomerMood::Happy :
                    customer.patience <= 24.f ? CustomerMood::Impatient : CustomerMood::Calm;
    customer.specialRequest = roll % 9u == 0u;
    int preferred=roll%5!=0?trait.dish:static_cast<int>(roll%4);
    if (customer.specialRequest) preferred = 3;
    if(currentEvent()==progression::Event::Rain&&roll%2==0)preferred=3;
    if(progress_.special()&&preferred==3&&roll%3==0)preferred=4;
    int available=economy_.choose(preferred);if(available<0)return;customer.dish=static_cast<Dish>(available);
    const bool ghost=customer.npcStyle==NpcStyle::Pocong||customer.npcStyle==NpcStyle::Kuntilanak;
    const bool motor=!ghost&&(customer.npcStyle==NpcStyle::AnakMotor||customer.npcStyle==NpcStyle::Ojol||visualRoll%3!=0);
    if(motor){
        customer.car=layout_.moreParking&&visualRoll%5u==0u&&customer.npcStyle!=NpcStyle::AnakMotor&&customer.npcStyle!=NpcStyle::Ojol;
        customer.parkingFee=parkingRate(customer.car);
        if(parking::refuses(customer.parkingFee,customer.car,static_cast<unsigned>(customer.id))){++parkingLost_;setToast("TARIF MAHAL - PELANGGAN BATAL",2.f);return;}
        const int bay=freeParkingSlot(customer.car);
        bool older=false;
        for(int i=0;i<parkingWaiting();++i){const auto* q=parkingQueue_.at(i);if(q&&q->car==customer.car)older=true;}
        bool roadBusy=activeDriver_!=-1;
        for(const auto& c:characters_)if(c.state==CustomerState::RidingIn||c.state==CustomerState::RidingOut)roadBusy=true;
        // Reserve the bay immediately; the driver waits on the road only if the shared lane is busy.
        if(bay>=0&&!older){
            customer.seat=-1;customer.slot=bay;customer.vehicleId=customer.id;
            customer.vehicleSpot={map::slots[bay].x,map::slots[bay].z};
            customer.state=CustomerState::RidingIn;customer.driveStage=0;
            int incoming=0;for(const auto& c:characters_)if(c.state==CustomerState::RidingIn&&c.id!=activeDriver_)++incoming;
            customer.position={roadBusy?26.5f+3.5f*incoming:23.5f,21.5f};
            Vehicle v;v.id=customer.id;v.slot=bay;v.car=customer.car;v.position=customer.position;
            vehicles_.push_back(v);if(!roadBusy)activeDriver_=customer.id;characters_.push_back(customer);return;
        }
        if(bay<0&&!allowParkingQueue_){++parkingLost_;setToast("PARKIR PENUH - PELANGGAN BATAL",1.8f);return;}
        // Handoff only the vehicle. Its owner continues directly to the dining area.
        bool occupied[3]={false,false,false};
        if(valetQueueIndex_>=0&&valetQueueIndex_<3)occupied[valetQueueIndex_]=true;
        for(const auto& v:vehicles_)if(v.queueIndex>=0&&v.queueIndex<3)occupied[v.queueIndex]=true;
        for(int i=0;i<parkingWaiting();++i){int q=queuedSpot(i);if(q>=0&&q<3)occupied[q]=true;}
        for(int i=0;i<3;++i)if(!occupied[i]){customer.queueIndex=i;break;}
        if(customer.queueIndex<0||!parkingQueue_.push(customer)){++parkingLost_;setToast("AREA TITIP KENDARAAN PENUH",2.f);return;}
        customer.queuedVehicle=true;
        setToast("KENDARAAN DITITIP - TAMU MASUK",1.5f);
    }
    if(!motor){startPedestrian(customer);characters_.push_back(customer);return;}
    if(seat<0){
        int waiting=0;for(const auto& c:characters_)waiting+=c.state==CustomerState::WaitingTable&&c.vehicleId<0;
        if(waiting>=2&&!customer.queuedVehicle)return;
        customer.state=CustomerState::WaitingTable;customer.seat=-1;
        customer.position=entrance_;customer.waitingPoint=freeWaitingPoint();customer.target=customer.waitingPoint>=0?waitingPoint(customer.waitingPoint):entrance_+glm::vec2{-1.2f*float(std::min(waiting,2)+1),-2.f};
    }
    characters_.push_back(customer);
    if(seat>=0)tables_[static_cast<std::size_t>(seat)].guestId=customer.id;
    if(customer.queuedVehicle)processParkingQueue();
}

int World::freeParkingSlot(bool car) const {
    std::array<bool,4> used{};for(const auto& v:vehicles_)if(v.slot>=0&&v.slot<4)used[v.slot]=true;
    return parking::freeSlot(used,car,layout_.moreParking);
}

void World::cycleParkingRate(bool car){
    if(!buildActive_||supplierOpen_)return;
    int& rate=car?economy_.carRate:economy_.motorRate;const int old=rate;
    rate=parking::nextRate(rate,car);
    if(!saveBusiness()){rate=old;buildMessage_="GAGAL SIMPAN TARIF";return;}
    buildMessage_=std::string("TARIF ")+(car?"MOBIL ":"MOTOR ")+std::to_string(rate)+" K - TERSIMPAN";
}

void World::toggleParkingPolicy(){
    if(result_!=ShiftResult::Playing || closing()) return;
    allowParkingQueue_=!allowParkingQueue_;
    setToast(allowParkingQueue_?"PARKIR: IZINKAN ANTRE":"PARKIR: TOLAK JIKA PENUH",1.6f);
}

void World::processParkingQueue(){
    if(parkingQueue_.empty()||result_!=ShiftResult::Playing||closing()||activeDriver_!=-1||valetPhase_!=0||parkingClerk_!=-1)return;
    for(const auto& c:characters_)if(c.state==CustomerState::RidingOut||c.state==CustomerState::RidingIn)return;
    int index=-1,slot=-1;
    for(int i=0;i<parkingWaiting();++i){const auto* q=parkingQueue_.at(i);if(!q)continue;int candidate=freeParkingSlot(q->car);if(candidate>=0){index=i;slot=candidate;break;}}
    if(index<0)return;
    Character ticket;if(!parkingQueue_.popAt(index,ticket))return;
    auto* c=findCharacter(ticket.id);if(!c)return;
    c->queuedVehicle=false;c->slot=slot;c->vehicleId=c->id;c->vehicleSpot={map::slots[slot].x,map::slots[slot].z};
    const glm::vec2 staging{parking::queueX(ticket.queueIndex),parking::queueZ};
    Vehicle v;v.id=c->id;v.slot=slot;v.position=staging;v.car=c->car;vehicles_.push_back(v);
    valetCustomer_=activeDriver_=c->id;valetQueueIndex_=ticket.queueIndex;valetPhase_=1;valetStage_=0;
    valetWorker_.target=staging+glm::vec2{0,1.35f};valetWorker_.moving=true;
}

void World::resetValet(){
    valetPhase_=valetStage_=0;valetCustomer_=valetQueueIndex_=-1;
    valetWorker_=Character{};valetWorker_.position=valetWorker_.target=parkingAttendant_;
}

void World::updateValet(float dt){
    if(valetPhase_==0)return;
    if(valetPhase_==3){
        if(moveCharacter(valetWorker_,3.6f*progress_.valetRate(),dt)){resetValet();}
        return;
    }
    auto* c=findCharacter(valetCustomer_);auto* v=c?findVehicle(c->vehicleId):nullptr;
    if(!c||!v){if(activeDriver_==valetCustomer_)activeDriver_=-1;resetValet();return;}
    if(valetPhase_==1){
        if(moveCharacter(valetWorker_,3.6f*progress_.valetRate(),dt)){
            valetPhase_=2;valetStage_=0;valetWorker_.position=v->position;
        }
        return;
    }
    const glm::vec2 slot=c->vehicleSpot;
    // Pull forward out of the staging row, then use the shared side lane.
    const glm::vec2 waypoints[]={{v->position.x,20.75f},{22.1f,20.75f},{22.1f,slot.y+2.7f},{slot.x,slot.y+2.7f},slot};
    const auto target=waypoints[valetStage_];auto delta=target-v->position;
    float len=glm::length(delta),step=std::min(len,4.f*progress_.valetRate()*dt);
    if(len>.001f){v->heading=std::atan2(delta.x,delta.y);v->position+=delta/len*step;}
    valetWorker_.position=v->position;valetWorker_.heading=v->heading;
    if(len<=step+.001f){
        v->position=target;valetWorker_.position=target;
        if(++valetStage_==5){
            v->state=VehicleState::Parked;activeDriver_=-1;valetQueueIndex_=-1;
            // Valet completion must not change the owner's dining state or position.
            valetPhase_=3;valetWorker_.position=slot+glm::vec2{0,1.35f};
            valetWorker_.target=parkingAttendant_;valetWorker_.moving=true;
        }
    }
}

void World::updateKitchen(){
    cookingId_=-1;
    int running=0;
    for(const auto& c:characters_)if(!c.player&&c.state==CustomerState::Seated&&c.cookStarted){++running;if(cookingId_<0)cookingId_=c.id;}
    if(closing())return;
    while (running < progress_.stoves()) {
        Character* next = nullptr;
        for (auto& customer : characters_) {
            if (!customer.player && customer.state == CustomerState::Seated && !customer.cookStarted &&
                (!next || customer.kitchenTicket < next->kitchenTicket)) next = &customer;
        }
        if (!next) break;
        next->cookStarted = true;
        if (cookingId_ < 0) cookingId_ = next->id;
        ++running;
    }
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
    const glm::vec2 stagingOut[]={{slot.x,20.75f},{22.1f,20.75f},{22.1f,21.5f},{23.5f,21.5f}};
    const auto target=leaving?(c.slot<0?stagingOut[c.driveStage]:pointsOut[c.driveStage]):pointsIn[c.driveStage];
    auto d=target-v->position;float len=glm::length(d), step=std::min(len,4.f*dt);
    if(len>.001f){v->heading=std::atan2(d.x,d.y);v->position+=d/len*step;}
    c.position=v->position;c.heading=v->heading;c.moving=true;
    if(len<=step+.001f){v->position=target;c.position=target;if(++c.driveStage==4){
        activeDriver_=-1;
        if(leaving){c.moving=false;v->state=VehicleState::DrivingOut;}
        else {v->state=VehicleState::Parked;c.position=slot+glm::vec2{0,1.3f};c.patience=35.f;
            const int seat=freeTable();if(seat>=0&&!closing()){c.seat=seat;tables_[seat].guestId=c.id;c.state=CustomerState::WalkingIn;c.target=tableSpot(tables_[seat].position);}
            else {c.state=CustomerState::WaitingTable;c.waitingPoint=freeWaitingPoint();c.target=c.waitingPoint>=0?waitingPoint(c.waitingPoint):glm::vec2{map::pay.x-1.1f*float(c.slot+1),17.8f};}c.moving=true;}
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
        if (tables_[i].guestId < 0 && tables_[i].dirty == Tableware::None)
            return static_cast<int>(i);
    }
    return -1;
}

float World::nextSpawnDelay() {
    return std::uniform_real_distribution<float>(6.0f, 9.0f)(rng_);
}

void World::setToast(const std::string& message, float seconds) {
    toast_ = message;
    toastTimer_ = seconds;
    if (message.find("GAGAL") != std::string::npos || message.find("HABIS") != std::string::npos ||
        message.find("PULANG") != std::string::npos || message.find("SALDO") != std::string::npos)
        feedback::warning();
    else if (message.find("SIAP") != std::string::npos || message.find("BAYAR") != std::string::npos ||
             message.find("BERHASIL") != std::string::npos || message.find("NAIK") != std::string::npos)
        feedback::success();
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

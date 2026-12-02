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

namespace {
bool ghostGuest(const Character& c){return c.npcStyle==NpcStyle::Pocong||c.npcStyle==NpcStyle::Kuntilanak;}
}
void World::manageDukun(){
    if(!buildActive_||!hiringOpen_)return;
    const auto old=progress_;const int cash=wallet_;
    bool ok=progress_.dukun?progress_.healDukun(wallet_):progress_.buyDukun(wallet_);
    if(!ok){buildMessage_=progress_.dukunReady()?"DUKUN SIAP LEMBUR":"SALDO TIDAK CUKUP";return;}
    if(!saveBusiness()){progress_=old;wallet_=cash;buildMessage_="GAGAL SIMPAN - BATAL";return;}
    buildMessage_=old.dukun?"DUKUN SEMBUH":"DUKUN DIREKRUT";
}
void World::startDukun(){
    if(!progress_.dukunReady()||dukunOnDuty_)return;
    dukunOnDuty_=true;dukunActor_=Character{};dukunActor_.id=nextId_++;
    dukunActor_.npcStyle=NpcStyle::BapakTetangga;dukunActor_.state=CustomerState::WalkingIn;
    dukunActor_.position=dukunActor_.target=entrance_;
    dukunTarget_=-1;dukunPatrol_=0;dukunDuelLeft_=0;
}
void World::updateDukun(float dt){
    if(!dukunActive())return;
    auto& w=dukunActor_;
    auto eligible=[&](const Character& c){return !c.player&&ghostGuest(c)&&!c.dukunChallenged&&c.state!=CustomerState::Leaving&&c.pedestrianLeg==0;};
    Character* target=findCharacter(dukunTarget_);
    if(!target||!eligible(*target)){
        target=nullptr;dukunTarget_=-1;dukunDuelLeft_=0;
        float best=1e9f;
        for(auto& c:characters_)if(eligible(c)){float d=glm::length(c.position-w.position);if(d<best){best=d;target=&c;}}
        if(target)dukunTarget_=target->id;
    }
    if(!target){
        const glm::vec2 points[]={{7.f,15.6f},{10.4f,18.15f},{13.7f,19.f},{7.1f,9.3f}};
        w.target=points[dukunPatrol_%4];if(moveCharacter(w,3.5f,dt)||!w.moving)dukunPatrol_=(dukunPatrol_+1)%4;
        return;
    }
    const auto blocks=layout_.obstacles();const auto p=w.position,t=target->position;
    if(glm::length(t-p)>1.35f||!map::segmentClear({p.x,p.y},{t.x,t.y},blocks)){
        dukunDuelLeft_=0;w.target=t;moveCharacter(w,5.4f,dt);return;
    }
    w.moving=false;faceHeading(w,t-p);w.target=w.position;w.route.clear();
    if(dukunDuelLeft_<=0)dukunDuelLeft_=2.2f;
    dukunDuelLeft_=std::max(0.f,dukunDuelLeft_-dt);
    if(dukunDuelLeft_>0)return;
    target->dukunChallenged=true;
    const unsigned roll=progression::hash(unsigned(day_)*571u+unsigned(target->id)*8191u);
    progress_.dukunDuel(progression::hash(roll+7837u));
    if(night::dukunWins(roll)){
        const auto* o=orders_.find(target->serviceOrder);
        const bool ate=o&&(o->stage==service::Stage::Eating||o->stage==service::Stage::Billing);
        orders_.abandonUnpaid(target->serviceOrder);
        if(ate)markTableDirty(*target);
        beginLeaving(*target,true);++ghostsBanished_;
        setToast("DUKUN MENGUSIR HANTU",3.f);
    }else setToast("HANTU LOLOS DARI DUKUN",3.f);
    if(progress_.dukunInjured)setToast("DUKUN CEDERA - OBATI BESOK 20 K",4.f);
    eventNotice_=4.f;dukunTarget_=-1;
}

void World::chooseClosing(bool extend){
    if(!closingDecision())return;
    if(extend&&reputation_>0&&night_.extend()){
        overtimeBase_=coins_;timeLeft_=night::duration;spawnTimer_=3.f;
        startDukun();
        eventNotice_=4.f;setToast("LEMBUR DIMULAI",4.f);
    }else beginClosing(coins_>=coinTarget_?ShiftResult::Won:ShiftResult::Lost);
}
void World::updateFear(){
    if(!overtime())return;
    // Once per ghost, when it actually reaches the cashier queue. No repeated frame rolls.
    for(auto& g:characters_){
        if(g.player||!ghostGuest(g)||g.fearPulse||g.state!=CustomerState::CashierQueue||g.pedestrianLeg!=0||glm::length(g.position-g.target)>.35f)continue;
        g.fearPulse=true;int fled=0;
        for(auto& c:characters_){
            if(c.player||ghostGuest(c)||c.id==g.id||c.pedestrianLeg!=0)continue;
            const auto* o=orders_.find(c.serviceOrder);
            if(!o||service::terminal(o->stage))continue;
            if(c.state!=CustomerState::CashierQueue&&c.state!=CustomerState::WalkingIn&&c.state!=CustomerState::Seated&&c.state!=CustomerState::OrderReady&&c.state!=CustomerState::Eating&&c.state!=CustomerState::PayingBill)continue;
            if(!night::scared(progression::hash(static_cast<unsigned>(g.id)*65537u+static_cast<unsigned>(c.id)),glm::length(c.position-g.position)))continue;
            const bool ate=o->stage==service::Stage::Eating||o->stage==service::Stage::Billing;
            if(!orders_.abandonUnpaid(c.serviceOrder))continue;
            if(ate)markTableDirty(c);
            ++fled;++frightenedLost_;++lostCustomers_;c.scaredUntil=elapsed_+3.5f;beginLeaving(c,true);
            if(fled>=2)break;
        }
        if(fled){reputation_=std::max(0,reputation_-1);setToast("PELANGGAN TAKUT - "+std::to_string(fled)+" KABUR",4.f);eventNotice_=4.f;
            if(reputation_==0){beginClosing(ShiftResult::Lost);return;}}
        else {setToast("TAMU GAIB DATANG",3.f);eventNotice_=4.f;}
    }
}

World::World() { restart(); }

void World::restart() {
    parkingSpeech_={};
    buildActive_=false; supplierOpen_=false; managementOpen_=false;autoService_=false;takingOrder_=returningOrder_=false;todayTips_=0; ++day_; ++layoutRevision_; elapsed_=0; animationTime_=0;
    if(economy_.today.day!=0&&economy_.today.day!=day_)economy_=economy_.checkpoint(true);
    economy_.startDay(day_);economy_.specialUnlocked=progress_.special();coinTarget_=progress_.target();
    characters_.clear(); tables_.clear(); props_.clear(); vehicles_.clear();
    parkingQueue_.clear(); parkingClerk_=-1; parkingPaid_=0; cookingId_=-1; resetValet();
    closingResult_=ShiftResult::Playing; closingLeft_=0.f;
    result_=ShiftResult::Playing; timeLeft_=shiftLength_; coins_=0; reputation_=kMaxReputation;
    combo_=0; comboTimer_=0.0f;
    served_=lostCustomers_=parkingLost_=0; activeDriver_=-1; spawnTimer_=1.5f; hoveredCustomer_=servingCustomer_=-1;
    lossReasons_={}; openingBalance_=closingBalance_=wallet_; wages_=cleanedTables_=servedParties_=0; partySpawned_=false; tutorialGuest_=-1;
    deliveryQueue_.clear(); cleaningTable_=-1; cleaningLeft_=0.f;
    orders_=service::OrderBook{};cashierQueue_.clear();cashierTimeoutNotice_=0.f;
    cashierLine_=service_ui::cashierLine(layout_.obstacles());
    employeeActive_.fill(false);employeesStarted_=false;
    serviceModal_=0;dialogGuest_=-1;hiringOpen_=false;manualAxis_={0,0};manualSprint_=false;cleanWorker_=-1;selectedSlot_=0;
    night_={};frightenedLost_=ghostServed_=ghostArrivals_=overtimeBase_=0;lastEvent_=progression::Event::None;eventNotice_=0;
    powerRestoredNotice_=0.f;
    dukunOnDuty_=false;dukunTarget_=-1;dukunPatrol_=ghostsBanished_=0;dukunDuelLeft_=0.f;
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
    camera_.viewport=ui_layout::buildMap;
    // V2.1: frame occupied dining/parking space, not empty corners of the plot.
    const float diningBack=layout_.moreDining?3.f:8.f;
    const float parkingBack=layout_.moreParking?3.f:9.f;
    const float back=std::min(diningBack,parkingBack);
    camera_.target=tileToWorld({12.5f,(back+19.f)*.5f},0.f);
    const glm::vec3 direction=glm::normalize(glm::vec3{8.f,26.f,13.f});
    // Refit after an expansion. Keep projection/picking in the same V2 viewport.
    for(float distance=24.f;distance<=75.f;distance+=1.f){
        camera_.eye=camera_.target+direction*distance;
        bool fits=true;
        const auto r=camera_.viewport;
        auto include=[&](float x0,float z0,float x1,float z1,float height){
            for(float x:{x0,x1})for(float z:{z0,z1})for(float h:{0.f,height}){
                const auto p=camera_.project(tileToWorld({x,z},h),aspect());
                if(!std::isfinite(p.x)||!std::isfinite(p.y)||p.x<r.x+24||p.x>r.right-24||p.y<r.y+24||p.y>r.bottom-24)fits=false;
            }
        };
        include(2.f,diningBack,12.5f,16.5f,3.5f); // dining and roof
        include(15.f,parkingBack,23.f,17.f,.8f); // parking surface
        include(15.2f,15.2f,16.8f,16.6f,2.8f); // parking booth
        include(10.f,16.5f,16.5f,19.f,0.f); // customer waiting area
        if(fits)break;
    }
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
    cashierLine_=service_ui::cashierLine(layout_.obstacles());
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
    if(clicked&&build_ui::button(x,y,build_ui::managementY)){
        managementOpen_=true;buildSelection_=-1;previewShown_=dragging_=false;buildMessage_="PILIH UPGRADE USAHA";return;
    }
    if(clicked&&build_ui::button(x,y,build_ui::supplierY)){openSupplier();return;}
    if(clicked&&build_ui::button(x,y,build_ui::motorY)){cycleParkingRate(false);return;}
    if(clicked&&build_ui::button(x,y,build_ui::carY)){cycleParkingRate(true);return;}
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
    if(!hiringOpen_&&inside(x,y,930,604,1100,650)){closeSupplier();return;}
    if(hiringOpen_){
        if(service_ui::hireBack.contains(x,y)){hiringOpen_=false;return;}
        for(int i=0;i<3;++i)if(service_ui::hireButton(i).contains(x,y)){hire(i);return;}
        if(service_ui::hireButton(3).contains(x,y)){manageDukun();return;}
        return;
    }
    if(inside(x,y,760,530,1100,574)){hiringOpen_=true;return;}
    for(int i=0;i<4;++i){float row=154+i*88.f;if(!inside(x,y,805,row,1100,row+58))continue;if(i==2){hiringOpen_=true;return;}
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


void World::handleInput(Input& input){
    const auto mouse=input.mouseVirtual();const bool e=input.consumeInteract(),q=input.consumeReturn();
    const bool click=input.consumeClick();const int slot=input.consumeSlot();
    manualAxis_={0,0};manualSprint_=false;hoveredCustomer_=hoveredTable_=-1;hoverValid_=hoverBlocked_=false;
    const auto at=[&](ui_layout::Rect r){return r.contains(mouse.x,mouse.y);};
    if(result_!=ShiftResult::Playing){if(click){if(at({380,465,900,492}))expand(true);else if(at({380,495,900,522}))expand(false);else if(at({480,535,800,570}))restart();}return;}
    if(closingDecision()){
        if(click&&at({350,404,625,468}))chooseClosing(false);
        else if(click&&at({655,404,930,468}))chooseClosing(true);
        return;
    }
    if(serviceModal_==1){
        if(q){serviceModal_=0;dialogGuest_=-1;return;}
        if(click&&at(service_ui::reject)){rejectCashier();return;}
        if(e||(click&&at(service_ui::accept)))acceptCashier();
        return;
    }
    if(serviceModal_==2){
        if(q||e||(click&&at(service_ui::close))){serviceModal_=0;return;}
        if(click&&at(service_ui::pickup)){serviceModal_=0;if(readyCount()>0)setToast("AMBIL DI MEJA SAJI - E");return;}
        if(click)for(int i=0;i<economy_.menuCount();++i)if(at(service_ui::cookRow(i))){startDish(i);return;}
        return;
    }
    using namespace shift_ui;
    if(slot>=0&&slot<4)selectedSlot_=slot;
    if(click)for(int i=0;i<4;++i)if(at(hotbarSlot(i))){selectedSlot_=i;break;}
    if(click&&shift_ui::blocks(mouse.x,mouse.y,shiftPanel_,dirtyTables()>0,kitchenActive())){
        Panel selected=Panel::None;if(at(kitchen))selected=Panel::Kitchen;else if(at(parkingTab))selected=Panel::Parking;else if(at(shift))selected=Panel::Shift;
        if(selected!=Panel::None)shiftPanel_=shiftPanel_==selected?Panel::None:selected;
        else if(at(dismiss))shiftPanel_=Panel::None;
        else if(shiftPanel_==Panel::Parking&&at(parkingPolicy))toggleParkingPolicy();
    }
    if(e){interact();return;}
    if(q&&!characters_.empty()){
        auto& p=characters_.front();int id=playerCarry();
        if(id>=0&&interactionTarget().action==service_ui::Action::Return){orders_.putBack(id,p.id);setToast("MAKANAN KEMBALI KE SAJI");}
    }
    auto a=input.moveAxis();manualAxis_={a.x,a.y};manualSprint_=input.sprint();
}
void World::handleServeClick(const glm::vec2& tilePoint){(void)tilePoint;}

void World::startTutorial() {
    if(day_!=1 || elapsed_>0.f || tutorialGuest_>=0) return;
    const int dish=economy_.choose(static_cast<int>(Dish::Kopi));
    if(dish<0) return;
    Character guest;
    guest.id=nextId_++;
    guest.variant=3;
    guest.npcStyle=NpcStyle::AnakMuda;
    guest.dish=static_cast<Dish>(dish);
    const auto front=cashierLine_.front();
    guest.position={front.x,front.z};
    guest.target=guest.position;
    tutorialGuest_=guest.id;
    characters_.push_back(guest);
    joinCashier(characters_.back());
}

void World::skipTutorial() {
    if(tutorialGuest_>=0) spawnTimer_=std::max(spawnTimer_,1.5f);
    tutorialGuest_=-1;
}

World::Lesson World::lesson() const {
    if(tutorialGuest_<0) return Lesson::Off;
    const auto* order=orders_.forGuest(tutorialGuest_);
    if(!order) return Lesson::Off;
    switch(order->stage) {
    case service::Stage::Requested: return Lesson::Cashier;
    case service::Stage::Accepted: return Lesson::Stove;
    case service::Stage::Cooking: return Lesson::Stove;
    case service::Stage::Ready: return Lesson::Pickup;
    case service::Stage::Carrying: return Lesson::Deliver;
    case service::Stage::Eating:
    case service::Stage::Billing: return Lesson::Bill;
    case service::Stage::Paid:
        return order->table>=0 && order->table<static_cast<int>(tables_.size()) &&
            tables_[order->table].dirty!=Tableware::None ? Lesson::Clean : Lesson::Off;
    case service::Stage::Cancelled: return Lesson::Off;
    }
    return Lesson::Off;
}

void World::update(float dt) {
    if (dt <= 0.0f||closingDecision()) return;
    const bool teaching=tutorialGuest_>=0;
    if(!teaching) elapsed_ += dt;
    eventNotice_=std::max(0.f,eventNotice_-dt);
    cashierTimeoutNotice_=std::max(0.f,cashierTimeoutNotice_-dt);
    powerRestoredNotice_=std::max(0.f,powerRestoredNotice_-dt);
    animationTime_ += dt;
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
    startEmployees();

    if (!closing() && !teaching) {
        if(overtime()){
            const bool end=night_.advance(dt);timeLeft_=std::max(0.f,night::duration-night_.extra);
            if(end)beginClosing(coins_>=coinTarget_?ShiftResult::Won:ShiftResult::Lost);
        }else{
            timeLeft_=std::max(0.f,timeLeft_-dt);
            if(timeLeft_<=0.f){
                if(reputation_<=0){beginClosing(ShiftResult::Lost);}
                else if(night_.ask()){
                    serviceModal_=0;dialogGuest_=-1;manualAxis_={0,0};manualSprint_=false;shiftPanel_=shift_ui::Panel::None;
                    return;
                }
            }
        }
    }
    const auto ev=currentEvent();
    if(ev!=lastEvent_){
        if(ev==progression::Event::Blackout)setToast("MATI LAMPU - KOMPOR GAS TETAP JALAN",4.f);
        else if(lastEvent_==progression::Event::Blackout&&!closing()){
            powerRestoredNotice_=4.f;
            setToast("LISTRIK KEMBALI",4.f);
        }
        lastEvent_=ev;
        if(ev!=progression::Event::None)eventNotice_=4.f;
    }
    if (closing()) {
        closingLeft_-=dt;
        // Only guests not yet accepted leave immediately. Accepted tickets can be completed.
        for(auto& c:characters_)if(!c.player&&c.pedestrianLeg==0&&
            (c.state==CustomerState::CashierQueue||c.state==CustomerState::WaitingTable||c.state==CustomerState::Ordering)){
            ++lostCustomers_;
            ++lossReasons_.closing;
            beginLeaving(c,true);
        }
    }
    if(!closing()&&economy_.availableMenus()==0&&orders_.drained()&&characters_.size()==1&&vehicles_.empty()&&parkingQueue_.empty())
        beginClosing(reputation_>0&&coins_>=coinTarget_?ShiftResult::Won:ShiftResult::Lost);
    updateValet(dt);
    parkingSpeech_.tick(dt,valetPhase_,parkingWaiting(),parkingFull(),parkingDialogTimer_>0.f);
    // Valet tickets represent vehicles already handed over; their owners are dining.
    // Spawn new customers while there is room to seat them.
    if(!teaching) spawnTimer_ -= dt*std::clamp(progression::arrivalRate(currentEvent())*(rainToday()&&!overtime()?.72f:1.f),.55f,1.65f);
    if (!closing() && !teaching && spawnTimer_ <= 0.0f) {
        if(economy_.availableMenus()==0&&orders_.reserved()==std::array<int,economy::count>{}){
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
        case CustomerState::CashierQueue:
            updateCashierQueue(customer,dt);
            break;
        case CustomerState::WaitingTable:
        case CustomerState::Ordering:
            joinCashier(customer);break;
        case CustomerState::WalkingIn: {
            if(customer.seat<0||customer.seat>=static_cast<int>(tables_.size())){joinCashier(customer);break;}
            if(moveCharacter(customer,kCustomerSpeed,dt)){
                if(!orders_.seat(customer.serviceOrder,customer.id,customer.seat)){beginLeaving(customer,true);break;}
                customer.state=CustomerState::Seated;customer.heading=3.14159265f;
            }break;
        }
        case CustomerState::Seated: {
            if(!teaching) customer.patience-=dt;
            if(customer.patience<=0){
                if(!closing())reputation_=std::max(0,reputation_-1);
                ++lostCustomers_;++lossReasons_.orders;beginLeaving(customer,true);setToast("PESANAN TERLAMBAT");
                if(reputation_<=0)beginClosing(ShiftResult::Lost);
            }break;
        }

        case CustomerState::OrderReady: {
            if(!teaching) customer.patience -= dt;
            if (customer.patience <= 0.0f) {
                reputation_ = std::max(0, reputation_ - 1);
                ++lostCustomers_;++lossReasons_.orders;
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
                if(orders_.finishEating(customer.serviceOrder)){
                    customer.state=CustomerState::PayingBill;customer.orderOrBillLeft=kBillSeconds;
                }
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
    updateDukun(dt);
    updateFear();
    std::array<int,2> cookingBefore{{-1,-1}};int beforeCount=0;
    for(const auto& o:orders_.orders())if(o.stage==service::Stage::Cooking&&beforeCount<2)cookingBefore[beforeCount++]=o.id;
    orders_.tick(dt,kitchenRate());
    for(int id:cookingBefore)if(const auto* o=orders_.find(id))if(o->stage==service::Stage::Ready)setToast(std::string(dishName(static_cast<Dish>(o->dish)))+" SIAP DI SAJI",3.f);
    updateKitchen();
    updateStaff(dt);
    if(!teaching) updateEmployees(dt);
    if(teaching&&lesson()==Lesson::Off) {
        const auto* order=orders_.forGuest(tutorialGuest_);
        if(order&&order->stage==service::Stage::Paid) setToast("LATIHAN SELESAI - WARUNG BUKA",4.f);
        skipTutorial();
    }

    // Release ownership only after the vehicle actually leaves the road.
    for(const auto& c:characters_)if(c.state==CustomerState::RidingOut&&c.driveStage==4)
        vehicles_.erase(std::remove_if(vehicles_.begin(),vehicles_.end(),[&](const Vehicle& v){return v.id==c.vehicleId;}),vehicles_.end());
    characters_.erase(std::remove_if(characters_.begin()+1,characters_.end(),[](const Character& c){
        return (c.state==CustomerState::RidingOut&&c.driveStage==4)||
            (c.state==CustomerState::Leaving&&c.vehicleId<0&&c.pedestrianLeg==0&&!c.pedestrian&&!c.moving&&glm::length(c.position-c.target)<=kArriveRadius);
    }),characters_.end());
    if (!closing()) processParkingQueue();
    else if (characters_.size() == 1 && vehicles_.empty() && dirtyTables() == 0) {
        closingBalance_=wallet_;
        result_ = reputation_ > 0 && coins_ >= coinTarget_ ? ShiftResult::Won : ShiftResult::Lost;
        setToast(result_ == ShiftResult::Won ? "SHIFT BERHASIL!" : "SHIFT GAGAL!",4.f);
    } else if (closingLeft_ <= 0.f) {
        // Fail-safe only: a broken route must not trap the player forever.
        for(auto& c:characters_)if(!c.player){
            if(c.state==CustomerState::Eating)orders_.finishEating(c.serviceOrder);
            if(c.state==CustomerState::Eating||c.state==CustomerState::PayingBill)settleBill(c);
            else if(orders_.cancel(c.serviceOrder)){
                ++lostCustomers_;
                ++lossReasons_.closing;
            }
        }
        cashierQueue_.clear();serviceModal_=0;dialogGuest_=-1;
        characters_.erase(characters_.begin()+1,characters_.end());
        vehicles_.clear(); parkingQueue_.clear();
        for (auto& table : tables_) { table.guestId=-1; table.dirty=Tableware::None; table.dirtyPortions=0; }
        cleaningTable_=-1;
        parkingClerk_=activeDriver_=servingCustomer_=cookingId_=-1;resetValet();
        closingBalance_=wallet_;
        result_=reputation_>0&&coins_>=coinTarget_?ShiftResult::Won:ShiftResult::Lost;
        setToast("Waktu beres-beres habis",4.f);
    }
}

void World::beginClosing(ShiftResult result) {
    if (closing()) return;
    night_.finish(elapsed_,shiftLength_);
    closingResult_=result; closingLeft_=night::closingGrace;
    orders_.beginClosing();if(serviceModal_==1){serviceModal_=0;dialogGuest_=-1;}
    servingCustomer_=-1;deliveryQueue_.clear();shiftPanel_=shift_ui::Panel::None;
    setToast("TUTUP - SELESAIKAN PESANAN",4.f);
}

// Legacy click service is intentionally disabled. All delivery uses OrderBook.
void World::startServe(const Character& customer){(void)customer;}
void World::finishServe(){}
void World::takeOrder(Character& customer){(void)customer;}
void World::settleBill(Character& customer) {
    const int price = dishPrice(customer.dish);
    const bool ghost=ghostGuest(customer);
    const int tip = customer.mealTip+(ghost?5:currentEvent()==progression::Event::Royal?2:0);
    if(!orders_.settle(customer.serviceOrder,price,economy_,wallet_))return;
    if(ghost)++ghostServed_;
    const int total=price*customer.portions;
    coins_ += total;
    economy_.today.food += tip;
    todayTips_ += tip;
    wallet_ = std::min(economy::maxMoney, wallet_ + tip);
    // Daily wages are charged once at opening, not per delivered order.
    const int oldLevel = progress_.level();
    progress_.servedGuest(static_cast<int>(customer.npcStyle), customer.satisfiedWithService);
    economy_.specialUnlocked = progress_.special();
    ++served_;
    if(customer.portions>1)++servedParties_;
    ++combo_;
    bestCombo_ = std::max(bestCombo_, combo_);
    comboTimer_ = 9.0f;
    const std::string comboText = combo_ >= 3 ? " | COMBO X" + std::to_string(combo_) : "";
    setToast(progress_.level() > oldLevel ? "LEVEL USAHA NAIK!" :
             (customer.portions>1 ? std::string("ROMBONGAN BAYAR +") : std::string("BAYAR +")) +
             std::to_string(total) + " K" + (tip ? " | TIP +" + std::to_string(tip) : "") +
             comboText, 2.f);
    beginLeaving(customer, false);
}

void World::markTableDirty(const Character& customer) {
    if(customer.seat<0||customer.seat>=static_cast<int>(tables_.size()))return;
    auto& table=tables_[customer.seat];
    if(table.guestId!=customer.id)return;
    table.dirty=isDrink(customer.dish)?Tableware::Cup:Tableware::Plate;
    table.dirtyPortions=customer.portions;
    table.dirtiedAt=elapsed_;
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

void World::updateStaff(float dt){movePlayer(dt);if(!characters_.empty()&&cleanWorker_==characters_.front().id)advanceClean(characters_.front(),dt);}
void World::beginLeaving(Character& customer, bool angry) {
    orders_.cancel(customer.serviceOrder);
    cashierQueue_.erase(std::remove(cashierQueue_.begin(),cashierQueue_.end(),customer.id),cashierQueue_.end());
    if(dialogGuest_==customer.id){dialogGuest_=-1;serviceModal_=0;}
    refreshCashier();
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
            if (!angry && customer.state == CustomerState::PayingBill)markTableDirty(customer);
            table.guestId = -1;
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
        joinCashier(c);
        break;
    }
    case 3:c.pedestrianLeg=4;c.target={pedestrianEdge(c.pedestrianSide),25.15f};break;
    case 4:c.pedestrianLeg=0;c.pedestrian=false;c.moving=false;break;
    default:c.pedestrianLeg=0;break;
    }
}

void World::spawnCustomer() {
    Character customer;
    customer.id = nextId_++;
    customer.variant = 3;
    // Deterministic visual selection from unique id; no additional calls
    // to the simulation RNG (keeps the existing gameplay RNG sequence).
    const unsigned roll=progression::hash(static_cast<unsigned>(customer.id)+static_cast<unsigned>(day_)*4099u);
    unsigned visualRoll=(static_cast<unsigned>(customer.id)*2654435761u)>>27;
    if(visualRoll<2&&currentEvent()!=progression::Event::Haunted&&roll%4!=0)visualRoll=2+roll%30;
    if(overtime()){
        int active=0;for(const auto& c:characters_)if(!c.player&&ghostGuest(c)&&c.state!=CustomerState::Leaving)++active;
        visualRoll=((ghostArrivals_<2&&active<2)||night::ghostRoll(roll,active,ghostArrivals_))?night::ghostStyle(roll,day_,ghostArrivals_):2+roll%30;
    }else if(visualRoll<2)visualRoll=2+roll%30;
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
    customer.target = entrance_;
    customer.state = CustomerState::WalkingIn;
    customer.seat = -1;
    customer.moving = true;
    customer.patience = kPatience;
    customer.heading = -2.35f;
    const auto& trait=progression::trait(static_cast<int>(customer.npcStyle));
    customer.patience=trait.patience+(isRegular(customer)?progress_.regularBonus():0.f);
    customer.mood = customer.patience >= 30.f ? CustomerMood::Happy :
                    customer.patience <= 24.f ? CustomerMood::Impatient : CustomerMood::Calm;
    int preferred=roll%5!=0?trait.dish:static_cast<int>(roll%4);
    if(rainToday()&&roll%2==0)preferred=3;
    if(progress_.special()&&preferred==3&&roll%3==0)preferred=4;
    auto findMenu=[&](int portions){
        for(int i=0;i<economy_.menuCount();++i){
            const int dish=(preferred+i)%economy_.menuCount();
            if(orders_.canAccept(dish,economy_,portions))return dish;
        }
        return -1;
    };
    if(day_>=2&&!partySpawned_&&currentEvent()==progression::Event::Rush&&freeTable()>=0&&
       cashierQueue_.size()<service_ui::queueCapacity){
        const int partySize=2+static_cast<int>(roll%2);
        for(int portions=partySize;portions>=2;--portions){
            const int menu=findMenu(portions);
            if(menu<0)continue;
            customer.portions=portions;
            customer.dish=static_cast<Dish>(menu);
            startPedestrian(customer);
            characters_.push_back(customer);
            partySpawned_=true;
            return;
        }
    }
    const int available=findMenu(1);
    if(available<0)return;customer.dish=static_cast<Dish>(available);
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
    if(!motor){startPedestrian(customer);characters_.push_back(customer);if(overtime()&&ghost)++ghostArrivals_;return;}
    characters_.push_back(customer);
    joinCashier(characters_.back());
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
    // Timers advance in update (fixed timestep); this routine only mirrors the domain state for rendering.
    for(auto& c:characters_)if(!c.player&&c.seat>=0){
        const auto* o=orders_.find(c.serviceOrder);if(!o)continue;
        c.cookStarted=o->stage==service::Stage::Cooking;c.cookLeft=o->remaining;
        if(c.state==CustomerState::Seated||c.state==CustomerState::OrderReady){
            c.state=(o->stage==service::Stage::Ready||o->stage==service::Stage::Carrying)?CustomerState::OrderReady:CustomerState::Seated;
            if(c.cookStarted&&cookingId_<0)cookingId_=c.id;
        }
    }
}
// V3 service integration: cashier -> order -> cook -> pass -> delivery -> billing.
bool World::nearStation(const Character& w,map::Point p)const{return glm::length(w.position-glm::vec2{p.x,p.z})<=service_ui::reach;}
const Character* World::cashierGuest()const{
    if(cashierQueue_.empty())return nullptr;
    const auto* c=findCharacter(cashierQueue_.front());const auto p=cashierLine_.front();
    return c&&c->state==CustomerState::CashierQueue&&glm::length(c->position-glm::vec2{p.x,p.z})<.25f?c:nullptr;
}
const char* World::cashierName()const{
    static const char* names[]={"Pelanggan","Anak Skena","Pocong","Kuntilanak","Anak Motor","Ibu Daster","Ibu Hijab","Anak Muda","Mahasiswa","Bapak Tetangga","Ojol","Pekerja Kantoran"};
    const auto* c=cashierGuest();return !c?"Pelanggan":c->portions>1?"Rombongan":names[std::clamp(static_cast<int>(c->npcStyle),0,11)];
}
void World::refreshCashier(){
    for(std::size_t i=0;i<cashierQueue_.size();++i){
        auto* customer=findCharacter(cashierQueue_[i]);
        if(!customer)continue;
        const auto point=cashierLine_[i];
        customer->target={point.x,point.z};
    }
}
void World::joinCashier(Character& c){
    if(std::find(cashierQueue_.begin(),cashierQueue_.end(),c.id)!=cashierQueue_.end())return;
    if(closing()||cashierQueue_.size()>=service_ui::queueCapacity){
        ++lostCustomers_;
        if(closing())++lossReasons_.closing;
        else ++lossReasons_.cashier;
        beginLeaving(c,true);
        return;
    }
    int id=orders_.request(c.id,static_cast<int>(c.dish),economy_,c.portions);if(id<0){beginLeaving(c,true);return;}
    c.serviceOrder=id;c.seat=-1;c.waitingPoint=-1;c.state=CustomerState::CashierQueue;
    c.patience=cashierPatience(c);
    c.cashierWaitStarted=false;
    cashierQueue_.push_back(c.id);
    const auto point=cashierLine_[cashierQueue_.size()-1];
    c.target={point.x,point.z};c.moving=true;
}

void World::updateCashierQueue(Character& customer,float dt){
    if(moveCharacter(customer,kCustomerSpeed,dt)){
        const auto entry=std::find(cashierQueue_.begin(),cashierQueue_.end(),customer.id);
        if(entry==cashierQueue_.end())return;
        const auto point=entry==cashierQueue_.begin() ? service_ui::cashier :
            cashierLine_[static_cast<std::size_t>(entry-cashierQueue_.begin()-1)];
        faceHeading(customer,glm::vec2{point.x,point.z}-customer.position);
        customer.cashierWaitStarted=true;
    }
    if(tutorialGuest_>=0||!customer.cashierWaitStarted)return;
    customer.patience-=dt;
    if(customer.patience>0.f)return;
    ++lostCustomers_;
    ++lossReasons_.cashier;
    beginLeaving(customer,true);
    cashierTimeoutNotice_=3.5f;
    setToast("ANTREAN KASIR TERLALU LAMA");
}
float World::cashierPatience(const Character& customer)const{
    return progression::trait(static_cast<int>(customer.npcStyle)).patience+
        (isRegular(customer)?progress_.regularBonus():0.f);
}
bool World::cashierStockReady()const{
    const auto* customer=cashierGuest();
    return customer&&orders_.canAccept(static_cast<int>(customer->dish),economy_,customer->portions);
}
bool World::canAcceptGuest()const{return !closing()&&cashierTableReady()&&cashierStockReady();}
bool World::acceptCashier(){
    const auto* guest=cashierGuest();if(!guest||closing())return false;
    if(serviceModal_==1&&guest->id!=dialogGuest_){serviceModal_=0;dialogGuest_=-1;return false;}
    auto* c=findCharacter(guest->id);const int seat=freeTable();
    if(seat<0){setToast("MEJA PENUH - BERSIHKAN DAHULU");return false;}
    if(!orders_.accept(c->serviceOrder,seat,economy_)){setToast("STOK TIDAK CUKUP - TOLAK PESANAN");return false;}
    tables_[seat].guestId=c->id;c->seat=seat;c->orderTaken=true;c->state=CustomerState::WalkingIn;c->target=tableSpot(tables_[seat].position);c->moving=true;
    c->patience=60.f+progression::trait(static_cast<int>(c->npcStyle)).patience+(isRegular(*c)?progress_.regularBonus():0.f);c->cookLeft=dishCook(c->dish);
    cashierQueue_.pop_front();refreshCashier();serviceModal_=0;dialogGuest_=-1;setToast("PESANAN DITERIMA");return true;
}
void World::rejectCashier(){const auto* g=cashierGuest();if(!g)return;auto* c=findCharacter(g->id);++lostCustomers_;if(!orders_.canAccept(static_cast<int>(c->dish),economy_,c->portions)){++economy_.today.stockLost;++lossReasons_.stock;}else ++lossReasons_.rejected;beginLeaving(*c,true);serviceModal_=0;dialogGuest_=-1;}
bool World::startDish(int d){if(d<0||d>=economy_.menuCount())return false;const int id=orders_.startCook(d,dishCook(static_cast<Dish>(d)),progress_.stoves(),economy_);if(id<0){setToast("KOMPOR PENUH / TIKET TIDAK ADA");return false;}updateKitchen();serviceModal_=0;setToast("MULAI MEMASAK");return true;}
int World::readyCount()const{int n=0;for(const auto& o:orders_.orders())n+=o.stage==service::Stage::Ready&&o.seated;return n;}
int World::readyOrder()const{const service::Order* best=nullptr;for(const auto& o:orders_.orders())if(o.stage==service::Stage::Ready&&o.seated&&(!best||o.ticket<best->ticket))best=&o;return best?best->id:-1;}
bool World::deliverOrder(Character& worker,int id){
    const auto* o=orders_.find(id);if(!o)return false;auto* c=findCharacter(o->guest);
    if(!c||c->state!=CustomerState::OrderReady||c->seat<0||c->seat>=static_cast<int>(tables_.size())||o->table!=c->seat||tables_[c->seat].guestId!=c->id)return false;
    const auto p=worker.position,t=tables_[c->seat].position;
    if(!service_ui::tableDeliveryReach({p.x,p.y},{t.x,t.y},layout_.obstacles()))return false;
    if(!orders_.deliver(id,worker.id,c->id,c->seat))return false;
    c->state=CustomerState::Eating;const auto& trait=progression::trait(static_cast<int>(c->npcStyle));
    c->mealTip=progression::tip(trait,c->patience,isRegular(*c),static_cast<unsigned>(c->id)+static_cast<unsigned>(day_)*4099u);
    if(c->mealTip&&progress_.level()>=4)++c->mealTip;c->satisfiedWithService=c->patience>=trait.patience*.4f;c->autoDelivered=false;c->eatLeft=trait.eat+.65f*(c->portions-1);
    setToast("MAKANAN DIANTAR");return true;
}
bool World::cleaningReach(const Character& worker,int i)const{
    if(i<0||i>=static_cast<int>(tables_.size()))return false;
    const auto p=worker.position,t=tables_[i].position;
    return service_ui::tableDeliveryReach({p.x,p.y},{t.x,t.y},layout_.obstacles());
}
bool World::startClean(Character& worker,int i){if(cleaningTable_>=0||i<0||i>=static_cast<int>(tables_.size())||tables_[i].dirty==Tableware::None||(worker.player&&!cleaningReach(worker,i)))return false;cleaningTable_=i;cleanWorker_=worker.id;cleaningLeft_=service::batchSeconds(kCleanSeconds,std::max(1,tables_[i].dirtyPortions));return true;}
void World::advanceClean(Character& worker,float dt){
    if(cleanWorker_!=worker.id||cleaningTable_<0)return;
    auto& t=tables_[cleaningTable_];if(!cleaningReach(worker,cleaningTable_)){if(worker.player){cleaningTable_=-1;cleanWorker_=-1;return;}worker.target=serviceSpot(t);if(!moveCharacter(worker,3.7f,dt)&&!worker.moving){cleaningTable_=-1;cleanWorker_=-1;}return;}
    cleaningLeft_=std::max(0.f,cleaningLeft_-dt);if(cleaningLeft_==0){t.dirty=Tableware::None;t.dirtyPortions=0;cleaningTable_=-1;cleanWorker_=-1;++cleanedTables_;setToast("MEJA BERSIH");}
}
int World::deliveryTable()const{
    const auto* o=orders_.find(playerCarry());
    if(!o||o->stage!=service::Stage::Carrying||!o->seated||o->table<0||o->table>=static_cast<int>(tables_.size()))return -1;
    const auto* c=findCharacter(o->guest);
    if(!c||c->state!=CustomerState::OrderReady||c->seat!=o->table||tables_[o->table].guestId!=o->guest)return -1;
    return o->table;
}
bool World::deliveryInRange()const{
    const int i=deliveryTable();if(i<0||characters_.empty())return false;
    const auto p=characters_.front().position;const auto t=tables_[i].position;
    return service_ui::tableDeliveryReach({p.x,p.y},{t.x,t.y},layout_.obstacles());
}
service_ui::Interaction World::interactionTarget()const{
    using namespace service_ui;
    Interaction best;float nearest=1e9f;
    if(characters_.empty()||buildActive_||result_!=ShiftResult::Playing||serviceModal_)return best;
    const auto& p=characters_.front();
    auto consider=[&](Action a,map::Point q,float radius,int table=-1){
        const float d=glm::length(p.position-glm::vec2{q.x,q.z});
        if(d<=radius&&d<nearest){nearest=d;best={a,q,table};}
    };
    if(playerCarry()>=0){
        const int i=deliveryTable();
        if(i>=0&&deliveryInRange()){
            const auto q=tables_[i].position;return {Action::Deliver,{q.x,q.y},i};
        }
        consider(Action::Return,pass,stationReach);return best;
    }
    if(!closing()&&cashierGuest())consider(Action::Cashier,cashier,stationReach);
    if(readyCount()>0)consider(Action::Pickup,pass,stationReach);
    consider(Action::Cook,stove,stationReach);
    if(cleaningTable_<0)for(int i=0;i<static_cast<int>(tables_.size());++i)if(tables_[i].dirty!=Tableware::None){
        if(cleaningReach(p,i)){auto q=tables_[i].position;consider(Action::Clean,{q.x,q.y},deliveryReach,i);}
    }
    return best;
}
const char* World::interactionHint()const{
    using namespace service_ui;
    const auto target=interactionTarget();if(target.action!=Action::None)return actionLabel(target.action);
    if(playerCarry()>=0)return "Antar ke meja tujuan";
    if(readyCount()>0)return "Makanan siap - ke meja saji";
    if(carriedCount()>0)return "Pilih slot makanan 1-4";
    if(cashierGuest()&&!closing())return "Pelanggan menunggu di kasir";
    if(kitchenWaiting()>0&&cookingCount()<progress_.stoves())return "Ada tiket - ke kompor";
    if(dirtyTables()>0)return "Ada meja kotor";
    return "WASD bergerak | Dekati stasiun";
}
void World::interact(){
    using namespace service_ui;
    if(characters_.empty())return;auto& p=characters_.front();const auto target=interactionTarget();
    switch(target.action){
    case Action::Cashier:if(const auto* c=cashierGuest()){serviceModal_=1;dialogGuest_=c->id;}break;
    case Action::Cook:serviceModal_=2;break;
    case Action::Pickup:if(orders_.pickup(readyOrder(),p.id,selectedSlot_))setToast("MAKANAN DIAMBIL");break;
    case Action::Deliver:deliverOrder(p,playerCarry());break;
    case Action::Clean:startClean(p,target.table);break;
    case Action::Return:setToast("Q: TARUH KEMBALI DI SAJI");break;
    default:break;
    }
}
void World::movePlayer(float dt){
    if(characters_.empty())return;auto& p=characters_.front();p.moving=false;
    if(serviceModal_||glm::length(manualAxis_)<.001f||!std::isfinite(dt)||dt<=0)return;
    glm::vec2 down{camera_.eye.x-camera_.target.x,camera_.eye.z-camera_.target.z};
    if(glm::length(down)<.001f)return;down=glm::normalize(down);
    const glm::vec2 right{down.y,-down.x};auto d=right*manualAxis_.x+down*manualAxis_.y;
    if(glm::length(d)<.001f)return;
    const float speed=(manualSprint_?4.8f:3.4f)*(carriedCount()>0?.88f:1.f);
    d=glm::normalize(d)*speed*std::min(dt,.10f);
    const auto blocks=layout_.obstacles();const auto old=p.position;
    // Substeps prevent skipping a thin wall. Use existing validated navigation radius.
    const int steps=std::max(1,int(std::ceil(glm::length(d)/.035f)));d=d*(1.f/steps);
    auto tryStep=[&](glm::vec2 step){
        if(glm::length(step)<.00001f)return false;const auto next=p.position+step;
        if(!map::segmentClear({p.position.x,p.position.y},{next.x,next.y},blocks))return false;
        p.position=next;return true;
    };
    for(int i=0;i<steps;++i)if(!tryStep(d)){
        if(std::abs(d.x)>=std::abs(d.y)){tryStep({d.x,0});tryStep({0,d.y});}
        else{tryStep({0,d.y});tryStep({d.x,0});}
    }
    const auto delta=p.position-old;const float travelled=glm::length(delta);
    if(travelled>.00001f){p.moving=true;
        const float desired=std::atan2(delta.x,delta.y);
        const float turn=std::remainder(desired-p.heading,6.283185307f);
        p.heading+=std::clamp(turn,-18.f*dt,18.f*dt);
        if(std::abs(delta.x)>.001f)p.facing=delta.x>0?1:-1;
        p.walkPhase=std::fmod(p.walkPhase+travelled*6.2f,6.283185307f);
    }
    p.target=p.position;p.route.clear();
}

void World::hire(int role){
    if(role<0||role>=3||employeeOwned(role))return;
    int price=service_ui::hirePrice[role];if(wallet_<price){buildMessage_="SALDO TIDAK CUKUP";return;}
    auto old=progress_;int cash=wallet_;wallet_-=price;
    if(role==0)progress_.cashier=1;else if(role==1)progress_.chef=1;else progress_.assistant=progress_.autoServe=1;
    if(!saveBusiness()){progress_=old;wallet_=cash;buildMessage_="GAGAL SIMPAN - REKRUT BATAL";return;}buildMessage_="PEGAWAI DIREKRUT";
}
void World::startEmployees(){
    if(employeesStarted_)return;employeesStarted_=true;
    openingBalance_=wallet_;
    for(int i=0;i<3;++i){if(!employeeOwned(i)||wallet_<service_ui::wage[i])continue;
        wallet_-=service_ui::wage[i];economy_.today.overhead+=service_ui::wage[i];wages_+=service_ui::wage[i];employeeActive_[i]=true;
        auto& w=employees_[i];w=Character{};w.id=nextId_++;w.npcStyle=i==0?NpcStyle::PekerjaKantoran:i==1?NpcStyle::IbuDaster:NpcStyle::AnakMuda;w.state=CustomerState::WalkingIn;auto p=i==0?service_ui::cashier:i==1?service_ui::stove:service_ui::waiterIdle;w.position=w.target={p.x,p.z};
    }
}
void World::updateEmployees(float dt){
    // NPCs are separate from the guest vector; each role claims work through the same order book.
    if(employeeActive_[0]){auto& w=employees_[0];w.target={service_ui::cashier.x,service_ui::cashier.z};if(moveCharacter(w,3.7f,dt)&&!closing()&&serviceModal_!=1&&cashierGuest()){
        if(canAcceptGuest())acceptCashier();else if(freeTable()>=0)rejectCashier();
    }}
    if(employeeActive_[1]){auto& w=employees_[1];w.target={service_ui::stove.x,service_ui::stove.z};if(moveCharacter(w,3.7f,dt)&&serviceModal_!=2&&orders_.cookingCount()<progress_.stoves()){
        const service::Order* best=nullptr;for(const auto& o:orders_.orders())if(o.stage==service::Stage::Accepted&&(!best||o.ticket<best->ticket))best=&o;
        if(best)startDish(best->dish);
    }}
    // Closing allows the player or recruited waiter to finish tickets.
    Character* waiter=employeeActive_[2]?&employees_[2]:nullptr;
    if(waiter){auto& w=*waiter;int id=orders_.carriedBy(w.id);
        if(id>=0){const auto* o=orders_.find(id);auto* c=o?findCharacter(o->guest):nullptr;if(c&&c->seat>=0){w.target=serviceSpot(tables_[c->seat]);if(moveCharacter(w,3.7f,dt)){if(!deliverOrder(w,id))orders_.putBack(id,w.id);}else if(!w.moving)orders_.putBack(id,w.id);}else orders_.putBack(id,w.id);return;}
        if(cleanWorker_==w.id){advanceClean(w,dt);return;}
        if(readyOrder()>=0){w.target={service_ui::pass.x,service_ui::pass.z};if(moveCharacter(w,3.7f,dt))orders_.pickup(readyOrder(),w.id);return;}
        for(int i=0;i<static_cast<int>(tables_.size());++i)if(tables_[i].dirty!=Tableware::None&&startClean(w,i))return;
        w.target={service_ui::waiterIdle.x,service_ui::waiterIdle.z};moveCharacter(w,3.7f,dt);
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
            joinCashier(c);}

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
    return std::uniform_real_distribution<float>(overtime()?5.0f:9.0f,overtime()?8.0f:14.0f)(rng_);
}

void World::setToast(const std::string& message, float seconds) {
    toast_ = message;
    toastTimer_ = seconds;
    ++toastRevision_;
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

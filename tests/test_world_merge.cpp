#include "World.h"
#include <stdexcept>
#include <iostream>

namespace warva {
struct WorldMergeTest {
    static void require(bool condition, const char* message) {
        if (!condition) throw std::runtime_error(message);
    }
    static void run() {
        World w;
        w.spawnTimer_=10000.f;
        w.tables_.resize(1);
        Character guest;
        guest.id=1000; guest.seat=0; guest.player=false;
        guest.position=w.tables_[0].position+glm::vec2{0,.95f};
        guest.target=guest.position;
        guest.state=CustomerState::Ordering;
        guest.orderOrBillLeft=.01f;
        w.tables_[0].guestId=guest.id;
        w.characters_.push_back(guest);
        const auto before=w.economy_.stock;
        w.update(.02f);
        require(w.characters_[1].state==CustomerState::Seated,"ordering must reach kitchen");
        require(w.economy_.stock!=before,"taking order must reserve ingredients");
        const auto reserved=w.economy_.stock;
        w.updateKitchen();
        require(w.economy_.stock==reserved,"kitchen must not consume ingredients twice");
        auto& c=w.characters_[1];
        c.cookLeft=0; c.cookStarted=true;
        w.update(.02f);
        require(c.state==CustomerState::OrderReady,"cooked meal must be ready");
        w.handleServeClick(c.position);
        w.handleServeClick(c.position);
        require(w.deliveryQueue_.size()==1,"duplicate clicks must not duplicate deliveries");
        w.updateStaff(.01f);
        w.characters_[0].position=w.characters_[0].target;
        const int money=w.coins();
        w.updateStaff(.01f);
        require(c.state==CustomerState::Eating && w.coins()==money,"delivery must not charge before eating");
        c.eatLeft=0;
        w.update(.02f);
        require(c.state==CustomerState::PayingBill,"eating must transition to billing");
        c.orderOrBillLeft=0;
        w.update(.02f);
        require(w.coins()>money && w.dirtyTables()==1,"billing must pay and dirty table");
        require(w.freeTable()==-1,"dirty table must not be reseated");
        w.characters_[0].position=w.characters_[0].target;
        w.updateStaff(2.f);
        require(w.dirtyTables()==0 && w.freeTable()==0,"cleaning must release table");
        Character pedestrian;
        pedestrian.id=1001;
        w.startPedestrian(pedestrian);
        require(pedestrian.pedestrianLeg==1,"local pedestrian entrance retained");
        pedestrian.position=pedestrian.target;
        w.updatePedestrian(pedestrian,.1f);
        require(pedestrian.pedestrianLeg==2,"pedestrian must approach entrance");
        w.shiftPanel_=shift_ui::Panel::Kitchen;
        w.restart();
        require(w.deliveryQueue_.empty() && w.dirtyTables()==0 && w.shiftPanel_==shift_ui::Panel::None,
                "restart must clear shift UI and service jobs");

        // Weather and the sky clock are part of the playable feedback loop.
        require(w.weather()==progression::Weather::Panas,
                "day two must demonstrate hot weather");
        require(w.dayPeriodIndex()==0 && std::string(w.dayPeriod())=="PAGI",
                "a fresh shift must begin in the morning");
        w.elapsed_=70.0f;
        w.update(.01f);
        require(w.dayPeriodIndex()==3 && std::string(w.dayPeriod())=="MALAM",
                "the shift must reach night before it ends");
        require(w.banner().find("MALAM TELAH TIBA")!=std::string::npos,
                "period changes must announce the new time");
        w.restart();
        require(w.weather()==progression::Weather::Hujan,
                "day three must demonstrate rainy weather");
        require(w.currentEvent()==progression::Event::Rain,
                "rainy weather must affect the active event state");
        require(progression::event(3,60.f)==progression::Event::Rush &&
                progression::arrivalRate(progression::Event::Rush)>1.f,
                "late shift rush hour must accelerate arrivals");
    }
};
}
int main() {
    try { warva::WorldMergeTest::run(); }
    catch (const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
    std::cout<<"Merged ordering, delivery, billing, cleaning, and pedestrians passed\n";
}

#include "World.h"
#include <stdexcept>
#include <iostream>
namespace warva {
struct WorldMergeTest {
    static void require(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
    static void advance(World& w,float seconds){for(int i=0;i<int(seconds*60);++i)w.update(1.f/60.f);}
    static void routeTests(){
        for(int mask=0;mask<4;++mask){map::Layout l;l.moreDining=mask&1;l.moreParking=mask&2;
            if(l.moreDining)l.furniture.assign(map::tables.begin(),map::tables.end());
            const auto b=l.obstacles();auto route=[&](map::Point a,map::Point z){require(!map::blocked(a,b)&&!map::blocked(z,b)&&!map::route(a,z,b).empty(),"station or table unreachable");};
            route(map::home,service_ui::cashier);route(service_ui::cashier,service_ui::stove);route(service_ui::waiterIdle,service_ui::stove);route(service_ui::stove,service_ui::pass);route(service_ui::pass,service_ui::queue(0));
            for(int i=0;i<service_ui::queueCapacity;++i){auto q=service_ui::queue(i);route(map::entrance,q);route(q,service_ui::queue(0));}
            for(auto p:l.furniture){route(service_ui::queue(0),{p.x,p.z+.95f});route(service_ui::stove,{p.x,p.z+1.8f});}
            for(int i=0;i<l.slotCount();++i)route({map::slots[i].x,map::slots[i].z+1.3f},service_ui::queue(0));
        }
    }
    static void createGuest(World& w,int id,Dish dish=Dish::NasiGoreng){Character c;c.id=id;c.dish=dish;c.position={service_ui::queue(0).x,service_ui::queue(0).z};w.characters_.push_back(c);w.joinCashier(w.characters_.back());}
    static void run(){
        require(shift_ui::blocks(20,505,shift_ui::Panel::None),"restored kitchen blocks clicks");
        require(!shift_ui::blocks(700,590,shift_ui::Panel::None),"removed prompt does not block map");
        require(shift_ui::blocks(480,640,shift_ui::Panel::None),"hotbar blocks clicks");
        require(!shift_ui::bubbleVisible({480,640,510,670},shift_ui::Panel::None),"hotbar blocks bubbles");
        {World n;n.spawnTimer_=10000.f;n.economy_.stock.fill(20);n.timeLeft_=.01f;n.elapsed_=n.shiftLength_-.01f;
            n.update(.02f);require(n.closingDecision()&&n.clockMinutes()==1260,"21:00 decision");
            const float t=n.elapsed_;const int cash=n.wallet_;n.update(10.f);require(n.elapsed_==t&&n.wallet_==cash,"freeze decision");
            n.chooseClosing(true);require(n.overtime()&&n.timeLeft_==night::duration&&n.wallet_==cash,"extend without reset");
            n.spawnTimer_=10000.f;n.update(night::duration);require(n.closing()||n.result()!=ShiftResult::Playing,"midnight closes");
            require(n.clockMinutes()==1440,"midnight clock frozen");}
        {World n;n.spawnTimer_=10000.f;n.timeLeft_=.01f;n.elapsed_=n.shiftLength_-.01f;n.update(.02f);
            require(n.closingDecision(),"decision again on new world");n.chooseClosing(false);require(n.closing()&&!n.hadOvertime(),"normal close");}
        // Verify the actual World fear transition for both a carried and an already served meal.
        for(bool eaten:{false,true}){
            World n;n.spawnTimer_=10000.f;n.economy_.stock.fill(20);n.night_.ask();n.chooseClosing(true);
            const int human=1000;int ghost=1001;while(!night::scared(progression::hash(unsigned(ghost)*65537u+unsigned(human)),0.f))++ghost;
            createGuest(n,human);require(n.acceptCashier(),"fear guest accepted");
            auto* c=n.findCharacter(human);c->npcStyle=NpcStyle::AnakMuda;const int id=c->serviceOrder,table=c->seat,worker=n.characters_.front().id;
            require(n.orders_.seat(id,human,table)&&n.orders_.startCook(0,1.f,1,n.economy_)==id,"fear meal cook");n.orders_.tick(1.f);
            require(n.orders_.pickup(id,worker,2),"fear meal in slot");
            if(eaten){require(n.orders_.deliver(id,worker,human,table),"fear meal eaten");c->state=CustomerState::Eating;}else c->state=CustomerState::OrderReady;
            createGuest(n,ghost,Dish::Kopi);auto* g=n.findCharacter(ghost);g->npcStyle=NpcStyle::Pocong;g->position=g->target;
            c=n.findCharacter(human);c->position=g->position;
            const int cash=n.wallet_,repBefore=n.reputation_;n.updateFear();
            require(n.frightenedLost_==1&&n.reputation_==repBefore-1&&n.wallet_==cash,"fear counted once without payment");
            require(n.orders_.find(id)->stage==service::Stage::Cancelled&&n.carrySlot(2)<0&&n.tables_[table].guestId<0,"fear releases held food and seat");
            require((n.tables_[table].dirty!=Tableware::None)==eaten,"dirty only if served");n.updateFear();require(n.frightenedLost_==1,"no repeated fear pulse");
        }
        {World n;n.economy_.stock.fill(20);n.wallet_=100;
            require(n.progress_.buyDukun(n.wallet_)&&n.wallet_==0&&!n.dukunActive(),"dukun not on normal duty");
            n.night_.ask();n.chooseClosing(true);require(n.dukunActive(),"dukun starts overtime");
            int id=2000;while(!night::dukunWins(progression::hash(unsigned(n.day_)*571u+unsigned(id)*8191u)))++id;
            createGuest(n,id,Dish::Kopi);auto* g=n.findCharacter(id);g->npcStyle=NpcStyle::Kuntilanak;g->position=g->target;
            const int order=g->serviceOrder;const int cash=n.wallet_;n.dukunActor_.position=g->position;n.updateDukun(2.3f);
            require(n.ghostsBanished_==1&&n.findCharacter(id)->state==CustomerState::Leaving&&n.wallet_==cash,"banish ghost without reward");
            require(n.orders_.find(order)->stage==service::Stage::Cancelled,"banish cancels order");
            n.progress_.dukunInjured=1;n.restart();n.night_.ask();n.chooseClosing(true);require(!n.dukunActive(),"injured dukun stays off next shift");}

        routeTests();World w;require(w.shiftLength()==180.f&&night::duration==60.f,"new shift lengths");w.spawnTimer_=10000.f;w.wallet_=150;w.tables_.resize(1);
        const auto before=w.economy_.stock;createGuest(w,1000);auto* c=w.findCharacter(1000);require(c&&w.cashierGuest(),"guest must wait at cashier");
        require(w.canAcceptGuest()&&w.acceptCashier(),"cashier accepts");
        require(!w.acceptCashier()&&w.economy_.stock==before,"duplicate accept or premature consumption");
        require(w.startDish(0)&&!w.startDish(0),"manual cook must start once");auto stock=w.economy_.stock;
        require(stock[0]==before[0]-1&&stock[1]==before[1]-1,"consume exact recipe");
        advance(w,10);c=w.findCharacter(1000);require(c&&c->state==CustomerState::OrderReady&&w.economy_.stock==stock,"cook and walk to table must finish");
        auto& staff=w.characters_.front();staff.position={service_ui::pass.x,service_ui::pass.z};const int id=w.readyOrder();
        require(id>=0&&w.interactionTarget().action==service_ui::Action::Pickup,"ready pass interaction");
        w.interact();require(w.playerCarry()==id&&!w.orders_.pickup(id,staff.id),"unique pickup via interaction");
        require(w.interactionTarget().action==service_ui::Action::Return,"return at pass");
        w.selectedSlot_=2;require(w.playerCarry()<0&&w.carriedCount()==1&&w.carrySlot(0)==id,"selection does not remove meal");
        w.selectedSlot_=0;require(w.playerCarry()==id,"reselect original meal");
        require(!w.deliverOrder(staff,id),"no remote delivery");staff.position=w.tables_[0].position+glm::vec2{0,1.8f};
        require(w.deliveryTable()==0&&w.deliveryInRange(),"active slot destination");
        // A different side, not the legacy service point.
        staff.position=w.tables_[0].position+glm::vec2{-1.05f,0.f};
        require(w.interactionTarget().action==service_ui::Action::Deliver,"deliver from side of table");
        const int money=w.coins();w.interact();require(w.playerCarry()<0&&w.deliveryTable()<0&&w.coins()==money,"delivery clears target without payment");
        staff.position=w.tables_[0].position+glm::vec2{0,1.8f};
        advance(w,8);require(w.coins()==money+20&&w.dirtyTables()==1,"one payment and dirty table");
        require(w.freeTable()==-1,"dirty table unavailable");staff.position=w.tables_[0].position+glm::vec2{-1.05f,0.f};require(w.cleaningReach(staff,0)&&w.startClean(staff,0),"clean from side");advance(w,2);require(w.dirtyTables()==0&&w.freeTable()==0,"cleaning releases table");
        Character pedestrian;pedestrian.id=1001;w.startPedestrian(pedestrian);require(pedestrian.pedestrianLeg==1,"pedestrian entry retained");pedestrian.position=pedestrian.target;w.updatePedestrian(pedestrian,.1f);require(pedestrian.pedestrianLeg==2,"crossing approach");
        w.shiftPanel_=shift_ui::Panel::Kitchen;w.restart();require(w.orders_.orders().empty()&&w.cashierQueue_.empty()&&w.dirtyTables()==0&&w.shiftPanel_==shift_ui::Panel::None,"reset all shift state");
        // All three physical workers must complete an order without manual help.
        w.spawnTimer_=10000.f;w.wallet_=150;w.progress_.cashier=w.progress_.chef=w.progress_.assistant=1;w.progress_.autoServe=1;
        createGuest(w,2000,Dish::Kopi);advance(w,50);
        require(w.employeeActive(0)&&w.employeeActive(1)&&w.employeeActive(2),"hire roles active");
        require(w.served()==1&&w.coins()==10&&w.dirtyTables()==0,"employees must accept cook deliver pay and clean");
        require(w.economy_.today.overhead==service_ui::wage[0]+service_ui::wage[1]+service_ui::wage[2]+economy::serviceCost,"wages charged once");
        w.beginClosing(ShiftResult::Lost);advance(w,100);require(w.result()!=ShiftResult::Playing&&w.orders_.drained(),"closing resolves all jobs");
    }
};
}
int main(){try{warva::WorldMergeTest::run();}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}std::cout<<"V3 service, navigation, workers, payment and cleaning passed\n";}

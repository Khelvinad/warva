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
            const auto line=service_ui::cashierLine(b);
            for(std::size_t i=0;i<line.size();++i){
                route(map::entrance,line[i]);
                if(i>0)route(line[i],line[i-1]);
            }
            for(auto p:l.furniture){route(service_ui::queue(0),{p.x,p.z+.95f});route(service_ui::stove,{p.x,p.z+1.8f});}
            for(int i=0;i<l.slotCount();++i)route({map::slots[i].x,map::slots[i].z+1.3f},service_ui::queue(0));
        }
    }
    static void createGuest(World& w,int id,Dish dish=Dish::NasiGoreng){Character c;c.id=id;c.dish=dish;c.position={service_ui::queue(0).x,service_ui::queue(0).z};w.characters_.push_back(c);w.joinCashier(w.characters_.back());}
    static void cashierQueueTests(){
        World w;
        w.spawnTimer_=10000.f;
        createGuest(w,1000);
        for(int id:{1001,1002,1003}){
            Character customer;
            customer.id=id;
            customer.position={map::entrance.x,map::entrance.z};
            w.characters_.push_back(customer);
            w.joinCashier(w.characters_.back());
        }
        const float patience=w.findCharacter(1001)->patience;
        advance(w,1);
        require(!w.findCharacter(1001)->cashierWaitStarted&&w.findCharacter(1001)->patience==patience,
                "walking from entrance does not consume wait time");
        advance(w,8);
        for(int i=0;i<4;++i){
            const auto point=w.cashierLine()[i];
            const auto* customer=w.findCharacter(1000+i);
            require(glm::length(customer->position-glm::vec2{point.x,point.z})<.05f&&customer->cashierWaitStarted,
                    "waiting customers line up behind the cashier guest");
        }
        require(w.cashierGuest()->id==1000&&w.acceptCashier(),"accept first guest in arrival order");
        advance(w,1);
        require(w.cashierGuest()&&w.cashierGuest()->id==1001,"next customer fills the empty front spot");
        require(w.findCharacter(1001)->patience<patience,"moving forward does not reset patience");

        auto* waiting=w.findCharacter(1002);
        const int waitingOrder=waiting->serviceOrder;
        waiting->patience=.05f;
        advance(w,1);
        require(w.cashierGuest()->id==1001&&w.cashierCount()==2&&
                w.orders_.find(waitingOrder)->stage==service::Stage::Cancelled,
                "a customer can leave from the middle of the line");
        require(w.findCharacter(1003)->target==glm::vec2(w.cashierLine()[1].x,w.cashierLine()[1].z),
                "customer behind fills a gap in the line");

        w.characters_.front().position={service_ui::cashier.x,service_ui::cashier.z};
        w.interact();
        require(w.orderDialog(),"front guest opens a cashier ticket");
        const int frontOrder=w.cashierGuest()->serviceOrder;
        w.findCharacter(1001)->patience=.05f;
        advance(w,1.5f);
        require(!w.orderDialog()&&w.orders_.find(frontOrder)->stage==service::Stage::Cancelled&&
                w.cashierGuest()&&w.cashierGuest()->id==1003,
                "timeout dismisses stale cashier dialog and advances the next customer");
        require(w.lostCustomers()==2&&w.lossReasons().cashier==2&&w.cashierTimeoutNotice(),
                "cashier timeouts are counted once and surfaced");

        World furnished;
        furnished.layout_.furniture[1]={6.4f,12.6f};
        furnished.syncFurniture();
        const auto obstacles=furnished.layout().obstacles();
        require(!map::segmentClear(service_ui::queue(0),service_ui::queue(3),obstacles),
                "moved table blocks the default position");
        const auto& bent=furnished.cashierLine();
        for(std::size_t i=1;i<bent.size();++i){
            require(!map::blocked(bent[i],obstacles)&&!map::route(bent[i],bent[i-1],obstacles).empty()&&
                    std::hypot(bent[i].x-bent[i-1].x,bent[i].z-bent[i-1].z)>.9f,
                    "queue follows the aisle around moved furniture");
        }
    }
    static void tutorialTests(){
        using Lesson=World::Lesson;
        World w;
        w.startTutorial();
        const float time=w.timeLeft();
        const int guest=w.tutorialGuest_;
        require(w.lesson()==Lesson::Cashier&&w.cashierGuest(), "first lesson starts at the cashier");
        advance(w,25);
        require(w.lesson()==Lesson::Cashier&&w.timeLeft()==time&&w.characters_.size()==2,
                "tutorial freezes shift and patience without spawning more guests");
        require(w.animationTime()>24.f,"weather animation continues during tutorial");
        auto movePlayer=[&](map::Point point){w.characters_.front().position={point.x,point.z};};
        movePlayer(service_ui::cashier);
        w.interact();
        require(w.orderDialog()&&w.acceptCashier()&&w.lesson()==Lesson::Stove,"tutorial accepts a real order");
        const auto* order=w.orders_.forGuest(guest);
        const int table=order->table;
        movePlayer(service_ui::stove);
        w.interact();
        require(w.cookDialog()&&w.startDish(order->dish),"tutorial starts cooking");
        advance(w,10);
        require(w.lesson()==Lesson::Pickup,"tutorial waits for cooking");
        movePlayer(service_ui::pass);
        w.interact();
        require(w.lesson()==Lesson::Deliver,"tutorial advances after pickup");
        w.characters_.front().position=w.tables_[table].position+glm::vec2{-1.05f,0.f};
        w.interact();
        require(w.lesson()==Lesson::Bill&&w.served()==0,"tutorial waits for payment after delivery");
        advance(w,8);
        require(w.lesson()==Lesson::Clean&&w.served()==1&&w.dirtyTables()==1,"tutorial waits for table cleaning");
        w.interact();
        advance(w,2);
        require(w.lesson()==Lesson::Off&&w.cleanedTables()==1&&w.timeLeft()<time,"cleaning restarts the shift clock");
        w.beginClosing(ShiftResult::Lost);
        advance(w,45);
        require(w.result()!=ShiftResult::Playing,"tutorial shift can close normally");
        const auto report=w.dailyReport();
        require(w.shiftClosingBalance()==w.openingBalance()+report.food+report.parking-report.overhead,
                "report reconciles opening and closing cash");
        const int closing=w.shiftClosingBalance();
        w.wallet_-=10;
        require(w.shiftClosingBalance()==closing,"report balance stays fixed after shift");

        World skipped;
        skipped.startTutorial();
        skipped.skipTutorial();
        advance(skipped,.5f);
        require(skipped.lesson()==Lesson::Off&&skipped.timeLeft()<time&&skipped.cashierGuest(),
                "skip resumes shift and keeps the current guest");
        skipped.restart();
        skipped.startTutorial();
        require(skipped.lesson()==Lesson::Off,"no tutorial on a later day");

        World refused;
        createGuest(refused,1000);
        refused.rejectCashier();
        require(refused.lostCustomers()==1&&refused.lossReasons().rejected==1,"report counts refusal with stock available");
        refused.economy_.stock.fill(0);
        createGuest(refused,1001);
        refused.rejectCashier();
        require(refused.lostCustomers()==2&&refused.lossReasons().stock==1,"report counts refusal due to low stock");
    }
    static void partyTests(){
        World w;
        w.restart();
        w.elapsed_=w.shiftLength()*.38f;
        w.timeLeft_=w.shiftLength()-w.elapsed_;
        w.spawnTimer_=10000.f;
        w.economy_.stock.fill(20);
        w.spawnCustomer();
        require(w.characters_.size()==2&&w.partySpawned_&&w.characters_.back().pedestrian,
                "rush brings a party on foot");
        const int guest=w.characters_.back().id;
        const int portions=w.characters_.back().portions;
        const Dish dish=w.characters_.back().dish;
        require(portions>=2&&portions<=3,"party size fits one table");
        for(int i=0;i<2200&&!w.cashierGuest();++i)w.update(1.f/60.f);
        require(w.cashierGuest()&&w.cashierGuest()->id==guest&&w.acceptCashier(),"party reaches cashier and accepts a ticket");
        const int table=w.findCharacter(guest)->seat;
        const auto before=w.economy_.stock;
        const auto need=economy::requirements(static_cast<int>(dish),portions);
        require(w.startDish(static_cast<int>(dish)),"start party batch");
        for(int i=0;i<economy::count;++i)require(w.economy_.stock[i]==before[i]-need[i],"party consumes full recipe");
        advance(w,18);
        auto& player=w.characters_.front();
        player.position={service_ui::pass.x,service_ui::pass.z};
        w.interact();
        require(w.playerCarry()>=0,"pick up party order");
        player.position=w.tables_[table].position+glm::vec2{0.f,1.8f};
        w.interact();
        advance(w,10);
        require(w.servedParties()==1&&w.coins()==dishPrice(dish)*portions&&w.tables_[table].dirtyPortions==portions,
                "party pays and leaves tableware per person");
        w.interact();
        advance(w,3);
        require(w.tables_[table].dirtyPortions==0&&w.cleanedTables()==1,"party table cleaning clears all dishes");

        World littleStock;
        littleStock.restart();
        littleStock.elapsed_=littleStock.shiftLength()*.38f;
        littleStock.economy_.stock={0,0,0,0,0,1,1};
        littleStock.spawnCustomer();
        require(!littleStock.partySpawned_,"low stock keeps single-customer arrivals available");
    }
    static void blackoutTests(){
        World w;
        w.restart();
        w.spawnTimer_=10000.f;
        const float start=w.shiftLength()*progression::blackoutStart;
        const float end=w.shiftLength()*progression::blackoutEnd;
        w.elapsed_=start-.5f;
        w.timeLeft_=w.shiftLength()-w.elapsed_;
        require(!w.powerOut()&&w.kitchenRate()==1.f,"power works before the outage");
        createGuest(w,2000,Dish::Sate);
        require(w.acceptCashier()&&w.startDish(int(Dish::Sate)),"cook before power cuts");
        const int order=w.findCharacter(2000)->serviceOrder;
        w.update(1.f);
        require(w.powerOut()&&w.blackoutRemaining()>10.f&&
                std::abs(w.orders_.find(order)->remaining-5.4f)<.001f,"blackout slows existing cooking");
        const auto stock=w.economy_.stock;
        w.elapsed_=end-.5f;
        w.update(1.f);
        require(!w.powerOut()&&w.powerRestoredNotice()&&w.blackoutRemaining()==0.f&&
                std::abs(w.orders_.find(order)->remaining-4.4f)<.001f,"power restores normal cooking speed");
        advance(w,10);
        require(w.orders_.find(order)->stage==service::Stage::Ready&&w.economy_.stock==stock,
                "outage preserves ticket and ingredients");
        require(progression::event(1,start+1.f)==progression::Event::None&&
                progression::event(5,start+1.f)==progression::Event::Blackout,"outage follows the shift schedule");
    }
    static void run(){
        {
            World closing;
            closing.spawnTimer_=10000.f;
            createGuest(closing,9000);
            require(closing.acceptCashier(),"closing test keeps one accepted order");
            createGuest(closing,9001);
            closing.beginClosing(ShiftResult::Lost);
            advance(closing,.1f);
            require(closing.lossReasons().closing==1&&closing.closingRemaining()>0.f,"closing counts guest still at cashier");
            advance(closing,night::closingGrace+1.f);
            require(closing.lossReasons().closing==2&&closing.lostCustomers()==2&&closing.orders_.drained(),
                    "closing counts an unfinished ticket once");
        }
        cashierQueueTests();
        tutorialTests();
        partyTests();
        blackoutTests();
        require(shift_ui::blocks(20,550,shift_ui::Panel::None),"active kitchen blocks clicks");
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
        require(!w.kitchenActive()&&w.cashierStockReady()&&w.cashierTableReady()&&w.canAcceptGuest()&&w.acceptCashier(),"cashier accepts");
        require(w.kitchenActive()&&!w.cashierTableReady(),"pending ticket shows kitchen and holds the last table");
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
        require(w.shiftWages()==service_ui::wage[0]+service_ui::wage[1]+service_ui::wage[2],"report separates wages from other overhead");
        w.beginClosing(ShiftResult::Lost);advance(w,100);require(w.result()!=ShiftResult::Playing&&w.orders_.drained(),"closing resolves all jobs");
    }
};
}
int main(){try{warva::WorldMergeTest::run();}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}std::cout<<"V3 service, navigation, workers, payment and cleaning passed\n";}

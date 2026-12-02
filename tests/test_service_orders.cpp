#include "ServiceOrders.h"
#include "NightShift.h"
#include "ServiceUI.h"
#include "ShiftHUD.h"
#include "Progression.h"
#include <iostream>
#include <stdexcept>
#include <limits>
using namespace warva;
using service::Stage;
static int checks=0;
static void require(bool ok,const char* msg){++checks;if(!ok)throw std::runtime_error(msg);}
int main(){try{
    economy::State inv;inv.startDay(1);inv.stock={1,1,1,1,1,2,2};inv.specialUnlocked=true;
    service::OrderBook book;int cash=150;
    auto a=book.request(10,0,inv),b=book.request(11,1,inv),c=book.request(12,4,inv);
    require(a>=0&&b>=0&&c>=0,"request");
    require(book.request(10,0,inv)<0,"duplicate guest");
    require(book.request(13,5,inv)<0,"bad dish");
    auto stock=inv.stock;
    require(book.accept(a,0,inv),"cashier accept");
    require(!book.accept(a,0,inv),"duplicate accept");
    require(inv.stock==stock&&inv.today.ingredients==0,"accept only reserves");
    require(!book.canAccept(1,inv)&&!book.accept(b,1,inv),"shared egg cannot oversell");
    require(book.reserved()[1]==1,"reserved egg");
    require(!book.accept(c,0,inv),"table cannot be assigned twice");
    require(book.accept(c,1,inv)&&book.reserved()[6]==2,"special reserves two sugar");
    require(!book.canAccept(3,inv),"special sugar reserved");
    require(book.startCook(1,3,1,inv)<0,"no accepted order for requested dish");
    require(book.startCook(0,4,1,inv)==a,"manual start");
    require(inv.stock[0]==0&&inv.stock[1]==0&&inv.today.ingredients==7,"consume once");
    require(book.startCook(0,4,2,inv)<0,"duplicate start");
    require(book.startCook(4,3,1,inv)<0,"single stove occupied");
    require(book.startCook(4,3,2,inv)==c,"second stove");
    require(inv.stock[6]==0&&inv.stock[5]==1&&inv.today.ingredients==11,"special exact cost");
    require(!book.pickup(a,20),"raw food cannot be picked up");
    book.tick(std::numeric_limits<float>::quiet_NaN());
    require(book.find(a)->remaining==4,"ignore invalid tick");
    book.tick(2,.5f);require(book.find(a)->remaining==3&&book.find(c)->remaining==2,"slow cooking");
    book.tick(3);require(book.find(a)->stage==Stage::Ready&&book.find(c)->stage==Stage::Ready,"both ready");
    require(book.pickup(a,20)&&!book.pickup(a,21),"one carrier per food");
    require(!book.pickup(c,20)&&book.pickup(c,21),"one food per worker");
    require(!book.deliver(a,20,10,0),"must wait until seated");
    require(!book.seat(a,10,1)&&book.seat(a,10,0),"seat identity");
    require(!book.deliver(a,21,10,0)&&!book.deliver(a,20,12,1),"wrong worker or guest");
    require(book.deliver(a,20,10,0)&&cash==150,"delivery not payment");
    require(!book.settle(a,20,inv,cash),"must finish eating");
    require(book.finishEating(a)&&book.settle(a,20,inv,cash),"pay once");
    require(!book.settle(a,20,inv,cash)&&cash==169&&inv.today.food==20&&inv.today.overhead==1,"no duplicate revenue");
    require(!book.tableHeld(0),"order releases table; World marks dirty");
    require(book.putBack(c,21)&&book.pickup(c,20),"return to pass then reassign");
    require(book.cancel(c)&&book.carriedBy(20)<0&&!book.tableHeld(1),"cancel frees worker and table");
    require(inv.stock[6]==0&&inv.today.ingredients==11,"cooked food not refunded");
    book.beginClosing();require(book.find(b)->stage==Stage::Cancelled&&book.request(14,0,inv)<0,"close rejects arrivals");
    require(book.drained()&&book.reset()&&!book.closing(),"reset drained shift");
    inv.stock={2,2,0,0,0,0,0};
    a=book.request(30,0,inv);b=book.request(31,0,inv);
    require(book.accept(b,1,inv)&&book.accept(a,0,inv),"accept tickets in order");
    require(book.startCook(0,4,2,inv)==b,"FIFO acceptance not arrival");
    require(!book.reset(),"active jobs cannot reset silently");
    require(book.cancel(a)&&book.reserved()[1]==0&&inv.stock[1]==1,"cancel before cook releases reservation");
    require(book.canAccept(0,inv),"released stock can be used");
    book.beginClosing();book.cancelUnserved();require(book.drained(),"deadline cleanup");
    // The player may hold four independent order IDs, not four copies of one meal.
    require(book.reset(),"hotbar reset");inv=economy::State{};inv.stock.fill(20);
    std::array<int,5> ids{};
    for(int i=0;i<5;++i){ids[i]=book.request(200+i,0,inv);require(book.accept(ids[i],i,inv)&&book.seat(ids[i],200+i,i),"hotbar accept");require(book.startCook(0,1,1,inv)==ids[i],"hotbar cook");book.tick(1);}
    for(int i=0;i<4;++i)require(book.pickup(ids[i],8,i)&&book.carriedBy(8,i)==ids[i],"four distinct slots");
    require(!book.pickup(ids[4],8,4)&&!book.pickup(ids[4],8,0)&&!book.pickup(ids[0],9),"full / invalid / duplicate");
    require(book.putBack(ids[2],8)&&book.carriedBy(8,2)<0&&book.carriedBy(8,1)==ids[1],"return only selected slot");
    require(book.pickup(ids[4],8,2)&&book.deliver(ids[4],8,204,4)&&book.carriedBy(8,2)<0,"deliver selected slot");
    require(book.finishEating(ids[4])&&book.settle(ids[4],20,inv,cash),"settle selected order");
    require(book.cancel(ids[0])&&book.carriedBy(8,0)<0&&book.carriedBy(8,3)==ids[3],"cancel frees correct slot");
    book.cancelUnserved();require(book.drained(),"clear remaining slots");

    require(book.reset(),"party reset");
    inv=economy::State{};inv.specialUnlocked=true;inv.stock={0,0,0,0,0,3,5};cash=100;
    require(book.request(90,4,inv,0)<0&&book.request(90,4,inv,4)<0,"invalid party sizes");
    const int party=book.request(90,4,inv,3);
    require(!book.accept(party,0,inv)&&book.reserved()[6]==0,"cannot reserve a partial party order");
    inv.stock[6]=6;
    require(book.accept(party,0,inv)&&book.reserved()[5]==3&&book.reserved()[6]==6,"party reserves every portion");
    require(!book.canAccept(3,inv),"single ticket cannot use a party reservation");
    require(book.startCook(4,3,1,inv)==party&&inv.stock[5]==0&&inv.stock[6]==0&&inv.today.ingredients==12,
            "batch consumes exact ingredients once");
    book.tick(3);
    require(book.find(party)->stage==Stage::Cooking,"batch takes longer than a single portion");
    book.tick(3);
    require(book.seat(party,90,0)&&book.pickup(party,1)&&book.deliver(party,1,90,0),"party uses one table and tray");
    require(book.finishEating(party)&&book.settle(party,14,inv,cash)&&!book.settle(party,14,inv,cash),
            "party pays exactly once");
    require(inv.today.food==42&&inv.today.overhead==3&&cash==139,"party bill and costs scale with portions");

    // V4.4 unpaid departures and deterministic night scheduler.
    for(int stage=0;stage<=7;++stage){
        service::OrderBook b;economy::State e;e.stock.fill(20);int wallet=100;
        const int id=b.request(1,0,e);require(id>=0,"fear request");
        if(stage>=1)require(b.accept(id,0,e)&&b.seat(id,1,0),"fear accept");
        if(stage>=2)require(b.startCook(0,1,1,e)==id,"fear cook");
        if(stage>=3)b.tick(1);
        if(stage>=4)require(b.pickup(id,5,2),"fear pickup");
        if(stage>=5)require(b.deliver(id,5,1,0),"fear deliver");
        if(stage>=6)require(b.finishEating(id),"fear bill");
        if(stage>=7)require(b.settle(id,20,e,wallet),"fear already paid");
        const int cashBefore=wallet,foodBefore=e.today.food;const auto stockBefore=e.stock;
        require(b.abandonUnpaid(id)==(stage<7),"abandon unpaid only");
        require(b.drained()&&b.carriedBy(5,2)<0&&!b.tableHeld(0),"fear releases ticket slot and table");
        require(e.stock==stockBefore&&wallet==cashBefore&&e.today.food==foodBefore,"no refund or duplicate payment");
        require(!b.abandonUnpaid(id)&&!b.settle(id,20,e,wallet),"terminal order cannot change");
    }
    for(int day=1;day<=365;++day)for(float length:{120.f,180.f,600.f}){
        require(progression::event(day,length*.18f,length)!=progression::Event::None,"first event guaranteed");
        require(progression::event(day,length*.38f,length)==progression::Event::Rush,"rush guaranteed");
        require(progression::event(day,length*.54f,length)==progression::Event::None,"event gap");
    }
    for(int i=0;i<500;++i){night::Shift n;require(n.minutes(0,night::normalDuration)==480,"opening");
        require(n.ask()&&!n.ask()&&n.minutes(999,night::normalDuration)==1260,"one decision");
        require(!n.advance(night::duration)&&n.extend()&&!n.extend(),"freeze then extend once");
        require(!n.advance(night::duration/2)&&n.minutes(night::normalDuration,night::normalDuration)==1350,"overtime midpoint");
        require(n.advance(night::duration/2)&&n.minutes(night::normalDuration,night::normalDuration)==1440,"midnight");n.finish(night::normalDuration,night::normalDuration);
        require(n.minutes(9999,night::normalDuration)==1440&&!n.ask()&&!n.extend(),"frozen close");
    }
    require(night::sun(720)>night::sun(990)&&night::sun(990)>night::sun(1080)&&night::sun(1080)>night::sun(1260),"light contrast");
    for(unsigned r=0;r<100;++r){require(night::ghostRoll(r,0,0)==(r<75),"ghost probability");require(!night::ghostRoll(r,2,0)&&!night::ghostRoll(r,0,6),"ghost caps");require(night::scared(r,3)==(r<55)&&!night::scared(r,4),"fear radius");}

    require(night::normalDuration==180.f&&night::duration==60.f&&night::closingGrace==20.f,"timing");
    require(shift_ui::blocks(20,550,shift_ui::Panel::None),"quick kitchen click exclusion");
    require(!shift_ui::blocks(700,590,shift_ui::Panel::None),"no invisible prompt hitbox");
    require(!shift_ui::bubbleVisible({20,550,50,580},shift_ui::Panel::None),"quick kitchen bubble exclusion");
    require(!shift_ui::blocks(20,550,shift_ui::Panel::None,false,false)&&
            shift_ui::bubbleVisible({20,550,50,580},shift_ui::Panel::None,false,false),"idle kitchen leaves map visible");
    require(shift_ui::bubbleVisible({680,582,710,612},shift_ui::Panel::None),"old prompt region available");
    const map::Point center{8,12};std::vector<map::Rect> obstacles{{7.4f,11.4f,8.6f,12.6f}};
    for(int i=0;i<360;++i){float a=i*3.14159265f/180.f;
        map::Point near{8+1.65f*std::cos(a),12+1.65f*std::sin(a)},far{8+2.2f*std::cos(a),12+2.2f*std::sin(a)};
        require(service_ui::tableDeliveryReach(near,center,obstacles),"any direction from reachable side");
        require(!service_ui::tableDeliveryReach(far,center,obstacles),"no remote delivery");}
    obstacles.push_back({6.8f,11.f,7.f,13.f});
    require(!service_ui::tableDeliveryReach({6.15f,12},center,obstacles),"cannot deliver through wall");
    require(!service_ui::tableDeliveryReach(center,center,obstacles),"inside table blocked");
    require(!service_ui::tableDeliveryReach({NAN,12},center,obstacles),"reject invalid coordinate");
    for(int n:{0,8,20,40,70}){progression::State p;p.served=n;require(p.target()==60+10*(p.level()-1),"new target scaling");}

    require(!shift_ui::blocks(30,490,shift_ui::Panel::None,false),"hidden dirty panel does not block input");
    require(shift_ui::blocks(30,490,shift_ui::Panel::None,true),"visible dirty panel blocks input");
    require(!shift_ui::bubbleVisible({30,490,60,510},shift_ui::Panel::None,true),"dirty panel excludes bubbles");
    require(shift_ui::blocks(30,610,shift_ui::Panel::None,true,false)&&
            !shift_ui::blocks(30,490,shift_ui::Panel::None,true,false),"dirty card moves to footer when kitchen is idle");
    int viral=0,royal=0,gas=0,rain=0;
    for(int day=1;day<=10000;++day){
        require(night::ghostStyle(17,day,0)!=night::ghostStyle(17,day,1),"first two ghost types differ");
        auto first=progression::event(day,180.f*.18f,180.f);
        viral+=first==progression::Event::Viral;royal+=first==progression::Event::Royal;
        gas+=progression::event(day,180.f*.72f,180.f)==progression::Event::Gas;rain+=progression::rainy(day);
    }
    require(viral+royal==10000&&viral>4700&&viral<5300,"50/50 first events");
    require(gas>2700&&gas<3300&&rain>2700&&rain<3300,"30 percent gas and rain");
    for(unsigned roll=0;roll<100;++roll){
        progression::State d;int money=100;require(d.buyDukun(money)&&money==0,"hire 100 K");
        d.dukunDuel(roll);require(bool(d.dukunInjured)==(roll<25),"25 percent injury");
        require(night::dukunWins(roll)==(roll<85),"85 percent win");
        money=20;if(d.dukunInjured)require(d.healDukun(money)&&money==0&&d.dukunReady(),"20 K treatment");
    }

    // Stress: all five recipes, one and two stoves, repeated shifts.
    for(int i=0;i<500;++i){
        require(book.reset(),"stress reset");inv=economy::State{};inv.specialUnlocked=true;cash=0;
        const int dish=i%5;auto id=book.request(100,dish,inv);
        require(book.accept(id,0,inv)&&book.seat(id,100,0),"stress accept and seat");
        require(book.startCook(dish,2.f,1+i%2,inv)==id,"stress cooking");
        book.tick(2.f);require(book.pickup(id,1)&&book.deliver(id,1,100,0),"stress service");
        require(book.finishEating(id)&&book.settle(id,20,inv,cash)&&book.drained(),"stress settlement");
        require(economy::valid(inv),"valid stock");
    }
    std::cout<<"PASS: "<<checks<<" assertions, 500 repeated shift cycles\n";
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}

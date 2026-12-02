#pragma once
// WARVA service V3 domain core. Integrate into World only once; do not run
// legacy automatic ordering, consumption or billing alongside this book.
#include "Economy.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace warva::service {
enum class Stage { Requested, Accepted, Cooking, Ready, Carrying, Eating, Billing, Paid, Cancelled };
struct Order {
    int id=-1, guest=-1, dish=-1, table=-1, carrier=-1;
    int ticket=-1, carrierSlot=-1;
    Stage stage=Stage::Requested;
    float remaining=0;
    bool seated=false;
};
inline bool terminal(Stage s){return s==Stage::Paid||s==Stage::Cancelled;}
class OrderBook {
    std::vector<Order> orders_;
    int next_=0, nextTicket_=0;
    bool closing_=false;
    Order* edit(int id){for(auto& o:orders_)if(o.id==id)return &o;return nullptr;}
    static std::array<int,economy::count> need(int dish){
        std::array<int,economy::count> n{};
        auto r=economy::recipes[dish]; ++n[r[0]]; ++n[r[1]]; if(dish==4)++n[6]; return n;
    }
public:
    const std::vector<Order>& orders() const{return orders_;}
    const Order* find(int id)const{for(const auto& o:orders_)if(o.id==id)return &o;return nullptr;}
    const Order* forGuest(int guest)const{for(const auto& o:orders_)if(o.guest==guest)return &o;return nullptr;}
    std::array<int,economy::count> reserved()const{
        std::array<int,economy::count> n{};
        for(const auto& o:orders_)if(o.stage==Stage::Accepted){auto r=need(o.dish);for(int i=0;i<economy::count;++i)n[i]+=r[i];}
        return n;
    }
    bool canAccept(int dish,const economy::State& inv)const{
        if(!inv.available(dish))return false;
        auto n=reserved(), r=need(dish);
        for(int i=0;i<economy::count;++i)if(n[i]+r[i]>inv.stock[i])return false;
        return true;
    }
    bool tableHeld(int table)const{
        if(table<0)return false;
        for(const auto& o:orders_)if(!terminal(o.stage)&&o.table==table)return true;
        return false;
    }
    int request(int guest,int dish,const economy::State& inv){
        if(closing_||guest<0||forGuest(guest)||dish<0||dish>=inv.menuCount())return -1;
        Order o;o.id=next_++;o.guest=guest;o.dish=dish;orders_.push_back(o);return o.id;
    }
    // World must also check physical cashier range, FIFO cashier queue and clean table.
    bool accept(int id,int cleanTable,const economy::State& inv){
        auto* o=edit(id);
        if(closing_||!o||o->stage!=Stage::Requested||cleanTable<0||tableHeld(cleanTable)||!canAccept(o->dish,inv))return false;
        o->table=cleanTable;o->stage=Stage::Accepted;o->ticket=nextTicket_++;return true;
    }
    bool seat(int id,int guest,int table){
        auto* o=edit(id);
        if(!o||o->guest!=guest||o->table!=table||o->stage==Stage::Requested||terminal(o->stage))return false;
        o->seated=true;return true;
    }
    int cookingCount()const{int n=0;for(const auto& o:orders_)n+=o.stage==Stage::Cooking;return n;}
    int waitingCount(int dish)const{int n=0;for(const auto& o:orders_)n+=o.stage==Stage::Accepted&&o.dish==dish;return n;}
    // Both manual and automatic cooks call this. FIFO per selected dish.
    // Cooking duration supplied by existing dishCook(); speed applied in tick.
    int startCook(int dish,float seconds,int stoveCapacity,economy::State& inv){
        if(!std::isfinite(seconds)||seconds<=0||stoveCapacity<1||stoveCapacity>2||cookingCount()>=stoveCapacity)return -1;
        Order* next=nullptr;
        for(auto& o:orders_)if(o.stage==Stage::Accepted&&o.dish==dish&&(!next||o.ticket<next->ticket))next=&o;
        if(!next||!inv.consume(dish))return -1;
        next->stage=Stage::Cooking;next->remaining=seconds;return next->id;
    }
    void tick(float dt,float rate=1.f){
        if(!std::isfinite(dt)||!std::isfinite(rate)||dt<=0||rate<=0)return;
        for(auto& o:orders_)if(o.stage==Stage::Cooking){
            o.remaining=std::max(0.f,o.remaining-dt*rate);
            if(o.remaining==0.f)o.stage=Stage::Ready;
        }
    }
    int carriedBy(int worker,int slot=0)const{for(const auto& o:orders_)if(o.stage==Stage::Carrying&&o.carrier==worker&&o.carrierSlot==slot)return o.id;return -1;}
    bool pickup(int id,int worker,int slot=0){
        auto* o=edit(id);if(worker<0||slot<0||slot>=4||!o||o->stage!=Stage::Ready||carriedBy(worker,slot)>=0)return false;
        o->stage=Stage::Carrying;o->carrier=worker;o->carrierSlot=slot;return true;
    }
    bool putBack(int id,int worker){
        auto* o=edit(id);if(!o||o->stage!=Stage::Carrying||o->carrier!=worker)return false;
        o->stage=Stage::Ready;o->carrier=-1;o->carrierSlot=-1;return true;
    }
    bool deliver(int id,int worker,int guest,int table){
        auto* o=edit(id);
        if(!o||o->stage!=Stage::Carrying||o->carrier!=worker||o->guest!=guest||o->table!=table||!o->seated)return false;
        o->stage=Stage::Eating;o->carrier=-1;o->carrierSlot=-1;return true;
    }
    bool finishEating(int id){auto* o=edit(id);if(!o||o->stage!=Stage::Eating)return false;o->stage=Stage::Billing;return true;}
    // World applies tip, EXP, served++, reputation, and dirty table only if true.
    // Supply the price from dishPrice(), not untrusted UI text.
    bool settle(int id,int price,economy::State& inv,int& wallet){
        auto* o=edit(id);if(!o||o->stage!=Stage::Billing||price<=0||price>1000)return false;
        inv.sold(price,wallet);o->stage=Stage::Paid;return true;
    }
    bool cancel(int id){
        auto* o=edit(id);
        if(!o||terminal(o->stage)||o->stage==Stage::Eating||o->stage==Stage::Billing)return false;
        // Accepted reservations disappear automatically; cooked ingredients are never refunded.
        o->stage=Stage::Cancelled;o->carrier=-1;o->carrierSlot=-1;o->remaining=0;return true;
    }
    // Fleeing after delivery is unpaid: no settlement and no ingredient refund.
    bool abandonUnpaid(int id){
        auto* o=edit(id);if(!o||terminal(o->stage))return false;
        if(o->stage!=Stage::Eating&&o->stage!=Stage::Billing)return cancel(id);
        o->stage=Stage::Cancelled;o->carrier=-1;o->carrierSlot=-1;o->remaining=0;return true;
    }
    void beginClosing(){closing_=true;for(auto& o:orders_)if(o.stage==Stage::Requested)cancel(o.id);}
    void cancelUnserved(){for(auto& o:orders_)cancel(o.id);}
    bool drained()const{for(const auto& o:orders_)if(!terminal(o.stage))return false;return true;}
    bool reset(){if(!drained())return false;orders_.clear();next_=nextTicket_=0;closing_=false;return true;}
    bool closing()const{return closing_;}
};
} // namespace warva::service

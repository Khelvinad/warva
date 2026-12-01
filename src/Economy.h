#pragma once
#include "AdvancedParking.h"
#include <array>
#include <algorithm>
#include <istream>
#include <ostream>
namespace warva::economy {
constexpr int count=7, maxStock=999, maxMoney=100000000, initialCash=150, serviceCost=1, parkingCoins=2;
inline constexpr std::array<const char*,count> names{"BERAS","TELUR","MI","AYAM","BUMBU","KOPI","GULA"};
inline constexpr std::array<int,count> prices{4,3,3,8,2,2,1};
inline constexpr std::array<int,count> starter{8,14,6,5,5,6,6};
// Recipe indices must match Dish: NasiGoreng, MieGoreng, Sate, Kopi.
inline constexpr std::array<std::array<int,2>,5> recipes{{{{0,1}},{{2,1}},{{3,4}},{{5,6}},{{5,6}}}};
struct Report {
    int day=0, food=0, parking=0, ingredients=0, overhead=0, purchases=0, stockLost=0;
    int profit()const{return food+parking-ingredients-overhead;}
};
inline bool validReport(const Report& r){
    if(r.day<0||r.day>1000000)return false;
    for(int n:{r.food,r.parking,r.ingredients,r.overhead,r.purchases,r.stockLost})if(n<0||n>maxMoney)return false;
    return true;
}
struct State {
    std::array<int,count> stock=starter;
    int prepPurchases=0;
    int motorRate=parking::motorDefault,carRate=parking::carDefault;
    Report last{},today{};
    bool specialUnlocked=false;
    int menuCount()const{return specialUnlocked?5:4;}
    bool available(int dish)const{
        if(dish<0||dish>=menuCount())return false;
        auto r=recipes[dish];return stock[r[0]]>0&&stock[r[1]]>(dish==4?1:0);
    }
    int availableMenus()const{int n=0;for(int i=0;i<menuCount();++i)n+=available(i);return n;}
    int aidRecipe(int cash)const{
        if(availableMenus()!=0)return -1;
        int best=-1,missing=9999;
        for(int i=0;i<4;++i){int cost=0;for(int id:recipes[i])if(stock[id]==0)cost+=prices[id];if(cost<missing){missing=cost;best=i;}}
        return cash<missing?best:-1;
    }
    bool aid(int cash){int d=aidRecipe(cash);if(d<0)return false;for(int i:recipes[d])if(stock[i]==0)stock[i]=1;return true;}
    int choose(int preferred)const{if(preferred<0||preferred>=menuCount())return -1;for(int i=0;i<menuCount();++i){int d=(preferred+i)%menuCount();if(available(d))return d;}return -1;}
    bool consume(int dish){if(!available(dish))return false;auto r=recipes[dish];--stock[r[0]];--stock[r[1]];today.ingredients+=prices[r[0]]+prices[r[1]];if(dish==4){--stock[6];today.ingredients+=prices[6];}return true;}
    bool canBuy(int i,int qty,int cash)const{return i>=0&&i<count&&qty>0&&qty<=maxStock-stock[i]&&cash>=qty*prices[i]&&prepPurchases<=maxMoney-qty*prices[i];}
    bool buy(int i,int qty,int& cash){if(!canBuy(i,qty,cash))return false;int cost=qty*prices[i];stock[i]+=qty;cash-=cost;prepPurchases+=cost;return true;}
    void startDay(int day){today={};today.day=day;}
    void sold(int price,int& cash){today.food+=price;today.overhead+=serviceCost;cash=std::min(maxMoney,cash+price-serviceCost);}
    void paidParking(int& cash,int fee=parkingCoins){today.parking+=fee;cash=std::min(maxMoney,cash+fee);}
    Report report()const{auto r=today;r.purchases=prepPurchases;return r;}
    State checkpoint(bool next)const{auto s=*this;if(next){s.last=report();s.prepPurchases=0;}s.today={};return s;}
};
inline bool valid(const State& s){for(int n:s.stock)if(n<0||n>maxStock)return false;return parking::validRates(s.motorRate,s.carRate)&&s.prepPurchases>=0&&s.prepPurchases<=maxMoney&&validReport(s.last);}
inline bool read(std::istream& f,State& s){State t;for(auto& n:t.stock)if(!(f>>n))return false;auto& r=t.last;if(!(f>>t.prepPurchases>>r.day>>r.food>>r.parking>>r.ingredients>>r.overhead>>r.purchases>>r.stockLost)||!valid(t))return false;s=t;return true;}
inline void write(std::ostream& f,const State& s){for(auto n:s.stock)f<<n<<' ';auto r=s.last;f<<s.prepPurchases<<' '<<r.day<<' '<<r.food<<' '<<r.parking<<' '<<r.ingredients<<' '<<r.overhead<<' '<<r.purchases<<' '<<r.stockLost<<'\n';}
} // namespace warva::economy

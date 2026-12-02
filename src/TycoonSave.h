#pragma once
#include "ModularMap.h"
#include "Economy.h"
#include "Progression.h"
#include "ServiceUI.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>

namespace warva::tycoon {
constexpr int buyPrice=25, sellPrice=12, maxMoney=100000000;
struct Save { map::Layout layout; int day=1, wallet=0, choice=0; bool queue=true; economy::State inventory{}; progression::State progression{}; };
inline const char* layoutError(const map::Layout& layout) {
    if(layout.furniture.empty() || layout.furniture.size()>static_cast<unsigned>(layout.tableCapacity())) return "JUMLAH MEJA TIDAK VALID";
    auto bare=layout; bare.furniture.clear(); auto base=bare.obstacles();base.push_back(map::counter); // do not place tables in work aisle
    for(auto p:layout.furniture){
        if(!std::isfinite(p.x)||!std::isfinite(p.z)||p.x<3.1f||p.x>11.4f||p.z<(layout.moreDining?4.1f:9.1f)||p.z>14.5f) return "DI LUAR AREA WARUNG";
        for(float dx:{-.85f,0.f,.85f}) for(float dz:{-.85f,0.f,.85f})
            if(map::blocked({p.x+dx,p.z+dz},base,.05f))return "TERLALU DEKAT DINDING / DAPUR";
    }
    for(unsigned i=0;i<layout.furniture.size();++i)for(unsigned j=0;j<i;++j){
        auto a=layout.furniture[i],b=layout.furniture[j];
        if(std::abs(a.x-b.x)<2.1f && std::abs(a.z-b.z)<2.4f)return "TERLALU DEKAT MEJA LAIN";
    }
    const auto blocks=layout.obstacles();
    auto reachable=[&](map::Point a,map::Point b){return !map::blocked(a,blocks)&&!map::route(a,b,blocks).empty();};
    if(!reachable(map::home,map::entrance))return "JALUR PELAYAN KE PINTU TERHALANG";
    if(!reachable(map::home,service_ui::cashier)||!reachable(service_ui::waiterIdle,map::home)||
       !reachable(service_ui::cashier,service_ui::stove)||!reachable(service_ui::stove,service_ui::pass)||
       !reachable(service_ui::pass,service_ui::cashier))return "JALUR STASIUN TERHALANG";
    const auto queue=service_ui::cashierLine(blocks);
    for(int i=0;i<service_ui::queueCapacity;++i){
        if(!reachable(map::entrance,queue[i])||(i>0&&!reachable(queue[i],queue[i-1])))return "JALUR ANTRE KASIR TERHALANG";
    }
    for(auto p:layout.furniture){
        map::Point seat{p.x,p.z+.95f}, serve{p.x,p.z+1.8f};
        if(!reachable(map::entrance,seat)||!reachable(map::home,serve)||!reachable(seat,map::entrance))return "JALUR KE KURSI / PELAYAN TERHALANG";
        for(int i=0;i<layout.slotCount();++i){
            auto slot=map::slots[i];map::Point mount{slot.x,slot.z+1.3f}, wait{map::pay.x-1.1f*float(i+1),map::pay.z};
            if(!reachable(mount,seat)||!reachable(seat,wait)||!reachable(wait,map::pay)||!reachable(map::pay,mount)||!reachable(seat,mount))return "JALUR PELANGGAN KE PARKIR TERHALANG";
        }
    }
    return nullptr;
}
inline bool validLayout(const map::Layout& l){return layoutError(l)==nullptr;}
inline std::filesystem::path path(){
#ifdef _WIN32
    const wchar_t* data=_wgetenv(L"LOCALAPPDATA");if(data&&*data)return std::filesystem::path(data)/L"WARVA"/L"business-v1.txt";
#else
    const char* data=std::getenv("XDG_DATA_HOME");if(data&&*data)return std::filesystem::path(data)/"warva"/"business-v1.txt";
    const char* home=std::getenv("HOME");if(home&&*home)return std::filesystem::path(home)/".local/share/warva/business-v1.txt";
#endif
    return {};
}
inline bool read(Save& out){
    auto p=path();if(p.empty())return false;std::ifstream f(p);std::string magic;
    Save s;int d=0,park=0,q=0,n=0;
    if(!(f>>magic>>s.day>>s.wallet>>s.choice>>d>>park>>q>>n)||(magic!="WARVA_BUSINESS_V1"&&magic!="WARVA_BUSINESS_V2"&&magic!="WARVA_BUSINESS_V3"&&magic!="WARVA_BUSINESS_V4"&&magic!="WARVA_BUSINESS_V5"&&magic!="WARVA_BUSINESS_V6")||s.day<1||s.day>1000000||s.wallet<0||s.wallet>maxMoney||s.choice<0||s.choice>1||d<0||d>1||park<0||park>1||q<0||q>1||n<1||n>5)return false;
    s.layout.moreDining=d;s.layout.moreParking=park;s.queue=q;s.layout.furniture.clear();
    for(int i=0;i<n;++i){map::Point p{};if(!(f>>p.x>>p.z))return false;s.layout.furniture.push_back(p);}
    if(magic!="WARVA_BUSINESS_V1"&&!economy::read(f,s.inventory))return false;
    if((magic=="WARVA_BUSINESS_V3"||magic=="WARVA_BUSINESS_V4"||magic=="WARVA_BUSINESS_V5"||magic=="WARVA_BUSINESS_V6")&&(!(f>>s.inventory.motorRate>>s.inventory.carRate)||!economy::valid(s.inventory)))return false;
    if((magic=="WARVA_BUSINESS_V4"||magic=="WARVA_BUSINESS_V5"||magic=="WARVA_BUSINESS_V6")&&!progression::read(f,s.progression))return false;
    if((magic=="WARVA_BUSINESS_V5"||magic=="WARVA_BUSINESS_V6")&&(!(f>>s.progression.cashier>>s.progression.chef)||!progression::valid(s.progression)))return false;
    if(magic=="WARVA_BUSINESS_V6"&&(!(f>>s.progression.dukun>>s.progression.dukunInjured)||!progression::valid(s.progression)))return false;
    s.inventory.specialUnlocked=s.progression.special();
    std::string trailing;if(f>>trailing)return false;
    if(!validLayout(s.layout))return false;out=std::move(s);return true;
}
inline bool write(const Save& s){
    auto p=path();if(p.empty()||s.day<1||s.day>1000000||s.wallet<0||s.wallet>maxMoney||s.choice<0||s.choice>1||!validLayout(s.layout)||!economy::valid(s.inventory)||!progression::valid(s.progression))return false;
    std::error_code ec;std::filesystem::create_directories(p.parent_path(),ec);if(ec)return false;
    auto tmp=p;tmp+=".tmp";std::ofstream f(tmp,std::ios::trunc);
    f<<"WARVA_BUSINESS_V6\n"<<s.day<<' '<<s.wallet<<' '<<s.choice<<' '<<s.layout.moreDining<<' '<<s.layout.moreParking<<' '<<s.queue<<' '<<s.layout.furniture.size()<<'\n'<<std::setprecision(9);
    for(auto t:s.layout.furniture)f<<t.x<<' '<<t.z<<'\n';economy::write(f,s.inventory);f<<s.inventory.motorRate<<' '<<s.inventory.carRate<<'\n';progression::write(f,s.progression);f<<s.progression.cashier<<' '<<s.progression.chef<<'\n';f<<s.progression.dukun<<' '<<s.progression.dukunInjured<<'\n';f.close();if(!f)return false;
    std::filesystem::rename(tmp,p,ec);return !ec;
}
} // namespace warva::tycoon

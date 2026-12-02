#pragma once
#include "UiLayout.h"
#include "ModularMap.h"
namespace warva::service_ui {
using ui_layout::Rect;
// Inside the work aisle; pickup is on the open end of the serving counter.
inline constexpr map::Point cashier{3.80f,9.35f}, stove{5.75f,9.35f}, pass=map::home, waiterIdle{7.f,15.6f};
// Only the guest at the head enters the counter; other guests wait on the plaza.
inline constexpr map::Point queue(int i){return i==0?map::Point{4.85f,10.0f}:map::Point{7.f+1.45f*i,18.65f};}
inline constexpr int queueCapacity=4;
inline constexpr float reach=1.35f;
// Narrow counter stations use a smaller radius than a table service point.
inline constexpr float stationReach=.95f;
// Reach from any accessible side of the actual target table. Do not allow
// serving through walls, other tables or counters. Skip only the target's own collider.
inline constexpr float deliveryReach=1.90f;
inline bool tableDeliveryReach(map::Point from,map::Point center,const std::vector<map::Rect>& obstacles){
    if(!std::isfinite(from.x)||!std::isfinite(from.z)||!std::isfinite(center.x)||!std::isfinite(center.z))return false;
    if(std::hypot(from.x-center.x,from.z-center.z)>deliveryReach||map::blocked(from,obstacles))return false;
    std::vector<map::Rect> other;other.reserve(obstacles.size());
    for(auto r:obstacles){
        if(std::abs(r.x0-(center.x-.60f))<.001f&&std::abs(r.x1-(center.x+.60f))<.001f&&
           std::abs(r.z0-(center.z-.60f))<.001f&&std::abs(r.z1-(center.z+.60f))<.001f)continue;
        other.push_back(r);
    }
    return map::segmentClear(from,center,other);
}
enum class Action { None, Cashier, Cook, Pickup, Deliver, Clean, Return };
struct Interaction { Action action=Action::None; map::Point point{}; int table=-1; };
inline const char* actionLabel(Action a){switch(a){
    case Action::Cashier:return "E: Terima pesanan";
    case Action::Cook:return "E: Masak";
    case Action::Pickup:return "E: Ambil makanan";
    case Action::Deliver:return "E: Antar makanan";
    case Action::Clean:return "E: Bersihkan";
    case Action::Return:return "Q: Taruh kembali";
    default:return "";
}}

inline constexpr Rect dialog{312,190,968,530}, accept{344,436,644,496}, reject{656,436,936,496};
inline constexpr Rect kitchen{304,100,976,628}, close{904,116,952,160}, pickup{328,552,952,608};
inline constexpr Rect cookRow(int i){return {328,178+72.f*i,952,242+72.f*i};}
inline constexpr Rect hirePanel{168,72,1112,648}, hireBack{868,568,1088,624};
inline constexpr Rect hireRow(int i){return {192,166+96.f*i,1088,254+96.f*i};}
inline constexpr Rect hireButton(int i){auto r=hireRow(i);return {802,r.y+18,1064,r.bottom-18};}
inline constexpr const char* roles[]={"Kasir","Koki","Pelayan"};
inline constexpr int hirePrice[]={65,75,85}, wage[]={5,6,7};
}

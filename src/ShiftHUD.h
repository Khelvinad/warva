#pragma once
#include "UiLayout.h"
namespace warva::shift_ui {
using ui_layout::Rect;
enum class Panel { None, Kitchen, Parking, Shift };
inline constexpr Rect sales{16,16,344,120},clock{960,16,1264,112},profileCard{960,120,1264,176};
inline constexpr Rect kitchen{16,652,160,704},parkingTab{168,652,312,704},shift{320,652,448,704},prompt{464,652,1016,704},controls{1032,652,1264,704};
inline constexpr Rect hotbar{464,622,1016,704}, quickKitchen{16,530,306,640};
inline constexpr Rect dirtyPanel{16,474,306,522}, dirtyPanelIdle{16,592,306,640};
inline constexpr Rect hotbarSlot(int i){return {472+134.f*i,630,598+134.f*i,696};}
inline constexpr Rect drawer{16,280,432,640},dismiss{376,292,416,332},parkingPolicy{32,576,416,624};
inline constexpr Rect occupied[]={sales,clock,profileCard,kitchen,parkingTab,shift,hotbar,controls};
inline Rect dirtyCard(bool kitchenActive){return kitchenActive?dirtyPanel:dirtyPanelIdle;}
inline bool blocks(float x,float y,Panel p,bool dirty=false,bool kitchenActive=true){
    for(auto r:occupied)if(r.contains(x,y))return true;
    if(p!=Panel::None)return drawer.contains(x,y);
    return (kitchenActive&&quickKitchen.contains(x,y))||(dirty&&dirtyCard(kitchenActive).contains(x,y));
}
inline Rect orderBubble(float x,float y){return {x-42,y-85,x+42,y-5};}
inline bool bubbleVisible(Rect r,Panel p,bool dirty=false,bool kitchenActive=true){
    if(r.x<0||r.y<0||r.right>1280||r.bottom>720)return false;
    for(auto a:occupied)if(a.intersects(r))return false;
    if(p!=Panel::None)return !drawer.intersects(r);
    return (!kitchenActive||!quickKitchen.intersects(r))&&(!dirty||!dirtyCard(kitchenActive).intersects(r));
}
}

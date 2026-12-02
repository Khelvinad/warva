#pragma once
#include "ModularMap.h"
#include "UiLayout.h"
namespace warva::build_ui {
using ui_layout::Rect;
inline constexpr Rect buy{976,146,1108,194},sell{1116,146,1248,194},cancel{976,202,1248,250},supplier{976,298,1248,346},management{976,354,1248,402},motor{976,450,1248,498},car{976,506,1248,554},open{976,596,1248,652};
constexpr float mapX=16,mapY=64,mapEndX=944,mapEndY=668,panelX=976,panelRight=1248;
// Legacy Y keys are kept distinct for App/World dispatch; actual rectangles above own hit-testing.
constexpr float buyY=146,sellY=147,cancelY=202,supplierY=298,managementY=354,motorY=450,carY=506,openY=596,buttonH=48;
constexpr float menuX=490,menuY=296,menuW=300,menuH=54,menuStep=63;
inline bool inside(float x,float y,float a,float b,float c,float d){return Rect{a,b,c,d}.contains(x,y);}
inline bool onMap(float x,float y){return ui_layout::buildMap.contains(x,y);}
inline bool button(float x,float y,float key){
    if(key==buyY)return buy.contains(x,y);if(key==sellY)return sell.contains(x,y);
    if(key==cancelY)return cancel.contains(x,y);if(key==supplierY)return supplier.contains(x,y);
    if(key==managementY)return management.contains(x,y);if(key==motorY)return motor.contains(x,y);
    if(key==carY)return car.contains(x,y);if(key==openY)return open.contains(x,y);return false;
}
inline int menuIndex(float x,float y){for(int i=0;i<5;++i)if(inside(x,y,menuX,menuY+i*menuStep,menuX+menuW,menuY+i*menuStep+menuH))return i;return -1;}
}

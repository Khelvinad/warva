#pragma once
#include "ModularMap.h"
namespace warva::build_ui {
constexpr float mapX=0, mapY=72, mapEndX=898, mapEndY=660;
constexpr float panelX=920, panelRight=1256;
constexpr float buyY=212, sellY=270, cancelY=328, openY=570, buttonH=48;
constexpr float menuX=490, menuY=296, menuW=300, menuH=54, menuStep=63;
inline bool inside(float x,float y,float a,float b,float c,float d){return x>=a&&x<=c&&y>=b&&y<=d;}
inline bool onMap(float x,float y){return inside(x,y,mapX,mapY,mapEndX,mapEndY);}
inline bool button(float x,float y,float top){return inside(x,y,panelX,top,panelRight,top+buttonH);}
inline int menuIndex(float x,float y){for(int i=0;i<5;++i)if(inside(x,y,menuX,menuY+i*menuStep,menuX+menuW,menuY+i*menuStep+menuH))return i;return -1;}
} // namespace warva::build_ui

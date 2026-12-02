#pragma once
#include <algorithm>
namespace warva {
// Simulation-time dialogue; no rendering-side timers or repeated status text.
struct ParkingSpeech {
    enum class Line { None, Handoff, Pickup, Parked, Full };
    Line line=Line::None;
    int phase=0, waiting=0;
    float left=0.f, cooldown=0.f;
    void tick(float dt,int nextPhase,int nextWaiting,bool full,bool payment){
        dt=std::max(0.f,dt);left=std::max(0.f,left-dt);cooldown=std::max(0.f,cooldown-dt);
        Line next=Line::None;
        if(nextWaiting>waiting)next=Line::Handoff;
        else if(nextPhase!=phase&&nextPhase==1)next=Line::Pickup;
        else if(nextPhase!=phase&&nextPhase==3)next=Line::Parked;
        phase=nextPhase;waiting=nextWaiting;
        if(payment){left=0;line=Line::None;cooldown=1.f;return;}
        if(next!=Line::None&&cooldown<=0.f){line=next;left=2.4f;cooldown=3.2f;}
        (void)full; // full capacity remains in parking HUD, not permanent dialogue.
    }
    const char* text()const{
        if(left<=0.f)return "";
        switch(line){case Line::Handoff:return "Titip sini, Mas.";case Line::Pickup:return "Saya parkirkan, ya.";
        case Line::Parked:return "Sudah, Mas.";default:return "";}
    }
};
}

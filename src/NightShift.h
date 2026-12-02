#pragma once
#include <algorithm>
#include <cmath>
namespace warva::night {
inline constexpr float normalDuration=180.f, duration=60.f, closingGrace=20.f;
inline constexpr int opening=480, closing=1260, midnight=1440;
enum class Phase{Normal,Decision,Overtime,Closing};
struct Shift {
    Phase phase=Phase::Normal;
    float extra=0.f;
    int frozen=opening;
    bool extended=false;
    int minutes(float elapsed,float length)const{
        if(phase==Phase::Closing)return frozen;
        if(phase==Phase::Decision)return closing;
        if(phase==Phase::Overtime)return closing+int(std::clamp(extra/duration,0.f,1.f)*180.f);
        return opening+int(std::clamp(elapsed/std::max(1.f,length),0.f,1.f)*780.f);
    }
    bool ask(){if(phase!=Phase::Normal)return false;phase=Phase::Decision;return true;}
    bool extend(){if(phase!=Phase::Decision)return false;phase=Phase::Overtime;extended=true;extra=0;return true;}
    bool advance(float dt){if(phase!=Phase::Overtime)return false;extra=std::min(duration,extra+std::max(0.f,dt));return extra>=duration;}
    void finish(float elapsed,float length){frozen=minutes(elapsed,length);phase=Phase::Closing;}
};
inline float sun(int minute){
    constexpr int times[]={480,720,990,1080,1260,1440};
    constexpr float levels[]={.88f,1.f,.72f,.23f,.035f,.02f};
    if(minute<=times[0])return levels[0];
    for(int i=0;i<5;++i)if(minute<=times[i+1]){float a=float(minute-times[i])/float(times[i+1]-times[i]);a=a*a*(3-2*a);return levels[i]+(levels[i+1]-levels[i])*a;}
    return levels[5];
}
inline bool ghostRoll(unsigned roll,int active,int total){return active<2&&total<6&&roll%100u<75u;}
inline unsigned ghostStyle(unsigned roll,int day,int arrivals){return arrivals<2?static_cast<unsigned>((day+arrivals)&1):roll%2u;}
inline bool dukunWins(unsigned roll){return roll%100u<85u;}
inline bool scared(unsigned roll,float distance){return distance<=3.5f&&roll%100u<55u;}
}

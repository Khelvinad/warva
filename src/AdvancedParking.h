#pragma once
#include <array>
namespace warva::parking {
constexpr int carSlot=2;
constexpr int motorDefault=2,carDefault=4;
inline bool validRates(int motor,int car){return motor>=1&&motor<=5&&car>=3&&car<=9;}
inline bool compatible(int slot,bool car,bool expanded){return slot>=0&&slot<(expanded?4:2)&&(car?expanded&&slot==carSlot:slot!=carSlot);}
inline int freeSlot(const std::array<bool,4>& used,bool car,bool expanded){for(int i=0;i<4;++i)if(!used[i]&&compatible(i,car,expanded))return i;return -1;}
inline int nextRate(int value,bool car){return value>=(car?9:5)?(car?3:1):value+1;}
inline bool refuses(int rate,bool car,unsigned roll){int extra=rate-(car?6:3);return extra>0&&roll%10u<static_cast<unsigned>(extra);}
constexpr float queueX(int i){return 20.3f-1.4f*i;}
constexpr float queueZ=18.30f;
} // namespace warva::parking

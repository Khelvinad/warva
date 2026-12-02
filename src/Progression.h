#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <istream>
#include <ostream>
namespace warva::progression {
// The data describes fictional game characters, not real social groups.
struct Trait {int dish; float patience,eat; int tipChance;};
inline constexpr std::array<Trait,12> traits{{
 {0,25,2.6f,15},{3,31,5.f,15},{0,35,3.5f,25},{3,34,3.f,25},
 {1,24,2.7f,15},{0,34,3.4f,20},{2,32,3.1f,20},{1,25,2.8f,15},
 {1,27,2.8f,10},{2,33,4.f,20},{3,20,1.6f,10},{2,24,2.5f,45}}};
inline const Trait& trait(int style){return traits[std::clamp(style,0,11)];}
inline unsigned hash(unsigned n){n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);}
struct State {
 int served=0; int training=0,valet=0,assistant=0,secondStove=0,autoServe=0;
 int cookStaff=0,serviceStaff=0,cleanerStaff=0;
 std::array<int,12> loyalty{};
 int level()const{return 1+(served>=8)+(served>=20)+(served>=40)+(served>=70);}
 bool special()const{return level()>=2;}
 int target()const{return 60+15*(level()-1);}
 float regularBonus()const{return level()>=5?10.f:5.f;}
 int stoves()const{return 1+secondStove+cookStaff;}
 float cookRate()const{return training?1.25f:1.f;}
 float valetRate()const{return valet?1.25f:1.f;}
 bool regular(int style)const{return loyalty[std::clamp(style,0,11)]>=3;}
 void servedGuest(int style,bool satisfied){served=std::min(1000000,served+1);auto& n=loyalty[std::clamp(style,0,11)];n=std::clamp(n+(satisfied?1:-1),0,1000);}
 void lostGuest(int style){auto& n=loyalty[std::clamp(style,0,11)];n=std::max(0,n-1);}
 bool owned(int i)const{switch(i){case 0:return training;case 1:return valet;case 2:return assistant;case 3:return secondStove;default:return false;}}
 bool buy(int i,int& cash){if(i<0||i>=4||owned(i)||level()<requirements[i]||cash<prices[i])return false;cash-=prices[i];switch(i){case 0:training=1;break;case 1:valet=1;break;case 2:assistant=autoServe=1;break;case 3:secondStove=1;break;}return true;}
 inline static constexpr std::array<int,4> prices{60,55,85,110};
 inline static constexpr std::array<int,4> requirements{1,1,2,3};
 inline static constexpr std::array<const char*,4> names{"PELATIHAN KOKI","PELATIHAN PARKIR","ASISTEN LAYANAN","KOMPOR KEDUA"};
 inline static constexpr std::array<const char*,4> desc{"Masak 25% lebih cepat","Gerak valet 25% lebih cepat","Auto catat dan antar; 2 K / pesanan","Dua pesanan dimasak bersamaan"};
 inline static constexpr std::array<int,3> staffPrices{120,140,90};
 inline static constexpr std::array<const char*,3> staffNames{"KOKI TAMBAHAN","KASIR / PELAYAN","PETUGAS BERSIH"};
 inline static constexpr std::array<const char*,3> staffDesc{"Tambah 1 pesanan masak bersamaan","Bantu antar pesanan siap otomatis","Bersihkan meja 80% lebih cepat"};
 bool staffOwned(int role)const{if(role==0)return cookStaff!=0;if(role==1)return serviceStaff!=0;return cleanerStaff!=0;}
 bool hire(int role,int& cash){
     if(role<0||role>=3||staffOwned(role)||cash<staffPrices[role])return false;
     cash-=staffPrices[role];
     if(role==0) cookStaff=1; else if(role==1){serviceStaff=1;autoServe=1;} else cleanerStaff=1;
     return true;
 }
};
inline bool valid(const State& s){if(s.served<0||s.served>1000000)return false;for(int v:{s.training,s.valet,s.assistant,s.secondStove,s.autoServe,s.cookStaff,s.serviceStaff,s.cleanerStaff})if(v<0||v>1)return false;if(s.autoServe&&!s.assistant&&!s.serviceStaff)return false;for(int v:s.loyalty)if(v<0||v>1000)return false;return true;}
inline bool read(std::istream& f,State& out){State s;if(!(f>>s.served>>s.training>>s.valet>>s.assistant>>s.secondStove>>s.autoServe))return false;for(int& n:s.loyalty)if(!(f>>n))return false;int cook=0,service=0,cleaner=0;if(f>>cook>>service>>cleaner){s.cookStaff=cook;s.serviceStaff=service;s.cleanerStaff=cleaner;}else f.clear();if(!valid(s))return false;out=s;return true;}
inline void write(std::ostream& f,const State& s){f<<s.served<<' '<<s.training<<' '<<s.valet<<' '<<s.assistant<<' '<<s.secondStove<<' '<<s.autoServe;for(int n:s.loyalty)f<<' '<<n;f<<' '<<s.cookStaff<<' '<<s.serviceStaff<<' '<<s.cleanerStaff<<'\n';}
enum class Event{None,Rain,Viral,Gas,Haunted,Rush};

// Weather is a whole-shift mood, separate from the short business events.
// It is picked deterministically from the day so a rainy shift stays rainy
// from opening to closing instead of flickering on and off.
enum class Weather{Cerah,Panas,Hujan};
inline Weather weather(int day){
    if(day<=1)return Weather::Cerah;
    // Make the first two weather variants appear early so the tutorial run
    // teaches that weather is a real gameplay modifier, not just decoration.
    if(day==2)return Weather::Panas;
    if(day==3)return Weather::Hujan;
    const unsigned roll=hash(static_cast<unsigned>(day)*2654435761u+0x9e3779b9u)%100u;
    return roll<38u?Weather::Cerah:roll<68u?Weather::Panas:Weather::Hujan;
}
inline const char* weatherName(Weather w){switch(w){case Weather::Panas:return "PANAS";case Weather::Hujan:return "HUJAN";default:return "CERAH";}}
inline const char* weatherDescription(Weather w){switch(w){case Weather::Panas:return "Udara terik; pelanggan cepat datang";case Weather::Hujan:return "Hujan turun; kunjungan melambat, kopi diminati";default:return "Langit cerah; operasional santai";}}
inline float weatherArrival(Weather w){return w==Weather::Hujan?.62f:w==Weather::Panas?1.06f:1.f;}
inline float weatherDaylight(Weather w){return w==Weather::Hujan?.70f:w==Weather::Panas?1.04f:1.f;}

inline Event event(int day,float elapsed){
    if(elapsed>=55.f&&elapsed<85.f)return Event::Rush;
    if(elapsed<20.f||elapsed>=50.f)return Event::None;
    if(day%7==5)return Event::Haunted;
    return hash(static_cast<unsigned>(day)*239u)%2u?Event::Viral:Event::Gas;
}
inline const char* name(Event e){switch(e){case Event::Rain:return "HUJAN";case Event::Viral:return "WARUNG VIRAL";case Event::Gas:return "GAS LEMAH";case Event::Haunted:return "MALAM JUMAT";case Event::Rush:return "JAM RAMAI";default:return "NORMAL";}}
inline const char* description(Event e){switch(e){case Event::Rain:return "Kunjungan melambat; kopi diminati";case Event::Viral:return "Kunjungan lebih sering";case Event::Gas:return "Kompor 50% lebih lambat";case Event::Haunted:return "Pelanggan gaib lebih sering";case Event::Rush:return "Pelanggan datang cepat; layani pesanan siap dulu";default:return "Operasional normal";}}
inline float arrivalRate(Event e){return e==Event::Viral?1.55f:e==Event::Rush?1.38f:1.f;}
inline float eventCookRate(Event e){return e==Event::Gas?.5f:1.f;}
inline float daylight(float elapsed,float length){
    const float t=std::clamp(elapsed/std::max(1.f,length),0.f,1.f);
    const float keys[]={0.f,3.f/13.f,7.f/13.f,10.f/13.f,1.f};
    // Morning must read as daylight, not as a washed-out night. The curve
    // deliberately keeps a strong floor at dawn and reserves the deep blue
    // values for the final night segment.
    const float values[]={1.05f,1.16f,1.04f,.52f,.22f};
    float d=values[4];for(int i=0;i<4;++i)if(t<=keys[i+1]){float a=(t-keys[i])/(keys[i+1]-keys[i]);a=a*a*(3.f-2.f*a);d=values[i]+(values[i+1]-values[i])*a;break;}
    return d;
}
inline int tip(const Trait& t,float patience,bool regular,unsigned seed){if(patience<t.patience*.40f)return 0;return hash(seed)%100u<static_cast<unsigned>(t.tipChance+(regular?15:0))? (t.tipChance>=40?4:2):0;}
}

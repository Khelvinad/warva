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
 int cashier=0,chef=0;
 int dukun=0,dukunInjured=0;
 inline static constexpr int dukunPrice=100, healPrice=20;
 bool buyDukun(int& cash){if(dukun||cash<dukunPrice)return false;cash-=dukunPrice;dukun=1;return true;}
 bool healDukun(int& cash){if(!dukun||!dukunInjured||cash<healPrice)return false;cash-=healPrice;dukunInjured=0;return true;}
 bool dukunReady()const{return dukun&&!dukunInjured;}
 void dukunDuel(unsigned injuryRoll){if(dukun&&injuryRoll%100u<25u)dukunInjured=1;}
 std::array<int,12> loyalty{};
 int level()const{return 1+(served>=8)+(served>=20)+(served>=40)+(served>=70);}
 bool special()const{return level()>=2;}
 int target()const{return 60+10*(level()-1);}
 float regularBonus()const{return level()>=5?10.f:5.f;}
 int stoves()const{return 1+secondStove;}
 float cookRate()const{return training?1.25f:1.f;}
 float valetRate()const{return valet?1.25f:1.f;}
 bool regular(int style)const{return loyalty[std::clamp(style,0,11)]>=3;}
 void servedGuest(int style,bool satisfied){served=std::min(1000000,served+1);auto& n=loyalty[std::clamp(style,0,11)];n=std::clamp(n+(satisfied?1:-1),0,1000);}
 void lostGuest(int style){auto& n=loyalty[std::clamp(style,0,11)];n=std::max(0,n-1);}
 bool owned(int i)const{switch(i){case 0:return training;case 1:return valet;case 2:return assistant;case 3:return secondStove;default:return false;}}
 bool buy(int i,int& cash){if(i<0||i>=4||owned(i)||level()<requirements[i]||cash<prices[i])return false;cash-=prices[i];switch(i){case 0:training=1;break;case 1:valet=1;break;case 2:assistant=autoServe=1;break;case 3:secondStove=1;break;}return true;}
 inline static constexpr std::array<int,4> prices{60,55,85,110};
 inline static constexpr std::array<int,4> requirements{1,1,2,3};
 inline static constexpr std::array<const char*,4> names{"PELATIHAN KOKI","PELATIHAN PARKIR","DAFTAR PEGAWAI","KOMPOR KEDUA"};
 inline static constexpr std::array<const char*,4> desc{"Masak 25% lebih cepat","Gerak valet 25% lebih cepat","Antar makanan dan bersihkan meja","Dua pesanan dimasak bersamaan"};
};
inline bool valid(const State& s){if(s.served<0||s.served>1000000)return false;for(int v:{s.training,s.valet,s.assistant,s.secondStove,s.autoServe,s.cashier,s.chef,s.dukun,s.dukunInjured})if(v<0||v>1)return false;if((s.autoServe&&!s.assistant)||(s.dukunInjured&&!s.dukun))return false;for(int v:s.loyalty)if(v<0||v>1000)return false;return true;}
inline bool read(std::istream& f,State& out){State s;if(!(f>>s.served>>s.training>>s.valet>>s.assistant>>s.secondStove>>s.autoServe))return false;for(int& n:s.loyalty)if(!(f>>n))return false;if(!valid(s))return false;out=s;return true;}
inline void write(std::ostream& f,const State& s){f<<s.served<<' '<<s.training<<' '<<s.valet<<' '<<s.assistant<<' '<<s.secondStove<<' '<<s.autoServe;for(int n:s.loyalty)f<<' '<<n;f<<'\n';}
enum class Event{None,Rain,Viral,Gas,Haunted,Rush,Royal,Blackout};
inline constexpr float blackoutStart=.84f, blackoutEnd=.92f;
inline bool rainy(int day){return hash(static_cast<unsigned>(day)*32491u)%100u<30u;}
inline Event event(int day,float elapsed,float length=180.f){
    const float t=elapsed/std::max(1.f,length);
    const unsigned h=hash(static_cast<unsigned>(day)*239u);
    if(t>=.12f&&t<.24f)return h%2?Event::Viral:Event::Royal;
    if(t>=.32f&&t<.46f)return Event::Rush;
    if(t>=.66f&&t<.78f&&hash(static_cast<unsigned>(day)*92717u+83u)%100u<30u)return Event::Gas;
    if(day>=2&&day%3==2&&t>=blackoutStart&&t<blackoutEnd)return Event::Blackout;
    return Event::None;
}
inline const char* name(Event e){switch(e){case Event::Rain:return "HUJAN";case Event::Viral:return "WARUNG VIRAL";case Event::Gas:return "GAS LEMAH";case Event::Haunted:return "GANGGUAN GAIB";case Event::Rush:return "JAM RAMAI";case Event::Royal:return "PELANGGAN ROYAL";case Event::Blackout:return "MATI LAMPU";default:return "NORMAL";}}
inline const char* description(Event e){switch(e){case Event::Rain:return "Kunjungan melambat; kopi diminati";case Event::Viral:return "Kunjungan 50% lebih sering";case Event::Gas:return "Kecepatan masak turun 25%";case Event::Haunted:return "Tamu gaib dapat membuat manusia kabur";case Event::Rush:return "Kunjungan 35% lebih sering";case Event::Royal:return "Bonus tip 2 K";case Event::Blackout:return "Kompor gas tetap menyala, masak 40% lebih lambat";default:return "Operasional normal";}}
inline float arrivalRate(Event e){return e==Event::Rain?.65f:e==Event::Viral?1.5f:e==Event::Rush?1.35f:1.f;}
inline float eventCookRate(Event e){return e==Event::Gas?.75f:e==Event::Blackout?.60f:1.f;}
inline float daylight(float elapsed,float length,Event e){
    const float t=std::clamp(elapsed/std::max(1.f,length),0.f,1.f);
    const float keys[]={0.f,3.f/13.f,7.f/13.f,10.f/13.f,1.f};
    const float values[]={.78f,1.f,.94f,.23f,.16f};
    float d=values[4];for(int i=0;i<4;++i)if(t<=keys[i+1]){float a=(t-keys[i])/(keys[i+1]-keys[i]);a=a*a*(3.f-2.f*a);d=values[i]+(values[i+1]-values[i])*a;break;}
    return d*(e==Event::Rain?.78f:1.f);
}
inline int tip(const Trait& t,float patience,bool regular,unsigned seed){if(patience<t.patience*.40f)return 0;return hash(seed)%100u<static_cast<unsigned>(t.tipChance+(regular?15:0))? (t.tipChance>=40?4:2):0;}
}

#include "TycoonSave.h"
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>
namespace fs=std::filesystem;
using namespace warva;
static void require(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
int main(int argc,char** argv){
    // Read-only live-save check after the new layout has built. No migration or write here.
    if(argc==2&&std::string(argv[1])=="--validate-existing"){
        const auto p=tycoon::path();std::error_code ec;
        if(p.empty()){std::cerr<<"Cannot resolve save directory\n";return 1;}
        const bool exists=fs::exists(p,ec);if(ec){std::cerr<<ec.message()<<'\n';return 1;}
        if(!exists){std::cout<<"No existing business save\n";return 0;}
        tycoon::Save save;if(!tycoon::read(save)){std::cerr<<"Existing business save not valid with V4 layout; no save was changed\n";return 1;}
        std::cout<<"Existing business save valid (read only)\n";return 0;
    }
    const auto tmp=fs::temp_directory_path()/("warva-v3-save-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try{
        require(fs::create_directory(tmp),"temporary directory unavailable");
#ifdef _WIN32
        require(_wputenv_s(L"LOCALAPPDATA",tmp.c_str())==0,"test environment");
#else
        require(setenv("XDG_DATA_HOME",tmp.c_str(),1)==0,"test environment");
#endif
        const auto p=tycoon::path();require(p.parent_path().parent_path()==tmp,"never write actual player save");fs::create_directories(p.parent_path());
        tycoon::Save old;old.day=3;old.wallet=182;old.progression.served=10;old.progression.assistant=old.progression.autoServe=1;
        for(int version=1;version<=5;++version){
            {std::ofstream f(p);f<<"WARVA_BUSINESS_V"<<version<<"\n3 182 0 0 0 1 3\n";for(auto t:old.layout.furniture)f<<t.x<<' '<<t.z<<'\n';if(version>=2)economy::write(f,old.inventory);if(version>=3)f<<"2 4\n";if(version>=4)progression::write(f,old.progression);if(version>=5)f<<"0 0\n";}
            tycoon::Save read;require(tycoon::read(read),"legacy migration");require(read.wallet==182&&read.day==3&&read.layout.tableCount()==3,"preserve business");require(!read.progression.cashier&&!read.progression.chef,"new employees not implicitly hired");if(version==4)require(read.progression.assistant&&read.progression.served==10,"old assistant and progression retained");
        }
        old.progression.cashier=old.progression.chef=1;require(tycoon::write(old),"V5 write");tycoon::Save now;require(tycoon::read(now)&&now.progression.cashier&&now.progression.chef&&now.progression.assistant,"V5 roundtrip");require(now.inventory.stock==old.inventory.stock&&now.wallet==old.wallet,"inventory and wallet roundtrip");
        old.progression.dukun=1;old.progression.dukunInjured=1;
        require(tycoon::write(old),"V6 injured dukun write");require(tycoon::read(now)&&now.progression.dukun&&now.progression.dukunInjured,"injury persists");
        int cash=100;progression::State pr;require(pr.buyDukun(cash)&&cash==0&&!pr.buyDukun(cash),"one time 100 K recruitment");
        pr.dukunDuel(24);require(!pr.dukunReady(),"injury prevents next duty");require(!pr.healDukun(cash),"cannot heal without cash");
        cash=20;require(pr.healDukun(cash)&&cash==0&&pr.dukunReady()&&!pr.healDukun(cash),"one 20 K treatment");
        old.progression.chef=9;require(!tycoon::write(old),"invalid employee flag rejected");require(tycoon::read(now)&&now.progression.chef==1,"invalid write cannot corrupt previous save");
        {std::ofstream f(p,std::ios::app);f<<"garbage";}require(!tycoon::read(now),"corrupt trailing data rejected");
        fs::remove_all(tmp);std::cout<<"PASS: legacy V1-V5 and V6 dukun save migration\n";return 0;
    }catch(const std::exception& e){std::error_code ec;fs::remove_all(tmp,ec);std::cerr<<e.what()<<'\n';return 1;}
}

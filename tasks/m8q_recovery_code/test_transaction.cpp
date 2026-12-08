#include "transaction.hpp"
#include <iostream>
#include <vector>
#include <cstdlib>
using namespace painter::quality;
void require(bool value,const char* what){if(!value){std::cerr<<what<<'\n';std::exit(1);}}
struct Resource {
    static inline int alive=0;
    int id; std::vector<std::unique_ptr<int>> allocation;
    explicit Resource(int id):id(id){++alive;}
    ~Resource(){--alive;}
};
int main(){
    auto active=std::make_unique<Resource>(1);
    auto* original=active.get();
    unsigned scale=80,shadow=512,commits=0;
    for(int fail=0;fail<18;++fail){
        bool threw=false;
        try {
            replaceResources(active,[&]{
                auto next=std::make_unique<Resource>(2);
                for(int i=0;i<17;++i){
                    next->allocation.push_back(std::make_unique<int>(i));
                    if(i==fail)throw std::runtime_error("allocation fail");
                }
                return next;
            },[&]{if(fail==17)throw std::runtime_error("drain fail");});
            scale=100;shadow=2048;++commits;
        } catch(const std::runtime_error&){threw=true;}
        require(threw,"expected injected failure");
        require(active.get()==original && active->id==1,"old owner changed");
        require(Resource::alive==1 && commits==0 && scale==80 && shadow==512,"rollback failed");
    }
    bool drained=false;
    replaceResources(active,[]{return std::make_unique<Resource>(3);},[&]{
        require(active.get()==original && Resource::alive==2,"drain ordering");
        drained=true;
    });
    scale=100;shadow=2048;++commits;
    require(drained && active->id==3 && Resource::alive==1 && commits==1,"commit failed");
    try{replaceResources(active,[]{return std::unique_ptr<Resource>{};},[]{});
        require(false,"empty candidate accepted");}catch(const std::runtime_error&){}
    require(active->id==3,"empty candidate changed active");
    active.reset();require(Resource::alive==0,"resource leak");
    std::cout<<"PASS: 17 candidate failure points + drain failure, empty candidate, successful replacement, ownership.\n";
}

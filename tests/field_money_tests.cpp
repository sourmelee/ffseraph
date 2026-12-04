#include "field_runtime.h"
#include "oracle_data.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
int word(std::int64_t n) {const auto b=std::uint32_t(n);return b<=0x7fffffffU?int(b):int(std::int64_t(b)-0x100000000LL);}
FieldEvent event(const std::vector<std::uint8_t>& packet) {
    FieldEvent e{};e.header[1]=10;e.header[7]=1;e.header[8]=4;e.commands={{100,packet},{200,{0x57}}};return e;
}
std::vector<std::uint8_t> packet(int mask,int operand) {
    const auto b=std::uint32_t(operand);return {7,std::uint8_t(mask),std::uint8_t(b>>24),std::uint8_t(b>>16),std::uint8_t(b>>8),std::uint8_t(b)};
}
void arm(const std::string& line) {
    std::istringstream row(line);int side,mask,operand,value;FieldMoney money;std::array<int,3> expected{};
    row>>side>>mask>>operand>>value>>money.wallets[0]>>money.wallets[1]>>expected[0]>>expected[1];require(bool(row),"money fixture truncated");std::string extra;require(!(row>>extra),"money fixture suffix");
    money.side=unsigned(side);FieldBanks banks(0);banks.setVariable(2,mask?operand:0,value);const auto before=banks;
    FieldMachine vm({event(packet(mask,operand))},10);require(vm.step(banks)==FieldOutcome::service,"money request missing");bool refused=false;
    try {vm.completeService();} catch(const Unsupported&) {refused=true;}
    require(refused && vm.location().block==0,"money acknowledged without wallet");vm.applyMoneyService(money);
    require(money.wallets==expected && money.side==unsigned(side),"native AddMoney ARM mismatch");
    for(int i=0;i<512;++i) require(banks.variable(2,i)==before.variable(2,i),"money changed work/page aliases");
    require(vm.location().block==1 && !vm.waiting(),"money must continue without wait");
}
int projections(const std::filesystem::path& path) {
    const auto data=oracle::load(path);int moneyCount=0,itemCount=0;
    for(const auto& v:data.at("document").at("vectors").array) {
        const auto& s=v.at("state");const auto encoded=s.at("op").string();
        const bool moneyOp=encoded.substr(0,2)=="07";
        if(!moneyOp&&encoded.substr(0,2)!="08")continue;
        std::vector<std::uint8_t> op;for(std::size_t i=0;i<encoded.size();i+=2) op.push_back(std::uint8_t(std::stoul(encoded.substr(i,2),nullptr,16)));
        FieldBanks banks(0);const auto& work=s.at("bank2").array;for(std::size_t i=0;i<work.size();++i) banks.setVariable(2,int(i),word(work[i].integer));
        FieldMachine vm({event(op)},10);require(vm.step(banks)==FieldOutcome::service,"portable inventory or wallet service missing");
        const auto& hooks=v.at("expect").at("hooks").array;
        require(hooks.size()==1,"Expected one persistent state call");
        if(moneyOp) {
            require(hooks[0].array[0].string()=="GameClass::AddMoney" && vm.service()->arguments==std::vector<std::int32_t>{word(hooks[0].array[1].integer)},"portable money operand differs");
            FieldMoney money;vm.applyMoneyService(money);++moneyCount;
        }else {
            const auto& hook=hooks[0].array;
            require(hook[0].string()=="GameClass::AddItem","Expected the original AddItem owner");
            const auto& scratch=v.at("expect").at("work").array;
            require(scratch.size()==vm.scriptWork().size(),"Expected ten scratch words");
            for(std::size_t i=0;i<scratch.size();++i)
                require(vm.scriptWork()[i]==word(scratch[i].integer),"AddItem scratch differs from ARM");
            bool refused=false;try{vm.completeService();}catch(const Unsupported&){refused=true;}
            require(refused&&vm.location().block==0,"AddItem acknowledged without a bag");
            int calls=0;vm.applyItemService([&](int item,int amount){
                require(item==word(hook[1].integer)&&amount==word(hook[2].integer),"AddItem operands differ from ARM");
                ++calls;
            });
            require(calls==1,"AddItem did not run once");++itemCount;
        }
        require(vm.location().block==1&&!vm.waiting(),"Persistent state call did not continue");
    }
    require(moneyCount==15&&itemCount==19,"portable AddMoney and AddItem projection inventory");
    return moneyCount+itemCount;
}
void ownership() {
    FieldMoney third{{111,222,123},2};third.add(333);
    require(third.wallets==std::array<int,3>{111,222,456},"Third wallet receives gil without changing the first two");
    third.add(99999999);require(third.wallets[2]==99999999,"Third wallet obeys the original cap");
    third.add(-100000000);require(third.wallets[2]==0,"Third wallet obeys the original floor");
    FieldMoney money{{3,7},3};const auto before=money.wallets;bool refused=false;try {money.add(300);} catch(const Unsupported&) {refused=true;}
    require(refused && money.wallets==before,"invalid wallet side committed money");
    Bytes c{std::vector<std::uint8_t>(512)};FieldSceneServices scene(c);FieldBanks banks(0);FieldEventLoop loop({event(packet(0,300))});
    const auto result=loop.tick(banks,{},scene);require(result.service && result.service->opcode==7 && result.service->location.block==0,"unowned money service bypassed boundary");
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {
        require(argc==3,"Expected money ARM and frozen field-op transport");std::ifstream file(argv[1]);std::string line;
        std::getline(file,line);require(line=="SERAPH_FIELD_MONEY_ARM_V1","money fixture version");int rows=0;
        while(std::getline(file,line)) if(!line.empty()) {try {arm(line);++pass;} catch(const std::exception& e) {++fail;std::cout<<"FAIL ARM "<<rows<<": "<<e.what()<<'\n';}++rows;}
        require(rows==128,"money ARM inventory");pass+=projections(argv[2]);ownership();++pass;
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" field wallet and item checks, "<<fail<<" failures (15 money and 19 item operand projections)\n";return fail?1:0;
}

#include "field_runtime.h"
#include <iostream>
#include <set>

using namespace seraph;
namespace {
void check(bool condition,const char* reason) {
    if(!condition) throw std::runtime_error(reason);
}
}

int main() {
    try {
        const auto capabilities=fieldOpcodeCapabilities();
        check(capabilities.size()==256,"one entry per opcode byte");
        std::set<unsigned> handled;
        for(const auto& c:capabilities) if(c.handled) handled.insert(c.opcode);
        // Every build ends scripts, starts battles and jumps; MoveScript has no case above 0xab.
        for(unsigned op:{0x57U,0x50U,0x3fU,0x66U,0x00U}) check(handled.count(op)==1,"core opcode not dispatched");
        for(unsigned op=0xac;op<256;++op) check(handled.count(op)==0,"opcode outside MoveScript dispatched");
        // The former retail stoppers (FFArchitect intake): all dispatched since 0.1.308.
        for(unsigned op:{0x0dU,0x14U,0x16U,0x28U,0x40U,0x54U,0x55U,0x6fU,0xaaU}) check(handled.count(op)==1,"former stopper not dispatched");
        for(const auto& p:fieldPendingOwners()) check(handled.count(p.opcode)==1&&p.owner&&*p.owner,"pending owner names an undispatched opcode");
        const auto json=fieldCapabilitiesJson("test");
        // Op 0xaa's World Map was the last pending owner (0.1.309); the key stays for consumers.
        check(fieldPendingOwners().empty(),"no opcode waits on a native owner");
        check(json.find("\"pending_owners\":{}")!=std::string::npos,"manifest keeps an empty pending-owner map");
        check(json.rfind("{\"schema\":\"ffseraph.field-capabilities/1\"",0)==0,"manifest schema");
        check(json.find("\"0x57\"")!=std::string::npos,"manifest lists handled opcodes");
        std::cout<<handled.size()<<" of 256 opcode bytes dispatched by FieldMachine::step\n";
        return 0;
    } catch(const std::exception& error) {
        std::cerr<<error.what()<<"\n";
        return 1;
    }
}

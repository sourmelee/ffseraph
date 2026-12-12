#include "field_runtime.h"
#include "oracle_data.h"
#include <fstream>
#include <iostream>
#include <limits>
using namespace seraph;
namespace {
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void arm(const std::filesystem::path& file) {
    std::ifstream in(file);std::string header;std::getline(in,header);require(header=="SERAPH_SCENE_EFFECT_ARM_V1","Scene-effect fixture header");
    unsigned count=0;std::int64_t message;
    while(in>>message) {
        FieldSceneServices scene(Bytes{std::vector<std::uint8_t>(12)});std::array<int,16> shake{};std::array<std::uint32_t,22> camera{};
        std::uint32_t flags;int fade,shakeMode,oe,od,ze,zd;in>>flags>>fade>>shakeMode>>oe>>od>>ze>>zd;
        scene.message.words[FieldMessage::mode]=int(message);scene.message.words[FieldMessage::flags]=flags<=0x7fffffffU?int(flags):int(std::int64_t(flags)-0x100000000LL);
        scene.fade.state=fade;scene.fade.nextState=!fade;shake[0]=shakeMode;scene.shake=&shake;
        camera[15]=std::uint32_t(oe);camera[16]=std::uint32_t(od);camera[20]=std::uint32_t(ze);camera[21]=std::uint32_t(zd);scene.view.selectionWork=&camera;
        // Reconstruct the raw original current-state words, including impossible
        // script states. The underlying test object is mutable; no production API
        // exposes a writable slot array. Opposite next states catch wrong owners.
        for(auto& slot:const_cast<std::array<SentenceSlot,16>&>(scene.sentences.slots())) {in>>slot.state;slot.nextState=!slot.state;}
        int direct,wrapped;in>>direct>>wrapped;require(bool(in),"Truncated scene-effect fixture");
        const auto words=scene.message.words;const auto oldShake=shake;const auto oldCamera=camera;
        FieldBanks banks(0);banks.sceneEffectReference=[&]{return scene.sceneEffectActive();};
        require(scene.sceneEffectActive()==direct && fieldReference(banks,11,-777,4,4)==wrapped,"Scene-effect result differs from original ARM");
        require(words==scene.message.words && oldShake==shake && oldCamera==camera && scene.fade.state==fade && scene.fade.nextState==!fade,"Scene-effect query advanced an owner");++count;
    }
    require(count==512,"Scene-effect original record inventory");std::cout<<count<<" original scene-effect leaf/wrapper pairs, zero differences\n";
}
void ownership() {
    FieldBanks banks(0);bool stopped=false;try{fieldReference(banks,11,0,4,4);}catch(const Unsupported&){stopped=true;}require(stopped,"Missing scene provider guessed empty");
    FieldSceneServices scene(Bytes{std::vector<std::uint8_t>(12)});banks.sceneEffectReference=[&]{return scene.sceneEffectActive();};
    stopped=false;try{fieldReference(banks,11,0,4,4);}catch(const Unsupported&){stopped=true;}require(stopped,"Missing scene work guessed empty");
    std::array<int,16> shake{};shake[0]=-1;std::array<std::uint32_t,22> camera{};scene.shake=&shake;scene.view.selectionWork=&camera;
    auto transaction=banks;transaction.resetForMapSelect();transaction.resetForReload();require(fieldReference(transaction,11,99,4,4)==0,"Bank reset replaced live scene provider");
    scene.fade.nextState=1;require(fieldReference(transaction,11,0,4,4)==0,"Deferred fade counted as current");scene.fade.state=4;require(fieldReference(transaction,11,0,4,4)==8,"Fade state4 must still set scene bit");
    scene.fade.state=0;SentenceCommand c{};c.enterTicks=0;c.holdTicks=1;c.mode=0;
    for(int i=0;i<15;++i)require(scene.sentences.start(c,{"line"}).has_value(),"Sentence setup");
    require(scene.sceneEffectActive()==0,"One through fifteen active sentence slots must not set the original bit");
    require(scene.sentences.start(c,{"last"}).has_value() && scene.sceneEffectActive()==4,"All sixteen current sentence slots must set bit2");
    scene.sentences.advance(false);require(scene.sceneEffectActive()==4,"Deferred sentence close must retain current state bit");
    scene.sentences.advance(false);require(scene.sceneEffectActive()==0,"Committed sentence close must clear current state bit");
    // Type 0 indices 0..2 read the script timer since 0.1.309; the play time (3..5) still has no owner.
    require(fieldReference(banks,11,0,0,0)==banks.timer.ticks,"Script timer reference");
    for(const auto [type,index]:{std::pair<int,int>{0,3},{4,3},{4,5},{1,0},{4,-1}}) {
        stopped=false;try{fieldReference(banks,11,0,type,index);}catch(const Unsupported&){stopped=true;}require(stopped,"Unrelated Etc service was acknowledged");
    }
    std::cout<<"Live owner/reset/missing-owner/deferred-state boundaries verified\n";
}
void frozen(const std::filesystem::path& file) {
    const auto doc=oracle::load(file);unsigned count=0;
    for(const auto& v:doc.at("document").at("vectors").array) {
        const auto& s=v.at("state");const auto& c=s.at("call");if(c.at(0).number()!=11 || c.at(2).number()!=4 || c.at(3).number()!=4)continue;
        FieldBanks banks(0);unsigned hooks=0;banks.sceneEffectReference=[&]{++hooks;return int(s.at("scene_effect").number());};
        const auto& expected=v.at("expect");require(fieldReference(banks,11,int(c.at(1).number()),4,4)==expected.at("ret").number(),"Frozen prescribed query output changed");
        const auto& wanted=expected.at("hooks").array;require(hooks==1 && wanted.size()==1 && wanted[0].array.size()==1 && wanted[0].at(0).string()=="FieldClass::GetSceneEffectActive" && expected.at("prints").number()==0 && expected.at("null").number()==0,"Frozen query hook/diagnostic contract");++count;
    }
    require(count==1,"Frozen scene-effect subset inventory");std::cout<<count<<" unchanged prescribed subref record; no whole-family promotion\n";
}
void heldKeyReference() {
    FieldBanks banks(0);
    bool stopped=false;
    try{fieldReference(banks,11,0,4,0);}catch(const Unsupported&){stopped=true;}
    require(stopped,"Held key reference requires its live input provider");
    std::uint32_t keys=0;
    banks.heldKeyReference=[&]{return keys;};
    auto transaction=banks;
    transaction.resetForMapSelect();
    for(const auto [input,expected]:{std::pair<std::uint32_t,int>{0,0},{0x20004,1},{0x80100,2},{0x10010,4},
        {0x40040,8},{0x100020,16},{0x680000,194},{0xffffffffU,223}}){
        keys=input;
        require(fieldReference(transaction,11,987,4,0)==expected&&keys==input,"Held input bits match original script masks without mutating the owner");
    }
    // Type 4 index 5 is GetPushScriptButtonID: the provider's id or -1, parameter ignored.
    stopped=false;try{fieldReference(transaction,11,0,4,5);}catch(const Unsupported& e){stopped=std::string(e.what())==fieldHeldKeyReferenceBoundary;}
    require(stopped,"Script button reference keeps the archived stop without its provider");
    int pushed=-1;transaction.scriptButtonReference=[&]{return pushed;};
    require(fieldReference(transaction,11,321,4,5)==-1,"No pushed script button reads -1");
    pushed=7;require(fieldReference(transaction,11,0,4,5)==7,"A pushed script button reads its id");
    for(int index:{1,2,3}){stopped=false;try{fieldReference(transaction,11,0,4,index);}catch(const Unsupported&){stopped=true;}
        require(stopped,"Other key and save-scene leaves stay explicit");}
    // SetKeyData + GetReferenceEtc on original ARM, including a held
    // Confirm, a release, and a change to a multi-button combination.
    FieldScriptKeys input;
    transaction.heldKeyReference=[&]{return input.held;};
    transaction.scriptKeyReference=[&](int index){return index==1?input.trigger:input.repeat;};
    const std::array<std::array<std::uint32_t,5>,11> sequence{{
        {0x100000,0x100000,16,16,16},
        {0x100000,0,16,0,0},{0x100000,0,16,0,0},{0x100000,0,16,0,0},
        {0x100000,0,16,0,16},{0x100000,0,16,0,16},{0,0,0,0,0},
        {0x20000,0x20000,1,1,1},{0x60000,0x40000,9,8,8},
        {0x60000,0,9,0,0},{0x20000,0,1,0,0},
    }};
    for(const auto& step:sequence){
        input.advance(step[0],step[1]);
        for(int i=0;i<3;++i){
            require(fieldReference(transaction,11,-321,4,i)==int(step[i+2]),"Field input differs from original ARM");
            require(fieldReference(transaction,11,0,4,i)==int(step[i+2]),"Field key query consumed the input");
        }
    }
    require(std::string("Field reference target 11 requires an unimplemented service at event 267 block 262 offset 10692").rfind(fieldEtcReferenceLegacyPrefix,0)==0&&
        std::string(fieldHeldKeyReferenceLegacyBoundary).rfind(fieldEtcReferenceLegacyPrefix,0)==0,"Archived target-11 stops share the prefix");
}
}
int main(int argc,char** argv){try{require(argc==3,"Expected ARM fixture and frozen subref transport");arm(argv[1]);ownership();frozen(argv[2]);heldKeyReference();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

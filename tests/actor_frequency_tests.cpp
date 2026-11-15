#include "field_actor_commands.h"
#include "story_save.h"
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
using A=FieldActor;
void check(bool v,const char* why){if(!v)throw std::runtime_error(why);}
Bytes bytes(const std::string& line){Bytes c;std::istringstream in(line);int v;while(in>>v)c.data.push_back(std::uint8_t(v));return c;}
unsigned bits(float f){unsigned n;std::memcpy(&n,&f,4);return n;}
void equal(const A& a,const A& expected){if(a.words==expected.words)return;for(unsigned i=0;i<50;++i)if(a.words[i]!=expected.words[i])std::cerr<<"word"<<i<<" got="<<a.words[i]<<" expected="<<expected.words[i]<<'\n';throw std::runtime_error("Full original actor state differs");}
}
int main(int argc,char** argv){try{
 check(argc==2,"Expected native frequency fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_ACTOR_FREQUENCY_ARM_V1","Fixture version");std::getline(in,line);const auto constants=bytes(line);std::getline(in,line);const auto types=bytes(line);
 unsigned direct=0,queues=0,values=0,labels=0;
 while(std::getline(in,line)){std::istringstream row(line);char kind;row>>kind;if(!row)continue;auto c=constants;
  if(kind=='V'){
   int old,base,cmd,expected;row>>old>>base>>cmd>>expected;check(fieldActorQueueFrequency(old,base,cmd,c)==expected,"Original retail-domain frequency scalar");++values;
  }else if(kind=='H'){
   int cmd,frequency,alpha;row>>cmd>>frequency>>alpha;
   if(cmd>=0x20&&cmd<=0x24){check(fieldActorQueueFrequency(2,1,cmd,c)==frequency&&alpha==2,"Original functions disprove the stale alpha label");}
   else{
    A actor;
    actor[A::frequency]=2;actor[A::baseFrequency]=1;actor[A::alpha]=2;
    actor[A::action]=5;actor[A::x]=3;actor[A::y]=4;actor[A::look]=1;
    FieldActorAnimationState clock{2,7.25f,1.5f,true};
    fieldActorStateCommand(actor,clock,cmd,c,types);
    check(actor[A::alpha]==alpha&&actor[A::frequency]==frequency&&actor[A::action]==0&&
        actor[A::elapsed]==0&&actor[A::duration]==0&&actor[A::look]==1&&clock.sequence==2&&clock.phase==7.25f,
        "Original alpha commands change opacity without changing frequency or the animation controller");
    bool refused=false;try{fieldActorQueueFrequency(2,1,cmd,c);}catch(const Unsupported&){refused=true;}
    check(refused,"Frequency owner must not admit alpha commands");
   }++labels;
  }else if(kind=='O'||kind=='Q'){
   int command=0,n=0;std::vector<int> q;
   if(kind=='O'){int lower,levels;row>>lower>>levels>>command;c.data[0x3f]=std::uint8_t(lower);c.data[0x40]=std::uint8_t(levels);}
   else{row>>n;q.resize(n);for(auto& v:q)row>>v;}
   A a,expected;for(auto& v:a.words)row>>v;for(auto& v:expected.words)row>>v;int sequence;unsigned phase,rate;row>>sequence>>phase>>rate;
   FieldActorAnimationState clock{2,7.25f,1.5f,true};const int alpha=a[A::alpha];
   if(kind=='O'){fieldActorStateCommand(a,clock,command,c,types);equal(a,expected);++direct;}
   else{
    FieldResources resources([](const auto&,int,int)->FieldImage{throw std::runtime_error("Unexpected image work");});FieldActors actors(c,resources,{});const auto slot=std::size_t(a[A::slot]);actors.at(slot)=a;std::copy(q.begin(),q.end(),actors.commands(slot).begin());
    FieldTileMap map;map.start.width=map.start.height=8;map.layers.resize(1);map.layers[0].enabled=true;map.layers[0].tiles.assign(64,0);std::array<std::vector<FieldChip>,2> chips;chips[0]={{15,0}};
    const auto before=actors.slots();FieldActorCommands owner{actors,c,types,map,chips,[&](std::size_t)->FieldActorAnimationState&{return clock;},[](FieldCell)->std::optional<FieldContactEvent>{return {};},[](int)->int{throw std::runtime_error("Unexpected completion RNG");}};
    owner.tick(slot);equal(actors.at(slot),expected);check(std::equal(q.begin(),q.end(),actors.commands(slot).begin()),"Queue storage changed");for(unsigned i=0;i<64;++i)if(i!=slot)check(actors.at(i).words==before[i].words,"Unrelated actor changed");a=actors.at(slot);++queues;
    const auto proofClock=clock;actors.at(slot)=before[slot];clock={2,7.25f,1.5f,true};owner.retainLegacyFrequencyWaits=true;bool stopped=false;
    try{owner.tick(slot);}catch(const Unsupported&){stopped=true;}
    check(stopped&&actors.at(slot).words==before[slot].words&&owner.legacyFrequencyWaitsEncountered&&owner.legacyFrequencyBoundaryEncountered,"Historical profile retains exact boundary without actor commit");clock=proofClock;
   }
   check(a[A::alpha]==alpha,"Frequency command must preserve opacity");if(clock.sequence!=sequence||bits(clock.phase)!=phase||bits(clock.rate)!=rate)std::cerr<<kind<<" direct="<<direct<<" queue="<<queues<<" got="<<clock.sequence<<','<<bits(clock.phase)<<','<<bits(clock.rate)<<" expected="<<sequence<<','<<phase<<','<<rate<<'\n';check(clock.sequence==sequence&&bits(clock.phase)==phase&&bits(clock.rate)==rate,"Original controller state differs");
  }else throw std::runtime_error("Unknown fixture row");check(bool(row),"Complete fixture row");
 }
 check(direct==1600&&queues==128&&values==125&&labels==9,"Complete original inventory");
 StoryJournal journal;StoryInput profile;profile.kind=StoryInput::Kind::actorFrequencyWaitProfile;profile.amount=1;journal.append(profile);profile.amount=0;journal.append(profile);
 check(journal.ticks==0&&journal.inputs.size()==2&&int(StoryInput::Kind::debugMemorandomLoadout)==11&&int(profile.kind)==12,"Profile metadata has no game ticks and preserves old kind numbering");
 profile.amount=2;bool invalid=false;try{journal.append(profile);}catch(const std::exception&){invalid=true;}check(invalid&&journal.inputs.size()==2,"Invalid replay profile cannot enter a journal");
 for(int cmd=0x20;cmd<=0x24;++cmd){check(fieldActorFrequencyLegacyBoundary("Actor queue command "+std::to_string(cmd)+" is not implemented for actor 11 slot 8 owner 10 index 2"),"Named archived boundary");}check(!fieldActorFrequencyLegacyBoundary("Unimplemented field opcode 32 at event 10"),"Separate opcode surfaces");
 for(int cmd=0x2a;cmd<=0x2d;++cmd)check(fieldActorOpacityLegacyBoundary("Actor queue command "+std::to_string(cmd)+" is not implemented for actor 12 slot 8 owner 13 index 0"),"Named archived alpha boundary");
 check(!fieldActorOpacityLegacyBoundary("Jump continuation needs the next command's original action kind"),"An ambiguous jump stop is not an alpha checkpoint");
 std::cout<<direct<<" original full actor / "<<queues<<" original queue / "<<values<<" original scalar / "<<labels<<" label-correction cases matched\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}

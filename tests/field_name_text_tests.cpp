#include "text_utf8.h"
#include "field_name.h"
#include "battle_members.h"
#include "field_modes.h"
#include "field_sentence.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
std::string text(std::istream& row) {
    std::string hex,out;row>>hex;if(hex=="-") return out;
    require(hex.size()%2==0,"Malformed text hex field");
    for(std::size_t i=0;i<hex.size();i+=2) out.push_back(char(std::stoi(hex.substr(i,2),nullptr,16)));
    return out;
}
void ownership() {
    FieldNames n{{"Sol","Aigis","Dusk"},{"Custom","Guard","cha0"}};
    require(fieldNameText("Hello <cha0>, <cha1>!",n)=="Hello Custom, Guard!","Persistent names replaced with defaults");
    require(fieldNameText("<cha2>",n)=="cha0","Replacement reparsed as a tag");
    const auto lines=sentenceLines(fieldNameText("Hello <cha0>!",n),200,[](const auto& text){return int(text.size())*10;});
    require(lines==std::vector<std::string>{"Hello Custom!"},"Substitution must precede wrapping");
    for(const auto& text:{"<cha21>","<cha-1>","<cha0","<par0>","<tmp0>","<ite418>","<unknown>"}) {
        const auto before=n;bool refused=false;try {fieldNameText(text,n);} catch(const Unsupported&) {refused=true;}
        require(refused && n.members==before.members && n.defaults==before.defaults,"Unsupported name/tag mutated an owner");
    }
    n.members[0]="Changed";require(fieldNameText("<cha0>",n)=="Changed","Text cached an old member name");
}
void systemText() {
    FieldNames names{{"Sol"},{"Custom"}};
    const std::array<int,2> values{7,-5};
    const FieldSystemTextReferences refs{
        [&](int index){return values.at(index);},
        [](int id){require(id==7,"Nested temporary was not used as an item index");return std::string("Sample item");}
    };
    require(fieldSystemText("<cha0>: <tmp1> <ite<tmp0>> <temp1>!",names,refs)=="Custom: -5 Sample item !",
        "System text lost signed values, nested item lookup or original unknown-tag behavior");
    FieldNames party{{"Sol","Diana"},{"Custom","Renamed"}};
    int selected=1;
    const FieldTemporaryText temporary=[&](int index){return index==0?selected:-5;};
    require(fieldNameText("<cha<tmp0>> <tmp1>",party,temporary)=="Renamed -5",
        "Story text must resolve live field work before the surrounding member tag");
    selected=0;
    require(fieldNameText("<cha<tmp0>>",party,temporary)=="Custom","Story text cached a field work value");
    const FieldItemNameText item=[](int id){
        require(id==422||id==480,"Story text passed the wrong item ID");
        return std::string(id==422?"X-Potion":"White Dress");
    };
    selected=480;
    require(fieldNameText("<ite422> / <ite<tmp0>>",party,temporary,item)=="X-Potion / White Dress",
        "Story text lost a localized item name or expanded the nested lookup in the wrong order");
    bool refused=false;try{fieldSystemText("<job0>",names,refs);}catch(const Unsupported&){refused=true;}
    require(refused,"System text silently accepted a known tag with no provider");
    const BattleVariableText variables=[](int id){return std::array<int,2>{0,-37}.at(id);};
    require(fieldBattleText("<cha<blv0>> <blv1>",names,variables)=="Custom -37",
        "Battle text uses signed variables and nested member names");
    require(fieldBattleText("<ARGY><cha0>!",names,variables)=="Custom!",
        "Battle text must expand an unrecognized regular tag to an empty string");
    refused=false;try{fieldBattleText("<job0>",names,variables);}catch(const Unsupported&){refused=true;}
    require(refused,"Battle text still requires owners for recognized tags");
    const BattleResultTextReferences results{
        [](int id){return id==4?7:-31;},
        [](int id){require(id==7,"Battle item tag must receive the script result index");return std::string("Sample item");}
    };
    require(fieldBattleText("Award <ite<bsv4>> <bsv5>",names,variables,results)=="Award Sample item -31",
        "Battle result substitutions preserve signed script values and nested item names");
    require(fieldBattleText("Award <ite<bsv4>!",names,variables,results)=="Award Sample item",
        "A closed inner tag is parsed when the authored outer close is absent");
}
FieldEvent cinematicEvent(std::initializer_list<FieldCommand> commands) {
    FieldEvent event{};event.header[1]=250;event.header[7]=1;event.header[8]=4;event.commands=commands;return event;
}
void scriptedName() {
    FieldNames names{{"Sol","Diana"},{"Edited","Diana"}};
    MemberStatusImage member;member.words.fill(0x5a5a5a5a);
    names.memberChanged=[&](int id,const std::string& name){require(id==1,"Script addressed the wrong member");setBattleMemberName(member,name);};
    Bytes constants;constants.data.resize(128);
    FieldSceneServices scene(constants);scene.names=&names;
    scene.nameText=[](int id,const FieldNames& names) {
        require(id==0x115,"Scripted name requires its signed big-endian message index");
        return fieldNameText("<cha0>",names);
    };
    FieldBanks banks(0);FieldEventLoop loop({cinematicEvent({{0,{0x79,1,1,0x15}},{4,{0x57}}})});
    require(!loop.tick(banks,{},scene).service,"Name store failed to complete without a wait");
    require(names.members==std::vector<std::string>{"Edited","Edited"}&&names.defaults[1]=="Diana","Scripted name changed the defaults or wrong member");
    const auto image=member.view().bytes();
    require(std::string(image.data.begin(),image.data.begin()+6)=="Edited"&&image.u8(6)==0&&image.u8(7)==0x5a,
        "Scripted name did not preserve the bytes beyond its NUL terminator");
    const auto prior=member.words;
    scene.nameText=[](int,const FieldNames&){return std::string(48,'X');};
    bool rejected=false;
    try{scene.apply(FieldService{{250,0,0},0x79,{1,0x115}});}catch(const Unsupported&){rejected=true;}
    require(rejected&&member.words==prior&&names.members[1]=="Edited","Oversized scripted name changed persistent state");
}
void textboxWait(const std::filesystem::path& root) {
    require(fieldVorbisFrames(Bytes::load(root/"snd1_1.ogg"))==172,"Original jingle 1 duration");
    require(fieldVorbisFrames(Bytes::load(root/"snd1_2.ogg"))==108,"Original jingle 2 duration");
    FieldMusicClock clock;clock.reserve(1,2,10,true);
    require(clock.playing(root,117)&&!clock.playing(root,118),"One-shot cue expires on the first complete frame");
    clock.reserve(1,2,120,true);
    FieldBgmFade fade{0,0,4};clock.fade(fade,121);
    require(clock.playing(root,124)&&!clock.playing(root,125),"Fade-stop sound clock");
    FieldBanks banks(0);
    for(bool alt:{false,true}) {
        FieldMachine vm({cinematicEvent({{0,{0x77,std::uint8_t(alt)}},{2,{0x57}}})},250);
        FieldEventMode mode{0x20000,0x20000};std::vector<FieldTrigger> triggers;
        require(vm.step(banks)==FieldOutcome::service,"OpenTextBox decoding");
        vm.applyTextboxService(mode,7);
        require(vm.waiting()&&mode.next==(alt?0x60000:0x20100)&&mode.nextParameter==7&&vm.location().block==1,
            "OpenTextBox must preserve its original pause and next instruction");
        bool playing=true;
        auto tick=[&]{return vm.tickWait(nullptr,&triggers,nullptr,nullptr,nullptr,[&]{return playing;});};
        require(tick()&&triggers.empty(),"Wait must stay armed while the cue plays");
        playing=false;
        if(alt){require(tick(),"Scene pause must wait for its completion trigger");triggers.push_back({0x22,0});}
        else{triggers.assign(32,{2,0});require(tick(),"A full trigger queue must retain the wait");triggers.clear();}
        require(!tick()&&triggers.back().type==(alt?0x22:0x23),"Textbox resumed without its original completion trigger");
        require(vm.step(banks)==FieldOutcome::finished,"Textbox returned to the wrong instruction");
    }
    Bytes constants;constants.data.resize(128);FieldModeWork work;
    FieldEventMode mode{0x20000,0x60000};std::vector<FieldTrigger> queue;
    int mapMode=0,queries=0,mainCalls=0;
    FieldModeServices services;
    services.call=[&](const std::string& name,const std::vector<int>&) {
        if(name=="SoundCtrlClass::IsPlayBGM"){++queries;return 1;}
        require(name=="FieldClass::UpdateSoftkey","Unexpected scene pause service");return 0;
    };
    services.main=[&]{++mainCalls;};
    for(int tick=0;tick<155 && !mainCalls;++tick)
        fieldModeFrame(mode,work,banks,constants,mapMode,0,queue,services);
    require(queries==149&&work.textboxFrames==150&&mainCalls==1&&queue.size()==1&&queue[0].type==0x22,
        "Scene pause must stop at the native cap and deliver exactly one completion");
}
}
void utf8Sentences() {
    // Highwind Tower, story bank 2 message 373: two em dashes (E2 80 94) open the line.
    const std::string dash="\xe2\x80\x94";
    const auto glyphs=[](const std::string& text){int n=0;for(unsigned char c:text)n+=(c&0xc0)!=0x80;return n*10;};
    const auto one=sentenceLines(dash+dash+"wanted to protect the dragoons.",200,glyphs);
    require(one==std::vector<std::string>{dash+dash+"wanted to protect ","the dragoons."},"UTF-8 text wraps by glyph width at the original word breaks");
    require(sentenceLines(dash+"a "+dash+"b",-1,glyphs)==std::vector<std::string>{dash+"a "+dash+"b"},"Unbounded UTF-8 line");
    bool retained=false;try{sentenceLines(dash,100,glyphs,true);}catch(const Unsupported& e){retained=std::string(e.what())==sentenceAsciiLegacyBoundary;}
    require(retained,"Archived replays keep the pre-0.1.248 non-ASCII stop");
    for(const std::string bad:{std::string("\xe2\x80"),std::string("\x80x"),std::string("\xc0\xaf"),std::string("\xff"),std::string("a\x7f"),std::string("<b>")}){
        bool stopped=false;try{sentenceLines(bad,100,glyphs);}catch(const Unsupported&){stopped=true;}
        require(stopped,"Malformed UTF-8, DEL and unparsed tags stay explicit");
    }
    // A blank line is a line of its own that draws nothing: 115 story texts have one.
    const auto blank=sentenceLines("One\n\nTwo",200,glyphs);
    require(blank==std::vector<std::string>{"One","\n","Two"},"A blank line keeps its place");
    require(drawnText(blank[1]).empty()&&drawnText("One")=="One"&&drawnText("a\nb\a")=="ab","Line breaks draw no glyph");
    require(sentenceLines("plain ASCII text here",100,glyphs)==sentenceLines("plain ASCII text here",100,glyphs,true),"ASCII layout is unchanged");
    // Windows text path: UTF-16 conversion, ASCII byte-identical to the old widening.
    std::string ascii;for(int c=1;c<128;++c)ascii.push_back(char(c));
    require(utf8ToWide(ascii)==std::wstring(ascii.begin(),ascii.end()),"ASCII widens exactly as before");
    require(utf8ToWide(dash+dash+"w")==std::wstring{wchar_t(0x2014),wchar_t(0x2014),L'w'},"Em dashes decode to U+2014");
    require(utf8ToWide("\xc3\xa9\xf0\x9f\x98\x80")==std::wstring{wchar_t(0xe9),wchar_t(0xd83d),wchar_t(0xde00)},"Two- and four-byte sequences decode");
    require(utf8ToWide("\xe2\x80")==std::wstring{wchar_t(0xe2),wchar_t(0x80)},"A truncated sequence widens byte by byte");
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {
        if(argc==3&&std::string(argv[1])=="--cinematic") {
            scriptedName();textboxWait(argv[2]);std::cout<<"Scripted name ownership and both textbox waits passed\n";return 0;
        }
        require(argc==2,"Expected original text fixture");std::ifstream file(argv[1]);std::string line;
        std::getline(file,line);require(line=="SERAPH_FIELD_NAME_TEXT_ARM_V1","Text fixture version");
        int rows=0;while(std::getline(file,line)) if(!line.empty()) {
            try {
                std::istringstream row(line);std::string input,expected;FieldNames names;names.members.resize(21);
                input=text(row);for(auto& name:names.members) name=text(row);expected=text(row);
                require(bool(row),"Malformed text fixture row");
                const auto before=names.members;require(fieldNameText(input,names)==expected,"Original ARM text output mismatch");
                require(names.members==before,"Text parser changed member records");++pass;
            } catch(const std::exception& e) {++fail;std::cout<<"FAIL row"<<rows<<": "<<e.what()<<'\n';}++rows;
        }
        require(rows==192,"Original text fixture inventory");ownership();systemText();utf8Sentences();pass+=3;
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" member-name text cases, "<<fail<<" failures\n";return fail?1:0;
}

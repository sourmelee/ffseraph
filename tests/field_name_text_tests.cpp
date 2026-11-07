#include "field_name.h"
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
    bool refused=false;try{fieldSystemText("<job0>",names,refs);}catch(const Unsupported&){refused=true;}
    require(refused,"System text silently accepted a known tag with no provider");
    const BattleVariableText variables=[](int id){return std::array<int,2>{0,-37}.at(id);};
    require(fieldBattleText("<cha<blv0>> <blv1>",names,variables)=="Custom -37",
        "Battle text uses signed variables and nested member names");
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {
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
        require(rows==192,"Original text fixture inventory");ownership();systemText();pass+=2;
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" member-name text cases, "<<fail<<" failures\n";return fail?1:0;
}

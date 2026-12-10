// Included by the sweep. Every retail formation, started from the Debug field
// with startDebugEncounter, runs with the party attacking until the battle
// leaves phase 4, a frame cap, or the first explicit native boundary. The result
// is an inventory of the stops a player can reach in battle, grouped by reason.
// Output is ids and FFSeraph messages only (no game text or data).
struct SweepActor {
    int slot=0,id=0,hp=0,maxHp=0,turns=0;
    std::uint32_t status=0;
};
struct SweepCap {
    int phase=0,menuOwner=-1;
    std::uint32_t flags=0,waitFlags=0;
    bool bottomMessage=false;
    std::vector<SweepActor> actors;
};
struct SweepCase {
    int bank=0,formation=0,frames=0;
    std::string outcome,reason,lastScriptStep;
    std::vector<int> enemies;
    std::optional<SweepCap> cap;
};
std::string sweepGroup(const std::string& reason){
    // Drop the trailing ": formation N from Map M" style context and numbers so stops group by owner.
    std::string out;bool digits=false;
    for(char c:reason.substr(0,reason.find(": formation "))){if(c>='0'&&c<='9'){if(!digits)out+='#';digits=true;}else{out+=c;digits=false;}}
    return out;
}
SweepCase sweepFormation(const NativeSaveState& field,const std::filesystem::path& root,std::uint64_t data,int bank,int id,const Formation& record,unsigned cap,unsigned defend){
    SweepCase result;result.bank=bank;result.formation=id;
    for(const auto& e:record.enemyIds)result.enemies.push_back(int(e));
    auto s=loadNativeSave(field,root,[&](FieldStoryRuntime& r){configure(r,root);},data);
    for(unsigned i=0;i<600&&!s->canOpenFieldMenu();++i)applyStoryInput(*s,StoryInput{});
    s->banks.setVariable(5,0,bank);
    try{s->startDebugEncounter(id,0);}catch(const Unsupported& e){result.outcome="not-started";result.reason=e.what();return result;}
    const auto recordScriptStep=[&]{
        if(s->battleScriptRuntime.trace.empty())return;
        const auto& op=s->battleScriptRuntime.trace.back();
        result.lastScriptStep="pc="+std::to_string(op.pc)+" opcode="+std::to_string(op.opcode)+
            " owner="+std::to_string(op.owner)+" selected="+std::to_string(op.selected)+
            (op.completed?" completed":" waiting");
    };
    bool entered=false;
    try{for(unsigned i=0;i<cap;++i){
        StoryInput input;unsigned key=0;const auto v=s->battle.view();
        if(s->battleGame.current==4){entered=true;
            // BattleMain gives the open dialog input priority over the command menu.
            if(battleBottomMessageArrow(s->battle))key=i%2==0?confirmKey:0;
            else if(i%2==0&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0&&menuActor(*s)){
                if(v.u8(0x7c4c))key=confirmKey;                    // target list: first target
                else if(v.i32(0x6e18)==1)key=commandKey(*s,i<defend?3:1); // command list: Defend first so enemy AI acts, then Attack
                else key=cancelKey;                                // any sub-list: back out
                if(!key)key=confirmKey;
            }else if(i%16==0)key=confirmKey;                       // messages and result screens
        }else if(entered){result.outcome=s->battleGame.current==0||s->canOpenFieldMenu()?"returned-to-field":"left-battle";result.frames=int(i);recordScriptStep();return result;}
        else if(i%16==0)key=confirmKey;
        input.keys=key;input.confirm=key==confirmKey;
        if(applyStoryInput(*s,input).service){result.outcome="field-service";result.frames=int(i);return result;}
        result.frames=int(i)+1;
    }}catch(const Unsupported& e){result.outcome="stop";result.reason=e.what();return result;}
    catch(const std::exception& e){result.outcome="error";result.reason=e.what();return result;}
    result.outcome=entered?"frame-cap":"never-entered";
    if(entered){
        recordScriptStep();
        const auto v=s->battle.view();
        auto& snapshot=result.cap.emplace();
        snapshot.phase=v.i32(0x6dfc);
        if(const auto slot=menuActor(*s);v.u8(0x6e0d)&&slot)snapshot.menuOwner=int(*slot);
        snapshot.flags=v.u32(0x7dec);
        snapshot.waitFlags=v.u32(0x7df4);
        snapshot.bottomMessage=battleBottomMessageArrow(s->battle).has_value();
        for(int slot=0;slot<13;++slot){
            const auto actor=s->battle.actor(unsigned(slot));
            if(actor.u8(0))snapshot.actors.push_back({slot,actor.i32(0x10),actor.i32(0x30),
                actor.i32(0x2c),actor.i32(0x19c),actor.u32(0xb4)});
        }
    }
    return result;
}
int formationSweep(int argc,char** argv){
    // assets reports output --formation-sweep FIRST_BANK LAST_BANK [CAP [DEFEND_FRAMES [ID,ID,... [MEMBER,MEMBER,...]]]]
    const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    const int first=std::stoi(argv[5]),last=std::stoi(argv[6]);const unsigned cap=argc>7?unsigned(std::stoul(argv[7])):12000,defend=argc>8?unsigned(std::stoul(argv[8])):5000;
    auto source=readStoryCheckpoint(reports/"debug-party-prepared-122.ffs");
    require(source.assets==storyAssetFingerprint(root),"Original asset fingerprint");
    Session session(source,root,out);auto& s=*session.state;require(s.debugProfile==1&&s.canOpenFieldMenu(),"Prepared debug field");
    const auto data=storyReplayDataFingerprint(root);
    require(nativeSaveBlocker(s).empty(),"Debug field must be a native safe point: "+nativeSaveBlocker(s));
    auto field=captureNativeSave(s,NativeSaveKind::normal,data,source.assets,1700000000);
    std::set<int> only;if(argc>9){std::istringstream ids(argv[9]);std::string id;while(std::getline(ids,id,','))only.insert(std::stoi(id));}
    auto& party=field.groups.at(field.activeParty);
    if(argc>10){
        std::istringstream ids(argv[10]);std::string id;
        std::set<int> seen;unsigned slot=0;
        party.fill(-1);
        while(std::getline(ids,id,',')){
            std::size_t length=0;
            const int member=std::stoi(id,&length);
            require(length==id.size()&&slot<5&&seen.insert(member).second&&std::any_of(field.members.begin(),field.members.end(),
                [&](const auto& entry){return entry.id==member;}),"Invalid formation sweep party");
            party.at(slot++)=member;
        }
        require(slot>0,"Formation sweep party must have at least one member");
    }
    const auto forms=Bytes::load(root/"form.bin");
    std::ofstream jsonl(out/("formation-sweep-"+std::to_string(first)+"-"+std::to_string(last)+".jsonl"));
    std::map<std::string,unsigned> groups;unsigned cases=0;
    for(int bank=first;bank<=last;++bank)for(int id=1;id<2048;++id){
        Formation record;try{record=formation(forms,unsigned(bank),unsigned(id));}catch(const std::exception&){break;}
        if(!record.found||record.enemyIds.empty()||(!only.empty()&&!only.count(id)))continue;
        const auto r=sweepFormation(field,root,data,bank,id,record,cap,defend);++cases;
        if(r.outcome=="stop")++groups[sweepGroup(r.reason)];
        if(!only.empty())std::cout<<"FORMATION "<<bank<<'/'<<id<<' '<<r.outcome<<" at "<<r.frames<<'\n';
        jsonl<<"{\"runtime\":"<<quote(checkpointRuntime)<<",\"bank\":"<<r.bank<<",\"formation\":"<<r.formation<<",\"outcome\":"<<quote(r.outcome)<<",\"frames\":"<<r.frames
             <<",\"reason\":"<<quote(r.reason)<<",\"group\":"<<quote(r.outcome=="stop"?sweepGroup(r.reason):"")
             <<",\"last_script_step\":"<<quote(r.lastScriptStep)<<",\"party\":[";
        bool comma=false;for(const int member:party)if(member>=0){jsonl<<(comma?",":"")<<member;comma=true;}
        jsonl<<"],\"enemies\":[";
        for(std::size_t k=0;k<r.enemies.size();++k)jsonl<<(k?",":"")<<r.enemies[k];
        jsonl<<']';
        if(r.cap){
            const auto& c=*r.cap;
            jsonl<<",\"frame_cap\":{\"phase\":"<<c.phase<<",\"menu_owner\":"<<c.menuOwner
                 <<",\"flags\":"<<c.flags<<",\"wait_flags\":"<<c.waitFlags
                 <<",\"bottom_message_arrow\":"<<(c.bottomMessage?"true":"false")<<",\"actors\":[";
            bool separate=false;
            for(const auto& actor:c.actors){
                if(separate)jsonl<<',';
                separate=true;
                jsonl<<"{\"slot\":"<<actor.slot<<",\"id\":"<<actor.id<<",\"hp\":"<<actor.hp
                     <<",\"max_hp\":"<<actor.maxHp<<",\"turns\":"<<actor.turns<<",\"status\":"<<actor.status<<'}';
            }
            jsonl<<"]}";
        }
        jsonl<<"}\n"<<std::flush;
    }
    std::cout<<"FORMATIONS "<<cases<<" banks "<<first<<".."<<last<<'\n';
    for(const auto& [g,n]:groups)std::cout<<n<<"\t"<<g<<'\n';
    return 0;
}
// Enemy-spell lab: Goblins x2 (bank 0 formation 1) with the Goblin AI body rewritten in the
// loaded copy of bsc.dat to TARGET <mode>; ACTION 1 <spell>; END_ACTION, so the enemies cast the
// spell on their turns while the party defends. Retail files are not modified.
struct LabCase {
    int spell=0,mode=0,casts=0,returns=0,frames=0,commandTransfers=0,commandReturns=0;
    std::string outcome,reason;
    int partyHPBefore=0,partyHPAfter=0;
};
LabCase enemySpell(const NativeSaveState& field,const std::filesystem::path& root,std::uint64_t data,int spell,int mode,unsigned cap){
    LabCase r;r.spell=spell;r.mode=mode;
    auto s=loadNativeSave(field,root,[&](FieldStoryRuntime& x){configure(x,root);},data);
    for(unsigned i=0;i<600&&!s->canOpenFieldMenu();++i)applyStoryInput(*s,StoryInput{});
    s->banks.setVariable(5,0,0);s->startDebugEncounter(1,0);
    bool patched=false;
    std::array<std::optional<unsigned>,13> casting{},followup{};
    std::set<unsigned> waitingForCommand;
    std::size_t nextTrace=0;
    try{for(unsigned i=0;i<cap;++i){
        auto& script=s->battleScene.script;
        if(!patched&&script.references&&!script.bytes.data.empty()){
            const auto body=mainEntry(script.bytes,0,1).record+8;auto& d=script.bytes.data;
            d.at(body+1)=std::uint8_t(mode);d.at(body+2)=0x64;d.at(body+3)=1;d.at(body+4)=std::uint8_t(spell>>8);d.at(body+5)=std::uint8_t(spell);d.at(body+6)=0xff;
            patched=true;
        }
        if(patched&&!r.partyHPBefore)for(unsigned k=0;k<5;++k)r.partyHPBefore+=s->battle.actor(k).i32(0x30);
        unsigned key=0;const auto v=s->battle.view();
        if(s->battleGame.current==4&&i%2==0&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0&&menuActor(*s)){
            if(v.u8(0x7c4c))key=confirmKey;else if(v.i32(0x6e18)==1)key=commandKey(*s,3);else key=cancelKey;if(!key)key=confirmKey;}
        else if(i%16==0)key=confirmKey;
        StoryInput input;input.keys=key;input.confirm=key==confirmKey;applyStoryInput(*s,input);r.frames=int(i)+1;
        const auto& trace=s->battleScriptRuntime.trace;
        for(;nextTrace<trace.size();++nextTrace){
            const auto& step=trace[nextTrace];
            if(step.completed&&step.opcode==0x68&&unsigned(step.owner)<13&&
               casting[unsigned(step.owner)]&&unsigned(step.selected)<13&&
               s->battle.actor(unsigned(step.selected)).i32(0x474)==46){
                ++r.commandTransfers;
                waitingForCommand.insert(unsigned(step.selected));
            }
        }
        for(unsigned k=0;k<13;++k){
            const auto a=s->battle.actor(k);
            const bool active=a.u8(0)&&a.u8(0x504);
            const auto serial=a.u32(0x50c);
            if(casting[k]&&(!active||serial!=*casting[k])){
                casting[k].reset();
                ++r.returns;
            }
            if(k>=5&&!casting[k]&&active&&a.i32(0x508)==0x12&&a.i32(0x46c)==spell){
                casting[k]=serial;
                ++r.casts;
            }
            if(followup[k]&&(!active||serial!=*followup[k])){
                followup[k].reset();
                ++r.commandReturns;
            }
            if(active&&a.i32(0x508)==10&&a.i32(0x418)==46&&waitingForCommand.erase(k))
                followup[k]=serial;
        }
        if((r.returns>=2&&r.commandReturns==r.commandTransfers)||s->battleGame.current!=4&&patched)break;
    }}catch(const Unsupported& e){r.outcome="stop";r.reason=e.what();}
    catch(const std::exception& e){r.outcome="error";r.reason=e.what();}
    for(unsigned k=0;k<5;++k)r.partyHPAfter+=s->battle.actor(k).i32(0x30);
    if(r.outcome.empty()){
        if(r.commandTransfers!=r.commandReturns)r.outcome="command-not-returned";
        else r.outcome=r.returns>0?"completed":r.casts?"cast-not-returned":"not-cast";
    }
    return r;
}
int enemySpellLab(int argc,char** argv){
    // assets reports output --enemy-spell-lab SPELL:MODE,SPELL:MODE,... [CAP]
    const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    const unsigned cap=argc>6?unsigned(std::stoul(argv[6])):6000;
    auto source=readStoryCheckpoint(reports/"debug-party-prepared-122.ffs");
    require(source.assets==storyAssetFingerprint(root),"Original asset fingerprint");
    Session session(source,root,out);const auto data=storyReplayDataFingerprint(root);
    const auto field=captureNativeSave(*session.state,NativeSaveKind::normal,data,storyAssetFingerprint(root),1700000000);
    std::ofstream jsonl(out/"enemy-spell-lab.jsonl");std::istringstream list(argv[5]);std::string item;bool all=true;
    while(std::getline(list,item,',')){const auto colon=item.find(':');const int spell=std::stoi(item.substr(0,colon)),mode=colon==std::string::npos?2:std::stoi(item.substr(colon+1));
        const auto r=enemySpell(field,root,data,spell,mode,cap);
        jsonl<<"{\"spell\":"<<r.spell<<",\"target_mode\":"<<r.mode<<",\"outcome\":"<<quote(r.outcome)<<",\"casts\":"<<r.casts<<",\"returns\":"<<r.returns
             <<",\"command_transfers\":"<<r.commandTransfers<<",\"command_returns\":"<<r.commandReturns
             <<",\"frames\":"<<r.frames<<",\"party_hp_before\":"<<r.partyHPBefore<<",\"party_hp_after\":"<<r.partyHPAfter<<",\"reason\":"<<quote(r.reason)<<"}\n"<<std::flush;
        std::cout<<r.spell<<" "<<r.outcome<<" casts="<<r.casts<<" returns="<<r.returns<<" hp "<<r.partyHPBefore<<"->"<<r.partyHPAfter<<" "<<r.reason<<'\n';
        all&=r.outcome=="completed";}
    // Exit 2 when any listed spell did not complete, so the list can be a contract.
    return all?0:2;
}

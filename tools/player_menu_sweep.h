// Player menu sweeps start an unmodified retail formation from a copied Debug party.
bool openPlayerSweepTurn(FieldStoryRuntime& s){
    const auto tick=[&](unsigned key){
        StoryInput input;input.keys=key;input.confirm=key==confirmKey;
        require(!applyStoryInput(s,input).service,"Unhandled field service");
    };
    for(unsigned i=0;i<600&&!s.canOpenFieldMenu();++i)tick(0);
    s.banks.setVariable(5,0,0);
    s.startDebugEncounter(1,0);
    for(unsigned i=0;i<1200&&!commandReady(s,0);++i){
        const auto owner=menuActor(s);
        tick(i%2==0&&owner&&*owner!=0?commandKey(s,3):0);
    }
    return commandReady(s,0);
}

// Exercise the exact retail Item or Throw rows from independent Debug copies.
int playerItemSweep(int argc,char** argv,bool throwItems=false){
    const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];
    std::filesystem::create_directories(out);
    std::set<int> selected;
    if(argc>=6){
        std::istringstream ids(argv[5]);std::string id;
        while(std::getline(ids,id,','))selected.insert(std::stoi(id));
    }
    const int command=throwItems?37:2;
    const int stock=argc==7?std::stoi(argv[6]):2;
    require(stock>=1&&stock<=99,"Starting stock must be in the range 1 to 99");
    const auto source=readStoryCheckpoint(reports/"debug-party-prepared-122.ffs");
    const auto artwork=storyAssetFingerprint(root);
    require(source.assets==artwork,"Original asset fingerprint");
    Session session(source,root,out);
    auto& anchor=*session.state;
    if(throwItems)debugSelectAbility(session,82,0);
    const auto data=storyReplayDataFingerprint(root);
    const auto field=captureNativeSave(anchor,NativeSaveKind::normal,data,artwork,1700000000);
    const int ally=field.groups.at(field.activeParty).at(1);
    const auto& game=anchor.battlePersistent;
    const auto anchorState=nativePersistentFingerprint(field);
    std::ofstream rows(out/(throwItems?"player-throw-sweep.jsonl":"player-item-sweep.jsonl"));rows<<std::boolalpha;
    require(bool(rows),"Open player item sweep output");
    std::map<std::string,unsigned> totals;
    for(const auto& [id,record]:game.items){
        if(!battleItemSelectable(game,command,id,true)||(!selected.empty()&&!selected.count(id)))continue;
        auto scenario=field;
        auto bag=*anchor.banks.inventory;
        addEquipmentInventoryItem(bag,game,id,stock-bag.stock(id));
        scenario.slots=bag.slots;scenario.counts=bag.counts;
        const auto item=record.view();
        unsigned cure=0;
        const auto payload=game.magic.find(item.u16(0x1c));
        if(!throwItems&&payload!=game.magic.end()&&payload->second.view().u8(0x3e)==2)cure=payload->second.view().u16(0x40);
        for(auto& member:scenario.members){
            if(member.id!=field.groups.at(field.activeParty).at(0)&&member.id!=ally)continue;
            auto image=member.image.view();
            image.put32(0x118,std::max(1,image.i32(0x1f0)/2));
            image.put32(0x11c,image.i32(0x1f4)/2);
            if(member.id==ally&&cure){
                const unsigned status=cure&(~cure+1U);
                image.put32(0x120,status);
                if(status==0x80)image.put32(0x118,0);
            }
        }
        auto state=loadNativeSave(scenario,root,[&](FieldStoryRuntime& s){configure(s,root);},data);
        auto& s=*state;
        Live result;
        auto start=storyStateFingerprint(s);
        auto rng=s.battlePersistent.random.used();
        int allyMPBefore=0;
        try{
            if(!openPlayerSweepTurn(s))result.status="command-menu-not-reached";
            else{
                start=storyStateFingerprint(s);
                rng=s.battlePersistent.random.used();
                allyMPBefore=s.battle.actor(1).i32(0x38);
                result=runDebugLiveCase(s,{command,0,true,id},0);
            }
        }catch(const Unsupported& e){result.status="encounter-or-menu-boundary";result.reason=e.what();}
        const int remaining=s.banks.inventory->stock(id);
        const int expected=stock-int(throwItems||(item.u16(0x20)&0x10U));
        const auto& finalSlots=s.banks.inventory->slots.at(s.banks.inventory->activeBag);
        const bool stillListed=std::find(finalSlots.begin(),finalSlots.end(),id)!=finalSlots.end();
        const int allyMPAfter=s.battle.actor(1).i32(0x38);
        if(result.returned&&(remaining!=expected||stillListed!=(expected>0))){
            result.status="stock-mismatch";
            result.reason="Returned with "+std::to_string(remaining)+" items; expected "+std::to_string(expected);
        }else if(result.returned&&(throwItems?
                 (result.hpBefore[5]==result.hpAfter[5]&&result.hpBefore[6]==result.hpAfter[6]):
                 (result.hpBefore[1]==result.hpAfter[1]&&result.statusBefore[1]==result.statusAfter[1]&&allyMPBefore==allyMPAfter))){
            result.status="returned-without-observed-item-effect";
        }
        rows<<"{\"item\":"<<id<<",\"payload\":"<<item.u16(0x1c)<<",\"formation\":"<<s.battle.view().i32(0x7dc4)
            <<",\"stock_before\":"<<stock<<",\"stock_after\":"<<remaining<<",\"stock_expected\":"<<expected
            <<",\"still_listed\":"<<stillListed
            <<",\"ally_mp_before\":"<<allyMPBefore<<",\"ally_mp_after\":"<<allyMPAfter
            <<",\"rng_draws\":"<<s.battlePersistent.random.used()-rng
            <<",\"data\":\""<<data<<"\",\"anchor\":\""<<anchorState<<"\",\"start\":\""<<start
            <<"\",\"final\":\""<<storyStateFingerprint(s)<<"\",\"trial\":";
        writeLive(rows,result);rows<<"}\n"<<std::flush;
        ++totals[result.status];
        if(result.status!="turn-returned")std::cout<<"ITEM "<<id<<' '<<result.status<<' '<<result.reason<<'\n';
    }
    require(!totals.empty(),"No retail Item rows selected");
    for(const auto& [status,count]:totals)std::cout<<count<<'\t'<<status<<'\n';
    if(!selected.empty()&&totals["turn-returned"]!=selected.size())return 2;
    return 0;
}

// Select twice through the live menu, including a stack that runs out between passes.
int playerWItemSweep(char** argv){
    const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];
    std::filesystem::create_directories(out);
    const auto source=readStoryCheckpoint(reports/"debug-party-prepared-122.ffs");
    const auto artwork=storyAssetFingerprint(root);
    require(source.assets==artwork,"Original asset fingerprint");
    Session session(source,root,out);
    debugSelectAbility(session,75,0);
    const auto& anchor=*session.state;
    const auto data=storyReplayDataFingerprint(root);
    const auto field=captureNativeSave(anchor,NativeSaveKind::normal,data,artwork,1700000000);
    const auto& party=field.groups.at(field.activeParty);
    struct Selection {const char* name;int first,second,stock,firstTarget;};
    constexpr int potion=420,ether=423,phoenix=426;
    const std::array<Selection,4> selections{{
        {"distinct-targets",potion,ether,1,0},
        {"same-stack-two",potion,potion,2,1},
        {"same-stack-last",potion,potion,1,1},
        {"revive-then-heal",phoenix,potion,1,1},
    }};
    std::ofstream rows(out/"player-w-item-lab.jsonl");rows<<std::boolalpha;
    require(bool(rows),"Open W-Item lab output");
    bool passed=true;
    for(const auto& [name,first,second,stock,firstTarget]:selections){
        auto scenario=field;
        auto bag=*anchor.banks.inventory;
        for(const int item:std::set<int>{first,second})
            addEquipmentInventoryItem(bag,anchor.battlePersistent,item,stock-bag.stock(item));
        scenario.slots=bag.slots;scenario.counts=bag.counts;
        for(auto& member:scenario.members){
            if(member.id!=party.at(0)&&member.id!=party.at(1))continue;
            auto image=member.image.view();
            const bool ko=member.id==party.at(1)&&first==phoenix;
            image.put32(0x118,ko?0:std::max(1,image.i32(0x1f0)/2));
            image.put32(0x11c,image.i32(0x1f4)/2);
            if(ko)image.put32(0x120,0x80);
        }
        auto state=loadNativeSave(scenario,root,[&](FieldStoryRuntime& s){configure(s,root);},data);
        auto& s=*state;
        require(openPlayerSweepTurn(s),"Reach the W-Item command menu");
        const auto start=storyStateFingerprint(s);
        const auto rng=s.battlePersistent.random.used();
        const auto ally=s.battle.actor(1);
        const int beforeMP=ally.i32(0x38);
        const auto result=runDebugLiveCase(s,{26,0,true,first,second,{firstTarget,1}},0);
        const int afterMP=ally.i32(0x38);
        const int firstStock=s.banks.inventory->stock(first),secondStock=s.banks.inventory->stock(second);
        const auto& slots=s.banks.inventory->slots.at(s.banks.inventory->activeBag);
        const bool consumed=firstStock==0&&secondStock==0&&
            std::none_of(slots.begin(),slots.end(),[&](int item){return item==first||item==second;});
        const int casterHP=result.hpAfter[0]-result.hpBefore[0],allyHP=result.hpAfter[1]-result.hpBefore[1];
        const bool applied=second==ether?casterHP==100&&allyHP==0&&afterMP==beforeMP+50:
            first==phoenix?casterHP==0&&allyHP>100&&!(result.statusAfter[1]&0x80U)&&afterMP==beforeMP:
            casterHP==0&&allyHP==stock*100&&afterMP==beforeMP;
        const bool exhausted=first==second&&stock==1;
        const bool ok=result.returned&&result.target==firstTarget&&result.itemActionPasses==std::set<int>{0,1}&&
            result.itemStockExhausted==exhausted&&consumed&&applied&&result.mpAfter==result.mpBefore;
        passed&=ok;
        rows<<"{\"case\":"<<quote(name)<<",\"first\":"<<first<<",\"second\":"<<second<<",\"stock_before\":"<<stock
            <<",\"first_stock_after\":"<<firstStock<<",\"second_stock_after\":"<<secondStock<<",\"consumed\":"<<consumed
            <<",\"stock_exhausted_during_action\":"<<result.itemStockExhausted
            <<",\"ally_mp_before\":"<<beforeMP<<",\"ally_mp_after\":"<<afterMP<<",\"item_passes\":[";
        bool comma=false;for(const int pass:result.itemActionPasses){rows<<(comma?",":"")<<pass;comma=true;}
        rows<<"],\"data\":\""<<data<<"\",\"start\":\""<<start<<"\",\"final\":\""<<storyStateFingerprint(s)
            <<"\",\"rng_draws\":"<<s.battlePersistent.random.used()-rng<<",\"passed\":"<<ok<<",\"trial\":";
        writeLive(rows,result);rows<<"}\n"<<std::flush;
        std::cout<<"W-ITEM "<<name<<' '<<(ok?"passed":"failed")<<' '<<result.status
            <<" HP "<<casterHP<<'/'<<allyHP<<" ally MP "<<beforeMP<<" -> "<<afterMP<<' '<<result.reason<<'\n';
    }
    return passed?0:2;
}

// A leaf probe cannot supply some full action services. Use this route to
// distinguish those probe gaps from an actual stop on the current defaults.
int playerAbilityLab(char** argv,std::optional<int> callSpell={}){
    const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];
    std::filesystem::create_directories(out);
    const auto source=readStoryCheckpoint(reports/"debug-party-prepared-122.ffs");
    const auto artwork=storyAssetFingerprint(root);
    require(source.assets==artwork,"Original asset fingerprint");
    Session session(source,root,out);
    if(callSpell)debugSelectAbility(session,48,0);
    const auto data=storyReplayDataFingerprint(root);
    auto field=captureNativeSave(*session.state,NativeSaveKind::normal,data,artwork,1700000000);
    if(callSpell){
        require(*callSpell==0||*callSpell==49,"Call scenario expects no learned summons or Sylph");
        const int actor=field.groups.at(field.activeParty).at(0);
        auto& shared=field.sharedMagic.at(field.bagSide);
        for(unsigned id=49;id<=62;++id){
            const auto bit=std::uint8_t(1U<<(id&7));
            shared[id/8]&=std::uint8_t(~bit);
            for(auto& member:field.members){
                auto m=member.image.view();
                m.put8(0x5c+id/8,(m.u8(0x5c+id/8)&std::uint8_t(~bit))|
                    (member.id==actor&&int(id)==*callSpell?bit:0U));
            }
        }
    }
    auto state=loadNativeSave(field,root,[&](FieldStoryRuntime& s){configure(s,root);},data);
    require(openPlayerSweepTurn(*state),"Reach the current battle command menu");
    const auto start=storyStateFingerprint(*state);
    const auto rng=state->battlePersistent.random.used();
    const auto result=runDebugLiveCase(*state,callSpell?DebugMenuCase{27,0,true}:
        DebugMenuCase{std::stoi(argv[5]),std::stoi(argv[6]),true},0);
    const bool child=result.actions.count(2)!=0;
    bool failureMessage=false;
    if(callSpell)for(const auto& step:state->battleScriptRuntime.trace)
        if(step.owner==0&&step.completed&&step.opcode==12&&state->battleScene.script.bytes.sbe16(step.pc+1)==49)
            failureMessage=true;
    std::ofstream outFile(out/"player-ability-lab.json");
    require(bool(outFile),"Open player ability lab output");
    outFile<<std::boolalpha<<"{\"start\":\""<<start<<"\",\"final\":\""<<storyStateFingerprint(*state)
        <<"\",\"rng_draws\":"<<state->battlePersistent.random.used()-rng;
    if(callSpell)outFile<<",\"known_summon\":"<<*callSpell<<",\"summon_child\":"<<child<<",\"failure_message\":"<<failureMessage;
    outFile<<",\"trial\":";
    writeLive(outFile,result);outFile<<"}\n";
    std::cout<<"ABILITY "<<result.command<<' '<<result.spell<<' '<<result.status
        <<" MP "<<result.mpBefore<<" -> "<<result.mpAfter<<' '<<result.reason<<'\n';
    const bool callExpected=!callSpell||(child==(*callSpell>0)&&failureMessage==(*callSpell==0));
    return callExpected&&result.returned&&result.mpBefore-result.mpAfter==result.cost&&
        result.charges==int(result.cost>0)?0:2;
}

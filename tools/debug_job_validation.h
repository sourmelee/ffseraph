// Included by the execution sweep. The original historical sweep stays separate.
struct DebugLoadout {int member=0,job=0,ability=0,command=0;};
struct DebugMenuCase {
    int command=0,spell=0;bool enabled=false;int item=0,secondItem=0;
    std::array<int,2> itemTargets{1,1};
};

std::vector<DebugMenuCase> debugBattleCases(const Presence& menu,const FieldStoryRuntime& s) {
    std::vector<DebugMenuCase> cases;
    for(const int cmd:menu.commands) {
        const auto list=menu.lists.find(cmd);
        if(list!=menu.lists.end()) {
            for(const auto& [id,enabled]:list->second)cases.push_back({cmd,id,enabled});
        } else if(s.battlePersistent.commands.at(cmd).view().u32(0x20)<=1 && cmd!=2)
            cases.push_back({cmd,0,s.battle.view().u8(0x6f84+cmd)!=0});
    }
    return cases;
}

Probe debugCommandProbe(const FieldStoryRuntime& source,int command) {
    auto battle=static_cast<const BattleState&>(source.battle);
    auto game=source.battlePersistent;
    game.random.inject({});
    auto a=battle.actor(0);auto v=battle.view();Probe result;
    a.put8(0x504,1);a.put32(0x608,0);a.put32(0x508,10);a.put32(0x50c,0);a.put32(0x510,3);a.put32(0x418,command);
    v.put32(0x8130,0);v.put32(0x8134,1);v.put32(0x8138,0);v.put32(0x6ce8,0);v.put32(0x7df4,0);
    for(unsigned i=1;i<13;++i)v.put32(0x8138+4*i,UINT32_MAX);
    const auto before=battle.words;
    BattleActionServices services;
    services.startScript=[](unsigned,unsigned,unsigned,int id){throw ProbeEntry("bank-1 script handoff "+std::to_string(id));};
    services.hideStatus=[](unsigned){throw ProbeEntry("hide status");};
    try{execBattleCharacterActions(battle,game,5,services);result.classification="dispatch-returned";}
    catch(const ProbeEntry& e){result.classification="dispatch-reached-service";result.reason=e.what();}
    catch(const Unsupported& e){result.classification="dispatch-boundary";result.reason=e.what();}
    catch(const std::exception& e){result.classification="context-error";result.reason=e.what();}
    result.unchanged=before==battle.words;return result;
}

Live runDebugLiveCase(FieldStoryRuntime& s,const DebugMenuCase& test,unsigned actor,
    Session* session=nullptr,const std::string& capture={}) {
    auto a=s.battle.actor(actor);
    Live result;result.spell=test.spell;result.command=test.command;result.mpBefore=a.i32(0x38);
    if(session)result.replayMs=session->replayMs;
    const int selection=test.item?test.item:test.spell;
    if(test.spell)result.cost=battleMagicCost(s.battlePersistent,a,s.battlePersistent.magic.at(test.spell).view());
    for(unsigned slot=0;slot<13;++slot){
        result.hpBefore[slot]=s.battle.actor(slot).i32(0x30);result.statusBefore[slot]=s.battle.actor(slot).u32(0xb4);
        result.rowBefore[slot]=s.battle.actor(slot).i32(0xa0);result.baseBefore[slot]=s.battle.actor(slot).i32(0x63c);
    }
    int previousMP=result.mpBefore;const auto effects=s.battleEffects.history.size();
    bool capturedMessage=false;
    const auto stopped=[&](const std::exception& error){
        result.reason=error.what();const auto owner=battleActorSlot(s.battle.view().u64(0x6d70));
        if(owner)result.boundaryActor=*owner;
        const auto& script=s.battleScriptRuntime;
        if(script.active&&!script.trace.empty()&&!script.trace.back().completed)
            result.boundaryActor=script.trace.back().owner;
        result.status=result.submitted&&result.boundaryActor==int(actor)?"submitted-action-boundary":"encounter-or-menu-boundary";
    };
    try {
        for(unsigned tick=0;tick<1200;++tick) {
            const auto v=s.battle.view();const auto owner=menuActor(s);unsigned key=0;
            if(test.command==34&&commandReady(s,actor)&&(a.u32(0xc0)&0x40000000U)){
                result.status="native-menu-handoff";
                result.reason="Memorandom rebuilt the command menu with IDs";
                for(const int id:s.battleControls.rows[0].values)result.reason+=' '+std::to_string(id);
                break;
            }
            if(tick%2==0&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0){
                if(owner==std::optional<unsigned>(actor)&&!result.submitted){
                    const int pass=a.i32(0x478);
                    const int item=pass==1&&test.secondItem?test.secondItem:test.item;
                    if(v.u8(0x7c4c)){
                        key=confirmKey;
                        if(item&&(test.command==2||test.secondItem)){
                            const auto& targets=s.battleControls.rows.at(unsigned(pass+3));
                            if(const auto ally=toward(targets,test.itemTargets.at(unsigned(pass))))key=ally;
                        }
                    }
                    else if(v.i32(0x6e18)==1){
                        key=commandKey(s,test.command);
                        if(!key&&commandReady(s,actor)){result.status="command-unavailable";break;}
                    }
                    else if(v.i32(0x6e18)==2){
                        const auto& rows=s.battleControls.rows.at(unsigned(a.i32(0x478)+1));
                        const auto found=std::find(rows.values.begin(),rows.values.end(),test.spell);
                        if(found==rows.values.end() || !v.u8(0x79cc+unsigned(found-rows.values.begin()))){
                            result.status="spell-unavailable";break;
                        }
                        key=toward(rows,test.spell);
                    }else if(v.i32(0x6e18)==3&&!test.spell){
                        const auto& rows=s.battleControls.rows.at(unsigned(a.i32(0x478)+1));
                        const int header=(v.u32(0x6e14)&2U)?v.i32(0x6fc4):0;
                        for(int index=header;index<int(rows.values.size());++index)if(rows.values[index]>0&&
                            (!item||rows.values[index]==item)&&v.u8(0x79cc+index-header)){
                            key=toward(rows,rows.values[index]);break;
                        }
                        if(!key){result.status="item-unavailable";break;}
                    }
                }else if(owner&&*owner!=actor)key=commandKey(s,3);
            }
            if(!session||capture.empty()){
                StoryInput input;input.keys=key;input.confirm=key==confirmKey;
                require(!applyStoryInput(s,input).service,"Unhandled field service");
            }else{
                const auto first=s.battleScriptRuntime.trace.size();
                session->tick(key);
                const auto& trace=s.battleScriptRuntime.trace;
                for(auto index=first;!capturedMessage&&index<trace.size();++index){
                    if(trace[index].completed&&trace[index].opcode==12&&battleTopMessageText(s.battle)){
                        session->save(capture+"-message");capturedMessage=true;
                    }
                }
            }
            ++result.frames;
            result.submitted|=a.i32(0x474)==test.command&&(!selection||a.i32(0x47c)==selection)&&
                (!test.secondItem||(a.i32(0x478)==2&&a.i32(0x480)==test.secondItem))&&!v.u8(0x6e0d);
            if(result.submitted&&result.target<0)if(const auto target=battleActorSlot(a.u64(0x4a0)))result.target=*target;
            if(result.submitted&&a.u8(0x504)){
                const bool selectedRoot=a.i32(0x508)==10&&a.i32(0x418)==test.command&&
                    (!selection||a.i32(0x424)==selection);
                result.parent|=selectedRoot;
                if(result.parent){
                    const int depth=a.i32(0x608);
                    if(depth>=0&&depth<25){
                        const int action=a.i32(0x508+32*unsigned(depth));
                        result.actions.insert(action);
                        if(test.secondItem&&action==2){
                            result.itemActionPasses.insert(a.i32(0x41c));
                            result.itemStockExhausted|=a.i32(0x510+32*unsigned(depth))==500;
                        }
                    }
                }
            }
            const int mp=a.i32(0x38);if(mp<previousMP)++result.charges;previousMP=mp;
            if(result.parent&&!a.u8(0x504)&&a.i32(0x608)==-1){
                result.returned=true;result.status="turn-returned";break;
            }
            if(result.submitted&&!result.parent&&commandReady(s,actor)){
                result.status="menu-returned-before-action";break;
            }
            if(s.battleGame.current!=4){result.status=result.submitted?"battle-ended-after-submit":"battle-ended-before-submit";break;}
        }
    }catch(const Stop& e){if(session)session->saveStop(capture,e);stopped(e);}
    catch(const Unsupported& e){stopped(e);}
    catch(const std::exception& e){result.status="harness-error";result.reason=e.what();}
    if(result.returned&&session&&!capture.empty())session->save(capture+"-return");
    if(result.status.empty())result.status="frame-budget";
    result.effect=s.battleEffects.history.size()>effects;
    result.frame=s.frame;result.mpAfter=a.i32(0x38);
    for(unsigned slot=0;slot<13;++slot){
        result.hpAfter[slot]=s.battle.actor(slot).i32(0x30);result.statusAfter[slot]=s.battle.actor(slot).u32(0xb4);
        result.rowAfter[slot]=s.battle.actor(slot).i32(0xa0);result.baseAfter[slot]=s.battle.actor(slot).i32(0x63c);
    }
    return result;
}

Live debugLiveCase(const StoryCheckpoint& prefix,const std::filesystem::path& root,
    const std::filesystem::path& out,const DebugMenuCase& test,unsigned actor=0,const std::string& capture={}) {
    Session session(prefix,root,out);
    return runDebugLiveCase(*session.state,test,actor,&session,capture);
}

void debugFieldPulse(Session& session,unsigned key){
    session.tick(key|fieldMenuGridInput);session.tick(fieldMenuGridInput);
}

void debugSelectJob(Session& session,unsigned actor,int job,bool removeEquipment){
    auto& s=*session.state;
    const int member=s.scene.partyMembers->ids().at(actor);
    if(s.battlePersistent.members.at(member).view().u8(0x34)==job)return;
    StoryInput open;open.kind=StoryInput::Kind::fieldMenuJob;open.amount=1;
    session.journal.append(open);applyStoryInput(s,open);
    for(unsigned i=0;i<50&&(!s.fieldMenu.active()||s.fieldMenu.state.view().i32(4)!=1);++i)session.tick();
    require(s.fieldMenu.active(),"Open actual Jobs menu");
    const auto v=s.fieldMenu.state.view();
    require(v.i32(0x20)==2,"Initial party menu cursor");
    debugFieldPulse(session,upKey);debugFieldPulse(session,confirmKey);
    if(actor)debugFieldPulse(session,downKey);
    require(v.i32(0x38)==int(actor),"Select the intended job member");
    debugFieldPulse(session,confirmKey);debugFieldPulse(session,confirmKey);
    require(v.i32(0x10)==1&&v.i32(0x40)==1,"Enter actual job choice grid");
    BattleMenuRows grid;grid.columns=4;
    for(int i=0;i<v.i32(0x3c0);++i)grid.values.push_back(v.i32(0x370+4*i));
    for(unsigned i=0;i<12&&v.i32(0x40)==1;++i){grid.cursor=v.i32(0x28);debugFieldPulse(session,toward(grid,job));}
    require(v.i32(0x40)==2&&fieldJobChoice(v)==job,"Preview the intended retail job");
    debugFieldPulse(session,confirmKey);
    require(v.i32(0x10)==2&&s.battlePersistent.members.at(member).view().u8(0x34)==job,"Confirm actual job change");
    if(removeEquipment){
        debugFieldPulse(session,cancelKey);
        require(v.i32(0x10)==5,"Open equipment after job change");
        for(unsigned i=0;i<15&&v.i32(0x40)!=1;++i)session.tick();
        debugFieldPulse(session,0x800);
        const auto m=s.battlePersistent.members.at(member).view();
        for(unsigned part=0;part<5;++part)require(!m.i16(0x4e +2*part),"Remove gear using the actual Equipment screen");
    }
    for(unsigned i=0;i<60&&!s.canOpenFieldMenu();++i)debugFieldPulse(session,cancelKey);
    require(s.canOpenFieldMenu(),"Close actual party menu after job change");
}

void debugSelectAbility(Session& session,int ability,int companion,int third=0){
    auto& s=*session.state;
    const int member=s.scene.partyMembers->ids().at(0);
    StoryInput open;open.kind=StoryInput::Kind::fieldMenuJob;open.amount=1;
    session.journal.append(open);applyStoryInput(s,open);
    for(unsigned i=0;i<50&&(!s.fieldMenu.active()||s.fieldMenu.state.view().i32(4)!=1);++i)session.tick();
    require(s.fieldMenu.active(),"Open actual party menu");
    const auto v=s.fieldMenu.state.view();
    require(v.i32(0x20)==2,"Initial party menu cursor");
    debugFieldPulse(session,upKey);debugFieldPulse(session,rightKey);
    debugFieldPulse(session,confirmKey);debugFieldPulse(session,confirmKey);
    require(v.i32(0x10)==2&&v.i32(0x38)==0,"Open Sol's actual Ability screen");
    const auto m=s.battlePersistent.members.at(member).view();
    const int innate=m.i16(0x2f4);
    const auto moveCell=[&](int cell){
        for(unsigned i=0;i<6&&v.i32(0x28)!=cell;++i)debugFieldPulse(session,v.i32(0x28)>cell?upKey:downKey);
        require(v.i32(0x28)==cell,"Reach the intended editable ability cell");
    };
    for(unsigned cell=0;cell<readAbilitySlots(m).capacity;++cell)if(readAbilitySlots(m).cells[cell]>0){
        moveCell(innate+cell);debugFieldPulse(session,confirmKey);
        require(v.i32(0x40)==1&&v.i32(0x2c)==0,"Choose the empty row before equipping");
        debugFieldPulse(session,confirmKey);
        require(v.i32(0x40)==0&&readAbilitySlots(m).cells[cell]==0,"Clear the slot through the Ability menu");
    }
    const auto select=[&](int id){
        const auto slots=readAbilitySlots(m);
        const auto empty=std::find(slots.cells.begin(),slots.cells.begin()+slots.capacity,0);
        require(empty!=slots.cells.begin()+slots.capacity,"Editable ability cell for this loadout");
        const int cell=int(empty-slots.cells.begin());
        moveCell(innate+cell);debugFieldPulse(session,confirmKey);
        const auto& choices=s.battlePersistent.selectAbilities;
        const auto end=choices.begin()+s.battlePersistent.selectAbilityCount;
        const auto found=std::find(choices.begin(),end,id);
        require(found!=end&&v.i32(0x40)==1,"Find learned ability in the actual list");
        const int row=int(found-choices.begin())+1;
        for(unsigned i=0;i<=choices.size()&&v.i32(0x2c)!=row;++i)debugFieldPulse(session,v.i32(0x2c)>row?upKey:downKey);
        require(v.i32(0x2c)==row,"Reach the intended learned ability");
        debugFieldPulse(session,confirmKey);
        require(v.i32(0x40)==0&&readAbilitySlots(m).cells[cell]==id,"Equip learned ability through the actual menu");
    };
    select(ability);
    if(companion)select(companion);
    if(third)select(third);
    for(unsigned i=0;i<60&&!s.canOpenFieldMenu();++i)debugFieldPulse(session,cancelKey);
    require(s.canOpenFieldMenu(),"Close actual party menu after equipping the ability");
}

int debugAbilityLoadouts(const StoryCheckpoint& source,const std::filesystem::path& root,
    const std::filesystem::path& out,unsigned shard,unsigned count){
    std::ifstream requests(out/"ability-loadouts.txt");
    std::ofstream report(out/("ability-jobs-"+std::to_string(shard)+".jsonl"));
    std::ofstream cases(out/("loadout-cases-ability-"+std::to_string(shard)+".txt"));
    require(bool(requests)&&bool(report)&&bool(cases),"Open learned ability loadout reports");
    unsigned index=0;
    std::string line;
    while(std::getline(requests,line)){
        std::istringstream request(line);
        int command,ability,resourceCompanion=0;
        require(bool(request>>command>>ability),"Read learned command and ability IDs");
        request>>resourceCompanion;
        if(index++%count!=shard)continue;
        for(const int companion:{resourceCompanion,26}){
            auto stem="ability-"+std::to_string(ability);
            if(companion)stem+="-with-"+std::to_string(companion);
            Session session(source,root,out);auto& s=*session.state;
            Entry entry;
            bool equipped=false,listed=false;
            try{
                for(unsigned i=0;i<120&&!s.canOpenFieldMenu();++i)session.tick(s.fieldMenu.active()&&i%2==0?cancelKey:0);
                require(s.debugProfile==1&&s.canOpenFieldMenu(),"Real Debug field state");
                if(resourceCompanion)debugSelectJob(session,0,1,true);
                debugSelectAbility(session,ability,companion);equipped=true;
                entry=enter(session);
                if(entry.ready){
                    session.save(stem);
                    for(const auto& test:debugBattleCases(enumerateMenus(session),s))if(test.command==command){
                        cases<<stem<<" 0 "<<test.command<<' '<<test.spell<<' '<<test.enabled<<'\n';
                        listed=true;
                    }
                    if(!listed)entry.status="command-not-selectable-in-this-loadout";
                }
            }catch(const std::exception& e){entry.status=equipped?"battle-menu-or-encounter-boundary":"ability-menu-boundary";entry.reason=e.what();}
            report<<"{\"ability\":"<<ability<<",\"command\":"<<command<<",\"companion_ability\":"<<companion<<",\"result\":"<<quote(entry.status)
                <<",\"reason\":"<<quote(entry.reason)<<"}\n"<<std::flush;
            std::cout<<stem<<' '<<entry.status<<' '<<entry.reason<<'\n';
            if(resourceCompanion||companion||listed||command!=25)break;
        }
    }
    return 0;
}

int debugJobLoadouts(const StoryCheckpoint& source,const std::filesystem::path& root,
    const std::filesystem::path& out,unsigned shard,unsigned count){
    Session field(source,root,out);
    auto& s=*field.state;
    for(unsigned i=0;i<120&&!s.canOpenFieldMenu();++i)field.tick(s.fieldMenu.active()&&i%2==0?cancelKey:0);
    require(s.debugProfile==1&&s.canOpenFieldMenu(),"Real Debug field state");
    const auto idle=field.checkpoint();
    const auto party=s.scene.partyMembers->ids();
    std::ofstream report(out/("loadout-jobs-"+std::to_string(shard)+".jsonl"));
    std::ofstream cases(out/("loadout-cases-"+std::to_string(shard)+".txt"));
    require(bool(report)&&bool(cases),"Open job loadout reports");
    unsigned index=0;
    for(unsigned actor=0;actor<2;++actor){
        const auto m=s.battlePersistent.members.at(party[actor]).view();
        for(const int job:debugPlayableJobs(s.memberTables,m.u8(0x32))){
            if(actor&&job<=8)continue; // Shared jobs use Sol as their battle specimen.
            if(index++%count!=shard)continue;
            const auto stem="job-"+std::to_string(party[actor])+"-"+std::to_string(job);
            for(const bool removeEquipment:{false,true}){
                Entry entry;
                bool selected=false;
                const auto prefix=stem+(removeEquipment?"-no-gear":"");
                Session session(idle,root,out);
                try{
                    debugSelectJob(session,actor,job,removeEquipment);selected=true;
                    entry=enter(session,actor);
                    if(entry.ready){
                        require(session.state->battle.actor(actor).i32(0x10)==party[actor],"Battle actor matches the chosen job member");
                        session.save(prefix);
                        for(const auto& test:debugBattleCases(enumerateMenus(session,actor),*session.state))
                            cases<<prefix<<' '<<actor<<' '<<test.command<<' '<<test.spell<<' '<<test.enabled<<'\n';
                        cases<<std::flush;
                    }
                }catch(const Stop& stop){
                    session.saveStop(prefix,stop);
                    entry.status=selected?"battle-menu-or-encounter-boundary":"job-menu-boundary";entry.reason=stop.reason;
                    if(session.state->battleGame.current==4)entry.formation=session.state->battle.view().i32(0x7dc4);
                }catch(const std::exception& e){
                    entry.status=selected?"battle-menu-or-encounter-boundary":"job-menu-boundary";entry.reason=e.what();
                    if(session.state->battleGame.current==4)entry.formation=session.state->battle.view().i32(0x7dc4);
                }
                report<<"{\"member\":"<<party[actor]<<",\"job\":"<<job<<",\"formation\":"<<entry.formation
                    <<",\"equipment\":"<<quote(removeEquipment?"removed-through-menu":"normal-job-flow")
                    <<",\"result\":"<<quote(entry.status)<<",\"reason\":"<<quote(entry.reason)<<"}\n"<<std::flush;
                std::cout<<prefix<<' '<<entry.status<<' '<<entry.reason<<'\n';
                if(removeEquipment||entry.reason.find("AppearBtlCharacter requires SetMagicStatus(1,10)")==std::string::npos)break;
            }
        }
    }
    return 0;
}

int debugJobs(int argc,char** argv) {
    require(argc==7||argc==9||argc==10,"Expected --debug-jobs checkpoint glyph-widths [mode] [shard shard-count]");
    const std::filesystem::path root=argv[1],out=argv[3];std::filesystem::create_directories(out);
    std::ifstream metrics(argv[6]);std::uint64_t layout=0;metrics>>layout;
    desktopWidths.emplace();for(auto& n:*desktopWidths)metrics>>n;
    const auto source=readStoryCheckpoint(argv[5]);
    require(bool(metrics)&&layout==source.layout,"Desktop checkpoint text layout");
    if(argc==10){
        const unsigned shard=std::stoul(argv[8]),count=std::stoul(argv[9]);
        require(shard<count,"Valid shard index");
        const std::string mode=argv[7];
        if(mode=="loadouts")return debugJobLoadouts(source,root,out,shard,count);
        if(mode=="ability-loadouts")return debugAbilityLoadouts(source,root,out,shard,count);
        const bool focus=mode=="live-focus";
        require(mode=="live-loadouts"||mode=="live-abilities"||focus,"Expected a Debug job audit mode");
        const std::string stemName=focus?"focus-live":mode=="live-abilities"?"extra-live":"expanded-live";
        std::ifstream list(out/(stemName+"-cases.txt"));
        std::ofstream rows(out/(stemName+"-"+std::to_string(shard)+".jsonl"));rows<<std::boolalpha;
        require(bool(list)&&bool(rows),"Open expanded live case list and output");
        std::string stem;unsigned actor,index=0;int command,spell;
        while(list>>stem>>actor>>command>>spell){
            if(index++%count!=shard)continue;
            const auto prefix=readStoryCheckpoint(out/(stem+".ffs"));
            const auto capture=focus?stem+"-command-"+std::to_string(command)+"-spell-"+std::to_string(spell):std::string{};
            const auto r=debugLiveCase(prefix,root,out,{command,spell,true},actor,capture);
            rows<<"{\"setup\":"<<quote(stem)<<",\"battle_actor\":"<<actor<<",\"trial\":";
            writeLive(rows,r);rows<<"}\n"<<std::flush;
            std::cout<<"LIVE "<<stem<<' '<<command<<' '<<spell<<' '<<r.status<<' '<<r.frames<<'\n';
        }
        return 0;
    }
    if(argc==9){
        const unsigned shard=std::stoul(argv[7]),count=std::stoul(argv[8]);
        require(shard<count,"Valid shard index");
        std::ifstream list(out/"live-cases.txt");int command,spell,enabled;unsigned index=0;
        std::ofstream rows(out/("live-"+std::to_string(shard)+".jsonl"));rows<<std::boolalpha;
        require(bool(list)&&bool(rows),"Open prepared live case list and output");
        while(list>>command>>spell>>enabled){
            if(index++%count!=shard||!enabled)continue;
            const auto r=debugLiveCase(source,root,out,{command,spell,true});
            writeLive(rows,r);rows<<'\n'<<std::flush;
            std::cout<<"LIVE "<<command<<' '<<spell<<' '<<r.status<<' '<<r.frames<<'\n';
        }
        return 0;
    }
    require(source.assets==storyAssetFingerprint(root),"Original asset fingerprint");
    Session field(source,root,out);const auto& s=*field.state;
    for(unsigned i=0;i<120&&!s.canOpenFieldMenu();++i)field.tick(s.fieldMenu.active()&&i%2==0?cancelKey:0);
    require(s.debugProfile==1&&s.canOpenFieldMenu()&&s.banks.inventory&&s.scene.partyMembers,"Real Debug field state");
    const auto fingerprint=storyStateFingerprint(s);
    const auto& tables=s.memberTables;const auto& party=s.scene.partyMembers->ids();
    const auto labels=Bytes::load(root/"system_message.msd");
    const auto abilityNames=battleLocalizedSection(labels,0x28,2,1);
    BattleControls names;loadBattleControlMessages(names,labels,1);
    std::ofstream rows(out/"job-validation.jsonl");rows<<std::boolalpha;
    require(bool(rows),"Open Debug job audit");
    std::map<int,std::set<int>> jobAbilities;
    std::set<int> commands;
    std::map<int,DebugLoadout> fieldEnabled;
    std::set<int> fieldListed,battleListed;
    const auto observe=[&](BattlePersistentState& game,int member,int job,int ability){
        refreshFieldMagicMember(game,tables,member);
        const auto m=game.members.at(member).view();
        for(int i=0;i<m.i16(0x412);++i) {
            const int cmd=m.i16(0x414+2*i);if(cmd<=0||!game.commands.count(cmd))continue;
            commands.insert(cmd);
            if(game.commands.at(cmd).view().u32(0x20)&~1U)for(const auto id:battleSpellCommandList(game,tables,member,cmd,
                s.banks.inventory->slots.at(s.banks.inventory->activeBag),[&](int id){return s.banks.inventory->counts.at(s.banks.inventory->activeBag).at(id);},false))
                if(id>0)battleListed.insert(id);
        }
        FieldMagicList lists;fieldMagicCommands(lists,game,tables,member);
        for(const int cmd:lists.commands){
            FieldMagicList spells;fieldMagicSpells(spells,game,tables,member,cmd,*s.banks.inventory);
            for(unsigned i=0;i<spells.spells.size();++i)if(const int id=spells.spells[i];id>0){
                fieldListed.insert(id);
                if(lists.commandEnabled.at(cmd)&&spells.selectable.at(i))fieldEnabled.try_emplace(id,DebugLoadout{member,job,ability,cmd});
            }
        }
    };
    const auto equip=[&](BattlePersistentState& game,FieldItemInventory& bag,unsigned pos,int ability,std::string& notice){
        const int member=party.at(pos);
        auto m=game.members.at(member).view();
        for(unsigned cell=0;cell<6;++cell)m.put16(0x304+2*cell,0);
        FieldItemServices services{game,bag,party};
        services.equipment=[&](int id){refreshFieldMagicMember(game,tables,id);};
        FieldAbilityList options;BattleImage<0xc70> image;auto menu=image.view();menu.put32(0x38,pos);
        openFieldAbility(menu,options,services,tables);
        const auto end=game.selectAbilities.begin()+game.selectAbilityCount;
        const auto row=std::find(game.selectAbilities.begin(),end,ability);
        if(row==end)return "filtered-by-native-list";
        stepFieldAbility(menu,options,services,tables,confirmKey,0,notice);
        if(menu.i32(0x40)!=1)return "equip-gated";
        menu.put32(0x2c,unsigned(row-game.selectAbilities.begin())+1);
        stepFieldAbility(menu,options,services,tables,confirmKey,0,notice);
        const auto slots=readAbilitySlots(m);
        return std::find(slots.cells.begin(),slots.cells.end(),ability)!=slots.cells.end()?"native-equip-returned":"equip-gated";
    };
    for(unsigned pos=0;pos<2;++pos) {
        const int member=party[pos];
        const auto start=s.battlePersistent.members.at(member).view();
        for(int job:debugPlayableJobs(tables,start.u8(0x32))) {
            auto game=s.battlePersistent;auto bag=*s.banks.inventory;
            changeFieldJob(game.members.at(member),bag,game,tables,job);
            observe(game,member,job,0);
            rows<<"{\"surface\":\"job\",\"member\":"<<member<<",\"id\":"<<job<<",\"result\":\"native-job-change-returned\"}\n";
            const auto& def=tables.jobs.at(job);
            for(const int a:def.base.innateAbilities)if(a>0)jobAbilities[a].insert(job);
            for(const auto& entry:def.learn)if(entry.kind==1&&entry.id>0)jobAbilities[entry.id].insert(job);
        }
        for(unsigned id=1;id<std::min<std::size_t>(128,tables.initial.passives.size());++id) {
            auto game=s.battlePersistent;auto bag=*s.banks.inventory;
            const auto& ability=tables.initial.passives.at(id).body;
            std::string notice;
            const std::string result=equip(game,bag,pos,int(id),notice);
            if(result=="native-equip-returned")observe(game,member,0,int(id));
            if(ability[6])commands.insert(ability[6]);
            rows<<"{\"surface\":\"ability\",\"id\":"<<id<<",\"name\":"
                <<quote(id<abilityNames.size()?abilityNames.at(id)[0]:"")<<",\"member\":"<<member
                <<",\"command\":"<<unsigned(ability[6])<<",\"field_equip\":"<<quote(result)<<",\"reason\":"<<quote(notice)<<"}\n";
        }
    }
    for(const auto& [id,jobs]:jobAbilities){rows<<"{\"surface\":\"job-ability-link\",\"id\":"<<id<<",\"jobs\":[";bool comma=false;
        for(const auto job:jobs){if(comma)rows<<',';rows<<job;comma=true;}rows<<"]}\n";}
    std::set<int> fusions;for(const auto& recipe:s.battleFusions.recipes)if(recipe.spell>0)fusions.insert(recipe.spell);
    const auto sol=fieldMagicKnowledge(s.battlePersistent,tables,party[0]),nacht=fieldMagicKnowledge(s.battlePersistent,tables,party[1]);
    std::vector<int> spells;
    for(unsigned id=1;id<sol.size();++id)if(sol[id]||nacht[id]||fusions.count(id))spells.push_back(id);
    Session battle(field.checkpoint(),root,out);
    const auto entry=enter(battle);
    rows<<"{\"surface\":\"source\",\"saved_state\":"<<source.state<<",\"saved_frame\":"<<source.frame
        <<",\"state\":"<<fingerprint<<",\"frame\":"<<s.frame<<",\"map\":"<<s.mapId
        <<",\"assets\":"<<source.assets<<",\"layout\":"<<source.layout<<",\"seed\":"<<source.seed
        <<",\"formation\":"<<entry.formation<<",\"battle_entry\":"<<quote(entry.status)<<",\"saved_jobs\":[";
    for(unsigned pos=0;pos<2;++pos){
        if(pos)rows<<',';
        const auto member=s.battlePersistent.members.at(party[pos]).view();
        const auto slots=readAbilitySlots(member);
        rows<<"{\"member\":"<<party[pos]<<",\"job\":"<<unsigned(member.u8(0x34))<<",\"ability_cells\":[";
        for(unsigned cell=0;cell<slots.capacity;++cell){if(cell)rows<<',';rows<<slots.cells[cell];}
        rows<<"]}";
    }
    rows<<"]}\n";
    if(entry.ready){
        battle.save("debug-battle-prefix");const auto menu=enumerateMenus(battle);std::ofstream cases(out/"live-cases.txt");
        for(const auto& test:debugBattleCases(menu,*battle.state))cases<<test.command<<' '<<test.spell<<' '<<test.enabled<<'\n';
    }
    auto& baseline=*battle.state;
    for(const int command:commands)if(baseline.battlePersistent.commands.count(command)){
        const auto p=debugCommandProbe(baseline,command);
        rows<<"{\"surface\":\"command\",\"id\":"<<command<<",\"name\":"<<quote(names.commands.at(command)[0])
            <<",\"dispatch\":"<<quote(p.classification)<<",\"reason\":"<<quote(p.reason)<<"}\n";
    }
    for(const int id:spells) {
        const auto p=probe(baseline,id);
        const auto m=s.battlePersistent.magic.at(id).view();
        const auto loadout=fieldEnabled.find(id);
        std::string fieldResult=!(m.u8(0x20)&1)?"battle-only-by-retail-flag":"field-menu-gated";
        std::string fieldReason;
        std::string fieldObservation="null";
        if(m.u8(0x20)&1)fieldReason=fieldMagicUnavailable(s.battlePersistent,id);
        if(loadout!=fieldEnabled.end()){
            if(!fieldReason.empty())fieldResult="field-service-boundary";
            else{
                auto game=s.battlePersistent;auto bag=*s.banks.inventory;
                std::mt19937 random(source.seed);
                game.random.source([&random]{return random();});
                const int caster=loadout->second.member==party[0]?0:1,target=1-caster;
                if(loadout->second.job)changeFieldJob(game.members.at(party[caster]),bag,game,tables,loadout->second.job);
                if(loadout->second.ability)require(std::string(equip(game,bag,caster,loadout->second.ability,fieldReason))=="native-equip-returned","Restore isolated field loadout");
                auto targetMember=game.members.at(party[target]).view();
                targetMember.put32(0x118,std::max(1,targetMember.i32(0x1f0)/2));
                targetMember.put32(0x11c,std::max(0,targetMember.i32(0x1f4)/2));
                if(m.u8(0x3e)==2){
                    const auto mask=m.u16(0x40);const unsigned bit=(mask&0x80)?0x80:mask&(~mask+1U);
                    targetMember.put32(0x120,bit);
                    if(bit==0x80)targetMember.put32(0x118,0);
                }
                FieldItemServices services{game,bag,party};
                services.equipment=[&](int member){refreshFieldMagicMember(game,tables,member);};
                BattleImage<0xc70> image;auto menu=image.view();menu.put32(0x38,caster);menu.put32(0x30,target);
                const auto casterMember=game.members.at(party[caster]).view();
                const int beforeCost=casterMember.i32(0x11c),beforeHP=targetMember.i32(0x118),beforeMP=targetMember.i32(0x11c);
                const auto beforeStatus=targetMember.u32(0x120);
                try{fieldResult=fieldMagicEffect(menu,services,id,true)?"native-field-effect-returned":"native-field-no-effect";}
                catch(const std::exception& e){fieldResult="field-effect-boundary";fieldReason=e.what();}
                std::ostringstream observation;
                observation<<"{\"caster\":"<<party[caster]<<",\"target\":"<<party[target]
                    <<",\"command\":"<<loadout->second.command<<",\"job_override\":"<<loadout->second.job
                    <<",\"ability_override\":"<<loadout->second.ability<<",\"target_hp\":["<<beforeHP<<','<<targetMember.i32(0x118)
                    <<"],\"target_mp\":["<<beforeMP<<','<<targetMember.i32(0x11c)<<"],\"target_status\":["<<beforeStatus<<','<<targetMember.u32(0x120)
                    <<"],\"caster_mp\":["<<beforeCost<<','<<casterMember.i32(0x11c)<<"],\"cost\":"<<unsigned(m.u8(0x19))<<'}';
                fieldObservation=observation.str();
            }
        }
        rows<<"{\"surface\":\"spell\",\"id\":"<<id<<",\"name\":"<<quote(names.spells.at(id)[0])
            <<",\"category\":"<<unsigned(m.u8(0x10))<<",\"fusion\":"<<bool(fusions.count(id))
            <<",\"field\":"<<quote(fieldResult)<<",\"field_reason\":"<<quote(fieldReason)
            <<",\"field_observation\":"<<fieldObservation
            <<",\"field_listed\":"<<bool(fieldListed.count(id))<<",\"additional_battle_list\":"<<bool(battleListed.count(id))
            <<",\"native_preflight\":"<<quote(p.classification)<<",\"battle_reason\":"<<quote(p.reason)<<"}\n";
    }
    require(storyStateFingerprint(s)==fingerprint,"Isolated job or spell probe changed the verified source");
    std::cout<<"DEBUG JOB AUDIT "<<jobAbilities.size()<<" job ability IDs "<<commands.size()<<" command IDs "<<spells.size()<<" learned/F-Ability IDs, "<<entry.status<<'\n';
    return 0;
}

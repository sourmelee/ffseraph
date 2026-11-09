// Included by the sweep to reuse its journal replay and native menu driver.
struct LabTurn {
    unsigned awards=0,mpCharges=0;
    std::string message;
};

LabTurn labTurn(Session& session,int command,int spell,std::optional<int> target) {
    auto& s=*session.state;
    const auto v=s.battle.view();const auto caster=s.battle.actor(0);
    const int mp=caster.i32(0x38);
    const int cost=spell?battleMagicCost(s.battlePersistent,caster,s.battlePersistent.magic.at(spell).view()):0;
    int previousMP=mp;
    bool submitted=false,started=false;
    LabTurn result;
    for(unsigned tick=0;tick<1400;++tick) {
        unsigned key=0;
        bool confirmSubmission=false;
        const auto owner=menuActor(s);
        if(tick%2==0&&owner&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0) {
            if(*owner!=0)key=commandKey(s,3);
            else if(!submitted) {
                const auto pass=unsigned(caster.i32(0x478));
                if(v.u8(0x7c4c)) {
                    key=confirmKey;
                    if(target) {
                        const auto& rows=s.battleControls.rows.at(pass+3);
                        key=toward(rows,*target);
                        if(!key)key=*target<5?leftKey:rightKey;
                    }
                    confirmSubmission=key==confirmKey;
                } else if(v.i32(0x6e18)==1)key=commandKey(s,command);
                else if(v.i32(0x6e18)==2)key=toward(s.battleControls.rows.at(pass+1),spell);
                require(key!=0,"Lab command or spell is unavailable");
            }
        }
        const auto first=s.battleScriptRuntime.trace.size();
        session.tick(key);
        submitted|=confirmSubmission&&caster.i32(0x474)==command&&(!spell||caster.i32(0x47c)==spell)&&!v.u8(0x6e0d);
        started|=submitted&&caster.u8(0x504)&&caster.i32(0x508)==10&&caster.i32(0x418)==command&&(!spell||caster.i32(0x424)==spell);
        for(auto i=first;i<s.battleScriptRuntime.trace.size();++i) {
            const auto& op=s.battleScriptRuntime.trace[i];
            if(!started||!op.completed||op.owner!=0)continue;
            if(op.opcode==0x6e)++result.awards;
            if(op.opcode==12)result.message=battleTopMessageText(s.battle).value_or("");
        }
        const int currentMP=caster.i32(0x38);
        if(currentMP<previousMP)++result.mpCharges;
        previousMP=currentMP;
        require(s.battleGame.current==4,"Lab encounter ended before the action returned");
        if(started&&!caster.u8(0x504)&&caster.i32(0x608)==-1) {
            require(mp-currentMP==cost&&result.mpCharges==unsigned(cost>0),"Lab action must pay its exact MP cost once");
            return result;
        }
    }
    throw std::runtime_error("Lab action did not return within its frame budget");
}

void labOpenField(Session& session) {
    auto& s=*session.state;
    for(unsigned i=0;i<120&&!s.canOpenFieldMenu();++i)session.tick(s.fieldMenu.active()&&i%2==0?cancelKey:0);
    require(s.debugProfile==solNachtDebugProfile&&s.canOpenFieldMenu(),"Lab requires a copied Sol/Nacht Debug checkpoint");
}

void labFormation(Session& session) {
    const auto entry=enter(session);
    require(entry.ready&&entry.formation==3,"Lab requires the ordinary retail formation 3 encounter");
    const auto& battle=session.state->battle;
    for(unsigned k:{5U,6U})require(battle.actor(k).u8(0)&&battle.actor(k).i32(0x10)==2,"Lab requires both retail Hornets");
}

void labEvidence(std::ostream& out,const Session& session,const std::string& name,const std::string& setup,
    std::uint64_t entry,std::uint64_t start,const std::string& expected,const std::string& observed,unsigned rngStart) {
    const auto& s=*session.state;
    out<<"{\"scenario\":"<<quote(name)<<",\"setup\":"<<quote(setup)<<",\"master_state\":\""<<session.source.state
       <<"\",\"retail_assets\":\""<<session.source.assets<<"\",\"entry_state\":\""<<entry<<"\",\"start_state\":\""<<start
       <<"\",\"expected\":"<<quote(expected)<<",\"observed\":"<<quote(observed)<<",\"rng_words\":"
       <<s.battlePersistent.random.used()-rngStart<<",\"final_state\":\""<<storyStateFingerprint(s)<<"\",\"final_frame\":"<<s.frame<<"}\n";
}

void labTheft(const StoryCheckpoint& source,const std::filesystem::path& root,const std::filesystem::path& out,
    std::ostream& report,int command,int quantity) {
    Session session(source,root,out);labOpenField(session);
    auto& s=*session.state;
    const bool gil=command==28;
    if(gil)debugSelectAbility(session,11,0);
    else debugSelectJob(session,0,4,false);
    labFormation(session);
    constexpr int item=432;
    auto& bag=*s.banks.inventory;auto& money=*s.scene.money;
    auto count=[&]{return gil?money.wallets.at(money.side):bag.counts.at(bag.activeBag).at(item);};
    const auto entry=storyStateFingerprint(s);
    if(!gil&&quantity!=count())addEquipmentInventoryItem(bag,s.battlePersistent,item,quantity-count());
    const int before=count(),after=gil?before+1:std::min(99,before+1);
    const auto start=storyStateFingerprint(s);const auto rng=s.battlePersistent.random.used();
    const auto first=labTurn(session,command,0,5);
    const auto v=s.battle.view();const unsigned lootOffset=gil?0x7e10:0x7e14;
    require(first.awards==1&&count()==after&&v.i32(lootOffset)==(gil?1:item)&&
        first.message==(gil?"Stole 1 gil!":"Stole Antidote"),"Retail theft must award the expected result once");
    const auto repeat=labTurn(session,command,0,5);
    require(!repeat.awards&&count()==after&&!v.i32(lootOffset)&&repeat.message=="Doesn't have anything.",
        "Repeating theft on the same target must leave its inventory or wallet result unchanged");
    const auto change=std::to_string(before)+" -> "+std::to_string(after)+" -> "+std::to_string(count());
    labEvidence(report,session,gil?"pickpocket":quantity<99?"steal-growth":"steal-cap",
        gil?"Retail Hornet and wallet":quantity<99?"Retail Hornet; synthetic Antidote stack set through the native bag owner":"Retail Hornet and original Debug stack",
        entry,start,"One award, then an already-looted refusal",change+"; "+first.message+"; "+repeat.message,rng);
}

void labEndurance(const StoryCheckpoint& source,const std::filesystem::path& root,const std::filesystem::path& out,std::ostream& report) {
    Session session(source,root,out);labOpenField(session);
    auto& s=*session.state;
    debugSelectJob(session,0,1,true);
    debugSelectAbility(session,71,36,26);
    labFormation(session);
    const auto entry=storyStateFingerprint(s);
    for(unsigned k:{5U,6U}) {
        auto enemy=s.battle.actor(k);
        enemy.put32(0x2c,800);enemy.put32(0x30,800);
    }
    const auto start=storyStateFingerprint(s);const auto rng=s.battlePersistent.random.used();
    const auto self=s.battle.actor(0),ally=s.battle.actor(1),enemy=s.battle.actor(5);
    labTurn(session,20,234,{});
    require(self.i32(0x228)==1&&ally.i32(0x228)==1,"Barfire gives each ally one charge");
    int hp=self.i32(0x30);
    labTurn(session,7,26,0);
    const int ice=hp-self.i32(0x30);hp=self.i32(0x30);
    require(ice>0&&self.i32(0x228)==1,"Nonmatching ice leaves the fire charge in place");
    labTurn(session,7,25,0);
    const int resisted=hp-self.i32(0x30);hp=self.i32(0x30);
    require(resisted>0&&!self.i32(0x228)&&ally.i32(0x228)==1,"Matching fire spends only its target's charge");
    labTurn(session,7,25,0);
    const int fire=hp-self.i32(0x30);hp=self.i32(0x30);
    require(fire>resisted,"Unprotected Fire does more damage");
    labTurn(session,6,1,0);
    const int healed=self.i32(0x30)-hp;
    require(healed>0,"Cure heals the wounded party member");
    labTurn(session,7,25,5);
    const int damaged=enemy.i32(0x30);
    require(damaged>0&&damaged<800,"The Hornet takes real damage and survives");
    const int defense=self.i32(0x144);
    labTurn(session,6,8,0);
    const int protectedDefense=self.i32(0x144);
    require(protectedDefense<defense&&enemy.i32(0x30)>0&&s.battle.actor(6).i32(0x30)>0,"Protect lands with both Hornets still active");
    labEvidence(report,session,"endurance","Retail formation and actors; synthetic current and max HP 800 on both Hornets",
        entry,start,"Per-target barrier use, damage, Cure and Protect through successive turns",
        "Blizzard "+std::to_string(ice)+", protected Fire "+std::to_string(resisted)+", unprotected Fire "+std::to_string(fire)+
        ", Cure "+std::to_string(healed)+", Hornet after Fire "+std::to_string(damaged)+", Protect damage factor "+
        std::to_string(defense)+" -> "+std::to_string(protectedDefense),rng);
}

int debugBattleLab(char** argv) {
    const std::filesystem::path root=argv[1],out=argv[3];
    const auto source=readStoryCheckpoint(argv[5]);
    std::ifstream metrics(argv[6]);std::uint64_t layout=0;metrics>>layout;
    desktopWidths.emplace();for(auto& width:*desktopWidths)metrics>>width;
    require(bool(metrics)&&layout==source.layout&&source.boundary.empty(),"Lab requires its successful Debug master and original text layout");
    require(storyAssetFingerprint(root)==source.assets,"Lab requires the checkpoint's original retail data");
    const auto destination=out/"debug-lab.jsonl";
    require(!std::filesystem::exists(destination),"Use a fresh output directory for each lab run");
    std::ostringstream report;
    labTheft(source,root,out,report,30,98);
    labTheft(source,root,out,report,30,99);
    labTheft(source,root,out,report,28,0);
    labEndurance(source,root,out,report);
    std::filesystem::create_directories(out);
    std::ofstream evidence(destination);evidence<<report.str();
    require(bool(evidence),"Write lab evidence");
    std::cout<<"Four Debug lab scenarios passed\n";
    return 0;
}

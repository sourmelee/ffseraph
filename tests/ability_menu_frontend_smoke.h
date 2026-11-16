#pragma once
// Drive the real preview and use its temporary save directory.
void abilityMenuTest(HWND window,const std::filesystem::path& directory,const std::filesystem::path& source,
    const std::filesystem::path& priorMenu){
    const auto check=[](bool ok,const char* message){if(!ok)throw std::runtime_error(message);};
    {
        const auto prior=readStoryCheckpoint(priorMenu);
        check(prior.runtime=="0.1.158","Expected the preserved 0.1.158 menu checkpoint");
        StoryReplay replay(prior,checkedAssets(),layoutFingerprint(),root,configureStory);
        while(!replay.step()){}
        auto old=replay.take();
        check(old->fieldMenu.active()&&old->fieldMenu.formationEnabled&&!old->fieldMenu.abilityEnabled&&
            storyStateFingerprint(*old)==prior.state,"The prior open menu changed its profile");
    }
    const auto timer=[&]{
        SendMessageW(window,WM_TIMER,1,0);
        if(!stopped.empty())throw std::runtime_error("Ability test reached: "+stopped);
    };
    const auto key=[&](WPARAM code){
        SendMessageW(window,WM_KEYDOWN,code,0);timer();
        SendMessageW(window,WM_KEYUP,code,0);timer();
    };
    const auto c=readStoryCheckpoint(source);
    StoryReplay load(c,checkedAssets(),layoutFingerprint(),root,configureStory);
    while(!load.step()){}
    const auto verified=load.checkpoint();
    audio.reset();story=load.take();scene=&story->scene;journal=verified.journal;storySeed=verified.seed;
    frame=story->frame;stopped=verified.boundary;heldKeys.fill(false);paused=false;audioOptionsOpen=false;
    front.hasGame=true;front.open(FrontPage::game);
    check(stopped.empty()&&story->canOpenFieldMenu(),"Lux source must have field control");
    const int map=story->mapId;
    const auto generation=story->mapGeneration;
    const auto rng=story->randomDraws;
    const auto menu=[&]{return story->fieldMenu.state.view();};
    const auto member=[&](int id){return story->battlePersistent.members.at(id).view();};
    const auto open=[&]{
        key(VK_ESCAPE);
        for(int i=0;i<60&&(!story->fieldMenu.active()||menu().i32(4)!=1);++i)timer();
        check(story->fieldMenu.abilityEnabled,"Party menu has no Ability owner");
        // Job (0) now opens first; Ability is the right-hand column of the top row.
        for(int i=0;i<10&&menu().i32(0x20)!=1;++i){const int at=menu().i32(0x20);key(at/2!=0?VK_UP:(at%2<1?VK_RIGHT:VK_LEFT));}
        key(VK_RETURN);key(VK_RETURN);
        check(menu().i32(0x10)==2,"Ability screen did not open");
    };
    const auto settle=[&]{
        for(int i=0;i<60&&!story->canOpenFieldMenu();++i)timer();
        check(story->canOpenFieldMenu()&&story->mapId==map&&story->mapGeneration==generation,"Ability did not return to the same field");
    };
    const auto checkpoint=[&]{
        StoryCheckpoint save;
        save.assets=checkedAssets();save.layout=layoutFingerprint();save.seed=storySeed;
        save.frame=story->frame;save.map=story->mapId;save.generation=story->mapGeneration;
        save.state=storyStateFingerprint(*story);save.journal=journal;
        return save;
    };
    int proofs=0;
    const auto capture=[&](const std::string& name){
        const auto save=checkpoint();
        writeStoryCheckpoint(directory/(name+".ffs"),save);
        StoryReplay replay(save,save.assets,save.layout,root,configureStory);
        while(!replay.step()){}
        check(storyStateFingerprint(*replay.take())==save.state,"Ability journal replay changed state");
        auto bad=save;bad.state^=1;
        bool refused=false;
        try{StoryReplay invalid(bad,bad.assets,bad.layout,root,configureStory);while(!invalid.step()){}}
        catch(const std::exception&){refused=true;}
        check(refused,"Tampered Ability state was accepted");
        snapshot(directory/(name+".png"),960,736);
        check(storyStateFingerprint(*story)==save.state,"Ability drawing changed gameplay");
        ++proofs;
    };
    open();
    check(story->scene.partyMembers->ids()==std::array<int,8>{0,-1,-1,-1,-1,-1,-1,-1},"Current Lux party differs");
    capture("lux-ability");
    key(VK_ESCAPE);key(VK_ESCAPE);settle();

    StoryInput lab;lab.kind=StoryInput::Kind::debugProfileSolNacht;recordedInput(lab);
    const auto nacht=story->battlePersistent.members.at(4);
    const auto initial=readAbilitySlots(member(0));
    check(initial.cells==std::array<std::int16_t,6>{26,-1,36,-1,46,-1},"Recorded lab has a different ability loadout");
    const int innate=member(0).i16(0x2f4);
    const auto owned=[&](int id){
        auto items=story->banks.inventory->counts.at(story->banks.inventory->activeBag);
        for(unsigned part=0;part<5;++part)if(const int item=member(id).u16(0x4e +2*part))++items.at(item);
        return items;
    };
    const auto items=owned(0);
    open();
    key('E');check(menu().i32(0x38)==1,"E did not select Nacht");
    key('Q');check(menu().i32(0x38)==0,"Q did not select Sol");
    key(VK_DOWN);check(menu().i32(0x28)==innate+2,"Down landed on a continuation cell");
    key(VK_DOWN);check(menu().i32(0x28)==innate+4,"Down skipped the wrong ability");
    key(VK_RETURN);
    check(menu().i32(0x40)==1&&menu().i32(0x2c)==0,"Learned list should start on Remove");
    key('S');check(menu().i32(0x40)==0x15&&menu().i32(0x2d0)==1,"Sort did not enter the original list wait");
    const auto select=[&](int id){
        const auto& game=story->battlePersistent;
        const auto end=game.selectAbilities.begin()+game.selectAbilityCount;
        const auto where=std::find(game.selectAbilities.begin(),end,id);
        check(where!=end,"Expected learned ability is missing");
        const int row=int(where-game.selectAbilities.begin())+1;
        for(int i=0;i<128&&menu().i32(0x2c)!=row;++i)key(menu().i32(0x2c)<row?VK_DOWN:VK_UP);
        check(menu().i32(0x2c)==row,"Learned ability cursor did not settle");
    };
    select(26);key(VK_RETURN);
    check(menu().i32(0x40)==1&&readAbilitySlots(member(0)).cells==initial.cells,"Duplicate White Magic altered cells");
    capture("duplicate-refused");
    key('S');check(menu().i32(0x2d0)==2&&menu().i32(0x2c)==0,"Cell-count sort did not reset the list cursor");
    key(VK_RETURN);
    check(readAbilitySlots(member(0)).cells==std::array<std::int16_t,6>{26,-1,36,-1,0,0},"Remove did not release the Summon run");
    key(VK_DOWN);check(menu().i32(0x28)==innate+5,"Expected the last empty cell");
    key(VK_RETURN);select(46);key(VK_RETURN);
    check(menu().i32(0x28)==innate+4&&readAbilitySlots(member(0)).cells==initial.cells,"Two-cell Summon did not fit upward at the last cell");
    capture("moved-up");

    key(VK_UP);key(VK_UP);key(VK_RETURN);select(83);key(VK_RETURN);
    check(menu().i32(0x40)==0&&member(0).i16(0x304)==83&&member(0).i16(0x306)==-1&&(member(0).u8(0x12c)&4),"Dual Wield did not refresh the real member");
    const auto& defs=story->memberTables.initial.passives;
    const auto hasCommand=[&](int ability){
        const auto m=member(0);
        const auto command=defs.at(ability).body[6];
        for(int i=0;i<m.i16(0x412);++i)if(m.i16(0x414+2*i)==command)return true;
        return false;
    };
    check(!hasCommand(26)&&hasCommand(36)&&hasCommand(46),"Ability edit did not rebuild the member's battle commands");
    key(VK_ESCAPE);
    check(menu().i32(0x10)==5&&owned(0)==items,"Dual Wield handoff lost inventory or did not open Equip");
    capture("equipment-handoff");
    key(VK_ESCAPE);key(VK_ESCAPE);settle();
    check(story->battlePersistent.members.at(4).words==nacht.words,"Editing Sol changed Nacht");
    check(story->randomDraws==rng,"Ability changed the field RNG");
    capture("returned");

    std::filesystem::create_directories(saveDirectory);
    key(VK_F5);check(front.page==FrontPage::save,"Could not open save slots");
    // Debug sessions may only write the fourth, isolated slot.
    front.row=debugSaveSlot; // Debug sessions write only the isolated Debug slot.
    key(VK_RETURN);
    const auto disk=readStoryCheckpoint(slotPath(debugSaveSlot));
    StoryReplay restore(disk,disk.assets,disk.layout,root,configureStory);
    while(!restore.step()){}
    auto restored=restore.take();
    check(restored->battlePersistent.members.at(0).view().i16(0x304)==83&&storyStateFingerprint(*restored)==disk.state,"Disk save lost the edited ability");
    std::ofstream out(directory/"result.json");
    out<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"screens\":9,\"replay_and_tamper_proofs\":"<<proofs
       <<",\"live_lux_menu\":true,\"lab_moved_up\":46,\"lab_duplicate_refused\":26,\"lab_equipment_handoff\":83,"
         "\"battle_commands_refreshed\":true,\"inventory_conserved\":true,\"rng_unchanged\":true,"
         "\"isolated_disk_save_reload\":true,\"prior_open_menu_exact\":true}\n";
    std::cout<<"Ability frontend passed. Artifacts in "<<directory.string()<<'\n';
}

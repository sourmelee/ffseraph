#pragma once
void jobMenuTest(HWND window,const std::filesystem::path& directory,const std::filesystem::path& townSource,
    const std::filesystem::path& priorSource){
    const auto check=[](bool ok,const char* message){if(!ok)throw std::runtime_error(message);};
    const auto timer=[&]{
        SendMessageW(window,WM_TIMER,1,0);
        if(!stopped.empty())throw std::runtime_error("Job test reached: "+stopped);
    };
    const auto key=[&](WPARAM code){
        SendMessageW(window,WM_KEYDOWN,code,0);timer();
        SendMessageW(window,WM_KEYUP,code,0);timer();
    };
    {
        const auto c=readStoryCheckpoint(priorSource);
        StoryReplay prior(c,checkedAssets(),layoutFingerprint(),root,configureStory);
        while(!prior.step()){}
        auto old=prior.take();
        check(c.runtime=="0.1.159"&&old->fieldMenu.active()&&old->fieldMenu.abilityEnabled&&
            !old->fieldMenu.jobEnabled&&storyStateFingerprint(*old)==c.state,"Old Ability replay changed");
    }
    const auto c=readStoryCheckpoint(townSource);
    StoryReplay replay(c,checkedAssets(),layoutFingerprint(),root,configureStory);
    while(!replay.step()){}
    const auto verified=replay.checkpoint();
    audio.reset();story=replay.take();scene=&story->scene;journal=verified.journal;storySeed=verified.seed;
    frame=story->frame;stopped=verified.boundary;heldKeys.fill(false);paused=false;audioOptionsOpen=false;
    front.hasGame=true;front.open(FrontPage::game);
    check(stopped.empty()&&story->canOpenFieldMenu(),"Lux checkpoint must have field control");
    const auto initialRng=story->randomDraws;
    const auto menu=[&]{return story->fieldMenu.state.view();};
    const auto member=[&](int id){return story->battlePersistent.members.at(id).view();};
    const auto open=[&]{
        key(VK_ESCAPE);
        for(int i=0;i<60&&(!story->fieldMenu.active()||menu().i32(4)!=1);++i)timer();
        check(story->fieldMenu.jobEnabled,"Party menu Job profile unavailable");
        for(int i=0;i<10&&menu().i32(0x20)!=0;++i)key(VK_UP);
        key(VK_RETURN);key(VK_RETURN);
        check(menu().i32(0x10)==1&&menu().i32(0x40)==0,"Job screen did not open");
    };
    const auto field=[&]{
        for(int i=0;i<60&&!story->canOpenFieldMenu();++i)timer();
        check(story->canOpenFieldMenu()&&story->mapId==c.map&&story->mapGeneration==c.generation,"Job did not return to Lux");
    };
    const auto checkpoint=[&]{
        StoryCheckpoint save;
        save.assets=checkedAssets();save.layout=layoutFingerprint();save.seed=storySeed;
        save.frame=story->frame;save.map=story->mapId;save.generation=story->mapGeneration;
        save.state=storyStateFingerprint(*story);save.journal=journal;
        return save;
    };
    unsigned proofs=0;
    const auto capture=[&](const std::string& name){
        const auto saved=checkpoint();
        writeStoryCheckpoint(directory/(name+".ffs"),saved);
        StoryReplay restored(saved,saved.assets,saved.layout,root,configureStory);
        while(!restored.step()){}
        check(storyStateFingerprint(*restored.take())==saved.state,"Job replay differs");
        auto bad=saved;bad.state^=1;
        bool refused=false;
        try{StoryReplay invalid(bad,bad.assets,bad.layout,root,configureStory);while(!invalid.step()){}}
        catch(const std::exception&){refused=true;}
        check(refused,"Job replay accepted a tampered state");
        snapshot(directory/(name+".png"),960,736);
        check(storyStateFingerprint(*story)==saved.state,"Job renderer changed gameplay");
        ++proofs;
    };
    open();capture("lux-job");key(VK_ESCAPE);key(VK_ESCAPE);field();

    StoryInput lab;lab.kind=StoryInput::Kind::debugProfileSolNacht;recordedInput(lab);
    const auto nachtJob=member(4).u8(0x34);
    const auto owned=[&](int id){
        auto items=story->banks.inventory->counts.at(story->banks.inventory->activeBag);
        items[0]=0;
        for(unsigned part=0;part<5;++part)if(const int item=member(id).u16(0x4e +2*part))++items.at(item);
        return items;
    };
    const auto gear=owned(0);
    open();
    key('E');check(menu().i32(0x38)==1,"Job did not switch to Nacht");
    key('Q');check(menu().i32(0x38)==0,"Job did not switch to Sol");
    const auto select=[&](int job){
        for(int i=0;i<20&&fieldJobChoice(menu())!=job;++i)key(VK_RIGHT);
        check(fieldJobChoice(menu())==job,"Expected job is absent from the learned list");
    };
    constexpr int warrior=2;
    key(VK_RIGHT);key(VK_RETURN);select(warrior);
    const int points=member(0).i32(0xc0),cap=member(0).i8(0xd8+warrior);
    key(VK_RETURN);
    check(menu().i32(0x40)==1&&member(0).i32(0xc0)==points&&member(0).i8(0xd8+warrior)==cap,"Capped lab job should refuse spending");
    key(VK_ESCAPE);key(VK_LEFT);key(VK_RETURN);select(warrior);

    const auto before=story->battlePersistent.members.at(0);
    const int itemZero=story->banks.inventory->stock(0);
    key(VK_RETURN);
    check(menu().i32(0x40)==2&&member(0).u8(0x34)==before.view().u8(0x34),"Preview changed the live job");
    const auto beforeImage=before.view();
    for(unsigned offset=0x4e;offset<0x58;offset+=2)
        check(member(0).u16(offset)==beforeImage.u16(offset),"Preview lost equipped gear");
    check(readAbilitySlots(member(0)).cells==readAbilitySlots(beforeImage).cells&&owned(0)==gear,"Preview lost cells or inventory");
    check(story->banks.inventory->stock(0)==std::min(99,itemZero+10),"Preview missed the original empty-slot count");
    capture("preview");
    key(VK_RIGHT);check(menu().i32(0x2c)==1&&menu().i32(0x6c8)==20,"Job level view did not reflect the party");
    capture("learn-list");
    key(VK_ESCAPE);check(menu().i32(0x40)==1,"Cancel did not leave preview");
    key(VK_RETURN);key(VK_RETURN);
    check(menu().i32(0x10)==2&&story->fieldMenu.jobFollow&&member(0).u8(0x34)==warrior,"Job did not commit in Ability");
    check(owned(0)==gear&&member(0).i16(0x304)==0,"Job did not clear cells or conserve gear");
    key('E');check(menu().i32(0x38)==0,"Job follow-up Ability should stay on Sol");
    constexpr int jump=62;
    const auto& game=story->battlePersistent;
    const auto last=game.selectAbilities.begin()+game.selectAbilityCount;
    const auto choice=std::find(game.selectAbilities.begin(),last,jump);
    check(choice!=last,"The learned Jump ability is absent");
    const int jumpRow=int(choice-game.selectAbilities.begin())+1;
    key(VK_RETURN);
    for(int i=0;i<128&&menu().i32(0x2c)!=jumpRow;++i)key(VK_DOWN);
    check(menu().i32(0x2c)==jumpRow,"Could not select Jump");
    key(VK_RETURN);
    check(menu().i32(0x40)==0&&member(0).i16(0x304)==jump,"Could not edit an ability after changing job");
    capture("ability-handoff");
    key(VK_ESCAPE);
    check(menu().i32(0x10)==5&&story->fieldMenu.jobFollow&&owned(0)==gear,"Job did not optimize and enter Equip");
    check(member(0).u16(0x4e)||member(0).u16(0x50),"Optimizer did not equip the new job");
    key('E');check(menu().i32(0x38)==0,"Job follow-up Equip should stay on Sol");
    capture("equipment-handoff");
    key(VK_ESCAPE);key(VK_ESCAPE);field();
    check(member(4).u8(0x34)==nachtJob&&story->randomDraws==initialRng,"Job flow changed another member's job or drew RNG");
    capture("returned");

    std::filesystem::create_directories(saveDirectory);
    key(VK_F5);check(front.page==FrontPage::save,"Could not open save slots");
    front.row=debugSaveSlot; // Debug sessions write only the isolated Debug slot.
    key(VK_RETURN);
    const auto disk=readStoryCheckpoint(slotPath(debugSaveSlot));
    StoryReplay restore(disk,disk.assets,disk.layout,root,configureStory);
    while(!restore.step()){}
    auto restored=restore.take();
    const auto savedMember=restored->battlePersistent.members.at(0).view();
    check(savedMember.u8(0x34)==warrior&&savedMember.i16(0x304)==jump&&
        storyStateFingerprint(*restored)==disk.state,"Disk save lost the job or ability change");
    std::ofstream out(directory/"result.json");
    out<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"party_menu_entries\":10,\"replay_and_tamper_proofs\":"<<proofs
       <<",\"live_lux_menu\":true,\"lab_job\":"<<warrior<<",\"prior_ability_menu_exact\":true,"
         "\"job_ability_equip\":true,\"new_ability\":62,\"gear_conserved\":true,\"inventory_zero_quirk\":true,"
         "\"rng_unchanged\":true,\"isolated_disk_save_reload\":true}\n";
    std::cout<<"Job frontend passed. Artifacts in "<<directory.string()<<'\n';
}

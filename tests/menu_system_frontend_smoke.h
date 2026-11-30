#pragma once
// Included inside the preview's private namespace. Runs only with an explicit
// test directory; normal save paths are never opened or changed by this test.
void systemMenuTest(HWND window,const std::filesystem::path& directory,
    const std::filesystem::path& townSource,const std::filesystem::path& worldSource,
    const std::filesystem::path& alternateAssets) {
    const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
    check(!townSource.empty()&&!worldSource.empty(),"System-menu test needs both verified sources");
    const auto timer=[&]{SendMessageW(window,WM_TIMER,1,0);check(stopped.empty(),"Menu test reached a gameplay boundary");};
    const auto key=[&](WPARAM code){SendMessageW(window,WM_KEYDOWN,code,0);timer();SendMessageW(window,WM_KEYUP,code,0);timer();};
    const auto load=[&](const std::filesystem::path& source){
        const auto c=readStoryCheckpoint(source);StoryReplay restore(c,checkedAssets(),layoutFingerprint(),root,configureStory);while(!restore.step()){}
        const auto verified=restore.checkpoint();audio.reset();story=restore.take();scene=&story->scene;journal=verified.journal;storySeed=verified.seed;nativeSession=false;
        frame=story->frame;stopped=verified.boundary;heldKeys.fill(false);paused=false;audioOptionsOpen=false;front.hasGame=true;front.open(FrontPage::game);
        check(stopped.empty(),"Source retained a boundary");
        const auto initialMap=story->mapId;
        // The archived desktop world save owns its old party menu. Close that
        // recorded profile through ordinary input before opening the new one.
        for(int i=0;i<20&&story->fieldMenu.active()&&story->fieldMenu.state.view().i32(4)==0;++i)timer();
        for(int i=0;i<6&&story->fieldMenu.active();++i)key(VK_ESCAPE);
        for(int i=0;i<30&&!story->canOpenFieldMenu();++i)timer();
        check(story->mapId==initialMap&&story->canOpenFieldMenu(),"Source pending step did not settle on its original map");
    };
    const auto checkpoint=[&]{StoryCheckpoint c;c.assets=checkedAssets();c.layout=layoutFingerprint();c.seed=storySeed;c.frame=story->frame;c.map=story->mapId;c.generation=story->mapGeneration;c.state=storyStateFingerprint(*story);c.journal=journal;return c;};
    unsigned replayProofs=0;
    const auto capture=[&](const std::string& name){
        const auto c=checkpoint();writeStoryCheckpoint(directory/(name+".ffs"),c);
        StoryReplay restore(c,c.assets,c.layout,root,configureStory);while(!restore.step()){}auto replayed=restore.take();
        check(storyStateFingerprint(*replayed)==c.state,"New menu journal failed deterministic replay");
        auto altered=c;altered.state^=1;bool rejected=false;try{StoryReplay bad(altered,c.assets,c.layout,root,configureStory);while(!bad.step()){}}catch(const std::exception&){rejected=true;}
        check(rejected,"Altered menu fingerprint was accepted");++replayProofs;
        const auto before=storyStateFingerprint(*story);snapshot(directory/(name+".png"),960,736);check(storyStateFingerprint(*story)==before,"Menu rasterization changed gameplay");
    };
    const auto openParty=[&]{key(VK_ESCAPE);for(int i=0;i<60&&(!story->fieldMenu.active()||story->fieldMenu.state.view().i32(4)!=1);++i)timer();check(story->fieldMenu.active()&&story->fieldMenu.systemEnabled,"Extended menu did not open");};
    const auto select=[&](int target){
        check(story->fieldMenu.state.view().i32(0x10)==0,"Expected the desktop party grid");
        for(int i=0;i<10;++i){
            const int current=story->fieldMenu.state.view().i32(0x20);
            if(current==target)break;
            if(current/2!=target/2)key(current/2<target/2?VK_DOWN:VK_UP);
            else key(current%2<target%2?VK_RIGHT:VK_LEFT);
        }
        check(story->fieldMenu.state.view().i32(0x20)==target,"Main selection failed");key(VK_RETURN);
    };
    const auto closeParty=[&]{key(VK_ESCAPE);for(int i=0;i<60&&!story->canOpenFieldMenu();++i)timer();check(story->canOpenFieldMenu(),"Menu did not return field control");};
    load(townSource);const int townMap=story->mapId;const auto townGeneration=story->mapGeneration;
    std::filesystem::create_directories(saveDirectory);
    for(int i=0;i<totalSaveSlots;++i)writeStoryCheckpoint(slotPath(i),checkpoint());refreshSlots();
    std::array<std::vector<std::uint8_t>,totalSaveSlots> protectedSlots;for(int i=0;i<totalSaveSlots;++i)protectedSlots[i]=Bytes::load(slotPath(i)).data;
    const auto slotsUnchanged=[&]{for(int i=0;i<totalSaveSlots;++i)check(Bytes::load(slotPath(i)).data==protectedSlots[i],"Quick Save changed a numbered slot");};
    openParty();check(!story->fieldMenu.saveAllowed,"Town should use the actual disabled Save common");
    const auto actors=story->actors->slots();const auto rng=story->randomDraws;const auto battleRng=story->battlePersistent.random.used();
    select(7);check(story->fieldMenu.state.view().i32(0x10)==8,"Config did not open");
    key(VK_LEFT);key(VK_DOWN);key(VK_LEFT);
    for(int row=2;row<7;++row){key(VK_DOWN);key(VK_RIGHT);}
    const auto& g=story->battlePersistent;
    check(g.configBgmVolume==90&&g.configSeVolume==90&&g.configActive==1&&g.configCommandMemory==1&&g.configBattleSpeed==3&&g.configMessageSpeed==3&&g.configSoundtrack==1,"Config controls did not reach their real owners");
    check(std::equal(actors.begin(),actors.end(),story->actors->slots().begin(),[](const auto& a,const auto& b){return a.words==b.words;})&&story->randomDraws==rng&&story->battlePersistent.random.used()==battleRng,"Config advanced actors or RNG");
    capture("config");key(VK_ESCAPE);check(story->fieldMenu.state.view().i32(0x10)==0,"Config Back lost the party menu");
    select(9);check(front.playing()&&!story->fieldMenu.notice.empty(),"Town Save bypassed the original eligibility common");
    select(8);check(story->fieldMenu.state.view().i32(0x10)==9&&story->fieldMenu.confirmSelection==1,"Quick Save must default to No");
    snapshot(directory/"quick-confirm.png",960,736);key(VK_RETURN);check(!std::filesystem::exists(nativeQuickSavePath()),"Cancelled Quick Save wrote a file");slotsUnchanged();
    select(8);key(VK_UP);key(VK_RETURN);for(int i=0;i<80&&front.page!=FrontPage::title;++i)timer();
    check(front.page==FrontPage::title&&front.hasQuickSave&&quickSaveValid,"Quick Save did not write and return to title");
    check(story->canOpenFieldMenu()&&story->menuHostAction==FieldMenuHostAction::none,"Quick Save checkpoint retained a host request");slotsUnchanged();
    const auto quick=readNativeSave(nativeQuickSavePath());const auto quickBytes=Bytes::load(nativeQuickSavePath()).data;
    check(quick.kind==NativeSaveKind::quick&&nativePersistentFingerprint(quick)==nativeRuntimeFingerprint(*story),"Quick Save stored a different state");snapshot(directory/"quick-title.png",960,736);
    // A native load completes on the next timer tick, so press Enter without one to observe the loading page.
    const auto enter=[&]{SendMessageW(window,WM_KEYDOWN,VK_RETURN,0);SendMessageW(window,WM_KEYUP,VK_RETURN,0);};
    for(int i=0;i<4;++i)key(VK_DOWN);
    auto* live=story.get();const auto liveState=storyStateFingerprint(*story);
    enter();check(front.page==FrontPage::loading&&story.get()==live,"Continue Quick Save did not load");
    key(VK_ESCAPE);check(front.page==FrontPage::title&&story.get()==live&&storyStateFingerprint(*story)==liveState,"Cancelled Quick Save load replaced the game");
    front.row=4;enter();timer();check(front.playing()&&story.get()!=live&&story->frame==quick.frames&&story->mapId==quick.map,"Quick Save resume diverged");
    for(int i=0;i<120&&!story->canOpenFieldMenu();++i)timer();(void)townGeneration;
    check(story->mapId==townMap&&story->canOpenFieldMenu()&&story->actors->at(0)[FieldActor::x]==quick.x&&story->actors->at(0)[FieldActor::y]==quick.y,"Quick Save resumed at the wrong field position");
    snapshot(directory/"quick-resumed.png",960,736);check(Bytes::load(nativeQuickSavePath()).data==quickBytes,"Load rewrote Quick Save");slotsUnchanged();
    const auto goodDirectory=saveDirectory;const auto blocked=directory/"blocked-location";{std::ofstream file(blocked);file<<"not a directory";}saveDirectory=blocked;
    openParty();select(8);key(VK_UP);key(VK_RETURN);for(int i=0;i<80&&front.playing();++i)timer();
    check(front.page==FrontPage::pause&&frontNotice.find("Quick Save failed:")==0,"Quick Save I/O failure did not remain recoverable");saveDirectory=goodDirectory;
    check(Bytes::load(nativeQuickSavePath()).data==quickBytes,"Failed Quick Save changed the previous file");slotsUnchanged();key(VK_ESCAPE);
    load(worldSource);openParty();check(story->fieldMenu.saveAllowed,"World Save did not execute the real enabled common");
    select(9);check(front.page==FrontPage::save&&front.back==FrontPage::game,"Party Save did not open checkpoint slots");
    key(VK_END);key(VK_UP);key(VK_UP);
    const int lastSlot=normalSaveSlots-1;
    check(front.row==lastSlot,"Party Save could not select the last numbered slot");snapshot(directory/"save-slots.png",960,736);
    key(VK_RETURN);check(front.page==FrontPage::save&&saveSlots[lastSlot].valid&&!replayStates,"Party Save did not write a native save");
    const auto firstNative=Bytes::load(nativeSlotPath(lastSlot)).data;
    const auto file=saveSlots[lastSlot];
    unsigned rendered=0;
    for(const auto& member:file.party)if(member){
        const auto& pixels=gameFileArt().portrait(member->image);
        for(std::size_t offset=3;offset<pixels.rgba.size();offset+=4)if(pixels.rgba[offset]){++rendered;break;}
    }
    check(rendered>0&&file.gil==scene->money->wallets.at(scene->money->side)&&!file.location.empty(),
        "Native save list lost portraits, location, or gil");
    check(saveSceneRowAt(fileX+40,fileListY+2*fileRowHeight+20)==lastSlot,
        "Retail three-row paging lost the last numbered file");
    snapshot(directory/"game-files-portraits.png",960,736);
    key(VK_RETURN);check(front.page==FrontPage::overwrite&&front.row==1,"Overwrite must default to keeping the existing file");key(VK_RETURN);
    check(front.row==lastSlot&&Bytes::load(nativeSlotPath(lastSlot)).data==firstNative,"Keep existing save lost the selected row or file");
    key(VK_RETURN);key(VK_UP);key(VK_RETURN);
    check(front.page==FrontPage::save&&nativePersistentFingerprint(readNativeSave(nativeSlotPath(lastSlot)))==nativeRuntimeFingerprint(*story),"Numbered Save stored a different state");
    for(int i=0;i<totalSaveSlots;++i)check(Bytes::load(slotPath(i)).data==protectedSlots[i],"Native Save changed a Replay State");
    capture("manual-save");key(VK_ESCAPE);check(front.playing()&&story->fieldMenu.state.view().i32(0x10)==0,"Save Back did not return to the party menu");closeParty();capture("returned-field");
    const auto normalNative=Bytes::load(nativeSlotPath(lastSlot)).data;
    key(VK_F4);
    check(front.page==FrontPage::debug&&front.row==0,"F4 opens the debug tools");
    const auto beforeDebug=storyStateFingerprint(*story);
    const auto debugFrame=story->frame;
    snapshot(directory/"debug-tools.png",960,736);
    key(VK_RETURN);
    const auto checkpointFile=debugCheckpointPath();
    const auto debugSave=readNativeSave(checkpointFile);
    check(debugSave.frames==debugFrame&&nativePersistentFingerprint(debugSave)==nativeRuntimeFingerprint(*story)&&
        storyStateFingerprint(*story)==beforeDebug,"Debug checkpoint did not preserve the current field state");
    key(VK_DOWN);enter();
    check(front.page==FrontPage::loading,"Debug checkpoint read uses native load");
    key(VK_ESCAPE);
    check(front.page==FrontPage::debug&&front.row==1&&storyStateFingerprint(*story)==beforeDebug,"Cancel returns to Debug Tools");
    enter();timer();
    check(front.playing()&&nativeSession&&story->frame==debugFrame&&story->mapId==debugSave.map&&
        story->actors->at(0)[FieldActor::x]==debugSave.x&&story->actors->at(0)[FieldActor::y]==debugSave.y,
        "Debug checkpoint loads the original field position directly");
    check(Bytes::load(nativeQuickSavePath()).data==quickBytes&&Bytes::load(nativeSlotPath(lastSlot)).data==normalNative,
        "Debug Tools changed a normal save or Quick Save");
    slotsUnchanged();
    for(int i=0;i<120&&!story->canOpenFieldMenu();++i)timer();
    check(story->canOpenFieldMenu(),"Debug scenario source did not settle");
    paused=true;
    auto* previous=story.get();
    const auto sourceState=storyStateFingerprint(*story);
    const auto openRetry=[&]{
        key(VK_F4);front.row=front.rows()-retryBookmarksFromEnd;key(VK_RETURN);
        check(front.page==FrontPage::retryBookmarks,"Debug Tools did not open Retry Bookmarks");
    };
    const auto typeRetryName=[&](const char* name){
        for(;*name;++name)SendMessageW(window,WM_CHAR,WPARAM(*name),0);
    };
    openRetry();enter();typeRetryName("Before the road");enter();
    check(retryBookmarks.size()==1&&retryBookmarks.front().name=="Before the road"&&!retryBookmarks.front().exact&&
        storyStateFingerprint(*story)==sourceState,"Named field bookmark did not preserve the live field");
    const auto fieldBookmarkPath=retryBookmarks.front().path;
    const auto fieldBookmarkBytes=Bytes::load(fieldBookmarkPath).data;
    const auto fieldBookmark=readNativeSave(fieldBookmarkPath);
    enter();typeRetryName("Before the road");enter();
    check(frontNotice.find("already in use")!=std::string::npos&&Bytes::load(fieldBookmarkPath).data==fieldBookmarkBytes,
        "A duplicate bookmark name must keep the original bytes");
    key(VK_ESCAPE);key(VK_ESCAPE);key(VK_ESCAPE);
    check(front.playing()&&story.get()==previous&&storyStateFingerprint(*story)==sourceState,"Closing Retry Bookmarks changed the current field");
    bool unsafeName=false;
    try{writeDebugRetryBookmark(retryBookmarksPath(),"../escape",fieldBookmark);}catch(const std::exception&){unsafeName=true;}
    check(unsafeName,"Invalid names must be rejected before writing any bookmark");
    key(VK_F4);front.row=3;key(VK_RETURN);
    check(front.page==FrontPage::debugScenario,"Debug Tools did not open Scenario Setup");
    const auto setNumber=[&](int row,const char* value){
        front.row=row;key(VK_RETURN);
        for(const char* ch=value;*ch;++ch)SendMessageW(window,WM_CHAR,WPARAM(*ch),0);
        key(VK_RETURN);
        check(!debugNumber,"Scenario numeric input failed");
    };
    setNumber(0,"1200");setNumber(1,"1");setNumber(2,"2");
    setNumber(8,"42");setNumber(14,"1234");setNumber(15,"4");
    snapshot(directory/"debug-scenario.png",960,736);
    const auto beginScenario=[&]{
        front.row=front.rows()-2;enter();
        check(front.playing()&&story.get()!=previous&&debugScenarioActive()&&debugReturn&&debugReturn->story.get()==previous,
            "Scenario must fork the active game");
        check(scene->money->wallets.at(scene->money->side)==1200&&story->banks.inventory->stock(1)==2&&story->banks.flag(1,42),
            "Scenario gil, inventory, or story flag did not reach the live owners");
        for(int i=0;i<120&&story->battleGame.current!=4;++i)timer();
        check(story->battleGame.current==4&&story->battle.view().i32(0x7dc4)==4,
            "Scenario did not start the chosen retail formation");
        return storyStateFingerprint(*story);
    };
    const auto scenarioState=beginScenario();
    const auto returnToGame=[&]{
        if(front.page!=FrontPage::debug)key(VK_F4);
        front.row=5;key(VK_RETURN);
        check(front.playing()&&story.get()==previous&&paused&&storyStateFingerprint(*story)==sourceState,
            "Returning from a scenario changed the original game");
    };
    returnToGame();
    key(VK_F4);front.row=5;enter();
    check(debugScenarioActive()&&storyStateFingerprint(*story)==scenarioState&&story->battleGame.current==4,
        "Resuming a parked scenario lost the exact in-progress battle");
    returnToGame();
    key(VK_F4);front.row=3;key(VK_RETURN);
    check(beginScenario()==scenarioState,"Identical scenario settings did not reproduce the battle state");
    for(int i=0;i<120&&!story->battleInitTail.completed;++i)timer();
    check(story->battleInitTail.completed,"Suspend test did not reach the active retail battle");
    {
        const auto live=debugBattleSample(*story);
        check(live[0].visible&&live[5].visible,"Battle Inspector test needs a visible party member and enemy");
        const auto observedState=storyStateFingerprint(*story);
        const auto beforeJournal=suspendRecording->actions;
        const auto hidden=inspectDebugBattle(*story,false,{}),shown=inspectDebugBattle(*story,true,{});
        check(shown.diagnostic!=hidden.diagnostic&&shown.roster.size()>=hidden.roster.size(),"Enemy reveal should add hidden data");
        const auto enemy=story->battleControls.enemies.at(story->battle.actor(5).i32(0x10));
        check(std::none_of(hidden.roster.begin(),hidden.roster.end(),[&](const auto& row){return row.find(enemy+"   HP ")==0;})&&
            std::any_of(shown.roster.begin(),shown.roster.end(),[&](const auto& row){return row.find(enemy+"   HP ")==0;}),
            "Only explicit enemy reveal may show enemy HP");
        auto earlier=live;++earlier[0].mp;
        std::deque<std::string> observations;
        observeDebugBattle(*story,earlier,observations);
        check(observations.size()==1&&observations.front().find("MP -1")!=std::string::npos,"Recent actions must show an observed MP delta");
        const auto press=[&](WPARAM code){SendMessageW(window,WM_KEYDOWN,code,0);SendMessageW(window,WM_KEYUP,code,0);};
        press(VK_F4);front.row=front.rows()-battleInspectorFromEnd;press(VK_RETURN);
        check(front.page==FrontPage::battleInspector&&!revealBattleEnemies,"F4 did not open the Battle Inspector with spoilers hidden");
        snapshot(directory/"battle-inspector.png",960,736);
        press(VK_DOWN);press(VK_RETURN);check(revealBattleEnemies,"Battle Inspector reveal did not respond to input");
        press(VK_UP);press(VK_RETURN);check(showBattleRecent,"Battle Inspector recent actions did not respond to input");
        timer();press(VK_ESCAPE);press(VK_ESCAPE);
        check(front.playing()&&storyStateFingerprint(*story)==observedState&&suspendRecording->actions==beforeJournal,
            "Battle Inspector changed runtime state, RNG or recorded inputs");
        InvalidateRect(window,nullptr,FALSE);SendMessageW(window,WM_PAINT,0,0);
        press(VK_F4);front.row=front.rows()-manualIssueFromEnd;press(VK_RETURN);
        check(frontNotice.find("Report saved:")==0,"Manual issue capture must be available in an active debug battle");
        const auto bundle=std::filesystem::directory_iterator(manualIssuesPath())->path();
        const auto bytes=Bytes::load(bundle/"diagnostic.txt");
        const std::string diagnostic(bytes.data.begin(),bytes.data.end());
        check(diagnostic.find("Battle wait:")!=std::string::npos&&std::filesystem::is_regular_file(bundle/"screen.png"),
            "The battle report must retain a screenshot and the observed wait");
        press(VK_ESCAPE);
        check(front.playing()&&storyStateFingerprint(*story)==observedState&&suspendRecording->actions==beforeJournal,
            "Battle issue capture changed the scenario or its suspend inputs");
    }
    {
        const auto battleState=storyStateFingerprint(*story);
        auto* active=story.get();
        openRetry();front.row=1;enter();typeRetryName("Canceled boss retry");enter();
        check(front.page==FrontPage::loading&&pendingRetryCapture&&story.get()==active,"Exact bookmark should stage verification");
        key(VK_ESCAPE);
        check(front.page==FrontPage::retryBookmarks&&!pendingRetryCapture&&retryBookmarks.size()==1&&storyStateFingerprint(*story)==battleState,
            "Cancel should discard the verifying bookmark and keep the battle");
        enter();typeRetryName("Hornet battle retry");enter();
        for(int i=0;i<120&&front.page==FrontPage::loading;++i)timer();
        check(front.page==FrontPage::retryBookmarks&&retryBookmarks.size()==2&&story.get()==active&&
            storyStateFingerprint(*story)==battleState,"Exact bookmark verification replaced the live battle");
        const auto& book=retryBookmarks.at(retrySelection);
        check(book.name=="Hornet battle retry"&&book.valid&&book.exact&&book.scenario&&book.frame==story->frame&&book.map==story->mapId,
            "Exact bookmark must display its verified endpoint rather than its anchor");
        const auto exactPath=book.path;
        const auto exactBytes=Bytes::load(exactPath).data;
        snapshot(directory/"retry-bookmarks.png",960,736);
        key(VK_ESCAPE);key(VK_ESCAPE);for(int i=0;i<3;++i)timer();
        check(storyStateFingerprint(*story)!=battleState,"Original battle must advance before testing a retry");
        openRetry();key(VK_RIGHT);front.row=2;enter();
        check(confirmRetryLoad&&front.page==FrontPage::retryBookmarks&&story.get()==active,"Opening a retry must ask before replacing the current battle");
        enter();for(int i=0;i<120&&front.page==FrontPage::loading;++i)timer();
        check(front.playing()&&paused&&debugScenarioActive()&&storyStateFingerprint(*story)==battleState&&
            Bytes::load(exactPath).data==exactBytes,"Named retry did not return to the identical active battle paused");
        auto* resumed=story.get();
        key(VK_F4);front.row=front.rows()-checkpointCompareFromEnd;enter();
        check(front.page==FrontPage::checkpointCompare,"F4 did not open the checkpoint comparator");
        const auto sourceIndex=[&](const std::string& label){
            const auto i=std::find_if(compareSources.begin(),compareSources.end(),[&](const auto& entry){return entry.label.find(label)==0;});
            check(i!=compareSources.end(),"Checkpoint must be available from Retry Bookmarks");
            return std::size_t(i-compareSources.begin());
        };
        compareSelection={sourceIndex("Before the road"),sourceIndex("Hornet battle retry")};front.row=2;enter();
        check(compareReading.has_value()&&front.page==FrontPage::loading,"Comparison verification must be staged");
        key(VK_ESCAPE);
        check(front.page==FrontPage::checkpointCompare&&!compareReading&&story.get()==resumed,"Cancelling comparison replaced the live game");
        enter();for(int i=0;i<120&&front.page==FrontPage::loading;++i)timer();
        check(front.page==FrontPage::checkpointCompare&&compareResult&&std::any_of(compareResult->begin(),compareResult->end(),[](const auto& row){
            return row.group=="Battle"&&row.label=="Formation"&&row.after=="4";
        })&&std::any_of(compareResult->begin(),compareResult->end(),[](const auto& row){return row.group=="Battle vitals";}),
            "Exact bookmark comparison must use the reconstructed battle endpoint, including live HP/MP");
        snapshot(directory/"checkpoint-comparison.png",960,736);
        key(VK_ESCAPE);key(VK_ESCAPE);
        check(front.playing()&&story.get()==resumed&&storyStateFingerprint(*story)==battleState&&
            Bytes::load(exactPath).data==exactBytes&&Bytes::load(fieldBookmarkPath).data==fieldBookmarkBytes,
            "Checkpoint comparison changed the live game or source checkpoints");
        paused=false;
    }
    for(int i=0;i<31;++i)timer();
    key(VK_F4);front.row=front.rows()-3;
    const auto suspendState=storyStateFingerprint(*story);
    key(VK_RETURN);
    check(frontNotice=="Suspend written."&&storyStateFingerprint(*story)==suspendState,"Suspend write did not preserve the live battle");
    const auto savedSuspend=readStorySuspend(debugSuspendPath());
    check(savedSuspend.state==suspendState&&savedSuspend.journal.ticks>0&&savedSuspend.anchor.frames<savedSuspend.frame,
        "Suspend did not write the battle and its native anchor");
    const auto suspendBytes=Bytes::load(debugSuspendPath()).data;
    key(VK_ESCAPE);
    for(int i=0;i<20;++i)timer();
    const auto continued=storyStateFingerprint(*story);
    const auto continuedFrame=story->frame;
    check(suspendState!=continued,"Battle did not advance after writing suspend");
    returnToGame();
    parkedScenario.reset(); // Drop the battle instance before testing its disk reconstruction.
    key(VK_F4);front.row=front.rows()-2;enter();
    check(front.page==FrontPage::loading&&story.get()==previous,"Suspend load did not stage a candidate");
    key(VK_ESCAPE);check(story.get()==previous&&storyStateFingerprint(*story)==sourceState,"Cancel changed the previous game");
    check(debugSuspendPath().extension()==".ffsave"&&readNativeSave(debugSuspendPath()).suspend.has_value(),"New session capture is not a native FFSV container");
    auto tampered=savedSuspend;tampered.state^=1;writeNativeStorySuspend(debugSuspendPath(),tampered);
    enter();
    for(int i=0;i<120&&front.page==FrontPage::loading;++i)timer();
    check(front.page==FrontPage::debug&&story.get()==previous&&frontNotice.find("could not reproduce")!=std::string::npos,
        "Suspend with a bad endpoint replaced the previous game");
    writeNativeStorySuspend(debugSuspendPath(),savedSuspend);
    enter();
    for(int i=0;i<120&&front.page==FrontPage::loading;++i)timer();
    check(front.playing()&&paused&&debugScenarioActive()&&storyStateFingerprint(*story)==suspendState&&story->battleInitTail.completed,
        "Suspend load did not restore the active battle and pause it");
    paused=false;
    for(unsigned i=savedSuspend.frame;i<continuedFrame;++i)timer();
    check(storyStateFingerprint(*story)==continued,"Continued battle diverged from its uninterrupted run");
    check(Bytes::load(debugSuspendPath()).data==suspendBytes,"Loading suspend changed the saved file");
    returnToGame();
    key(VK_F4);front.row=3;key(VK_RETURN);
    setNumber(3,"1");setNumber(4,"4");setNumber(5,"1");setNumber(6,"1");
    setNumber(10,"501");setNumber(11,"2");setNumber(12,"4");setNumber(13,"2");setNumber(15,"-1");
    front.row=front.rows()-2;enter();
    check(debugScenarioActive()&&story->mapId==501&&story->actors->at(0)[FieldActor::x]==2&&
        story->actors->at(0)[FieldActor::y]==4&&story->scene.partyMembers->ids()[0]==4,
        "Scenario did not apply its warp and party slot change");
    const auto member=story->battlePersistent.members.at(4).view();
    check(member.i32(0x118)==member.i32(0x1f0)&&member.i32(0x11c)==member.i32(0x1f4)&&
        (member.u8(0x9c)&2U)&&story->battlePersistent.learnedJobs!=0,"Scenario recovery or unlocks did not reach the edited party");
    for(int i=0;i<120&&!story->canOpenFieldMenu();++i)timer();
    check(story->canOpenFieldMenu(),"Warped scenario did not regain field control");
    const auto normalCheckpoint=Bytes::load(debugCheckpointPath()).data;
    key(VK_F4);key(VK_RETURN);
    const auto scenarioCheckpoint=readNativeSave(debugCheckpointPath(true));
    check(scenarioCheckpoint.debugProfile==scenarioDebugProfile&&scenarioCheckpoint.map==501&&
        Bytes::load(debugCheckpointPath()).data==normalCheckpoint,"Scenario checkpoint did not use its separate file");
    returnToGame();
    key(VK_F4);front.row=4;enter();timer();
    check(debugScenarioActive()&&story->mapId==501&&story->frame==scenarioCheckpoint.frames,
        "Loading a scenario checkpoint failed to restore the fork");
    returnToGame();
    check(Bytes::load(nativeQuickSavePath()).data==quickBytes&&Bytes::load(nativeSlotPath(lastSlot)).data==normalNative,
        "Playing a debug scenario changed a normal save or Quick Save");
    slotsUnchanged();
    replayStates=false;openMenu(FrontPage::load);front.row=lastSlot;
    enter();check(front.page==FrontPage::overwrite&&confirmingGameLoad,"Native load missed the retail confirmation");
    snapshot(directory/"game-file-confirm.png",960,736);
    key(VK_ESCAPE);check(front.page==FrontPage::load&&front.row==lastSlot&&story.get()==previous,
        "Cancelling native load changed the current game or file selection");
    enter();enter();
    check(front.page==FrontPage::loading&&story.get()==previous,"Native confirmation did not stage a load");
    timer();check(front.playing()&&story->mapId==debugSave.map,"Confirmed native file did not load");
    check(suspendRecording&&suspendRecording->save.anchor.debugProfile==0,"Normal Game File load missed its suspend anchor");
    if(!alternateAssets.empty()){
        root=alternateAssets;assetFingerprint.reset();replayDataFingerprint.reset();
        fieldConstants=Bytes::load(root/"field_constant.dat");
        openMenu(FrontPage::load);front.row=lastSlot;
        const auto& mobile=saveSlots[lastSlot];
        check(mobile.valid&&mobile.location==file.location&&mobile.leader==file.leader&&mobile.gil==file.gil,
            "Mobile did not summarize the Android native file");
        unsigned mobileRendered=0;
        for(unsigned i=0;i<mobile.party.size();++i){
            const auto& member=mobile.party[i];const auto& android=file.party[i];
            check(bool(member)==bool(android)&&(!member||(member->id==android->id&&member->image.words==android->image.words)),
                "Mobile did not display the Android file's saved party order and appearance");
            if(!member)continue;
            const auto& pixels=gameFileArt().portrait(member->image);
            for(std::size_t offset=3;offset<pixels.rgba.size();offset+=4)if(pixels.rgba[offset]){++mobileRendered;break;}
        }
        check(mobileRendered==rendered,"Mobile lost a saved party portrait");
        snapshot(directory/"mobile-game-files-portraits.png",960,736);
        enter();snapshot(directory/"mobile-game-file-confirm.png",960,736);
        enter();timer();
        check(front.playing()&&story->assetsRoot()==root&&story->mapId==debugSave.map&&
            Bytes::load(nativeSlotPath(lastSlot)).data==normalNative,"Mobile did not load the unchanged Android Game File");
    }
    openRetry();front.row=2;enter();enter();timer();
    check(front.playing()&&paused&&story->mapId==fieldBookmark.map&&story->frame==fieldBookmark.frames&&
        nativeRuntimeFingerprint(*story)==nativePersistentFingerprint(fieldBookmark)&&
        Bytes::load(fieldBookmarkPath).data==fieldBookmarkBytes,"Field bookmark did not reload the original persistent game state");
    {
        StorySuspend session;
        session.anchor=fieldBookmark;
        session.layout=storyFixedWidth10Layout;
        auto expected=loadStorySuspendAnchor(session,root,configureStoryFixedWidth10,checkedReplayData());
        for(int i=0;i<24;++i){
            check(!applyStoryInput(*expected,{}).service,"Fixed-width test encountered a field service");
            session.journal.append({});
        }
        session.frame=expected->frame;
        session.map=expected->mapId;
        session.state=storyStateFingerprint(*expected);
        constexpr int slot=21;
        const auto path=nativeSlotPath(slot);
        writeNativeStorySuspend(path,session);
        const auto bytes=Bytes::load(path).data;
        const auto loadSession=[&]{
            openMenu(FrontPage::load);front.row=slot;
            enter();enter();
            for(int i=0;i<120&&front.page==FrontPage::loading;++i)timer();
        };
        auto unknownLayout=session;
        unknownLayout.layout=11;
        writeNativeStorySuspend(path,unknownLayout);
        const auto* active=story.get();
        loadSession();
        check(story.get()==active&&front.page==FrontPage::load&&frontNotice.find("compatible text layout")!=std::string::npos,
            "Desktop accepted an unknown session layout");
        writeNativeStorySuspend(path,session);
        loadSession();
        check(front.playing()&&paused&&story->frame==session.frame&&story->mapId==session.map&&
            storyStateFingerprint(*story)==session.state&&story->scene.choiceMeasure("Test")==40,
            "Desktop did not restore the fixed-width numbered session with its recorded layout");
        paused=false;timer();paused=true;
        auto verifier=verifyCurrentSuspend();
        while(!verifier->step()){}
        const auto continued=verifiedCurrentSuspend(*verifier);
        check(continued.frame>session.frame&&continued.layout==storyFixedWidth10Layout&&
            continued.state==storyStateFingerprint(*story)&&Bytes::load(path).data==bytes,
            "Continuing a fixed-width session failed exact verification or changed the source slot");
        std::cout<<"FRONTEND_SUSPEND: fixed-width numbered load, continuation and unknown-layout rejection pass\n";
    }
    std::ofstream out(directory/"result.json");out<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"config_rows\":7,\"menu_entries_added\":3,\"town_save_allowed\":false,\"world_save_allowed\":true,\"quick_save_cancelled_without_io\":true,\"quick_save_resumed\":true,\"quick_load_cancel_preserved_live_game\":true,\"quick_save_failure_preserved_previous\":true,\"numbered_slots_preserved_by_quick_save\":"<<normalSaveSlots<<",\"debug_slot_preserved_by_quick_save\":true,\"manual_overwrite_cancel_preserved_file\":true,\"replay_and_tamper_proofs\":"<<replayProofs<<",\"rendering_read_only\":true,\"player_save_writes\":false,\"story_advancement\":false}\n";
    std::cout<<"System menus: Config / Quick Save / Save, original gates, cancellation, I/O failure and "<<replayProofs<<" replay/tamper proofs passed; artifacts="<<directory.string()<<'\n';
}

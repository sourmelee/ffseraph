#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#include "field_resources.h"
#include "field_runtime.h"
#include "field_effect_player.h"
#include "field_story.h"
#include "field_story_render.h"
#include "battle_render.h"
#include "preview_buffer.h"
#include "preview_scale.h"
#include "audio_runtime.h"
#include "audio_settings.h"
#include <algorithm>
#include <iostream>
#include <memory>
#include <fstream>

namespace {
using namespace seraph;
constexpr int canvasWidth=960,canvasHeight=736;
std::filesystem::path root;
std::unique_ptr<FieldStoryRuntime> story;
std::unique_ptr<AudioRuntime> audio;
bool audioEnabled=true,audioMuted=false;int audioVolume=50;
std::string audioError;
Soundtrack audioSoundtrack=Soundtrack::original;
std::filesystem::path audioSettingsFile;
std::string settingsError;
bool audioOptionsOpen=false;
FieldSceneServices* scene=nullptr;
StoryMessages messages;
std::unique_ptr<Gdiplus::Font> font;
std::unique_ptr<Gdiplus::Bitmap> measuringImage;
std::unique_ptr<Gdiplus::Graphics> measuring;
std::unique_ptr<Gdiplus::StringFormat> format;
unsigned frame=0;
bool paused=false;
bool startBattleArt=true,battleArt=true;
std::optional<BattleRenderAssets> battleArtAssets;
std::string battleArtError;
std::array<bool,256> heldKeys{};
std::string stopped;
Bytes fieldConstants;
PreviewBuffer windowBuffer;
std::wstring wide(const std::string& text) {return {text.begin(),text.end()};} // Supported ASCII layout only.
void saveAudioOptions() {
    if(audioSettingsFile.empty())return;
    try{saveAudioPreferences(audioSettingsFile,{audioVolume,audioMuted,audioSoundtrack});settingsError.clear();}
    catch(const std::exception& e){settingsError=e.what();std::cerr<<"Audio settings: "<<settingsError<<'\n';}
}
void updateAudioPause(){if(audio)audio->pause(paused || !stopped.empty());}
void pollMusic() {
    if(!audio)return;
    try {
        audio->pump(scene);
        if(audioError!=audio->warning()){audioError=audio->warning();if(!audioError.empty())std::cerr<<"Music: "<<audioError<<'\n';}
    }catch(const std::exception& e){audioError=e.what();std::cerr<<"Audio: "<<audioError<<'\n';audio.reset();scene->playingBgm.reset();}
}
int measure(const std::string& text) {
    // Original glyph drawing advances one glyph at a time. Do not introduce kerning.
    int width=0;
    for(char c:text) if(c!='\n') {
        wchar_t wc=wchar_t(static_cast<unsigned char>(c));Gdiplus::RectF bounds;
        if(measuring->MeasureString(&wc,1,font.get(),Gdiplus::PointF(0,0),format.get(),&bounds)!=Gdiplus::Ok)
            throw std::runtime_error("Windows glyph measurement failed");
        width+=int(bounds.Width);
    }
    return width;
}
void reset() {
    audio.reset();audioError.clear();
    story=std::make_unique<FieldStoryRuntime>(root);story->fieldStringWidth=measure;scene=&story->scene;heldKeys.fill(false);
    fieldConstants=Bytes::load(root/"field_constant.dat");
    messages=storyMessages(Bytes::load(root/"msg0.msd"),1);
    scene->sentenceLayout=[](int id,int width) {
        if(id<0 || std::size_t(id)>=messages.records.size()) throw Unsupported("Story message outside loaded table");
        return sentenceLines(fieldNameText(messages.records[std::size_t(id)].text,story->names),width,measure);
    };
    scene->messageLayout=[](int bank,int id,int width) {
        if(bank!=0 || id<0 || std::size_t(id)>=messages.records.size()) throw Unsupported("Message outside the loaded story table");
        const auto& text=messages.records[std::size_t(id)];
        return FieldMessageContent{sentenceLines(fieldNameText(text.text,story->names),width,measure),fieldNameText(text.speaker,story->names)};
    };
    frame=0;paused=false;audioOptionsOpen=false;stopped.clear();battleArt=startBattleArt;battleArtAssets.reset();battleArtError.clear();
    if(audioEnabled)try {
        audio=std::make_unique<AudioRuntime>(root,createWindowsAudioOutput());
        audio->setVolume(audioVolume);audio->setMuted(audioMuted);audio->setSoundtrack(audioSoundtrack);
    }catch(const std::exception& e){audioError=e.what();std::cerr<<"Audio: "<<audioError<<'\n';}
}
bool battleStop() {return story->battleGame.current==4 && !stopped.empty();}
void prepareBattleArt() {
    if(story->battleGame.current!=4 || !story->battleInitTail.completed || battleArtAssets || !battleArtError.empty()) return;
    try {
        auto assets=prepareBattleRenderAssets(*story);
        const auto image=renderBattleStory(*story,assets,BattleRenderMode::setupInspection);
        std::cout<<"BATTLE_ART background="<<assets.background<<" palette="<<assets.palette<<" actors=";
        for(auto slot:image.actors) std::cout<<slot<<',';
        std::cout<<" commands="<<image.commands.size()<<"; read-only battle art; desktop command controls are separate\n";
        battleArtAssets=std::move(assets);
    } catch(const std::exception& e) {battleArtError=e.what();std::cerr<<"Battle art preparation: "<<battleArtError<<'\n';}
}
void retainStopReport() {
    wchar_t executable[32768];const auto length=GetModuleFileNameW(nullptr,executable,32768);if(!length || length>=32768) return;
    std::ofstream out(std::filesystem::path(executable).parent_path()/"opening-preview-last-stop.txt");
    out<<"FFSeraph 0.1.96\nframe="<<story->frame<<" map="<<story->mapId<<" generation="<<story->mapGeneration
       <<" game_mode="<<story->battleGame.current<<"\n"<<stopped<<'\n';
    out<<"Audio enabled="<<audioEnabled<<" available="<<bool(audio)<<" muted="<<audioMuted<<" volume="<<audioVolume<<" error="<<audioError<<'\n';
    out<<"Soundtrack="<<(audioSoundtrack==Soundtrack::chiptune?"chiptune":"original")<<" loading="<<(audio && audio->loading())<<" settings_error="<<settingsError<<'\n';
    if(audio) {
        for(unsigned i=0;i<3;++i){const auto& c=audio->channels()[i];out<<"Audio channel="<<i<<" bank="<<c.kind<<" id="<<c.id<<" loop="<<c.loop<<" starts="<<c.starts<<" stops="<<c.stops<<" gain="<<c.gain<<" file="<<c.file.filename().string()<<'\n';}
        const auto cache=audio->cacheStats();out<<"Music cache_bytes="<<cache.bytes<<" entries="<<cache.entries<<" decoded="<<cache.decoded<<" hits="<<cache.hits<<" cancelled="<<cache.cancelled<<'\n';
    }
    if(story->loop && !story->loop->trace().empty()) {
        const auto& at=story->loop->trace().back();out<<"Last field source event="<<at.event<<" block="<<at.block<<" payload="<<at.sourceOffset<<'\n';
    }
    if(battleArtAssets) out<<"Battle art prepared: background="<<battleArtAssets->background<<" palette="<<battleArtAssets->palette
        <<" displayed="<<battleArt<<"; read-only battle art, desktop command controls are separate\n";
    if(!battleArtError.empty()) out<<"Battle art preparation error: "<<battleArtError<<'\n';
    if(story->battleStartATB.completed) {
        const auto player=story->battle.actor(0),enemy=story->battle.actor(5);
        out<<"ATB startup: base="<<story->battle.view().i32(0x7e8c)<<" Sol="<<player.i32(0x408)<<'/'<<player.i32(0x40c)
           <<" enemy="<<enemy.i32(0x408)<<'/'<<enemy.i32(0x40c)<<" enemy_row="<<enemy.i32(0xa0)
           <<" RNG="<<story->battlePersistent.random.used()<<'\n';
    }
    if(story->battleInitTail.completed) {
        out<<"InitBtl completed: return="<<story->battleInitTail.result<<" current/requested="
           <<story->battle.view().i32(0x6de8)<<'/'<<story->battle.view().i32(0x6dec)
           <<" BGM="<<scene->soundReservation->id<<" playback unknown="<<!scene->playingBgm.has_value()
           <<" allocation_tag="<<story->battleAllocationTags.current<<" stack="<<story->battleAllocationTags.count
           <<" object_order=31,30 embedded_phases="<<story->battleModels[0].clock.phase<<','<<story->battleModels[5].clock.phase
           <<" executions="<<story->battleInit.playerBeforeModel->executions<<','<<story->battleEnemies.objects[0]->executions<<'\n';
        out<<"Battle fade-in: frames="<<story->battleFade.frames<<" group_preparations="<<story->battleFade.groupPreparations
           <<" scene_counter="<<story->battle.view().u32(0x7dbc)<<" timer="<<story->battle.view().u32(0x6df0)
           <<" group="<<story->battle.view().i32(0x816c)<<'/'<<story->battle.view().u32(0x8170)
           <<" wait="<<story->battle.view().i32(0x7df8)<<'/'<<story->battle.view().u32(0x7df4)
           <<" before_BattleMain="<<story->battleFade.mainPending<<'\n';
        out<<"BattleMain startup: frames="<<story->battleMain.completedFrames<<" gates="<<story->battleMain.gateCalls
           <<" group_preparations="<<story->battleMain.groupPreparations<<" BCframe="<<story->battle.view().u32(0)
           <<" phase="<<story->battle.view().i32(0x6dfc)<<" tail_stage="<<story->battleMain.tailStage
           <<" before_BattleScadule="<<story->battleMain.schedulerPending<<'\n';
        out<<"Battle scheduler startup: passes="<<story->battleSchedulerStart.passes
           <<" stage="<<story->battleSchedulerStart.stage<<" next_actor="<<story->battleSchedulerStart.nextActor
           <<" before_BattleScaduleMain="<<story->battleSchedulerStart.mainPending
           <<" top_message="<<unsigned(story->battle.view().u8(0x7c6c))<<'/'<<story->battle.view().i32(0x7d70)
           <<" wait_poses="<<unsigned(story->battle.actor(0).u8(0x505))<<','<<unsigned(story->battle.actor(5).u8(0x505))<<'\n';
        out<<"Live battle script: instructions="<<story->battleScriptRuntime.instructions
           <<" completed_frames="<<story->battleScriptRuntime.completedFrames
           <<" top="<<story->battle.view().i32(0x81c0)<<" sequence="<<story->battle.view().i32(0x8130)
           <<" cursor="<<story->battleScriptRuntime.cursor<<" saved_pc="<<story->battle.view().u32(0x81e0)
           <<" saved_opcode="<<story->battle.view().u32(0x81e4)
           <<" no_death="<<unsigned(story->battle.actor(0).u8(0x62f))<<','<<unsigned(story->battle.actor(5).u8(0x62f))
           <<" main_stage="<<story->battleSchedulerMain.stage<<'\n';
        out<<"Live battle turn: scheduler_ticks="<<story->battle.view().i32(0x7dc0)
           <<" command_queue="<<story->battle.view().i32(0x8058)<<'/'<<story->battle.view().i32(0x805c)
           <<" enemy_debt="<<story->battle.view().i32(0x7e80)
           <<" turns="<<story->battle.actor(0).i32(0x19c)<<','<<story->battle.actor(5).i32(0x19c)
           <<" charge="<<story->battle.actor(5).i32(0x410)<<'/'<<story->battle.actor(5).i32(0x414)
           <<" result="<<story->battle.actor(5).u32(0xbc)
           <<" regen="<<story->battle.view().i32(0x14c)<<','<<story->battle.view().i32(0x150)<<'\n';
        out<<"Live attack request: target_count="<<story->battle.view().u32(0x7e9c)
           <<" target_handle="<<story->battle.view().u64(0x7ea0)<<" attack_count="<<story->battle.view().u32(0x7f08)
           <<" target_mode="<<story->battle.view().i32(0x81f0)<<" target_slot="<<story->battle.view().i32(0x81f4)
           <<" chosen_handle="<<story->battle.actor(5).u64(0x618)<<" command="<<story->battle.actor(5).i32(0x418)
           <<" commands="<<story->battlePersistent.commands.size()<<" play_action="<<story->battle.view().i32(0x81c4)
           <<" pending="<<story->battle.view().i32(0x8134)<<'/'<<story->battle.view().i32(0x8138)
           <<" action="<<story->battle.actor(5).i32(0x508)<<" action_sequence="<<story->battle.actor(5).i32(0x50c)
           <<" action_depth="<<story->battle.actor(5).i32(0x608)<<" acting="<<unsigned(story->battle.actor(5).u8(0x504))
           <<" RNG="<<story->battlePersistent.random.used()<<'\n';
        for(const auto& step:story->battleScriptRuntime.trace)
            out<<"BSC pc="<<step.pc<<" op="<<step.opcode<<" owner="<<step.owner
               <<" selected="<<step.selected<<" after="<<step.selectedAfter<<" next="<<step.next
               <<" completed="<<step.completed<<'\n';
    }
}
void advance(bool confirm=false) {
    if(!stopped.empty()) return;
    try {
        scene->heldKeys=(confirm || heldKeys[VK_RETURN] || heldKeys[VK_SPACE] ? 0x100000U : 0U)
            |(heldKeys[VK_UP] ? 0x20000U : 0U)|(heldKeys[VK_DOWN] ? 0x80000U : 0U)
            |(heldKeys[VK_LEFT] ? 0x10000U : 0U)|(heldKeys[VK_RIGHT] ? 0x40000U : 0U)
            |(heldKeys[VK_BACK] ? 0x400000U : 0U);
        const auto result=story->tick(*scene->heldKeys,confirm);frame=story->frame;prepareBattleArt();
        if(result.service) {
            stopped="Pending field service "+std::to_string(result.service->opcode)+": event "+std::to_string(result.service->location.event)
                +", block "+std::to_string(result.service->location.block)+", payload "+std::to_string(result.service->location.sourceOffset)+", operands";
            for(const auto argument:result.service->arguments) stopped+=" "+std::to_string(argument);
            std::cout<<stopped<<'\n';
            retainStopReport();
            if(audio)audio->pause(true);
            return;
        }
        if(audio)try {audio->synchronize(*scene);pollMusic();}catch(const std::exception& e){audioError=e.what();std::cerr<<"Audio: "<<audioError<<'\n';audio.reset();scene->playingBgm.reset();}
    } catch(const Unsupported& e) {stopped=e.what();std::cerr<<stopped<<'\n';if(audio)audio->pause(true);prepareBattleArt();retainStopReport();}
}
void draw(HDC dc,int w,int h) {
    Gdiplus::Graphics g(dc);g.Clear(Gdiplus::Color(255,12,18,27));if(w<=0 || h<=0) return;
    const float scale=std::min(float(w)/canvasWidth,float(h)/canvasHeight);
    g.TranslateTransform((w-canvasWidth*scale)/2,(h-canvasHeight*scale)/2);g.ScaleTransform(scale,scale);
    Gdiplus::Font heading(L"Segoe UI",20,Gdiplus::FontStyleBold,Gdiplus::UnitPixel),body(L"Segoe UI",14,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
    Gdiplus::SolidBrush white(Gdiplus::Color(255,240,245,255)),muted(Gdiplus::Color(255,169,188,212));
    g.DrawString(L"FFSeraph 0.1.96 / New Game opening preview",-1,&heading,Gdiplus::PointF(20,12),&white);
    const auto audioStatus=!audioError.empty()?audio?L"Music unavailable":L"Audio unavailable":audio?audioMuted?L"Muted":L"Audio "+std::to_wstring(audioVolume)+L"%":L"Audio off";
    g.DrawString(audioStatus.c_str(),-1,&body,Gdiplus::PointF(760,10),&muted);
    const std::wstring style=(audioSoundtrack==Soundtrack::chiptune?L"Chiptune":L"Original")+std::wstring(audio && audio->loading()?L" / loading":L" / F3");
    g.DrawString(style.c_str(),-1,&body,Gdiplus::PointF(760,28),&muted);
    const auto saved=g.Save();integerPreviewTransform(g,integerPreviewViewport(w,h,canvasHeight));
    const bool showingBattleArt=story->battleGame.current==4 && battleArt && battleArtAssets.has_value();
    try {
    {
        auto image=showingBattleArt?renderBattleStory(*story,*battleArtAssets,
                story->battle.view().i32(0x6de8)==0?BattleRenderMode::sceneVisibility:
                story->battle.view().i32(0x6de8)==1?BattleRenderMode::startupInspection:BattleRenderMode::setupInspection).pixels
            :renderFieldView(*story,fieldConstants).pixels;
        for(std::size_t p=0;p<image.rgba.size();p+=4) std::swap(image.rgba[p],image.rgba[p+2]);
        Gdiplus::Bitmap bitmap(640,384,640*4,PixelFormat32bppARGB,image.rgba.data());
        g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        g.DrawImage(&bitmap,0,0,640,384);
    }
    if(showingBattleArt && story->battle.view().i32(0x6dfc)==2 && story->battle.view().u8(0x6e0d)) {
        const auto v=story->battle.view();unsigned index=0;
        if(v.u8(0x7c4c)) {
            const auto actor=battleActorSlot(v.u64(0x6e20));
            if(!actor) throw Unsupported("Battle menu drawing lost its actor");
            index=unsigned(story->battle.actor(unsigned(*actor)).i32(0x478)+3);
        }
        const auto& rows=story->battleControls.rows.at(index);const auto& list=*story->battleScene.subLists.at(index);
        if(!list.buttons.empty()) {
            Gdiplus::SolidBrush panel(Gdiplus::Color(210,15,24,40)),ink(Gdiplus::Color(255,255,255,255)),disabled(Gdiplus::Color(255,135,145,160));
            Gdiplus::SolidBrush selected(Gdiplus::Color(190,53,91,142));
            Gdiplus::Font menuFont(L"Segoe UI",float(rows.fontSize),Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
            Gdiplus::StringFormat middle;middle.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            g.FillRectangle(&panel,500,8,136,40);g.DrawString(wide(rows.heading).c_str(),-1,&menuFont,Gdiplus::RectF(508,8,124,40),&middle,&ink);
            g.FillRectangle(&panel,list.rect[0],list.rect[1],list.rect[2],list.rect[3]);
            const auto clip=g.Save();g.SetClip(Gdiplus::Rect(list.rect[0],list.rect[1],list.rect[2],list.rect[3]));
            for(unsigned i=0;i<list.buttons.size();++i) {
                const auto& row=*list.buttons[i];const float y=float(row.rect[1])+list.scroll[1];
                if(int(i)==rows.cursor) g.FillRectangle(&selected,float(row.rect[0]),y,float(row.rect[2]),float(row.rect[3]));
                g.DrawString(wide(row.text).c_str(),-1,&menuFont,Gdiplus::RectF(float(row.rect[0]+8),y,float(row.rect[2]-12),float(row.rect[3])),&middle,row.active?&ink:&disabled);
            }
            g.Restore(clip);
        }
    }
    if(showingBattleArt && !story->battleEnd.completed) if(const auto text=battleTopMessageText(story->battle)) {
        if(story->battle.view().i32(0x7d74)>=1) throw Unsupported("Battle top-message icon rendering is not implemented");
        // Original TopMessageDraw: window0,0,640,32 alpha160; white text
        // centered at320,16. Desktop font/raster remains a presentation seam.
        Gdiplus::SolidBrush box(Gdiplus::Color(160,15,24,40)),ink(Gdiplus::Color(255,255,255,255));
        g.FillRectangle(&box,0,0,640,32);Gdiplus::StringFormat centered;
        centered.SetAlignment(Gdiplus::StringAlignmentCenter);centered.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(wide(*text).c_str(),-1,font.get(),Gdiplus::RectF(0,0,640,32),&centered,&ink);
    }
    if(showingBattleArt && !story->battleEnd.completed) if(const auto rgba=battleScreenColor(story->battle,0xa8)) {
        Gdiplus::SolidBrush fade(Gdiplus::Color(*rgba&255U,(*rgba>>24)&255U,(*rgba>>16)&255U,(*rgba>>8)&255U));
        g.FillRectangle(&fade,0,0,640,384);
    }
    if(!showingBattleArt) {
    for(int i=0;i<16;++i) {
        const auto& slot=scene->sentences.slots()[std::size_t(i)];if(slot.state==0) continue;
        const auto clip=g.Save();const auto& c=slot.command;g.SetClip(Gdiplus::Rect(c.x,c.y,c.width,c.height));
        for(const auto& line:scene->sentences.drawLines(i)) {
            int x=line.anchorX;const auto width=measure(line.text);
            if(line.alignment==0) x-=width/2;else if(line.alignment==2) x-=width;
            Gdiplus::SolidBrush brush(Gdiplus::Color(255,(line.rgb>>16)&255,(line.rgb>>8)&255,line.rgb&255));
            for(char letter:line.text) if(letter!='\n') {
                wchar_t wc=wchar_t(static_cast<unsigned char>(letter));
                g.DrawString(&wc,1,font.get(),Gdiplus::PointF(float(x),float(line.y)),format.get(),&brush);
                x+=measure(std::string(1,letter));
            }
        }
        g.Restore(clip);
    }
    for(const auto rgba:fieldFadeLayers(scene->fade,fieldConstants)) {
        Gdiplus::SolidBrush fade(Gdiplus::Color(rgba&255U,(rgba>>24)&255U,(rgba>>16)&255U,(rgba>>8)&255U));
        g.FillRectangle(&fade,0,0,640,384);
    }
    if(scene->message.active()) {
        const auto& m=scene->message;const auto& state=m.words;
        if(!scene->messageConstants || state[FieldMessage::style]!=scene->messageConstants->u8(0x6e)) throw Unsupported("Inspection message drawing requires the retail paged style");
        const int pageSize=scene->messageConstants->u8(0x70);
        Gdiplus::SolidBrush box(Gdiplus::Color(235,15,24,40)),ink(Gdiplus::Color(255,240,245,255));
        g.FillRectangle(&box,110,276,420,100);
        if(m.nameShown && !m.speaker.empty()) g.DrawString(wide(m.speaker).c_str(),-1,font.get(),Gdiplus::PointF(120,279),format.get(),&ink);
        const auto first=state[FieldMessage::page]*pageSize;
        for(int i=0;i<std::min(pageSize,state[FieldMessage::shown]);++i) {
            const auto index=first+i;if(index<0 || std::size_t(index)>=m.lines.size()) continue;
            g.DrawString(wide(m.lines[std::size_t(index)]).c_str(),-1,font.get(),Gdiplus::PointF(120,float(298+i*22)),format.get(),&ink);
        }
    }
    if(scene->helpInput.active) {
        const auto& help=scene->helpInput;const auto& catalog=scene->helpCatalog;
        Gdiplus::SolidBrush background(Gdiplus::Color(255,15,24,40)),panel(Gdiplus::Color(255,23,38,59)),ink(Gdiplus::Color(255,240,245,255));
        g.FillRectangle(&background,0,0,640,384);g.FillRectangle(&panel,0,24,640,312);
        Gdiplus::StringFormat center;center.SetAlignment(Gdiplus::StringAlignmentCenter);
        const auto title=help.current==2?catalog.columns.at(help.column).title:std::string("Help");
        g.DrawString(wide(title).c_str(),-1,font.get(),Gdiplus::RectF(0,0,640,24),&center,&ink);
        const auto clip=g.Save();g.SetClip(Gdiplus::Rect(0,26,640,308));
        if(help.current==2) {
            const auto& lines=catalog.columns.at(help.column).lines;
            for(unsigned i=0;i<lines.size();++i) {
                const float y=float(34+int(i)*24-help.scroll);if(y<8 || y>334) continue;
                g.DrawString(wide(lines[i]).c_str(),-1,font.get(),Gdiplus::PointF(38,y),format.get(),&ink);
            }
        } else {
            for(unsigned i=0;i<catalog.columns.size();++i) {
                const float y=float(32+int(i)*44-help.scroll);if(y<-12 || y>334) continue;
                const auto text=(int(i)==help.column?"> ":"  ")+catalog.columns[i].title;
                g.DrawString(wide(text).c_str(),-1,font.get(),Gdiplus::PointF(22,y),format.get(),&ink);
            }
        }
        g.Restore(clip);
        const auto hint=help.current==2?L"Up/Down or wheel: scroll   Enter: next ("+std::to_wstring(help.page+1)+L"/"+std::to_wstring(catalog.pageCount(help.column))+L")   Backspace: return"
            :std::wstring(L"Up/Down: select   Enter: read   Backspace: return");
        g.DrawString(hint.c_str(),-1,font.get(),Gdiplus::RectF(12,344,620,34),format.get(),&ink);
    }
    if(scene->nameInput.active) {
        const auto& input=scene->nameInput;Gdiplus::SolidBrush box(Gdiplus::Color(245,15,24,40)),ink(Gdiplus::Color(255,240,245,255));
        g.FillRectangle(&box,100,90,440,210);
        g.DrawString(wide(input.caption).c_str(),-1,font.get(),Gdiplus::RectF(120,110,400,90),format.get(),&ink);
        g.DrawString(wide(input.text).c_str(),-1,font.get(),Gdiplus::PointF(120,220),format.get(),&ink);
        g.DrawString(L"Type up to 6 characters.\nEnter confirms. F2 restores default.",-1,font.get(),Gdiplus::RectF(120,245,400,50),format.get(),&ink);
    }
    }
    } catch(const std::exception& e) {
        // Complete this paint with its diagnostic, rather than leaving the last
        // successful frame's "running" footer visible after a drawing failure.
        const bool changed=stopped!=e.what();stopped=e.what();paused=true;
        if(changed) {std::cerr<<stopped<<'\n';retainStopReport();}
    }
    g.Restore(saved);
    std::wstring status=L"Opening story running";
    if(scene->sentences.awaitingInput()) status=L"Press Enter or Space to continue";
    if(!scene->effects->active.empty()) status=L"Original opening effect playing";
    if(story->loop->awaitingKey()) status=L"Press Enter or Space to continue";
    if(scene->message.active()) status=L"Press Enter or Space to continue";
    if(scene->nameInput.active) status=L"Choose a character name";
    if(scene->helpInput.active) status=L"Help";
    if(paused) status=L"Paused";
    const bool atBattleStop=battleStop();
    if(!stopped.empty()) status=atBattleStop?L"Opening preview reached the first battle":L"Opening paused at the next unfinished gameplay step";
    if(showingBattleArt) status=stopped.empty()?L"Battle opening preview":L"Battle art preview (gameplay paused)";
    if(showingBattleArt && stopped.empty() && story->battle.view().i32(0x6dfc)==2 && story->battle.view().u8(0x6e0d)) status=story->battle.view().u8(0x7c4c)?L"Choose a target":L"Choose a command";
    if(story->battleEnd.completed && story->battleGame.current==4) status=L"Battle finished; party state saved. Returning to the field";
    if(story->battleSceneEnd.completed && story->battleGame.current==3) {
        if(story->fieldSceneReleased) status=L"Restoring the field";
        else if(!stopped.empty()) status=L"Returned to the field; paused at the next unfinished story step";
    }
    status+=L"  |  Tick "+std::to_wstring(frame)+L"  |  Map "+std::to_wstring(story->mapId);
    g.DrawString(status.c_str(),-1,&body,Gdiplus::PointF(20,632),&white);
    if(!stopped.empty()) {
        const auto detail=!battleArtError.empty()?L"Battle art could not be prepared: "+wide(battleArtError)
            :wide(stopped);
        g.DrawString(detail.c_str(),-1,&body,Gdiplus::RectF(20,654,920,42),nullptr,&muted);
    }
    const auto controls=story->battleGame.current==4?L"Arrows select   Enter/Space confirm   Backspace cancel   R restart   Esc close  |  F3 audio   M mute   +/-"
        :L"Enter/Space continue   P pause   N step   R restart   Esc close  |  F3 audio   M mute   +/- volume";
    g.DrawString(controls,-1,&body,Gdiplus::PointF(20,710),&muted);
    if(audioOptionsOpen) {
        Gdiplus::SolidBrush shade(Gdiplus::Color(220,0,0,0)),panel(Gdiplus::Color(255,20,30,44)),accent(Gdiplus::Color(255,155,210,245));
        g.FillRectangle(&shade,0,48,960,576);g.FillRectangle(&panel,170,145,620,400);
        g.DrawString(L"Audio settings",-1,&heading,Gdiplus::PointF(205,173),&white);
        g.DrawString(L"Soundtrack",-1,&body,Gdiplus::PointF(205,228),&muted);
        g.DrawString(audioSoundtrack==Soundtrack::chiptune?L"<  Chiptune  >":L"<  Original  >",-1,&heading,Gdiplus::PointF(420,222),&accent);
        g.DrawString((L"Volume: "+std::to_wstring(audioVolume)+L"%"+(audioMuted?L"  (muted)":L"")).c_str(),-1,&body,Gdiplus::PointF(205,276),&white);
        g.DrawString(L"Original is used where a Chiptune version is unavailable.",-1,&body,Gdiplus::PointF(205,325),&muted);
        g.DrawString(L"Changing soundtracks restarts the current music when ready.",-1,&body,Gdiplus::PointF(205,351),&muted);
        const auto note=!settingsError.empty()?L"Settings could not be saved. See console for details.":audio && audio->loading()?L"Loading music in the background...":audioSettingsFile.empty()?L"Snapshot settings are temporary.":L"Your audio preferences are saved automatically.";
        g.DrawString(note,-1,&body,Gdiplus::PointF(205,394),&muted);
        g.DrawString(L"Left/Right: soundtrack    +/-: volume    M: mute",-1,&body,Gdiplus::PointF(205,453),&white);
        g.DrawString(L"Enter, F3 or Esc: return to the game",-1,&body,Gdiplus::PointF(205,484),&white);
    }
}
void snapshot(const std::filesystem::path& path,int width,int height) {
    Gdiplus::Bitmap bitmap(width,height,PixelFormat32bppARGB);Gdiplus::Graphics g(&bitmap);
    HDC dc=g.GetHDC();
    try {PreviewBuffer buffer;buffer.present(dc,width,height,draw);}
    catch(...) {g.ReleaseHDC(dc);throw;}
    g.ReleaseHDC(dc);
    UINT count=0,size=0;Gdiplus::GetImageEncodersSize(&count,&size);std::vector<std::uint8_t> data(size);
    auto codecs=reinterpret_cast<Gdiplus::ImageCodecInfo*>(data.data());Gdiplus::GetImageEncoders(count,size,codecs);
    for(UINT i=0;i<count;++i) if(wcscmp(codecs[i].MimeType,L"image/png")==0) {
        if(bitmap.Save(path.c_str(),&codecs[i].Clsid)!=Gdiplus::Ok) throw std::runtime_error("Snapshot save failed");return;
    }
    throw std::runtime_error("PNG encoder missing");
}
LRESULT CALLBACK windowProc(HWND window,UINT message,WPARAM wp,LPARAM lp) {
    try {
        if(message==WM_PAINT) {paintPreview(window,windowBuffer,draw);return 0;}
        if(message==WM_SIZE) {InvalidateRect(window,nullptr,FALSE);return 0;}
        if(message==WM_GETMINMAXINFO) {minimumPreviewTrack(window,*reinterpret_cast<MINMAXINFO*>(lp),canvasHeight);return 0;}
        if(message==WM_DPICHANGED) {resizePreviewForDpi(window,*reinterpret_cast<RECT*>(lp));return 0;}
        if(message==WM_ERASEBKGND) return 1;
        if(message==WM_KEYUP) {if(wp<heldKeys.size()) heldKeys[wp]=false;return 0;}
        if(message==WM_KILLFOCUS) {heldKeys.fill(false);return 0;}
        if(message==WM_MOUSEWHEEL && !audioOptionsOpen && scene->helpInput.active) {
            if(scene->helpInput.stage==1) scene->helpInput.scrollBy(-GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA*72,scene->helpCatalog);
            InvalidateRect(window,nullptr,FALSE);return 0;
        }
        if(message==WM_CHAR && audioOptionsOpen)return 0;
        if(message==WM_CHAR && scene->nameInput.active && scene->nameInput.stage==1) {
            auto text=scene->nameInput.text;
            if(wp==8) {if(!text.empty()) text.pop_back();scene->nameInput.edit(text);}
            else if(wp>=33 && wp<127) {text.push_back(char(wp));scene->nameInput.edit(text);}
            InvalidateRect(window,nullptr,FALSE);return 0;
        }
        if(message==WM_TIMER && wp==1) {
            const bool loading=audio && audio->loading();pollMusic();
            if(!paused && !audioOptionsOpen && stopped.empty()) {advance();InvalidateRect(window,nullptr,FALSE);}
            else if(audioOptionsOpen || loading)InvalidateRect(window,nullptr,FALSE);
            return 0;
        }
        if(message==WM_KEYDOWN && !(lp&(1L<<30))) {
            if(wp==VK_F3) {audioOptionsOpen=!audioOptionsOpen;heldKeys.fill(false);updateAudioPause();InvalidateRect(window,nullptr,FALSE);return 0;}
            if(audioOptionsOpen) {
                if(wp==VK_ESCAPE || wp==VK_RETURN || wp==VK_SPACE) {audioOptionsOpen=false;heldKeys.fill(false);updateAudioPause();}
                else if(wp==VK_LEFT || wp==VK_RIGHT) {
                    audioSoundtrack=audioSoundtrack==Soundtrack::original?Soundtrack::chiptune:Soundtrack::original;
                    if(audio)audio->setSoundtrack(audioSoundtrack);saveAudioOptions();
                } else if(wp=='M') {audioMuted=!audioMuted;if(audio)audio->setMuted(audioMuted);saveAudioOptions();}
                else if(wp==VK_OEM_PLUS || wp==VK_ADD || wp==VK_OEM_MINUS || wp==VK_SUBTRACT) {
                    audioVolume=std::clamp(audioVolume+((wp==VK_OEM_PLUS || wp==VK_ADD)?10:-10),0,100);if(audio)audio->setVolume(audioVolume);saveAudioOptions();
                }
                InvalidateRect(window,nullptr,FALSE);return 0;
            }
            if(wp<heldKeys.size()) heldKeys[wp]=true;
            if(wp==VK_F2 && scene->nameInput.active) {scene->nameAction=FieldNameAction::restore;advance();InvalidateRect(window,nullptr,FALSE);return 0;}
            if(wp==VK_ESCAPE) DestroyWindow(window);
            else if(wp=='B' && battleArtAssets && battleStop()) {battleArt=!battleArt;retainStopReport();}
            else if(wp=='R') reset();
            else if(wp=='P') {paused=!paused;if(audio)audio->pause(paused || !stopped.empty());}
            else if(wp=='N') {paused=true;advance();if(audio)audio->pause(true);}
            else if(wp=='M' && !scene->nameInput.active) {audioMuted=!audioMuted;if(audio)audio->setMuted(audioMuted);saveAudioOptions();}
            else if(!scene->nameInput.active && (wp==VK_OEM_PLUS || wp==VK_ADD || wp==VK_OEM_MINUS || wp==VK_SUBTRACT)) {
                audioVolume=std::clamp(audioVolume+((wp==VK_OEM_PLUS || wp==VK_ADD)?10:-10),0,100);if(audio)audio->setVolume(audioVolume);saveAudioOptions();
            }
            else if(wp==VK_RETURN || wp==VK_SPACE) advance(true);
            InvalidateRect(window,nullptr,FALSE);return 0;
        }
        if(message==WM_DESTROY) {audio.reset();windowBuffer.reset();PostQuitMessage(0);return 0;}
    } catch(const std::exception& e) {stopped=e.what();paused=true;std::cerr<<stopped<<'\n';retainStopReport();}
    return DefWindowProcW(window,message,wp,lp);
}
}
int wmain(int argc,wchar_t** argv) {
    if(argc<2) {std::cout<<"ffseraph_narration <asset-directory> [--snapshot output.png --tick N] [--snapshot-width N --snapshot-height N] [--confirm-tick N] [--key-tick N] [--right-tick N] [--battle-view 0|1] [--audio 0|1] [--soundtrack original|chiptune] [--show-audio-options 0|1]\n";return 0;}
    Gdiplus::GdiplusStartupInput input;ULONG_PTR token=0;
    if(Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok) return 1;
    int result=0;
    try {
        root=argv[1];std::optional<std::filesystem::path> output;unsigned ticks=533;std::optional<unsigned> confirmTick;std::vector<unsigned> keyTicks,rightTicks;std::optional<bool> requestedAudio;std::optional<Soundtrack> requestedSoundtrack;bool showAudioOptions=false;
        int outputWidth=canvasWidth,outputHeight=canvasHeight;bool outputSize=false;
        for(int i=2;i<argc;i+=2) {
            if(i+1>=argc) throw std::runtime_error("Preview option missing value");
            const std::wstring option=argv[i];
            if(option==L"--snapshot") {output=argv[i+1];continue;}
            if(option==L"--soundtrack") {const std::wstring value=argv[i+1];if(value!=L"original" && value!=L"chiptune")throw std::runtime_error("Unknown soundtrack");requestedSoundtrack=value==L"chiptune"?Soundtrack::chiptune:Soundtrack::original;continue;}
            std::size_t used=0;const std::wstring number=argv[i+1];const auto n=std::stoll(number,&used);
            if(used!=number.size() || n<0 || n>100000) throw std::runtime_error("Invalid preview tick");
            if(option==L"--tick") ticks=unsigned(n);else if(option==L"--confirm-tick") confirmTick=unsigned(n);else if(option==L"--key-tick") keyTicks.push_back(unsigned(n));
            else if(option==L"--right-tick") rightTicks.push_back(unsigned(n));
            else if(option==L"--snapshot-width" || option==L"--snapshot-height") {
                if(n<1 || n>4096)throw std::runtime_error("Snapshot dimensions must be 1..4096");
                (option==L"--snapshot-width"?outputWidth:outputHeight)=int(n);outputSize=true;
            }
            else if(option==L"--battle-view") {if(n>1) throw std::runtime_error("Battle view must be 0 or 1");startBattleArt=n!=0;}
            else if(option==L"--audio") {if(n>1)throw std::runtime_error("Audio option must be 0 or 1");requestedAudio=n!=0;}
            else if(option==L"--show-audio-options") {if(n>1)throw std::runtime_error("Audio options must be 0 or 1");showAudioOptions=n!=0;}
            else throw std::runtime_error("Unknown preview option");
        }
        font=std::make_unique<Gdiplus::Font>(L"Segoe UI",16.0f,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
        if(font->GetLastStatus()!=Gdiplus::Ok) throw std::runtime_error("Windows presentation font unavailable");
        measuringImage=std::make_unique<Gdiplus::Bitmap>(1,1,PixelFormat32bppARGB);measuring=std::make_unique<Gdiplus::Graphics>(measuringImage.get());
        format=std::make_unique<Gdiplus::StringFormat>(Gdiplus::StringFormat::GenericTypographic());
        format->SetFormatFlags(format->GetFormatFlags()|Gdiplus::StringFormatFlagsMeasureTrailingSpaces);
        if(!output) {
            wchar_t executable[32768];const auto count=GetModuleFileNameW(nullptr,executable,32768);
            if(count && count<32768) {audioSettingsFile=std::filesystem::path(executable).parent_path()/"opening-audio.cfg";
                const auto preferences=loadAudioPreferences(audioSettingsFile);audioMuted=preferences.muted;audioVolume=preferences.volume;audioSoundtrack=preferences.soundtrack;}
        }
        if(requestedSoundtrack)audioSoundtrack=*requestedSoundtrack;
        audioEnabled=requestedAudio.value_or(!output.has_value());reset();
        if(output) {
            for(unsigned i=0;i<ticks && stopped.empty();++i) {
                heldKeys[VK_RIGHT]=std::find(rightTicks.begin(),rightTicks.end(),i)!=rightTicks.end();
                advance((confirmTick && i==*confirmTick) || std::find(keyTicks.begin(),keyTicks.end(),i)!=keyTicks.end());
            }
            audioOptionsOpen=showAudioOptions;snapshot(*output,outputWidth,outputHeight);
            std::cout<<"frame="<<frame<<" map="<<story->mapId<<" generation="<<story->mapGeneration<<" awaiting_input="<<(scene->sentences.awaitingInput() || scene->message.active() || scene->nameInput.active)<<" awaiting_key="<<story->loop->awaitingKey()<<" sentence_enabled="<<scene->sentences.enabled()<<" message_mode="<<scene->message.words[FieldMessage::mode]<<" name_menu="<<scene->nameInput.active<<'\n';
            if(!stopped.empty()) std::cout<<"STOP: "<<stopped<<'\n';
        } else {
            if(confirmTick || !keyTicks.empty() || !rightTicks.empty()) throw std::runtime_error("Input ticks are snapshot/test inputs; interactive mode uses key presses");
            if(outputSize)throw std::runtime_error("Snapshot dimensions require --snapshot");
            const auto instance=GetModuleHandleW(nullptr);WNDCLASSW type{};type.lpfnWndProc=windowProc;type.hInstance=instance;
            type.lpszClassName=L"FFSeraphNarration";type.hCursor=LoadCursor(nullptr,IDC_ARROW);
            if(!RegisterClassW(&type)) throw std::runtime_error("Window registration failed");
            RECT rect{0,0,canvasWidth,canvasHeight};AdjustWindowRect(&rect,WS_OVERLAPPEDWINDOW,FALSE);
            auto window=CreateWindowW(type.lpszClassName,L"FFSeraph 0.1.96 - New Game opening preview",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,instance,nullptr);
            if(!window) throw std::runtime_error("Window creation failed");
            if(!SetTimer(window,1,33,nullptr)) {DestroyWindow(window);throw std::runtime_error("Preview timer failed");}
            ShowWindow(window,SW_SHOW);UpdateWindow(window);MSG msg;BOOL status;
            while((status=GetMessageW(&msg,nullptr,0,0))>0) {TranslateMessage(&msg);DispatchMessageW(&msg);}
            if(status<0) throw std::runtime_error("Window loop failed");
        }
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';result=1;}
    audio.reset();format.reset();measuring.reset();measuringImage.reset();font.reset();Gdiplus::GdiplusShutdown(token);return result;
}

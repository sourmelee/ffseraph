#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#include "field_resources.h"
#include "field_runtime.h"
#include "field_effect_player.h"
#include "preview_buffer.h"
#include <algorithm>
#include <iostream>
#include <memory>

namespace {
using namespace seraph;
constexpr int canvasWidth=960,canvasHeight=680;
std::filesystem::path root;
std::unique_ptr<FieldBanks> banks;
std::unique_ptr<FieldSceneServices> scene;
std::unique_ptr<FieldEventLoop> loop;
std::optional<FieldResources> resources;
std::vector<FieldEvent> local;
FieldMapStart spawn;
StoryMessages messages;
std::unique_ptr<Gdiplus::Font> font;
std::unique_ptr<Gdiplus::Bitmap> measuringImage;
std::unique_ptr<Gdiplus::Graphics> measuring;
std::unique_ptr<Gdiplus::StringFormat> format;
unsigned frame=0;
bool paused=false;
std::array<bool,256> heldKeys{};
std::string stopped;
std::unique_ptr<FieldEffectPlayer> effectPlayer;
PreviewBuffer windowBuffer;
std::wstring wide(const std::string& text) {return {text.begin(),text.end()};} // Supported ASCII layout only.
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
    const auto index=mapPackIndex(Bytes::load(root/"mpkh0.dat"));
    auto load=[&](int id) {
        const auto entry=std::find_if(index.begin(),index.end(),[&](const MapPackEntry& e){return e.mapId==id;});
        if(entry==index.end()) throw std::runtime_error("Opening map absent");
        return mapPackChunk(Bytes::load(root/("mpk0_"+std::to_string(entry->pack)+".dat")),*entry);
    };
    const auto scenario=scenarioStarts(Bytes::load(root/"boot_data.dat")).at(0);
    const auto map=load(scenario.map);spawn=fieldMapStart(map);local=fieldEvents(map);
    const auto constants=Bytes::load(root/"field_constant.dat");
    auto all=local;const auto common=fieldEvents(load(constants.sbe16(0x8d)));all.insert(all.end(),common.begin(),common.end());
    banks=std::make_unique<FieldBanks>(scenarioFieldBanks(scenario,0));banks->map=fieldMapReferences(map);
    banks->language=1; // Same explicit English selection as storyMessages below.
    banks->controlMotion=startingFieldControl(constants);
    resources=startingFieldResources(root,map,local,constants,scenario,startingData(Bytes::load(root/"chara_set.dat")));
    scene=std::make_unique<FieldSceneServices>(constants);scene->palette=std::move(resources->palette);
    scene->currentMapBgm=banks->map->values[4];scene->scriptButtons.emplace();
    scene->bgmFade.emplace(); // Original sound initialization; scheduling only, no audio backend.
    effectPlayer=std::make_unique<FieldEffectPlayer>(root,*banks->language);scene->effects=effectPlayer->runtime;
    scene->heldKeys=0;scene->eventMode=FieldEventMode{0x20000,0x20000};heldKeys.fill(false);
    scene->mapChange=FieldMapChange{true}; // Explicit active GameClass field mode3.
    messages=storyMessages(Bytes::load(root/"msg0.msd"),1);
    scene->sentenceLayout=[](int id,int width) {
        if(id<0 || std::size_t(id)>=messages.records.size()) throw Unsupported("Story message outside loaded table");
        return sentenceLines(messages.records[std::size_t(id)].text,width,measure);
    };
    loop=std::make_unique<FieldEventLoop>(std::move(all));frame=0;paused=false;stopped.clear();
}
void advance(bool confirm=false) {
    if(!stopped.empty()) return;
    try {
        scene->heldKeys=(confirm || heldKeys[VK_RETURN] || heldKeys[VK_SPACE] ? 0x100000U : 0U)
            |(heldKeys[VK_UP] ? 0x20000U : 0U)|(heldKeys[VK_DOWN] ? 0x80000U : 0U)
            |(heldKeys[VK_LEFT] ? 0x10000U : 0U)|(heldKeys[VK_RIGHT] ? 0x40000U : 0U);
        const auto result=loop->tick(*banks,fieldRangeTriggers(local,*banks,int(spawn.layer),spawn.x,spawn.y,false,false),*scene);
        if(result.service) {
            stopped="Pending field service "+std::to_string(result.service->opcode)+": event "+std::to_string(result.service->location.event)
                +", block "+std::to_string(result.service->location.block)+", payload "+std::to_string(result.service->location.sourceOffset)+", operands";
            for(const auto argument:result.service->arguments) stopped+=" "+std::to_string(argument);
            std::cout<<stopped<<'\n';
            return;
        }
        scene->finishFrame(confirm);++frame;
    } catch(const Unsupported& e) {stopped=e.what();std::cerr<<stopped<<'\n';}
}
void draw(HDC dc,int w,int h) {
    Gdiplus::Graphics g(dc);g.Clear(Gdiplus::Color(255,12,18,27));if(w<=0 || h<=0) return;
    const float scale=std::min(float(w)/canvasWidth,float(h)/canvasHeight);
    g.TranslateTransform((w-canvasWidth*scale)/2,(h-canvasHeight*scale)/2);g.ScaleTransform(scale,scale);
    Gdiplus::Font heading(L"Segoe UI",20,Gdiplus::FontStyleBold,Gdiplus::UnitPixel),body(L"Segoe UI",14,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
    Gdiplus::SolidBrush white(Gdiplus::Color(255,240,245,255)),muted(Gdiplus::Color(255,169,188,212));
    g.DrawString(L"FFSeraph / Opening narration and logo",-1,&heading,Gdiplus::PointF(20,12),&white);
    const auto saved=g.Save();g.TranslateTransform(0,48);g.ScaleTransform(1.5f,1.5f);
    // Inspection backdrop uses the original narration's secondary color, not a rendered map.
    const auto secondary=sentenceCommand(Bytes{local.at(1).commands.at(3).bytes}).background;
    Gdiplus::SolidBrush backdrop(Gdiplus::Color(255,(secondary>>16)&255,(secondary>>8)&255,secondary&255));
    g.FillRectangle(&backdrop,0,0,640,384);
    if(!scene->effects->active.empty()) {
        ImagePixels image{640,384,std::vector<std::uint8_t>(640*384*4)};
        for(std::size_t p=0;p<image.rgba.size();p+=4) {image.rgba[p]=std::uint8_t(secondary>>16);image.rgba[p+1]=std::uint8_t(secondary>>8);image.rgba[p+2]=std::uint8_t(secondary);image.rgba[p+3]=255;}
        effectPlayer->draw(image);
        for(std::size_t p=0;p<image.rgba.size();p+=4) std::swap(image.rgba[p],image.rgba[p+2]);
        Gdiplus::Bitmap bitmap(640,384,640*4,PixelFormat32bppARGB,image.rgba.data());
        g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        g.DrawImage(&bitmap,0,0,640,384);
    }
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
    g.Restore(saved);
    std::wstring status=L"Revealing opening text";
    if(scene->sentences.awaitingInput()) status=L"Press Enter or Space to continue";
    if(!scene->effects->active.empty()) status=L"Original opening effect playing";
    if(loop->awaitingKey()) status=L"Press Enter or Space to continue";
    if(paused) status=L"Paused";
    if(!stopped.empty()) status=L"Next engine boundary reached - see console";
    status+=L"  |  Tick "+std::to_wstring(frame);
    g.DrawString(status.c_str(),-1,&body,Gdiplus::PointF(20,632),&white);
    g.DrawString(L"P pause   N step   R restart   Esc close  |  Opening inspection; Windows font; provisional 30 ticks/sec",-1,&body,Gdiplus::PointF(20,655),&muted);
}
void snapshot(const std::filesystem::path& path) {
    Gdiplus::Bitmap bitmap(canvasWidth,canvasHeight,PixelFormat32bppARGB);Gdiplus::Graphics g(&bitmap);
    HDC dc=g.GetHDC();
    try {PreviewBuffer buffer;buffer.present(dc,canvasWidth,canvasHeight,draw);}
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
        if(message==WM_ERASEBKGND) return 1;
        if(message==WM_KEYUP) {if(wp<heldKeys.size()) heldKeys[wp]=false;return 0;}
        if(message==WM_KILLFOCUS) {heldKeys.fill(false);return 0;}
        if(message==WM_TIMER && wp==1) {
            if(!paused && stopped.empty()) {advance();InvalidateRect(window,nullptr,FALSE);}
            return 0;
        }
        if(message==WM_KEYDOWN && !(lp&(1L<<30))) {
            if(wp<heldKeys.size()) heldKeys[wp]=true;
            if(wp==VK_ESCAPE) DestroyWindow(window);
            else if(wp=='R') reset();
            else if(wp=='P') paused=!paused;
            else if(wp=='N') {paused=true;advance();}
            else if(wp==VK_RETURN || wp==VK_SPACE) advance(true);
            InvalidateRect(window,nullptr,FALSE);return 0;
        }
        if(message==WM_DESTROY) {windowBuffer.reset();PostQuitMessage(0);return 0;}
    } catch(const std::exception& e) {stopped=e.what();paused=true;std::cerr<<stopped<<'\n';}
    return DefWindowProcW(window,message,wp,lp);
}
}
int wmain(int argc,wchar_t** argv) {
    if(argc<2) {std::cout<<"ffseraph_narration <asset-directory> [--snapshot output.png --tick N] [--confirm-tick N] [--key-tick N]\n";return 0;}
    Gdiplus::GdiplusStartupInput input;ULONG_PTR token=0;
    if(Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok) return 1;
    int result=0;
    try {
        root=argv[1];std::optional<std::filesystem::path> output;unsigned ticks=533;std::optional<unsigned> confirmTick;std::vector<unsigned> keyTicks;
        for(int i=2;i<argc;i+=2) {
            if(i+1>=argc) throw std::runtime_error("Preview option missing value");
            const std::wstring option=argv[i];
            if(option==L"--snapshot") {output=argv[i+1];continue;}
            std::size_t used=0;const std::wstring number=argv[i+1];const auto n=std::stoll(number,&used);
            if(used!=number.size() || n<0 || n>100000) throw std::runtime_error("Invalid preview tick");
            if(option==L"--tick") ticks=unsigned(n);else if(option==L"--confirm-tick") confirmTick=unsigned(n);else if(option==L"--key-tick") keyTicks.push_back(unsigned(n));
            else throw std::runtime_error("Unknown preview option");
        }
        font=std::make_unique<Gdiplus::Font>(L"Segoe UI",16.0f,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
        if(font->GetLastStatus()!=Gdiplus::Ok) throw std::runtime_error("Windows presentation font unavailable");
        measuringImage=std::make_unique<Gdiplus::Bitmap>(1,1,PixelFormat32bppARGB);measuring=std::make_unique<Gdiplus::Graphics>(measuringImage.get());
        format=std::make_unique<Gdiplus::StringFormat>(Gdiplus::StringFormat::GenericTypographic());
        format->SetFormatFlags(format->GetFormatFlags()|Gdiplus::StringFormatFlagsMeasureTrailingSpaces);
        reset();
        if(output) {
            for(unsigned i=0;i<ticks && stopped.empty();++i) advance((confirmTick && i==*confirmTick) || std::find(keyTicks.begin(),keyTicks.end(),i)!=keyTicks.end());
            snapshot(*output);
            std::cout<<"frame="<<frame<<" awaiting_input="<<scene->sentences.awaitingInput()<<" awaiting_key="<<loop->awaitingKey()<<" sentence_enabled="<<scene->sentences.enabled()<<'\n';
            if(!stopped.empty()) std::cout<<"STOP: "<<stopped<<'\n';
        } else {
            if(confirmTick || !keyTicks.empty()) throw std::runtime_error("Input ticks are snapshot/test inputs; interactive mode uses key presses");
            const auto instance=GetModuleHandleW(nullptr);WNDCLASSW type{};type.lpfnWndProc=windowProc;type.hInstance=instance;
            type.lpszClassName=L"FFSeraphNarration";type.hCursor=LoadCursor(nullptr,IDC_ARROW);
            if(!RegisterClassW(&type)) throw std::runtime_error("Window registration failed");
            RECT rect{0,0,canvasWidth,canvasHeight};AdjustWindowRect(&rect,WS_OVERLAPPEDWINDOW,FALSE);
            auto window=CreateWindowW(type.lpszClassName,L"FFSeraph - Opening narration and logo",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,instance,nullptr);
            if(!window) throw std::runtime_error("Window creation failed");
            if(!SetTimer(window,1,33,nullptr)) {DestroyWindow(window);throw std::runtime_error("Preview timer failed");}
            ShowWindow(window,SW_SHOW);UpdateWindow(window);MSG msg;BOOL status;
            while((status=GetMessageW(&msg,nullptr,0,0))>0) {TranslateMessage(&msg);DispatchMessageW(&msg);}
            if(status<0) throw std::runtime_error("Window loop failed");
        }
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';result=1;}
    format.reset();measuring.reset();measuringImage.reset();font.reset();Gdiplus::GdiplusShutdown(token);return result;
}

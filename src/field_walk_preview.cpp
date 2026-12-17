#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#include "field_walk.h"
#include "preview_buffer.h"
#include "preview_scale.h"
#include "preview_display.h"
#include <algorithm>
#include <iostream>
#include <memory>
#include <regex>
#include <sstream>

namespace {
constexpr int width=960,height=704;
std::unique_ptr<seraph::FieldWalkPreview> world;
seraph::PreviewBuffer buffer;
seraph::PreviewDisplay display;
int renderWidth=640,renderHeight=384;
std::array<bool,256> keys{};
std::vector<std::uint8_t> pixels;
std::unique_ptr<Gdiplus::Bitmap> scene;
bool paused=false;
bool exploring=false;
std::wstring problem;
std::wstring mapLabel=L"Map 501";
void refresh() {
    auto rgba=world->render(renderWidth,renderHeight);
    scene.reset();pixels=std::move(rgba.rgba);
    for(std::size_t i=0;i<pixels.size();i+=4) std::swap(pixels[i],pixels[i+2]);
    scene=std::make_unique<Gdiplus::Bitmap>(rgba.width,rgba.height,rgba.width*4,PixelFormat32bppARGB,pixels.data());
    if(scene->GetLastStatus()!=Gdiplus::Ok) throw std::runtime_error("Cannot create field preview surface");
}
std::uint32_t heldKeys() {
    // Map desktop keys to the original masks; the native controller chooses priority.
    return ((keys[VK_UP] || keys['W'])?0x20000U:0U) | ((keys[VK_DOWN] || keys['S'])?0x80000U:0U) |
        ((keys[VK_LEFT] || keys['A'])?0x10000U:0U) | ((keys[VK_RIGHT] || keys['D'])?0x40000U:0U);
}
void draw(HDC dc,int w,int h) {
    Gdiplus::Graphics g(dc);g.Clear(Gdiplus::Color(255,0,0,0));
    if(w<=0 || h<=0) return;
    const float scale=std::min(float(w)/width,float(h)/height);
    g.TranslateTransform((w-width*scale)/2,(h-height*scale)/2);g.ScaleTransform(scale,scale);
    const auto viewport=display.viewport(w,h,height);const auto area=seraph::expandedPreviewArea(viewport,display.expanded);
    if(area.width!=renderWidth || area.height!=renderHeight){renderWidth=area.width;renderHeight=area.height;refresh();}
    const auto saved=g.Save();seraph::expandedPreviewTransform(g,viewport);
    g.DrawImage(scene.get(),Gdiplus::Rect(area.x,area.y,area.width,area.height),0,0,area.width,area.height,Gdiplus::UnitPixel);g.Restore(saved);
    if(!display.debug)return;
    Gdiplus::SolidBrush white(Gdiplus::Color(255,234,240,248)),muted(Gdiplus::Color(255,157,181,201));
    Gdiplus::Font title(L"Segoe UI",18,Gdiplus::FontStyleBold,Gdiplus::UnitPixel),body(L"Segoe UI",15,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
    g.DrawString(exploring?L"FFSERAPH  /  Map explorer":world->hasNpc()?L"FFSERAPH  /  NPC inspection":L"FFSERAPH  /  Field walking preview",-1,&title,Gdiplus::PointF(20,13),&white);
    std::wstring status=mapLabel+L"  /  Sol     Tile "+std::to_wstring(world->x())+L", "+std::to_wstring(world->y())+
        L"     "+(paused?L"Paused":world->blocked()?L"Blocked":world->walking()?L"Walking":L"Ready")+L"     |     Story events inactive";
    if(!problem.empty()) status=L"Stopped: "+problem;
    else if(exploring) status=mapLabel+L"  /  Camera tile "+std::to_wstring(world->x())+L", "+std::to_wstring(world->y())+L"   |   Events inactive";
    else if(world->hasNpc()) status=L"NPC inspection  /  "+std::wstring(world->npcVisible()?L"NPC visible":L"NPC hidden")+
        (world->talkEvent()==2?L"  /  Talk selected (dialogue not connected)":L"  /  Opening not connected")+
        L"  /  Tile "+std::to_wstring(world->x())+L", "+std::to_wstring(world->y());
    g.DrawString(status.c_str(),-1,&body,Gdiplus::PointF(20,638),&white);
    g.DrawString(exploring?L"Arrows / WASD: pan     P: pause     R: reset     Esc: close":
        world->hasNpc()?L"Arrows / WASD: walk   Space: interact   H: show / hide NPC   P: pause   R: reset   Esc: close":
        L"Arrows / WASD: walk     P: pause     R: reset     Esc: close",-1,&body,Gdiplus::PointF(20,671),&muted);
}
LRESULT CALLBACK proc(HWND window,UINT message,WPARAM wp,LPARAM lp) {
    try {
        if(message==WM_PAINT) {seraph::paintPreview(window,buffer,draw);return 0;}
        if(message==WM_ERASEBKGND) return 1;
        if(message==WM_SIZE) {InvalidateRect(window,nullptr,FALSE);return 0;}
        if(message==WM_GETMINMAXINFO) {seraph::minimumPreviewTrack(window,*reinterpret_cast<MINMAXINFO*>(lp),display.debug?height:576);return 0;}
        if(message==WM_DPICHANGED) {seraph::resizePreviewForDpi(window,*reinterpret_cast<RECT*>(lp));return 0;}
        if(message==WM_KILLFOCUS) {keys.fill(false);return 0;}
        if(message==WM_KEYUP) {if(wp<keys.size()) keys[wp]=false;return 0;}
        if(message==WM_KEYDOWN) {
            if(!(lp&(1LL<<30)) && display.key(window,wp)){keys.fill(false);return 0;}
            if(wp==VK_ESCAPE) {DestroyWindow(window);return 0;}
            if(wp<keys.size()) keys[wp]=true;
            if(!(lp&(1LL<<30))) {
                if(wp=='P') paused=!paused;
                if(wp=='R') {world->reset();problem.clear();refresh();}
                if(wp==VK_SPACE && !paused && problem.empty()) {world->interact();refresh();}
                if(wp=='H' && problem.empty()) {world->toggleNpc();refresh();}
            }
            InvalidateRect(window,nullptr,FALSE);return 0;
        }
        if(message==WM_TIMER && wp==1) {
            if(!paused && problem.empty()) {world->tickKeys(heldKeys());refresh();InvalidateRect(window,nullptr,FALSE);}
            return 0;
        }
        if(message==WM_DESTROY) {buffer.reset();PostQuitMessage(0);return 0;}
    } catch(const std::exception& e) {
        const std::string error=e.what();problem.assign(error.begin(),error.end());paused=true;
        std::cerr<<error<<'\n';
        if(message!=WM_PAINT) InvalidateRect(window,nullptr,FALSE);
        return 0;
    }
    return DefWindowProcW(window,message,wp,lp);
}
void save(Gdiplus::Bitmap& bitmap,const std::filesystem::path& path) {
    UINT n=0,size=0;Gdiplus::GetImageEncodersSize(&n,&size);
    std::vector<std::uint8_t> data(size);auto codecs=reinterpret_cast<Gdiplus::ImageCodecInfo*>(data.data());
    Gdiplus::GetImageEncoders(n,size,codecs);
    for(UINT i=0;i<n;++i) if(wcscmp(codecs[i].MimeType,L"image/png")==0) {
        if(bitmap.Save(path.c_str(),&codecs[i].Clsid,nullptr)!=Gdiplus::Ok) throw std::runtime_error("Cannot save field snapshot");
        return;
    }
    throw std::runtime_error("PNG encoder unavailable");
}
void snapshot(const std::filesystem::path& path) {
    Gdiplus::Bitmap bitmap(width,height,PixelFormat32bppARGB);Gdiplus::Graphics g(&bitmap);
    auto dc=g.GetHDC();
    try {seraph::PreviewBuffer b;b.present(dc,width,height,draw);} catch(...) {g.ReleaseHDC(dc);throw;}
    g.ReleaseHDC(dc);save(bitmap,path);
}
void listMaps(const std::filesystem::path& assets) {
    const std::regex indexName(R"(mpkh([0-9]+)\.dat)");
    for(const auto& file:std::filesystem::directory_iterator(assets)) {
        std::smatch match;
        const auto filename=file.path().filename().string();
        if(!file.is_regular_file() || !std::regex_match(filename,match,indexName)) continue;
        const auto group=match[1].str();
        for(const auto& entry:seraph::mapPackIndex(seraph::Bytes::load(file.path()))) {
            const auto pack=assets/("mpk"+group+"_"+std::to_string(entry.pack)+".dat");
            std::error_code ec;
            const auto size=std::filesystem::file_size(pack,ec);
            if(!ec && entry.size && entry.offset<=size && entry.size<=size-entry.offset)
                std::cout<<group<<':'<<entry.pack<<':'<<entry.mapId<<'\n';
        }
    }
}
}
int wmain(int argc,wchar_t** argv) {
    if(argc==3 && std::wstring(argv[2])==L"--list-maps") {
        try {listMaps(argv[1]);return 0;}
        catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
    }
    if(argc<2 || argc%2!=0) {
        std::cout<<"Usage: ffseraph_walk <assets> [--map GROUP:PACK:ID] [--spawn X,Y] [--explore yes] [--tileset-overlay DIR] [--npc on] [--interact yes] [--snapshot preview.png] [--scene scene.png] [--route UDLR] [--tick N]\n"
                 <<"       ffseraph_walk <assets> --list-maps\n";
        return argc==1?0:1;
    }
    ULONG_PTR token=0;Gdiplus::GdiplusStartupInput startup;
    if(Gdiplus::GdiplusStartup(&token,&startup,nullptr)!=Gdiplus::Ok) return 1;
    int result=0;
    try {
        std::optional<std::filesystem::path> output,raw;
        std::optional<std::wstring> route;std::optional<int> ticks;
        seraph::FieldWalkLocation location;
        bool npc=false,interact=false;
        for(int i=2;i<argc;i+=2) {
            std::wstring option=argv[i],value=argv[i+1];
            if(option==L"--snapshot" && !output) output=value;
            else if(option==L"--npc" && value==L"on" && !npc) npc=true;
            else if(option==L"--interact" && value==L"yes" && !interact) interact=true;
            else if(option==L"--explore" && value==L"yes" && !location.explore) location.explore=true;
            else if(option==L"--tileset-overlay" && !location.tilesetOverlay) location.tilesetOverlay=value;
            else if(option==L"--scene" && !raw) raw=value;
            else if(option==L"--map" && !location.pack) {
                std::wistringstream input(value);
                int group=0,pack=0,id=0;
                wchar_t first=0,second=0;
                if(!(input>>group>>first>>pack>>second>>id) || first!=L':' || second!=L':' ||
                    input.peek()!=std::char_traits<wchar_t>::eof() || group<0 || pack<0)
                    throw std::runtime_error("Map must be GROUP:PACK:ID with nonnegative group and pack");
                location.group=unsigned(group);location.pack=unsigned(pack);location.map=id;
            } else if(option==L"--spawn" && !location.spawn) {
                std::wistringstream input(value);
                int x=0,y=0;
                wchar_t comma=0;
                if(!(input>>x>>comma>>y) || comma!=L',' || input.peek()!=std::char_traits<wchar_t>::eof() || x<0 || y<0)
                    throw std::runtime_error("Spawn must be a nonnegative X,Y tile coordinate");
                location.spawn=std::array<int,2>{x,y};
            } else if(option==L"--route" && !route) {
                if(value.size()>10000 || value.find_first_not_of(L"UDLR")!=std::wstring::npos) throw std::runtime_error("Route must contain only U, D, L and R");
                route=value;
            } else if(option==L"--tick" && !ticks) {
                std::size_t used=0;const auto n=std::stoll(value,&used);
                if(used!=value.size() || n<0 || n>100000) throw std::runtime_error("Tick must be between 0 and 100000");
                ticks=int(n);
            } else throw std::runtime_error("Unknown/duplicate field preview option");
        }
        if(interact && !npc) throw std::runtime_error("Interaction requires --npc on");
        const std::filesystem::path assets(argv[1]);
        world=std::make_unique<seraph::FieldWalkPreview>(assets,npc,location);
        mapLabel=L"Map "+std::to_wstring(location.map);
        exploring=location.explore;
        if(route) for(auto c:*route) {
            const unsigned d=c==L'U'?0:c==L'D'?1:c==L'L'?2:3;
            for(int t=0;t<world->duration();++t) world->tick(d);
        }
        for(int i=0;i<ticks.value_or(0);++i) world->tick();
        if(interact) {world->interact();world->tick();}
        refresh();
        std::cout<<"Field inspection fixture: map"<<location.map<<(exploring?", camera, tile=":", Sol, tile=")<<world->x()<<','<<world->y()<<", pixel="<<world->pixelX()<<','<<world->pixelY()
            <<", tick="<<world->clock()<<", sequence="<<world->sequence()<<", completed_steps="<<world->steps()<<", duration="<<world->duration()<<'\n';
        if(npc) std::cout<<"Explicit NPC fixture: event2, visible="<<world->npcVisible()<<", talk_event="<<world->talkEvent()<<"; retail dialogue/story not executed\n";
        if(raw) save(*scene,*raw);
        if(output) snapshot(*output);
        if(!raw && !output) {
            auto instance=GetModuleHandleW(nullptr);WNDCLASSW cls{};
            cls.lpfnWndProc=proc;cls.hInstance=instance;cls.lpszClassName=L"FFSeraphWalk";cls.hCursor=LoadCursor(nullptr,IDC_ARROW);
            if(!RegisterClassW(&cls)) throw std::runtime_error("Window registration failed");
            RECT rect{0,0,width,height};AdjustWindowRect(&rect,WS_OVERLAPPEDWINDOW,FALSE);
            const auto source=location.tilesetOverlay ? location.tilesetOverlay->filename() : assets.filename();
            const auto title=location.pack ? L"FFSeraph - "+mapLabel+L" - "+source.wstring()
                                           : L"FFSeraph - Field walking preview";
            auto window=CreateWindowW(cls.lpszClassName,title.c_str(),WS_OVERLAPPEDWINDOW,
                CW_USEDEFAULT,CW_USEDEFAULT,rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,instance,nullptr);
            if(!window) throw std::runtime_error("Window creation failed");
            if(!SetTimer(window,1,33,nullptr)) {DestroyWindow(window);throw std::runtime_error("Field timer creation failed");}
            display.interactive();ShowWindow(window,SW_SHOW);display.applyFullscreen(window);UpdateWindow(window);
            MSG message;BOOL status;
            while((status=GetMessageW(&message,nullptr,0,0))>0) {TranslateMessage(&message);DispatchMessageW(&message);}
            if(status<0) throw std::runtime_error("Field message loop failed");
        }
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';result=1;}
    scene.reset();world.reset();Gdiplus::GdiplusShutdown(token);return result;
}

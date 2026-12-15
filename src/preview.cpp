#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#include "seraph.h"
#include "preview_buffer.h"
#include "preview_scale.h"
#include "preview_display.h"
#include <iostream>
#include <memory>
#include <algorithm>
#include <limits>

namespace {
constexpr int width=960,height=704;
std::unique_ptr<Gdiplus::Bitmap> background;
std::unique_ptr<Gdiplus::Bitmap> actor;
seraph::BattleAnimation animation;
unsigned selectedSequence=0;
unsigned restingSequence=0;
std::array<int,2> enemyAnchor{};
std::int32_t tick=0;
bool paused=false;
seraph::PreviewBuffer windowBuffer;
seraph::PreviewDisplay display;
void advance() { if(tick<std::numeric_limits<std::int32_t>::max()) ++tick; else paused=true; }
bool drawable(const seraph::SpriteRect& f) {
    return f.texture==0 && f.width && f.height && std::uint64_t(f.x)+f.width<=actor->GetWidth()
        && std::uint64_t(f.y)+f.height<=actor->GetHeight();
}
std::wstring facts;
void draw(HDC dc,int w,int h) {
    Gdiplus::Graphics g(dc);
    g.Clear(Gdiplus::Color(255,0,0,0));
    if(w<=0 || h<=0) return;
    float scale=std::min(float(w)/width,float(h)/height);
    g.TranslateTransform((w-width*scale)/2,(h-height*scale)/2);
    g.ScaleTransform(scale,scale);
    auto sceneState=g.Save();
    seraph::integerPreviewTransform(g,display.viewport(w,h,height));
    const auto bg=seraph::battleBackgroundRect(int(background->GetWidth()),int(background->GetHeight()));
    g.DrawImage(background.get(),Gdiplus::Rect(bg[0],bg[1],bg[2],bg[3]),0,0,
        int(background->GetWidth()),int(background->GetHeight()),Gdiplus::UnitPixel);
    const auto& sequence=animation.sequences[selectedSequence];
    auto keyIndex=seraph::animationKeyAt(sequence,tick);
    const auto& key=sequence.keys[keyIndex];
    bool supported=true;
    for(const auto& part:key.parts) {
        if(part.sprite<0 || std::size_t(part.sprite)>=animation.frames.size()) continue; // Original skips invalid sprite IDs.
        const auto& frame=animation.frames[part.sprite];
        if(!drawable(frame) || part.rotation!=0 || part.color!=0xffffffffU || part.flip<0 || part.flip>3) {
            supported=false; continue;
        }
        int x=enemyAnchor[0]+part.x,y=enemyAnchor[1]+part.y,w=int(frame.width),h=int(frame.height);
        int left=x,right=x+w,top=y,bottom=y+h;
        if(part.flip&1) std::swap(left,right);
        if(part.flip&2) std::swap(top,bottom);
        Gdiplus::Point points[3]={{left,top},{right,top},{left,bottom}};
        g.DrawImage(actor.get(),points,3,int(frame.x),int(frame.y),int(frame.width),int(frame.height),Gdiplus::UnitPixel);
    }
    g.Restore(sceneState);
    if(!display.debug)return;
    Gdiplus::SolidBrush white(Gdiplus::Color(255,234,240,248));
    Gdiplus::SolidBrush muted(Gdiplus::Color(255,157,181,201));
    Gdiplus::Font title(L"Segoe UI",18,Gdiplus::FontStyleBold,Gdiplus::UnitPixel);
    Gdiplus::Font body(L"Segoe UI",16,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
    g.DrawString(L"FFSERAPH  /  Native scene preview",-1,&title,Gdiplus::PointF(20,13),&white);
    g.DrawString(facts.c_str(),-1,&body,Gdiplus::PointF(20,638),&white);
    std::wstring controls=L"Sequence "+std::to_wstring(selectedSequence)+L"  Key "+std::to_wstring(keyIndex)+
        L"  Tick "+std::to_wstring(tick)+(paused ? L"  Paused" : L"  Playing")+
        L"  |  Arrows: sequence  Space: pause  N: step  R: rest  Esc: close";
    if(!supported) controls=L"BLOCKED: sprite bounds or unsupported part transform  |  Arrows: sequence  Esc: close";
    g.DrawString(controls.c_str(),-1,&body,
                 Gdiplus::PointF(20,670),&muted);
}
LRESULT CALLBACK windowProc(HWND window,UINT message,WPARAM wp,LPARAM lp) {
    if(message==WM_PAINT) {
        try {seraph::paintPreview(window,windowBuffer,draw);}
        catch(const std::exception& e) {paused=true;std::cerr<<"Preview repaint failed: "<<e.what()<<'\n';}
        return 0;
    }
    if(message==WM_SIZE) { InvalidateRect(window,nullptr,FALSE); return 0; }
    if(message==WM_GETMINMAXINFO) {seraph::minimumPreviewTrack(window,*reinterpret_cast<MINMAXINFO*>(lp),display.debug?height:576);return 0;}
    if(message==WM_DPICHANGED) {seraph::resizePreviewForDpi(window,*reinterpret_cast<RECT*>(lp));return 0;}
    if(message==WM_ERASEBKGND) return 1;
    if(message==WM_KEYDOWN && !(lp&(1LL<<30)) && display.key(window,wp))return 0;
    if(message==WM_TIMER && wp==1) { if(!paused) { advance(); InvalidateRect(window,nullptr,FALSE); } return 0; }
    if(message==WM_KEYDOWN && wp==VK_ESCAPE) { DestroyWindow(window); return 0; }
    if(message==WM_KEYDOWN && (wp==VK_LEFT || wp==VK_RIGHT)) {
        selectedSequence=unsigned((selectedSequence+animation.sequences.size()+(wp==VK_RIGHT ? 1 : -1))%animation.sequences.size());
        tick=0;
        InvalidateRect(window,nullptr,FALSE); return 0;
    }
    if(message==WM_KEYDOWN && (wp==VK_SPACE || wp=='N')) {
        if(wp==VK_SPACE) paused=!paused;
        else { paused=true; advance(); }
        InvalidateRect(window,nullptr,FALSE); return 0;
    }
    if(message==WM_KEYDOWN && wp=='R') {
        selectedSequence=restingSequence; tick=0; InvalidateRect(window,nullptr,FALSE); return 0;
    }
    if(message==WM_DESTROY) { windowBuffer.reset();PostQuitMessage(0); return 0; }
    return DefWindowProcW(window,message,wp,lp);
}
void snapshot(const std::filesystem::path& path) {
    Gdiplus::Bitmap frame(width,height,PixelFormat32bppARGB);
    Gdiplus::Graphics graphics(&frame);
    HDC dc=graphics.GetHDC();
    try {seraph::PreviewBuffer buffer;buffer.present(dc,width,height,draw);}
    catch(...) {graphics.ReleaseHDC(dc);throw;}
    graphics.ReleaseHDC(dc);
    UINT count=0,size=0; Gdiplus::GetImageEncodersSize(&count,&size);
    std::vector<std::uint8_t> storage(size);
    auto codecs=reinterpret_cast<Gdiplus::ImageCodecInfo*>(storage.data());
    Gdiplus::GetImageEncoders(count,size,codecs);
    for(UINT i=0;i<count;++i) if(wcscmp(codecs[i].MimeType,L"image/png")==0) {
        if(frame.Save(path.c_str(),&codecs[i].Clsid,nullptr)!=Gdiplus::Ok) throw std::runtime_error("Could not save preview PNG");
        return;
    }
    throw std::runtime_error("PNG encoder unavailable");
}
}
int wmain(int argc,wchar_t** argv) {
    if(argc<2 || argc%2!=0) {
        std::cout << "Usage: ffseraph_preview <asset-directory> [--snapshot output.png] [--tick N] [--sequence N]\n"; return argc==1 ? 0 : 1;
    }
    Gdiplus::GdiplusStartupInput input; ULONG_PTR token=0;
    if(Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok) return 1;
    int result=0;
    try {
        std::optional<std::filesystem::path> snapshotPath;
        bool gotTick=false,gotSequence=false;
        // Explicit neutral enemy state: startup scripts and combat status are not executed here.
        restingSequence=unsigned(seraph::enemyWaitAppearance({})->sequence);
        selectedSequence=restingSequence;
        for(int i=2;i<argc;i+=2) {
            std::wstring option=argv[i],value=argv[i+1];
            if(option==L"--snapshot" && !snapshotPath) { snapshotPath=value; continue; }
            if((option!=L"--tick" || gotTick) && (option!=L"--sequence" || gotSequence))
                throw std::runtime_error("Unknown or duplicate preview option");
            std::size_t used=0; auto n=std::stoll(value,&used);
            if(used!=value.size() || n<0 || n>std::numeric_limits<std::int32_t>::max()) throw std::runtime_error("Invalid preview number");
            if(option==L"--tick") { tick=std::int32_t(n); gotTick=true; }
            else { selectedSequence=unsigned(n); gotSequence=true; }
        }
        auto root=std::filesystem::path(argv[1]);
        auto asset=root/L"btlbg0_0.png";
        background=std::make_unique<Gdiplus::Bitmap>(asset.c_str());
        if(background->GetLastStatus()!=Gdiplus::Ok) throw std::runtime_error("Cannot load btlbg0_0.png from asset directory");
        auto monsters=seraph::monsters(seraph::Bytes::load(root/L"boot_data.dat"));
        if(monsters.size()<=48 || !monsters[48]) throw std::runtime_error("Missing original enemy 48 data");
        const auto& enemy=*monsters[48];
        auto formation=seraph::formation(seraph::Bytes::load(root/L"form.bin"),0,150);
        if(formation.enemyIds!=std::vector<int>{48} || formation.enemyFlags!=std::vector<std::uint8_t>{0})
            throw seraph::Unsupported("Preview expects formation 150's single visible enemy 48");
        enemyAnchor=seraph::animatedEnemyBasePosition(formation.enemyPositions.at(0));
        if(enemy.modelId<512 || enemy.modelVariant<0 || enemy.modelSub<1)
            throw seraph::Unsupported("Preview expects recovered character-backed enemy model");
        auto name=L"fldchr"+std::to_wstring(enemy.modelId-512)+L"_"+std::to_wstring(enemy.modelVariant)+L".png";
        auto actorPath=root/name;
        if(!std::filesystem::exists(actorPath)) actorPath=root/(L"fldchr"+std::to_wstring(enemy.modelId-512)+L"_0.png");
        actor=std::make_unique<Gdiplus::Bitmap>(actorPath.c_str());
        if(actor->GetLastStatus()!=Gdiplus::Ok) throw std::runtime_error("Cannot load enemy character sheet");
        animation=seraph::battleAnimation(seraph::Bytes::load(root/L"btlanm_sp.dat"),0,unsigned(enemy.modelSub-1));
        if(animation.sequences.size()<=selectedSequence) throw std::runtime_error("Preview sequence missing");
        if(animation.imageSlots!=std::vector<unsigned>{0}) throw seraph::Unsupported("Preview requires a single externally bound sheet");
        facts=L"Formation 150 / Enemy 48    |    Original base: "+std::to_wstring(enemyAnchor[0])+L", "+std::to_wstring(enemyAnchor[1])+
              L"    |    Preview background / neutral state / ~30 ticks per second";
        if(snapshotPath) { paused=true; snapshot(*snapshotPath); }
        else {
            auto instance=GetModuleHandleW(nullptr);
            WNDCLASSW type{}; type.lpfnWndProc=windowProc; type.hInstance=instance;
            type.lpszClassName=L"FFSeraphPreview"; type.hCursor=LoadCursor(nullptr,IDC_ARROW);
            if(!RegisterClassW(&type)) throw std::runtime_error("Window registration failed");
            RECT rect{0,0,width,height}; AdjustWindowRect(&rect,WS_OVERLAPPEDWINDOW,FALSE);
            auto window=CreateWindowW(type.lpszClassName,L"FFSeraph - Native scene preview",WS_OVERLAPPEDWINDOW,
                CW_USEDEFAULT,CW_USEDEFAULT,rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,instance,nullptr);
            if(!window) throw std::runtime_error("Window creation failed");
            if(!SetTimer(window,1,33,nullptr)) { DestroyWindow(window); throw std::runtime_error("Preview timer creation failed"); }
            display.interactive();ShowWindow(window,SW_SHOW);display.applyFullscreen(window);UpdateWindow(window);
            MSG message; BOOL status;
            while((status=GetMessageW(&message,nullptr,0,0))>0) { TranslateMessage(&message); DispatchMessageW(&message); }
            if(status<0) throw std::runtime_error("Window message loop failed");
        }
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; result=1; }
    actor.reset(); background.reset(); Gdiplus::GdiplusShutdown(token); return result;
}

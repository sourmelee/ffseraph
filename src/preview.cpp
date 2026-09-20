#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#include "seraph.h"
#include <iostream>
#include <memory>
#include <algorithm>
#include <limits>

namespace {
constexpr int width=960,height=704;
std::unique_ptr<Gdiplus::Bitmap> background;
std::unique_ptr<Gdiplus::Bitmap> actor;
seraph::BattleAnimation animation;
unsigned selectedSequence=13;
std::int32_t tick=0;
bool paused=false;
void advance() { if(tick<std::numeric_limits<std::int32_t>::max()) ++tick; else paused=true; }
bool drawable(const seraph::SpriteRect& f) {
    return f.texture==0 && f.width && f.height && std::uint64_t(f.x)+f.width<=actor->GetWidth()
        && std::uint64_t(f.y)+f.height<=actor->GetHeight();
}
std::wstring facts;
void draw(HDC dc,int w,int h) {
    Gdiplus::Graphics g(dc);
    g.Clear(Gdiplus::Color(255,12,18,27));
    if(w<=0 || h<=0) return;
    float scale=std::min(float(w)/width,float(h)/height);
    g.TranslateTransform((w-width*scale)/2,(h-height*scale)/2);
    g.ScaleTransform(scale,scale);
    g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    // Asset preview framing, not the recovered BattleDraw camera or geometry.
    float imageScale=std::min(float(width)/background->GetWidth(),576.0f/background->GetHeight());
    float imageWidth=background->GetWidth()*imageScale,imageHeight=background->GetHeight()*imageScale;
    g.DrawImage(background.get(),Gdiplus::RectF((width-imageWidth)/2,48+(576-imageHeight)/2,imageWidth,imageHeight));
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
        // Recovered local part offsets and DrawImageEx flips; global placement/scale remain provisional.
        int x=360+part.x*3,y=390+part.y*3,w=int(frame.width)*3,h=int(frame.height)*3;
        int left=x,right=x+w,top=y,bottom=y+h;
        if(part.flip&1) std::swap(left,right);
        if(part.flip&2) std::swap(top,bottom);
        Gdiplus::Point points[3]={{left,top},{right,top},{left,bottom}};
        g.DrawImage(actor.get(),points,3,int(frame.x),int(frame.y),int(frame.width),int(frame.height),Gdiplus::UnitPixel);
    }
    Gdiplus::SolidBrush white(Gdiplus::Color(255,234,240,248));
    Gdiplus::SolidBrush muted(Gdiplus::Color(255,157,181,201));
    Gdiplus::Font title(L"Segoe UI",18,Gdiplus::FontStyleBold,Gdiplus::UnitPixel);
    Gdiplus::Font body(L"Segoe UI",16,Gdiplus::FontStyleRegular,Gdiplus::UnitPixel);
    g.DrawString(L"FFSERAPH  /  Native scene preview",-1,&title,Gdiplus::PointF(20,13),&white);
    g.DrawString(facts.c_str(),-1,&body,Gdiplus::PointF(20,638),&white);
    std::wstring controls=L"Sequence "+std::to_wstring(selectedSequence)+L"  Key "+std::to_wstring(keyIndex)+
        L"  Tick "+std::to_wstring(tick)+(paused ? L"  Paused" : L"  Playing")+
        L"  |  Arrows: sequence  Space: pause  N: step  Esc: close";
    if(!supported) controls=L"BLOCKED: sprite bounds or unsupported part transform  |  Arrows: sequence  Esc: close";
    g.DrawString(controls.c_str(),-1,&body,
                 Gdiplus::PointF(20,670),&muted);
}
LRESULT CALLBACK windowProc(HWND window,UINT message,WPARAM wp,LPARAM lp) {
    if(message==WM_PAINT) {
        PAINTSTRUCT paint; HDC dc=BeginPaint(window,&paint);
        RECT area; GetClientRect(window,&area); draw(dc,area.right,area.bottom);
        EndPaint(window,&paint); return 0;
    }
    if(message==WM_SIZE) { InvalidateRect(window,nullptr,FALSE); return 0; }
    if(message==WM_ERASEBKGND) return 1;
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
    if(message==WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(window,message,wp,lp);
}
void snapshot(const std::filesystem::path& path) {
    Gdiplus::Bitmap frame(width,height,PixelFormat32bppARGB);
    Gdiplus::Graphics graphics(&frame);
    HDC dc=graphics.GetHDC(); draw(dc,width,height); graphics.ReleaseHDC(dc);
    UINT count=0,size=0; Gdiplus::GetImageEncodersSize(&count,&size);
    std::vector<std::uint8_t> storage(size);
    auto codecs=reinterpret_cast<Gdiplus::ImageCodecInfo*>(storage.data());
    Gdiplus::GetImageEncoders(count,size,codecs);
    for(UINT i=0;i<count;++i) if(wcscmp(codecs[i].MimeType,L"image/png")==0) {
        if(frame.Save(path.c_str(),&codecs[i].Clsid)!=Gdiplus::Ok) throw std::runtime_error("Could not save preview PNG");
        return;
    }
    throw std::runtime_error("PNG encoder unavailable");
}
}
int wmain(int argc,wchar_t** argv) {
    if(argc!=2 && !((argc==4 || (argc==6 && std::wstring(argv[4])==L"--tick")) && std::wstring(argv[2])==L"--snapshot")) {
        std::cout << "Usage: ffseraph_preview <asset-directory> [--snapshot output.png [--tick N]]\n"; return argc==1 ? 0 : 1;
    }
    Gdiplus::GdiplusStartupInput input; ULONG_PTR token=0;
    if(Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok) return 1;
    int result=0;
    try {
        if(argc==6) {
            std::wstring value=argv[5]; std::size_t used=0; auto n=std::stoll(value,&used);
            if(used!=value.size() || n<0 || n>std::numeric_limits<std::int32_t>::max()) throw std::runtime_error("Invalid snapshot tick");
            tick=std::int32_t(n);
        }
        auto root=std::filesystem::path(argv[1]);
        auto asset=root/L"btlbg0_0.png";
        background=std::make_unique<Gdiplus::Bitmap>(asset.c_str());
        if(background->GetLastStatus()!=Gdiplus::Ok) throw std::runtime_error("Cannot load btlbg0_0.png from asset directory");
        auto monsters=seraph::monsters(seraph::Bytes::load(root/L"boot_data.dat"));
        if(monsters.size()<=48 || !monsters[48]) throw std::runtime_error("Missing original enemy 48 data");
        const auto& enemy=*monsters[48];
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
        facts=L"Asset: btlbg0_0.png    |    Original enemy 48: HP "+std::to_wstring(monsters[48]->maxHp)+
              L" / MP "+std::to_wstring(monsters[48]->maxHp/8)+L"    |    Provisional speed (~30 ticks/s) and placement";
        if(argc>=4) { paused=true; snapshot(std::filesystem::path(argv[3])); }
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
            ShowWindow(window,SW_SHOW); UpdateWindow(window);
            MSG message; BOOL status;
            while((status=GetMessageW(&message,nullptr,0,0))>0) { TranslateMessage(&message); DispatchMessageW(&message); }
            if(status<0) throw std::runtime_error("Window message loop failed");
        }
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; result=1; }
    actor.reset(); background.reset(); Gdiplus::GdiplusShutdown(token); return result;
}

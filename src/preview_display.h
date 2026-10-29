#pragma once
#include "preview_scale.h"
#include <filesystem>
#include <fstream>
#include <string>
#include <stdexcept>

namespace seraph {
// Presentation preferences are independent of gameplay journals and save slots.
class PreviewDisplay {
public:
    bool expanded=false,debug=true,fullscreen=false;
    std::filesystem::path file;
    void load() {
        std::ifstream in(file);std::string magic,extra;int version=0,e=0,d=1,f=0;
        if(in>>magic>>version>>e>>d>>f && !(in>>extra) && magic=="FFSERAPH_DISPLAY" && version==1 &&
           (e==0||e==1) && (d==0||d==1) && (f==0||f==1)){expanded=e!=0;debug=d!=0;fullscreen=f!=0;}
    }
    void interactive() {
        wchar_t executable[32768];const auto n=GetModuleFileNameW(nullptr,executable,32768);
        if(n && n<32768){file=std::filesystem::path(executable).parent_path()/"preview-display.cfg";load();}
    }
    void save() const {
        if(file.empty())return;
        auto temporary=file;temporary+=L".tmp-"+std::to_wstring(GetCurrentProcessId());
        {std::ofstream out(temporary,std::ios::trunc);out<<"FFSERAPH_DISPLAY 1\n"<<expanded<<' '<<debug<<' '<<fullscreen<<'\n';
         out.close();if(!out)throw std::runtime_error("Display preferences could not be saved");}
        if(!MoveFileExW(temporary.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("Display preferences could not be replaced");
    }
    void applyFullscreen(HWND window) {
        if(fullscreen==applied_)return;
        if(fullscreen){
            placement_.length=sizeof(placement_);GetWindowPlacement(window,&placement_);
            visible_=IsWindowVisible(window)!=FALSE;
            style_=GetWindowLongPtrW(window,GWL_STYLE);
            MONITORINFO monitor{sizeof(monitor)};GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&monitor);
            SetWindowLongPtrW(window,GWL_STYLE,style_&~WS_OVERLAPPEDWINDOW);
            applied_=true;
            SetWindowPos(window,nullptr,monitor.rcMonitor.left,monitor.rcMonitor.top,
                monitor.rcMonitor.right-monitor.rcMonitor.left,monitor.rcMonitor.bottom-monitor.rcMonitor.top,
                SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);
        }else{
            applied_=false;SetWindowLongPtrW(window,GWL_STYLE,style_);SetWindowPlacement(window,&placement_);
            SetWindowPos(window,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);
            if(!visible_)ShowWindow(window,SW_HIDE);
        }
    }
    bool key(HWND window,WPARAM key) {
        if(key==VK_F8)expanded=!expanded;
        else if(key==VK_F9)debug=!debug;
        else if(key==VK_F11){fullscreen=!fullscreen;applyFullscreen(window);}
        else return false;
        InvalidateRect(window,nullptr,FALSE);save();return true;
    }
    PreviewViewport viewport(int width,int height,int canvasHeight) const {
        if(debug && !expanded)return integerPreviewViewport(width,height,canvasHeight);
        int top=0,bottom=height;
        if(debug){
            const double ui=std::min(double(width)/960,double(height)/canvasHeight);
            const double origin=(height-canvasHeight*ui)/2;
            top=int(std::lround(origin+48*ui));bottom=int(std::lround(origin+624*ui));
        }
        const int h=std::max(0,bottom-top),scale=std::max(1,std::min(width/640,h/384));
        return {0,top,width,h,(width-640*scale)/2,top+(h-384*scale)/2,scale};
    }
private:
    bool applied_=false;
    bool visible_=false;
    LONG_PTR style_=0;
    WINDOWPLACEMENT placement_{};
};
struct ExpandedViewport {
    int x=0,y=0,width=640,height=384;
};
inline ExpandedViewport expandedPreviewArea(const PreviewViewport& v,bool expanded) {
    if(!expanded)return {};
    // Keep the standard viewport's integer scale and centred UI origin. A
    // residual strip smaller than one scaled pixel remains black.
    const int x=(v.left-v.x)/v.scale,y=(v.top-v.y)/v.scale;
    return {x,y,(v.left+v.width-v.x)/v.scale-x,(v.top+v.height-v.y)/v.scale-y};
}
inline void expandedPreviewTransform(Gdiplus::Graphics& g,const PreviewViewport& v) {
    g.ResetTransform();g.SetClip(Gdiplus::Rect(v.left,v.top,v.width,v.height));
    g.TranslateTransform(float(v.x),float(v.y));g.ScaleTransform(float(v.scale),float(v.scale));
    g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
}
}

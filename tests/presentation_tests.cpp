// Portable presentation-geometry contracts (no Windows, no game data).
// Battle integer-cover/fit/manual/fractional zoom, aspect viewports, field
// expansion areas, independent UI spaces, anchoring, inverse input mapping,
// effect regions and the preview-display.cfg v1 -> v2 migration.
#include "presentation.h"
#include "presentation_compose.h"
#include "menu_canvas.h"
#include <cstdio>
#include <iostream>
#include <string>

namespace {
int checks=0,failures=0;
void check(bool ok,const std::string& label) {++checks;if(!ok)++failures;std::cout<<(ok?"PASS ":"FAIL ")<<label<<'\n';}
using namespace seraph;
PresentationSettings adaptive() {PresentationSettings s;return s;}
PixelRect full(int w,int h){return {0,0,w,h};}

void battleCover() {
    struct Case {int w,h,scale,cropX,cropY;};
    // cropX/cropY: physical pixels hidden on EACH side.
    const Case cases[]{{640,384,1,0,0},{1280,720,2,0,24},{1920,1080,3,0,36},{2560,1440,4,0,48},{3840,2160,6,0,72},{1280,960,3,320,96}};
    for(const auto& c:cases) {
        auto s=adaptive();s.battleZoom=BattleZoomMode::autoCover;
        const auto t=battleSceneTransform(full(c.w,c.h),s);
        const std::string at=std::to_string(c.w)+"x"+std::to_string(c.h);
        check(t.integer && t.integerScale==c.scale,"Auto Cover "+at+" uses integer "+std::to_string(c.scale)+"x");
        check(t.crop[0]==c.cropX && t.crop[2]==c.cropX && t.crop[1]==c.cropY && t.crop[3]==c.cropY,"Auto Cover "+at+" crops symmetrically");
        // Full coverage: the scaled frame contains the complete viewport.
        check(t.physicalX(0)<=0 && t.physicalY(0)<=0 && t.physicalX(640)>=c.w && t.physicalY(384)>=c.h,"Auto Cover "+at+" leaves no letterbox or pillarbox");
        check(t.logical==PixelRect{0,0,640,384},"Auto Cover "+at+" keeps the native 640x384 battle source");
    }
    // 1920x1080: scaled field 1920x1152, 36 rows cropped top and bottom.
    auto s=adaptive();const auto t=battleSceneTransform(full(1920,1080),s);
    check(t.originX==0 && t.originY==-36,"1920x1080 Auto Cover origin (0,-36)");
    const auto centre=t.toScene(960,540);
    check(centre[0]==320 && centre[1]==192,"Battle centre maps to the native centre (320,192)");
}
void battleFitManualFractional() {
    auto s=adaptive();s.battleZoom=BattleZoomMode::autoFit;
    const struct {int w,h,scale;} fit[]{{640,384,1},{1280,720,1},{1920,1080,2},{2560,1440,3},{3840,2160,5},{1280,960,2},{1919,1081,2},{639,383,1}};
    for(const auto& c:fit){const auto t=battleSceneTransform(full(c.w,c.h),s);const std::string at=std::to_string(c.w)+"x"+std::to_string(c.h);
        check(t.integerScale==c.scale,"Auto Fit "+at+" uses "+std::to_string(c.scale)+"x");
        if(c.w>=640&&c.h>=384)check(!t.cropped() && t.physicalX(0)>=0 && t.physicalY(0)>=0 && t.physicalX(640)<=c.w && t.physicalY(384)<=c.h,"Auto Fit "+at+" shows the complete battlefield");}
    {const auto t=battleSceneTransform(full(1920,1080),s);check(t.originX==320 && t.originY==156,"1920x1080 Auto Fit is centred with 320/156 borders");}
    s.battleZoom=BattleZoomMode::manual;
    for(int z=1;z<=5;++z){s.battleScale=z;const auto t=battleSceneTransform(full(1920,1080),s);
        check(t.integerScale==z && t.originX==(1920-640*z)/2.0 && t.originY==std::floor((1080-384*z)/2.0),"Manual "+std::to_string(z)+"x centred at 1920x1080");}
    s.battleScale=4;{const auto t=battleSceneTransform(full(1920,1080),s);
        check(t.crop[0]==320 && t.crop[2]==320 && t.crop[1]==228 && t.crop[3]==228,"Manual 4x at 1920x1080 crops 320 px sides and 228 px top/bottom");}
    s.battleScale=1;{const auto t=battleSceneTransform(full(1920,1080),s);check(!t.cropped(),"Manual 1x shows unused space instead of cropping");}
    s.battleZoom=BattleZoomMode::fractional;s.battleFraction=250;
    {const auto t=battleSceneTransform(full(1920,1080),s);check(!t.integer && t.scale==2.5 && t.originX==160 && t.originY==60,"Fractional 2.50x preserves aspect and centres");}
    s.battleFraction=300;{const auto t=battleSceneTransform(full(1920,1080),s);check(t.integer&&t.integerScale==3,"Fractional 3.00x is recognised as integer");}
}
void viewports() {
    auto s=adaptive();
    s.aspect=AspectPreset::standard4x3;check(presentationViewport(full(1920,1080),s)==PixelRect{240,0,1440,1080},"4:3 on 16:9 is a centred pillarboxed viewport");
    s.aspect=AspectPreset::wide16x9;check(presentationViewport(full(1280,960),s)==PixelRect{0,120,1280,720},"16:9 on 4:3 is a centred letterboxed viewport");
    s.aspect=AspectPreset::original5x3;check(presentationViewport(full(1920,1080),s)==PixelRect{60,0,1800,1080},"Original 5:3 on 16:9");
    check(presentationViewport(full(640,384),s)==PixelRect{0,0,640,384},"Original 5:3 at native size is the whole client");
    s.aspect=AspectPreset::automatic;check(presentationViewport(full(1234,567),s)==PixelRect{0,0,1234,567},"Auto follows the window");
    s.aspect=AspectPreset::custom;s.aspectWidth=21;s.aspectHeight=9;check(presentationViewport(full(1920,1080),s)==PixelRect{0,129,1920,822},"Custom 21:9");
    // Viewport is independent of scene/UI settings.
    auto t=s;t.battleZoom=BattleZoomMode::manual;t.battleScale=7;t.uiScalePercent=200;t.fieldZoom=FieldZoomMode::manual;
    check(presentationViewport(full(1920,1080),s)==presentationViewport(full(1920,1080),t),"Viewport ignores zoom and UI scale");
    // 4:3 battle on 16:9 monitor: cover fills the 4:3 viewport, never the pillarbox.
    s.aspect=AspectPreset::standard4x3;const auto l=computePresentationLayout(full(1920,1080),s,true);
    check(l.battle.clip==PixelRect{240,0,1440,1080} && l.effects==l.viewport,"4:3 battle and effects are confined to the 4:3 viewport");
    check(l.battle.integerScale==3,"4:3 1440x1080 viewport Auto Cover 3x");
    check(presentationRegion(960,736,true)==PixelRect{0,48,960,576},"Debug chrome game region (0,48,960,576)");
    check(presentationRegion(1920,1080,false)==PixelRect{0,0,1920,1080},"Hidden panels use the complete client");
}
void field() {
    auto s=adaptive();
    // 16:9 expansion reveals horizontal scenery; 1920x1080 at auto 2x.
    {const auto t=fieldSceneTransform(full(1920,1080),s,true);
     check(t.integerScale==2 && t.logical==PixelRect{-160,-78,960,540},"16:9 1920x1080 Expanded View renders 960x540 genuine logical pixels around the frame");
     check(t.originX==320 && t.originY==156,"Original frame stays centred at 2x");}
    // 4:3 expansion reveals vertical scenery.
    {const auto t=fieldSceneTransform(full(1280,960),s,true);
     check(t.integerScale==2 && t.logical==PixelRect{0,-48,640,480},"4:3 1280x960 expands vertically (640x480)");}
    {const auto t=fieldSceneTransform(full(1920,1080),s,false);
     check(t.logical==PixelRect{0,0,640,384} && t.clip==PixelRect{320,156,1280,768},"Without Expanded View only the original frame is drawn");}
    s.fieldZoom=FieldZoomMode::manual;s.fieldScale=4;
    {const auto t=fieldSceneTransform(full(1920,1080),s,true);
     check(t.logical==PixelRect{80,57,480,270},"Zooming in shrinks the logical field area (4x: 480x270)");}
    s.fieldScale=1;{const auto t=fieldSceneTransform(full(1920,1080),s,true);
     check(t.logical==PixelRect{-640,-348,1920,1080},"Zooming out reveals more genuine scenery (1x: 1920x1080)");}
    s.fieldScale=3;{const auto t=fieldSceneTransform(full(1919,1081),s,true);
     check(t.physicalX(t.logical.x)<=0 && t.physicalX(t.logical.right())>=1919 && t.physicalY(t.logical.y)<=0 && t.physicalY(t.logical.bottom())>=1081,
        "Odd sizes render partial edge pixels instead of black strips");}
    s.fieldZoom=FieldZoomMode::fractional;s.fieldFraction=150;
    {const auto t=fieldSceneTransform(full(1920,1080),s,true);check(!t.integer && t.physicalX(t.logical.x)<=0 && t.physicalX(t.logical.right())>=1920,"Fractional field zoom covers the viewport");}
    // Field zoom independent of battle zoom.
    auto a=adaptive(),b=adaptive();b.battleZoom=BattleZoomMode::manual;b.battleScale=6;b.uiScalePercent=50;
    const auto fa=fieldSceneTransform(full(1920,1080),a,true),fb=fieldSceneTransform(full(1920,1080),b,true);
    check(fa.logical==fb.logical && fa.scale==fb.scale,"Field transform ignores battle zoom and UI scale");
}
void ui() {
    auto s=adaptive();
    const auto o=uiSpace(full(1920,1080),s,UiFamily::overlay);
    check(o.integer && o.integerScale==2 && o.width==960 && o.height==540,"1920x1080 100% UI: 2x, 960x540 canvas");
    // UI independent of battle zoom.
    for(int z=1;z<=6;++z){auto t=s;t.battleZoom=BattleZoomMode::manual;t.battleScale=z;
        const auto u=uiSpace(full(1920,1080),t,UiFamily::overlay);check(u.scale==o.scale && u.width==o.width,"UI unchanged by battle zoom "+std::to_string(z)+"x");}
    // Battle zoom independent of UI scale.
    for(int p:{50,75,100,150,200}){auto t=s;t.uiScalePercent=p;
        const auto b=battleSceneTransform(full(1920,1080),t);check(b.integerScale==3,"Battle Auto Cover unchanged by UI "+std::to_string(p)+"%");}
    s.uiScalePercent=150;
    {const auto ov=uiSpace(full(1920,1080),s,UiFamily::overlay),pa=uiSpace(full(1920,1080),s,UiFamily::panel);
     check(ov.integerScale==3 && ov.width==640 && ov.height==360,"150% overlays enlarge to 3x at 1080p");
     check(pa.integerScale==2 && pa.width>=640 && pa.height>=384,"Panels clamp so the complete 640x384 menu stays visible");}
    s.uiScalePercent=50;check(uiSpace(full(1920,1080),s,UiFamily::overlay).integerScale==1,"50% UI at 1080p is 1x");
    s.uiScalePercent=125;s.uiFractional=true;
    {const auto u=uiSpace(full(1920,1080),s,UiFamily::overlay);check(!u.integer && u.scale==2.5 && u.width==768 && u.height==432,"Explicit fractional UI 2.5x");}
    // Anchors.
    s=adaptive();const auto u=uiSpace(full(1920,1080),s,UiFamily::overlay);
    check(u.offset(UiAnchor::bottomRight)==std::array<int,2>{320,156} && u.offset(UiAnchor::topLeft)==std::array<int,2>{0,0} && u.offset(UiAnchor::center)==std::array<int,2>{160,78},"Anchors place the 640x384 design block at edges/centre");
    check(u.band(UiAnchor::top,0,32)==PixelRect{-160,0,960,32},"Full-width bands span the complete canvas");
    s.safeMargin=16;const auto m=uiSpace(full(1920,1080),s,UiFamily::overlay);
    check(m.offset(UiAnchor::bottomRight)==std::array<int,2>{304,140} && m.offset(UiAnchor::topLeft)==std::array<int,2>{16,16},"Safe margins inset anchored groups");
    s.uiLayout=UiLayoutMode::original;s.safeMargin=0;const auto orig=uiSpace(full(1920,1080),s,UiFamily::overlay);
    check(orig.width==640 && orig.height==384 && orig.offset(UiAnchor::bottomRight)==std::array<int,2>{0,0} && orig.originX==320 && orig.originY==156,"Original UI layout is a centred fixed 640x384 block");
    // 4:3 UI.
    s=adaptive();const auto f=uiSpace(full(1280,960),s,UiFamily::panel);check(f.integerScale==2 && f.width==640 && f.height==480,"4:3 1280x960 UI canvas 640x480");
    const auto handheld=full(400,240);
    for(const auto& small:{reflowUiSpace(handheld),uiSpace(handheld,s,UiFamily::overlay)})
        check(!small.integer&&small.scale==0.625&&small.width==640&&small.height==384&&
            small.offset(UiAnchor::center)==std::array<int,2>{0,0},
            "400x240 save panels and battle overlays fit the design block");
    // Input: physical -> UI design coordinates and scene coordinates.
    const auto d=u.toDesign(1919,1079,UiAnchor::bottomRight);check(d[0]==639.5 && d[1]==383.5,"Mouse at the bottom-right pixel maps to the bottom-right design pixel");
    auto zoomed=adaptive();zoomed.battleZoom=BattleZoomMode::manual;zoomed.battleScale=4;
    const auto uz=uiSpace(full(1920,1080),zoomed,UiFamily::overlay);const auto dz=uz.toDesign(1919,1079,UiAnchor::bottomRight);
    check(dz==d,"Battle zoom does not affect UI hit testing");
    const auto b=battleSceneTransform(full(1920,1080),zoomed);const auto sc=b.toScene(960,540);check(sc[0]==320&&sc[1]==192,"Scene inverse of the viewport centre is the battle centre");
}
void menuPanels() {
    struct Screen {int width,height;const char* aspect;};
    const Screen screens[]{{1600,900,"16:9"},{1280,960,"4:3"},{1280,1024,"5:4"},
        {1600,960,"5:3"},{2520,1080,"21:9"},{640,384,"5:4"}};
    for(const auto& screen:screens){
        auto settings=adaptive();
        check(parseAspect(screen.aspect,settings),std::string("Select menu aspect ")+screen.aspect);
        const auto layout=computePresentationLayout(full(screen.width,screen.height),settings,false);
        const auto& panel=layout.panel;
        const auto offset=panel.offset(UiAnchor::center);
        const MenuCanvas menu{{0,0,640,384},menuPanelBounds(&panel)};
        const auto frame=menu.rect(0,0,640,384);
        const auto focus=menu.rect(375,88,260,54);
        const auto point=panel.toDesign(panel.originX+(menu.x(400)+offset[0])*panel.scale,
            panel.originY+(menu.y(100)+offset[1])*panel.scale,UiAnchor::center);
        const auto source=menu.toSource(point[0],point[1]);
        const auto label=std::to_string(screen.width)+"x"+std::to_string(screen.height);
        check(frame==panel.canvas(UiAnchor::center)&&frame.width*panel.scale>=layout.viewport.width-1&&
            frame.height*panel.scale>=layout.viewport.height-1,"Panel fills the viewport at "+label);
        check(focus.x<=point[0]&&point[0]<focus.right()&&focus.y<=point[1]&&point[1]<focus.bottom()&&
            std::abs(source[0]-400.0)<0.001&&std::abs(source[1]-100.0)<0.001,
            "The resized selection and inverse pointer map agree at "+label);
        check(menu.rect(0,0,375,336).right()==menu.rect(375,0,265,279).x,
            "Adjacent party panels share an edge at "+label);
    }
    auto settings=adaptive();
    settings.safeMargin=16;
    const auto panel=uiSpace(full(1600,900),settings,UiFamily::panel);
    const auto canvas=panel.canvas(UiAnchor::center);
    check(menuPanelBounds(&panel)==PixelRect{canvas.x+16,canvas.y+16,canvas.width-32,canvas.height-32},
        "The full-view menu honors the requested safety inset");
    settings.uiLayout=UiLayoutMode::original;
    const auto original=uiSpace(full(1600,900),settings,UiFamily::panel);
    check(menuPanelBounds(&original)==PixelRect{0,0,640,384},"Original keeps its fixed menu panel");
}
void visibility() {
    auto s=adaptive();s.battleZoom=BattleZoomMode::manual;s.battleScale=4;s.battleVisibilitySafe=true;
    // Party on the right (x 400..470) cropped at 4x centred 1920x1080 (visible scene x 80..560).
    const SceneBox party{400,180,470,260};
    const auto plain=battleSceneTransform(full(1920,1080),[&]{auto t=s;t.battleVisibilitySafe=false;return t;}());
    check(presentationCroppedBoxes(plain,{party})==0,"Centred 4x keeps x 400..470 visible");
    const SceneBox far{560,180,620,260};
    check(presentationCroppedBoxes(plain,{far})==1,"Cropped combatant is recognised");
    const auto safe=battleSceneTransform(full(1920,1080),s,far);
    check(presentationCroppedBoxes(safe,{far})==0 && safe.integerScale==4,"Visibility-safe pan keeps the focus visible at the same zoom");
    check(safe.physicalX(0)<=0 && safe.physicalX(640)>=1920,"Visibility-safe pan never exposes area outside the battlefield");
    s.battleScale=2;
    auto classic=computePresentationLayout(full(1280,720),s,false);
    applyClassicBattleLayout(classic,s,SceneBox{100,30,530,269});
    // Owner polish (16 December): the crop comes off the top first, so the
    // windows cover the original bottom rows and the lowest fighter stays clear.
    check(classic.battle.integerScale==2&&classic.battle.crop==std::array<int,4>{0,48,0,0},"Classic 720p trims 24 logical pixels from the top");
    check(classic.overlay.scale==2&&classic.overlay.offset(UiAnchor::bottom)[1]==0,"Classic HUD keeps its original rows on the integer grid");
    {
        // A fighter whose feet reach y 290 squeezes the windows (bottom fixed).
        const auto hud=classicHudSpace(classic.overlay,SceneBox{100,30,530,290});
        const double bottom=hud.originY+384*hud.stretchY*hud.scale,top=hud.originY+275*hud.stretchY*hud.scale;
        check(hud.stretchY<1&&hud.stretchY>=0.8&&std::fabs(bottom-(classic.overlay.originY+384*classic.overlay.scale))<1e-6,
            "Classic HUD squeezes with its bottom edge fixed");
        check(top>=classic.battle.physicalY(290)+1,"Squeezed HUD clears the lowest fighter");
        check(classicHudSpace(classic.overlay,SceneBox{100,30,530,269}).stretchY==1,"Fighters above the windows leave the HUD alone");
    }
    auto tall=computePresentationLayout(full(1280,720),s,false);
    applyClassicBattleLayout(tall,s,SceneBox{100,10,530,269});
    check(tall.battle.crop[1]+tall.battle.crop[3]==48&&tall.battle.crop[3]>0,"A focus near the top keeps the visibility-safe crop");
    classic=computePresentationLayout(full(1280,720),s,false);
    applyClassicBattleLayout(classic,s,SceneBox{100,3,530,377});
    check(classic.battle.integerScale==1&&!classic.battle.cropped(),"Classic 720p fits the whole frame when a crop would cut combatants");
    auto handheld=computePresentationLayout(full(400,240),s,false);
    applyClassicBattleLayout(handheld,s,SceneBox{5,5,630,360});
    check(!handheld.battle.cropped()&&handheld.battle.scale==0.625&&
        !handheld.overlay.integer&&handheld.overlay.scale==handheld.battle.scale&&
        handheld.overlay.clip==full(400,240)&&handheld.overlay.offset(UiAnchor::bottom)==std::array<int,2>{0,0},
        "400x240 classic battle fits the actors, commands and complete HUD");
    s.battleZoom=BattleZoomMode::autoCover;
    auto active=computePresentationLayout(full(1920,1080),s,false),rewards=active;
    applyClassicBattleLayout(active,s,SceneBox{100,30,530,269});
    applyClassicBattleLayout(rewards,s,SceneBox{400,30,530,269});
    check(active.battle.integerScale==3&&rewards.battle.integerScale==3&&active.battle.originY==rewards.battle.originY,
        "Classic 1080p keeps its framing after the enemies disappear");
    const auto& ui=rewards.panel;
    check(ui.originY+ui.offset(UiAnchor::top)[1]*ui.scale>=ui.clip.y,"The item-results title starts below the crop");
}
void settingsFile() {
    {const auto v1=parseDisplayFile("FFSERAPH_DISPLAY 1\n1 0 1\n");
     check(v1.version==1 && v1.expanded && !v1.debug && v1.fullscreen && v1.presentation==PresentationSettings{},"Version 1 preferences migrate with presentation defaults");}
    check(parseDisplayFile("FFSERAPH_DISPLAY 1\n1 2 0\n").version==0,"Invalid version 1 values are rejected");
    check(parseDisplayFile("garbage").version==0 && parseDisplayFile("").version==0,"Unknown files are rejected");
    PresentationSettings p;p.mode=PresentationMode::original;p.aspect=AspectPreset::custom;p.aspectWidth=21;p.aspectHeight=9;p.windowWidth=1920;p.windowHeight=1080;
    p.battleZoom=BattleZoomMode::fractional;p.battleFraction=275;p.battleScale=5;p.battleVisibilitySafe=true;p.fieldZoom=FieldZoomMode::manual;p.fieldScale=3;p.fieldFraction=150;
    p.fieldPerspective=true;p.uiLayout=UiLayoutMode::original;p.uiScalePercent=150;p.uiFractional=true;p.safeMargin=12;
    const auto text=serializeDisplayFile(true,false,true,p);const auto back=parseDisplayFile(text);
    check(back.version==2 && back.expanded && !back.debug && back.fullscreen && back.presentation==p && back.rejectedValues==0,"Version 2 round-trips every setting");
    const auto bad=parseDisplayFile("FFSERAPH_DISPLAY 2\nbattle_scale 99\nui_scale 1000\nwindow 10 10\naspect 99:1\nbattle_zoom zoomy\nfuture_key 7\nbattle_fraction 2.333\n");
    check(bad.version==2 && bad.rejectedValues==6 && bad.presentation==PresentationSettings{},"Invalid values are rejected; unknown keys are ignored");
    PresentationSettings odd;odd.uiScalePercent=137;odd.battleFraction=262;odd.windowWidth=100;odd.windowHeight=100;odd.sanitize();
    check(odd.uiScalePercent==125 && odd.battleFraction==250 && odd.windowWidth==0,"Sanitize snaps UI scale/fractions and drops impossible windows");
    check(parsePresentationFraction("2.5")==250 && parsePresentationFraction("3")==300 && !parsePresentationFraction("2.555") && !parsePresentationFraction("x"),"Fraction parser");
}
void pixelBlocks() {
    // Integer transforms map every native pixel to an exact s x s physical block.
    for(int scale=1;scale<=6;++scale) {
        auto s=adaptive();s.battleZoom=BattleZoomMode::manual;s.battleScale=scale;
        const auto t=battleSceneTransform(full(1920,1080),s);bool exact=true;
        for(int x=0;x<640;x+=37)for(int y=0;y<384;y+=29){
            const double px=t.physicalX(x),py=t.physicalY(y);
            if(px!=std::floor(px)||py!=std::floor(py)||t.physicalX(x+1)-px!=scale||t.physicalY(y+1)-py!=scale)exact=false;
        }
        check(exact,"Integer "+std::to_string(scale)+"x maps native pixels to whole blocks");
    }
}
void controls() {
    auto s=adaptive();
    stepBattleZoom(s,3,1);check(s.battleZoom==BattleZoomMode::manual && s.battleScale==4,"Zoom in from Auto Cover 3x continues at Manual 4x");
    stepBattleZoom(s,4,-5);check(s.battleScale==1,"Manual zoom clamps at 1x");
    toggleBattleFit(s);check(s.battleZoom==BattleZoomMode::autoFit,"Immediate return to Auto Fit");
    toggleBattleFit(s);check(s.battleZoom==BattleZoomMode::autoCover,"Auto Fit toggles back to Auto Cover");
    s.battleZoom=BattleZoomMode::fractional;s.battleFraction=250;stepBattleZoom(s,2.5,1);check(s.battleFraction==275,"Fractional zoom steps by 0.25");
    stepFieldZoom(s,2,1);check(s.fieldZoom==FieldZoomMode::manual && s.fieldScale==3 && s.battleFraction==275,"Field zoom steps independently of battle zoom");
    stepUiScale(s,1);check(s.uiScalePercent==125 && s.fieldScale==3,"UI scale steps independently");
    stepUiScale(s,-10);check(s.uiScalePercent==50,"UI scale clamps at 50%");
    cycleAspect(s);check(s.aspect==AspectPreset::wide16x9,"Aspect cycles Auto -> 16:9");
    cycleAspect(s,-2);check(s.aspect==AspectPreset::original5x3,"Aspect cycles backwards");
    cycleWindowPreset(s,8);check(s.windowWidth==1920&&s.windowHeight==1080,"Window preset 1920x1080");
}
void compose() {
    // Software compositor: exact nearest-neighbour mapping of every pixel.
    std::vector<std::uint32_t> source(640*384);
    for(int y=0;y<384;++y)for(int x=0;x<640;++x)source[std::size_t(y)*640+x]=0xff000000U|std::uint32_t(x)<<12|std::uint32_t(y);
    struct Case {int w,h;BattleZoomMode mode;int scale;};
    for(const auto& c:{Case{640,384,BattleZoomMode::autoCover,1},Case{1280,720,BattleZoomMode::autoCover,2},Case{1920,1080,BattleZoomMode::autoCover,3},
        Case{2560,1440,BattleZoomMode::autoCover,4},Case{3840,2160,BattleZoomMode::autoCover,6},Case{1280,960,BattleZoomMode::autoCover,3},
        Case{1920,1080,BattleZoomMode::autoFit,2},Case{1920,1080,BattleZoomMode::manual,4},Case{1919,1081,BattleZoomMode::autoCover,3}}) {
        auto s=adaptive();s.battleZoom=c.mode;s.battleScale=c.scale;const auto t=battleSceneTransform(full(c.w,c.h),s);
        PresentationFrame f;f.reset(full(c.w,c.h));composeScene(f,source.data(),640,384,{0,0,640,384},t);
        bool exact=true,black=true;
        for(int y=0;y<c.h;++y)for(int x=0;x<c.w;++x){
            const int sx=presentationFloorDiv(x-int(t.originX),t.integerScale),sy=presentationFloorDiv(y-int(t.originY),t.integerScale);
            const auto p=f.at(x,y);
            if(sx<0||sy<0||sx>=640||sy>=384){if(p!=0xff000000U)black=false;}
            else if(p!=source[std::size_t(sy)*640+sx])exact=false;
        }
        const std::string at=std::to_string(c.w)+"x"+std::to_string(c.h)+" "+battleZoomName(c.mode)+" "+std::to_string(t.integerScale)+"x";
        check(exact,"Composed "+at+": every physical pixel is its exact source pixel");
        check(black,"Composed "+at+": unused space is black");
    }
    // Fractional: nearest neighbour only (each output pixel equals some source pixel).
    auto s=adaptive();s.battleZoom=BattleZoomMode::fractional;s.battleFraction=275;const auto t=battleSceneTransform(full(1920,1080),s);
    PresentationFrame f;f.reset(full(1920,1080));composeScene(f,source.data(),640,384,{0,0,640,384},t);bool sampled=true;
    for(int y=0;y<1080;y+=7)for(int x=0;x<1920;x+=7){const auto p=f.at(x,y);if(p==0xff000000U)continue;const int sx=(p>>12)&1023,sy=p&4095;
        const auto sc=t.toScene(x+0.5,y+0.5);if(sx!=int(std::floor(sc[0]))||sy!=int(std::floor(sc[1])))sampled=false;}
    check(sampled,"Fractional 2.75x samples the pixel-centre source pixel");
    // Fills and layers.
    PresentationFrame g;g.reset(full(100,50),0xff000000U);composeFill(g,{10,10,20,20},0x80ffffffU);
    check(g.at(10,10)==0xff808080U && g.at(9,10)==0xff000000U && g.at(29,29)==0xff808080U && g.at(30,30)==0xff000000U,"Fill blends straight alpha over exactly its rectangle");
    composeFill(g,{-10,-10,500,500},0xff0000ffU);check(g.at(0,0)==0xff0000ffU && g.at(99,49)==0xff0000ffU,"Opaque fill clips to the frame");
    UiSpace u;u.scale=2;u.integerScale=2;u.width=4;u.height=2;u.originX=10;u.originY=5;u.clip=full(100,50);
    const std::uint32_t layer[8]{0xffff0000U,0,0x80ffffffU,0,0,0,0,0xff00ff00U};
    PresentationFrame h;h.reset(full(100,50));composeLayer(h,layer,16,4,2,u);
    check(h.at(10,5)==0xffff0000U && h.at(11,6)==0xffff0000U && h.at(12,5)==0xff000000U && h.at(14,5)==0xff808080U && h.at(17,8)==0xff00ff00U && h.at(18,8)==0xff000000U,
        "UI layer: 2x blocks, transparent pixels skipped, alpha blended");
}
}
int main() {
    {
        SceneTransform t;
        t.clip={0,0,400,240};t.logical={0,0,640,384};
        t.scale=0.75;t.originX=-40;t.originY=-24;
        const auto crop=visibleSceneArea(t);
        check(crop.x==53&&crop.y==32&&crop.width==534&&crop.height==320,
              "New 2DS fractional crop includes both edge samples");
        t.scale=0.625;t.originX=t.originY=0;
        const auto fit=visibleSceneArea(t);
        check(fit.width==640&&fit.height==384,"New 2DS full view keeps all source pixels");
    }
    compose();
    controls();battleCover();battleFitManualFractional();viewports();field();ui();menuPanels();visibility();settingsFile();pixelBlocks();
    std::cout<<checks-failures<<'/'<<checks<<" presentation geometry checks passed\n";
    return failures?1:0;
}

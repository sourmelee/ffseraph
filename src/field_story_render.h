#pragma once
#include "field_story.h"
namespace seraph {
struct FieldRenderArea {
    int x=0,y=0,width=640,height=384;
    bool screenCounterOnUi=false;
};
struct FieldFilterDraw {int x=0,endX=0;std::uint32_t startColor=0,endColor=0;};
std::vector<FieldFilterDraw> fieldScreenFilterDraws(const FieldScreenFilter&);
void drawFieldScreenFilter(ImagePixels&,const FieldScreenFilter&,FieldRenderArea);
// Read-only PC rasterization of the live owners at the original640x384 viewport.
// Drawing never ticks a controller or creates a second scene.
FieldStoryImage renderFieldStory(const FieldStoryRuntime&,const Bytes& fieldConstants);
FieldStoryImage renderFieldStoryArea(const FieldStoryRuntime&,const Bytes&,FieldRenderArea);
// Historical inverse-zoom sampler retained for source-contract checks.
ImagePixels fieldZoomPixels(const ImagePixels&,int zoom4096);
// Desktop flat world view snaps inverse zoom to >=1 whole pixels, anchored at
// the original centre. The scene's camera/zoom owners are never modified.
FieldStoryImage renderFieldView(const FieldStoryRuntime&,const Bytes& fieldConstants);
FieldStoryImage renderFieldView(const FieldStoryRuntime&,const Bytes&,FieldRenderArea);
// Experimental Android field camera. It uses the scripted map zoom and pitch
// with a flat fallback for frames whose effect geometry is still 2D-only.
struct FieldPerspective {
    double distance=0,sine=0,cosine=0,scale=1,height=0,farDepth=0,fogEnd=0;
    std::array<double,3> project(double x,double y,double z)const;
    std::array<double,3> groundAt(double x,double y)const;
};
FieldPerspective fieldPerspective(double height,int oblique,int zoom4096,unsigned fogAngle,double viewScale=1.125);
bool fieldPerspectiveAvailable(const FieldStoryRuntime&);
FieldStoryImage renderFieldPerspective(const FieldStoryRuntime&,const Bytes&,FieldRenderArea);
// Original DrawFade type0/flash overlay, after sentences and before dialogue.
void drawFieldFade(ImagePixels&,const FieldFade&,const Bytes& fieldConstants);
std::vector<std::uint32_t> fieldFadeLayers(const FieldFade&,const Bytes& fieldConstants);
}

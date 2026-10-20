#pragma once
#include "field_story.h"
namespace seraph {
// Read-only PC rasterization of the live owners at the original640x384 viewport.
// Drawing never ticks a controller or creates a second scene.
FieldStoryImage renderFieldStory(const FieldStoryRuntime&,const Bytes& fieldConstants);
// PC flat-view adapter: original Set3DMode inverse zoom scalar around the
// viewport centre. Perspective, oblique projection and fog remain PC seams.
ImagePixels fieldZoomPixels(const ImagePixels&,int zoom4096);
FieldStoryImage renderFieldView(const FieldStoryRuntime&,const Bytes& fieldConstants);
// Original DrawFade type0/flash overlay, after sentences and before dialogue.
void drawFieldFade(ImagePixels&,const FieldFade&,const Bytes& fieldConstants);
std::vector<std::uint32_t> fieldFadeLayers(const FieldFade&,const Bytes& fieldConstants);
}

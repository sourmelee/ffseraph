#pragma once
// A second display on Android handhelds (AYN Thor, Retroid Pocket Dual, the
// Retroid Dual Screen add-on): FFSeraphActivity shows an Android
// Presentation with a SurfaceView there and hands its Surface and touches to
// these functions. The game thread draws into an SDL software surface and
// posts it here. Android only.
#include <optional>
#include <vector>

namespace seraph::android {
struct SecondSurfaceChange {int width=0,height=0;}; // 0x0: the display went away
// The latest change since the previous call, if any (game thread).
std::optional<SecondSurfaceChange> takeSecondSurfaceChange();
// Copies RGBA8888 rows to the display. False once it has gone.
bool postSecondSurface(const void* pixels,int pitch,int width,int height);
struct SecondTouch {int action;float x,y;}; // 0 down, 1 up, 2 move; pixels
std::vector<SecondTouch> takeSecondTouches();
}

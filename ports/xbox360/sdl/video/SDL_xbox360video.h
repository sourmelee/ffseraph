/*
  The Xbox 360's screen, shared by the video and render drivers.

  Copyright (C) 2026 FFSeraph contributors. Released under the zlib license,
  the same terms as SDL. See LICENSE.txt in the SDL source.
*/
#ifndef SDL_xbox360video_h_
#define SDL_xbox360video_h_

#include <stdint.h>

/* The size that xsdk_present_open() gave; zero while the display is closed. */
extern uint32_t XBOX360_width, XBOX360_height;

#endif /* SDL_xbox360video_h_ */

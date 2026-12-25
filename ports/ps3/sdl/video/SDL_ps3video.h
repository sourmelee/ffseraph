/*
  The PS3's screen, shared by the video and render drivers.

  Copyright (C) 2026 FFSeraph contributors. Released under the zlib license,
  the same terms as SDL. See LICENSE.txt in the SDL source.
*/
#ifndef SDL_ps3video_h_
#define SDL_ps3video_h_

#include "SDL_stdinc.h"
#include <rsx/rsx.h>

#define PS3_SCREEN_BUFFERS 2

typedef struct
{
    gcmContextData *context;
    int width, height;               /* of the picture the television shows */
    int window_width, window_height; /* the same picture in square pixels */
    u32 pitch;
    void *buffers[PS3_SCREEN_BUFFERS];
    u32 offsets[PS3_SCREEN_BUFFERS];
    int back;                        /* the buffer that is not shown */
    SDL_bool flipping;
    Uint8 *vertices;                 /* main memory that the RSX reads */
    u32 vertices_offset, vertices_size;
} PS3_Screen;

extern PS3_Screen PS3_screen;

/* Sends the commands so far and returns the number the RSX writes after them. */
extern Uint32 PS3_Submit(void);
extern SDL_bool PS3_Finished(Uint32 submission);
extern void PS3_WaitFor(Uint32 submission);
/* Shows the back buffer at the next vertical blank and selects the other one. */
extern void PS3_ShowBackBuffer(void);

#endif /* SDL_ps3video_h_ */

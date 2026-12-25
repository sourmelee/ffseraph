/*
  SDL 2.32 render driver for the PS3's RSX, for the PSL1GHT SDK.

  Everything is drawn as triangles with one vertex program and two fragment
  programs. Textures stay in video memory in SDL's own byte order; the RSX
  reorders the colors when it reads them.

  Copyright (C) 2026 FFSeraph contributors. Released under the zlib license,
  the same terms as SDL. See LICENSE.txt in the SDL source.
*/
#include "../../SDL_internal.h"

#ifdef SDL_VIDEO_RENDER_PS3

#include "../SDL_sysrender.h"
#include "../../video/ps3/SDL_ps3video.h"

#include <malloc.h>
#include <stddef.h>

/* The compiled ps3_*.vcg and ps3_*.fcg. */
extern const Uint8 ps3_vertex_vpo[], ps3_color_fpo[], ps3_texture_fpo[];

typedef struct
{
    float x, y;
    SDL_Color color;
    float u, v;
} PS3_Vertex;

typedef struct
{
    void *memory;
    u32 offset, pitch;
    u32 remap;       /* how the RSX reads the bytes */
    Uint32 used;     /* the last submission that reads or writes them */
} PS3_Texture;

typedef struct PS3_Garbage
{
    void *memory;
    Uint32 used;
    struct PS3_Garbage *next;
} PS3_Garbage;

typedef struct
{
    const rsxFragmentProgram *program;
    void *memory;
    u32 offset;
} PS3_Fragment;

typedef struct
{
    void *vertex_code;
    const rsxProgramConst *area;
    PS3_Fragment color, texture;
    PS3_Garbage *garbage;
    int half;                /* the vertex memory has two halves that take turns */
    u32 half_used;
    Uint32 half_submitted[2];
    void *readback;          /* main memory for SDL_RenderReadPixels() */
    u32 readback_offset, readback_size;
} PS3_RenderData;

static void PS3_EmptyGarbage(PS3_RenderData *data)
{
    PS3_Garbage **at = &data->garbage;

    while (*at) {
        PS3_Garbage *item = *at;
        if (PS3_Finished(item->used)) {
            *at = item->next;
            rsxFree(item->memory);
            SDL_free(item);
        } else {
            at = &item->next;
        }
    }
}

/* Frees video memory once the RSX no longer uses it. */
static void PS3_FreeLater(PS3_RenderData *data, void *memory, Uint32 used)
{
    PS3_Garbage *item;

    if (!memory) {
        return;
    }
    if (!PS3_Finished(used)) {
        item = (PS3_Garbage *)SDL_malloc(sizeof(*item));
        if (item) {
            item->memory = memory;
            item->used = used;
            item->next = data->garbage;
            data->garbage = item;
            return;
        }
        PS3_WaitFor(used);
    }
    rsxFree(memory);
}

static void *PS3_AllocateVideoMemory(PS3_RenderData *data, u32 size)
{
    void *memory;

    PS3_EmptyGarbage(data);
    memory = rsxMemalign(128, size);
    if (!memory && data->garbage) {
        PS3_WaitFor(PS3_Submit());
        PS3_EmptyGarbage(data);
        memory = rsxMemalign(128, size);
    }
    return memory;
}

static void PS3_WindowEvent(SDL_Renderer *renderer, const SDL_WindowEvent *event)
{
}

static u16 PS3_BlendFactor(SDL_BlendFactor factor)
{
    switch (factor) {
    case SDL_BLENDFACTOR_ZERO:
        return GCM_ZERO;
    case SDL_BLENDFACTOR_ONE:
        return GCM_ONE;
    case SDL_BLENDFACTOR_SRC_COLOR:
        return GCM_SRC_COLOR;
    case SDL_BLENDFACTOR_ONE_MINUS_SRC_COLOR:
        return GCM_ONE_MINUS_SRC_COLOR;
    case SDL_BLENDFACTOR_SRC_ALPHA:
        return GCM_SRC_ALPHA;
    case SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA:
        return GCM_ONE_MINUS_SRC_ALPHA;
    case SDL_BLENDFACTOR_DST_COLOR:
        return GCM_DST_COLOR;
    case SDL_BLENDFACTOR_ONE_MINUS_DST_COLOR:
        return GCM_ONE_MINUS_DST_COLOR;
    case SDL_BLENDFACTOR_DST_ALPHA:
        return GCM_DST_ALPHA;
    case SDL_BLENDFACTOR_ONE_MINUS_DST_ALPHA:
        return GCM_ONE_MINUS_DST_ALPHA;
    default:
        return GCM_ONE;
    }
}

static u16 PS3_BlendEquation(SDL_BlendOperation operation)
{
    switch (operation) {
    case SDL_BLENDOPERATION_SUBTRACT:
        return GCM_FUNC_SUBTRACT;
    case SDL_BLENDOPERATION_REV_SUBTRACT:
        return GCM_FUNC_REVERSE_SUBTRACT;
    case SDL_BLENDOPERATION_MINIMUM:
        return GCM_FUNC_MIN;
    case SDL_BLENDOPERATION_MAXIMUM:
        return GCM_FUNC_MAX;
    default:
        return GCM_FUNC_ADD;
    }
}

static SDL_bool PS3_SupportsBlendMode(SDL_Renderer *renderer, SDL_BlendMode mode)
{
    return SDL_TRUE; /* the RSX has every factor and operation SDL has */
}

/* Where a texture's alpha, red, green and blue are in its four bytes. */
static u32 PS3_Remap(Uint32 format)
{
    int alpha = 0, red = 1, green = 2, blue = 3;

    switch (format) {
    case SDL_PIXELFORMAT_RGBA8888:
        red = 0, green = 1, blue = 2, alpha = 3;
        break;
    case SDL_PIXELFORMAT_ABGR8888:
        alpha = 0, blue = 1, green = 2, red = 3;
        break;
    default:
        break;
    }
    /* GCM_TEXTURE_REMAP_COLOR_A, _R, _G and _B are the four bytes in order. */
    return GCM_TEXTURE_REMAP_MODE(GCM_TEXTURE_REMAP_ORDER_XYXY, alpha, red, green, blue,
                                  GCM_TEXTURE_REMAP_TYPE_REMAP, GCM_TEXTURE_REMAP_TYPE_REMAP,
                                  GCM_TEXTURE_REMAP_TYPE_REMAP, GCM_TEXTURE_REMAP_TYPE_REMAP);
}

static int PS3_AllocateTexture(PS3_RenderData *data, PS3_Texture *texture, int height)
{
    void *memory = PS3_AllocateVideoMemory(data, texture->pitch * height);

    if (!memory) {
        return SDL_OutOfMemory();
    }
    PS3_FreeLater(data, texture->memory, texture->used);
    texture->memory = memory;
    rsxAddressToOffset(memory, &texture->offset);
    return 0;
}

static int PS3_CreateTexture(SDL_Renderer *renderer, SDL_Texture *texture)
{
    PS3_RenderData *data = (PS3_RenderData *)renderer->driverdata;
    PS3_Texture *own = (PS3_Texture *)SDL_calloc(1, sizeof(*own));

    if (!own) {
        return SDL_OutOfMemory();
    }
    own->pitch = (texture->w * 4 + 63) & ~63;
    /* The RSX draws only ARGB, so a render target is kept like that. */
    own->remap = PS3_Remap(texture->access == SDL_TEXTUREACCESS_TARGET ? SDL_PIXELFORMAT_ARGB8888 : texture->format);
    if (PS3_AllocateTexture(data, own, texture->h) < 0) {
        SDL_free(own);
        return -1;
    }
    texture->driverdata = own;
    return 0;
}

/* Makes the memory safe to write: old commands may still have to read it. */
static int PS3_PrepareUpdate(SDL_Renderer *renderer, SDL_Texture *texture, const SDL_Rect *rect)
{
    PS3_Texture *own = (PS3_Texture *)texture->driverdata;

    if (PS3_Finished(own->used)) {
        return 0;
    }
    if (rect->w == texture->w && rect->h == texture->h &&
        PS3_AllocateTexture((PS3_RenderData *)renderer->driverdata, own, texture->h) == 0) {
        return 0;
    }
    PS3_WaitFor(own->used);
    return 0;
}

/* Video memory is not cached: it takes whole aligned 64-bit writes well and
 * single bytes, which memcpy() uses for unequal alignments, badly. */
static void PS3_CopyPixels(void *destination, const void *source, int count)
{
    volatile Uint32 *to = (volatile Uint32 *)destination;
    const Uint32 *from = (const Uint32 *)source;

    if (((uintptr_t)to & 4) && count > 0) {
        *to++ = *from++;
        --count;
    }
    for (; count >= 2; count -= 2, to += 2, from += 2) {
        *(volatile Uint64 *)to = ((Uint64)from[0] << 32) | from[1];
    }
    if (count > 0) {
        *to = *from;
    }
}

static int PS3_UpdateTexture(SDL_Renderer *renderer, SDL_Texture *texture, const SDL_Rect *rect, const void *pixels, int pitch)
{
    PS3_Texture *own = (PS3_Texture *)texture->driverdata;
    const Uint8 *from = (const Uint8 *)pixels;
    Uint8 *to;
    int y;

    PS3_PrepareUpdate(renderer, texture, rect);
    to = (Uint8 *)own->memory + (size_t)own->pitch * rect->y + (size_t)rect->x * 4;
    if (texture->access == SDL_TEXTUREACCESS_TARGET && texture->format != SDL_PIXELFORMAT_ARGB8888) {
        return SDL_ConvertPixels(rect->w, rect->h, texture->format, pixels, pitch, SDL_PIXELFORMAT_ARGB8888, to, own->pitch);
    }
    for (y = 0; y < rect->h; ++y) {
        PS3_CopyPixels(to, from, rect->w);
        from += pitch;
        to += own->pitch;
    }
    return 0;
}

static int PS3_LockTexture(SDL_Renderer *renderer, SDL_Texture *texture, const SDL_Rect *rect, void **pixels, int *pitch)
{
    PS3_Texture *own = (PS3_Texture *)texture->driverdata;

    PS3_PrepareUpdate(renderer, texture, rect);
    *pixels = (Uint8 *)own->memory + (size_t)own->pitch * rect->y + (size_t)rect->x * 4;
    *pitch = own->pitch;
    return 0;
}

static void PS3_UnlockTexture(SDL_Renderer *renderer, SDL_Texture *texture)
{
}

static void PS3_SetTextureScaleMode(SDL_Renderer *renderer, SDL_Texture *texture, SDL_ScaleMode mode)
{
}

static int PS3_SetRenderTarget(SDL_Renderer *renderer, SDL_Texture *texture)
{
    return 0; /* PS3_RunCommandQueue() reads renderer->target */
}

static int PS3_QueueNothing(SDL_Renderer *renderer, SDL_RenderCommand *cmd)
{
    return 0;
}

static int PS3_QueueDrawPoints(SDL_Renderer *renderer, SDL_RenderCommand *cmd, const SDL_FPoint *points, int count)
{
    static const float corners[6][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 0, 1 }, { 1, 0 }, { 1, 1 } };
    PS3_Vertex *vertex = (PS3_Vertex *)SDL_AllocateRenderVertices(renderer, (size_t)count * 6 * sizeof(*vertex), 4, &cmd->data.draw.first);
    int i, corner;

    if (!vertex) {
        return -1;
    }
    cmd->data.draw.count = (size_t)count * 6;
    for (i = 0; i < count; ++i) {
        for (corner = 0; corner < 6; ++corner, ++vertex) {
            vertex->x = points[i].x - 0.5f + corners[corner][0];
            vertex->y = points[i].y - 0.5f + corners[corner][1];
            vertex->color.r = cmd->data.draw.r;
            vertex->color.g = cmd->data.draw.g;
            vertex->color.b = cmd->data.draw.b;
            vertex->color.a = cmd->data.draw.a;
            vertex->u = vertex->v = 0.0f;
        }
    }
    return 0;
}

static int PS3_QueueGeometry(SDL_Renderer *renderer, SDL_RenderCommand *cmd, SDL_Texture *texture,
                             const float *xy, int xy_stride, const SDL_Color *color, int color_stride, const float *uv, int uv_stride,
                             int num_vertices, const void *indices, int num_indices, int size_indices,
                             float scale_x, float scale_y)
{
    const int count = indices ? num_indices : num_vertices;
    PS3_Vertex *vertex = (PS3_Vertex *)SDL_AllocateRenderVertices(renderer, (size_t)count * sizeof(*vertex), 4, &cmd->data.draw.first);
    int i;

    if (!vertex) {
        return -1;
    }
    cmd->data.draw.count = count;
    for (i = 0; i < count; ++i, ++vertex) {
        const float *place;
        int j = i;

        if (size_indices == 4) {
            j = ((const Uint32 *)indices)[i];
        } else if (size_indices == 2) {
            j = ((const Uint16 *)indices)[i];
        } else if (size_indices == 1) {
            j = ((const Uint8 *)indices)[i];
        }
        place = (const float *)((const char *)xy + (size_t)j * xy_stride);
        vertex->x = place[0] * scale_x;
        vertex->y = place[1] * scale_y;
        vertex->color = *(const SDL_Color *)((const char *)color + (size_t)j * color_stride);
        if (texture) {
            place = (const float *)((const char *)uv + (size_t)j * uv_stride);
            vertex->u = place[0];
            vertex->v = place[1];
        } else {
            vertex->u = vertex->v = 0.0f;
        }
    }
    return 0;
}

/* The picture that is drawn into, in its own pixels. */
typedef struct
{
    u32 offset, pitch;
    int width, height;
    float scale; /* its columns for each column SDL counts */
} PS3_Target;

static PS3_Target PS3_CurrentTarget(SDL_Renderer *renderer)
{
    PS3_Target target;

    if (renderer->target) {
        const PS3_Texture *own = (const PS3_Texture *)renderer->target->driverdata;
        target.offset = own->offset;
        target.pitch = own->pitch;
        target.width = renderer->target->w;
        target.height = renderer->target->h;
        target.scale = 1.0f;
    } else {
        target.offset = PS3_screen.offsets[PS3_screen.back];
        target.pitch = PS3_screen.pitch;
        target.width = PS3_screen.width;
        target.height = PS3_screen.height;
        target.scale = (float)PS3_screen.width / PS3_screen.window_width;
    }
    return target;
}

static void PS3_SetSurface(const PS3_Target *target)
{
    gcmContextData *context = PS3_screen.context;
    gcmSurface surface;
    int i;

    SDL_zero(surface);
    surface.type = GCM_SURFACE_TYPE_LINEAR;
    surface.antiAlias = GCM_SURFACE_CENTER_1;
    surface.colorFormat = GCM_SURFACE_A8R8G8B8;
    surface.colorTarget = GCM_SURFACE_TARGET_0;
    for (i = 0; i < GCM_MAX_MRT_COUNT; ++i) {
        surface.colorLocation[i] = GCM_LOCATION_RSX;
        surface.colorPitch[i] = 64;
    }
    surface.colorOffset[0] = target->offset;
    surface.colorPitch[0] = target->pitch;
    /* There is no depth buffer; the depth test and writes are off. The RSX
     * still wants a depth format of the same size as the colors. */
    surface.depthFormat = GCM_SURFACE_ZETA_Z24S8;
    surface.depthLocation = GCM_LOCATION_RSX;
    surface.depthPitch = 64;
    surface.width = (u16)target->width;
    surface.height = (u16)target->height;
    rsxSetSurface(context, &surface);

    rsxSetColorMask(context, GCM_COLOR_MASK_A | GCM_COLOR_MASK_R | GCM_COLOR_MASK_G | GCM_COLOR_MASK_B);
    rsxSetColorMaskMrt(context, 0);
    rsxSetDepthTestEnable(context, GCM_FALSE);
    rsxSetDepthWriteEnable(context, GCM_FALSE);
    rsxSetCullFaceEnable(context, GCM_FALSE);
    rsxSetAlphaTestEnable(context, GCM_FALSE);
    rsxSetShadeModel(context, GCM_SHADE_MODEL_SMOOTH);
    rsxSetZMinMaxControl(context, GCM_FALSE, GCM_TRUE, GCM_FALSE);
    for (i = 0; i < 8; ++i) {
        rsxSetViewportClip(context, (u8)i, (u16)target->width, (u16)target->height);
    }
}

static void PS3_SetViewport(const PS3_Target *target)
{
    const float width = target->width * 0.5f, height = target->height * 0.5f;
    const float scale[4] = { width, -height, 0.5f, 0.0f };
    const float offset[4] = { width, height, 0.5f, 0.0f };

    rsxSetViewport(PS3_screen.context, 0, 0, (u16)target->width, (u16)target->height, 0.0f, 1.0f, scale, offset);
}

static void PS3_BindTexture(SDL_Texture *texture)
{
    gcmContextData *context = PS3_screen.context;
    const PS3_Texture *own = (const PS3_Texture *)texture->driverdata;
    const u8 filter = texture->scaleMode == SDL_ScaleModeNearest ? GCM_TEXTURE_NEAREST : GCM_TEXTURE_LINEAR;
    gcmTexture view;

    SDL_zero(view);
    view.format = GCM_TEXTURE_FORMAT_A8R8G8B8 | GCM_TEXTURE_FORMAT_LIN;
    view.mipmap = 1;
    view.dimension = GCM_TEXTURE_DIMS_2D;
    view.cubemap = GCM_FALSE;
    view.remap = own->remap;
    view.width = (u16)texture->w;
    view.height = (u16)texture->h;
    view.depth = 1;
    view.location = GCM_LOCATION_RSX;
    view.pitch = own->pitch;
    view.offset = own->offset;
    rsxLoadTexture(context, 0, &view);
    rsxTextureControl(context, 0, GCM_TRUE, 0, 0, GCM_TEXTURE_MAX_ANISO_1);
    rsxTextureFilter(context, 0, 0, filter, filter, GCM_TEXTURE_CONVOLUTION_QUINCUNX);
    rsxTextureWrapMode(context, 0, GCM_TEXTURE_CLAMP_TO_EDGE, GCM_TEXTURE_CLAMP_TO_EDGE, GCM_TEXTURE_CLAMP_TO_EDGE,
                       0, GCM_TEXTURE_ZFUNC_LESS, 0);
}

static void PS3_SetBlend(SDL_BlendMode mode)
{
    gcmContextData *context = PS3_screen.context;

    if (mode == SDL_BLENDMODE_NONE) {
        rsxSetBlendEnable(context, GCM_FALSE);
        return;
    }
    rsxSetBlendFunc(context, PS3_BlendFactor(SDL_GetBlendModeSrcColorFactor(mode)), PS3_BlendFactor(SDL_GetBlendModeDstColorFactor(mode)),
                    PS3_BlendFactor(SDL_GetBlendModeSrcAlphaFactor(mode)), PS3_BlendFactor(SDL_GetBlendModeDstAlphaFactor(mode)));
    rsxSetBlendEquation(context, PS3_BlendEquation(SDL_GetBlendModeColorOperation(mode)), PS3_BlendEquation(SDL_GetBlendModeAlphaOperation(mode)));
    rsxSetBlendEnable(context, GCM_TRUE);
}

/* Copies the vertices to where the RSX reads them. */
static int PS3_StoreVertices(PS3_RenderData *data, const void *vertices, size_t size, u32 *offset)
{
    const u32 half = PS3_screen.vertices_size / 2;
    u32 at;

    if (size > half) {
        return SDL_SetError("Too many vertices at once");
    }
    if (data->half_used + size > half) {
        data->half ^= 1;
        data->half_used = 0;
        PS3_WaitFor(data->half_submitted[data->half]);
    }
    at = half * data->half + data->half_used;
    SDL_memcpy(PS3_screen.vertices + at, vertices, size);
    *offset = PS3_screen.vertices_offset + at;
    data->half_used += (u32)(size + 15) & ~15u;
    return 0;
}

static int PS3_RunCommandQueue(SDL_Renderer *renderer, SDL_RenderCommand *cmd, void *vertices, size_t vertsize)
{
    PS3_RenderData *data = (PS3_RenderData *)renderer->driverdata;
    gcmContextData *context = PS3_screen.context;
    const rsxVertexProgram *vertex_program = (const rsxVertexProgram *)ps3_vertex_vpo;
    const PS3_Target target = PS3_CurrentTarget(renderer);
    const PS3_Fragment *fragment = NULL;
    SDL_Texture *bound = NULL;
    SDL_BlendMode blend = SDL_BLENDMODE_INVALID;
    SDL_Rect viewport, clip;
    SDL_bool clipped = SDL_FALSE, area_changed = SDL_TRUE, visible = SDL_TRUE;
    SDL_RenderCommand *first = cmd;
    Uint32 submission;
    u32 offset = 0;

    viewport.x = viewport.y = 0;
    viewport.w = target.width;
    viewport.h = target.height;
    SDL_zero(clip);

    if (vertsize && PS3_StoreVertices(data, vertices, vertsize, &offset) < 0) {
        return -1;
    }
    PS3_SetSurface(&target);
    PS3_SetViewport(&target);
    rsxInvalidateTextureCache(context, GCM_INVALIDATE_TEXTURE);
    rsxLoadVertexProgram(context, vertex_program, data->vertex_code);
    if (vertsize) {
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_POS, 0, offset + offsetof(PS3_Vertex, x), sizeof(PS3_Vertex), 2, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_CELL);
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_COLOR0, 0, offset + offsetof(PS3_Vertex, color), sizeof(PS3_Vertex), 4, GCM_VERTEX_DATA_TYPE_U8, GCM_LOCATION_CELL);
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_TEX0, 0, offset + offsetof(PS3_Vertex, u), sizeof(PS3_Vertex), 2, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_CELL);
    }

    for (; cmd; cmd = cmd->next) {
        switch (cmd->command) {
        case SDL_RENDERCMD_SETVIEWPORT:
            viewport = cmd->data.viewport.rect;
            area_changed = SDL_TRUE;
            break;
        case SDL_RENDERCMD_SETCLIPRECT:
            clipped = cmd->data.cliprect.enabled;
            clip = cmd->data.cliprect.rect;
            area_changed = SDL_TRUE;
            break;
        case SDL_RENDERCMD_CLEAR:
            /* SDL clears the whole target, also outside of the viewport. */
            rsxSetScissor(context, 0, 0, (u16)target.width, (u16)target.height);
            rsxSetClearColor(context, ((u32)cmd->data.color.a << 24) | ((u32)cmd->data.color.r << 16) | ((u32)cmd->data.color.g << 8) | cmd->data.color.b);
            rsxClearSurface(context, GCM_CLEAR_A | GCM_CLEAR_R | GCM_CLEAR_G | GCM_CLEAR_B);
            area_changed = SDL_TRUE;
            break;
        case SDL_RENDERCMD_DRAW_POINTS:
        case SDL_RENDERCMD_GEOMETRY:
        {
            SDL_Texture *texture = cmd->command == SDL_RENDERCMD_GEOMETRY ? cmd->data.draw.texture : NULL;
            const PS3_Fragment *wanted = texture ? &data->texture : &data->color;
            size_t count = cmd->data.draw.count;

            if (area_changed) {
                SDL_Rect all, shown = viewport;
                float area[4];

                if (clipped) {
                    SDL_Rect moved = clip;
                    moved.x += viewport.x;
                    moved.y += viewport.y;
                    SDL_IntersectRect(&viewport, &moved, &shown);
                }
                all.x = all.y = 0;
                all.w = (int)(target.width / target.scale + 0.5f);
                all.h = target.height;
                visible = SDL_IntersectRect(&all, &shown, &shown);
                if (visible) {
                    const int left = (int)(shown.x * target.scale + 0.5f), right = (int)((shown.x + shown.w) * target.scale + 0.5f);
                    rsxSetScissor(context, (u16)left, (u16)shown.y, (u16)(right - left), (u16)shown.h);
                }
                area[0] = 2.0f * target.scale / target.width;
                area[1] = -2.0f / target.height;
                area[2] = viewport.x * area[0] - 1.0f;
                area[3] = viewport.y * area[1] + 1.0f;
                rsxSetVertexProgramParameter(context, vertex_program, data->area, area);
                area_changed = SDL_FALSE;
            }
            /* Neighbors that differ in nothing are one drawing. */
            while (cmd->next && cmd->next->command == cmd->command && cmd->next->data.draw.texture == cmd->data.draw.texture &&
                   cmd->next->data.draw.blend == cmd->data.draw.blend &&
                   cmd->next->data.draw.first == cmd->data.draw.first + cmd->data.draw.count * sizeof(PS3_Vertex)) {
                cmd->next->data.draw.first = cmd->data.draw.first;
                cmd->next->data.draw.count += cmd->data.draw.count;
                cmd = cmd->next;
                count = cmd->data.draw.count;
            }
            if (!visible || !count) {
                break;
            }
            if (wanted != fragment) {
                fragment = wanted;
                rsxLoadFragmentProgramLocation(context, fragment->program, fragment->offset, GCM_LOCATION_RSX);
            }
            if (texture && texture != bound) {
                bound = texture;
                PS3_BindTexture(texture);
            }
            if (cmd->data.draw.blend != blend) {
                blend = cmd->data.draw.blend;
                PS3_SetBlend(blend);
            }
            rsxDrawVertexArray(context, GCM_TYPE_TRIANGLES, (u32)(cmd->data.draw.first / sizeof(PS3_Vertex)), (u32)count);
            break;
        }
        default:
            break;
        }
    }

    submission = PS3_Submit();
    data->half_submitted[data->half] = submission;
    for (cmd = first; cmd; cmd = cmd->next) {
        if (cmd->command == SDL_RENDERCMD_GEOMETRY && cmd->data.draw.texture) {
            ((PS3_Texture *)cmd->data.draw.texture->driverdata)->used = submission;
        }
    }
    if (renderer->target) {
        ((PS3_Texture *)renderer->target->driverdata)->used = submission;
    }
    return 0;
}

static int PS3_RenderReadPixels(SDL_Renderer *renderer, const SDL_Rect *rect, Uint32 format, void *pixels, int pitch)
{
    PS3_RenderData *data = (PS3_RenderData *)renderer->driverdata;
    gcmContextData *context = PS3_screen.context;
    const PS3_Target target = PS3_CurrentTarget(renderer);
    const int left = (int)(rect->x * target.scale), right = SDL_min((int)SDL_ceilf((rect->x + rect->w) * target.scale), target.width);
    const int width = right - left;
    const u32 size = (u32)width * rect->h * 4;
    Uint32 *row;
    int x, y, result = 0;

    if (rect->x < 0 || rect->y < 0 || width <= 0 || rect->h <= 0 || rect->y + rect->h > target.height) {
        return SDL_SetError("Tried to read outside of the picture");
    }
    /* The processor reads video memory very slowly: the RSX copies it out. */
    if (size > data->readback_size) {
        const u32 needed = (size + 0xfffff) & ~0xfffffu;
        void *memory = memalign(1024 * 1024, needed);
        u32 offset;

        if (!memory) {
            return SDL_OutOfMemory();
        }
        if (gcmMapMainMemory(memory, needed, &offset) != 0) {
            free(memory);
            return SDL_SetError("gcmMapMainMemory failed");
        }
        if (data->readback) {
            gcmUnmapEaIoAddress(data->readback);
            free(data->readback);
        }
        data->readback = memory;
        data->readback_offset = offset;
        data->readback_size = needed;
    }
    rsxSetWaitForIdle(context);
    rsxSetTransferData(context, GCM_TRANSFER_LOCAL_TO_MAIN, data->readback_offset, width * 4,
                       target.offset + target.pitch * rect->y + left * 4, target.pitch, width * 4, rect->h);
    rsxSetWaitForIdle(context);
    PS3_WaitFor(PS3_Submit());

    row = (Uint32 *)data->readback;
    if (width != rect->w) {
        /* Standard definition: the screen has other columns than SDL's picture. */
        Uint32 *line = (Uint32 *)SDL_malloc((size_t)rect->w * 4);
        if (!line) {
            return SDL_OutOfMemory();
        }
        for (y = 0; y < rect->h && result == 0; ++y, row += width) {
            for (x = 0; x < rect->w; ++x) {
                line[x] = row[SDL_min((int)((rect->x + x + 0.5f) * target.scale) - left, width - 1)];
            }
            result = SDL_ConvertPixels(rect->w, 1, SDL_PIXELFORMAT_ARGB8888, line, rect->w * 4, format, (Uint8 *)pixels + (size_t)pitch * y, pitch);
        }
        SDL_free(line);
        return result;
    }
    return SDL_ConvertPixels(rect->w, rect->h, SDL_PIXELFORMAT_ARGB8888, row, width * 4, format, pixels, pitch);
}

static int PS3_RenderPresent(SDL_Renderer *renderer)
{
    PS3_ShowBackBuffer();
    PS3_EmptyGarbage((PS3_RenderData *)renderer->driverdata);
    return 0;
}

static void PS3_DestroyTexture(SDL_Renderer *renderer, SDL_Texture *texture)
{
    PS3_Texture *own = (PS3_Texture *)texture->driverdata;

    if (own) {
        PS3_FreeLater((PS3_RenderData *)renderer->driverdata, own->memory, own->used);
        SDL_free(own);
        texture->driverdata = NULL;
    }
}

static void PS3_DestroyRenderer(SDL_Renderer *renderer)
{
    PS3_RenderData *data = (PS3_RenderData *)renderer->driverdata;

    if (data) {
        PS3_WaitFor(PS3_Submit());
        PS3_EmptyGarbage(data);
        rsxFree(data->color.memory);
        rsxFree(data->texture.memory);
        if (data->readback) {
            gcmUnmapEaIoAddress(data->readback);
            free(data->readback);
        }
        SDL_free(data);
        renderer->driverdata = NULL;
    }
}

static int PS3_SetVSync(SDL_Renderer *renderer, int vsync)
{
    gcmSetFlipMode(vsync ? GCM_FLIP_VSYNC : GCM_FLIP_HSYNC);
    if (vsync) {
        renderer->info.flags |= SDL_RENDERER_PRESENTVSYNC;
    } else {
        renderer->info.flags &= ~SDL_RENDERER_PRESENTVSYNC;
    }
    return 0;
}

static int PS3_LoadFragment(PS3_Fragment *fragment, const Uint8 *program)
{
    void *code = NULL;
    u32 size = 0;

    fragment->program = (const rsxFragmentProgram *)program;
    rsxFragmentProgramGetUCode(fragment->program, &code, &size);
    fragment->memory = rsxMemalign(64, size);
    if (!fragment->memory) {
        return SDL_OutOfMemory();
    }
    SDL_memcpy(fragment->memory, code, size);
    rsxAddressToOffset(fragment->memory, &fragment->offset);
    return 0;
}

static int PS3_CreateRenderer(SDL_Renderer *renderer, SDL_Window *window, Uint32 flags)
{
    PS3_RenderData *data;
    u32 size;

    if (!PS3_screen.context) {
        return SDL_SetError("The PS3 video driver is not running");
    }
    data = (PS3_RenderData *)SDL_calloc(1, sizeof(*data));
    if (!data) {
        return SDL_OutOfMemory();
    }
    renderer->driverdata = data;
    data->half_submitted[0] = data->half_submitted[1] = PS3_Submit();
    rsxVertexProgramGetUCode((const rsxVertexProgram *)ps3_vertex_vpo, &data->vertex_code, &size);
    data->area = rsxVertexProgramGetConst((const rsxVertexProgram *)ps3_vertex_vpo, "area");
    if (!data->area || PS3_LoadFragment(&data->color, ps3_color_fpo) < 0 || PS3_LoadFragment(&data->texture, ps3_texture_fpo) < 0) {
        rsxFree(data->color.memory);
        SDL_free(data);
        renderer->driverdata = NULL;
        return SDL_SetError("Cannot load the PS3 shaders");
    }

    renderer->WindowEvent = PS3_WindowEvent;
    renderer->SupportsBlendMode = PS3_SupportsBlendMode;
    renderer->CreateTexture = PS3_CreateTexture;
    renderer->UpdateTexture = PS3_UpdateTexture;
    renderer->LockTexture = PS3_LockTexture;
    renderer->UnlockTexture = PS3_UnlockTexture;
    renderer->SetTextureScaleMode = PS3_SetTextureScaleMode;
    renderer->SetRenderTarget = PS3_SetRenderTarget;
    renderer->QueueSetViewport = PS3_QueueNothing;
    renderer->QueueSetDrawColor = PS3_QueueNothing;
    renderer->QueueDrawPoints = PS3_QueueDrawPoints;
    renderer->QueueGeometry = PS3_QueueGeometry;
    renderer->RunCommandQueue = PS3_RunCommandQueue;
    renderer->RenderReadPixels = PS3_RenderReadPixels;
    renderer->RenderPresent = PS3_RenderPresent;
    renderer->DestroyTexture = PS3_DestroyTexture;
    renderer->DestroyRenderer = PS3_DestroyRenderer;
    renderer->SetVSync = PS3_SetVSync;
    renderer->info = PS3_RenderDriver.info;
    renderer->window = window;
    return PS3_SetVSync(renderer, (flags & SDL_RENDERER_PRESENTVSYNC) != 0);
}

SDL_RenderDriver PS3_RenderDriver = {
    .CreateRenderer = PS3_CreateRenderer,
    .info = {
        .name = "ps3",
        .flags = SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE,
        .num_texture_formats = 3,
        .texture_formats = {
            [0] = SDL_PIXELFORMAT_ARGB8888,
            [1] = SDL_PIXELFORMAT_RGBA8888,
            [2] = SDL_PIXELFORMAT_ABGR8888,
        },
        .max_texture_width = 4096,
        .max_texture_height = 4096,
    }
};

#endif /* SDL_VIDEO_RENDER_PS3 */

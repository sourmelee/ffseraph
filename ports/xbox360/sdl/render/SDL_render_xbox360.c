/*
  SDL 2.32 render driver for the Xbox 360's Xenos, for xsdk.

  The console draws into 10 MiB of memory of its own, eDRAM, and copies the
  result out. The screen keeps a place there for the whole frame. A target
  texture gets a second place, is drawn back there when it is chosen, and is
  copied out when another target is.

  Copyright (C) 2026 FFSeraph contributors. Released under the zlib license,
  the same terms as SDL. See LICENSE.txt in the SDL source.
*/
#include "../../SDL_internal.h"

#ifdef SDL_VIDEO_RENDER_XBOX360

#include "../SDL_sysrender.h"
#include "../../video/xbox360/SDL_xbox360video.h"

#include "xsdk/gpu.h"
#include "xsdk/present.h"
#include "xsdk/shader.h"
#include "xsdk/texture.h"
#include "xbox360_shaders.h" /* from xbox360_*.vert and .frag */

#define XBOX360_WAIT_MS 2000
/* The first opening of the Guide can hold a frame for almost three seconds. */
#define XBOX360_SCREEN_WAIT_MS 6000
#define XBOX360_VERTEX_BYTES (4 * 1024 * 1024)

/* Texels start on 4 KiB; the console hands out 64 KiB at least. */
#define XBOX360_PAGE 4096
#define XBOX360_CHUNK_PAGES 1024

typedef struct XBOX360_Chunk
{
    volatile uint32_t *memory;
    int pages; /* more than XBOX360_CHUNK_PAGES: one texture has it all */
    Uint8 used[XBOX360_CHUNK_PAGES];
    struct XBOX360_Chunk *next;
} XBOX360_Chunk;

typedef struct
{
    float x, y;
    SDL_Color color;
    float u, v;
} XBOX360_Vertex;

typedef struct
{
    XsdkTexture image;
    Uint32 used;     /* the last submission that reads or writes it */
    SDL_bool drawn;  /* a target that holds a picture */
    void *staging;   /* what SDL_LockTexture() hands out */
    SDL_Rect locked;
} XBOX360_Texture;

typedef struct XBOX360_Garbage
{
    volatile uint32_t *memory;
    int pages;
    Uint32 used;
    struct XBOX360_Garbage *next;
} XBOX360_Garbage;

typedef struct
{
    XsdkShader vertex, color, texture;
    XsdkSamplerState nearest, linear;
    XBOX360_Chunk *chunks;
    XBOX360_Garbage *garbage;
    volatile uint32_t *vertices;
    int half; /* the vertex memory has two halves that take turns */
    Uint32 half_used;
    Uint32 half_submitted[2];
    SDL_bool active;     /* eDRAM is set up for "target" */
    SDL_Texture *target; /* NULL is the screen */
    XsdkTexture copy;    /* the screen, for SDL_RenderReadPixels() */
} XBOX360_RenderData;

static int XBOX360_Pages(Uint32 bytes)
{
    return (int)((bytes + XBOX360_PAGE - 1) / XBOX360_PAGE);
}

static volatile uint32_t *XBOX360_FindPages(XBOX360_RenderData *data, int pages)
{
    XBOX360_Chunk *chunk;
    int first, count;

    for (chunk = data->chunks; chunk; chunk = chunk->next) {
        if (chunk->pages > XBOX360_CHUNK_PAGES) {
            continue;
        }
        for (first = 0, count = 0; first + count < XBOX360_CHUNK_PAGES;) {
            if (chunk->used[first + count]) {
                first += count + 1;
                count = 0;
            } else if (++count == pages) {
                SDL_memset(chunk->used + first, 1, pages);
                return chunk->memory + (size_t)first * XBOX360_PAGE / 4;
            }
        }
    }
    chunk = (XBOX360_Chunk *)SDL_calloc(1, sizeof(*chunk));
    if (!chunk) {
        return NULL;
    }
    chunk->pages = SDL_max(pages, XBOX360_CHUNK_PAGES);
    if (pages == XBOX360_CHUNK_PAGES) {
        ++chunk->pages; /* its own chunk as well */
    }
    chunk->memory = xsdk_gpu_alloc((uint32_t)chunk->pages * XBOX360_PAGE);
    if (!chunk->memory) {
        SDL_free(chunk);
        return NULL;
    }
    if (chunk->pages == XBOX360_CHUNK_PAGES) {
        SDL_memset(chunk->used, 1, pages);
    }
    chunk->next = data->chunks;
    data->chunks = chunk;
    return chunk->memory;
}

static void XBOX360_FreePages(XBOX360_RenderData *data, volatile uint32_t *memory, int pages)
{
    XBOX360_Chunk **at;

    for (at = &data->chunks; *at; at = &(*at)->next) {
        XBOX360_Chunk *chunk = *at;
        if (memory < chunk->memory || memory >= chunk->memory + (size_t)chunk->pages * XBOX360_PAGE / 4) {
            continue;
        }
        if (chunk->pages > XBOX360_CHUNK_PAGES) {
            *at = chunk->next;
            xsdk_gpu_free(chunk->memory);
            SDL_free(chunk);
        } else {
            SDL_memset(chunk->used + (memory - chunk->memory) * 4 / XBOX360_PAGE, 0, pages);
        }
        return;
    }
}

static void XBOX360_EmptyGarbage(XBOX360_RenderData *data)
{
    XBOX360_Garbage **at = &data->garbage;

    while (*at) {
        XBOX360_Garbage *item = *at;
        if (xsdk_gpu_fence_done(item->used)) {
            *at = item->next;
            XBOX360_FreePages(data, item->memory, item->pages);
            SDL_free(item);
        } else {
            at = &item->next;
        }
    }
}

static volatile uint32_t *XBOX360_Allocate(XBOX360_RenderData *data, Uint32 bytes)
{
    volatile uint32_t *memory;

    XBOX360_EmptyGarbage(data);
    memory = XBOX360_FindPages(data, XBOX360_Pages(bytes));
    if (!memory && data->garbage) {
        xsdk_gpu_wait(xsdk_gpu_fence(), XBOX360_WAIT_MS);
        XBOX360_EmptyGarbage(data);
        memory = XBOX360_FindPages(data, XBOX360_Pages(bytes));
    }
    return memory;
}

/* Frees memory once the GPU no longer uses it. */
static void XBOX360_FreeLater(XBOX360_RenderData *data, volatile uint32_t *memory, Uint32 bytes, Uint32 used)
{
    XBOX360_Garbage *item = xsdk_gpu_fence_done(used) ? NULL : (XBOX360_Garbage *)SDL_malloc(sizeof(*item));

    if (item) {
        item->memory = memory;
        item->pages = XBOX360_Pages(bytes);
        item->used = used;
        item->next = data->garbage;
        data->garbage = item;
        return;
    }
    xsdk_gpu_wait(used, XBOX360_WAIT_MS);
    XBOX360_FreePages(data, memory, XBOX360_Pages(bytes));
}

static void XBOX360_WindowEvent(SDL_Renderer *renderer, const SDL_WindowEvent *event)
{
}

static uint32_t XBOX360_BlendFactor(SDL_BlendFactor factor)
{
    switch (factor) {
    case SDL_BLENDFACTOR_ZERO:
        return XSDK_BLEND_ZERO;
    case SDL_BLENDFACTOR_SRC_COLOR:
        return XSDK_BLEND_SRC_COLOR;
    case SDL_BLENDFACTOR_ONE_MINUS_SRC_COLOR:
        return XSDK_BLEND_ONE_MINUS_SRC_COLOR;
    case SDL_BLENDFACTOR_SRC_ALPHA:
        return XSDK_BLEND_SRC_ALPHA;
    case SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA:
        return XSDK_BLEND_ONE_MINUS_SRC_ALPHA;
    case SDL_BLENDFACTOR_DST_COLOR:
        return XSDK_BLEND_DST_COLOR;
    case SDL_BLENDFACTOR_ONE_MINUS_DST_COLOR:
        return XSDK_BLEND_ONE_MINUS_DST_COLOR;
    case SDL_BLENDFACTOR_DST_ALPHA:
        return XSDK_BLEND_DST_ALPHA;
    case SDL_BLENDFACTOR_ONE_MINUS_DST_ALPHA:
        return XSDK_BLEND_ONE_MINUS_DST_ALPHA;
    default:
        return XSDK_BLEND_ONE;
    }
}

static uint32_t XBOX360_BlendOperation(SDL_BlendOperation operation)
{
    switch (operation) {
    case SDL_BLENDOPERATION_SUBTRACT:
        return XSDK_BLEND_OP_SUBTRACT;
    case SDL_BLENDOPERATION_REV_SUBTRACT:
        return XSDK_BLEND_OP_REVERSE_SUBTRACT;
    case SDL_BLENDOPERATION_MINIMUM:
        return XSDK_BLEND_OP_MIN;
    case SDL_BLENDOPERATION_MAXIMUM:
        return XSDK_BLEND_OP_MAX;
    default:
        return XSDK_BLEND_OP_ADD;
    }
}

static void XBOX360_SetBlend(SDL_BlendMode mode)
{
    XsdkBlend setting;
    XsdkBlendState state;

    SDL_zero(setting);
    setting.write_mask = XSDK_WRITE_ALL;
    setting.color_source = setting.alpha_source = XSDK_BLEND_ONE;
    setting.color_dest = setting.alpha_dest = XSDK_BLEND_ZERO;
    setting.color_op = setting.alpha_op = XSDK_BLEND_OP_ADD;
    if (mode != SDL_BLENDMODE_NONE) {
        setting.color_source = XBOX360_BlendFactor(SDL_GetBlendModeSrcColorFactor(mode));
        setting.color_dest = XBOX360_BlendFactor(SDL_GetBlendModeDstColorFactor(mode));
        setting.color_op = XBOX360_BlendOperation(SDL_GetBlendModeColorOperation(mode));
        setting.alpha_source = XBOX360_BlendFactor(SDL_GetBlendModeSrcAlphaFactor(mode));
        setting.alpha_dest = XBOX360_BlendFactor(SDL_GetBlendModeDstAlphaFactor(mode));
        setting.alpha_op = XBOX360_BlendOperation(SDL_GetBlendModeAlphaOperation(mode));
    }
    xsdk_gpu_blend_state(&state, &setting);
    xsdk_gpu_set_blend(&state);
}

static SDL_bool XBOX360_SupportsBlendMode(SDL_Renderer *renderer, SDL_BlendMode mode)
{
    return SDL_TRUE; /* the GPU has every factor and operation SDL has */
}

static int XBOX360_CreateTexture(SDL_Renderer *renderer, SDL_Texture *texture)
{
    XBOX360_RenderData *data = (XBOX360_RenderData *)renderer->driverdata;
    const SDL_bool target = texture->access == SDL_TEXTUREACCESS_TARGET;
    XBOX360_Texture *own = (XBOX360_Texture *)SDL_calloc(1, sizeof(*own));
    volatile uint32_t *memory;
    NTSTATUS status;

    if (!own) {
        return SDL_OutOfMemory();
    }
    /* The GPU copies out of eDRAM only into its tiled layout. */
    status = xsdk_texture_init(&own->image, texture->format == SDL_PIXELFORMAT_ARGB8888 ? XSDK_FORMAT_A8R8G8B8 : XSDK_FORMAT_R8G8B8A8,
                               (uint32_t)texture->w, (uint32_t)texture->h, 1, target);
    if (!NT_SUCCESS(status)) {
        SDL_free(own);
        return SDL_SetError("xsdk_texture_init failed: 0x%08x", (unsigned)status);
    }
    memory = XBOX360_Allocate(data, own->image.size_bytes);
    if (!memory) {
        SDL_free(own);
        return SDL_OutOfMemory();
    }
    if (target) {
        xsdk_texture_base_at_corner(&own->image);
    }
    xsdk_texture_attach(&own->image, memory);
    own->used = data->half_submitted[data->half];
    texture->driverdata = own;
    return 0;
}

static int XBOX360_UpdateTexture(SDL_Renderer *renderer, SDL_Texture *texture, const SDL_Rect *rect, const void *pixels, int pitch)
{
    XBOX360_RenderData *data = (XBOX360_RenderData *)renderer->driverdata;
    XBOX360_Texture *own = (XBOX360_Texture *)texture->driverdata;
    const Uint8 *from = (const Uint8 *)pixels;
    int x, y;

    if (!xsdk_gpu_fence_done(own->used)) {
        /* Old commands still have to read it: write a new copy where the
         * whole picture changes, wait where it does not. */
        volatile uint32_t *memory = NULL;
        if (!own->image.tiled && rect->w == texture->w && rect->h == texture->h) {
            memory = XBOX360_Allocate(data, own->image.size_bytes);
        }
        if (memory) {
            XBOX360_FreeLater(data, own->image.texels, own->image.size_bytes, own->used);
            xsdk_texture_attach(&own->image, memory);
        } else {
            xsdk_gpu_wait(own->used, XBOX360_WAIT_MS);
        }
    }
    if (own->image.tiled) {
        if (rect->w != texture->w) {
            return SDL_SetError("Only whole rows of a target texture can change");
        }
        xsdk_texture_upload_rows(&own->image, 0, (uint32_t)rect->y, (uint32_t)rect->h, pixels, (uint32_t)pitch);
        own->drawn = SDL_TRUE;
    } else {
        /* Write-combined memory takes only aligned 32-bit stores safely. */
        volatile uint32_t *to = own->image.texels + (size_t)own->image.pitch * rect->y + rect->x;
        for (y = 0; y < rect->h; ++y, from += pitch, to += own->image.pitch) {
            for (x = 0; x < rect->w; ++x) {
                to[x] = ((const Uint32 *)from)[x];
            }
        }
    }
    xsdk_gpu_invalidate(own->image.address, own->image.size_bytes);
    return 0;
}

static int XBOX360_LockTexture(SDL_Renderer *renderer, SDL_Texture *texture, const SDL_Rect *rect, void **pixels, int *pitch)
{
    XBOX360_Texture *own = (XBOX360_Texture *)texture->driverdata;

    /* The program may store bytes, which the GPU's memory does not take. */
    if (!own->staging) {
        own->staging = SDL_malloc((size_t)texture->w * texture->h * 4);
        if (!own->staging) {
            return SDL_OutOfMemory();
        }
    }
    own->locked = *rect;
    *pixels = own->staging;
    *pitch = rect->w * 4;
    return 0;
}

static void XBOX360_UnlockTexture(SDL_Renderer *renderer, SDL_Texture *texture)
{
    XBOX360_Texture *own = (XBOX360_Texture *)texture->driverdata;

    XBOX360_UpdateTexture(renderer, texture, &own->locked, own->staging, own->locked.w * 4);
}

static void XBOX360_SetTextureScaleMode(SDL_Renderer *renderer, SDL_Texture *texture, SDL_ScaleMode mode)
{
}

static int XBOX360_SetRenderTarget(SDL_Renderer *renderer, SDL_Texture *texture)
{
    return 0; /* XBOX360_ChooseTarget() reads renderer->target */
}

static int XBOX360_QueueNothing(SDL_Renderer *renderer, SDL_RenderCommand *cmd)
{
    return 0;
}

static int XBOX360_QueueDrawPoints(SDL_Renderer *renderer, SDL_RenderCommand *cmd, const SDL_FPoint *points, int count)
{
    static const float corners[6][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 0, 1 }, { 1, 0 }, { 1, 1 } };
    XBOX360_Vertex *vertex = (XBOX360_Vertex *)SDL_AllocateRenderVertices(renderer, (size_t)count * 6 * sizeof(*vertex), 4, &cmd->data.draw.first);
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

static int XBOX360_QueueGeometry(SDL_Renderer *renderer, SDL_RenderCommand *cmd, SDL_Texture *texture,
                                 const float *xy, int xy_stride, const SDL_Color *color, int color_stride, const float *uv, int uv_stride,
                                 int num_vertices, const void *indices, int num_indices, int size_indices,
                                 float scale_x, float scale_y)
{
    const int count = indices ? num_indices : num_vertices;
    XBOX360_Vertex *vertex = (XBOX360_Vertex *)SDL_AllocateRenderVertices(renderer, (size_t)count * sizeof(*vertex), 4, &cmd->data.draw.first);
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

/* Copies the vertices to where the GPU reads them. */
static int XBOX360_StoreVertices(XBOX360_RenderData *data, const void *vertices, size_t size, uint32_t *address)
{
    const Uint32 half = XBOX360_VERTEX_BYTES / 2;
    volatile uint32_t *to;
    size_t i;

    if (size > half) {
        return SDL_SetError("Too many vertices at once");
    }
    if (data->half_used + size > half) {
        data->half_submitted[data->half] = xsdk_gpu_fence();
        data->half ^= 1;
        data->half_used = 0;
        if (!NT_SUCCESS(xsdk_gpu_wait(data->half_submitted[data->half], XBOX360_WAIT_MS))) {
            return SDL_SetError("The GPU does not answer");
        }
    }
    to = data->vertices + (half * data->half + data->half_used) / 4;
    for (i = 0; i < size / 4; ++i) {
        to[i] = ((const Uint32 *)vertices)[i];
    }
    *address = xsdk_gpu_address(to);
    xsdk_gpu_invalidate(*address, (uint32_t)size);
    data->half_used += (Uint32)(size + 15) & ~15u;
    return 0;
}

static void XBOX360_UseShaders(const XBOX360_RenderData *data, SDL_bool texture)
{
    xsdk_gpu_set_shaders(&data->vertex, texture ? &data->texture : &data->color);
    xsdk_built_shader_set_literals(&xbox360_vertex_vert);
    xsdk_built_shader_set_literals(texture ? &xbox360_texture_frag : &xbox360_color_frag);
}

/* Copies the finished target texture out of eDRAM. */
static void XBOX360_FinishTarget(XBOX360_RenderData *data)
{
    if (data->active && data->target) {
        XBOX360_Texture *own = (XBOX360_Texture *)data->target->driverdata;
        xsdk_gpu_set_resolve_clears(false, false);
        xsdk_gpu_resolve_texture(&own->image, 0);
        own->drawn = SDL_TRUE;
        own->used = xsdk_gpu_fence();
    }
    data->active = SDL_FALSE;
}

static int XBOX360_ChooseTarget(SDL_Renderer *renderer, SDL_Texture *target)
{
    XBOX360_RenderData *data = (XBOX360_RenderData *)renderer->driverdata;
    const uint32_t width = target ? (uint32_t)target->w : XBOX360_width;
    const uint32_t height = target ? (uint32_t)target->h : XBOX360_height;
    const uint32_t screen = xsdk_gpu_target_tiles(XBOX360_width, XBOX360_height);
    const uint32_t tiles = xsdk_gpu_target_tiles(width, height);

    if (data->active && data->target == target) {
        return 0;
    }
    XBOX360_FinishTarget(data);
    /* Depth is never tested, written or cleared, so where it sits is no matter. */
    if (target && screen + tiles > XSDK_EDRAM_TILES) {
        return SDL_SetError("The target texture does not fit beside the screen");
    }
    xsdk_gpu_set_target_at(width, height, target ? screen : 0, XSDK_EDRAM_TILES - tiles);
    data->target = target;
    data->active = SDL_TRUE;
    if (target && ((XBOX360_Texture *)target->driverdata)->drawn) {
        /* Draw it back as it was. */
        static const float corners[6][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 0, 1 }, { 1, 0 }, { 1, 1 } };
        const float area[4] = { 2.0f / width, -2.0f / height, -1.0f - 1.0f / width, 1.0f + 1.0f / height };
        XBOX360_Vertex vertices[6];
        uint32_t address;
        int i;

        for (i = 0; i < 6; ++i) {
            vertices[i].x = corners[i][0] * width;
            vertices[i].y = corners[i][1] * height;
            vertices[i].color.r = vertices[i].color.g = vertices[i].color.b = vertices[i].color.a = 255;
            vertices[i].u = corners[i][0];
            vertices[i].v = corners[i][1];
        }
        if (XBOX360_StoreVertices(data, vertices, sizeof(vertices), &address) < 0) {
            return -1;
        }
        XBOX360_UseShaders(data, SDL_TRUE);
        XBOX360_SetBlend(SDL_BLENDMODE_NONE);
        xsdk_gpu_set_vertex_constants(XBOX360_VERTEX_VERT_PUSH, area, 1);
        xsdk_gpu_set_texture(XBOX360_TEXTURE_FRAG_SAMPLER_0_0, &((XBOX360_Texture *)target->driverdata)->image, &data->nearest);
        xsdk_gpu_set_vertices(0, address, sizeof(vertices));
        xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST, 6);
    }
    return 0;
}

static int XBOX360_RunCommandQueue(SDL_Renderer *renderer, SDL_RenderCommand *cmd, void *vertices, size_t vertsize)
{
    XBOX360_RenderData *data = (XBOX360_RenderData *)renderer->driverdata;
    SDL_RenderCommand *first = cmd;
    SDL_Texture *bound = NULL;
    SDL_ScaleMode scale = SDL_ScaleModeNearest;
    SDL_BlendMode blend = SDL_BLENDMODE_INVALID;
    SDL_Rect all, viewport, clip;
    SDL_bool clipped = SDL_FALSE, area_changed = SDL_TRUE, visible = SDL_TRUE;
    int shaders = -1; /* 0 for colors alone, 1 for a texture */
    uint32_t address = 0;
    Uint32 submission;

    if (XBOX360_ChooseTarget(renderer, renderer->target) < 0) {
        return -1;
    }
    all.x = all.y = 0;
    all.w = renderer->target ? renderer->target->w : (int)XBOX360_width;
    all.h = renderer->target ? renderer->target->h : (int)XBOX360_height;
    viewport = all;
    SDL_zero(clip);
    if (vertsize && XBOX360_StoreVertices(data, vertices, vertsize, &address) < 0) {
        return -1;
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
        {
            /* A rectangle over the whole target, also outside of the viewport. */
            static const float corners[6][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 0, 1 }, { 1, 0 }, { 1, 1 } };
            const float area[4] = { 2.0f, -2.0f, -1.0f - 1.0f / all.w, 1.0f + 1.0f / all.h };
            XBOX360_Vertex cover[6];
            uint32_t place;
            int i;

            SDL_zeroa(cover);
            for (i = 0; i < 6; ++i) {
                cover[i].x = corners[i][0];
                cover[i].y = corners[i][1];
                cover[i].color.r = cmd->data.color.r;
                cover[i].color.g = cmd->data.color.g;
                cover[i].color.b = cmd->data.color.b;
                cover[i].color.a = cmd->data.color.a;
            }
            if (XBOX360_StoreVertices(data, cover, sizeof(cover), &place) < 0) {
                return -1;
            }
            xsdk_gpu_set_scissor(0, 0, (uint32_t)all.w, (uint32_t)all.h);
            XBOX360_UseShaders(data, SDL_FALSE);
            XBOX360_SetBlend(SDL_BLENDMODE_NONE);
            xsdk_gpu_set_vertex_constants(XBOX360_VERTEX_VERT_PUSH, area, 1);
            xsdk_gpu_set_vertices(0, place, sizeof(cover));
            xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST, 6);
            shaders = 0;
            blend = SDL_BLENDMODE_NONE;
            area_changed = SDL_TRUE;
            break;
        }
        case SDL_RENDERCMD_DRAW_POINTS:
        case SDL_RENDERCMD_GEOMETRY:
        {
            SDL_Texture *texture = cmd->command == SDL_RENDERCMD_GEOMETRY ? cmd->data.draw.texture : NULL;
            size_t start, count;

            /* Neighbors that differ in nothing are one drawing. */
            while (cmd->next && cmd->next->command == cmd->command && cmd->next->data.draw.texture == cmd->data.draw.texture &&
                   cmd->next->data.draw.blend == cmd->data.draw.blend &&
                   cmd->next->data.draw.first == cmd->data.draw.first + cmd->data.draw.count * sizeof(XBOX360_Vertex)) {
                cmd->next->data.draw.first = cmd->data.draw.first;
                cmd->next->data.draw.count += cmd->data.draw.count;
                cmd = cmd->next;
            }
            if (area_changed) {
                SDL_Rect shown = viewport;
                float area[4];

                if (clipped) {
                    SDL_Rect moved = clip;
                    moved.x += viewport.x;
                    moved.y += viewport.y;
                    SDL_IntersectRect(&viewport, &moved, &shown);
                }
                visible = SDL_IntersectRect(&all, &shown, &shown);
                if (visible) {
                    xsdk_gpu_set_scissor((uint32_t)shown.x, (uint32_t)shown.y, (uint32_t)shown.w, (uint32_t)shown.h);
                }
                /* The GPU has its pixel centers on whole numbers, SDL between. */
                area[0] = 2.0f / all.w;
                area[1] = -2.0f / all.h;
                area[2] = (viewport.x - 0.5f) * area[0] - 1.0f;
                area[3] = (viewport.y - 0.5f) * area[1] + 1.0f;
                xsdk_gpu_set_vertex_constants(XBOX360_VERTEX_VERT_PUSH, area, 1);
                area_changed = SDL_FALSE;
            }
            if (!visible) {
                break;
            }
            if (shaders != (texture != NULL)) {
                shaders = texture != NULL;
                XBOX360_UseShaders(data, texture != NULL);
            }
            if (texture && (texture != bound || texture->scaleMode != scale)) {
                bound = texture;
                scale = texture->scaleMode;
                xsdk_gpu_set_texture(XBOX360_TEXTURE_FRAG_SAMPLER_0_0, &((XBOX360_Texture *)texture->driverdata)->image,
                                     scale == SDL_ScaleModeNearest ? &data->nearest : &data->linear);
            }
            if (cmd->data.draw.blend != blend) {
                blend = cmd->data.draw.blend;
                XBOX360_SetBlend(blend);
            }
            /* One drawing takes 65535 vertices; 65532 are whole triangles in pairs. */
            for (start = 0; start < cmd->data.draw.count; start += count) {
                count = SDL_min(cmd->data.draw.count - start, 65532);
                xsdk_gpu_set_vertices(0, address + (uint32_t)(cmd->data.draw.first + start * sizeof(XBOX360_Vertex)), (uint32_t)(count * sizeof(XBOX360_Vertex)));
                xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST, (uint32_t)count);
            }
            break;
        }
        default:
            break;
        }
    }

    submission = xsdk_gpu_fence();
    data->half_submitted[data->half] = submission;
    for (cmd = first; cmd; cmd = cmd->next) {
        if (cmd->command == SDL_RENDERCMD_GEOMETRY && cmd->data.draw.texture) {
            ((XBOX360_Texture *)cmd->data.draw.texture->driverdata)->used = submission;
        }
    }
    if (renderer->target) {
        ((XBOX360_Texture *)renderer->target->driverdata)->used = submission;
    }
    return 0;
}

static int XBOX360_RenderReadPixels(SDL_Renderer *renderer, const SDL_Rect *rect, Uint32 format, void *pixels, int pitch)
{
    XBOX360_RenderData *data = (XBOX360_RenderData *)renderer->driverdata;
    SDL_Texture *target = renderer->target;
    const XsdkTexture *image;
    Uint32 source = SDL_PIXELFORMAT_ARGB8888;
    Uint8 *rows;
    int width, height, result;

    if (XBOX360_ChooseTarget(renderer, target) < 0) {
        return -1;
    }
    if (target) {
        XBOX360_FinishTarget(data);
        image = &((XBOX360_Texture *)target->driverdata)->image;
        source = target->format;
        width = target->w;
        height = target->h;
    } else {
        width = (int)XBOX360_width;
        height = (int)XBOX360_height;
        if (!data->copy.texels) {
            const NTSTATUS status = xsdk_texture_create(&data->copy, XSDK_FORMAT_A8R8G8B8, (uint32_t)width, (uint32_t)height, 1, true);
            if (!NT_SUCCESS(status)) {
                data->copy.texels = NULL;
                return SDL_SetError("xsdk_texture_create failed: 0x%08x", (unsigned)status);
            }
        }
        /* What is drawn stays in eDRAM for the rest of the frame. */
        xsdk_gpu_set_resolve_clears(false, false);
        xsdk_gpu_resolve_texture(&data->copy, 0);
        data->active = SDL_FALSE;
        image = &data->copy;
    }
    if (rect->x < 0 || rect->y < 0 || rect->w <= 0 || rect->h <= 0 || rect->x + rect->w > width || rect->y + rect->h > height) {
        return SDL_SetError("Tried to read outside of the picture");
    }
    if (!NT_SUCCESS(xsdk_gpu_wait(xsdk_gpu_fence(), XBOX360_WAIT_MS))) {
        return SDL_SetError("The GPU does not answer");
    }
    rows = (Uint8 *)SDL_malloc((size_t)width * rect->h * 4);
    if (!rows) {
        return SDL_OutOfMemory();
    }
    xsdk_texture_download_rows(image, 0, (uint32_t)rect->y, (uint32_t)rect->h, rows, (uint32_t)width * 4);
    result = SDL_ConvertPixels(rect->w, rect->h, source, rows + (size_t)rect->x * 4, width * 4, format, pixels, pitch);
    SDL_free(rows);
    return result;
}

static int XBOX360_RenderPresent(SDL_Renderer *renderer)
{
    XBOX360_RenderData *data = (XBOX360_RenderData *)renderer->driverdata;
    uint32_t address = 0;
    NTSTATUS status;

    if (XBOX360_ChooseTarget(renderer, NULL) < 0) {
        return -1;
    }
    /* Waits for a buffer to leave the screen, which paces the game. */
    status = xsdk_present_begin(&address, XBOX360_SCREEN_WAIT_MS);
    if (!NT_SUCCESS(status)) {
        return SDL_SetError("xsdk_present_begin failed: 0x%08x", (unsigned)status);
    }
    xsdk_gpu_set_resolve_clears(true, false);
    xsdk_gpu_resolve(address, XBOX360_width, XBOX360_height, 0xFF000000);
    xsdk_present_end();
    data->active = SDL_FALSE;
    XBOX360_EmptyGarbage(data);
    return 0;
}

static void XBOX360_DestroyTexture(SDL_Renderer *renderer, SDL_Texture *texture)
{
    XBOX360_RenderData *data = (XBOX360_RenderData *)renderer->driverdata;
    XBOX360_Texture *own = (XBOX360_Texture *)texture->driverdata;

    if (own) {
        if (data->active && data->target == texture) {
            data->active = SDL_FALSE;
            data->target = NULL;
            xsdk_gpu_set_resolve_clears(false, false);
            xsdk_gpu_resolve_texture(&own->image, 0); /* leaves eDRAM ready for the next target */
            own->used = xsdk_gpu_fence();
        }
        XBOX360_FreeLater(data, own->image.texels, own->image.size_bytes, own->used);
        SDL_free(own->staging);
        SDL_free(own);
        texture->driverdata = NULL;
    }
}

static void XBOX360_FreeData(XBOX360_RenderData *data)
{
    xsdk_gpu_wait(xsdk_gpu_fence(), XBOX360_WAIT_MS);
    XBOX360_EmptyGarbage(data);
    while (data->chunks) {
        XBOX360_Chunk *chunk = data->chunks;
        data->chunks = chunk->next;
        xsdk_gpu_free(chunk->memory);
        SDL_free(chunk);
    }
    if (data->copy.texels) {
        xsdk_texture_free(&data->copy);
    }
    if (data->vertices) {
        xsdk_gpu_free(data->vertices);
    }
    if (data->texture.microcode) {
        xsdk_shader_free(&data->texture);
    }
    if (data->color.microcode) {
        xsdk_shader_free(&data->color);
    }
    if (data->vertex.microcode) {
        xsdk_shader_free(&data->vertex);
    }
    SDL_free(data);
}

static void XBOX360_DestroyRenderer(SDL_Renderer *renderer)
{
    if (renderer->driverdata) {
        XBOX360_FreeData((XBOX360_RenderData *)renderer->driverdata);
        renderer->driverdata = NULL;
    }
}

static int XBOX360_SetVSync(SDL_Renderer *renderer, int vsync)
{
    return vsync ? 0 : SDL_Unsupported();
}

static int XBOX360_CreateRenderer(SDL_Renderer *renderer, SDL_Window *window, Uint32 flags)
{
    static const XsdkVertexElement layout[] = {
        { .usage = XSDK_USAGE_POSITION, .format = XSDK_VERTEX_FLOAT2, .offset_bytes = 0 },
        /* The four bytes lie in memory as red, green, blue, alpha; the GPU
         * counts them from the end of the big-endian word. */
        { .usage = XSDK_USAGE_COLOR, .format = XSDK_VERTEX_UBYTE4N, .offset_bytes = 8,
          .components = { XSDK_COMPONENT_W, XSDK_COMPONENT_Z, XSDK_COMPONENT_Y, XSDK_COMPONENT_X } },
        { .usage = XSDK_USAGE_TEXCOORD, .format = XSDK_VERTEX_FLOAT2, .offset_bytes = 12 },
    };
    const uint32_t stride = sizeof(XBOX360_Vertex);
    XBOX360_RenderData *data;
    XsdkSampler sampler;
    NTSTATUS status;

    if (!XBOX360_width) {
        return SDL_SetError("The Xbox 360 video driver is not running");
    }
    data = (XBOX360_RenderData *)SDL_calloc(1, sizeof(*data));
    if (!data) {
        return SDL_OutOfMemory();
    }
    status = xsdk_shader_load(&data->vertex, xbox360_vertex_vert.container, xbox360_vertex_vert.container_bytes);
    if (NT_SUCCESS(status)) {
        status = xsdk_shader_load(&data->color, xbox360_color_frag.container, xbox360_color_frag.container_bytes);
    }
    if (NT_SUCCESS(status)) {
        status = xsdk_shader_load(&data->texture, xbox360_texture_frag.container, xbox360_texture_frag.container_bytes);
    }
    if (NT_SUCCESS(status)) {
        status = xsdk_shader_set_vertex_layout(&data->vertex, layout, SDL_arraysize(layout), &stride);
    }
    if (!NT_SUCCESS(status)) {
        XBOX360_FreeData(data);
        return SDL_SetError("Cannot load the Xbox 360 shaders: 0x%08x", (unsigned)status);
    }
    data->vertices = xsdk_gpu_alloc(XBOX360_VERTEX_BYTES);
    if (!data->vertices) {
        XBOX360_FreeData(data);
        return SDL_OutOfMemory();
    }
    data->half_submitted[0] = data->half_submitted[1] = xsdk_gpu_fence();
    SDL_zero(sampler);
    sampler.address_u = sampler.address_v = sampler.address_w = XSDK_ADDRESS_CLAMP;
    sampler.mag_filter = sampler.min_filter = XSDK_FILTER_POINT;
    xsdk_texture_sampler_state(&data->nearest, &sampler);
    sampler.mag_filter = sampler.min_filter = XSDK_FILTER_LINEAR;
    xsdk_texture_sampler_state(&data->linear, &sampler);

    renderer->driverdata = data;
    renderer->WindowEvent = XBOX360_WindowEvent;
    renderer->SupportsBlendMode = XBOX360_SupportsBlendMode;
    renderer->CreateTexture = XBOX360_CreateTexture;
    renderer->UpdateTexture = XBOX360_UpdateTexture;
    renderer->LockTexture = XBOX360_LockTexture;
    renderer->UnlockTexture = XBOX360_UnlockTexture;
    renderer->SetTextureScaleMode = XBOX360_SetTextureScaleMode;
    renderer->SetRenderTarget = XBOX360_SetRenderTarget;
    renderer->QueueSetViewport = XBOX360_QueueNothing;
    renderer->QueueSetDrawColor = XBOX360_QueueNothing;
    renderer->QueueDrawPoints = XBOX360_QueueDrawPoints;
    renderer->QueueGeometry = XBOX360_QueueGeometry;
    renderer->RunCommandQueue = XBOX360_RunCommandQueue;
    renderer->RenderReadPixels = XBOX360_RenderReadPixels;
    renderer->RenderPresent = XBOX360_RenderPresent;
    renderer->DestroyTexture = XBOX360_DestroyTexture;
    renderer->DestroyRenderer = XBOX360_DestroyRenderer;
    renderer->SetVSync = XBOX360_SetVSync;
    renderer->info = XBOX360_RenderDriver.info;
    renderer->window = window;
    return 0;
}

SDL_RenderDriver XBOX360_RenderDriver = {
    .CreateRenderer = XBOX360_CreateRenderer,
    .info = {
        .name = "xbox360",
        .flags = SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE,
        .num_texture_formats = 2,
        .texture_formats = {
            [0] = SDL_PIXELFORMAT_ARGB8888,
            [1] = SDL_PIXELFORMAT_RGBA8888,
        },
        .max_texture_width = 8192,
        .max_texture_height = 8192,
    }
};

#endif /* SDL_VIDEO_RENDER_XBOX360 */

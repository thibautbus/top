/* The SDL 3 backend's soft flashes (flashes=soft, flashes.h): the window's picture composed in a texture of the
 * window's size rather than in the window, the band, Link's layer, the panels, the text box and the touch controls
 * with it, then blended over the picture shown before by the weight the limiter gives the frame, or kept as it is;
 * the window drawn from that texture, the toasts over it.  The limiter reads the window as it is composed, the frame's
 * pixels (the part shown alone, when one is) at their place in it and black around them, and keeps them blended as
 * the texture is; its texture keeps the picture shown, which the pause shows while it is not the frame.  A picture
 * placed otherwise in the window (the world or the game's screen alone, Fill, the screen margin, another filter) is
 * blended over the picture shown as any other, a cross-fade; only a window of another size, a renderer made again or
 * the pause's own picture start afresh. */
#include "sdl_backend_internal.h"
#include "sdl_filter.h"

void sb_soft_release(sdl_backend *backend)
{
    if (backend->soft_shown) SDL_DestroyTexture(backend->soft_shown);
    if (backend->soft_new) SDL_DestroyTexture(backend->soft_new);
    backend->soft_shown = backend->soft_new = NULL;
    backend->soft_w = backend->soft_h = 0;
    backend->soft_ready = 0;
    oracles_flashes_release(&backend->soft);
}

void sb_soft_forget(sdl_backend *backend)
{
    backend->soft_ready = 0;
}

/* The soft flashes given up for the session, said once, their textures released: the frames shown as they are, the
 * pause changing the settings bringing them back no more. */
static void give_up(sdl_backend *backend, const char *what)
{
    fprintf(stderr, "oracles: the soft flashes %s (%s): the flashes shown as they are\n", what, SDL_GetError());
    backend->flashes = 0;
    backend->soft_failed = 1;
    sb_soft_release(backend);
}

/* The two textures of the window's size `w` x `h`: 1 when they are there, 2 when made just now (the picture shown
 * then unknown), 0 when they cannot be made (the frame then drawn to the window). */
static int soft_textures(sdl_backend *backend, int w, int h)
{
    if (backend->soft_shown && backend->soft_new && backend->soft_w == w && backend->soft_h == h) return 1;
    sb_soft_release(backend);
    backend->soft_shown = SDL_CreateTexture(backend->renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, w, h);
    backend->soft_new = SDL_CreateTexture(backend->renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, w, h);
    if (!backend->soft_shown || !backend->soft_new) {
        give_up(backend, "have no texture");
        return 0;
    }
    /* Copied pixel for pixel, the new picture blended by the alpha it is given. */
    SDL_SetTextureScaleMode(backend->soft_shown, SDL_SCALEMODE_NEAREST);
    SDL_SetTextureScaleMode(backend->soft_new, SDL_SCALEMODE_NEAREST);
    SDL_SetTextureBlendMode(backend->soft_shown, SDL_BLENDMODE_NONE);
    SDL_SetTextureBlendMode(backend->soft_new, SDL_BLENDMODE_BLEND);
    backend->soft_w = w;
    backend->soft_h = h;
    return 2;
}

int sb_soft_begin(sdl_backend *backend, const oracles_host_video_frame *frame, const SDL_FRect *part)
{
    SDL_Renderer *r = backend->renderer;
    if (!backend->flashes || !r || !frame->pixels) return 0;
    int w = 0, h = 0, logical_w = 0, logical_h = 0;
    SDL_RendererLogicalPresentation mode = SDL_LOGICAL_PRESENTATION_DISABLED;
    if (!SDL_GetRenderOutputSize(r, &w, &h) || w <= 0 || h <= 0) return 0;
    SDL_GetRenderLogicalPresentation(r, &logical_w, &logical_h, &mode);
    const int textures = soft_textures(backend, w, h);
    if (!textures) return 0;
    if (textures == 2) backend->soft_ready = 0;
    /* The frame's place in the window, as the drawing puts it: the touch controls' and the screen margin's, or the
     * logical presentation's. */
    OraclesFlashesPlace at = { (uint32_t)w, (uint32_t)h, 0.0f, 0.0f, (float)w, (float)h, part ? (uint32_t)part->x : 0u, part ? (uint32_t)part->y : 0u,
                               part ? (uint32_t)part->w : frame->width, part ? (uint32_t)part->h : frame->height };
    const OraclesTouchBox safe = oracles_touch_band(w, h, &backend->touch.edges);
    SDL_FRect rect;
    if (backend->touch.direct || backend->touch.touch.shown || safe.h < (float)h) {
        const OraclesTouchBox box = oracles_touch_frame((int)safe.w, (int)safe.h, (int)at.part_w, (int)at.part_h, backend->touch.fill);
        at.x = safe.x + box.x; at.y = safe.y + box.y; at.w = box.w; at.h = box.h;
    }
    else if (SDL_GetRenderLogicalPresentationRect(r, &rect) && rect.w > 0.0f && rect.h > 0.0f) {
        at.x = rect.x; at.y = rect.y; at.w = rect.w; at.h = rect.h;
    }
    backend->soft_read = (SDL_FRect){ at.x, at.y, at.w, at.h };
    if (!backend->soft_ready) oracles_flashes_reset(&backend->soft);
    backend->soft_weight = oracles_flashes_step(&backend->soft, frame->pixels, frame->pitch_bytes, &at);
    backend->soft_blend = backend->soft_ready && backend->soft_weight < 1.0f;
    if (backend->soft_weight < 1.0f) backend->soft_blended++;
    if (!SDL_SetRenderTarget(r, backend->soft_blend ? backend->soft_new : backend->soft_shown)) {
        give_up(backend, "cannot draw into their texture");
        return 0;
    }
    SDL_SetRenderLogicalPresentation(r, logical_w, logical_h, mode);   /* each target has its own: the window's */
    return 1;
}

int sb_soft_end(sdl_backend *backend, int drawn)
{
    SDL_Renderer *r = backend->renderer;
    /* The window's presentation as the drawing left it (the touch controls' drawing sets it aside for good). */
    int logical_w = 0, logical_h = 0;
    SDL_RendererLogicalPresentation mode = SDL_LOGICAL_PRESENTATION_DISABLED;
    SDL_GetRenderLogicalPresentation(r, &logical_w, &logical_h, &mode);
    int blended = 0;
    /* Over the whole of it: the texture keeps the presentation the last frame composed in it set. */
    if (drawn && backend->soft_blend)
        blended = SDL_SetRenderTarget(r, backend->soft_shown) && SDL_SetRenderLogicalPresentation(r, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED)
                  && SDL_SetTextureAlphaModFloat(backend->soft_new, backend->soft_weight) && SDL_RenderTexture(r, backend->soft_new, NULL, NULL);
    const int failed = drawn && backend->soft_blend && !blended;
    if (!SDL_SetRenderTarget(r, NULL)) {
        give_up(backend, "cannot draw the window");
        return 0;
    }
    SDL_SetRenderLogicalPresentation(r, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
    /* A blend that failed: the new frame as it is. */
    SDL_Texture *picture = failed ? backend->soft_new : backend->soft_shown;
    SDL_SetTextureBlendMode(picture, SDL_BLENDMODE_NONE);
    const int shown = !drawn || SDL_RenderTexture(r, picture, NULL, NULL);
    SDL_SetTextureBlendMode(backend->soft_new, SDL_BLENDMODE_BLEND);
    SDL_SetRenderLogicalPresentation(r, logical_w, logical_h, mode);
    backend->soft_ready = drawn && shown && !failed;
    if (failed) give_up(backend, "cannot blend");
    return shown;
}

int sb_soft_pause_image(sdl_backend *backend, const SDL_FRect *image)
{
    if (!backend->flashes || !backend->soft_ready || backend->soft_weight >= 1.0f || !backend->soft_shown || backend->touch.touch.shown) return 0;
    const SDL_FRect *at = &backend->soft_picture;
    if (at->w <= 0.0f || at->h <= 0.0f) return 0;
    SDL_SetTextureScaleMode(backend->soft_shown, oracles_sdl_filter_smooth() ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
    const int drawn = SDL_RenderTexture(backend->renderer, backend->soft_shown, at, image);
    SDL_SetTextureScaleMode(backend->soft_shown, SDL_SCALEMODE_NEAREST);
    return drawn;
}

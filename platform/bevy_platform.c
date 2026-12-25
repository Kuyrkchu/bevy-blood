// BevyBlood minimal C platform shim
// Provides ONLY OS/hardware boundaries: libm wrappers, monotonic clock,
// PPM image export, SDL3 window/framebuffer presentation/input, and SDL3 audio.
// All ECS, math, scheduling, rendering, lighting, UI, physics, and audio logic
// live in pure Blood under bevy/.

#include <SDL3/SDL.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ---------------------------------------------------------------------------
// Math (prefixed to avoid colliding with Blood/LLVM intrinsic declarations)
// ---------------------------------------------------------------------------

float bb_sinf(float x) { return sinf(x); }
float bb_cosf(float x) { return cosf(x); }
float bb_tanf(float x) { return tanf(x); }
float bb_asinf(float x) { return asinf(x); }
float bb_acosf(float x) { return acosf(x); }
float bb_atan2f(float y, float x) { return atan2f(y, x); }
float bb_sqrtf(float x) { return sqrtf(x); }
float bb_powf(float x, float y) { return powf(x, y); }
float bb_floorf(float x) { return floorf(x); }
float bb_ceilf(float x) { return ceilf(x); }
float bb_fabsf(float x) { return fabsf(x); }
float bb_fmodf(float x, float y) { return fmodf(x, y); }

// ---------------------------------------------------------------------------
// Clock & Sleep
// ---------------------------------------------------------------------------

uint64_t bb_time_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

void bb_sleep_ms(uint32_t ms) {
    struct timespec ts;
    ts.tv_sec = ms / 1000U;
    ts.tv_nsec = (long)(ms % 1000U) * 1000000L;
    nanosleep(&ts, NULL);
}

// ---------------------------------------------------------------------------
// Memory helper for Blood <-> SDL framebuffer transfer
// ---------------------------------------------------------------------------

uint8_t *bb_alloc_bytes(uint64_t count) {
    uint8_t *p = (uint8_t *)calloc(1, (size_t)count);
    return p;
}

void bb_free_bytes(uint8_t *ptr) {
    if (ptr) free(ptr);
}

void bb_write_u32(uint8_t *base, uint64_t index, uint32_t value) {
    uint32_t *p = (uint32_t *)base;
    p[index] = value;
}

uint32_t bb_read_u32(const uint8_t *base, uint64_t index) {
    const uint32_t *p = (const uint32_t *)base;
    return p[index];
}

void bb_clear_u32(uint8_t *base, uint64_t count, uint32_t value) {
    uint32_t *p = (uint32_t *)base;
    for (uint64_t i = 0; i < count; i++) {
        p[i] = value;
    }
}

void bb_write_f32(uint8_t *base, uint64_t index, float value) {
    float *p = (float *)base;
    p[index] = value;
}

float bb_read_f32(const uint8_t *base, uint64_t index) {
    const float *p = (const float *)base;
    return p[index];
}

void bb_clear_f32(uint8_t *base, uint64_t count, float value) {
    float *p = (float *)base;
    for (uint64_t i = 0; i < count; i++) {
        p[i] = value;
    }
}

void bb_fill_span_u32(uint8_t *base, uint64_t start, uint64_t count, uint32_t value) {
    uint32_t *p = (uint32_t *)base;
    for (uint64_t i = 0; i < count; i++) {
        p[start + i] = value;
    }
}

// ---------------------------------------------------------------------------
// File output (binary P6 PPM & text save/load for Replay / Scene JSON)
// ---------------------------------------------------------------------------

int32_t bb_write_file(const uint8_t *path, const uint8_t *data, uint64_t len) {
    if (!path || (!data && len > 0)) return -1;
    FILE *f = fopen((const char *)path, "wb");
    if (!f) return -2;
    if (len > 0 && fwrite(data, 1, (size_t)len, f) != (size_t)len) {
        fclose(f);
        return -3;
    }
    fclose(f);
    return 0;
}

int32_t bb_read_file(const uint8_t *path, uint8_t *out_buf, uint64_t max_len) {
    if (!path || !out_buf || max_len == 0) return -1;
    FILE *f = fopen((const char *)path, "rb");
    if (!f) return -2;
    size_t n = fread(out_buf, 1, (size_t)max_len - 1, f);
    out_buf[n] = 0;
    fclose(f);
    return (int32_t)n;
}

int32_t bb_write_ppm(const uint8_t *path, const uint8_t *pixels, int32_t width, int32_t height) {
    if (!path || !pixels || width <= 0 || height <= 0) return -1;
    FILE *f = fopen((const char *)path, "wb");
    if (!f) return -2;
    fprintf(f, "P6\n%d %d\n255\n", width, height);
    size_t row_bytes = (size_t)width * 3;
    uint8_t *row = (uint8_t *)malloc(row_bytes);
    if (!row) {
        fclose(f);
        return -3;
    }
    const uint32_t *px = (const uint32_t *)pixels;
    for (int32_t y = 0; y < height; y++) {
        for (int32_t x = 0; x < width; x++) {
            uint32_t c = px[(size_t)y * (size_t)width + (size_t)x];
            row[(size_t)x * 3 + 0] = (uint8_t)((c >> 16) & 0xFF);
            row[(size_t)x * 3 + 1] = (uint8_t)((c >> 8) & 0xFF);
            row[(size_t)x * 3 + 2] = (uint8_t)(c & 0xFF);
        }
        fwrite(row, 1, row_bytes, f);
    }
    free(row);
    fclose(f);
    return 0;
}

// ---------------------------------------------------------------------------
// CLI arg helpers (thin convenience wrapper over env/argv check)
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// SDL3 Window, Framebuffer Present, Input
// ---------------------------------------------------------------------------

static SDL_Window *g_window = NULL;
static SDL_Renderer *g_renderer = NULL;
static SDL_Texture *g_texture = NULL;
static int32_t g_tex_w = 0;
static int32_t g_tex_h = 0;
static uint8_t g_keys[512];
static float g_mouse_x = 0.0f;
static float g_mouse_y = 0.0f;
static uint32_t g_mouse_buttons = 0;
static int32_t g_sdl_video_ok = 0;

int32_t bb_window_init(const uint8_t *title, int32_t width, int32_t height, int32_t scale) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "BevyBlood SDL_Init(VIDEO) failed: %s\n", SDL_GetError());
        return -1;
    }
    if (scale < 1) scale = 1;
    g_window = SDL_CreateWindow((const char *)title, width * scale, height * scale, SDL_WINDOW_RESIZABLE);
    if (!g_window) {
        fprintf(stderr, "BevyBlood SDL_CreateWindow failed: %s\n", SDL_GetError());
        return -2;
    }
    g_renderer = SDL_CreateRenderer(g_window, NULL);
    if (!g_renderer) {
        fprintf(stderr, "BevyBlood SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(g_window);
        g_window = NULL;
        return -3;
    }
    SDL_SetRenderVSync(g_renderer, 1);
    g_texture = SDL_CreateTexture(
        g_renderer,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        width,
        height
    );
    if (!g_texture) {
        fprintf(stderr, "BevyBlood SDL_CreateTexture failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(g_renderer);
        SDL_DestroyWindow(g_window);
        g_renderer = NULL;
        g_window = NULL;
        return -4;
    }
    SDL_SetTextureScaleMode(g_texture, SDL_SCALEMODE_NEAREST);
    g_tex_w = width;
    g_tex_h = height;
    memset(g_keys, 0, sizeof(g_keys));
    g_sdl_video_ok = 1;
    return 0;
}

int32_t bb_window_poll(void) {
    if (!g_sdl_video_ok) return 0;
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
            case SDL_EVENT_QUIT:
                return 0;
            case SDL_EVENT_KEY_DOWN: {
                int sc = (int)ev.key.scancode;
                if (sc >= 0 && sc < 512) g_keys[sc] = 1;
                if (sc == SDL_SCANCODE_ESCAPE) return 0;
                break;
            }
            case SDL_EVENT_KEY_UP: {
                int sc = (int)ev.key.scancode;
                if (sc >= 0 && sc < 512) g_keys[sc] = 0;
                break;
            }
            case SDL_EVENT_MOUSE_MOTION:
                g_mouse_x = ev.motion.x;
                g_mouse_y = ev.motion.y;
                break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                if (ev.button.button == SDL_BUTTON_LEFT) g_mouse_buttons |= 1u;
                if (ev.button.button == SDL_BUTTON_RIGHT) g_mouse_buttons |= 2u;
                if (ev.button.button == SDL_BUTTON_MIDDLE) g_mouse_buttons |= 4u;
                break;
            case SDL_EVENT_MOUSE_BUTTON_UP:
                if (ev.button.button == SDL_BUTTON_LEFT) g_mouse_buttons &= ~1u;
                if (ev.button.button == SDL_BUTTON_RIGHT) g_mouse_buttons &= ~2u;
                if (ev.button.button == SDL_BUTTON_MIDDLE) g_mouse_buttons &= ~4u;
                break;
            default:
                break;
        }
    }
    return 1;
}

void bb_window_present(const uint8_t *pixels, int32_t width, int32_t height) {
    if (!g_sdl_video_ok || !g_texture || !pixels) return;
    if (width != g_tex_w || height != g_tex_h) {
        SDL_DestroyTexture(g_texture);
        g_texture = SDL_CreateTexture(
            g_renderer,
            SDL_PIXELFORMAT_ARGB8888,
            SDL_TEXTUREACCESS_STREAMING,
            width,
            height
        );
        g_tex_w = width;
        g_tex_h = height;
    }
    SDL_UpdateTexture(g_texture, NULL, pixels, width * (int32_t)sizeof(uint32_t));
    SDL_RenderClear(g_renderer);
    SDL_RenderTexture(g_renderer, g_texture, NULL, NULL);
    SDL_RenderPresent(g_renderer);
}

int32_t bb_key_down(int32_t key_id) {
    // Stable engine key IDs mapped to SDL3 scancodes:
    // 0=W, 1=A, 2=S, 3=D, 4=Up, 5=Down, 6=Left, 7=Right,
    // 8=Space, 9=Q, 10=E, 11=P, 12=R, 13=Enter, 14=Escape, 15=Shift,
    // 16=G (grid toggle), 17=L (light toggle), 18=1, 19=2, 20=3
    int sc = -1;
    switch (key_id) {
        case 0: sc = SDL_SCANCODE_W; break;
        case 1: sc = SDL_SCANCODE_A; break;
        case 2: sc = SDL_SCANCODE_S; break;
        case 3: sc = SDL_SCANCODE_D; break;
        case 4: sc = SDL_SCANCODE_UP; break;
        case 5: sc = SDL_SCANCODE_DOWN; break;
        case 6: sc = SDL_SCANCODE_LEFT; break;
        case 7: sc = SDL_SCANCODE_RIGHT; break;
        case 8: sc = SDL_SCANCODE_SPACE; break;
        case 9: sc = SDL_SCANCODE_Q; break;
        case 10: sc = SDL_SCANCODE_E; break;
        case 11: sc = SDL_SCANCODE_P; break;
        case 12: sc = SDL_SCANCODE_R; break;
        case 13: sc = SDL_SCANCODE_RETURN; break;
        case 14: sc = SDL_SCANCODE_ESCAPE; break;
        case 15: sc = SDL_SCANCODE_LSHIFT; break;
        case 16: sc = SDL_SCANCODE_G; break;
        case 17: sc = SDL_SCANCODE_L; break;
        case 18: sc = SDL_SCANCODE_1; break;
        case 19: sc = SDL_SCANCODE_2; break;
        case 20: sc = SDL_SCANCODE_3; break;
        case 21: sc = SDL_SCANCODE_I; break; // Inspector & Profiler overlay
        case 22: sc = SDL_SCANCODE_V; break; // Wireframe overlay
        case 23: sc = SDL_SCANCODE_Z; break; // 3D Debug Gizmos
        case 24: sc = SDL_SCANCODE_N; break; // Single-step 1 frame while paused
        case 25: sc = SDL_SCANCODE_K; break; // Export JSON scene snapshot
        case 26: sc = SDL_SCANCODE_H; break; // Toggle ground shadows
        default: return 0;
    }
    if (sc >= 0 && sc < 512) return (int32_t)g_keys[sc];
    return 0;
}

float bb_mouse_x(void) { return g_mouse_x; }
float bb_mouse_y(void) { return g_mouse_y; }
uint32_t bb_mouse_buttons(void) { return g_mouse_buttons; }

void bb_window_shutdown(void) {
    if (g_texture) { SDL_DestroyTexture(g_texture); g_texture = NULL; }
    if (g_renderer) { SDL_DestroyRenderer(g_renderer); g_renderer = NULL; }
    if (g_window) { SDL_DestroyWindow(g_window); g_window = NULL; }
    g_sdl_video_ok = 0;
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

// ---------------------------------------------------------------------------
// SDL3 Procedural Audio Stream
// ---------------------------------------------------------------------------

static SDL_AudioStream *g_audio_stream = NULL;
static int32_t g_audio_ok = 0;

int32_t bb_audio_init(void) {
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        return -1;
    }
    SDL_AudioSpec spec;
    spec.format = SDL_AUDIO_S16;
    spec.channels = 1;
    spec.freq = 22050;
    g_audio_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (!g_audio_stream) {
        return -2;
    }
    SDL_ResumeAudioStreamDevice(g_audio_stream);
    g_audio_ok = 1;
    return 0;
}

void bb_audio_tone(float freq_hz, int32_t duration_ms, float volume) {
    if (!g_audio_ok || !g_audio_stream || freq_hz <= 20.0f || duration_ms <= 0) return;
    if (duration_ms > 1000) duration_ms = 1000;
    if (volume < 0.0f) volume = 0.0f;
    if (volume > 1.0f) volume = 1.0f;
    const int rate = 22050;
    int samples = (rate * duration_ms) / 1000;
    int16_t *buf = (int16_t *)malloc((size_t)samples * sizeof(int16_t));
    if (!buf) return;
    for (int i = 0; i < samples; i++) {
        float t = (float)i / (float)rate;
        float env = 1.0f - ((float)i / (float)samples);
        if (i < 64) env *= (float)i / 64.0f;
        float s = sinf(6.2831853f * freq_hz * t) * env * volume;
        buf[i] = (int16_t)(s * 24000.0f);
    }
    SDL_PutAudioStreamData(g_audio_stream, buf, samples * (int)sizeof(int16_t));
    free(buf);
}

void bb_audio_shutdown(void) {
    if (g_audio_stream) {
        SDL_DestroyAudioStream(g_audio_stream);
        g_audio_stream = NULL;
    }
    g_audio_ok = 0;
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

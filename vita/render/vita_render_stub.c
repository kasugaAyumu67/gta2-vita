/*
 * Phase 1 stand-in for the Vulkan renderer (port/src/render/{gbh,vid,bloom}.c, not built on the Vita).
 * Every function the rest of the port calls is defined here with the same signature, so the port library links.
 * Nothing is drawn: the vitaGL renderer (phase 3) replaces this file. MIT, see CREDITS.md.
 */
#include "wr.h"
#include "wr_vk_vita.h"
#include "render/gta2_render.h"   /* the gta2_gfx type and g_gfx */
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* ---- gbh: the draw API the game and the port use ---- */
void gbh_alpha_scale(float s) { (void)s; }
uint32_t gbh_blood_rgba(void) { return 0; }
int gbh_camera_z(float *z) { (void)z; return 0; }
void gbh_daynight_world_end(void) {}
void gbh_fog_veil(uint32_t rgba) { (void)rgba; }
void gbh_force_colour(uint32_t rgba) { (void)rgba; }
void gbh_ground_strip(float ax, float ay, float az, float bx, float by, float bz, float w, float v0, float v1,
                      int stage, uint32_t rgba)
{
    (void)ax; (void)ay; (void)az; (void)bx; (void)by; (void)bz; (void)w; (void)v0; (void)v1; (void)stage; (void)rgba;
}
void gbh_map_sprite(void *tex, float x, float y, float z, float w, float h, float rot, uint32_t rgba, int lit)
{
    (void)tex; (void)x; (void)y; (void)z; (void)w; (void)h; (void)rot; (void)rgba; (void)lit;
}
void *gbh_port_atlas_create(const uint32_t *rgba, uint32_t w, uint32_t h) { (void)rgba; (void)w; (void)h; return NULL; }
void gbh_port_atlas_disc(void *atlas, float x, float y, float rad, float uc, float vc, float ur, uint32_t rgba)
{
    (void)atlas; (void)x; (void)y; (void)rad; (void)uc; (void)vc; (void)ur; (void)rgba;
}
void gbh_port_atlas_free(void *atlas) { (void)atlas; }
void gbh_port_atlas_quad(void *atlas, float x, float y, float w, float h, float u0, float v0, float u1, float v1,
                         uint32_t rgba, int additive)
{
    (void)atlas; (void)x; (void)y; (void)w; (void)h; (void)u0; (void)v0; (void)u1; (void)v1; (void)rgba; (void)additive;
}
int gbh_port_atlas_quad4(void *atlas, const float *xy, float u0, float v0, float u1, float v1, uint32_t rgba)
{
    (void)atlas; (void)xy; (void)u0; (void)v0; (void)u1; (void)v1; (void)rgba;
    return 0;
}
void gbh_port_image(const uint32_t *rgba, uint32_t iw, uint32_t ih, float x, float y, float w, float h)
{
    (void)rgba; (void)iw; (void)ih; (void)x; (void)y; (void)w; (void)h;
}
void gbh_port_rect(float x, float y, float w, float h, uint32_t rgba) { (void)x; (void)y; (void)w; (void)h; (void)rgba; }
int gbh_port_tex_colours(uint32_t va, uint32_t *fill, uint32_t *edge)
{
    (void)va;
    if (fill) *fill = 0;
    if (edge) *edge = 0;
    return 0;
}
void gbh_puff(float x, float y, float z, float size, float rot, uint32_t rgba)
{
    (void)x; (void)y; (void)z; (void)size; (void)rot; (void)rgba;
}
void gbh_streak(float ax, float ay, float az, float bx, float by, float bz, float width, uint32_t rgba)
{
    (void)ax; (void)ay; (void)az; (void)bx; (void)by; (void)bz; (void)width; (void)rgba;
}
void gbh_synth_add(float x, float y, float z, float r, float g, float b, float intensity, float radius, float dx,
                   float dy, float dz, float cosc)
{
    (void)x; (void)y; (void)z; (void)r; (void)g; (void)b; (void)intensity; (void)radius; (void)dx; (void)dy; (void)dz;
    (void)cosc;
}
int gbh_view_rect(float z, float r[4]) { (void)z; (void)r; return 0; }
void gbh_world_light(float rgb[3]) { (void)rgb; }

/* ---- gfx / video window ---- */
void gfx_apply_vsync(int on) { (void)on; }
void gfx_apply_window(void) {}
void gfx_show_frame_bgrx(const uint8_t *px, uint32_t w, uint32_t h, uint32_t pitch) { (void)px; (void)w; (void)h; (void)pitch; }
int gta2_display_refresh_mhz(void) { return 60000; }   /* 60 Hz, in milli-hertz */
uint64_t gta2_frames_presented(void) { return 0; }
int gta2_game_centre(float *x, float *y) { (void)x; (void)y; return 0; }
int gta2_present_vsync(void) { return 1; }
void gta2_register_renderer(void) {}
void gta2_register_video(void) {}

/* ---- slang shader pass: none on the Vita ---- */
void sp_set_param(const char *name, float value) { (void)name; (void)value; }
void sp_set_preset(const char *path) { (void)path; }
int sp_status(void) { return 0; }

/* ---- performance overlay (winrecomp vk/wr_overlay.c draws it; the Vita build keeps the state and the text) ---- */
static int g_perf_mask;

void wr_overlay_set(int mask) { g_perf_mask = mask & WR_PERF_ALL; }
int wr_overlay_get(void) { return g_perf_mask; }
int wr_overlay_parse(const char *v)
{
    /* "fps+frametime", "all", "off" */
    if (!v || !*v || !strcmp(v, "off"))
        return 0;
    if (!strcmp(v, "all"))
        return WR_PERF_ALL;
    int m = 0;
    char buf[64];
    strncpy(buf, v, sizeof buf - 1);
    buf[sizeof buf - 1] = '\0';
    for (char *t = strtok(buf, "+"); t; t = strtok(NULL, "+")) {
        if (!strcmp(t, "fps"))
            m |= WR_PERF_FPS;
        else if (!strcmp(t, "frametime"))
            m |= WR_PERF_FRAMETIME;
        else if (!strcmp(t, "speed"))
            m |= WR_PERF_SPEED;
    }
    return m;
}
void wr_overlay_format(int mask, char *out, size_t cap)
{
    if (!out || !cap)
        return;
    out[0] = '\0';
    if (!mask) {
        strncpy(out, "off", cap - 1);
        out[cap - 1] = '\0';
        return;
    }
    if ((mask & WR_PERF_ALL) == WR_PERF_ALL) {
        strncpy(out, "all", cap - 1);
        out[cap - 1] = '\0';
        return;
    }
    const char *names[3] = {"fps", "frametime", "speed"};
    const int bits[3] = {WR_PERF_FPS, WR_PERF_FRAMETIME, WR_PERF_SPEED};
    for (int i = 0; i < 3; i++)
        if (mask & bits[i]) {
            if (out[0])
                strncat(out, "+", cap - strlen(out) - 1);
            strncat(out, names[i], cap - strlen(out) - 1);
        }
}
void wr_overlay_game_tick(void) {}

/* ---- globals and functions the port reads from the renderer; Vita: no renderer state yet ---- */
#include "post/wr_post.h"
#include <unistd.h>
gta2_gfx g_gfx;
float g_port_quad_scale = 1.0f, g_port_quad_tint = 1.0f, g_port_quad_alpha = 1.0f;
int wr_post_shader_params(WrPostShaderParam *out, int max, unsigned *gen)
{
    (void)out; (void)max; (void)gen;
    return 0;
}
void wr_vk_surface_background(int bg) { (void)bg; }

/* libc calls the Vita does not provide (the game restarts itself only on desktop) */
int dup2(int oldfd, int newfd) { (void)oldfd; (void)newfd; return -1; }
int execv(const char *path, char *const argv[]) { (void)path; (void)argv; return -1; }

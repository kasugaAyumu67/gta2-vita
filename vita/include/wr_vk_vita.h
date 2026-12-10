/* Vita (phase 1): the performance-overlay API that winrecomp declares in vk/wr_vk.h. That header needs Vulkan, so
 * the Vita build includes this one instead. The functions are in vita/render/vita_render_stub.c. MIT, see CREDITS.md. */
#ifndef GTA2_VITA_WR_VK_VITA_H
#define GTA2_VITA_WR_VK_VITA_H

#include <stddef.h>

enum { WR_PERF_FPS = 1, WR_PERF_FRAMETIME = 2, WR_PERF_SPEED = 4, WR_PERF_ALL = 7 };
void wr_overlay_set(int mask);
int  wr_overlay_get(void);
int  wr_overlay_parse(const char *v);
void wr_overlay_format(int mask, char *out, size_t cap);
void wr_overlay_game_tick(void);

#endif

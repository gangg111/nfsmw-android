/* nfs_widescreen.h - wide-display HUD/FOV geometry (see widescreen.c). */
#ifndef NFS_WIDESCREEN_H
#define NFS_WIDESCREEN_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* Kept for the shared host interface (no data file needed for NFSU1 yet). */
void nfs_widescreen_init(const char* game_root);
/* Display width/height (> 4:3 turns the fix on: render size widened, 3D FOV
 * corrected); 0 keeps the original 4:3 game. */
void nfs_widescreen_set_display_aspect(float aspect);
/* The game's render size; call before its HUD draws and on every change. */
void nfs_widescreen_set_resolution(unsigned width, unsigned height);
/* Current window (any orientation): the game's resolution option is a share of it. */
void nfs_widescreen_set_display_size(unsigned width, unsigned height);
/* Size of the game's resolution option index (0..5) on the current window; 0 if unknown. */
int nfs_widescreen_resolution_size(unsigned index, unsigned* width, unsigned* height);
/* Guest heap allocation for host-made guest data (host runtime provides it). */
uint32_t nfs_guest_alloc(uint32_t bytes);
/* Touch hosts (Android): the mouse cursor is handed out in front-end units,
 * so its clamp spans the wide HUD space (see nfs_widescreen_hud_pos_x). */
void nfs_frontend_cursor_units(int on);
/* fHudPosX: the FE/HUD centre; the visible FE space is 320 -/+ this value. */
float nfs_widescreen_hud_pos_x(void);
/* HUD offset entries loaded from the .dat (0: elements keep 4:3 anchors). */
int nfs_widescreen_hud_entries(void);
/* Vertical offset (480-line HUD units, negative = up) added to the minimap. */
void nfs_widescreen_set_minimap_offset(float dy);
/* Game frame pacing (the game caps itself at 60): fps >= 30 replaces its 1/60 s
 * frame time; 0 keeps the original. apply() re-asserts it once per frame,
 * since the game re-sets 1/60 on mode changes. */
void nfs_widescreen_set_frame_rate(unsigned fps);
void nfs_widescreen_apply_frame_rate(void);
/* The player's HUD layout (widescreen.c): each corner zone's move (dx, dy per zone, HUD units), and the
 * zones' boxes as drawn (x0 y0 x1 y1 from the screen centre; x0 > x1 for an empty zone) with the name of
 * the HUD package on screen ("" outside a race). */
void nfs_hud_set_zone_offsets(const float* dxdy);
/* out[28]: the four corner zones' boxes, the minimap's tap target (x0 > x1: none), then the top and bottom
 * centre zones' boxes, from the HUD centre. dxdy: 12 floats (corners, then top and bottom centre). */
void nfs_hud_layout(float* out,char* mode,unsigned size);
/* A HUD package was on screen at the last Present (nonzero); in the world without one, a race intro
 * (NIS) or a loading screen is playing. Game thread. */
int nfs_hud_on_screen(void);

#ifdef __cplusplus
}
#endif
#endif

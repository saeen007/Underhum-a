/* SPDX-License-Identifier: GPL-3.0-or-later
 * UNDERHUM for the M-VAVE FM-1. Built on fm1-base (MPL-2.0).
 * This header is the app's half of the contract with the platform (device/unity.c, host/plat_host.c). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_BIG_FONT FONT_M              /* the name as it starts: FONT_L would be 20 KB for one word */
#define APP_SYS_TEXT                     /* the platform's own screens write with FONT_S and FONT_M (app.c): FONT_B was 9 KB for one line */
#define APP_NAME "UNDERHUM"
#define APP_SPLASH_RGB RGB(255, 150, 60)
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_CANVAS_PX (240u * 240u)      /* the canvas is the whole picture */

enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u}

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

#define APP_HOST_EXPECT                  /* the simulator's checks: app_expect in app.c */
int app_expect(const char *what, int *got);

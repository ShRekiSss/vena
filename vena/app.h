/* SPDX-License-Identifier: MPL-2.0 */
/* VENA 1.0: a pocket venous mechanism for the M-VAVE FM-1, in the look of
 * ANAL AUDIO. 2-operator FM voice, 32 presets (KICK / BASS / LEAD / SCRATCH /
 * FX / KIT), four projects, 10 pages, 16x16 step sequencer, arpeggiator, FX,
 * a Winamp-flavoured home screen and the ANAL TOOL joke page. */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "VENA"
#define APP_TAGLINE "venous mechanism 1.0"
#define APP_SPLASH_RGB RGB(255, 42, 26)   /* blood red: the VENA accent */
#define APP_SPLASH
#define APP_PALETTE 5u                   /* gfx.c PALETTES: VENA (bone on grunge black) */
#define APP_BLOCK 256u
#define APP_TOUCH
#define APP_BLE_AT_BOOT (!vena_ble_off())
int vena_ble_off(void);

enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u}

#define APP_FILE_OBJS {{OBJ_SETTINGS, PLAT_FK_SETTINGS, PLAT_FF_READ | PLAT_FF_WRITE, "vena-settings"}}
int app_file_busy(void);
void app_file_changed(uint32_t obj);

void app_init(void);
void app_splash(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);

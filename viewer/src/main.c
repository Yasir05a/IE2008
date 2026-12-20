/* IE2008 SMART V4 - replace viewer/src/main.c in full. Based on working V3. */
#include "ntx_pack.h"

#include <graphx.h>
#include <keypadc.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <tice.h>
#include <sys/timers.h>
#include <tex/tex.h>

#define COL_BG 255
#define COL_FG 0
#define COL_AA_LIGHT 254
#define COL_AA_DARK 247
#define UI_COL_BG 248
#define UI_COL_PANEL 249
#define UI_COL_HEADER 250
#define UI_COL_SEL 251
#define UI_COL_ACCENT 252
#define UI_COL_BORDER 253
#define RENDERER_SLAB_SIZE ((size_t)20 * 1024)

typedef struct
{
	uint16_t note_index;
	uint16_t chunk_index;
} ChunkMenuItem;

static void setup_menu_palette(void)
{
	gfx_palette[UI_COL_BG] = gfx_RGBTo1555(240, 242, 246);
	gfx_palette[UI_COL_PANEL] = gfx_RGBTo1555(224, 229, 236);
	gfx_palette[UI_COL_HEADER] = gfx_RGBTo1555(40, 68, 96);
	gfx_palette[UI_COL_SEL] = gfx_RGBTo1555(173, 196, 235);
	gfx_palette[UI_COL_ACCENT] = gfx_RGBTo1555(245, 177, 66);
	gfx_palette[UI_COL_BORDER] = gfx_RGBTo1555(130, 150, 170);
}

static void print_limited(const char* text, int max_chars)
{
	if (!text || max_chars <= 0)
		return;
	char buf[80];
	int n = 0;
	while (text[n] && n < max_chars && n < (int)(sizeof(buf) - 1))
	{
		buf[n] = text[n];
		n++;
	}
	buf[n] = '\0';
	if (text[n] && n >= 3 && n < (int)(sizeof(buf) - 1))

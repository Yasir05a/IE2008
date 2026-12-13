/* NOTES FAST V3 - replace viewer/src/main.c in full. */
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
	{
		buf[n - 3] = '.';
		buf[n - 2] = '.';
		buf[n - 1] = '.';
	}
	gfx_PrintString(buf);
}

static bool require_fontpacks(TeX_Font* out_main, TeX_Font* out_script)
{
	const bool main_loaded = tex_font_open(out_main, "TeXFonts");
	const bool script_loaded = tex_font_open(out_script, "TeXScrpt");
	if (main_loaded && script_loaded)
		return true;

	gfx_FillScreen(COL_BG);
	gfx_SetTextFGColor(COL_FG);
	gfx_SetTextXY(4, 10);
	gfx_PrintString("Missing or invalid fonts");
	gfx_SetTextXY(4, 24);
	if (!main_loaded)
		gfx_PrintString("- TeXFonts.8xv");
	gfx_SetTextXY(4, 34);
	if (!script_loaded)
		gfx_PrintString("- TeXScrpt.8xv");
	gfx_SetTextXY(4, 54);
	gfx_PrintString("Update NOTES_BUNDLE.8xg");
	gfx_SetTextXY(4, 68);
	gfx_PrintString("Press CLEAR");
	gfx_SwapDraw();

	while (true)
	{
		kb_Scan();
		if (kb_Data[6] & kb_Clear)
			break;
	}
	return false;
}

static bool build_chunk_menu(const NtxIndex* idx, ChunkMenuItem** out_items, uint16_t* out_count)
{

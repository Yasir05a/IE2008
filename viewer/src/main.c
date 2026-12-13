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


/* Navigation is polled every 20 ms while idle. Redraw only on changes.
 * Repeats start after roughly 260 ms, then speed up while held.
 * Rendering time is additional on physical hardware. */
#define NAV_POLL_MS 20
#define NAV_FIRST_REPEAT 13
#define NAV_FAST_AFTER 35

typedef enum {
    NAV_NONE, NAV_UP, NAV_DOWN, NAV_LEFT, NAV_RIGHT,
    NAV_TOP, NAV_BOTTOM
} NavAction;

typedef struct {
    NavAction previous;
    unsigned ticks;
} NavRepeat;

static NavAction read_navigation(void)
{
    const bool second = (kb_Data[1] & kb_2nd) != 0;
    const unsigned keys = kb_Data[7];
    if (keys & kb_Up)
        return second ? NAV_TOP : NAV_UP;
    if (keys & kb_Down)
        return second ? NAV_BOTTOM : NAV_DOWN;
    if (keys & kb_Left)
        return NAV_LEFT;
    if (keys & kb_Right)
        return NAV_RIGHT;
    return NAV_NONE;
}

static bool nav_fire(NavRepeat* repeat, NavAction action)
{
    if (action == NAV_NONE)
    {
        repeat->previous = NAV_NONE;
        repeat->ticks = 0;
        return false;
    }
    if (action != repeat->previous)
    {
        repeat->previous = action;
        repeat->ticks = 0;
        return true;
    }
    if (repeat->ticks < 60000u)
        ++repeat->ticks;
    else
        repeat->ticks = NAV_FAST_AFTER + 1;
    if (action == NAV_TOP || action == NAV_BOTTOM)
        return false;
    if (repeat->ticks < NAV_FIRST_REPEAT)
        return false;
    const unsigned interval = repeat->ticks >= NAV_FAST_AFTER ? 2 : 4;
    return ((repeat->ticks - NAV_FIRST_REPEAT) % interval) == 0;
}

static int clamp_position(int value, int maximum)
{
    if (value < 0)
        return 0;
    return value > maximum ? maximum : value;
}

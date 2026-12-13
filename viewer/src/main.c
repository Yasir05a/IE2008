/* IE2008 NOTES FAST V2 - COMPLETE REPLACEMENT FOR viewer/src/main.c */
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


/* FAST V2: navigation is shared by the reader and the menu. */
#define NAV_POLL_MS 20
#define NAV_FIRST_REPEAT 13u
#define NAV_FAST_AFTER 35u

typedef struct {
    unsigned previous;
    unsigned ticks;
} NavRepeat;

/* Return the new, bounded scroll position (or menu selection).
 * Poll after kb_Scan(). Each fresh press is handled immediately.
 * Holding a key repeats; 2nd+Up/Down goes directly to either end. */
static int nav_update(NavRepeat* repeat, int position, int maximum,
                      int normal_step, int fast_step, int page)
{
    const unsigned keys = (unsigned)kb_Data[7];
    const bool second = (kb_Data[1] & kb_2nd) != 0;
    unsigned action = 0;
    if (keys & kb_Up)
        action = second ? 5u : 1u;
    else if (keys & kb_Down)
        action = second ? 6u : 2u;
    else if (keys & kb_Left)
        action = 3u;
    else if (keys & kb_Right)
        action = 4u;

    if (action == 0u)
    {
        repeat->previous = 0u;
        repeat->ticks = 0u;
        return position;
    }
    if (action != repeat->previous)
    {
        repeat->previous = action;
        repeat->ticks = 0u;
    }
    else
    {
        /* Stay in fast-repeat mode even when held for a long time. */
        if (repeat->ticks >= 60000u)
            repeat->ticks = NAV_FAST_AFTER;
        else
            ++repeat->ticks;
        if (action >= 5u || repeat->ticks < NAV_FIRST_REPEAT)
            return position;
        const unsigned interval = repeat->ticks >= NAV_FAST_AFTER ? 2u : 4u;
        if ((repeat->ticks - NAV_FIRST_REPEAT) % interval != 0u)
            return position;
    }
    const int step = repeat->ticks >= NAV_FAST_AFTER ? fast_step : normal_step;
    switch (action)
    {
        case 1u: return position < step ? 0 : position - step;
        case 2u: return maximum - position < step ? maximum : position + step;
        case 3u: return position < page ? 0 : position - page;
        case 4u: return maximum - position < page ? maximum : position + page;
        case 5u: return 0;
        case 6u: return maximum;
        default: return position;
    }
}

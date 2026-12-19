#pragma once
// One translation unit per card. The public base owns the patch, voice
// allocator, ADSR, post-voice gain, LFOs and selected effect instance.
#define STR0(x) #x
#define STR(x) STR0(x)
extern "C" const Op1fCard CARD OP1F_NAMED(STR(CARD));
static volatile unsigned place, shown;
#ifdef KIND_SEQUENCER
namespace dice { static void cancelGesture(); }
#endif
extern "C" void visible(unsigned where, unsigned how) OP1F_NAMED("visible");
extern "C" void visible(unsigned where, unsigned how) {
#ifdef KIND_SEQUENCER
    // A panel can be covered and restored between display callbacks.
    if (!(how & OP1F_SHOWN_UP) || (how & (OP1F_SHOWN_OFF | OP1F_SHOWN_COVERED)))
        dice::cancelGesture();
#endif
    place = where;
    shown = how;
}

#include "dice_field.h"
static void center(void *canvas, int x, int y, const char *text, unsigned color, int size) {
    int len = 0;
    while (text[len])
        ++len;
    op1f_paint_text(canvas, x - len * 3 * size, y, text, color, size);
}
static void number(char *s, int n) {
    if (n < 0) {
        *s++ = '-';
        n = -n;
    }
    int h = 0, t = 0;
    while (n >= 100) {
        ++h;
        n -= 100;
    }
    while (n >= 10) {
        ++t;
        n -= 10;
    }
    if (h)
        *s++ = '0' + h;
    if (t || h)
        *s++ = '0' + t;
    *s++ = '0' + n;
    *s = 0;
}
#include "dice_page.h"
extern "C" void draw(const Op1fFrame *f) OP1F_NAMED("draw");
extern "C" void draw(const Op1fFrame *f) {
    static int ready;
    if (f->bytes < 40)
        return;
    if (!ready)
        ready = op1f_page_stand_in(&CARD, 0, 0);
    dice::storage(f);
    if (f->page != &CARD || !(shown & OP1F_SHOWN_UP)) dice::away();
    if (f->page != &CARD || !f->canvas || !(shown & OP1F_SHOWN_UP))
        return;
    dice::visual = op1f_option(&CARD, 0) == 1;
    if (dice::visual && !(shown & (OP1F_SHOWN_COVERED | OP1F_SHOWN_OFF)))
        dice::updateVisual();
    dice::paintPage(f);
}

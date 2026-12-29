/* SPDX-FileCopyrightText: 2026 The NewGUI Authors
 *
 * SPDX-License-Identifier: MIT
 */

/* Shows the controls of the browser Mothra (its library libpanel). */
/* Plan 9's headers need this order */
/* clang-format off */
#include <u.h>
#include <libc.h>
#include <draw.h>
#include <event.h>
#include "panel.h"
/* clang-format on */

static Panel* roots[64];
static int nroots;

static void nop(Panel*, int) {}
static void nop3(Panel*, int, int) {}
static void nop4(Panel*, int, int, int) {}
static void nope(Panel*, char*) {}
static char* names[] = {"One",   "Two",   "Three", "Four", "Five", "Six",
                        "Seven", "Eight", "Nine",  "Ten",  nil};
static char* item(Panel*, int i) { return i >= 0 && i < 10 ? names[i] : nil; }

static Rectangle places[64];

static Panel* place(int x, int y, int w, int h, Panel* p) {
  places[nroots] = Rect(x, y, x + w, y + h);
  roots[nroots++] = p;
  return p;
}

static void redraw(void) {
  int i;
  draw(screen, screen->r, display->white, nil, ZP);
  for (i = 0; i < nroots; i++) {
    plpack(roots[i], rectaddpt(places[i], screen->r.min));
    pldraw(roots[i], screen);
  }
  flushimage(display, 1);
}

void eresized(int new) {
  if (new && getwindow(display, Refnone) < 0) {
    sysfatal("getwindow: %r");
  }
  redraw();
}

void main(void) {
  Panel *p, *g, *list, *bar;
  Event e;
  int i;

  if (initdraw(nil, nil, "panels") < 0) {
    sysfatal("initdraw: %r");
  }
  einit(Emouse | Ekeyboard);
  plinit();
  place(20, 20, 80, 22, plbutton(nil, FILLX | FILLY | EXPAND, "Button", nop));
  place(120, 20, 80, 22, plbutton(nil, FILLX | FILLY | EXPAND, "Button", nop));
  place(20, 60, 90, 22,
        plcheckbutton(nil, FILLX | FILLY | EXPAND, "Check", nop3));
  p = place(120, 60, 90, 22,
            plcheckbutton(nil, FILLX | FILLY | EXPAND, "Check", nop3));
  plsetbutton(p, 1);
  place(220, 60, 90, 22,
        plradiobutton(nil, FILLX | FILLY | EXPAND, "Radio", nop3));
  p = place(320, 60, 90, 22,
            plradiobutton(nil, FILLX | FILLY | EXPAND, "Radio", nop3));
  plsetbutton(p, 1);
  place(20, 100, 160, 22,
        plentry(nil, FILLX | FILLY | EXPAND, 100, "Entry", nope));
  p = place(200, 100, 160, 22,
            plentry(nil, FILLX | FILLY | EXPAND, 100, "Entry", nope));
  plgrabkb(p);
  p = place(20, 140, 160, 22,
            plslider(nil, FILLX | FILLY | EXPAND, Pt(100, 16), nop4));
  plsetslider(p, 40, 100);
  place(200, 140, 160, 22, pllabel(nil, FILLX | FILLY | EXPAND, "Label"));
  g = place(20, 180, 160, 100, plframe(nil, FILLX | FILLY | EXPAND));
  pllabel(g, PACKN | FILLX, "Frame");
  g = place(200, 180, 160, 100, plgroup(nil, FILLX | FILLY | EXPAND));
  bar = plscrollbar(g, PACKW | FILLY);
  list = pllist(g, PACKW | EXPAND | FILLX | FILLY, item, 4, nop3);
  plscroll(list, nil, bar);
  redraw();
  for (;;) {
    switch (event(&e)) {
      case Ekeyboard:
        if (e.kbdc == 'q') {
          exits(nil);
        }
        plkeyboard(e.kbdc);
        break;
      case Emouse:
        for (i = 0; i < nroots; i++) {
          plmouse(roots[i], &e.mouse);
        }
        break;
    }
    flushimage(display, 1);
  }
}

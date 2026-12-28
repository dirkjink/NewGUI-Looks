/* SPDX-FileCopyrightText: 2026 The NewGUI Authors
 *
 * SPDX-License-Identifier: MIT
 */

/* Shows the controls of Plan 9's library libcontrol. */
/* Plan 9's headers need this order */
/* clang-format off */
#include <u.h>
#include <libc.h>
#include <thread.h>
#include <draw.h>
#include <mouse.h>
#include <keyboard.h>
#include <control.h>
/* clang-format on */

void resizecontrolset(Controlset* cs) {
  if (getwindow(display, Refnone) < 0) {
    sysfatal("getwindow: %r");
  }
  draw(screen, screen->r, display->white, nil, ZP);
  chanprint(cs->ctl, "show");
}

static void place(Control* c, int x, int y, int w, int h) {
  x += screen->r.min.x;
  y += screen->r.min.y;
  chanprint(c->controlset->ctl, "%q rect %d %d %d %d\n%q show", c->name, x, y,
            x + w, y + h, c->name);
}

void threadmain(int, char**) {
  Controlset* cs;
  Control* c;
  int i;
  char name[16];

  if (initdraw(nil, nil, "controls") < 0) {
    sysfatal("initdraw: %r");
  }
  initcontrols();
  draw(screen, screen->r, display->white, nil, ZP);
  cs = newcontrolset(screen, nil, nil, nil);
  cs->clicktotype = 1;
  for (i = 0; i < 2; i++) {
    sprint(name, "tb%d", i);
    c = createtextbutton(cs, name);
    chanprint(cs->ctl,
              "%q border 1\n%q align center\n%q text Button\n%q value %d", name,
              name, name, name, i);
    place(c, 20 + 100 * i, 20, 80, 22);
    activate(c);
    sprint(name, "b%d", i);
    c = createbutton(cs, name);
    chanprint(cs->ctl, "%q border 1\n%q value %d", name, name, i);
    place(c, 220 + 40 * i, 20, 22, 22);
    activate(c);
    sprint(name, "e%d", i);
    c = createentry(cs, name);
    chanprint(cs->ctl, "%q border 1\n%q value Entry", name, name);
    place(c, 20 + 180 * i, 60, 160, 22);
    activate(c);
  }
  c = createslider(cs, "sl");
  chanprint(cs->ctl,
            "sl border 1\nsl orient hor\nsl max 100\nsl vis 10\nsl value 40");
  place(c, 20, 100, 160, 16);
  activate(c);
  c = createslider(cs, "sv");
  chanprint(cs->ctl, "sv border 1\nsv max 100\nsv vis 30\nsv value 20");
  place(c, 200, 100, 16, 100);
  activate(c);
  c = createtext(cs, "tx");
  chanprint(cs->ctl,
            "tx border 1\ntx add One\ntx add Two\ntx add Three\ntx select 1 1");
  place(c, 240, 100, 120, 80);
  activate(c);
  createtextbutton(cs, "t1");
  chanprint(
      cs->ctl,
      "t1 border 1\nt1 text General\nt1 align center\nt1 size 80 22 80 22");
  createtextbutton(cs, "t2");
  chanprint(cs->ctl,
            "t2 border 1\nt2 text Other\nt2 align center\nt2 size 80 22 80 22");
  createlabel(cs, "l1");
  chanprint(cs->ctl, "l1 value Content\nl1 size 100 60 500 500");
  createlabel(cs, "l2");
  chanprint(cs->ctl, "l2 value Other\nl2 size 100 60 500 500");
  c = createtab(cs, "tab");
  chanprint(cs->ctl,
            "tab add t1 l1 t2 l2\ntab border 1\ntab separation 1\ntab value 0");
  place(c, 20, 220, 200, 90);
  activate(c);
  for (;;) {
    sleep(1000);
  }
}

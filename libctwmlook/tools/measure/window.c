/* SPDX-FileCopyrightText: 2026 The NewGUI Authors
 *
 * SPDX-License-Identifier: MIT */

/* Shows a white window of 300 x 200 for the window manager to frame.
 * Usage: window <x> <y> <title> [transient] */

#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include <stdlib.h>
#include <string.h>

int main(int argc, char** argv) {
  Display* display = XOpenDisplay(NULL);
  if (display == NULL || argc < 4) {
    return 1;
  }
  const int screen = DefaultScreen(display);
  const Window root = DefaultRootWindow(display);
  XSizeHints hints = {.flags = USPosition | USSize,
                      .x = atoi(argv[1]),
                      .y = atoi(argv[2]),
                      .width = 300,
                      .height = 200};
  const Window window = XCreateSimpleWindow(
      display, root, hints.x, hints.y, 300, 200, 0, BlackPixel(display, screen),
      WhitePixel(display, screen));
  XSetStandardProperties(display, window, argv[3], argv[3], None, argv, argc,
                         &hints);
  if (argc > 4 && strcmp(argv[4], "transient") == 0) {
    XSetTransientForHint(display, window, root);
  }
  XMapWindow(display, window);
  for (;;) {
    XEvent event;
    XNextEvent(display, &event);
  }
}

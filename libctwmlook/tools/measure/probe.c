/* SPDX-FileCopyrightText: 2026 The NewGUI Authors
 *
 * SPDX-License-Identifier: MIT */

/* Moves and presses the mouse and takes pictures of the screen, as standard
 * input says, one command a line:
 *   move <x> <y> | press <button> | release <button> | wait <ms>
 *   shot <file>    writes the screen as PPM */

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XTest.h>

#include <stdio.h>
#include <string.h>
#include <unistd.h>

static int shot(Display* display, const char* path) {
  const int screen = DefaultScreen(display);
  const int width = DisplayWidth(display, screen);
  const int height = DisplayHeight(display, screen);
  XImage* image =
      XGetImage(display, DefaultRootWindow(display), 0, 0, (unsigned)width,
                (unsigned)height, AllPlanes, ZPixmap);
  FILE* file = fopen(path, "wb");
  if (image == NULL || file == NULL) {
    return 1;
  }
  fprintf(file, "P6\n%d %d\n255\n", width, height);
  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      const unsigned long pixel = XGetPixel(image, x, y);
      fputc((int)(pixel >> 16 & 0xFF), file);
      fputc((int)(pixel >> 8 & 0xFF), file);
      fputc((int)(pixel & 0xFF), file);
    }
  }
  XDestroyImage(image);
  return fclose(file);
}

int main(void) {
  Display* display = XOpenDisplay(NULL);
  char line[256];
  if (display == NULL) {
    return 1;
  }
  /* ctwm keeps the server to itself while it moves or resizes a window */
  XTestGrabControl(display, True);
  while (fgets(line, sizeof line, stdin) != NULL) {
    char path[200];
    int x = 0;
    int y = 0;
    if (sscanf(line, "move %d %d", &x, &y) == 2) {
      XTestFakeMotionEvent(display, -1, x, y, CurrentTime);
    } else if (sscanf(line, "press %d", &x) == 1) {
      XTestFakeButtonEvent(display, (unsigned)x, True, CurrentTime);
    } else if (sscanf(line, "release %d", &x) == 1) {
      XTestFakeButtonEvent(display, (unsigned)x, False, CurrentTime);
    } else if (sscanf(line, "wait %d", &x) == 1) {
      usleep((unsigned)x * 1000);
    } else if (sscanf(line, "shot %199s", path) == 1) {
      if (shot(display, path) != 0) {
        return 1;
      }
    }
    XSync(display, False);
  }
  XCloseDisplay(display);
  return 0;
}

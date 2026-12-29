/* SPDX-FileCopyrightText: 2026 The NewGUI Authors
 *
 * SPDX-License-Identifier: MIT
 *
 * Shows the controls of WINGs, the library of Window Maker, and its windows
 * and menus in every state, and takes pictures of them.
 *
 * Usage: controls <directory for the pictures>
 */

#include <WINGs/WINGs.h>
#include <WINGs/WINGsP.h>
#include <X11/Xutil.h>
#include <X11/extensions/XTest.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <unistd.h>

static Display *display;
static WMScreen *screen;
static const char *directory;

static double now(void) {
  struct timeval time;
  gettimeofday(&time, NULL);
  return time.tv_sec + time.tv_usec / 1e6;
}

/* Lets the program answer to what happens for that many seconds. */
static void spin(double seconds) {
  const double end = now() + seconds;
  while (now() < end) {
    while (XPending(display)) {
      XEvent event;
      WMNextEvent(display, &event);
      WMHandleEvent(&event);
    }
    W_CheckIdleHandlers();
    W_CheckTimerHandlers();
    usleep(5000);
  }
}

static void picture(const char *name) {
  char path[500];
  XImage *image;
  FILE *file;
  int x, y;
  const int width = DisplayWidth(display, 0);
  const int height = DisplayHeight(display, 0);
  spin(0.2);
  image = XGetImage(display, DefaultRootWindow(display), 0, 0, width, height,
                    AllPlanes, ZPixmap);
  snprintf(path, sizeof path, "%s/%s.ppm", directory, name);
  file = fopen(path, "wb");
  if (image == NULL || file == NULL) {
    fprintf(stderr, "no picture %s\n", path);
    exit(1);
  }
  fprintf(file, "P6 %d %d 255\n", width, height);
  for (y = 0; y < height; y++) {
    for (x = 0; x < width; x++) {
      /* red is the lowest byte of this server's pixels */
      const unsigned long pixel = XGetPixel(image, x, y);
      putc(pixel & 255, file);
      putc((pixel >> 8) & 255, file);
      putc((pixel >> 16) & 255, file);
    }
  }
  fclose(file);
  XDestroyImage(image);
}

static void move(int x, int y) {
  XTestFakeMotionEvent(display, 0, x, y, 0);
  XFlush(display);
  spin(0.1);
}

static void press(int button, int down) {
  XTestFakeButtonEvent(display, button, down, 0);
  XFlush(display);
  spin(0.1);
}

static void click(int button) {
  press(button, 1);
  press(button, 0);
}

/* A picture of the mouse over (x, y), and one with its button held there. */
static void both(const char *name, int x, int y) {
  char path[100];
  move(x, y);
  snprintf(path, sizeof path, "hover-%s", name);
  picture(path);
  press(1, 1);
  snprintf(path, sizeof path, "press-%s", name);
  picture(path);
}

/* Lets the button go where nothing happens. */
static void away(void) {
  move(900, 380);
  press(1, 0);
}

static WMWindow *window(const char *title, int x, int y, int width,
                        int height) {
  WMWindow *made = WMCreateWindow(screen, "measure");
  WMSetWindowTitle(made, (char *)title);
  WMSetWindowUserPosition(made, x, y);
  WMResizeWidget(made, width, height);
  return made;
}

static void place(WMWidget *widget, int x, int y, int width, int height) {
  WMMoveWidget(widget, x, y);
  WMResizeWidget(widget, width, height);
}

static const char *const words[] = {"One", "Two", "Three", "Four", "Five",
                                    "Six", "Seven", "Eight", "Nine", "Ten"};

static void buttons(WMWindow *parent) {
  int i;
  for (i = 0; i < 4; i++) { /* rest, on, disabled, on and disabled */
    WMButton *button = i & 1 ? WMCreateButton(parent, WBTPushOnPushOff)
                             : WMCreateCommandButton(parent);
    place(button, 10 + (i * 90), 10, 80, 24);
    WMSetButtonText(button, "Button");
    WMSetButtonSelected(button, i & 1);
    WMSetButtonEnabled(button, i < 2);
    button = WMCreateSwitchButton(parent);
    place(button, 10 + (i * 90), 44, 80, 20);
    WMSetButtonText(button, "Check");
    WMSetButtonSelected(button, i & 1);
    WMSetButtonEnabled(button, i < 2);
    button = WMCreateRadioButton(parent);
    place(button, 10 + (i * 90), 70, 80, 20);
    WMSetButtonText(button, "Radio");
    WMSetButtonSelected(button, i & 1);
    WMSetButtonEnabled(button, i < 2);
  }
}

static void choices(WMWindow *parent) {
  int i, k;
  for (i = 0; i < 3; i++) { /* a pop-up, a pull-down, a disabled one */
    WMPopUpButton *choice = WMCreatePopUpButton(parent);
    place(choice, 10 + (i * 120), 100, 110, 20);
    for (k = 0; k < 4; k++) {
      WMAddPopUpButtonItem(choice, (char *)words[k]);
    }
    WMSetPopUpButtonItemEnabled(choice, 2, False);
    WMSetPopUpButtonPullsDown(choice, i == 1);
    if (i == 1) {
      WMSetPopUpButtonText(choice, "Pull");
    } else {
      WMSetPopUpButtonSelectedItem(choice, 1);
    }
    WMSetPopUpButtonEnabled(choice, i != 2);
  }
}

static void fields(WMWindow *parent) {
  int i;
  for (i = 0; i < 3; i++) { /* rest, for the focus, disabled */
    WMTextField *field = WMCreateTextField(parent);
    place(field, 10 + (i * 120), 130, 110, 20);
    WMSetTextFieldText(field, "Text field");
    WMSetTextFieldEditable(field, i != 2);
  }
}

static void bars(WMWindow *parent) {
  int i;
  WMSlider *slider = WMCreateSlider(parent);
  WMProgressIndicator *progress = WMCreateProgressIndicator(parent);
  place(slider, 10, 162, 170, 16);
  WMSetSliderMinValue(slider, 0);
  WMSetSliderMaxValue(slider, 100);
  WMSetSliderValue(slider, 40);
  slider = WMCreateSlider(parent);
  place(slider, 345, 160, 16, 120);
  WMSetSliderMinValue(slider, 0);
  WMSetSliderMaxValue(slider, 100);
  WMSetSliderValue(slider, 40);
  place(progress, 190, 162, 140, 16);
  WMSetProgressIndicatorMinValue(progress, 0);
  WMSetProgressIndicatorMaxValue(progress, 100);
  WMSetProgressIndicatorValue(progress, 40);
  for (i = 0; i < 2; i++) { /* a groove and a ridge */
    WMFrame *frame = WMCreateFrame(parent);
    place(frame, 10 + (i * 165), 190, 155, 50);
    WMSetFrameTitle(frame, i ? "Ridge" : "Groove");
    WMSetFrameRelief(frame, i ? WRRidge : WRGroove);
  }
  for (i = 0; i < 2; i++) { /* across; with nothing to scroll */
    WMScroller *scroller = WMCreateScroller(parent);
    place(scroller, 10 + (i * 165), 252, 155, 20);
    WMSetScrollerArrowsPosition(scroller, WSAMaxEnd);
    WMSetScrollerParameters(scroller, 0.3F, i ? 1.0F : 0.4F);
  }
}

static void lists(WMWindow *parent) {
  int i, k;
  WMTabView *tabs = WMCreateTabView(parent);
  WMSplitView *split = WMCreateSplitView(parent);
  for (i = 0; i < 2; i++) { /* a list with much in it and one with little */
    WMList *list = WMCreateList(parent);
    place(list, 380 + (i * 130), 10, 120, 110);
    for (k = 0; k < (i ? 3 : 10); k++) {
      WMAddListItem(list, (char *)words[k]);
    }
    WMSelectListItem(list, 1);
  }
  place(tabs, 380, 130, 250, 100);
  for (i = 0; i < 3; i++) {
    WMFrame *page = WMCreateFrame(parent);
    WMTabViewItem *tab = WMCreateTabViewItemWithIdentifier(i);
    WMSetFrameRelief(page, WRFlat);
    WMSetTabViewItemView(tab, WMWidgetView(page));
    WMSetTabViewItemLabel(tab, (char *)words[i]);
    WMAddItemInTabView(tabs, tab);
    WMSetTabViewItemEnabled(tab, i != 2);
  }
  place(split, 380, 240, 250, 60);
  WMSetSplitViewVertical(split, True);
  for (i = 0; i < 2; i++) {
    WMFrame *part = WMCreateFrame(parent);
    WMSetFrameRelief(part, WRFlat);
    WMAddSplitViewSubview(split, WMWidgetView(part));
  }
}

static WMBrowser *browser;
static WMColorWell *well;

static void more(WMWindow *parent) {
  WMButton *flat = WMCreateCommandButton(parent);
  WMButton *hinted = WMCreateCommandButton(parent);
  WMButton *normal = WMCreateCommandButton(parent);
  browser = WMCreateBrowser(parent);
  well = WMCreateColorWell(parent);
  place(browser, 10, 10, 280, 120);
  WMSetBrowserTitled(browser, True);
  WMSetBrowserMaxVisibleColumns(browser, 2);
  place(well, 10, 140, 60, 30);
  place(flat, 80, 140, 80, 24);
  WMSetButtonText(flat, "Flat");
  WMSetButtonBordered(flat, False);
  place(hinted, 170, 140, 80, 24);
  WMSetButtonText(hinted, "Hint");
  WMSetBalloonEnabled(screen, True);
  WMSetBalloonTextForView("A tool tip", WMWidgetView(hinted));
  place(normal, 260, 140, 30, 24);
  WMSetButtonImage(normal, WMGetSystemPixmap(screen, WSIReturnArrow));
}

/* What draws at once has to wait until its window is there. */
static void fill(void) {
  int i;
  WMAddBrowserColumn(browser);
  WMAddBrowserColumn(browser);
  WMSetBrowserColumnTitle(browser, 0, "Name");
  WMSetBrowserColumnTitle(browser, 1, "Size");
  for (i = 0; i < 4; i++) {
    WMInsertBrowserItem(browser, 0, i, (char *)words[i], i & 1);
  }
  WMSetColorWellColor(well, WMCreateRGBColor(screen, 0x2000, 0x9F00, 0x9F00,
                                             True));
}

static void show(WMWindow *made) {
  WMRealizeWidget(made);
  WMMapSubwidgets(made);
  WMMapWidget(made);
  spin(0.4);
}

static void controls(void) {
  both("button", 110, 86);
  away();
  both("button-on", 200, 86);
  away();
  both("check", 79, 118);
  press(1, 0);
  picture("check-on");
  both("radio", 79, 144);
  press(1, 0);
  both("choice", 120, 174);
  move(120, 190);
  picture("choice-disabled");
  move(120, 159);
  picture("choice-other");
  away();
  both("pull", 240, 174);
  move(240, 195);
  picture("pull-item");
  away();
  move(150, 204);
  click(1);
  picture("field-focus");
  click(1);
  click(1);
  picture("field-chosen");
  both("slider", 140, 233);
  away();
  both("bar", 117, 326);
  away();
  both("bar-left", 199, 326);
  away();
  both("bar-right", 215, 326);
  away();
  both("row", 500, 129);
  press(1, 0);
  move(518, 203);
  click(1);
  picture("tab");
  /* WINGs waits for the mouse itself while the bar of a split view is held */
  move(566, 334);
  picture("hover-split");
}

static void windows(void) {
  both("minimize", 71, 52);
  away();
  both("close", 690, 52);
  away();
  both("title", 400, 52);
  press(1, 0);
  move(210, 520);
  click(1);
  picture("other-window");
  move(276, 577);
  spin(1.5);
  picture("tool-tip");
}

static void menus(void) {
  move(200, 412);
  press(3, 1);
  picture("window-menu");
  move(210, 476);
  picture("menu-item");
  move(210, 623);
  picture("menu-disabled");
  move(210, 602);
  picture("menu-submenu");
  move(300, 602);
  picture("menu-options");
  move(330, 623);
  picture("menu-options2");
  move(900, 380);
  press(3, 0);
  click(1);
}

int main(int count, char **arguments) {
  WMWindow *first, *second;
  if (count != 2) {
    fprintf(stderr, "usage: controls <directory for the pictures>\n");
    return 2;
  }
  directory = arguments[1];
  WMInitializeApplication("Measure", &count, arguments);
  display = XOpenDisplay("");
  if (display == NULL) {
    return 1;
  }
  screen = WMCreateScreen(display, 0);
  second = window("Window 2", 60, 400, 300, 180);
  more(second);
  show(second);
  fill();
  first = window("Window 1", 60, 40, 640, 310);
  buttons(first);
  choices(first);
  fields(first);
  bars(first);
  lists(first);
  show(first);
  move(900, 380);
  picture("plain");
  controls();
  windows();
  menus();
  return 0;
}

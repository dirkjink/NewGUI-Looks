// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

// Shows the Athena widgets in a window without a frame and writes where each of
// them is: "<name> <x> <y> <width> <height>", without its border. They have the
// widget set's own defaults: no program's resources are loaded. Every control
// is there twice, the second time insensitive.
// Usage: athena-controls <controls|menu|small>
//   controls  all but the menus
//   menu      a menu button with its menu
//   small     an empty window with a frame, for the window manager

#include <X11/Intrinsic.h>
#include <X11/Shell.h>
#include <X11/StringDefs.h>
#include <X11/Xaw/AsciiText.h>
#include <X11/Xaw/Box.h>
#include <X11/Xaw/Command.h>
#include <X11/Xaw/Dialog.h>
#include <X11/Xaw/Form.h>
#include <X11/Xaw/Label.h>
#include <X11/Xaw/List.h>
#include <X11/Xaw/MenuButton.h>
#include <X11/Xaw/Paned.h>
#include <X11/Xaw/Repeater.h>
#include <X11/Xaw/Scrollbar.h>
#include <X11/Xaw/SimpleMenu.h>
#include <X11/Xaw/SmeBSB.h>
#include <X11/Xaw/SmeLine.h>
#include <X11/Xaw/Toggle.h>
#include <X11/Xaw/Viewport.h>

#include <stdio.h>
#include <string.h>

enum { MAX_WIDGETS = 100 };
static struct {
  char name[40];
  Widget widget;
} shown[MAX_WIDGETS];
static int count;

static Widget keep(const char* name, Widget widget, Boolean sensitive) {
  XtManageChild(widget);
  XtSetSensitive(widget, sensitive);
  snprintf(shown[count].name, sizeof shown[count].name, "%s%s", name,
           sensitive ? "" : "-off");
  shown[count++].widget = widget;
  return widget;
}

static void report(XtPointer data, XtIntervalId* timer) {
  (void)data;
  (void)timer;
  for (int i = 0; i < count; i++) {
    Position x = 0;
    Position y = 0;
    Dimension width = 0;
    Dimension height = 0;
    XtVaGetValues(shown[i].widget, XtNwidth, &width, XtNheight, &height, NULL);
    XtTranslateCoords(shown[i].widget, 0, 0, &x, &y);
    printf("%s %d %d %d %d\n", shown[i].name, x, y, width, height);
  }
  fflush(stdout);
}

// The places are fixed with a form's distances.
#define AT(X, Y) \
  XtNhorizDistance, left + (X), XtNvertDistance, (Y), XtNresizable, True

static void column(Widget form, int left, Boolean on) {
  keep("button",
       XtVaCreateWidget("button", commandWidgetClass, form, AT(10, 10),
                        XtNlabel, "HI", XtNtip, "HI HI", NULL),
       on);
  keep("toggle-0",
       XtVaCreateWidget("toggle", toggleWidgetClass, form, AT(70, 10), XtNlabel,
                        "HI", NULL),
       on);
  keep("toggle-1",
       XtVaCreateWidget("toggle", toggleWidgetClass, form, AT(120, 10),
                        XtNlabel, "HI", XtNstate, True, NULL),
       on);
  keep("label",
       XtVaCreateWidget("label", labelWidgetClass, form, AT(170, 10), XtNlabel,
                        "HI", NULL),
       on);
  keep("repeater",
       XtVaCreateWidget("repeater", repeaterWidgetClass, form, AT(220, 10),
                        XtNlabel, "HI", NULL),
       on);
  keep("field",
       XtVaCreateWidget("field", asciiTextWidgetClass, form, AT(10, 50),
                        XtNeditType, XawtextEdit, XtNstring, "HI", XtNwidth,
                        100, NULL),
       on);
  static String items[] = {"HI", "HI", "HI", "HI"};
  Widget list =
      XtVaCreateWidget("list", listWidgetClass, form, AT(10, 90), XtNlist,
                       items, XtNnumberStrings, 4, XtNdefaultColumns, 1,
                       XtNforceColumns, True, XtNwidth, 80, NULL);
  keep("list", list, on);
  XawListHighlight(list, 1);
  Widget bar = XtVaCreateWidget("bar", scrollbarWidgetClass, form, AT(260, 10),
                                XtNlength, 160, NULL);
  keep("scroll-bar", bar, on);
  XawScrollbarSetThumb(bar, 0.2F, 0.3F);
  bar = XtVaCreateWidget("across", scrollbarWidgetClass, form, AT(110, 90),
                         XtNorientation, XtorientHorizontal, XtNlength, 130,
                         NULL);
  keep("scroll-bar-across", bar, on);
  XawScrollbarSetThumb(bar, 0.2F, 0.3F);
  Widget box =
      XtVaCreateWidget("box", boxWidgetClass, form, AT(110, 120), NULL);
  XtVaCreateManagedWidget("in", labelWidgetClass, box, XtNlabel, "HI", NULL);
  keep("box", box, on);
  Widget view = XtVaCreateWidget("view", viewportWidgetClass, form, AT(10, 190),
                                 XtNwidth, 100, XtNheight, 80, XtNallowVert,
                                 True, XtNforceBars, True, NULL);
  XtVaCreateManagedWidget("in", labelWidgetClass, view, XtNlabel, "HI",
                          XtNheight, 200, XtNwidth, 80, NULL);
  keep("viewport", view, on);
  Widget panes = XtVaCreateWidget("panes", panedWidgetClass, form, AT(130, 190),
                                  XtNwidth, 100, XtNheight, 90, NULL);
  for (int i = 0; i < 2; i++) {
    XtVaCreateManagedWidget("pane", labelWidgetClass, panes, XtNlabel, "HI",
                            XtNmin, 20, NULL);
  }
  keep("panes", panes, on);
  Widget dialog =
      XtVaCreateWidget("dialog", dialogWidgetClass, form, AT(10, 300), XtNlabel,
                       "HI HI", XtNvalue, "HI", NULL);
  XawDialogAddButton(dialog, "OK", NULL, NULL);
  keep("dialog", dialog, on);
}

static void menu(Widget form) {
  const int left = 0;
  Widget button =
      keep("title",
           XtVaCreateWidget("title", menuButtonWidgetClass, form, AT(10, 10),
                            XtNlabel, "HI", XtNmenuName, "menu", NULL),
           True);
  keep("title-other",
       XtVaCreateWidget("title", menuButtonWidgetClass, form, AT(60, 10),
                        XtNlabel, "HI", NULL),
       True);
  Widget pane =
      XtVaCreatePopupShell("menu", simpleMenuWidgetClass, button, NULL);
  for (int i = 0; i < 4; i++) {
    if (i == 2) {
      XtVaCreateManagedWidget("line", smeLineObjectClass, pane, NULL);
    }
    Widget item = XtVaCreateManagedWidget("item", smeBSBObjectClass, pane,
                                          XtNlabel, "HI HI HI", NULL);
    XtSetSensitive(item, i != 3);
  }
}

int main(int argc, char** argv) {
  XtAppContext app;
  const char* what = argc > 1 ? argv[1] : "controls";
  const int small = strcmp(what, "small") == 0;
  Widget top = XtVaOpenApplication(&app, "Measure", NULL, 0, &argc, argv, NULL,
                                   applicationShellWidgetClass,
                                   XtNoverrideRedirect, !small, XtNtitle, "HI",
                                   XtNallowShellResize, False, NULL);
  Widget form = XtVaCreateManagedWidget(
      "form", formWidgetClass, top, XtNwidth, small ? 300 : 640, XtNheight,
      small ? 200 : 420, XtNdefaultDistance, 0, NULL);
  if (strcmp(what, "controls") == 0) {
    column(form, 0, True);
    column(form, 320, False);
  } else if (!small) {
    menu(form);
  }
  XtRealizeWidget(top);
  XtAppAddTimeOut(app, 700, report, NULL);
  XtAppMainLoop(app);
  return 0;
}

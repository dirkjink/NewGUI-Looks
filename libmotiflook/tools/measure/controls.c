// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

// Shows Motif's controls in a window without a frame and writes where each of
// them is: "<name> <x> <y> <width> <height>". The colors come from the
// resources the caller has loaded (desktop.sh). Every control is there twice,
// the second time insensitive.
// Usage: motif-controls <controls|menu|small>
//   controls  all but the menus
//   menu      a menu bar with a menu, and an option menu
//   small     an empty window with a frame, for the window manager

#include <Xm/ArrowB.h>
#include <Xm/BulletinB.h>
#include <Xm/CascadeB.h>
#include <Xm/ComboBox.h>
#include <Xm/Frame.h>
#include <Xm/Label.h>
#include <Xm/List.h>
#include <Xm/PushB.h>
#include <Xm/RowColumn.h>
#include <Xm/Scale.h>
#include <Xm/ScrollBar.h>
#include <Xm/Separator.h>
#include <Xm/SSpinB.h>
#include <Xm/TabStack.h>
#include <Xm/TextF.h>
#include <Xm/ToggleB.h>
#include <Xm/Xm.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_WIDGETS = 200 };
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

static XmString text(const char* value) {
  return XmStringCreateLocalized((char*)value);
}

static void report(XtPointer data, XtIntervalId* timer) {
  (void)data;
  (void)timer;
  for (int i = 0; i < count; i++) {
    Position x = 0;
    Position y = 0;
    Dimension width = 0;
    Dimension height = 0;
    if (!XtIsManaged(shown[i].widget)) continue;
    XtVaGetValues(shown[i].widget, XmNwidth, &width, XmNheight, &height, NULL);
    XtTranslateCoords(shown[i].widget, 0, 0, &x, &y);
    printf("%s %d %d %d %d\n", shown[i].name, x, y, width, height);
  }
  fflush(stdout);
}

static void toggle(Widget parent, const char* name, int x, int y, int radio,
                   int set, Boolean sensitive) {
  Arg args[8];
  int n = 0;
  XtSetArg(args[n], XmNx, x), n++;
  XtSetArg(args[n], XmNy, y), n++;
  XtSetArg(args[n], XmNindicatorType, radio ? XmONE_OF_MANY : XmN_OF_MANY), n++;
  XtSetArg(args[n], XmNtoggleMode, XmTOGGLE_INDETERMINATE), n++;
  XtSetArg(args[n], XmNset, set), n++;
  XtSetArg(args[n], XmNlabelString, text("HI")), n++;
  keep(name, XmCreateToggleButton(parent, (char*)name, args, n), sensitive);
}

static void column(Widget box, int left, Boolean on) {
#define AT(X, Y) XmNx, left + (X), XmNy, (Y)
  keep("button",
       XtVaCreateWidget("button", xmPushButtonWidgetClass, box, AT(10, 10),
                        XmNlabelString, text("HI"), XmNrecomputeSize, False,
                        XmNwidth, 80, XmNtoolTipString, text("HI HI"), NULL),
       on);
  keep("default",
       XtVaCreateWidget("default", xmPushButtonWidgetClass, box, AT(110, 10),
                        XmNlabelString, text("HI"), XmNshowAsDefault, 1,
                        XmNdefaultButtonShadowThickness, 1, NULL),
       on);
  toggle(box, "check-0", left + 10, 70, 0, XmUNSET, on);
  toggle(box, "check-1", left + 80, 70, 0, XmSET, on);
  toggle(box, "check-2", left + 150, 70, 0, XmINDETERMINATE, on);
  toggle(box, "radio-0", left + 10, 110, 1, XmUNSET, on);
  toggle(box, "radio-1", left + 80, 110, 1, XmSET, on);
  keep("arrow-up",
       XtVaCreateWidget("arrow", xmArrowButtonWidgetClass, box, AT(150, 110),
                        XmNarrowDirection, XmARROW_UP, NULL),
       on);
  keep("arrow-down",
       XtVaCreateWidget("arrow", xmArrowButtonWidgetClass, box, AT(190, 110),
                        XmNarrowDirection, XmARROW_DOWN, NULL),
       on);
  keep("field",
       XtVaCreateWidget("field", xmTextFieldWidgetClass, box, AT(10, 150),
                        XmNvalue, "HI", XmNcolumns, 10, NULL),
       on);
  XmString items[3] = {text("HI"), text("HI"), text("HI")};
  Widget list = XtVaCreateWidget(
      "list", xmListWidgetClass, box, AT(10, 200), XmNitems, items,
      XmNitemCount, 3, XmNvisibleItemCount, 4, XmNwidth, 100, XmNlistSizePolicy,
      XmCONSTANT, NULL);
  keep("list", list, on);
  XmListSelectPos(list, 2, False);
  keep("combo",
       XtVaCreateWidget("combo", xmComboBoxWidgetClass, box, AT(130, 200),
                        XmNcomboBoxType, XmDROP_DOWN_LIST, XmNitems, items,
                        XmNitemCount, 3, XmNvisibleItemCount, 3, XmNcolumns, 6,
                        NULL),
       on);
  keep("spin",
       XtVaCreateWidget("spin", xmSimpleSpinBoxWidgetClass, box, AT(130, 260),
                        XmNspinBoxChildType, XmNUMERIC, XmNmaximumValue, 9,
                        XmNcolumns, 6, NULL),
       on);
  keep("scroll-bar",
       XtVaCreateWidget("vertical", xmScrollBarWidgetClass, box, AT(260, 10),
                        XmNheight, 160, XmNsliderSize, 30, XmNvalue, 20, NULL),
       on);
  keep("scroll-bar-across",
       XtVaCreateWidget("across", xmScrollBarWidgetClass, box, AT(10, 310),
                        XmNorientation, XmHORIZONTAL, XmNwidth, 160,
                        XmNsliderSize, 30, XmNvalue, 20, NULL),
       on);
  keep("scale",
       XtVaCreateWidget("scale", xmScaleWidgetClass, box, AT(10, 350),
                        XmNorientation, XmHORIZONTAL, XmNvalue, 40,
                        XmNscaleWidth, 160, NULL),
       on);
  keep("progress",
       XtVaCreateWidget("progress", xmScaleWidgetClass, box, AT(10, 390),
                        XmNorientation, XmHORIZONTAL, XmNvalue, 40,
                        XmNscaleWidth, 160, XmNslidingMode, XmTHERMOMETER,
                        XmNeditable, False, NULL),
       on);
  Widget frame = XtVaCreateWidget("frame", xmFrameWidgetClass, box, AT(190, 310),
                                  XmNwidth, 100, XmNheight, 60, NULL);
  XtVaCreateManagedWidget("title", xmLabelWidgetClass, frame, XmNlabelString,
                          text("HI"), XmNframeChildType, XmFRAME_TITLE_CHILD,
                          NULL);
  XtVaCreateManagedWidget("inside", xmLabelWidgetClass, frame, XmNlabelString,
                          text(" "), NULL);
  keep("group", frame, on);
  const int shadows[4] = {XmSHADOW_IN, XmSHADOW_OUT, XmSHADOW_ETCHED_IN,
                          XmSHADOW_ETCHED_OUT};
  for (int i = 0; i < 4; i++) {
    char name[16];
    snprintf(name, sizeof name, "frame-%d", i);
    frame = XtVaCreateWidget(name, xmFrameWidgetClass, box, AT(190 + 28 * i, 385),
                             XmNwidth, 24, XmNheight, 24, XmNshadowType,
                             shadows[i], NULL);
    XtVaCreateManagedWidget("inside", xmLabelWidgetClass, frame, XmNlabelString,
                            text(" "), NULL);
    keep(name, frame, on);
  }
  keep("line",
       XtVaCreateWidget("line", xmSeparatorWidgetClass, box, AT(190, 420),
                        XmNwidth, 100, NULL),
       on);
  Widget tabs = XtVaCreateWidget("tabs", xmTabStackWidgetClass, box,
                                 AT(10, 440), XmNwidth, 260, XmNheight, 100,
                                 NULL);
  for (int i = 0; i < 3; i++) {
    XtVaCreateManagedWidget("page", xmBulletinBoardWidgetClass, tabs,
                            XmNtabLabelString, text("HI HI"), NULL);
  }
  keep("tabs", tabs, on);
}

static void menu(Widget box) {
  Widget bar = XmCreateMenuBar(box, "bar", NULL, 0);
  XtVaSetValues(bar, XmNx, 10, XmNy, 10, XmNwidth, 260, XmNresizeWidth, False,
                NULL);
  Widget pane = XmCreatePulldownMenu(bar, "pane", NULL, 0);
  for (int i = 0; i < 3; i++) {
    keep("title",
         XtVaCreateWidget("title", xmCascadeButtonWidgetClass, bar,
                          XmNlabelString, text("HI"), XmNsubMenuId,
                          i == 0 ? pane : NULL, NULL),
         True);
  }
  for (int i = 0; i < 2; i++) {
    keep("item",
         XtVaCreateWidget("item", xmPushButtonWidgetClass, pane, XmNlabelString,
                          text("HI HI HI"), XmNacceleratorText, text("Ctrl+H"),
                          NULL),
         i == 0);
  }
  keep("item-line",
       XtVaCreateWidget("line", xmSeparatorWidgetClass, pane, NULL), True);
  keep("item-check",
       XtVaCreateWidget("check", xmToggleButtonWidgetClass, pane,
                        XmNlabelString, text("HI HI HI"), XmNset, True,
                        XmNindicatorOn, XmINDICATOR_CHECK_BOX,
                        XmNvisibleWhenOff, True, NULL),
       True);
  Widget sub = XmCreatePulldownMenu(pane, "sub", NULL, 0);
  XtVaCreateManagedWidget("sub", xmPushButtonWidgetClass, sub, NULL);
  keep("item-sub",
       XtVaCreateWidget("cascade", xmCascadeButtonWidgetClass, pane,
                        XmNlabelString, text("HI HI HI"), XmNsubMenuId, sub,
                        NULL),
       True);
  keep("bar", bar, True);
  keep("pane", pane, True);
  XtUnmanageChild(pane);
  shown[count - 1].widget = pane;

  Widget choices = XmCreatePulldownMenu(box, "choices", NULL, 0);
  for (int i = 0; i < 2; i++) {
    XtVaCreateManagedWidget("choice", xmPushButtonWidgetClass, choices,
                            XmNlabelString, text("HI HI"), NULL);
  }
  for (int off = 0; off < 2; off++) {
    Arg args[4];
    XtSetArg(args[0], XmNsubMenuId, choices);
    XtSetArg(args[1], XmNx, 10 + 200 * off);
    XtSetArg(args[2], XmNy, 300);
    Widget option = XmCreateOptionMenu(box, "option", args, 3);
    XtManageChild(option);
    keep("option", XmOptionButtonGadget(option), !off);
  }
}

int main(int argc, char** argv) {
  XtAppContext app;
  const char* what = argc > 1 ? argv[1] : "controls";
  Widget top = XtVaAppInitialize(&app, "Measure", NULL, 0, &argc, argv, NULL,
                                 NULL);
  const int small = strcmp(what, "small") == 0;
  XtVaSetValues(top, XmNoverrideRedirect, !small, XmNx, 0, XmNy, 0, XmNtitle,
                "HI", XmNallowShellResize, False, NULL);
  Widget box = XtVaCreateManagedWidget(
      "box", xmBulletinBoardWidgetClass, top, XmNwidth, small ? 300 : 640,
      XmNheight, small ? 200 : 560, XmNresizePolicy, XmRESIZE_NONE, NULL);
  if (strcmp(what, "controls") == 0) {
    column(box, 0, True);
    column(box, 320, False);
  } else if (!small) {
    menu(box);
  }
  XtRealizeWidget(top);
  XtAppAddTimeOut(app, 700, report, NULL);
  XtAppMainLoop(app);
  return 0;
}

/* SPDX-FileCopyrightText: 2026 The NewGUI Authors
 *
 * SPDX-License-Identifier: MIT */

/* Shows the controls, lists or windows of OS/2 at fixed places, to take
 * pictures of them (docs/looks/os2-warp-look.md, "Measuring again"). The file C:\MODE
 * says which: controls, lists or frames. Writes the system's colors and sizes
 * to C:\VALUES. */

#define INCL_WIN
#define INCL_GPI
#define INCL_DOS
/* the standard headers after the system's */
/* clang-format off */
#include <os2.h>

#include <stdio.h>
#include <string.h>
/* clang-format on */

enum { width = 600, height = 400 };

static HAB hab;
static HWND parent;
static USHORT next_id = 100;

/* what a dialog gives its controls */
static void color(HWND window, ULONG what, LONG index) {
  WinSetPresParam(window, what, sizeof(index), &index);
}

/* a control at x, y from the upper left corner */
static HWND add(PSZ class_name, PSZ text, ULONG style, LONG x, LONG y, LONG w,
                LONG h, PVOID data) {
  HWND window = WinCreateWindow(parent, class_name, text, WS_VISIBLE | style, x,
                                height - y - h, w, h, parent, HWND_BOTTOM,
                                next_id++, data, NULL);
  if (class_name == WC_BUTTON || class_name == WC_STATIC) {
    color(window, PP_BACKGROUNDCOLORINDEX, SYSCLR_DIALOGBACKGROUND);
    color(window, PP_DISABLEDBACKGROUNDCOLORINDEX, SYSCLR_DIALOGBACKGROUND);
  }
  return window;
}

static void controls(void) {
  HWND h;
  SLDCDATA slider;
  int i;
  add(WC_BUTTON, "Button", BS_PUSHBUTTON | WS_TABSTOP, 20, 20, 80, 26, NULL);
  add(WC_BUTTON, "Default", BS_PUSHBUTTON | BS_DEFAULT, 110, 20, 80, 26, NULL);
  h = add(WC_BUTTON, "Disabled", BS_PUSHBUTTON, 200, 20, 80, 26, NULL);
  WinEnableWindow(h, FALSE);
  h = add(WC_BUTTON, "Pressed", BS_PUSHBUTTON, 290, 20, 80, 26, NULL);
  WinSendMsg(h, BM_SETHILITE, MPFROMSHORT(TRUE), NULL);
  add(WC_BUTTON, "Flat", BS_PUSHBUTTON | BS_NOBORDER, 380, 20, 80, 26, NULL);

  add(WC_BUTTON, "Check", BS_AUTOCHECKBOX, 20, 60, 80, 20, NULL);
  h = add(WC_BUTTON, "Check on", BS_AUTOCHECKBOX, 110, 60, 80, 20, NULL);
  WinSendMsg(h, BM_SETCHECK, MPFROMSHORT(1), NULL);
  h = add(WC_BUTTON, "Between", BS_AUTO3STATE, 200, 60, 80, 20, NULL);
  WinSendMsg(h, BM_SETCHECK, MPFROMSHORT(2), NULL);
  h = add(WC_BUTTON, "Radio", BS_RADIOBUTTON, 290, 60, 80, 20, NULL);
  h = add(WC_BUTTON, "Radio on", BS_RADIOBUTTON, 380, 60, 80, 20, NULL);
  WinSendMsg(h, BM_SETCHECK, MPFROMSHORT(1), NULL);
  h = add(WC_BUTTON, "Check on", BS_AUTOCHECKBOX, 110, 84, 80, 20, NULL);
  WinSendMsg(h, BM_SETCHECK, MPFROMSHORT(1), NULL);
  WinEnableWindow(h, FALSE);
  h = add(WC_BUTTON, "Radio on", BS_RADIOBUTTON, 380, 84, 80, 20, NULL);
  WinSendMsg(h, BM_SETCHECK, MPFROMSHORT(1), NULL);
  WinEnableWindow(h, FALSE);

  add(WC_ENTRYFIELD, "Text", ES_MARGIN | ES_AUTOSCROLL, 24, 124, 92, 16, NULL);
  h = add(WC_ENTRYFIELD, "Disabled", ES_MARGIN, 144, 124, 92, 16, NULL);
  WinEnableWindow(h, FALSE);
  add(WC_ENTRYFIELD, "Read only", ES_MARGIN | ES_READONLY, 264, 124, 92, 16,
      NULL);
  h = add(WC_SPINBUTTON, NULL, SPBS_MASTER | SPBS_NUMERICONLY, 380, 120, 80, 24,
          NULL);
  WinSendMsg(h, SPBM_SETLIMITS, MPFROMLONG(99), MPFROMLONG(0));
  WinSendMsg(h, SPBM_SETCURRENTVALUE, MPFROMLONG(42), NULL);

  h = add(WC_COMBOBOX, "Drop-down", CBS_DROPDOWNLIST, 20, 156, 100, 90, NULL);
  WinInsertLboxItem(h, LIT_END, "Drop-down");
  WinInsertLboxItem(h, LIT_END, "Second");
  WinSendMsg(h, LM_SELECTITEM, MPFROMSHORT(0), MPFROMSHORT(TRUE));
  h = add(WC_COMBOBOX, "Editable", CBS_DROPDOWN, 140, 156, 100, 90, NULL);
  WinInsertLboxItem(h, LIT_END, "Editable");

  memset(&slider, 0, sizeof(slider));
  slider.cbSize = sizeof(slider);
  slider.usScale1Increments = 11;
  slider.usScale1Spacing = 14;
  h = add(
      WC_SLIDER, NULL,
      SLS_HORIZONTAL | SLS_SNAPTOINCREMENT | SLS_HOMELEFT | SLS_PRIMARYSCALE1,
      20, 190, 200, 50, &slider);
  for (i = 0; i < 11; i++) {
    WinSendMsg(h, SLM_SETTICKSIZE, MPFROM2SHORT(i, 6), NULL);
  }
  WinSendMsg(h, SLM_SETSLIDERINFO,
             MPFROM2SHORT(SMA_SLIDERARMPOSITION, SMA_INCREMENTVALUE),
             MPFROMSHORT(4));
  h = add(WC_SLIDER, NULL,
          SLS_VERTICAL | SLS_SNAPTOINCREMENT | SLS_PRIMARYSCALE1, 500, 200, 60,
          180, &slider);
  slider.usScale1Increments = 101;
  slider.usScale1Spacing = 0;
  h = add(WC_SLIDER, NULL,
          SLS_HORIZONTAL | SLS_READONLY | SLS_RIBBONSTRIP | SLS_HOMELEFT, 240,
          190, 220, 40, &slider);
  WinSendMsg(h, SLM_SETSLIDERINFO,
             MPFROM2SHORT(SMA_SLIDERARMPOSITION, SMA_INCREMENTVALUE),
             MPFROMSHORT(40));

  h = add(WC_SCROLLBAR, NULL, SBS_HORZ, 20, 260, 200, 17, NULL);
  WinSendMsg(h, SBM_SETSCROLLBAR, MPFROMSHORT(30), MPFROM2SHORT(0, 100));
  WinSendMsg(h, SBM_SETTHUMBSIZE, MPFROM2SHORT(30, 130), NULL);
  h = add(WC_SCROLLBAR, NULL, SBS_HORZ, 240, 260, 200, 17, NULL);
  WinEnableWindow(h, FALSE);
  h = add(WC_SCROLLBAR, NULL, SBS_VERT, 570, 20, 17, 170, NULL);
  WinSendMsg(h, SBM_SETSCROLLBAR, MPFROMSHORT(30), MPFROM2SHORT(0, 100));
  WinSendMsg(h, SBM_SETTHUMBSIZE, MPFROM2SHORT(30, 130), NULL);

  add(WC_STATIC, "Group", SS_GROUPBOX, 20, 290, 180, 90, NULL);
  add(WC_STATIC, "Label", SS_TEXT | DT_LEFT | DT_VCENTER, 40, 316, 80, 16,
      NULL);
  h = add(WC_STATIC, "Disabled", SS_TEXT | DT_LEFT | DT_VCENTER, 40, 340, 80,
          16, NULL);
  WinEnableWindow(h, FALSE);

  h = add(WC_NOTEBOOK, NULL,
          BKS_TABBEDDIALOG | BKS_MAJORTABTOP | BKS_BACKPAGESTR, 220, 290, 260,
          95, NULL);
  for (i = 0; i < 3; i++) {
    static PSZ tabs[] = {"First", "Second", "Third"};
    ULONG page = LONGFROMMR(
        WinSendMsg(h, BKM_INSERTPAGE, NULL,
                   MPFROM2SHORT(BKA_AUTOPAGESIZE | BKA_MAJOR, BKA_LAST)));
    WinSendMsg(h, BKM_SETTABTEXT, MPFROMLONG(page), MPFROMP(tabs[i]));
  }
}

typedef struct {
  MINIRECORDCORE core;
} Record;

static PMINIRECORDCORE insert(HWND h, PMINIRECORDCORE under, PSZ text,
                              ULONG flags) {
  PMINIRECORDCORE r = (PMINIRECORDCORE)WinSendMsg(
      h, CM_ALLOCRECORD, MPFROMLONG(0), MPFROMSHORT(1));
  RECORDINSERT in;
  r->flRecordAttr |= flags;
  r->pszIcon = text;
  memset(&in, 0, sizeof(in));
  in.cb = sizeof(in);
  in.pRecordOrder = (PRECORDCORE)CMA_END;
  in.pRecordParent = (PRECORDCORE)under;
  in.zOrder = CMA_TOP;
  in.cRecordsInsert = 1;
  in.fInvalidateRecord = TRUE;
  WinSendMsg(h, CM_INSERTRECORD, MPFROMP(r), MPFROMP(&in));
  return r;
}

static void lists(void) {
  static PSZ rows[] = {"First row", "Second row", "Third row", "Fourth row",
                       "Fifth row", "Sixth row",  "Seventh",   "Eighth",
                       "Ninth row", "Tenth row",  "Eleventh",  "Twelfth"};
  HWND h;
  CNRINFO info;
  PMINIRECORDCORE first;
  PFIELDINFO field;
  FIELDINFOINSERT in;
  int i;
  h = add(WC_LISTBOX, NULL, LS_HORZSCROLL, 20, 20, 150, 120, NULL);
  for (i = 0; i < 12; i++) {
    WinInsertLboxItem(h, LIT_END, rows[i]);
  }
  WinSendMsg(h, LM_SELECTITEM, MPFROMSHORT(1), MPFROMSHORT(TRUE));

  memset(&info, 0, sizeof(info));
  info.cb = sizeof(info);
  h = add(WC_CONTAINER, NULL, CCS_MINIRECORDCORE | CCS_READONLY, 190, 20, 160,
          160, NULL);
  info.flWindowAttr = CV_TREE | CV_TEXT | CA_TREELINE;
  info.cxTreeIndent = -1;
  info.cxTreeLine = -1;
  WinSendMsg(h, CM_SETCNRINFO, MPFROMP(&info),
             MPFROMLONG(CMA_FLWINDOWATTR | CMA_CXTREEINDENT));
  first = insert(h, NULL, "Root", CRA_EXPANDED);
  insert(h, insert(h, first, "Closed", CRA_COLLAPSED), "Hidden", 0);
  insert(h, insert(h, first, "Open", CRA_EXPANDED), "Leaf", 0);
  insert(h, NULL, "Second root", 0);

  h = add(WC_CONTAINER, NULL, CCS_MINIRECORDCORE | CCS_READONLY, 370, 20, 200,
          160, NULL);
  info.flWindowAttr = CV_DETAIL | CA_DETAILSVIEWTITLES;
  WinSendMsg(h, CM_SETCNRINFO, MPFROMP(&info), MPFROMLONG(CMA_FLWINDOWATTR));
  field =
      (PFIELDINFO)WinSendMsg(h, CM_ALLOCDETAILFIELDINFO, MPFROMSHORT(2), NULL);
  first = NULL;
  {
    PFIELDINFO f = field;
    static PSZ titles[] = {"Name", "Kind"};
    for (i = 0; i < 2; i++) {
      f->flData = CFA_STRING | CFA_LEFT | CFA_SEPARATOR | CFA_HORZSEPARATOR;
      f->flTitle = CFA_LEFT;
      f->pTitleData = titles[i];
      f->offStruct = FIELDOFFSET(MINIRECORDCORE, pszIcon);
      f = f->pNextFieldInfo;
    }
  }
  memset(&in, 0, sizeof(in));
  in.cb = sizeof(in);
  in.pFieldInfoOrder = (PFIELDINFO)CMA_END;
  in.cFieldInfoInsert = 2;
  in.fInvalidateFieldInfo = TRUE;
  WinSendMsg(h, CM_INSERTDETAILFIELDINFO, MPFROMP(field), MPFROMP(&in));
  for (i = 0; i < 4; i++) {
    insert(h, NULL, rows[i], 0);
  }
  WinSendMsg(h, CM_INVALIDATERECORD, NULL,
             MPFROM2SHORT(0, CMA_REPOSITION | CMA_ERASE));

  add(WC_MLE, "Several\nlines", MLS_BORDER | MLS_VSCROLL | MLS_WORDWRAP, 20,
      200, 200, 100, NULL);
}

/* the colors and sizes the system names */
static void values(void) {
  HFILE file;
  ULONG action, done;
  char line[80];
  LONG i;
  if (DosOpen("C:\\VALUES", &file, &action, 0, 0,
              OPEN_ACTION_CREATE_IF_NEW | OPEN_ACTION_REPLACE_IF_EXISTS,
              OPEN_ACCESS_WRITEONLY | OPEN_SHARE_DENYNONE, NULL) != 0) {
    return;
  }
  for (i = SYSCLR_SHADOWHILITEBGND; i <= SYSCLR_HELPHILITE; i++) {
    sprintf(line, "color %ld %06lX\r\n", i,
            WinQuerySysColor(HWND_DESKTOP, i, 0));
    DosWrite(file, line, strlen(line), &done);
  }
  for (i = 0; i < SV_CSYSVALUES; i++) {
    sprintf(line, "value %ld %ld\r\n", i, WinQuerySysValue(HWND_DESKTOP, i));
    DosWrite(file, line, strlen(line), &done);
  }
  DosClose(file);
}

static MRESULT EXPENTRY proc(HWND window, ULONG message, MPARAM p1, MPARAM p2) {
  if (message == WM_PAINT) {
    RECTL area;
    HPS ps = WinBeginPaint(window, NULLHANDLE, &area);
    WinFillRect(ps, &area, SYSCLR_DIALOGBACKGROUND);
    WinEndPaint(ps);
    return 0;
  }
  if (message == WM_SYSCOMMAND || message == WM_COMMAND) {
    return 0;
  }
  return WinDefWindowProc(window, message, p1, p2);
}

/* Six digits put the pointer to x, y from the upper left corner of the screen;
 * f and two digits give the focus to the control with that number. */
static BOOL EXPENTRY steer(HAB anchor, PQMSG message, ULONG options) {
  static LONG number;
  static int digits;
  static BOOL focus;
  const USHORT flags = SHORT1FROMMP(message->mp1);
  const USHORT key = SHORT1FROMMP(message->mp2);
  (void)anchor;
  if (message->msg != WM_CHAR || !(flags & KC_CHAR) || !(options & PM_REMOVE)) {
    return FALSE;
  }
  if (key == 'f') {
    focus = TRUE;
    number = 0;
    digits = 0;
    return TRUE;
  }
  if (key < '0' || key > '9') {
    return FALSE;
  }
  if (flags & KC_KEYUP) {
    return TRUE;
  }
  number = number * 10 + key - '0';
  digits++;
  if (focus && digits == 2) {
    WinSetFocus(HWND_DESKTOP, WinWindowFromID(parent, (USHORT)(100 + number)));
  } else if (!focus && digits == 6) {
    WinSetPointerPos(
        HWND_DESKTOP, number / 1000,
        WinQuerySysValue(HWND_DESKTOP, SV_CYSCREEN) - 1 - number % 1000);
  } else {
    return TRUE;
  }
  number = 0;
  digits = 0;
  focus = FALSE;
  return TRUE;
}

static void item(HWND menu, SHORT id, PSZ text, USHORT style, USHORT attribute,
                 HWND sub) {
  MENUITEM m;
  m.iPosition = MIT_END;
  m.afStyle = style;
  m.afAttribute = attribute;
  m.id = id;
  m.hwndSubMenu = sub;
  m.hItem = 0;
  WinSendMsg(menu, MM_INSERTITEM, MPFROMP(&m), MPFROMP(text));
}

static HWND submenu(HWND owner) {
  return WinCreateWindow(HWND_OBJECT, WC_MENU, NULL, 0, 0, 0, 0, 0, owner,
                         HWND_TOP, 0, NULL, NULL);
}

static HWND frame(PSZ title, ULONG flags, LONG x, LONG y, LONG w, LONG h) {
  HWND client;
  HWND f = WinCreateStdWindow(HWND_DESKTOP, 0, &flags, "Measure", title, 0,
                              NULLHANDLE, 0, &client);
  LONG screen = WinQuerySysValue(HWND_DESKTOP, SV_CYSCREEN);
  WinSetWindowPos(f, HWND_TOP, x, screen - y - h, w, h,
                  SWP_SIZE | SWP_MOVE | SWP_SHOW | SWP_ZORDER);
  return f;
}

static void menu_of(HWND f) {
  HWND bar = WinCreateWindow(f, WC_MENU, NULL, MS_ACTIONBAR | WS_VISIBLE, 0, 0,
                             0, 0, f, HWND_TOP, FID_MENU, NULL, NULL);
  HWND file = submenu(f);
  HWND more = submenu(f);
  item(more, 20, "Inside", MIS_TEXT, 0, NULLHANDLE);
  item(file, 10, "~Open\tCtrl+O", MIS_TEXT, 0, NULLHANDLE);
  item(file, 11, "~Checked", MIS_TEXT, MIA_CHECKED, NULLHANDLE);
  item(file, 12, "~Disabled", MIS_TEXT, MIA_DISABLED, NULLHANDLE);
  item(file, 13, NULL, MIS_SEPARATOR, 0, NULLHANDLE);
  item(file, 14, "~More", MIS_TEXT | MIS_SUBMENU, 0, more);
  item(file, 15, "~Last", MIS_TEXT, 0, NULLHANDLE);
  item(bar, 1, "~File", MIS_TEXT | MIS_SUBMENU, 0, file);
  item(bar, 2, "~Edit", MIS_TEXT, 0, NULLHANDLE);
  WinSendMsg(f, WM_UPDATEFRAME, MPFROMLONG(FCF_MENU), NULL);
}

int main(void) {
  HMQ queue;
  QMSG message;
  const ULONG sized = FCF_TITLEBAR | FCF_SYSMENU | FCF_MINMAX | FCF_SIZEBORDER;
  char mode[16] = "controls";
  HFILE file;
  ULONG action, got = 0;
  if (DosOpen("C:\\MODE", &file, &action, 0, 0, OPEN_ACTION_OPEN_IF_EXISTS,
              OPEN_ACCESS_READONLY | OPEN_SHARE_DENYNONE, NULL) == 0) {
    DosRead(file, mode, sizeof(mode) - 1, &got);
    mode[got] = 0;
    DosClose(file);
  }
  hab = WinInitialize(0);
  queue = WinCreateMsgQueue(hab, 0);
  WinRegisterClass(hab, "Measure", proc, CS_SIZEREDRAW, 0);
  values();
  if (strcmp(mode, "frames") == 0) {
    HWND f;
    frame("Inactive", sized, 20, 20, 280, 120);
    frame("Fixed", FCF_TITLEBAR | FCF_SYSMENU | FCF_BORDER, 320, 20, 280, 120);
    frame("Dialog",
          FCF_TITLEBAR | FCF_SYSMENU | FCF_DLGBORDER | FCF_CLOSEBUTTON, 320,
          160, 280, 120);
    f = frame("Active", sized | FCF_VERTSCROLL | FCF_HORZSCROLL, 20, 160, 280,
              280);
    menu_of(f);
    WinSetActiveWindow(HWND_DESKTOP, f);
  } else {
    HWND f = frame("Controls", FCF_BORDER, 10, 10, width + 2, height + 2);
    parent = WinWindowFromID(f, FID_CLIENT);
    if (strcmp(mode, "lists") == 0) {
      lists();
    } else {
      controls();
    }
    WinSetActiveWindow(HWND_DESKTOP, f);
  }
  WinSetHook(hab, queue, HK_INPUT, (PFN)steer, NULLHANDLE);
  while (WinGetMsg(hab, &message, NULLHANDLE, 0, 0)) {
    WinDispatchMsg(hab, &message);
  }
  WinDestroyMsgQueue(queue);
  WinTerminate(hab);
  return 0;
}

/* SPDX-FileCopyrightText: 2026 The NewGUI Authors
 *
 * SPDX-License-Identifier: MIT */

/* Shows the controls of Windows at fixed places, to take pictures of them.
 * Usage: controls.exe <controls|lists|frames> */

/* windows.h has to come first */
/* clang-format off */
#include <windows.h>
#include <commctrl.h>
/* clang-format on */

#include <process.h>
#include <string.h>

static HWND parent;

static HWND add(const char* class_name, const char* text, DWORD style, int x,
                int y, int width, int height) {
  return CreateWindowExA(0, class_name, text, WS_CHILD | WS_VISIBLE | style, x,
                         y, width, height, parent, NULL, GetModuleHandleA(NULL),
                         NULL);
}

static HWND add_sunken(const char* class_name, const char* text, DWORD style,
                       int x, int y, int width, int height) {
  return CreateWindowExA(WS_EX_CLIENTEDGE, class_name, text,
                         WS_CHILD | WS_VISIBLE | style, x, y, width, height,
                         parent, NULL, GetModuleHandleA(NULL), NULL);
}

static void add_buttons(void) {
  static const struct {
    const char* text;
    DWORD style;
  } kinds[] = {{"Check", BS_AUTO3STATE}, {"Radio", BS_RADIOBUTTON}};
  add("BUTTON", "Button", BS_PUSHBUTTON, 20, 20, 75, 23);
  add("BUTTON", "Default", BS_DEFPUSHBUTTON, 110, 20, 75, 23);
  add("BUTTON", "Disabled", BS_PUSHBUTTON | WS_DISABLED, 200, 20, 75, 23);
  add("BUTTON", "Toggle", BS_AUTOCHECKBOX | BS_PUSHLIKE, 290, 20, 75, 23);
  SendMessageA(
      add("BUTTON", "Toggled", BS_AUTOCHECKBOX | BS_PUSHLIKE, 380, 20, 75, 23),
      BM_SETCHECK, BST_CHECKED, 0);
  for (int kind = 0; kind < 2; kind++) {
    for (int state = 0; state < 3 - kind; state++) {
      for (int disabled = 0; disabled < 2; disabled++) {
        HWND button =
            add("BUTTON", kinds[kind].text,
                kinds[kind].style | (disabled ? WS_DISABLED : 0),
                20 + 90 * state + 270 * kind, 60 + 24 * disabled, 80, 16);
        SendMessageA(button, BM_SETCHECK, (WPARAM)state, 0);
      }
    }
  }
}

static void add_fields(void) {
  add_sunken("EDIT", "Field", ES_AUTOHSCROLL, 20, 120, 100, 21);
  add_sunken("EDIT", "Disabled", ES_AUTOHSCROLL | WS_DISABLED, 135, 120, 100,
             21);
  add_sunken("EDIT", "Read only", ES_AUTOHSCROLL | ES_READONLY, 250, 120, 100,
             21);
  for (int i = 0; i < 3; i++) {
    HWND combo = add("COMBOBOX", "Text",
                     (i == 1 ? CBS_DROPDOWN : CBS_DROPDOWNLIST) | WS_VSCROLL |
                         (i == 2 ? WS_DISABLED : 0),
                     20 + 115 * i, 160, 100, 200);
    SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM) "Choice");
    SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM) "Other");
    SendMessageA(combo, CB_SETCURSEL, 0, 0);
  }
  HWND field = add_sunken("EDIT", "3", ES_NUMBER, 370, 120, 60, 21);
  HWND arrows =
      add(UPDOWN_CLASSA, "", UDS_ALIGNRIGHT | UDS_ARROWKEYS, 0, 0, 0, 0);
  SendMessageA(arrows, UDM_SETBUDDY, (WPARAM)field, 0);
  SendMessageA(arrows, UDM_SETRANGE32, 0, 9);
}

static void add_ranges(void) {
  HWND slider = add(TRACKBAR_CLASSA, "", TBS_AUTOTICKS, 20, 200, 200, 30);
  SendMessageA(slider, TBM_SETPOS, TRUE, 40);
  SendMessageA(slider, TBM_SETTICFREQ, 20, 0);
  slider =
      add(TRACKBAR_CLASSA, "", TBS_AUTOTICKS | WS_DISABLED, 240, 200, 200, 30);
  SendMessageA(slider, TBM_SETPOS, TRUE, 40);
  slider = add(TRACKBAR_CLASSA, "", TBS_VERT | TBS_BOTH | TBS_NOTICKS, 460, 60,
               30, 140);
  SendMessageA(slider, TBM_SETPOS, TRUE, 40);
  SendMessageA(add(PROGRESS_CLASSA, "", 0, 20, 245, 200, 16), PBM_SETPOS, 60,
               0);
  SendMessageA(add(PROGRESS_CLASSA, "", PBS_SMOOTH, 240, 245, 200, 16),
               PBM_SETPOS, 60, 0);
  SCROLLINFO info = {.cbSize = sizeof info,
                     .fMask = SIF_ALL,
                     .nMax = 99,
                     .nPage = 30,
                     .nPos = 20};
  SetScrollInfo(add("SCROLLBAR", "", SBS_HORZ, 20, 280, 200, 16), SB_CTL, &info,
                TRUE);
  SetScrollInfo(add("SCROLLBAR", "", SBS_VERT, 520, 20, 16, 200), SB_CTL, &info,
                TRUE);
  EnableScrollBar(add("SCROLLBAR", "", SBS_HORZ, 240, 280, 200, 16), SB_CTL,
                  ESB_DISABLE_BOTH);
}

static void add_boxes(void) {
  add("BUTTON", "Group", BS_GROUPBOX, 20, 310, 200, 70);
  add("STATIC", "", SS_ETCHEDHORZ, 240, 320, 200, 2);
  add("STATIC", "Label", 0, 240, 330, 60, 16);
  add("STATIC", "Disabled", WS_DISABLED, 310, 330, 80, 16);
  HWND tabs = add(WC_TABCONTROLA, "", 0, 240, 350, 260, 90);
  static const char* const names[] = {"First", "Second", "Third"};
  for (int i = 0; i < 3; i++) {
    TCITEMA item = {.mask = TCIF_TEXT, .pszText = (char*)names[i]};
    SendMessageA(tabs, TCM_INSERTITEMA, (WPARAM)i, (LPARAM)&item);
  }
  SendMessageA(tabs, TCM_SETCURSEL, 1, 0);
}

static void add_lists(void) {
  HWND list =
      add_sunken("LISTBOX", "", WS_VSCROLL | LBS_NOTIFY, 20, 20, 150, 120);
  for (int i = 0; i < 20; i++) {
    SendMessageA(list, LB_ADDSTRING, 0, (LPARAM) "Item");
  }
  SendMessageA(list, LB_SETCURSEL, 2, 0);
  HWND tree = add_sunken(
      WC_TREEVIEWA, "",
      TVS_HASLINES | TVS_HASBUTTONS | TVS_LINESATROOT | TVS_SHOWSELALWAYS, 190,
      20, 150, 120);
  TVINSERTSTRUCTA node = {
      .hInsertAfter = TVI_LAST,
      .item = {.mask = TVIF_TEXT, .pszText = (char*)"Open"}};
  HTREEITEM open =
      (HTREEITEM)SendMessageA(tree, TVM_INSERTITEMA, 0, (LPARAM)&node);
  node.hParent = open;
  node.item.pszText = (char*)"Child";
  HTREEITEM child =
      (HTREEITEM)SendMessageA(tree, TVM_INSERTITEMA, 0, (LPARAM)&node);
  SendMessageA(tree, TVM_INSERTITEMA, 0, (LPARAM)&node);
  node.hParent = NULL;
  node.item.pszText = (char*)"Closed";
  node.hParent =
      (HTREEITEM)SendMessageA(tree, TVM_INSERTITEMA, 0, (LPARAM)&node);
  node.item.pszText = (char*)"Hidden";
  SendMessageA(tree, TVM_INSERTITEMA, 0, (LPARAM)&node);
  SendMessageA(tree, TVM_EXPAND, TVE_EXPAND, (LPARAM)open);
  SendMessageA(tree, TVM_SELECTITEM, TVGN_CARET, (LPARAM)child);
  HWND table = add_sunken(WC_LISTVIEWA, "",
                          LVS_REPORT | LVS_SHOWSELALWAYS | LVS_SINGLESEL, 360,
                          20, 200, 120);
  SendMessageA(table, LVM_SETEXTENDEDLISTVIEWSTYLE, LVS_EX_FULLROWSELECT,
               LVS_EX_FULLROWSELECT);
  for (int i = 0; i < 2; i++) {
    LVCOLUMNA column = {.mask = LVCF_TEXT | LVCF_WIDTH,
                        .cx = 80,
                        .pszText = (char*)(i == 0 ? "Name" : "Size")};
    SendMessageA(table, LVM_INSERTCOLUMNA, (WPARAM)i, (LPARAM)&column);
  }
  for (int i = 0; i < 4; i++) {
    LVITEMA item = {.mask = LVIF_TEXT | LVIF_STATE,
                    .iItem = i,
                    .state = i == 1 ? LVIS_SELECTED : 0,
                    .stateMask = LVIS_SELECTED,
                    .pszText = (char*)"Row"};
    SendMessageA(table, LVM_INSERTITEMA, 0, (LPARAM)&item);
  }
}

/* The scheme "Windows Standard" of Windows 2000; Wine has its own colors. */
static void set_scheme(void) {
  static const struct {
    int index;
    COLORREF color;
  } scheme[] = {{COLOR_BTNFACE, RGB(0xD4, 0xD0, 0xC8)},
                {COLOR_BTNHIGHLIGHT, RGB(0xFF, 0xFF, 0xFF)},
                {COLOR_3DLIGHT, RGB(0xD4, 0xD0, 0xC8)},
                {COLOR_BTNSHADOW, RGB(0x80, 0x80, 0x80)},
                {COLOR_3DDKSHADOW, RGB(0x40, 0x40, 0x40)},
                {COLOR_BTNTEXT, RGB(0, 0, 0)},
                {COLOR_GRAYTEXT, RGB(0x80, 0x80, 0x80)},
                {COLOR_WINDOW, RGB(0xFF, 0xFF, 0xFF)},
                {COLOR_WINDOWTEXT, RGB(0, 0, 0)},
                {COLOR_WINDOWFRAME, RGB(0, 0, 0)},
                {COLOR_HIGHLIGHT, RGB(0x0A, 0x24, 0x6A)},
                {COLOR_HIGHLIGHTTEXT, RGB(0xFF, 0xFF, 0xFF)},
                {COLOR_MENU, RGB(0xD4, 0xD0, 0xC8)},
                {COLOR_MENUBAR, RGB(0xD4, 0xD0, 0xC8)},
                {COLOR_MENUHILIGHT, RGB(0x0A, 0x24, 0x6A)},
                {COLOR_MENUTEXT, RGB(0, 0, 0)},
                {COLOR_SCROLLBAR, RGB(0xD4, 0xD0, 0xC8)},
                {COLOR_ACTIVECAPTION, RGB(0x0A, 0x24, 0x6A)},
                {COLOR_GRADIENTACTIVECAPTION, RGB(0xA6, 0xCA, 0xF0)},
                {COLOR_CAPTIONTEXT, RGB(0xFF, 0xFF, 0xFF)},
                {COLOR_INACTIVECAPTION, RGB(0x80, 0x80, 0x80)},
                {COLOR_GRADIENTINACTIVECAPTION, RGB(0xC0, 0xC0, 0xC0)},
                {COLOR_INACTIVECAPTIONTEXT, RGB(0xD4, 0xD0, 0xC8)},
                {COLOR_ACTIVEBORDER, RGB(0xD4, 0xD0, 0xC8)},
                {COLOR_INACTIVEBORDER, RGB(0xD4, 0xD0, 0xC8)},
                {COLOR_INFOBK, RGB(0xFF, 0xFF, 0xE1)},
                {COLOR_INFOTEXT, RGB(0, 0, 0)},
                {COLOR_DESKTOP, RGB(0x3A, 0x6E, 0xA5)}};
  enum { count = sizeof scheme / sizeof scheme[0] };
  int indices[count];
  COLORREF colors[count];
  for (int i = 0; i < count; i++) {
    indices[i] = scheme[i].index;
    colors[i] = scheme[i].color;
  }
  SetSysColors(count, indices, colors);
  NONCLIENTMETRICSA metrics = {.cbSize = sizeof metrics};
  SystemParametersInfoA(SPI_GETNONCLIENTMETRICS, sizeof metrics, &metrics, 0);
  metrics.iBorderWidth = 1;
  metrics.iScrollWidth = metrics.iScrollHeight = 16;
  metrics.iCaptionWidth = metrics.iCaptionHeight = 18;
  metrics.iSmCaptionWidth = metrics.iSmCaptionHeight = 15;
  metrics.iMenuWidth = metrics.iMenuHeight = 18;
  LOGFONTA* const fonts[] = {&metrics.lfCaptionFont, &metrics.lfSmCaptionFont,
                             &metrics.lfMenuFont, &metrics.lfStatusFont,
                             &metrics.lfMessageFont};
  for (int i = 0; i < 5; i++) {
    fonts[i]->lfHeight = -11;
    fonts[i]->lfWeight = i < 2 ? FW_BOLD : FW_NORMAL;
    strcpy(fonts[i]->lfFaceName, "Tahoma");
  }
  SystemParametersInfoA(SPI_SETNONCLIENTMETRICS, sizeof metrics, &metrics, 0);
  SystemParametersInfoA(SPI_SETFLATMENU, 0, (PVOID)FALSE, 0);
  SystemParametersInfoA(SPI_SETGRADIENTCAPTIONS, 0, (PVOID)TRUE, 0);
}

static HMENU make_menu(void) {
  HMENU bar = CreateMenu();
  HMENU file = CreatePopupMenu();
  AppendMenuA(file, MF_STRING, 1, "Item\tCtrl+I");
  AppendMenuA(file, MF_STRING | MF_CHECKED, 2, "Checked");
  AppendMenuA(file, MF_STRING, 3, "Radio");
  CheckMenuRadioItem(file, 3, 3, 3, MF_BYCOMMAND);
  AppendMenuA(file, MF_SEPARATOR, 0, NULL);
  AppendMenuA(file, MF_STRING | MF_GRAYED, 4, "Disabled");
  AppendMenuA(file, MF_POPUP, (UINT_PTR)CreatePopupMenu(), "More");
  AppendMenuA(bar, MF_POPUP, (UINT_PTR)file, "File");
  AppendMenuA(bar, MF_POPUP, (UINT_PTR)CreatePopupMenu(), "Edit");
  return bar;
}

static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wide,
                                    LPARAM lengthy) {
  if (message == WM_SYSCOMMAND && (wide & 0xFFF0) != SC_KEYMENU &&
      (wide & 0xFFF0) != SC_MOUSEMENU) {
    return 0; /* a click on a button of the frame is only for a picture */
  }
  return DefWindowProcA(window, message, wide, lengthy);
}

static HWND open_window(const char* title, DWORD style, DWORD extended, int x,
                        int y, int width, int height, HMENU menu) {
  return CreateWindowExA(extended, "measure", title, style | WS_VISIBLE, x, y,
                         width, height, NULL, menu, GetModuleHandleA(NULL),
                         NULL);
}

int main(int argc, char** argv) {
  const char* what = argc > 1 ? argv[1] : "controls";
  INITCOMMONCONTROLSEX classes = {sizeof classes,
                                  ICC_WIN95_CLASSES | ICC_STANDARD_CLASSES};
  WNDCLASSA window_class = {.lpfnWndProc = window_proc,
                            .hInstance = GetModuleHandleA(NULL),
                            .hCursor = LoadCursorA(NULL, IDC_ARROW),
                            .hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1),
                            .lpszClassName = "measure"};
  if (argc < 3) {
    /* the common controls keep the colors they find when they are loaded */
    set_scheme();
    return (int)_spawnl(_P_WAIT, argv[0], argv[0], what, "shown", NULL);
  }
  InitCommonControlsEx(&classes);
  RegisterClassA(&window_class);
  if (strcmp(what, "frames") == 0) {
    open_window("Inactive", WS_OVERLAPPEDWINDOW, 0, 20, 20, 300, 200, NULL);
    open_window("Fixed", WS_CAPTION | WS_SYSMENU, 0, 340, 20, 300, 200, NULL);
    open_window("Dialog", WS_CAPTION | WS_SYSMENU, WS_EX_DLGMODALFRAME, 20, 260,
                300, 200, NULL);
    open_window("Tool", WS_CAPTION | WS_SYSMENU | WS_THICKFRAME,
                WS_EX_TOOLWINDOW, 660, 20, 200, 200, NULL);
    SetForegroundWindow(open_window("Active", WS_OVERLAPPEDWINDOW, 0, 340, 260,
                                    300, 200, make_menu()));
  } else {
    parent = open_window("Controls", WS_POPUP, 0, 0, 0, 640, 480, NULL);
    if (strcmp(what, "lists") == 0) {
      add_lists();
    } else {
      add_buttons();
      add_fields();
      add_ranges();
      add_boxes();
    }
    NONCLIENTMETRICSA metrics = {.cbSize = sizeof metrics};
    SystemParametersInfoA(SPI_GETNONCLIENTMETRICS, sizeof metrics, &metrics, 0);
    HFONT font = CreateFontIndirectA(&metrics.lfMessageFont);
    for (HWND child = GetWindow(parent, GW_CHILD); child != NULL;
         child = GetWindow(child, GW_HWNDNEXT)) {
      SendMessageA(child, WM_SETFONT, (WPARAM)font, TRUE);
    }
    SetForegroundWindow(parent);
  }
  MSG message;
  while (GetMessageA(&message, NULL, 0, 0) > 0) {
    TranslateMessage(&message);
    DispatchMessageA(&message);
  }
  return 0;
}

/* SPDX-FileCopyrightText: 2026 The NewGUI Authors
 *
 * SPDX-License-Identifier: MIT */

/* Shows the controls of XView at fixed places, to take pictures of them.
 * Usage: openlook-controls <controls|popup> */

#include <xview/frame.h>
#include <xview/openmenu.h>
#include <xview/panel.h>
#include <xview/scrollbar.h>
#include <xview/xview.h>

#include <stdio.h>
#include <string.h>

static Panel panel;

static Menu make_menu(Frame frame, int pinned) {
  Menu more =
      (Menu)xv_create(XV_NULL, MENU, MENU_STRINGS, "One", "Two", NULL, NULL);
  Menu menu = (Menu)xv_create(XV_NULL, MENU, NULL);
  if (pinned) {
    xv_set(menu, MENU_GEN_PIN_WINDOW, frame, "Edit", NULL);
  }
  xv_set(menu, MENU_ITEM, MENU_STRING, "Copy", NULL, NULL);
  xv_set(menu, MENU_ITEM, MENU_STRING, "Paste", MENU_INACTIVE, TRUE, NULL,
         NULL);
  xv_set(menu, MENU_ITEM, MENU_STRING, "More", MENU_PULLRIGHT, more, NULL,
         NULL);
  xv_set(menu, MENU_ITEM, MENU_STRING, "Delete", NULL, NULL);
  return menu;
}

static void controls(Frame frame) {
  Panel_item button;
  xv_create(panel, PANEL_BUTTON, XV_X, 20, XV_Y, 20, PANEL_LABEL_STRING,
            "Button", NULL);
  button = xv_create(panel, PANEL_BUTTON, XV_X, 110, XV_Y, 20,
                     PANEL_LABEL_STRING, "Default", NULL);
  xv_set(panel, PANEL_DEFAULT_ITEM, button, NULL);
  xv_create(panel, PANEL_BUTTON, XV_X, 200, XV_Y, 20, PANEL_LABEL_STRING,
            "Disabled", PANEL_INACTIVE, TRUE, NULL);
  xv_create(panel, PANEL_BUTTON, XV_X, 300, XV_Y, 20, PANEL_LABEL_STRING,
            "Edit", PANEL_ITEM_MENU, make_menu(frame, TRUE), NULL);
  xv_create(panel, PANEL_BUTTON, XV_X, 390, XV_Y, 20, PANEL_LABEL_STRING,
            "Window...", NULL);

  xv_create(panel, PANEL_CHECK_BOX, XV_X, 20, XV_Y, 60, PANEL_CHOICE_STRINGS,
            "Off", "On", NULL, PANEL_VALUE, 2, NULL);
  xv_create(panel, PANEL_CHECK_BOX, XV_X, 200, XV_Y, 60, PANEL_CHOICE_STRINGS,
            "Off", "On", NULL, PANEL_VALUE, 2, PANEL_INACTIVE, TRUE, NULL);

  xv_create(panel, PANEL_CHOICE, XV_X, 20, XV_Y, 100, PANEL_CHOICE_STRINGS,
            "One", "Two", "Three", NULL, PANEL_VALUE, 1, NULL);
  xv_create(panel, PANEL_TOGGLE, XV_X, 200, XV_Y, 100, PANEL_CHOICE_STRINGS,
            "One", "Two", "Three", NULL, PANEL_VALUE, 5, NULL);
  xv_create(panel, PANEL_CHOICE, XV_X, 390, XV_Y, 100, PANEL_CHOICE_STRINGS,
            "One", "Two", NULL, PANEL_VALUE, 1, PANEL_INACTIVE, TRUE, NULL);

  xv_create(panel, PANEL_CHOICE_STACK, XV_X, 20, XV_Y, 140, PANEL_LABEL_STRING,
            "Stack:", PANEL_CHOICE_STRINGS, "First", "Second", NULL, NULL);
  xv_create(panel, PANEL_CHOICE_STACK, XV_X, 200, XV_Y, 140, PANEL_LABEL_STRING,
            "Stack:", PANEL_CHOICE_STRINGS, "First", "Second", NULL,
            PANEL_INACTIVE, TRUE, NULL);

  xv_create(panel, PANEL_TEXT, XV_X, 20, XV_Y, 180, PANEL_LABEL_STRING,
            "Name:", PANEL_VALUE_DISPLAY_LENGTH, 12, PANEL_VALUE, "Text", NULL);
  xv_create(panel, PANEL_TEXT, XV_X, 200, XV_Y, 180, PANEL_LABEL_STRING,
            "Long:", PANEL_VALUE_DISPLAY_LENGTH, 8, PANEL_VALUE,
            "A text that is too long", NULL);
  xv_create(panel, PANEL_TEXT, XV_X, 390, XV_Y, 180, PANEL_LABEL_STRING,
            "Off:", PANEL_VALUE_DISPLAY_LENGTH, 8, PANEL_VALUE, "Text",
            PANEL_INACTIVE, TRUE, NULL);
  xv_create(panel, PANEL_NUMERIC_TEXT, XV_X, 20, XV_Y, 215, PANEL_LABEL_STRING,
            "Number:", PANEL_VALUE_DISPLAY_LENGTH, 5, PANEL_MIN_VALUE, 0,
            PANEL_MAX_VALUE, 99, PANEL_VALUE, 25, NULL);
  xv_create(panel, PANEL_NUMERIC_TEXT, XV_X, 200, XV_Y, 215, PANEL_LABEL_STRING,
            "Number:", PANEL_VALUE_DISPLAY_LENGTH, 5, PANEL_MIN_VALUE, 0,
            PANEL_MAX_VALUE, 99, PANEL_VALUE, 0, PANEL_INACTIVE, TRUE, NULL);

  xv_create(panel, PANEL_SLIDER, XV_X, 20, XV_Y, 255, PANEL_SHOW_VALUE, FALSE,
            PANEL_SHOW_RANGE, FALSE, PANEL_MIN_VALUE, 0, PANEL_MAX_VALUE, 100,
            PANEL_VALUE, 40, PANEL_SLIDER_WIDTH, 120, PANEL_TICKS, 5, NULL);
  xv_create(panel, PANEL_SLIDER, XV_X, 200, XV_Y, 255, PANEL_SHOW_VALUE, FALSE,
            PANEL_SHOW_RANGE, FALSE, PANEL_MIN_VALUE, 0, PANEL_MAX_VALUE, 100,
            PANEL_VALUE, 40, PANEL_SLIDER_WIDTH, 120, PANEL_SLIDER_END_BOXES,
            TRUE, NULL);
  xv_create(panel, PANEL_SLIDER, XV_X, 390, XV_Y, 255, PANEL_SHOW_VALUE, FALSE,
            PANEL_SHOW_RANGE, FALSE, PANEL_MIN_VALUE, 0, PANEL_MAX_VALUE, 100,
            PANEL_VALUE, 40, PANEL_SLIDER_WIDTH, 100, PANEL_INACTIVE, TRUE,
            NULL);
  xv_create(panel, PANEL_GAUGE, XV_X, 20, XV_Y, 295, PANEL_SHOW_RANGE, FALSE,
            PANEL_MIN_VALUE, 0, PANEL_MAX_VALUE, 100, PANEL_VALUE, 40,
            PANEL_GAUGE_WIDTH, 120, PANEL_TICKS, 5, NULL);
  xv_create(panel, PANEL_SLIDER, XV_X, 560, XV_Y, 60, PANEL_SHOW_VALUE, FALSE,
            PANEL_SHOW_RANGE, FALSE, PANEL_MIN_VALUE, 0, PANEL_MAX_VALUE, 100,
            PANEL_VALUE, 40, PANEL_SLIDER_WIDTH, 100, PANEL_DIRECTION,
            PANEL_VERTICAL, NULL);

  xv_create(panel, PANEL_LIST, XV_X, 20, XV_Y, 335, PANEL_LIST_TITLE, "List",
            PANEL_LIST_DISPLAY_ROWS, 5, PANEL_LIST_WIDTH, 120,
            PANEL_LIST_STRINGS, "Row one", "Row two", "Row three", "Row four",
            "Row five", "Row six", "Row seven", "Row eight", "Row nine",
            "Row ten", NULL, PANEL_LIST_SELECT, 1, TRUE, NULL);
  xv_create(panel, PANEL_LIST, XV_X, 200, XV_Y, 335, PANEL_LIST_DISPLAY_ROWS, 4,
            PANEL_LIST_WIDTH, 100, PANEL_CHOOSE_ONE, FALSE, PANEL_LIST_STRINGS,
            "Row one", "Row two", NULL, PANEL_INACTIVE, TRUE, NULL);
  xv_create(panel, PANEL_MULTILINE_TEXT, XV_X, 390, XV_Y, 335,
            PANEL_DISPLAY_ROWS, 4, PANEL_VALUE_DISPLAY_LENGTH, 20, PANEL_VALUE,
            "Some text", NULL);
  xv_create(panel, PANEL_MESSAGE, XV_X, 390, XV_Y, 295, PANEL_LABEL_STRING,
            "Message", NULL);
  xv_create(panel, PANEL_MESSAGE, XV_X, 470, XV_Y, 295, PANEL_LABEL_STRING,
            "Bold", PANEL_LABEL_BOLD, TRUE, NULL);
  xv_create(panel, PANEL_DROP_TARGET, XV_X, 540, XV_Y, 215, NULL);
}

int main(int argc, char** argv) {
  Frame frame;
  xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv, NULL);
  frame = (Frame)xv_create(XV_NULL, FRAME, FRAME_LABEL, "Controls", XV_X, 40,
                           XV_Y, 40, XV_WIDTH, 660, XV_HEIGHT, 520,
                           FRAME_SHOW_FOOTER, TRUE, FRAME_LEFT_FOOTER, "Left",
                           FRAME_RIGHT_FOOTER, "Right", NULL);
  if (argc > 1 && strcmp(argv[1], "popup") == 0) {
    Frame popup;
    xv_set(frame, XV_WIDTH, 260, XV_HEIGHT, 160, NULL);
    panel = (Panel)xv_create(frame, PANEL, NULL);
    popup = (Frame)xv_create(frame, FRAME_CMD, FRAME_LABEL, "Popup", XV_X, 360,
                             XV_Y, 40, XV_WIDTH, 260, XV_HEIGHT, 160,
                             FRAME_CMD_PUSHPIN_IN, TRUE, XV_SHOW, TRUE, NULL);
    panel = (Panel)xv_get(popup, FRAME_CMD_PANEL);
    xv_create(panel, PANEL_BUTTON, XV_X, 20, XV_Y, 20, PANEL_LABEL_STRING,
              "Apply", NULL);
  } else {
    panel = (Panel)xv_create(frame, PANEL, NULL);
    controls(frame);
    xv_create(panel, SCROLLBAR, SCROLLBAR_DIRECTION, SCROLLBAR_VERTICAL,
              SCROLLBAR_OBJECT_LENGTH, 200, SCROLLBAR_VIEW_LENGTH, 50, NULL);
  }
  xv_main_loop(frame);
  return 0;
}

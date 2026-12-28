// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

// Shows a window of Elementary for measure.sh to take pictures of.
// Usage: efl-window <palette> <title> <x> <y> <width> <height> <content>
// The content is "empty", "white" (without a frame), "focus" (controls that
// take the focus, and a tool tip) or "scroll" (a list with a scroll bar).
#include <Elementary.h>
#include <stdlib.h>
#include <string.h>

static void put(Evas_Object* object, int x, int y, int w, int h) {
  evas_object_move(object, x, y);
  evas_object_resize(object, w, h);
  evas_object_show(object);
}

static void add_controls(Evas_Object* window) {
  Evas_Object* button = elm_button_add(window);
  elm_object_text_set(button, "HI");
  elm_object_tooltip_text_set(button, "HI HI");
  put(button, 40, 30, 120, 27);
  Evas_Object* entry = elm_entry_add(window);
  elm_entry_single_line_set(entry, EINA_TRUE);
  elm_entry_scrollable_set(entry, EINA_TRUE);
  elm_entry_entry_set(entry, "HI");
  put(entry, 40, 80, 120, 27);
  Evas_Object* check = elm_check_add(window);
  elm_object_text_set(check, "HI");
  put(check, 40, 130, 60, 27);
  put(elm_slider_add(window), 40, 180, 120, 27);
}

static void add_list(Evas_Object* window) {
  Evas_Object* list = elm_list_add(window);
  for (int i = 0; i < 60; i++) {
    elm_list_item_append(list, "HI", NULL, NULL, NULL, NULL);
  }
  elm_list_go(list);
  put(list, 20, 20, 300, 220);
}

EAPI_MAIN int elm_main(int argc, char** argv) {
  if (argc != 8) {
    return 2;
  }
  const char* content = argv[7];
  elm_config_palette_set(argv[1]);
  elm_config_focus_highlight_enabled_set(EINA_TRUE);
  elm_config_focus_highlight_animate_set(EINA_FALSE);
  Evas_Object* window = elm_win_add(NULL, argv[2], ELM_WIN_BASIC);
  elm_win_title_set(window, argv[2]);
  Evas_Object* ground = NULL;
  if (strcmp(content, "white") == 0) {
    elm_win_borderless_set(window, EINA_TRUE);
    ground = evas_object_rectangle_add(evas_object_evas_get(window));
    evas_object_color_set(ground, 255, 255, 255, 255);
  } else {
    ground = elm_bg_add(window);
  }
  evas_object_size_hint_weight_set(ground, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
  elm_win_resize_object_add(window, ground);
  evas_object_show(ground);
  if (strcmp(content, "focus") == 0) {
    elm_win_focus_highlight_enabled_set(window, EINA_TRUE);
    add_controls(window);
  } else if (strcmp(content, "scroll") == 0) {
    add_list(window);
  }
  put(window, atoi(argv[3]), atoi(argv[4]), atoi(argv[5]), atoi(argv[6]));
  elm_run();
  return 0;
}
ELM_MAIN()

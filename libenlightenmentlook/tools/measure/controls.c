// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

// Shows Elementary's controls in every state and writes a picture of each.
// Usage: efl-controls <directory for the pictures> <palette> <scale>
#include <Ecore_Evas.h>
#include <Elementary.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct {
  const char* name;
  Evas_Object* object;
  int x;
  int y;
  int w;
  int h;
} Control;

static Control controls[80];
static int control_count = 0;
static Evas_Object* window;
static const char* out;
static const char* palette;

static void run(double seconds) {
  const double end = ecore_time_get() + seconds;
  while (ecore_time_get() < end) {
    ecore_main_loop_iterate();
    usleep(2000);
  }
}

static Evas_Object* add(const char* name, Evas_Object* object, int x, int y,
                        int w, int h) {
  evas_object_show(object);
  controls[control_count++] = (Control){name, object, x, y, w, h};
  return object;
}

// Gives the controls their places, at least as large as the theme wants them,
// which it says only once the main loop has run.
static void place_all(void) {
  for (int i = 0; i < control_count; i++) {
    const Control* c = &controls[i];
    int w = 0;
    int h = 0;
    elm_layout_sizing_eval(c->object);
    evas_object_smart_calculate(c->object);
    evas_object_size_hint_min_get(c->object, &w, &h);
    if (c->w > w) {
      w = c->w;
    }
    if (c->h > h) {
      h = c->h;
    }
    evas_object_move(c->object, c->x, c->y);
    evas_object_resize(c->object, w, h);
    printf("%s %d %d %d %d\n", c->name, c->x, c->y, w, h);
  }
}

// The whole window, as PPM.
static void picture(const char* name, const char* state) {
  char path[512];
  int w = 0;
  int h = 0;
  evas_object_geometry_get(window, NULL, NULL, &w, &h);
  Ecore_Evas* canvas = ecore_evas_ecore_evas_get(evas_object_evas_get(window));
  ecore_evas_manual_render(canvas);
  const unsigned int* pixels = ecore_evas_buffer_pixels_get(canvas);
  snprintf(path, sizeof path, "%s/%s-%s-%s.ppm", out, palette, name, state);
  FILE* file = fopen(path, "wb");
  fprintf(file, "P6 %d %d 255\n", w, h);
  for (int i = 0; i < w * h; i++) {
    const unsigned char rgb[3] = {pixels[i] >> 16, pixels[i] >> 8, pixels[i]};
    fwrite(rgb, 1, 3, file);
  }
  fclose(file);
}

static void item(Evas_Object* list, const char* label, Eina_Bool selected) {
  Elm_Object_Item* made =
      elm_list_item_append(list, label, NULL, NULL, NULL, NULL);
  if (selected) {
    elm_list_item_selected_set(made, EINA_TRUE);
  }
}

static Evas_Object* text(Evas_Object* object, const char* label) {
  elm_object_text_set(object, label);
  return object;
}

EAPI_MAIN int elm_main(int argc, char** argv) {
  if (argc < 4) {
    return 2;
  }
  out = argv[1];
  palette = argv[2];
  const double scale = atof(argv[3]);
  elm_config_scale_set(scale);
  elm_config_palette_set(palette);
  elm_config_focus_highlight_enabled_set(EINA_TRUE);
  elm_config_focus_highlight_animate_set(EINA_FALSE);
  elm_config_focus_autoscroll_mode_set(ELM_FOCUS_AUTOSCROLL_MODE_NONE);
  window = elm_win_util_standard_add("measure", "Measure");
  elm_win_focus_highlight_enabled_set(window, EINA_TRUE);
  const int s = (int)scale;
  evas_object_resize(window, 760 * s, 620 * s);
  evas_object_show(window);
#define AT(x) ((x) * s)
  add("button", text(elm_button_add(window), "HI"), AT(20), AT(20), AT(80), 0);
  Evas_Object* o = add("button-disabled", text(elm_button_add(window), "HI"),
                       AT(120), AT(20), AT(80), 0);
  elm_object_disabled_set(o, EINA_TRUE);
  const char* kinds[] = {"off", "on", "off-disabled", "on-disabled"};
  static char labels[24][32];
  int used = 0;
  for (int i = 0; i < 4; i++) {
    for (int kind = 0; kind < 3; kind++) {
      char* label = labels[used++];
      snprintf(label, 32, "%s-%s",
               kind == 0   ? "check"
               : kind == 1 ? "radio"
                           : "toggle",
               kinds[i]);
      Evas_Object* mark =
          kind == 1 ? elm_radio_add(window) : elm_check_add(window);
      if (kind == 2) {
        elm_object_style_set(mark, "toggle");
      }
      elm_object_text_set(mark, kind == 2 ? "" : "HI");
      if (kind == 1) {
        elm_radio_state_value_set(mark, 1);
        elm_radio_value_set(mark, i % 2);
      } else {
        elm_check_state_set(mark, i % 2);
      }
      elm_object_disabled_set(mark, i > 1);
      add(label, mark, AT(20 + i * 100), AT(60 + kind * 40), 0, 0);
    }
  }
  for (int i = 0; i < 2; i++) {
    o = elm_entry_add(window);
    elm_entry_single_line_set(o, EINA_TRUE);
    elm_entry_scrollable_set(o, EINA_TRUE);
    elm_entry_entry_set(o, "HI");
    elm_object_disabled_set(o, i);
    add(i ? "entry-disabled" : "entry", o, AT(20 + i * 130), AT(180), AT(110),
        0);
    o = elm_spinner_add(window);
    elm_spinner_value_set(o, 5);
    elm_object_disabled_set(o, i);
    add(i ? "spinner-disabled" : "spinner", o, AT(20 + i * 130), AT(220),
        AT(110), 0);
    o = elm_hoversel_add(window);
    elm_object_text_set(o, "HI");
    elm_object_disabled_set(o, i);
    add(i ? "drop-down-disabled" : "drop-down", o, AT(20 + i * 130), AT(260),
        AT(110), 0);
    o = elm_slider_add(window);
    elm_slider_min_max_set(o, 0, 10);
    elm_slider_value_set(o, 4);
    elm_slider_indicator_show_set(o, EINA_FALSE);
    elm_object_disabled_set(o, i);
    add(i ? "slider-disabled" : "slider", o, AT(20 + i * 200), AT(300), AT(180),
        0);
  }
  o = elm_progressbar_add(window);
  elm_progressbar_value_set(o, 0.4);
  elm_progressbar_unit_format_set(o, NULL);
  add("progress", o, AT(20), AT(340), AT(180), 0);
  o = elm_separator_add(window);
  elm_separator_horizontal_set(o, EINA_TRUE);
  add("separator", o, AT(220), AT(345), AT(180), 0);
  o = elm_frame_add(window);
  elm_object_text_set(o, "Group");
  add("frame", o, AT(20), AT(380), AT(180), AT(90));
  o = elm_list_add(window);
  for (int i = 0; i < 14; i++) {
    item(o, "HI", i == 1);
  }
  elm_list_select_mode_set(o, ELM_OBJECT_SELECT_MODE_ALWAYS);
  elm_list_go(o);
  add("list", o, AT(220), AT(380), AT(180), AT(200));
  o = elm_toolbar_add(window);
  elm_toolbar_shrink_mode_set(o, ELM_TOOLBAR_SHRINK_NONE);
  elm_toolbar_select_mode_set(o, ELM_OBJECT_SELECT_MODE_ALWAYS);
  elm_toolbar_homogeneous_set(o, EINA_FALSE);
  elm_toolbar_align_set(o, 0);
  for (int i = 0; i < 3; i++) {
    Elm_Object_Item* made = elm_toolbar_item_append(o, NULL, "HI", NULL, NULL);
    if (i == 0) {
      elm_toolbar_item_selected_set(made, EINA_TRUE);
    }
  }
  add("toolbar", o, AT(430), AT(20), AT(300), 0);
  o = elm_segment_control_add(window);
  for (int i = 0; i < 3; i++) {
    Elm_Object_Item* made = elm_segment_control_item_add(o, NULL, "HI");
    if (i == 1) {
      elm_segment_control_item_selected_set(made, EINA_TRUE);
    }
  }
  add("segments", o, AT(430), AT(90), AT(180), 0);
  Evas_Object* menu = elm_menu_add(window);
  elm_menu_item_add(menu, NULL, NULL, "HI", NULL, NULL);
  elm_menu_item_add(menu, NULL, NULL, "HI", NULL, NULL);
  elm_menu_item_separator_add(menu, NULL);
  Elm_Object_Item* sub = elm_menu_item_add(menu, NULL, NULL, "HI", NULL, NULL);
  elm_menu_item_add(menu, sub, NULL, "HI", NULL, NULL);
  Elm_Object_Item* gray = elm_menu_item_add(menu, NULL, NULL, "HI", NULL, NULL);
  elm_object_item_disabled_set(gray, EINA_TRUE);
  Evas_Object* panes = elm_panes_add(window);
  add("panes", panes, AT(430), AT(140), AT(120), AT(80));

  Evas* evas = evas_object_evas_get(window);
  unsigned int time = 1000;
  run(0.5);
  place_all();
  run(0.7);
  picture("all", "rest");
  evas_event_feed_mouse_in(evas, time++, NULL);
  for (int i = 0; i < control_count; i++) {
    const char* which = controls[i].name;
    if (strstr(which, "disabled") || !strcmp(which, "separator") ||
        !strcmp(which, "frame") || !strcmp(which, "progress") ||
        !strcmp(which, "panes")) {
      continue;
    }
    int x, y, w, h;
    evas_object_geometry_get(controls[i].object, &x, &y, &w, &h);
    int at_x = x + w / 2;
    int at_y = y + h / 2;
    if (!strcmp(which, "slider")) {
      at_x = x + (int)(w * 0.42);
    }
    evas_event_feed_mouse_move(evas, at_x, at_y, time += 10, NULL);
    run(0.4);
    picture(which, "hover");
    evas_event_feed_mouse_down(evas, 1, EVAS_BUTTON_NONE, time += 10, NULL);
    run(0.4);
    picture(which, "pressed");
    evas_event_feed_mouse_move(evas, 2, 2, time += 10, NULL);
    evas_event_feed_mouse_up(evas, 1, EVAS_BUTTON_NONE, time += 10, NULL);
    elm_object_focus_set(controls[i].object, EINA_TRUE);
    run(0.3);
    picture(which, "focus");
  }
  elm_menu_move(menu, AT(560), AT(300));
  evas_object_show(menu);
  run(0.6);
  picture("menu", "rest");
  evas_event_feed_mouse_move(evas, AT(585), AT(320), time += 10, NULL);
  run(0.4);
  picture("menu", "hover");
  return 0;
}
ELM_MAIN()

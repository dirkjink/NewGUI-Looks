// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgliderlook/private/glider_colors.hpp>
#include <libgliderlook/private/glider_control_look.hpp>
#include <libgliderlook/private/glider_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// The look Glider's menus and lists. All sizes and colors:
// docs/glider-look.md.

namespace gliderlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus: the line of the text between the edges of an item ---
constexpr float menu_room_above = 3;
constexpr float menu_room_below = 2;
// the mark of an item, and the label after it; from the left side of the item
constexpr float menu_mark_left = 6;
constexpr float menu_mark_size = 14;
constexpr float menu_label_left = 24;

// --- Lists ---
constexpr float list_text_inset = 4;
constexpr float title_height = 23;

// The place of an item of a menu that is chosen, or of an open title.
void draw_chosen(DrawContext& context, const gfx::Rect& rect) {
  if (!has_area(rect)) {
    return;
  }
  // unlike a button it has a single line, dark all around
  const Face face = shaded_face(theme_of(context.palette).accent);
  draw_face(context.canvas, rect, face, BorderFlags{});
  gfx::Rect line = rect;
  draw_lines(context.canvas, line, face.dark);
}

}  // namespace

// --- Menus ---

void GliderControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // it rises above what is below
    draw_face(context.canvas, rect, tab_face(theme_of(context.palette), true));
  }
}

void GliderControlLook::draw_menu_background(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags /*flags*/,
                                             BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // the outermost line is NewGUI's
    draw_face(context.canvas, rect, tab_face(theme_of(context.palette), true));
  }
}

void GliderControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_chosen(context, rect);
  }
}

void GliderControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_chosen(context, rect);
  }
}

gfx::Color GliderControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float GliderControlLook::menu_corner_radius() const { return 0; }

Insets GliderControlLook::menu_shadow_insets() const { return {}; }

void GliderControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                         gfx::Rect /*menu*/) const {
  // the windows have none either
}

Insets GliderControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_room_above,
          .right = base_->menu_item_margins(text).right,
          .bottom = menu_room_below};
}

void GliderControlLook::draw_menu_item_mark(DrawContext& context,
                                            const gfx::Rect& margin,
                                            const gfx::Color& color,
                                            ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  const float size = scaled(menu_mark_size, context.text);
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float top = margin.y0 + std::floor((margin.height() - size) / 2);
  const gfx::Rect mark{left, top, left + size, top + size};
  if (!(top >= margin.y0) || !(mark.x1 <= margin.x1)) {
    return;
  }
  // a check box, the edges of which have the color of the item it stands on
  const Theme theme = theme_of(context.palette);
  const Palette& palette = context.palette;
  const bool chosen =
      !flags.has(ControlState::disabled) &&
      color == palette.get(ColorRole::menu_selected_item_text) &&
      color != palette.get(ColorRole::menu_item_text);
  draw_face(context.canvas, mark,
            plain_face(chosen ? theme.accent : theme.paper, theme.field, true));
  draw_tick(context.canvas, mark, text_color_of(theme, flags),
            size / menu_mark_size);
}

bool GliderControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool GliderControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> GliderControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void GliderControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags,
                                      ListKind /*kind*/) const {
  // from side to side; the one under the mouse is not marked
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float GliderControlLook::list_row_text_inset(const text::TextSystem& text,
                                             ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color GliderControlLook::list_item_text_color(const Palette& palette,
                                                   ControlStateFlags flags,
                                                   ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return theme_of(palette).gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void GliderControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                        const gfx::Color& /*base*/,
                                        bool expanded, ControlStateFlags flags,
                                        ListKind /*kind*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    draw_latch(context.canvas, rect, expanded, text_color_of(theme, flags),
               theme.field, scale_of(context.text));
  }
}

// --- Column lists ---

float GliderControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void GliderControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // a button, up to the next one
  const State hovered =
      flags.has(ControlState::hover) ? State::hover : State::rest;
  draw_face(
      context.canvas, rect,
      button_face(theme_of(context.palette),
                  flags.has(ControlState::clicked) ? State::pressed : hovered));
}

void GliderControlLook::draw_column_title_separator(
    DrawContext& /*context*/, gfx::Rect /*rect*/, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation /*orientation*/) const {
  // each title has its own line
}

void GliderControlLook::draw_sort_indicator(DrawContext& context,
                                            gfx::Rect rect,
                                            const gfx::Color& /*base*/,
                                            bool ascending,
                                            bool primary) const {
  // it points to where the values get larger
  const Theme theme = theme_of(context.palette);
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::down : ArrowDirection::up,
             primary ? theme.ink : theme.gray, scale_of(context.text), 5);
}

bool GliderControlLook::bold_sorted_column_title() const { return false; }

text::FontRole GliderControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color GliderControlLook::column_title_text_color(
    const Palette& palette) const {
  return theme_of(palette).ink;
}

bool GliderControlLook::column_row_dividers() const { return false; }

}  // namespace gliderlook::details

// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsawfishlook/private/sawfish_colors.hpp>
#include <libsawfishlook/private/sawfish_control_look.hpp>
#include <libsawfishlook/private/sawfish_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// The look Sawfish's menus and lists. All sizes and colors:
// docs/sawfish-look.md.

namespace sawfishlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus: the line of the text between the edges of an item ---
constexpr float menu_item_room = 3;
// the mark of an item, and the label after it; from the left side of the item
constexpr float menu_mark_left = 5;
constexpr float menu_mark_size = 8;
// the cross as measured
constexpr float cross_cells = 5;
constexpr float menu_label_left = 18;

// --- Lists ---
constexpr float list_text_inset = 4;
constexpr float title_height = 18;

}  // namespace

// --- Menus ---

void SawfishControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    draw_box(context.canvas, rect, silver_face(theme), theme.line,
             Border::bottom);
  }
}

void SawfishControlLook::draw_menu_background(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags /*flags*/,
                                              BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // flat; the line around it is NewGUI's
    fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
  }
}

void SawfishControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_face(context.canvas, rect,
              accent_face(accent_of(context.palette).color));
  }
}

void SawfishControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_face(context.canvas, rect,
              accent_face(accent_of(context.palette).color));
  }
}

gfx::Color SawfishControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float SawfishControlLook::menu_corner_radius() const { return 0; }

Insets SawfishControlLook::menu_shadow_insets() const { return {}; }

void SawfishControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                          gfx::Rect /*menu*/) const {
  // the windows have none either
}

Insets SawfishControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_item_room,
          .right = base_->menu_item_margins(text).right,
          .bottom = menu_item_room};
}

void SawfishControlLook::draw_menu_item_mark(DrawContext& context,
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
  // the cross of a window's button, in the color of the label
  draw_cross(context.canvas, mark,
             flags.has(ControlState::disabled) ? theme_of(context.palette).gray
                                               : color,
             size / cross_cells);
}

bool SawfishControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool SawfishControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> SawfishControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void SawfishControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags flags,
                                       ListKind /*kind*/) const {
  // from side to side; the one under the mouse is not marked
  if (flags.has(ControlState::activated)) {
    // as an item of a menu, but without the light line
    Face face =
        accent_face(context.palette.get(ColorRole::list_selected_background));
    face.raised = false;
    draw_face(context.canvas, row, face);
  }
}

float SawfishControlLook::list_row_text_inset(const text::TextSystem& text,
                                              ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color SawfishControlLook::list_item_text_color(const Palette& palette,
                                                    ControlStateFlags flags,
                                                    ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return theme_of(palette).gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void SawfishControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                         const gfx::Color& /*base*/,
                                         bool expanded, ControlStateFlags flags,
                                         ListKind /*kind*/) const {
  if (has_area(rect)) {
    draw_arrow(context.canvas, rect,
               expanded ? ArrowDirection::down : ArrowDirection::right,
               text_color_of(theme_of(context.palette), flags),
               scale_of(context.text));
  }
}

// --- Column lists ---

float SawfishControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void SawfishControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  // draw_column_title_separator() draws the lines between them
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const Face face = silver_face(theme);
  draw_box(context.canvas, rect,
           flags.has(ControlState::clicked) ? held(face) : face, theme.line,
           Border::bottom);
}

void SawfishControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  // \a rect is the whole title
  if (has_area(rect) && orientation == layout::Orientation::vertical) {
    gfx::Rect edge = rect;
    draw_lines(context.canvas, edge, theme_of(context.palette).line,
               Border::right);
  }
}

void SawfishControlLook::draw_sort_indicator(DrawContext& context,
                                             gfx::Rect rect,
                                             const gfx::Color& /*base*/,
                                             bool ascending,
                                             bool primary) const {
  // it points to where the values get larger
  const Theme theme = theme_of(context.palette);
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::down : ArrowDirection::up,
             primary ? theme.ink : theme.gray, scale_of(context.text));
}

bool SawfishControlLook::bold_sorted_column_title() const { return false; }

text::FontRole SawfishControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color SawfishControlLook::column_title_text_color(
    const Palette& palette) const {
  return theme_of(palette).ink;
}

bool SawfishControlLook::column_row_dividers() const { return false; }

}  // namespace sawfishlook::details

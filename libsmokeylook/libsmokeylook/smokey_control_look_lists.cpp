// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsmokeylook/private/smokey_colors.hpp>
#include <libsmokeylook/private/smokey_control_look.hpp>
#include <libsmokeylook/private/smokey_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// The look Smokey's menus and lists. All sizes and colors:
// docs/smokey-look.md.

namespace smokeylook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus: the line of the text between the edges of an item ---
constexpr float menu_item_room = 3;
// the mark of an item, and the label after it; from the left side of the item
constexpr float menu_mark_left = 5;
constexpr float menu_mark_size = 7;
constexpr float menu_label_left = 18;

// --- Lists ---
constexpr float list_text_inset = 4;
constexpr float title_height = 25;

}  // namespace

// --- Menus ---

void SmokeyControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    draw_paper(context.canvas, rect, theme);
    // the relief of the original above and below
    gfx::Rect edge = rect;
    draw_lines(context.canvas, edge, theme.light, Border::top);
    draw_lines(context.canvas, edge, theme.edge, Border::bottom);
    draw_lines(context.canvas, edge, theme.shade, Border::bottom);
  }
}

void SmokeyControlLook::draw_menu_background(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags /*flags*/,
                                             BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // the outermost line around it is NewGUI's
    const Theme theme = theme_of(context.palette);
    draw_paper(context.canvas, rect, theme);
    gfx::Rect edge = rect;
    draw_lines(context.canvas, edge, theme.shade,
               BorderFlags(Border::right) | Border::bottom);
    edge = rect;
    draw_lines(context.canvas, edge, theme.light,
               BorderFlags(Border::left) | Border::top);
  }
}

void SmokeyControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_box(context.canvas, rect, hover_face(theme_of(context.palette)));
  }
}

void SmokeyControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_box(context.canvas, rect, hover_face(theme_of(context.palette)));
  }
}

gfx::Color SmokeyControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float SmokeyControlLook::menu_corner_radius() const { return 0; }

Insets SmokeyControlLook::menu_shadow_insets() const { return {}; }

void SmokeyControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                         gfx::Rect /*menu*/) const {
  // the windows have none either
}

Insets SmokeyControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_item_room,
          .right = base_->menu_item_margins(text).right,
          .bottom = menu_item_room};
}

void SmokeyControlLook::draw_menu_item_mark(DrawContext& context,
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
  // a tick in the color of the label
  draw_tick(context.canvas, mark,
            flags.has(ControlState::disabled) ? theme_of(context.palette).gray
                                              : color,
            size / menu_mark_size);
}

bool SmokeyControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool SmokeyControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> SmokeyControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void SmokeyControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags,
                                      ListKind /*kind*/) const {
  // from side to side; the one under the mouse is not marked
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float SmokeyControlLook::list_row_text_inset(const text::TextSystem& text,
                                             ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color SmokeyControlLook::list_item_text_color(const Palette& palette,
                                                   ControlStateFlags flags,
                                                   ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return theme_of(palette).gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void SmokeyControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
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

float SmokeyControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void SmokeyControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // a button, up to the next one
  const Theme theme = theme_of(context.palette);
  const Face hovered =
      flags.has(ControlState::hover) ? hover_face(theme) : button_face(theme);
  draw_box(context.canvas, rect,
           flags.has(ControlState::clicked) ? pressed_face(theme) : hovered);
}

void SmokeyControlLook::draw_column_title_separator(
    DrawContext& /*context*/, gfx::Rect /*rect*/, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation /*orientation*/) const {
  // each title has its own line
}

void SmokeyControlLook::draw_sort_indicator(DrawContext& context,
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

bool SmokeyControlLook::bold_sorted_column_title() const { return false; }

text::FontRole SmokeyControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color SmokeyControlLook::column_title_text_color(
    const Palette& palette) const {
  return theme_of(palette).ink;
}

bool SmokeyControlLook::column_row_dividers() const { return false; }

}  // namespace smokeylook::details

// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libescolook/private/esco_colors.hpp>
#include <libescolook/private/esco_control_look.hpp>
#include <libescolook/private/esco_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cmath>

// The look Esco's menus and lists. All sizes and colors:
// docs/looks/esco-look.md.

namespace escolook::details {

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

}  // namespace

// --- Menus ---

void EscoControlLook::draw_menu_bar_background(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    draw_box(context.canvas, rect, plain_face(theme.paper), theme.line,
             Border::bottom);
  }
}

void EscoControlLook::draw_menu_background(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // flat; the line around it is NewGUI's
    fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
  }
}

void EscoControlLook::draw_menu_item_background(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags,
                                                BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_face(context.canvas, rect,
              accent_face(accent_of(context.palette).color));
  }
}

void EscoControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_face(context.canvas, rect,
              accent_face(accent_of(context.palette).color));
  }
}

Insets EscoControlLook::menu_item_margins(const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_item_room,
          .right = flat_look().menu_item_margins(text).right,
          .bottom = menu_item_room};
}

void EscoControlLook::draw_menu_item_mark(DrawContext& context,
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
  // a cross in the color of the label
  draw_cross(context.canvas, mark,
             flags.has(ControlState::disabled) ? theme_of(context.palette).gray
                                               : color,
             size / menu_mark_size);
}

// --- Lists ---

void EscoControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags,
                                    ListKind /*kind*/) const {
  // from side to side; the one under the mouse is not marked
  if (flags.has(ControlState::activated)) {
    draw_face(context.canvas, row,
              accent_face(accent_of(context.palette).color));
  }
}

gfx::Color EscoControlLook::list_item_text_color(const Palette& palette,
                                                 ControlStateFlags flags,
                                                 ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return theme_of(palette).gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void EscoControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                      const gfx::Color& /*base*/, bool expanded,
                                      ControlStateFlags flags,
                                      ListKind /*kind*/) const {
  if (has_area(rect)) {
    draw_arrow(context.canvas, rect,
               expanded ? ArrowDirection::down : ArrowDirection::right,
               text_color_of(theme_of(context.palette), flags),
               scale_of(context.text));
  }
}

// --- Column lists ---

void EscoControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  // draw_column_title_separator() draws the lines between them
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const Face hovered =
      flags.has(ControlState::hover) ? hover_face(theme) : button_face(theme);
  draw_box(context.canvas, rect,
           flags.has(ControlState::clicked) ? pressed_face(theme) : hovered,
           theme.line, Border::bottom);
}

void EscoControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  // \a rect is the whole title
  if (has_area(rect) && orientation == layout::Orientation::vertical) {
    gfx::Rect edge = rect;
    draw_lines(context.canvas, edge, theme_of(context.palette).line,
               Border::right);
  }
}

void EscoControlLook::draw_sort_indicator(DrawContext& context, gfx::Rect rect,
                                          const gfx::Color& /*base*/,
                                          bool ascending, bool primary) const {
  // it points to where the values get larger
  const Theme theme = theme_of(context.palette);
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::down : ArrowDirection::up,
             primary ? theme.ink : theme.gray, scale_of(context.text));
}

gfx::Color EscoControlLook::column_title_text_color(
    const Palette& palette) const {
  return theme_of(palette).ink;
}

}  // namespace escolook::details

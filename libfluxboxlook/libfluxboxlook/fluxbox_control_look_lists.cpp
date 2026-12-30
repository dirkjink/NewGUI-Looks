// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfluxboxlook/private/fluxbox_colors.hpp>
#include <libfluxboxlook/private/fluxbox_control_look.hpp>
#include <libfluxboxlook/private/fluxbox_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cmath>

// The look Fluxbox's menus and lists. All sizes and colors:
// docs/fluxbox-look.md.

namespace fluxboxlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus: nothing but the line of the text ---
constexpr float menu_item_room = 0;
// the mark of an item, and the label after it; from the left side of the item
constexpr float menu_mark_left = 5;
constexpr float menu_mark_size = 8;
constexpr float menu_label_left = 18;

// --- Lists ---

}  // namespace

// --- Menus ---

void FluxboxControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    draw_box(context.canvas, rect, theme, face_of(theme), Border::bottom);
  }
}

void FluxboxControlLook::draw_menu_background(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags /*flags*/,
                                              BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // one surface from its first to its last item; the line around it is
    // NewGUI's
    fill(context.canvas, rect,
         gradient(rect, face_of(theme_of(context.palette))));
  }
}

void FluxboxControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, rect,
         context.palette.get(ColorRole::menu_selected_background));
  }
}

void FluxboxControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, rect,
         context.palette.get(ColorRole::menu_selected_background));
  }
}

Insets FluxboxControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_item_room,
          .right = flat_look().menu_item_margins(text).right,
          .bottom = menu_item_room};
}

void FluxboxControlLook::draw_menu_item_mark(DrawContext& context,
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
  // on the chosen item, which has the color of the mark, that of its label
  gfx::Color shown = accent_of(context.palette).face.top;
  if (flags.has(ControlState::disabled)) {
    shown = theme_of(context.palette).gray;
  } else if (flags.has(ControlState::activated)) {
    shown = color;
  }
  fill(context.canvas, mark, shown);
}

// --- Lists ---

gfx::Color FluxboxControlLook::list_item_text_color(const Palette& palette,
                                                    ControlStateFlags flags,
                                                    ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return theme_of(palette).gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void FluxboxControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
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

void FluxboxControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  // draw_column_title_separator() draws the lines between them; one that is
  // held is lit from below
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const Ends face = face_of(theme);
  draw_box(context.canvas, rect, theme,
           flags.has(ControlState::clicked)
               ? Ends{.top = face.bottom, .bottom = face.top}
               : face,
           Border::bottom);
}

void FluxboxControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  // \a rect is the whole title
  if (has_area(rect) && orientation == layout::Orientation::vertical) {
    gfx::Rect edge = rect;
    draw_lines(context.canvas, edge, theme_of(context.palette).line,
               Border::right);
  }
}

void FluxboxControlLook::draw_sort_indicator(DrawContext& context,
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

gfx::Color FluxboxControlLook::column_title_text_color(
    const Palette& palette) const {
  return theme_of(palette).ink;
}

}  // namespace fluxboxlook::details

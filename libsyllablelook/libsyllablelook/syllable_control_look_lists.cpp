// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsyllablelook/private/syllable_colors.hpp>
#include <libsyllablelook/private/syllable_control_look.hpp>
#include <libsyllablelook/private/syllable_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <array>
#include <cmath>

// The look Syllable's menus and lists. All sizes and colors:
// docs/looks/syllable-look.md.

namespace syllablelook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus: the line of the text between the edges of an item ---
constexpr float menu_room_above = 2;
constexpr float menu_room_below = 2;
// the mark of an item, and the label after it; from the left side of the item
constexpr float menu_mark_left = 4;
constexpr float menu_mark_size = 7;
constexpr float menu_label_left = 17;

// --- Lists ---

// The place of an item of a menu that is chosen, or of an open title.
void draw_chosen(DrawContext& context, const gfx::Rect& rect) {
  fill(context.canvas, rect,
       context.palette.get(ColorRole::menu_selected_background));
}

}  // namespace

// --- Menus ---

void SyllableControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // the dark line below is there already: NewGUI draws it for each bar
    const Theme theme = theme_of(context.palette);
    gfx::Rect inside = rect;
    draw_halves(context.canvas, inside, theme.light, theme.shadow,
                ngui::look::all_borders & ~BorderFlags(Border::bottom));
    fill(context.canvas, inside, theme.menu);
  }
}

void SyllableControlLook::draw_menu_background(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // the outermost line is NewGUI's
    const Theme theme = theme_of(context.palette);
    draw_plate(context.canvas, rect, theme, theme.menu);
  }
}

void SyllableControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_chosen(context, rect);
  }
}

void SyllableControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_chosen(context, rect);
  }
}

Insets SyllableControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_room_above,
          .right = flat_look().menu_item_margins(text).right,
          .bottom = menu_room_below};
}

void SyllableControlLook::draw_menu_item_mark(DrawContext& context,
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
  draw_tick(context.canvas, mark,
            flags.has(ControlState::disabled) ? theme_of(context.palette).gray
                                              : color,
            size / menu_mark_size);
}

// --- Lists ---

void SyllableControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags,
                                        ListKind /*kind*/) const {
  // the one under the mouse is not marked
  if (!flags.has(ControlState::activated) || !has_area(row)) {
    return;
  }
  const gfx::Color color =
      context.palette.get(ColorRole::list_selected_background);
  // it is round at the left: how much each of the outermost rows leaves out
  constexpr std::array<float, 4> missing{4, 2, 1, 1};
  constexpr auto count = static_cast<float>(missing.size());
  if (row.height() < 2 * count || row.width() < 2 * count) {
    fill(context.canvas, row, color);
    return;
  }
  fill(context.canvas, {row.x0, row.y0 + count, row.x1, row.y1 - count}, color);
  float at = 0;
  for (const float left : missing) {
    fill(context.canvas,
         {row.x0 + left, row.y0 + at, row.x1, row.y0 + at + line_width}, color);
    fill(context.canvas,
         {row.x0 + left, row.y1 - at - line_width, row.x1, row.y1 - at}, color);
    at += line_width;
  }
}

gfx::Color SyllableControlLook::list_item_text_color(const Palette& palette,
                                                     ControlStateFlags flags,
                                                     ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return theme_of(palette).gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void SyllableControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                          const gfx::Color& /*base*/,
                                          bool expanded,
                                          ControlStateFlags flags,
                                          ListKind /*kind*/) const {
  if (has_area(rect)) {
    draw_latch(context.canvas, rect, expanded,
               text_color_of(theme_of(context.palette), flags),
               scale_of(context.text));
  }
}

// --- Column lists ---

void SyllableControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/) const {
  if (!has_area(rect)) {
    return;
  }
  // a button, up to the next one; as measured, it looks the same while it is
  // held
  const Theme theme = theme_of(context.palette);
  draw_face(context.canvas, rect, raised_face(theme, theme.column));
}

void SyllableControlLook::draw_column_title_separator(
    DrawContext& /*context*/, gfx::Rect /*rect*/, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation /*orientation*/) const {
  // each title has its own line
}

void SyllableControlLook::draw_sort_indicator(DrawContext& context,
                                              gfx::Rect rect,
                                              const gfx::Color& /*base*/,
                                              bool ascending,
                                              bool primary) const {
  // it points to where the values get larger
  const Theme theme = theme_of(context.palette);
  draw_scaled_arrow(context.canvas, rect,
                    ascending ? ArrowDirection::down : ArrowDirection::up,
                    primary ? theme.ink : theme.gray, scale_of(context.text),
                    5);
}

gfx::Color SyllableControlLook::column_title_text_color(
    const Palette& palette) const {
  return theme_of(palette).ink;
}

}  // namespace syllablelook::details

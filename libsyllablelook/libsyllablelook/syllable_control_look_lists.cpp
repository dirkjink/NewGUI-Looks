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

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

// The look Syllable's menus and lists. All sizes and colors:
// docs/syllable-look.md.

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
constexpr float list_text_inset = 4;
constexpr float title_height = 20;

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

gfx::Color SyllableControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float SyllableControlLook::menu_corner_radius() const { return 0; }

Insets SyllableControlLook::menu_shadow_insets() const { return {}; }

void SyllableControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                           gfx::Rect /*menu*/) const {
  // the windows have none either
}

Insets SyllableControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_room_above,
          .right = base_->menu_item_margins(text).right,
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

bool SyllableControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool SyllableControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> SyllableControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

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

float SyllableControlLook::list_row_text_inset(const text::TextSystem& text,
                                               ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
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

float SyllableControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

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
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::down : ArrowDirection::up,
             primary ? theme.ink : theme.gray, scale_of(context.text), 5);
}

bool SyllableControlLook::bold_sorted_column_title() const { return false; }

text::FontRole SyllableControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color SyllableControlLook::column_title_text_color(
    const Palette& palette) const {
  return theme_of(palette).ink;
}

bool SyllableControlLook::column_row_dividers() const { return false; }

}  // namespace syllablelook::details

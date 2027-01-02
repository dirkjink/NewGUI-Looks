// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/private/jugendstil_colors.hpp>
#include <libjugendstillook/private/jugendstil_control_look.hpp>
#include <libjugendstillook/private/jugendstil_drawing.hpp>
#include <libjugendstillook/private/jugendstil_tree_drawing.hpp>

#include <liblookcommon/drawing.hpp>
#include <liblookcommon/shadow.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

namespace jugendstillook::details {
using lookcommon::has_area;
using lookcommon::is_hot;
using lookcommon::is_sidebar;
using ngui::look::ControlState;

namespace {
bool is_tree(ListKind kind) {
  return kind == ListKind::outline || kind == ListKind::sidebar_outline;
}

constexpr float menu_radius = 9;
constexpr lookcommon::Shadow menu_shadow{
    .drop = 3, .blur = 7, .spread = 1, .opacity = 0.24F};

void menu_selection(DrawContext& context, gfx::Rect rect,
                    ControlStateFlags flags) {
  if (!flags.has(ControlState::activated)) {
    return;
  }
  rect.inset_by(3, 2);
  if (!has_area(rect)) {
    return;
  }
  const auto& palette = context.palette;
  const gfx::RRect shape{.rect = rect, .radii = gfx::Radii::uniform(6)};
  context.canvas.fill_rrect(
      shape, {.color = palette.get(ColorRole::menu_selected_background)});
  context.canvas.stroke_rrect(
      shape, {.color = palette.get(ColorRole::menu_selected_border)});
}
}  // namespace

void JugendstilControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  const auto& palette = context.palette;
  const auto paper = palette.get(ColorRole::panel_background);
  context.canvas.fill_rect(
      rect, lookcommon::falling_paint(
                rect, palette.get(ColorRole::document_background),
                mix(paper, metal(palette), 0.08F)));
}

void JugendstilControlLook::draw_menu_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  const auto& palette = context.palette;
  inlay(context.canvas,
        {.rect = rect, .radii = gfx::Radii::uniform(menu_radius)},
        palette.get(ColorRole::control_border), gold,
        palette.get(ColorRole::menu_background));
  rect.inset_by(2, 2);
}

void JugendstilControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  menu_selection(context, rect, flags);
}

void JugendstilControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  menu_selection(context, rect, flags);
}

gfx::Color JugendstilControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float JugendstilControlLook::menu_corner_radius() const { return menu_radius; }

Insets JugendstilControlLook::menu_shadow_insets() const {
  const auto reach = menu_shadow.reach();
  return {.left = reach,
          .top = reach - menu_shadow.drop,
          .right = reach,
          .bottom = reach + menu_shadow.drop};
}

void JugendstilControlLook::draw_menu_shadow(DrawContext& context,
                                             gfx::Rect menu) const {
  if (has_area(menu)) {
    lookcommon::draw_shadow(
        context.canvas,
        {.rect = menu, .radii = gfx::Radii::uniform(menu_radius)}, menu_shadow);
  }
}

Insets JugendstilControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  const auto room =
      std::max(0.0F, scaled(27, text) - lookcommon::line_height(text) - 1);
  const float top = std::min(room, std::ceil(room / 2) + 1);
  return {.left = scaled(24, text),
          .top = top,
          .right = scaled(16, text),
          .bottom = room - top};
}

void JugendstilControlLook::draw_menu_item_mark(DrawContext& context,
                                                const gfx::Rect& margin,
                                                const gfx::Color& color,
                                                ControlStateFlags flags) const {
  check(context.canvas, lookcommon::square_in(margin, scaled(16, context.text)),
        flags.has(ControlState::disabled) ? muted(context.palette) : color);
}

std::optional<gfx::Color> JugendstilControlLook::list_background(
    const Palette& palette, ListKind kind) const {
  if (is_tree(kind)) {
    return tree::paper(palette);
  }
  if (is_sidebar(kind)) {
    return mix(palette.get(ColorRole::panel_background),
               palette.get(ColorRole::control_border), 0.065F);
  }
  return palette.get(ColorRole::list_background);
}

void JugendstilControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                          const gfx::Color& base,
                                          ControlStateFlags flags,
                                          ListKind kind) const {
  if (!has_area(row)) {
    return;
  }
  if (is_tree(kind)) {
    tree::row_background(context, row, flags);
    return;
  }
  const auto& palette = context.palette;
  const auto selected = palette.get(ColorRole::list_selected_background);
  if (flags.has(ControlState::activated)) {
    const bool sidebar = is_sidebar(kind);
    const auto radius = sidebar ? 5.0F : 0.0F;
    const auto bottom = flags.has(ControlState::selected_below) ? 0.0F : radius;
    const gfx::RRect shape{
        .rect = row,
        .radii = {.tl = radius, .tr = radius, .br = bottom, .bl = bottom}};
    context.canvas.fill_rrect(shape, {.color = selected});
    if (sidebar && row.height() >= 10 && row.width() >= 10) {
      diamond(context.canvas, {row.x0 + 4, center(row).y}, 2, 3.8F,
              palette.get(ColorRole::menu_selected_border));
    }
  } else if (is_hot(flags)) {
    context.canvas.fill_rect(
        row, {.color = mix(list_background(palette, kind).value_or(base),
                           selected, 0.12F)});
  }
}

gfx::Color JugendstilControlLook::list_item_text_color(const Palette& palette,
                                                       ControlStateFlags flags,
                                                       ListKind kind) const {
  const bool selected = flags.has(ControlState::activated);
  if (is_tree(kind)) {
    const auto text = tree::lettering(palette, selected);
    const auto base =
        selected ? tree::selection(palette) : tree::paper(palette);
    return flags.has(ControlState::disabled) ? mix(text, base, 0.34F) : text;
  }
  const auto color = palette.get(selected ? ColorRole::list_selected_item_text
                                          : ColorRole::list_item_text);
  const auto ground = palette.get(selected ? ColorRole::list_selected_background
                                           : ColorRole::list_background);
  return flags.has(ControlState::disabled) ? mix(color, ground, 0.34F) : color;
}

void JugendstilControlLook::draw_list_latch(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    bool expanded, ControlStateFlags flags, ListKind kind) const {
  if (!has_area(rect)) {
    return;
  }
  if (is_tree(kind)) {
    if (rect.width() > 2 * rect.height()) {
      const auto unit = rect.height() / 28;
      const auto y = center(rect).y;
      tree::latch(context.canvas, disk({rect.x0 + (10 * unit), y}, 10 * unit),
                  expanded, flags);
      tree::motif(
          context.canvas,
          expanded ? tree::Motif::folder_open : tree::Motif::folder_closed,
          {.at = {rect.x0 + (44 * unit), y}, .x = unit, .y = unit});
    } else {
      tree::latch(context.canvas,
                  lookcommon::square_in(rect, rect.height() * .75F), expanded,
                  flags);
    }
    return;
  }
  const auto box = lookcommon::square_in(rect, scaled(14, context.text));
  context.canvas.fill_ellipse(
      box, {.color = lookcommon::is_pressed(flags) ? brass : pine});
  context.canvas.stroke_rrect(lookcommon::capsule_of(box), {.color = gold});
  arrow(context.canvas, box.inset_by_copy(3, 3),
        expanded ? ArrowDirection::down : ArrowDirection::right, ivory);
}

void JugendstilControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const auto& palette = context.palette;
  const auto paper = palette.get(ColorRole::panel_background);
  const auto edge = metal(palette);
  context.canvas.fill_rect(
      rect, lookcommon::falling_paint(
                rect, paper, mix(paper, edge, is_hot(flags) ? 0.26F : 0.14F)));
  lookcommon::draw_lines(context.canvas, rect, edge, Border::bottom);
}

void JugendstilControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  const bool horizontal = orientation == layout::Orientation::horizontal;
  lookcommon::draw_lines(context.canvas, rect, metal(context.palette),
                         horizontal ? Border::bottom : Border::right);
}

void JugendstilControlLook::draw_sort_indicator(DrawContext& context,
                                                gfx::Rect rect,
                                                const gfx::Color& /*base*/,
                                                bool ascending,
                                                bool primary) const {
  arrow(context.canvas, rect,
        ascending ? ArrowDirection::up : ArrowDirection::down,
        primary ? column_title_text_color(context.palette)
                : muted(context.palette));
}

gfx::Color JugendstilControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_text);
}

}  // namespace jugendstillook::details

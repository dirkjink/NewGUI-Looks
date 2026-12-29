// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde1look/private/kde1_control_look.hpp>

#include <libkde1look/kde1_look.hpp>
#include <libkde1look/private/kde1_colors.hpp>
#include <libkde1look/private/kde1_drawing.hpp>
#include <libkde1look/private/kde1_window_decorator.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/glyph_run.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/flat_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

// The controls of the look KDE 1: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors:
// docs/kde1-look.md.

namespace kde1look::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 26;
constexpr float button_side_inset = 8;
// the arrow of a button with a menu, and the room it takes at the right
constexpr float button_arrow_room = 16;

// --- Drop-downs: a field with a button of a scroll bar's width ---
constexpr float menu_field_size = 25;
constexpr float drop_down_width = 16;
constexpr float arrow_depth = 4;

// --- Check boxes and radio buttons ---
constexpr float mark_size = 13;
constexpr float check_inset = 3;
constexpr float radio_size = 12;

// A radio button: the outer line in the shade ('s') and the light ('l'), the
// black inner one ('#') and the weaker light ('m'), the inside ('o') with the
// dot ('x') and the dots of the focus ('.')
constexpr auto radio = std::to_array<std::string_view>(
    {"    ssss    ", "  ss####ss  ", " s##.o.o##l ", " s#ooooo.ml ",
     "s#.ooxxoooml", "s#ooxxxxo.ml", "s#.oxxxxooml", "s#oooxxoo.ml",
     " s#.oooooml ", " smmo.o.mml ", "  llmmmmll  ", "    llll    "});

// --- Sliders ---
constexpr gfx::Size slider_thumb{9, 16};
constexpr float slider_channel = 4;
constexpr float tick_length = 4;

// --- Switches: a field and a button in it, since KDE has none ---
constexpr gfx::Size switch_area{34, 16};

// --- Text fields ---
constexpr float field_size = 22;
constexpr float text_side_inset = 4;
// what widgets::TextView keeps above and below its line
constexpr float text_view_inset = 1;

// The height a text field's text view needs for one line.
float text_view_height(const text::TextSystem& system) {
  const text::FontHeight height = system.height(text::FontRole::plain);
  return std::ceil(height.ascent + height.descent + height.leading + 1) +
         (2 * text_view_inset);
}

bool is_on(ControlStateFlags flags) {
  return flags.has_any(ControlState::activated |
                       ControlState::partially_activated);
}

bool is_pressed(ControlStateFlags flags) {
  return flags.has(ControlState::clicked) && !flags.has(ControlState::disabled);
}

bool is_sunken(ControlStateFlags flags) {
  return is_on(flags) || is_pressed(flags);
}

// Whether a button has an edge: a flat one only when there is something to say.
bool has_edge(ControlStateFlags flags) {
  return !flags.has(ControlState::flat) || is_sunken(flags) ||
         (flags.has(ControlState::hover) && !flags.has(ControlState::disabled));
}

gfx::Color text_color_of(const Palette& palette) {
  return palette.get(ColorRole::control_text);
}

// The focus: dots along the inside of \a rect.
void draw_focus(DrawContext& context, const gfx::Rect& rect,
                ControlStateFlags flags) {
  if (shows_focus(flags)) {
    draw_dotted(context.canvas, rect,
                context.palette.get(ColorRole::keyboard_navigation));
  }
}

// What lies between a button's side and its label: a default one has a black
// line around its edge.
float frame_inset(ControlStateFlags flags) {
  return flags.has(ControlState::default_button) ? edge_width + line_width
                                                 : edge_width;
}

// Buttons that are on have the pattern of a scroll bar.
gfx::Color button_fill(const Shades& shades, ControlStateFlags flags) {
  return is_on(flags) && !is_pressed(flags) ? shades.groove : shades.surface;
}

// A button in \a rect, which on return is the area inside its edge.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  if (has_area(rect) && has_edge(flags)) {
    const Shades shades = panel_shades(context.palette);
    gfx::Canvas& canvas = context.canvas;
    gfx::Rect body = rect;
    if (flags.has(ControlState::default_button)) {
      draw_lines(canvas, body, shades.line, borders);
    }
    draw_surface(canvas, body, shades,
                 is_sunken(flags) ? Edge::pressed : Edge::button,
                 button_fill(shades, flags), borders);
  }
  rect = inset_sides(rect, frame_inset(flags), borders);
}

// The surface inside the edge draw_button() drew: NewGUI draws the two apart.
void draw_button_inside(DrawContext& context, const gfx::Rect& rect,
                        ControlStateFlags flags) {
  if (has_edge(flags)) {
    fill(context.canvas, rect,
         button_fill(panel_shades(context.palette), flags));
  }
  draw_focus(context, rect.inset_by_copy(line_width, line_width), flags);
}

// What a check box and a radio button are filled with. Disabled ones look like
// the others; only their label is gray.
gfx::Color mark_fill(const Palette& palette, ControlStateFlags flags) {
  return is_pressed(flags) ? palette.get(ColorRole::panel_background)
                           : palette.get(ColorRole::document_background);
}

// The sign in them: gray between on and off.
gfx::Color mark_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::partially_activated)
             ? panel_shades(palette).disabled
             : palette.get(ColorRole::control_mark);
}

// The channel of a slider: a sunken edge around nothing, or around \a color.
void draw_slider_channel(DrawContext& context, gfx::Rect bar,
                         const gfx::Color& color) {
  if (has_area(bar)) {
    const Shades shades = panel_shades(context.palette);
    draw_edge(context.canvas, bar, shades, Edge::held);
    if (color != shades.surface && bar.x0 >= bar.x1 - edge_width) {
      bar = {bar.x0 - line_width, bar.y0, bar.x1 + line_width, bar.y1};
    } else if (color != shades.surface && bar.y0 >= bar.y1 - edge_width) {
      bar = {bar.x0, bar.y0 - line_width, bar.x1, bar.y1 + line_width};
    }
    fill(context.canvas, bar, color);
  }
}

// The thumb of a slider with marks: a button that ends in a tip, below or at
// the right.
void draw_pointed_thumb(DrawContext& context, const gfx::Rect& rect,
                        bool horizontal) {
  const float width = horizontal ? rect.width() : rect.height();
  const float length = horizontal ? rect.height() : rect.width();
  constexpr float widest = 128;
  const float tip = std::floor((width - 1) / 2);
  if (!has_area(rect) || width > widest || !(tip >= 1) || length <= tip + 2) {
    return;
  }
  const Shades shades = panel_shades(context.palette);
  // \a along the bar, \a depth across it
  const auto draw = [&](float along0, float depth0, float along1, float depth1,
                        const gfx::Color& with) {
    fill(context.canvas,
         horizontal ? gfx::Rect{rect.x0 + along0, rect.y0 + depth0,
                                rect.x0 + along1, rect.y0 + depth1}
                    : gfx::Rect{rect.x0 + depth0, rect.y0 + along0,
                                rect.x0 + depth1, rect.y0 + along1},
         with);
  };
  const float straight = length - tip;
  draw(0, 0, width, straight, shades.surface);
  draw(1, 1, width - 2, 2, shades.midlight);
  draw(1, 1, 2, straight, shades.midlight);
  draw(0, 0, width - 1, 1, shades.light);
  draw(0, 1, 1, straight, shades.light);
  draw(width - 2, 1, width - 1, straight, shades.shade);
  draw(width - 1, 0, width, straight, shades.line);
  // the tip, one line of pixels after the other
  for (std::int32_t i = 0; i < static_cast<std::int32_t>(tip); i++) {
    const auto line = static_cast<float>(i);
    const float depth = straight + line;
    const float from = line + 1;
    const float to = width - 1 - line;
    draw(from, depth, to, depth + 1, shades.surface);
    draw(from, depth, from + 1, depth + 1, shades.light);
    if (to - 2 > from) {
      draw(to - 2, depth, to - 1, depth + 1, shades.shade);
    }
    draw(to - 1, depth, to, depth + 1, shades.line);
  }
}

}  // namespace

Kde1ControlLook::Kde1ControlLook() : base_(ngui::look::create_flat_look()) {}

LookInfo Kde1ControlLook::info() const {
  // KDE takes the font of the desktop's settings.
  return {.id = kde1_look_id,
          .display_name = "KDE 1",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> Kde1ControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<Kde1WindowDecorator>(text);
}

std::optional<Palette> Kde1ControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return kde1_palette(dark, accent);
}

// --- Labels ---

layout::Alignment Kde1ControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float Kde1ControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float Kde1ControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// Draws a label by \a draw, which gets the distance from its place, its flags
// and its color. Disabled it is embossed: once in the light, once in gray.
template <typename Draw>
void draw_with_emboss(const Palette& palette, ControlStateFlags flags,
                      const gfx::Color* text_color, bool emboss,
                      const Draw& draw) {
  if (!flags.has(ControlState::disabled)) {
    draw(0.0F, flags, text_color);
    return;
  }
  const Shades shades = panel_shades(palette);
  const ControlStateFlags enabled =
      flags & ~ControlStateFlags(ControlState::disabled);
  if (emboss) {
    draw(line_width, enabled, &shades.emboss);
  }
  draw(0.0F, enabled, &shades.disabled);
}

gfx::Rect moved(const gfx::Rect& rect, float by) {
  return {rect.x0 + by, rect.y0 + by, rect.x1 + by, rect.y1 + by};
}

}  // namespace

void Kde1ControlLook::draw_label(DrawContext& context, std::string_view label,
                                 gfx::Rect rect, const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const gfx::Color* text_color) const {
  draw_with_emboss(
      context.palette, flags, text_color, true,
      [&](float by, ControlStateFlags state, const gfx::Color* color) {
        base_->draw_label(context, label, moved(rect, by), base, state, color);
      });
}

void Kde1ControlLook::draw_label(DrawContext& context, std::string_view label,
                                 gfx::Rect rect, const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const layout::Alignment& alignment,
                                 const gfx::Color* text_color) const {
  draw_with_emboss(
      context.palette, flags, text_color, true,
      [&](float by, ControlStateFlags state, const gfx::Color* color) {
        base_->draw_label(context, label, moved(rect, by), base, state,
                          alignment, color);
      });
}

void Kde1ControlLook::draw_label(DrawContext& context, std::string_view label,
                                 const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const gfx::Point& where,
                                 const gfx::Color* text_color) const {
  draw_with_emboss(
      context.palette, flags, text_color, true,
      [&](float by, ControlStateFlags state, const gfx::Color* color) {
        base_->draw_label(context, label, base, state,
                          gfx::Point{where.x + by, where.y + by}, color);
      });
}

void Kde1ControlLook::draw_label(DrawContext& context, std::string_view label,
                                 gfx::ImageHandle icon, gfx::Rect rect,
                                 const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const layout::Alignment& alignment,
                                 const gfx::Color* text_color) const {
  // an icon would be there twice
  draw_with_emboss(
      context.palette, flags, text_color, icon == gfx::ImageHandle{},
      [&](float by, ControlStateFlags state, const gfx::Color* color) {
        base_->draw_label(context, label, icon, moved(rect, by), base, state,
                          alignment, color);
      });
}

// --- Sizes ---

Insets Kde1ControlLook::frame_insets(const text::TextSystem& text,
                                     FrameType frame_type,
                                     ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
      return even(frame_inset(flags));
    case FrameType::menu_field:
    case FrameType::group:
    case FrameType::text_control:
    case FrameType::scroll_view:
      return even(edge_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets Kde1ControlLook::background_insets(const text::TextSystem& text,
                                          BackgroundType background_type,
                                          ControlStateFlags flags) const {
  Insets insets = base_->background_insets(text, background_type, flags);
  if (background_type == BackgroundType::button ||
      background_type == BackgroundType::button_with_pop_up) {
    insets.left = insets.right = scaled(button_side_inset, text);
  }
  if (background_type == BackgroundType::button_with_pop_up) {
    insets.right = scaled(button_arrow_room, text);
  }
  return insets;
}

std::optional<float> Kde1ControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the selected tab, which is 2 higher than the others, and the line of the
  // page below
  constexpr float tab_bar_height = 25;
  switch (kind) {
    case ControlKind::button:
      return scaled(button_size, text);
    case ControlKind::menu_field:
      return scaled(menu_field_size, text);
    case ControlKind::text_control:
      // the line never lies on the border
      return std::max(scaled(field_size, text),
                      text_view_height(text) + (2 * edge_width));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets Kde1ControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(edge_width, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets Kde1ControlLook::mark_focus_insets(const text::TextSystem& text) const {
  // widgets::CheckBox puts its box this far from its top but its label in the
  // middle of its height, which is the font's and 7 pixels: the room centers
  // the box beside the label
  constexpr float label_room = 7;
  const text::FontHeight font = text.height(text::FontRole::plain);
  const float height = std::ceil(font.ascent + font.descent) + label_room;
  const float room =
      std::max(0.0F, std::floor((height - scaled(mark_size, text)) / 2));
  return {.left = 0, .top = room, .right = 0, .bottom = room};
}

text::FontRole Kde1ControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> Kde1ControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{
      .left = 0, .top = edge_width, .right = edge_width, .bottom = edge_width};
}

std::optional<gfx::Size> Kde1ControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const float along = scaled(slider_thumb.w, text);
  const float across = scaled(slider_thumb.h, text);
  return orientation == layout::Orientation::horizontal
             ? gfx::Size{along, across}
             : gfx::Size{across, along};
}

gfx::Size Kde1ControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void Kde1ControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void Kde1ControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void Kde1ControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags);
  const float room = scaled(button_arrow_room, context.text);
  draw_control_arrow(
      context.canvas, {rect.x1 - room, rect.y0, rect.x1, rect.y1},
      ArrowDirection::down, text_color_of(context.palette),
      panel_shades(context.palette), flags.has(ControlState::disabled),
      scaled(arrow_depth, context.text));
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void Kde1ControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags /*flags*/,
    BorderFlags borders) const {
  if (has_area(rect)) {
    draw_edge(context.canvas, rect, panel_shades(context.palette), Edge::field,
              borders);
  } else {
    rect = inset_sides(rect, edge_width, borders);
  }
}

void Kde1ControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& base,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies just inside the edge
  if (!has_area(rect)) {
    return;
  }
  do_draw_plain_menu_field_background(context, rect, base, flags,
                                      ngui::look::all_borders);
  gfx::Rect text = rect;
  if (popup_indicator) {
    gfx::Rect button = rect;
    button.x0 =
        std::max(rect.x0, rect.x1 - scaled(drop_down_width, context.text));
    text.x1 = button.x0;
    const Shades shades = panel_shades(context.palette);
    draw_surface(context.canvas, button, shades,
                 is_sunken(flags) ? Edge::pressed : Edge::window,
                 shades.surface);
    draw_control_arrow(context.canvas, button, ArrowDirection::down,
                       text_color_of(context.palette), shades,
                       flags.has(ControlState::disabled),
                       scaled(arrow_depth, context.text));
  }
  draw_focus(context, text.inset_by_copy(line_width, line_width), flags);
}

void Kde1ControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  fill(context.canvas, rect,
       context.palette.get(flags.has(ControlState::disabled)
                               ? ColorRole::panel_background
                               : ColorRole::document_background));
}

// --- Check boxes and radio buttons ---

void Kde1ControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const float side = std::min(rect.width(), rect.height());
  rect = box_in(rect, {side, side});
  const Palette& palette = context.palette;
  gfx::Rect inside = rect;
  draw_surface(context.canvas, inside, panel_shades(palette), Edge::field,
               mark_fill(palette, flags));
  if (is_on(flags)) {
    const float inset = std::round(side * check_inset / mark_size);
    draw_check(context.canvas, rect.inset_by_copy(inset, inset),
               mark_color(palette, flags));
  }
  draw_focus(context, inside, flags);
}

void Kde1ControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const float side = std::min(rect.width(), rect.height());
  rect = box_in(rect, {side, side});
  const float width = std::round(side * radio_size / mark_size);
  const gfx::Rect disk = box_in(rect, {width, width});
  const Palette& palette = context.palette;
  const Shades shades = panel_shades(palette);
  const gfx::Color fill = mark_fill(palette, flags);
  const auto draw = [&](char part, const gfx::Color& color) {
    draw_pattern(context.canvas, disk, radio, part, color);
  };
  draw('s', shades.shade);
  draw('#', shades.line);
  draw('m', shades.midlight);
  draw('l', shades.light);
  draw('o', fill);
  draw('x', is_on(flags) ? mark_color(palette, flags) : fill);
  draw('.',
       shows_focus(flags) ? palette.get(ColorRole::keyboard_navigation) : fill);
}

// --- Text fields ---

std::optional<gfx::Color> Kde1ControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  return palette.get(flags.has(ControlState::disabled)
                         ? ColorRole::panel_background
                         : ColorRole::document_background);
}

void Kde1ControlLook::draw_text_control_border(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& base,
                                               ControlStateFlags flags,
                                               BorderFlags borders) const {
  if (!has_area(rect)) {
    rect = inset_sides(rect, edge_width, borders);
    return;
  }
  const Palette& palette = context.palette;
  gfx::Rect inside = rect;
  draw_surface(context.canvas, inside, panel_shades(palette), Edge::field,
               text_control_background(palette, base, flags)
                   .value_or(palette.get(ColorRole::document_background)),
               borders);
  if (flags.has(ControlState::invalid) && !flags.has(ControlState::disabled)) {
    gfx::Rect line = rect;
    draw_lines(context.canvas, line, palette.get(ColorRole::failure), borders);
  }
  rect = inside;
}

void Kde1ControlLook::draw_spinner_button(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags,
                                          BorderFlags /*borders*/) const {
  // NewGUI's spinner says "activated" for the button the mouse holds
  if (has_area(rect)) {
    const Shades shades = panel_shades(context.palette);
    const bool held = is_sunken(flags) && !flags.has(ControlState::disabled);
    draw_surface(context.canvas, rect, shades,
                 held ? Edge::pressed : Edge::button, shades.surface);
  }
}

std::optional<gfx::Color> Kde1ControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // KDE takes the color of selected rows and white text; NewGUI keeps the
  // text's color, which stands out on a light tone of it
  constexpr float tone = 0.35F;
  return mix(palette.get(ColorRole::document_background),
             palette.get(ColorRole::list_selected_background), tone);
}

// --- Sliders ---

gfx::Color Kde1ControlLook::slider_bar_color(const Palette& palette,
                                             const gfx::Color& /*base*/) const {
  return palette.get(ColorRole::panel_background);
}

void Kde1ControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags /*flags*/, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_channel, orientation);
  if (!has_area(bar)) {
    return;
  }
  draw_slider_channel(context, bar, right_fill_color);
  // KDE fills no part of it: only when the application asked for a color
  if (left_fill_color == right_fill_color) {
    return;
  }
  const float scale =
      std::isfinite(slider_scale) ? std::clamp(slider_scale, 0.0F, 1.0F) : 0;
  gfx::Rect before = bar;
  if (orientation == layout::Orientation::horizontal) {
    before.x1 = bar.x0 + (bar.width() * scale);
  } else {
    before.y0 = bar.y1 - (bar.height() * scale);
  }
  if (!has_area(before)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  canvas.save();
  canvas.clip_rect(before);
  draw_slider_channel(context, bar, left_fill_color);
  canvas.restore();
}

void Kde1ControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                      const gfx::Color& /*base*/,
                                      gfx::Color fill_color,
                                      ControlStateFlags /*flags*/,
                                      layout::Orientation orientation) const {
  draw_slider_channel(context, band_of(rect, slider_channel, orientation),
                      fill_color);
}

void Kde1ControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  // neither the mouse nor holding it changes it
  if (!has_area(rect)) {
    return;
  }
  const Shades shades = panel_shades(context.palette);
  gfx::Rect inside = rect;
  draw_surface(context.canvas, inside, shades, Edge::button, shades.surface);
  draw_focus(context, inside, flags);
}

void Kde1ControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the thumb of a slider with marks
  const bool horizontal = orientation == layout::Orientation::horizontal;
  draw_pointed_thumb(context, rect, horizontal);
  gfx::Rect inside = rect.inset_by_copy(edge_width, edge_width);
  const float tip = std::floor((horizontal ? rect.width() : rect.height()) / 2);
  (horizontal ? inside.y1 : inside.x1) -= tip - edge_width;
  draw_focus(context, inside, flags);
}

void Kde1ControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_triangle(context, rect, base, flags, orientation);
}

void Kde1ControlLook::draw_slider_hash_marks(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    std::int32_t count, HashMarkLocation location, ControlStateFlags /*flags*/,
    layout::Orientation orientation) const {
  // \a rect is the bar with the marks' length on either side
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const float start = horizontal ? rect.x0 : rect.y0;
  const float length = (horizontal ? rect.width() : rect.height()) - line_width;
  if (!has_area(rect) || !(length > 0) || !std::isfinite(length)) {
    return;
  }
  // at least the two ends, at most every other pixel: the application's count
  // is unbounded
  constexpr float most = 4096;
  const auto fit =
      static_cast<std::int32_t>(std::min(std::floor(length / 2) + 1, most));
  const std::int32_t marks =
      std::clamp(count, std::int32_t{2}, std::max(fit, std::int32_t{2}));
  const float step = length / static_cast<float>(marks - 1);
  const gfx::Color color = text_color_of(context.palette);
  const auto draw_row = [&](float across) {
    for (std::int32_t i = 0; i < marks; i++) {
      const float along = std::round(start + (static_cast<float>(i) * step));
      context.canvas.fill_rect(
          horizontal ? gfx::Rect{along, across, along + line_width,
                                 across + tick_length}
                     : gfx::Rect{across, along, across + tick_length,
                                 along + line_width},
          {.color = color});
    }
  };
  const auto has = [location](HashMarkLocation wanted) {
    return (static_cast<std::uint32_t>(location) &
            static_cast<std::uint32_t>(wanted)) != 0;
  };
  if (has(HashMarkLocation::top_or_left)) {
    draw_row(horizontal ? rect.y0 : rect.x0);
  }
  if (has(HashMarkLocation::bottom_or_right)) {
    draw_row((horizontal ? rect.y1 : rect.x1) - tick_length);
  }
}

// --- Switches ---

void Kde1ControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                  const gfx::Color& /*base*/,
                                  ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  const Shades shades = panel_shades(palette);
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  gfx::Rect inside = rect;
  // on it has the color of what is selected
  const gfx::Color color = on ? palette.get(ColorRole::list_selected_background)
                              : palette.get(ColorRole::document_background);
  draw_surface(context.canvas, inside, shades, Edge::field,
               disabled ? shades.surface : color);
  if (!has_area(inside)) {
    return;
  }
  const float middle = std::floor((inside.x0 + inside.x1) / 2);
  (on ? inside.x0 : inside.x1) = middle;
  if (has_area(inside)) {
    draw_surface(context.canvas, inside, shades, Edge::window, shades.surface);
    draw_focus(context, inside, flags);
  }
}

// --- Arrows ---

void Kde1ControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& base,
                                       ArrowDirection direction,
                                       ControlStateFlags flags,
                                       float /*tint*/) const {
  // A menu's item gives the color of its text, which is another one when it is
  // selected.
  const Palette& palette = context.palette;
  const gfx::Color color =
      base == palette.get(ColorRole::menu_selected_item_text)
          ? base
          : text_color_of(palette);
  draw_control_arrow(context.canvas, rect, direction, color,
                     panel_shades(palette), flags.has(ControlState::disabled),
                     scaled(arrow_depth, context.text));
}

}  // namespace kde1look::details

namespace kde1look {

std::shared_ptr<const ngui::look::ControlLook> create_kde1_look() {
  return std::make_shared<const details::Kde1ControlLook>();
}

std::expected<void, ngui::Error> register_kde1_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(kde1_look_id), create_kde1_look);
}

}  // namespace kde1look

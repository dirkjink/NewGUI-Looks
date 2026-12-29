// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcruxlook/private/crux_control_look.hpp>

#include <libcruxlook/crux_look.hpp>
#include <libcruxlook/private/crux_colors.hpp>
#include <libcruxlook/private/crux_drawing.hpp>
#include <libcruxlook/private/crux_window_decorator.hpp>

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
#include <cmath>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

// The controls of the look Crux: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/crux-look.md.

namespace cruxlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons and text fields: what lies above and below a line of text ---
constexpr float button_room = 8;
constexpr float text_field_room = 10;
constexpr float button_side_inset = 5;

// --- Drop-downs: the line before the sign and the sign, from the button's
// right edge; its two arrows ---
constexpr float drop_down_line = 21;
constexpr float drop_down_line_height = 7;
constexpr float drop_down_sign = 14;
constexpr float drop_down_arrow = 7;
constexpr float drop_down_gap = 2;

// --- Check boxes and radio buttons, with the room for the focus around them
// ---
constexpr float mark_size = 16;

// --- Sliders: the tube and its shadow, the thumb with the room for the focus
// around it ---
constexpr float slider_tube = 9;
constexpr gfx::Size slider_thumb{20, 15};
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{40, 19};

// --- Text fields ---
constexpr float text_side_inset = 5;
// what widgets::TextView keeps above and below its line
constexpr float text_view_inset = 1;

// --- Sheets of metal, as measured ---
constexpr Plate rest_plate{
    .light = 0xFF, .second = 0xDD, .from = 0xE7, .to = 0xB2, .shade = 0x9B};
constexpr Plate hot_plate{
    .light = 0xFF, .second = 0xEE, .from = 0xF8, .to = 0xC3, .shade = 0xA7};
constexpr Plate held_plate{
    .light = 0xF4, .second = 0xBB, .from = 0xC4, .to = 0x90, .shade = 0x83};
constexpr Plate on_plate{
    .light = 0x83, .second = 0xBB, .from = 0xC4, .to = 0x90, .shade = 0xF4};
constexpr Plate off_plate{
    .light = 0xCE, .second = 0xCE, .from = 0xCE, .to = 0xCE, .shade = 0xCE};

// The height a text field's text view needs for one line.
float text_view_height(const text::TextSystem& system) {
  const text::FontHeight height = system.height(text::FontRole::plain);
  return std::ceil(height.ascent + height.descent + height.leading + 1) +
         (2 * text_view_inset);
}

bool is_pressed(ControlStateFlags flags) {
  return flags.has(ControlState::clicked) && !flags.has(ControlState::disabled);
}

bool is_on(ControlStateFlags flags) {
  return flags.has_any(ControlState::activated |
                       ControlState::partially_activated);
}

bool is_hot(ControlStateFlags flags) {
  return flags.has(ControlState::hover) && !flags.has(ControlState::disabled);
}

// Whether a button shows its border: a flat one only when there is something to
// say.
bool has_surface(ControlStateFlags flags) {
  return !flags.has(ControlState::flat) || is_on(flags) || is_pressed(flags) ||
         is_hot(flags) || shows_focus(flags);
}

// The metal of a button.
const Plate& plate_of(ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return off_plate;
  }
  if (is_pressed(flags)) {
    return held_plate;
  }
  if (is_on(flags)) {
    return on_plate;
  }
  return is_hot(flags) ? hot_plate : rest_plate;
}

// A button in \a rect: with the focus or as the default one it gets smaller by
// the line around it.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  ControlStateFlags flags, BorderFlags borders) {
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  gfx::Rect place = rect;
  const bool focus = shows_focus(flags);
  if (focus || (flags.has(ControlState::default_button) &&
                !flags.has(ControlState::disabled))) {
    // it shows in the corners the line inside it leaves free, too
    fill(canvas, rect, focus ? theme.accent : shadow(1));
    place = inset_sides(place, line_width, borders);
  } else if (flags.has(ControlState::disabled)) {
    // cut into the window: a light line below and at the right
    draw_lines(canvas, place, metal(theme, off_plate.light), borders & lower);
  }
  draw_plate(canvas, theme, inset_sides(place, line_width, borders),
             plate_of(flags), borders);
  draw_rail(canvas, place, line_color_of(theme, flags), borders);
}

// A button in \a rect, which on return is the area for its label.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  if (has_area(rect) && has_surface(flags)) {
    draw_surface(context, rect, flags, borders);
  }
  rect = inset_sides(rect, control_inset, borders);
}

// The part of a button inside the frame draw_button() drew: NewGUI draws the
// two apart, and the surface reaches from the one into the other.
void draw_button_inside(DrawContext& context, const gfx::Rect& rect,
                        ControlStateFlags flags, BorderFlags borders,
                        float inset) {
  if (!has_surface(flags) || !has_area(rect)) {
    return;
  }
  context.canvas.save();
  context.canvas.clip_rect(rect);
  draw_surface(context, inset_sides(rect, -inset, borders), flags, borders);
  context.canvas.restore();
}

// The sign of the drop-down \a rect: a short line, and an arrow up above one
// down.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  const Theme theme = theme_of(context.palette);
  const float line = rect.x1 - scaled(drop_down_line, context.text);
  if (line <= rect.x0) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  gfx::Rect rule =
      box_in({line, rect.y0, line + (2 * line_width), rect.y1},
             {2 * line_width, scaled(drop_down_line_height, context.text)});
  draw_etched_lines(canvas, theme, rule, Border::left);
  const float side = scaled(drop_down_arrow, context.text);
  const float height = std::floor((side + 1) / 2);
  const float left = rect.x1 - scaled(drop_down_sign, context.text);
  const float top = rect.y0 + std::floor((rect.height() - drop_down_gap) / 2);
  const gfx::Color color = text_color_of(theme, flags);
  draw_arrow(canvas, {left, top - height, left + side, top}, ArrowDirection::up,
             color, side);
  const float below = top + drop_down_gap;
  draw_arrow(canvas, {left, below, left + side, below + height},
             ArrowDirection::down, color, side);
}

// The square of a check box or radio button in \a rect.
gfx::Rect mark_square(const gfx::Rect& rect) {
  const float side = std::min(rect.width(), rect.height());
  return box_in(rect, {side, side});
}

// The tube of a slider whose bar is \a rect: NewGUI gives one of another
// thickness.
gfx::Rect tube_of(const gfx::Rect& rect, layout::Orientation orientation) {
  const bool level = orientation == layout::Orientation::horizontal;
  const float missing =
      std::max(0.0F, slider_tube - (level ? rect.height() : rect.width()));
  return band_of(
      level ? rect.inset_by_copy(0, -missing) : rect.inset_by_copy(-missing, 0),
      slider_tube, orientation);
}

}  // namespace

CruxControlLook::CruxControlLook() : base_(ngui::look::create_flat_look()) {}

LookInfo CruxControlLook::info() const {
  // the font is the desktop's, as in GTK
  return {.id = crux_look_id,
          .display_name = "Crux",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> CruxControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<CruxWindowDecorator>(text);
}

std::optional<Palette> CruxControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return crux_palette(dark, accent);
}

// --- Labels ---

layout::Alignment CruxControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float CruxControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float CruxControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// Draws a label with \a draw(by, flags, color): once, or disabled twice, in
// gray over a white one a pixel to the lower right. On dark windows the white
// one would outshine the text.
template <typename Draw>
void draw_etched(const Palette& palette, ControlStateFlags flags,
                 const gfx::Color* text_color, bool has_shadow,
                 const Draw& draw) {
  if (!flags.has(ControlState::disabled)) {
    draw(0.0F, flags, text_color);
    return;
  }
  const Theme theme = theme_of(palette);
  const ControlStateFlags enabled =
      flags & ~ControlStateFlags(ControlState::disabled);
  if (has_shadow && !theme.dark) {
    const gfx::Color white = hex(0xFFFFFF);
    draw(line_width, enabled, &white);
  }
  draw(0.0F, enabled, &theme.gray);
}

}  // namespace

void CruxControlLook::draw_label(DrawContext& context, std::string_view label,
                                 gfx::Rect rect, const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const gfx::Color* text_color) const {
  draw_etched(context.palette, flags, text_color, true,
              [&](float by, ControlStateFlags state, const gfx::Color* color) {
                base_->draw_label(context, label, rect.offset_by_copy(by, by),
                                  base, state, color);
              });
}

void CruxControlLook::draw_label(DrawContext& context, std::string_view label,
                                 gfx::Rect rect, const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const layout::Alignment& alignment,
                                 const gfx::Color* text_color) const {
  draw_etched(context.palette, flags, text_color, true,
              [&](float by, ControlStateFlags state, const gfx::Color* color) {
                base_->draw_label(context, label, rect.offset_by_copy(by, by),
                                  base, state, alignment, color);
              });
}

void CruxControlLook::draw_label(DrawContext& context, std::string_view label,
                                 const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const gfx::Point& where,
                                 const gfx::Color* text_color) const {
  draw_etched(context.palette, flags, text_color, true,
              [&](float by, ControlStateFlags state, const gfx::Color* color) {
                base_->draw_label(context, label, base, state,
                                  gfx::Point{where.x + by, where.y + by},
                                  color);
              });
}

void CruxControlLook::draw_label(DrawContext& context, std::string_view label,
                                 gfx::ImageHandle icon, gfx::Rect rect,
                                 const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const layout::Alignment& alignment,
                                 const gfx::Color* text_color) const {
  // an icon would be there twice
  draw_etched(context.palette, flags, text_color, icon == gfx::ImageHandle{},
              [&](float by, ControlStateFlags state, const gfx::Color* color) {
                base_->draw_label(context, label, icon,
                                  rect.offset_by_copy(by, by), base, state,
                                  alignment, color);
              });
}

// --- Sizes ---

Insets CruxControlLook::frame_insets(const text::TextSystem& text,
                                     FrameType frame_type,
                                     ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
    case FrameType::group:
      return even(control_inset);
    case FrameType::menu_field:
      return even(menu_field_inset);
    case FrameType::text_control:
      return even(field_inset);
    case FrameType::scroll_view:
      return even(line_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets CruxControlLook::background_insets(const text::TextSystem& text,
                                          BackgroundType background_type,
                                          ControlStateFlags flags) const {
  Insets insets = base_->background_insets(text, background_type, flags);
  if (background_type == BackgroundType::button ||
      background_type == BackgroundType::button_with_pop_up) {
    insets.left = insets.right = scaled(button_side_inset, text);
  }
  if (background_type == BackgroundType::button_with_pop_up) {
    insets.right = scaled(drop_down_line, text);
  }
  return insets;
}

std::optional<float> CruxControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the chosen tab, with the page's black line and the light one inside it
  constexpr float tab_bar_room = 9;
  const float line = line_height(text);
  switch (kind) {
    case ControlKind::button:
    case ControlKind::menu_field:
      return line + button_room;
    case ControlKind::text_control:
      return std::max(line + text_field_room,
                      text_view_height(text) + (2 * field_inset));
    case ControlKind::tab_bar:
      return line + tab_bar_room;
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets CruxControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float side = scaled(text_side_inset, text);
  return {
      .left = side, .top = field_inset, .right = side, .bottom = field_inset};
}

Insets CruxControlLook::mark_focus_insets(const text::TextSystem& text) const {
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

text::FontRole CruxControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> CruxControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  // inside the line of the field
  constexpr float edge = 2 * line_width;
  return Insets{.left = 0, .top = edge, .right = edge, .bottom = edge};
}

std::optional<gfx::Size> CruxControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const gfx::Size size{scaled(slider_thumb.w, text),
                       scaled(slider_thumb.h, text)};
  return orientation == layout::Orientation::horizontal
             ? size
             : gfx::Size{size.h, size.w};
}

gfx::Size CruxControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void CruxControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void CruxControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags, borders, control_inset);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void CruxControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags, borders, control_inset);
  if (has_area(rect)) {
    draw_drop_down(context, inset_sides(rect, -control_inset, borders), flags);
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void CruxControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  if (has_area(rect)) {
    // the bar covers all but the focus and the line inside it
    draw_surface(context, rect, flags, borders);
  }
  rect = inset_sides(rect, menu_field_inset, borders);
}

void CruxControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies inside the frame
  const ControlStateFlags face = flags & ~ControlStateFlags(ControlState::flat);
  draw_button_inside(context, rect, face, ngui::look::all_borders,
                     menu_field_inset);
  if (popup_indicator && has_area(rect)) {
    draw_drop_down(context,
                   rect.inset_by_copy(-menu_field_inset, -menu_field_inset),
                   flags);
  }
}

void CruxControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, theme_of(context.palette).paper);
}

// --- Check boxes and radio buttons ---

namespace {

// The place of a mark in its square, inside the room for the focus.
gfx::Rect mark_in(const gfx::Rect& square) {
  return square.inset_by_copy(halo, halo);
}

// The middle of \a rect, \a size at the base font size.
gfx::Rect middle_of(const gfx::Rect& rect, float size,
                    const text::TextSystem& text) {
  const float room = std::max(0.0F, (rect.width() - scaled(size, text)) / 2);
  return rect.inset_by_copy(room, room);
}

}  // namespace

void CruxControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags) const {
  rect = mark_square(rect);
  const gfx::Rect box = mark_in(rect);
  if (!has_area(box)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  if (shows_focus(flags)) {
    fill(canvas, rect, theme.accent);
  }
  constexpr Plate rest{
      .light = 0xFF, .second = 0, .from = 0xE4, .to = 0xAE, .shade = 0x7E};
  constexpr Plate hot{
      .light = 0xFF, .second = 0xEF, .from = 0xEE, .to = 0xD6, .shade = 0xBE};
  constexpr Plate held{
      .light = 0xD0, .second = 0, .from = 0xB8, .to = 0x90, .shade = 0x7E};
  const Plate* plate = &rest;
  if (flags.has(ControlState::disabled)) {
    plate = &off_plate;
  } else if (is_pressed(flags)) {
    // the theme has nothing for this
    plate = &held;
  } else if (is_hot(flags)) {
    plate = &hot;
  }
  gfx::Rect inside = box;
  const gfx::Color line = line_color_of(theme, flags);
  // on dark windows a black sign could not be seen
  const gfx::Color sign = theme.dark ? text_color_of(theme, flags) : line;
  draw_lines(canvas, inside, line);
  draw_plate(canvas, theme, inside, *plate);
  if (flags.has(ControlState::partially_activated)) {
    constexpr gfx::Size bar{6, 2};
    fill(
        canvas,
        box_in(box, {scaled(bar.w, context.text), scaled(bar.h, context.text)}),
        sign);
  } else if (flags.has(ControlState::activated)) {
    if (!flags.has(ControlState::disabled)) {
      constexpr float below = 0.2F;
      canvas.save();
      canvas.clip_rect(inside);
      draw_check(canvas, box.offset_by_copy(line_width, line_width),
                 shadow(below));
      canvas.restore();
    }
    draw_check(canvas, box, sign);
  }
}

void CruxControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags) const {
  rect = mark_square(rect);
  const gfx::Rect circle = mark_in(rect);
  const gfx::Rect inside = circle.inset_by_copy(line_width, line_width);
  if (!has_area(inside)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  if (shows_focus(flags)) {
    canvas.fill_ellipse(rect, {.color = theme.accent});
  }
  const bool on = is_on(flags);
  constexpr float dot = 6;
  if (flags.has(ControlState::disabled)) {
    constexpr std::uint8_t rim = 0x7E;
    constexpr std::uint8_t face = 0xCE;
    canvas.fill_ellipse(circle, {.color = metal(theme, rim)});
    canvas.fill_ellipse(inside, {.color = metal(theme, face)});
    if (on) {
      canvas.fill_ellipse(middle_of(circle, dot, context.text),
                          {.color = line_color_of(theme, flags)});
    }
    return;
  }
  // a ball lit from the upper left; on it is a dent, lit at the lower right
  struct Ball {
    std::uint8_t from = 0;
    std::uint8_t to = 0;
  };
  constexpr Ball rest{.from = 0xF8, .to = 0x80};
  constexpr Ball hot{.from = 0xFB, .to = 0xBE};
  constexpr Ball dent{.from = 0x3E, .to = 0xBC};
  Ball ball = is_hot(flags) ? hot : rest;
  if (on || is_pressed(flags)) {
    ball = dent;
  }
  constexpr std::uint8_t rim = 0x1C;
  canvas.fill_ellipse(circle, {.color = metal(theme, rim)});
  canvas.fill_ellipse(
      inside, slanting(inside, metal(theme, ball.from), metal(theme, ball.to)));
  if (!on) {
    return;
  }
  const gfx::Rect mark = middle_of(circle, dot, context.text);
  constexpr float light = 0.3F;
  canvas.fill_ellipse(mark, {.color = theme.ink});
  if (!theme.dark) {
    canvas.fill_ellipse(mark,
                        slanting(mark, hex(0xFFFFFF, 0), hex(0xFFFFFF, light)));
  }
}

// --- Text fields ---

std::optional<gfx::Color> CruxControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  const Theme theme = theme_of(palette);
  return flags.has(ControlState::disabled) ? theme.paper : theme.field;
}

void CruxControlLook::draw_text_control_border(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               BorderFlags borders) const {
  if (has_area(rect)) {
    gfx::Canvas& canvas = context.canvas;
    const Theme theme = theme_of(context.palette);
    constexpr std::uint8_t dark = 0x9B;
    constexpr std::uint8_t light = 0xFF;
    constexpr std::uint8_t inner = 0xCD;
    constexpr std::uint8_t off_edge = 0xCE;
    gfx::Rect edge = rect;
    if (flags.has(ControlState::disabled)) {
      // two lines that change places
      const gfx::Color line = line_color_of(theme, flags);
      const gfx::Color pale = metal(theme, off_edge);
      fill(canvas, rect, theme.paper);
      draw_lines(canvas, edge, pale, borders);
      edge = rect;
      draw_lines(canvas, edge, line, borders & upper);
      edge = inset_sides(edge, line_width, borders & lower);
      draw_lines(canvas, edge, line, borders & lower);
      draw_lines(canvas, edge, pale, borders & lower);
      draw_lines(canvas, edge, pale, borders & upper);
      draw_lines(canvas, edge, pale, borders & upper);
    } else {
      const bool wrong = flags.has(ControlState::invalid);
      fill(canvas, rect, theme.field);
      if (wrong || shows_focus(flags)) {
        // two lines around a field smaller by one
        const gfx::Color color =
            wrong ? context.palette.get(ColorRole::failure) : theme.accent;
        draw_lines(canvas, edge, color, borders, halo);
        draw_lines(canvas, edge, shadow(1), borders);
      } else {
        // sunk into the window
        draw_lines(canvas, edge, metal(theme, light), borders);
        edge = rect;
        draw_lines(canvas, edge, metal(theme, dark), borders & upper);
        edge = inset_sides(rect, line_width, borders);
        draw_lines(canvas, edge, shadow(1), borders);
        // on a dark field a shade of the window's color would be light
        draw_lines(canvas, edge, theme.dark ? shadow(1) : metal(theme, inner),
                   borders & upper);
      }
    }
  }
  rect = inset_sides(rect, field_inset, borders);
}

void CruxControlLook::draw_spinner_button(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags,
                                          BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // NewGUI says that a button is on while it is held
  const Theme theme = theme_of(context.palette);
  constexpr Plate rest{
      .light = 0xFF, .second = 0, .from = 0xEB, .to = 0xB6, .shade = 0x9B};
  constexpr Plate held{
      .light = 0xCD, .second = 0, .from = 0xC8, .to = 0x93, .shade = 0xF4};
  const Plate* plate = &rest;
  if (flags.has(ControlState::disabled)) {
    plate = &off_plate;
  } else if (is_pressed(flags) || is_on(flags)) {
    plate = &held;
  } else if (is_hot(flags)) {
    plate = &hot_plate;
  }
  draw_lines(context.canvas, rect, line_color_of(theme, flags), Border::left);
  draw_plate(context.canvas, theme, rect, *plate);
}

std::optional<gfx::Color> CruxControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // NewGUI keeps the text's color, which has to be readable on it
  const Theme theme = theme_of(palette);
  constexpr float part = 0.45F;
  return is_light(theme.accent) == is_light(theme.field)
             ? theme.accent
             : mix(theme.field, theme.accent, part);
}

// --- Sliders ---

gfx::Color CruxControlLook::slider_bar_color(const Palette& palette,
                                             const gfx::Color& /*base*/) const {
  constexpr std::uint8_t tube = 0xDE;
  return metal(theme_of(palette), tube);
}

void CruxControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect tube = tube_of(rect, orientation);
  draw_tube(context.canvas, theme_of(context.palette), tube, flags,
            orientation);
  if (left_fill_color == right_fill_color ||
      flags.has(ControlState::disabled)) {
    return;
  }
  // the theme does not fill it, but an application can ask for it
  const float scale =
      std::isfinite(slider_scale) ? std::clamp(slider_scale, 0.0F, 1.0F) : 0;
  gfx::Rect before = tube.inset_by_copy(line_width, line_width);
  if (orientation == layout::Orientation::horizontal) {
    before.x1 = before.x0 + std::round(before.width() * scale);
  } else {
    before.y0 = before.y1 - std::round(before.height() * scale);
  }
  draw_colored_bar(context.canvas, left_fill_color, before, bar_tones,
                   orientation);
}

void CruxControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                      const gfx::Color& base,
                                      gfx::Color fill_color,
                                      ControlStateFlags flags,
                                      layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}

void CruxControlLook::draw_slider_thumb(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags,
                                        layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  if (shows_focus(flags)) {
    // GTK has this around the whole slider, which NewGUI does not hand over
    fill(canvas, rect, theme.accent);
  }
  const gfx::Rect thumb = rect.inset_by_copy(halo, halo);
  const gfx::Rect inside = thumb.inset_by_copy(line_width, line_width);
  if (!has_area(inside)) {
    return;
  }
  draw_rail(canvas, thumb, line_color_of(theme, flags));
  if (flags.has(ControlState::disabled)) {
    draw_plate(canvas, theme, inside, off_plate);
    return;
  }
  constexpr Tones tones{.light = 1.5F, .from = 1.5F, .to = 0.55F, .dark = 0.4F};
  draw_colored_bar(canvas, theme.accent, inside, tones, orientation);
  // a light line near its beginning and a dark one near its end
  constexpr float light = 0.4F;
  constexpr float dark = 0.3F;
  gfx::Rect groove = orientation == layout::Orientation::horizontal
                         ? inside.inset_by_copy(line_width, 0)
                         : inside.inset_by_copy(0, line_width);
  if (has_area(groove)) {
    const bool level = orientation == layout::Orientation::horizontal;
    // the light along it is strongest in its second line
    gfx::Rect along =
        inset_sides(inside, line_width, level ? Border::top : Border::left);
    draw_lines(canvas, along, hex(0xFFFFFF, light),
               level ? Border::top : Border::left);
    draw_lines(canvas, groove, hex(0xFFFFFF, light),
               level ? Border::left : Border::top);
    draw_lines(canvas, groove, shadow(dark),
               level ? Border::right : Border::bottom);
  }
}

void CruxControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // there is one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void CruxControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void CruxControlLook::draw_slider_hash_marks(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    std::int32_t count, HashMarkLocation location, ControlStateFlags flags,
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
  const Theme theme = theme_of(context.palette);
  const gfx::Color color =
      flags.has(ControlState::disabled) ? theme.gray : theme.ink;
  // they stand beside the thumb
  const float thickness = scaled(slider_thumb.h, context.text);
  const float middle =
      horizontal ? (rect.y0 + rect.y1) / 2 : (rect.x0 + rect.x1) / 2;
  const float side = std::floor(middle - (thickness / 2));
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
    draw_row(side - tick_length);
  }
  if (has(HashMarkLocation::bottom_or_right)) {
    draw_row(side + thickness);
  }
}

// --- Switches ---

void CruxControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                  const gfx::Color& /*base*/,
                                  ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // the theme has none: a groove with a button in it, which is at the right end
  // when it is on, beside the accent
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const bool on = flags.has(ControlState::activated);
  gfx::Rect groove = rect;
  if (shows_focus(flags)) {
    draw_lines(canvas, groove, theme.accent);
  }
  const gfx::Rect inside = groove.inset_by_copy(line_width, line_width);
  if (!has_area(inside)) {
    return;
  }
  draw_plate(canvas, theme, inside,
             flags.has(ControlState::disabled) ? off_plate : groove_plate);
  if (on && !flags.has(ControlState::disabled)) {
    draw_colored_bar(canvas, theme.accent, inside, bar_tones);
  }
  draw_rail(canvas, groove, line_color_of(theme, flags));
  const float middle = std::floor((groove.x0 + groove.x1) / 2);
  gfx::Rect thumb = groove;
  (on ? thumb.x0 : thumb.x1) = middle;
  ControlStateFlags state = flags;
  state.set(ControlState::activated, false);
  state.set(ControlState::focused, false);
  if (has_area(thumb)) {
    draw_surface(context, thumb, state, ngui::look::all_borders);
  }
}

// --- Arrows ---

void CruxControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& base,
                                       ArrowDirection direction,
                                       ControlStateFlags flags,
                                       float tint) const {
  constexpr float arrow_size = 7;
  // An item of a menu gives the color of its text and lightens it by this; the
  // others give what the arrow stands on.
  constexpr float menu_tint = 0.75F;
  constexpr float same = 0.001F;
  const Palette& palette = context.palette;
  const bool in_menu =
      std::fabs(tint - menu_tint) < same &&
      (base == palette.get(ColorRole::menu_item_text) ||
       base == palette.get(ColorRole::menu_selected_item_text));
  if (has_area(rect)) {
    draw_arrow(context.canvas, rect, direction,
               in_menu ? base : text_color_of(theme_of(palette), flags),
               scaled(arrow_size, context.text));
  }
}

}  // namespace cruxlook::details

namespace cruxlook {

std::shared_ptr<const ngui::look::ControlLook> create_crux_look() {
  return std::make_shared<const details::CruxControlLook>();
}

std::expected<void, ngui::Error> register_crux_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(crux_look_id), create_crux_look);
}

}  // namespace cruxlook

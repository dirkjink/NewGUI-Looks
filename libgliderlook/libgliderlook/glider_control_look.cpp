// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgliderlook/private/glider_control_look.hpp>

#include <libgliderlook/glider_look.hpp>
#include <libgliderlook/private/glider_colors.hpp>
#include <libgliderlook/private/glider_drawing.hpp>
#include <libgliderlook/private/glider_window_decorator.hpp>

#include <liblookcommon/drawing.hpp>
#include <liblookcommon/themed_control_look.hpp>
#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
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

// The controls of the look Glider: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors:
// docs/glider-look.md.

namespace gliderlook::details {

using lookcommon::is_on;
using lookcommon::is_pressed;
using lookcommon::text_view_height;
using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons: a line of text and what lies above and below it ---
constexpr float button_room = 8;
constexpr float menu_field_room = 10;
constexpr float text_field_room = 8;
constexpr float button_side_inset = 8;

// --- Drop-downs: the room at the right for the arrow ---
constexpr float drop_down_width = 21;
// from the edges of the drop-down to the line before the arrows
constexpr float divider_inset = 3;

// --- Check boxes and radio buttons, with the line of the focus around them ---
constexpr float mark_size = 16;
constexpr float box_size = 14;
constexpr float disk_size = 13;

// --- Sliders: a lane, and a handle over it ---
constexpr float slider_lane = 19;
constexpr gfx::Size slider_thumb{31, 15};
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{38, 19};

// --- Text fields: their two lines and that of the focus ---
constexpr float text_frame_inset = 3;
constexpr float text_side_inset = 4;

// Whether a button shows its border: a flat one only when there is something to
// say.
bool has_surface(ControlStateFlags flags) {
  if (flags.has(ControlState::flat) && flags.has(ControlState::disabled)) {
    return is_on(flags);
  }
  return !flags.has(ControlState::flat) || is_on(flags) || is_pressed(flags) ||
         flags.has(ControlState::hover) || shows_focus(flags);
}

// What a button has to say.
State state_of(ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return is_on(flags) ? State::off_on : State::off;
  }
  if (is_on(flags) || is_pressed(flags)) {
    return State::pressed;
  }
  return flags.has(ControlState::hover) ? State::hover : State::rest;
}

// The color of a sign or a label on a button.
gfx::Color ink_on(const Palette& palette, ControlStateFlags flags) {
  return text_color_of(theme_of(palette), flags);
}

// The line before the arrows of the drop-down \a rect; it is two wide.
gfx::Rect divider_in(const gfx::Rect& rect, const text::TextSystem& text) {
  constexpr float width = 2;
  const float left = rect.x1 - scaled(drop_down_width, text);
  return {left, rect.y0 + divider_inset, left + width, rect.y1 - divider_inset};
}

// A button in \a rect; the default one has a triangle in its corner. With the
// focus there is a line around it, and the button is so much smaller.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  ControlStateFlags flags, BorderFlags borders) {
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  gfx::Rect place = rect;
  if (shows_focus(flags)) {
    draw_focus(canvas, place, theme, borders);
  }
  draw_face(canvas, place, button_face(theme, state_of(flags)), borders);
  if (flags.has(ControlState::default_button) &&
      !flags.has(ControlState::disabled)) {
    draw_default_corner(canvas, inset_sides(place, 2 * line_width, borders),
                        theme, scale_of(context.text));
  }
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
// two apart, each with its own idea of where the mouse is.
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

// The two arrows at the right end of the drop-down \a rect, behind a line; in
// the middle and alone if there is no more room.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  // the arrows and the room between them
  constexpr float arrow_width = 5;
  constexpr float arrow_height = 3;
  constexpr float gap = 6;
  constexpr int arrow_rows = 3;
  const Theme theme = theme_of(context.palette);
  const float width = scaled(drop_down_width, context.text);
  gfx::Rect room = rect;
  if (rect.width() > width + control_inset) {
    const gfx::Rect line = divider_in(rect, context.text);
    const Face face = button_face(theme, state_of(flags));
    const float middle = line.x0 + line_width;
    fill(context.canvas, {line.x0, line.y0, middle, line.y1}, face.dark);
    fill(context.canvas, {middle, line.y0, line.x1, line.y1}, face.light);
    room = {line.x1, rect.y0, rect.x1 - (2 * line_width), rect.y1};
  }
  const float scale = scale_of(context.text);
  const float high = std::round(arrow_height * scale);
  const float all = (2 * high) + std::round(gap * scale);
  const float wide = std::round(arrow_width * scale);
  const float left = room.x0 + std::floor((room.width() - wide) / 2);
  const float top = room.y0 + std::ceil((room.height() - all) / 2);
  const gfx::Color ink = text_color_of(theme, flags);
  draw_arrow(context.canvas, {left, top, left + wide, top + high},
             ArrowDirection::up, ink, scale, arrow_rows);
  draw_arrow(context.canvas, {left, top + all - high, left + wide, top + all},
             ArrowDirection::down, ink, scale, arrow_rows);
}

// The square of a check box or radio button in \a rect.
gfx::Rect mark_square(const gfx::Rect& rect) {
  const float side = std::min(rect.width(), rect.height());
  return box_in(rect, {side, side});
}

// The lane of a slider whose bar is \a rect: NewGUI gives one of another
// thickness, which ends half of a handle before the end of the view. The
// original's handle never leaves its lane.
gfx::Rect lane_of(const gfx::Rect& rect, layout::Orientation orientation,
                  const text::TextSystem& text) {
  const bool level = orientation == layout::Orientation::horizontal;
  const float missing =
      std::max(0.0F, slider_lane - (level ? rect.height() : rect.width()));
  const float half = std::floor((scaled(slider_thumb.w, text) - 1) / 2);
  return band_of(level ? rect.inset_by_copy(-half, -missing)
                       : rect.inset_by_copy(-missing, -half),
                 slider_lane, orientation);
}

// --- Lists and scroll bars ---
constexpr float list_text_inset = 4;
constexpr float title_height = 23;
constexpr float scroll_bar_size = 19;

}  // namespace

GliderControlLook::GliderControlLook()
    : ThemedControlLook({.scaled = scaled,
                         .button_side_inset = button_side_inset,
                         .drop_down_room = drop_down_width,
                         .mark_size = mark_size,
                         .switch_size = switch_area,
                         .slider_thumb = slider_thumb,
                         .list_text_inset = list_text_inset,
                         .scroll_bar_width = scroll_bar_size,
                         .title_height = title_height}) {}

LookInfo GliderControlLook::info() const {
  // the font is the desktop's
  return {.id = glider_look_id,
          .display_name = "Glider",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> GliderControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<GliderWindowDecorator>(text);
}

std::optional<Palette> GliderControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return glider_palette(dark, accent);
}

// --- Labels ---

LabelStyle GliderControlLook::label_style(
    const Palette& palette, const gfx::Color& base, ControlStateFlags flags,
    const std::optional<gfx::Color>& text_color, bool has_icon) const {
  const bool disabled = flags.has(ControlState::disabled);
  if (text_color.has_value() && !disabled &&
      base != palette.get(ColorRole::control_background)) {
    return {.color = text_color};
  }
  LabelStyle style{.color = text_color_of(theme_of(palette), flags)};
  // an icon would be there twice
  if (disabled && !has_icon &&
      is_light(palette.get(ColorRole::panel_background))) {
    style.below = white;
  }
  return style;
}

// --- Sizes ---

Insets GliderControlLook::frame_insets(const text::TextSystem& text,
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
      return even(text_frame_inset);
    case FrameType::scroll_view:
      return even(field_inset);
  }
  return flat_look().frame_insets(text, frame_type, flags);
}

std::optional<float> GliderControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // with the two lines of the page
  constexpr float tab_bar_room = 12;
  const float line = line_height(text);
  switch (kind) {
    case ControlKind::button:
      return line + button_room;
    case ControlKind::menu_field:
      return line + menu_field_room;
    case ControlKind::text_control:
      return std::max(line + text_field_room,
                      text_view_height(text) + (2 * text_frame_inset));
    case ControlKind::tab_bar:
      return line + tab_bar_room;
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets GliderControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float side = scaled(text_side_inset, text);
  return {.left = side,
          .top = text_frame_inset,
          .right = side,
          .bottom = text_frame_inset};
}

bool GliderControlLook::has_stepper() const { return true; }

// --- Buttons and drop-downs ---

void GliderControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void GliderControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags, borders, control_inset);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  // a narrow button, such as that beside a color, keeps room for its arrow
  constexpr float arrow_room = 7;
  const float most =
      std::max(0.0F, (rect.width() - scaled(arrow_room, context.text)) / 2);
  rect.x0 += borders.has(Border::left) ? std::min(insets.left, most) : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? std::min(insets.right, most) : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void GliderControlLook::do_draw_button_with_pop_up_background(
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

void GliderControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  if (has_area(rect)) {
    draw_surface(context, rect, flags, borders);
  }
  rect = inset_sides(rect, menu_field_inset, borders);
}

void GliderControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies inside the frame
  draw_button_inside(context, rect,
                     flags & ~ControlStateFlags(ControlState::flat),
                     ngui::look::all_borders, menu_field_inset);
  if (!popup_indicator || !has_area(rect)) {
    return;
  }
  draw_drop_down(
      context, rect.inset_by_copy(-menu_field_inset, -menu_field_inset), flags);
}

void GliderControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, theme_of(context.palette).paper);
}

// --- Check boxes and radio buttons ---

namespace {

// A radio button in pixels: 'l' is the color between the edges, 'd' the dark
// and 'w' the light one, 'f' the field and 'm' the mark of one that is on.
constexpr auto disk_rows = std::to_array<std::string_view>(
    {"....lllll....", "...ldddddl...", "..ldffffflw..", ".ldffffffflw.",
     "ldfffmmmffflw", "ldffmmmmmfflw", "ldffmmmmmfflw", "ldffmmmmmfflw",
     "ldfffmmmffflw", ".ldffffffflw.", "..wlffffflw..", "...wlllllw...",
     "....wwwww...."});

// A sign of \a size, counted at the font size of 12 pixels, in the middle of
// its room \a rect.
gfx::Rect sign_in(const gfx::Rect& rect, float size, float scale) {
  const float side = std::round(size * scale);
  return box_in(rect, {side, side});
}

// The edges of a mark; its field stays white when it is disabled.
Face mark_face_of(const Theme& theme, ControlStateFlags flags) {
  const bool hovered =
      flags.has(ControlState::hover) && !flags.has(ControlState::disabled);
  return plain_face(hovered ? theme.hover : theme.paper, theme.field, true);
}

// A bar of \a size: the mark of one that is neither on nor off.
void draw_bar(gfx::Canvas& canvas, const gfx::Rect& rect, gfx::Size size,
              const gfx::Color& color, float scale) {
  fill(canvas,
       box_in(rect, {std::round(size.w * scale), std::round(size.h * scale)}),
       color);
}

bool is_mixed(ControlStateFlags flags) {
  return flags.has(ControlState::partially_activated) &&
         !flags.has(ControlState::activated);
}

}  // namespace

void GliderControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const float scale = rect.width() / mark_size;
  if (shows_focus(flags)) {
    gfx::Rect line = rect;
    draw_focus(canvas, line, theme);
  }
  const gfx::Rect box = sign_in(rect, box_size, scale);
  draw_face(canvas, box, mark_face_of(theme, flags));
  const gfx::Color ink = text_color_of(theme, flags);
  if (is_mixed(flags)) {
    constexpr gfx::Size bar{8, 2};
    draw_bar(canvas, box, bar, ink, scale);
  } else if (is_on(flags)) {
    draw_tick(canvas, box, ink, scale);
  }
}

void GliderControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const float scale = rect.width() / mark_size;
  if (shows_focus(flags)) {
    gfx::Rect line = rect;
    draw_focus(canvas, line, theme);
  }
  const Face face = mark_face_of(theme, flags);
  const gfx::Rect disk = sign_in(rect, disk_size, scale);
  const gfx::Color ink = text_color_of(theme, flags);
  const bool dot = is_on(flags) && !is_mixed(flags);
  draw_pattern(canvas, disk, disk_rows, 'f', face.upper);
  draw_pattern(canvas, disk, disk_rows, 'm', dot ? ink : face.upper);
  draw_pattern(canvas, disk, disk_rows, 'l', face.line);
  draw_pattern(canvas, disk, disk_rows, 'd', face.dark);
  draw_pattern(canvas, disk, disk_rows, 'w', face.light);
  if (is_mixed(flags)) {
    constexpr gfx::Size bar{7, 3};
    draw_bar(canvas, disk, bar, ink, scale);
  }
}

// --- Text fields ---

std::optional<gfx::Color> GliderControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  const Theme theme = theme_of(palette);
  return flags.has(ControlState::disabled) ? theme.gray_field : theme.field;
}

void GliderControlLook::draw_text_control_border(DrawContext& context,
                                                 gfx::Rect& rect,
                                                 const gfx::Color& /*base*/,
                                                 ControlStateFlags flags,
                                                 BorderFlags borders) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    const bool disabled = flags.has(ControlState::disabled);
    Face face = field_face(theme, disabled);
    if (flags.has(ControlState::invalid) && !disabled) {
      face.line = face.dark = context.palette.get(ColorRole::failure);
    }
    gfx::Rect place = rect;
    if (shows_focus(flags)) {
      draw_focus(context.canvas, place, theme, borders);
    }
    draw_face(context.canvas, place, face, borders);
  }
  rect = inset_sides(rect, text_frame_inset, borders);
}

void GliderControlLook::draw_stepper_button(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags,
                                            ArrowDirection direction) const {
  if (!has_area(rect)) {
    return;
  }
  // a button for each; one that is held is on for NewGUI
  constexpr int arrow_rows = 3;
  draw_face(context.canvas, rect,
            button_face(theme_of(context.palette), state_of(flags)));
  draw_arrow(context.canvas, rect, direction, ink_on(context.palette, flags),
             scale_of(context.text), arrow_rows);
}

std::optional<gfx::Color> GliderControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // the text on it keeps its color
  constexpr float pale = 0.5F;
  const Theme theme = theme_of(palette);
  return mix(theme.field, theme.accent, pale);
}

// --- Sliders ---

namespace {

// The handle of a slider.
void draw_thumb(DrawContext& context, const gfx::Rect& rect,
                ControlStateFlags flags) {
  const Theme theme = theme_of(context.palette);
  const Face face = knob_face(theme, state_of(flags));
  const bool upright = rect.height() > rect.width();
  gfx::Rect place = rect;
  if (shows_focus(flags)) {
    draw_focus(context.canvas, place, theme);
  }
  draw_face(context.canvas, place, face, ngui::look::all_borders, upright);
  draw_grips(context.canvas, rect, face, upright);
}

}  // namespace

gfx::Color GliderControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return lane_face(theme_of(palette), false).upper;
}

void GliderControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect bar = lane_of(rect, orientation, context.text);
  // a disabled one is paler; a color of the application stays
  const Theme theme = theme_of(context.palette);
  Face lane = lane_face(theme, flags.has(ControlState::disabled));
  if (right_fill_color != slider_bar_color(context.palette, {})) {
    lane.upper = lane.lower = right_fill_color;
  }
  draw_face(context.canvas, bar, lane);
  // the part before the thumb only when the application asked for a color
  if (left_fill_color == right_fill_color) {
    return;
  }
  const float scale =
      std::isfinite(slider_scale) ? std::clamp(slider_scale, 0.0F, 1.0F) : 0;
  gfx::Rect before = bar.inset_by_copy(field_inset, field_inset);
  if (orientation == layout::Orientation::horizontal) {
    before.x1 = rect.x0 + (rect.width() * scale);
  } else {
    before.y0 = rect.y1 - (rect.height() * scale);
  }
  fill(context.canvas, before, left_fill_color);
}

void GliderControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  if (has_area(rect)) {
    draw_thumb(context, rect, flags);
  }
}

void GliderControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = lane_face(theme_of(context.palette), false).dark;
  // they stand beside the lane
  const float thickness = slider_lane;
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

void GliderControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // a slider with two places; on, the lane has the color of progress bars
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  const Theme theme = theme_of(context.palette);
  Face lane = lane_face(theme, disabled);
  if (on && !disabled) {
    lane.upper = lane.lower = theme.accent;
  }
  draw_face(context.canvas, rect, lane);
  const gfx::Rect room = rect.inset_by_copy(field_inset, field_inset);
  const float width = std::floor(room.width() / 2);
  const float left = on ? room.x1 - width : room.x0;
  gfx::Rect handle{left, room.y0, left + width, room.y1};
  if (!has_area(handle)) {
    return;
  }
  if (shows_focus(flags)) {
    draw_focus(context.canvas, handle, theme);
  }
  draw_face(context.canvas, handle,
            knob_face(theme, disabled ? State::off : State::rest));
}

// --- Arrows ---

void GliderControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& base,
                                         ArrowDirection direction,
                                         ControlStateFlags flags,
                                         float tint) const {
  // An item of a menu gives the color of its text and lightens it by this; the
  // others give what the arrow stands on.
  constexpr float menu_tint = 0.75F;
  constexpr float same = 0.001F;
  const Palette& palette = context.palette;
  const bool in_menu =
      std::fabs(tint - menu_tint) < same &&
      (base == palette.get(ColorRole::menu_item_text) ||
       base == palette.get(ColorRole::menu_selected_item_text));
  if (!has_area(rect)) {
    return;
  }
  gfx::Color ink = in_menu ? text_color_of(theme_of(palette), flags)
                           : ink_on(palette, flags);
  if (in_menu && !flags.has(ControlState::disabled)) {
    ink = base;
  }
  draw_arrow(context.canvas, rect, direction, ink, scale_of(context.text));
}

}  // namespace gliderlook::details

namespace gliderlook {

std::shared_ptr<const ngui::look::ControlLook> create_glider_look() {
  return std::make_shared<const details::GliderControlLook>();
}

std::expected<void, ngui::Error> register_glider_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(glider_look_id), create_glider_look);
}

}  // namespace gliderlook

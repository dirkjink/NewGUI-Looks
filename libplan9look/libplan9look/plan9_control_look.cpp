// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplan9look/private/plan9_control_look.hpp>

#include <libplan9look/plan9_look.hpp>
#include <libplan9look/private/plan9_colors.hpp>
#include <libplan9look/private/plan9_drawing.hpp>
#include <libplan9look/private/plan9_window_decorator.hpp>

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

// The controls of the look Plan 9: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/plan9-look.md.

namespace plan9look::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons: a line of text and what lies above and below it ---
constexpr float button_room = 6;
constexpr float menu_field_room = 6;
constexpr float button_side_inset = 4;
// The border of a default button
constexpr float default_width = 2;

// The sign of a drop-down, this far from the button's edge
constexpr float drop_down_arrow = 10;
constexpr float drop_down_inset = 6;
constexpr float drop_down_room = 22;

// --- Check boxes and radio buttons ---
constexpr float mark_size = 16;
constexpr float square_part = 0.5F;

// --- Sliders ---
constexpr float slider_groove = 16;
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{34, 16};

// --- Text fields ---
constexpr float text_side_inset = 6;
// what widgets::TextView keeps above and below its line
constexpr float text_view_inset = 1;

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

// Whether a button shows its border: a flat one only when there is something to
// say.
bool has_surface(ControlStateFlags flags) {
  return !flags.has(ControlState::flat) || is_on(flags) || is_pressed(flags) ||
         shows_focus(flags);
}

// What a button is filled with.
gfx::Color button_filling(const Palette& palette, ControlStateFlags flags) {
  const Theme& theme = theme_of(palette);
  if (is_pressed(flags)) {
    return theme.pressed;
  }
  return is_on(flags) && !flags.has(ControlState::disabled) ? theme.on
                                                            : theme.paper;
}

// The color of a button's label.
gfx::Color label_color(const Palette& palette, ControlStateFlags flags) {
  if (is_on(flags) && !is_pressed(flags) &&
      !flags.has(ControlState::disabled)) {
    return theme_of(palette).on_text;
  }
  return line_color(palette, flags);
}

// A control's surface in \a rect: its border, \a inside, and the line of the
// focus, which Plan 9 shows in text fields only.
void draw_box(DrawContext& context, const gfx::Rect& rect,
              const gfx::Color& inside, ControlStateFlags flags,
              BorderFlags borders = ngui::look::all_borders) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Rect body = rect;
  fill(context.canvas, body, inside);
  draw_lines(context.canvas, body, line_color(context.palette, flags), borders);
  if (shows_focus(flags)) {
    draw_lines(context.canvas, body, accent_of(context.palette), borders,
               focus_width);
  }
}

// A button in \a rect, which on return is the area inside its widest border.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  if (has_area(rect) && has_surface(flags)) {
    draw_box(context, rect, button_filling(context.palette, flags), flags,
             borders);
    if (flags.has(ControlState::default_button) && !shows_focus(flags)) {
      gfx::Rect body = rect;
      draw_lines(context.canvas, body, line_color(context.palette, flags),
                 borders, default_width);
    }
  }
  rect = inset_sides(rect, control_inset, borders);
}

// The surface inside the border draw_button() drew: NewGUI draws the two apart.
void draw_button_inside(DrawContext& context, const gfx::Rect& rect,
                        ControlStateFlags flags) {
  if (has_surface(flags)) {
    fill(context.canvas, rect, button_filling(context.palette, flags));
  }
}

// The sign of a drop-down, whose surface inside its border is \a rect.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    const gfx::Color& color) {
  const float end = rect.x1 - scaled(drop_down_inset, context.text);
  const float side = scaled(drop_down_arrow, context.text);
  if (end - side >= rect.x0) {
    draw_arrow(context.canvas, {end - side, rect.y0, end, rect.y1},
               ArrowDirection::down, color, side);
  }
}

// The square of a check box or radio button in \a rect.
gfx::Rect mark_square(const gfx::Rect& rect) {
  const float side = std::min(rect.width(), rect.height());
  return box_in(rect, {side, side});
}

// The groove of a slider whose bar is \a rect: NewGUI gives one that is
// thinner.
gfx::Rect groove_of(const gfx::Rect& rect, layout::Orientation orientation,
                    const text::TextSystem& text) {
  const float thickness = scaled(slider_groove, text);
  const bool level = orientation == layout::Orientation::horizontal;
  const float missing =
      std::max(0.0F, thickness - (level ? rect.height() : rect.width()));
  return band_of(
      level ? rect.inset_by_copy(0, -missing) : rect.inset_by_copy(-missing, 0),
      thickness, orientation);
}

}  // namespace

Plan9ControlLook::Plan9ControlLook() : base_(ngui::look::create_flat_look()) {}

LookInfo Plan9ControlLook::info() const {
  // Plan 9's own font is a bitmap; programs of today use the desktop's.
  return {.id = plan9_look_id,
          .display_name = "Plan 9",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> Plan9ControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<Plan9WindowDecorator>(text);
}

std::optional<Palette> Plan9ControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return plan9_palette(dark, accent);
}

// --- Labels ---

layout::Alignment Plan9ControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float Plan9ControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float Plan9ControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// How the base look draws a label: disabled in gray instead of the base's
// own, on a button that is on in the color for it.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags given,
             const gfx::Color* text_color)
      : flags(given) {
    // check boxes give no color for their labels, buttons do
    if (text_color != nullptr && is_on(given) &&
        given.has(ControlState::is_control)) {
      color = label_color(palette, given);
    } else if (given.has(ControlState::disabled)) {
      color = theme_of(palette).gray;
    } else if (text_color != nullptr) {
      color = *text_color;
    }
    if (given.has(ControlState::disabled)) {
      flags = given & ~ControlStateFlags(ControlState::disabled);
    }
  }

  [[nodiscard]] const gfx::Color* text_color() const {
    return color.has_value() ? &*color : nullptr;
  }

  ControlStateFlags flags;
  std::optional<gfx::Color> color;
};

}  // namespace

void Plan9ControlLook::draw_label(DrawContext& context, std::string_view label,
                                  gfx::Rect rect, const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void Plan9ControlLook::draw_label(DrawContext& context, std::string_view label,
                                  gfx::Rect rect, const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const layout::Alignment& alignment,
                                  const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void Plan9ControlLook::draw_label(DrawContext& context, std::string_view label,
                                  const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const gfx::Point& where,
                                  const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void Plan9ControlLook::draw_label(DrawContext& context, std::string_view label,
                                  gfx::ImageHandle icon, gfx::Rect rect,
                                  const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const layout::Alignment& alignment,
                                  const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.text_color());
}

// --- Sizes ---

Insets Plan9ControlLook::frame_insets(const text::TextSystem& text,
                                      FrameType frame_type,
                                      ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
    case FrameType::menu_field:
    case FrameType::group:
      return even(control_inset);
    case FrameType::text_control:
      return even(field_inset);
    case FrameType::scroll_view:
      return even(line_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets Plan9ControlLook::background_insets(const text::TextSystem& text,
                                           BackgroundType background_type,
                                           ControlStateFlags flags) const {
  Insets insets = base_->background_insets(text, background_type, flags);
  if (background_type == BackgroundType::button ||
      background_type == BackgroundType::button_with_pop_up) {
    insets.left = insets.right = scaled(button_side_inset, text);
  }
  if (background_type == BackgroundType::button_with_pop_up) {
    insets.right = scaled(drop_down_room, text);
  }
  return insets;
}

std::optional<float> Plan9ControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // a tab is a label with more room, and the selected one is higher
  constexpr float tab_bar_room = 9;
  const float line = line_height(text);
  switch (kind) {
    case ControlKind::button:
      return line + button_room;
    case ControlKind::menu_field:
      return line + menu_field_room;
    case ControlKind::text_control:
      return text_view_height(text) + (2 * field_inset);
    case ControlKind::tab_bar:
      return line + tab_bar_room;
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets Plan9ControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float side = scaled(text_side_inset, text);
  return {
      .left = side, .top = field_inset, .right = side, .bottom = field_inset};
}

Insets Plan9ControlLook::mark_focus_insets(const text::TextSystem& text) const {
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

text::FontRole Plan9ControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> Plan9ControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{
      .left = 0, .top = line_width, .right = line_width, .bottom = line_width};
}

std::optional<gfx::Size> Plan9ControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation /*orientation*/) const {
  // as high as the groove
  const float side = scaled(slider_groove, text);
  return gfx::Size{side, side};
}

gfx::Size Plan9ControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void Plan9ControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void Plan9ControlLook::do_draw_button_background(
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

void Plan9ControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags);
  if (has_area(rect)) {
    draw_drop_down(context, rect, label_color(context.palette, flags));
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void Plan9ControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_box(context, rect, theme_of(context.palette).paper, flags, borders);
  rect = inset_sides(rect, control_inset, borders);
}

void Plan9ControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies inside the border
  fill(context.canvas, rect, theme_of(context.palette).paper);
  if (popup_indicator && has_area(rect)) {
    draw_drop_down(context, rect, line_color(context.palette, flags));
  }
}

void Plan9ControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, theme_of(context.palette).paper);
}

// --- Check boxes and radio buttons ---

namespace {

// The box both kinds share; Plan 9 tells them apart by their marks alone.
// \return Whether there is one.
bool draw_mark_box(DrawContext& context, gfx::Rect& rect,
                   ControlStateFlags flags) {
  rect = mark_square(rect);
  const Theme& theme = theme_of(context.palette);
  draw_box(context, rect, is_pressed(flags) ? theme.pressed : theme.paper,
           flags);
  return has_area(rect);
}

// The square in the middle of \a rect.
void draw_square(DrawContext& context, const gfx::Rect& rect,
                 const gfx::Color& color) {
  const float side = std::round(rect.width() * square_part);
  fill(context.canvas, box_in(rect, {side, side}), color);
}

}  // namespace

void Plan9ControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags) const {
  if (!draw_mark_box(context, rect, flags)) {
    return;
  }
  if (flags.has(ControlState::partially_activated)) {
    draw_square(context, rect, theme_of(context.palette).gray);
  } else if (flags.has(ControlState::activated)) {
    draw_cross(context.canvas, rect, line_color(context.palette, flags));
  }
}

void Plan9ControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags flags) const {
  if (draw_mark_box(context, rect, flags) &&
      flags.has(ControlState::activated)) {
    draw_square(context, rect, line_color(context.palette, flags));
  }
}

// --- Text fields ---

std::optional<gfx::Color> Plan9ControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags /*flags*/) const {
  // white, unlike the pages of documents
  return theme_of(palette).paper;
}

void Plan9ControlLook::draw_text_control_border(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags,
                                                BorderFlags borders) const {
  const Palette& palette = context.palette;
  // the cursor alone shows the focus
  draw_box(context, rect, theme_of(palette).paper,
           flags & ~ControlStateFlags(ControlState::focused), borders);
  if (flags.has(ControlState::invalid) && !flags.has(ControlState::disabled) &&
      has_area(rect)) {
    gfx::Rect line = rect;
    draw_lines(context.canvas, line, palette.get(ColorRole::failure), borders,
               field_inset);
  }
  rect = inset_sides(rect, field_inset, borders);
}

void Plan9ControlLook::draw_spinner_button(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags,
                                           BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // NewGUI says that a button is on while it is held
  const Theme& theme = theme_of(context.palette);
  const bool held =
      (is_on(flags) || is_pressed(flags)) && !flags.has(ControlState::disabled);
  fill(context.canvas, rect, held ? theme.pressed : theme.paper);
  fill(context.canvas, {rect.x0, rect.y0, rect.x0 + line_width, rect.y1},
       line_color(context.palette, flags));
  rect.x0 += line_width;
}

std::optional<gfx::Color> Plan9ControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // NewGUI keeps the text's color, which has to be readable on it
  const Theme& theme = theme_of(palette);
  return theme.on_text == theme.ink ? theme.chosen : theme.tab;
}

// --- Sliders ---

gfx::Color Plan9ControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return theme_of(palette).paper;
}

void Plan9ControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect bar = groove_of(rect, orientation, context.text);
  draw_box(context, bar, right_fill_color, flags);
  // the part before the thumb only when the application asked for a color
  if (left_fill_color == right_fill_color) {
    return;
  }
  const float scale =
      std::isfinite(slider_scale) ? std::clamp(slider_scale, 0.0F, 1.0F) : 0;
  gfx::Rect before = bar.inset_by_copy(line_width, line_width);
  if (orientation == layout::Orientation::horizontal) {
    before.x1 = before.x0 + (before.width() * scale);
  } else {
    before.y0 = before.y1 - (before.height() * scale);
  }
  fill(context.canvas, before, left_fill_color);
}

void Plan9ControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                       const gfx::Color& base,
                                       gfx::Color fill_color,
                                       ControlStateFlags flags,
                                       layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}

void Plan9ControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  // a part of the groove in the color of its border
  fill(context.canvas, rect, line_color(context.palette, flags));
}

void Plan9ControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // there is one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void Plan9ControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void Plan9ControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = line_color(context.palette, flags);
  // they stand beside the groove
  const float thickness = scaled(slider_groove, context.text);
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

void Plan9ControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                   const gfx::Color& /*base*/,
                                   ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // a slider with two places, yellow when on
  const Theme& theme = theme_of(context.palette);
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  draw_box(context, rect, on && !disabled ? theme.on : theme.paper, flags);
  const float middle = std::floor((rect.x0 + rect.x1) / 2);
  gfx::Rect thumb = rect;
  (on ? thumb.x0 : thumb.x1) = middle;
  fill(context.canvas, thumb, line_color(context.palette, flags));
}

// --- Arrows ---

void Plan9ControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& base,
                                        ArrowDirection direction,
                                        ControlStateFlags flags,
                                        float tint) const {
  constexpr float arrow_size = 10;
  // An item of a menu gives the color of its text, which is white on a selected
  // one, and lightens it by this; the others give what the arrow stands on.
  constexpr float menu_tint = 0.75F;
  constexpr float same = 0.001F;
  const Palette& palette = context.palette;
  const bool in_menu =
      std::fabs(tint - menu_tint) < same &&
      (base == palette.get(ColorRole::menu_item_text) ||
       base == palette.get(ColorRole::menu_selected_item_text));
  if (has_area(rect)) {
    draw_arrow(context.canvas, rect, direction,
               in_menu ? base : line_color(palette, flags),
               scaled(arrow_size, context.text));
  }
}

}  // namespace plan9look::details

namespace plan9look {

std::shared_ptr<const ngui::look::ControlLook> create_plan9_look() {
  return std::make_shared<const details::Plan9ControlLook>();
}

std::expected<void, ngui::Error> register_plan9_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(plan9_look_id), create_plan9_look);
}

}  // namespace plan9look

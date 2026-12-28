// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgemlook/private/gem_control_look.hpp>

#include <libgemlook/gem_look.hpp>
#include <libgemlook/private/gem_colors.hpp>
#include <libgemlook/private/gem_drawing.hpp>
#include <libgemlook/private/gem_window_decorator.hpp>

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

// The controls of the look GEM: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors:
// docs/gem-look.md.

namespace gemlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
// with room for the line of the default button
constexpr float button_size = 22;
constexpr float default_line = 3;
constexpr float button_side_inset = 8;
// the end of a drop-down or a button with a menu, with its arrow
constexpr float menu_sign_width = 18;

// --- Check boxes and radio buttons ---
constexpr float mark_size = 18;

// --- Sliders ---
constexpr float slider_size = 16;
constexpr float slider_thumb = 14;
constexpr float tick_length = 4;

// --- Switches: a short slider, since GEM has none ---
constexpr gfx::Size switch_area{32, 16};

// --- Text fields ---
constexpr float field_size = 20;
constexpr float text_side_inset = 4;
// the room for the line and the second one that shows the focus
constexpr float field_line = 2 * line_width;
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

// Whether a button exchanges black and white: while it is pressed or on.
bool is_inverted(ControlStateFlags flags) {
  return is_on(flags) || is_pressed(flags);
}

// Whether a button has an edge: a flat one only when there is something to say.
bool has_edge(ControlStateFlags flags) {
  return !flags.has(ControlState::flat) || is_inverted(flags) ||
         (flags.has(ControlState::hover) && !flags.has(ControlState::disabled));
}

// The width of a button's line: the default button's is thicker.
float button_frame(ControlStateFlags flags) {
  return flags.has(ControlState::default_button) ? default_line : button_line;
}

// The color of what is drawn on a button.
gfx::Color button_sign_color(const Palette& palette, ControlStateFlags flags) {
  const Inks inks = inks_of(palette);
  if (flags.has(ControlState::disabled)) {
    return inks.gray;
  }
  return is_inverted(flags) ? inks.paper : inks.ink;
}

// A button in \a rect, which on return is the area inside its line.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  if (has_area(rect) && has_edge(flags)) {
    const Inks inks = inks_of(context.palette);
    gfx::Rect inside = rect;
    draw_box(context.canvas, inside, inks.ink,
             is_inverted(flags) ? inks.ink : inks.paper, button_frame(flags),
             borders);
  }
  rect = inset_sides(rect, button_frame(flags), borders);
}

// The color of a sign.
gfx::Color mark_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? inks_of(palette).gray
             : palette.get(ColorRole::control_mark);
}

// The arrow that stands for a menu, at the right end of \a rect.
void draw_menu_sign(DrawContext& context, const gfx::Rect& rect,
                    const gfx::Color& color) {
  draw_outline_arrow(
      context.canvas,
      {std::max(rect.x0, rect.x1 - scaled(menu_sign_width, context.text)),
       rect.y0, rect.x1, rect.y1},
      ArrowDirection::down, color);
}

// The square of a check box or radio button in \a rect.
gfx::Rect begin_mark(const gfx::Rect& rect) {
  const float side = std::min(rect.width(), rect.height());
  return box_in(rect, {side, side});
}

// The part of \a bar before \a scale, from the left or from below.
gfx::Rect filled_part(const gfx::Rect& bar, float scale,
                      layout::Orientation orientation) {
  const float part = std::isfinite(scale) ? std::clamp(scale, 0.0F, 1.0F) : 0;
  gfx::Rect filled = bar;
  if (orientation == layout::Orientation::horizontal) {
    filled.x1 = bar.x0 + std::round(bar.width() * part);
  } else {
    filled.y0 = bar.y1 - std::round(bar.height() * part);
  }
  return filled;
}

// A box in which a thumb moves, with \a filling in it. A disabled one has no
// pattern, like the scroll bars of a window without the focus.
void draw_trough(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 const std::optional<gfx::Color>& filling) {
  const Inks inks = inks_of(context.palette);
  draw_box(context.canvas, rect, inks.ink, filling.value_or(inks.paper));
  if (!filling.has_value() && !flags.has(ControlState::disabled)) {
    draw_pattern(context.canvas, rect, inks.paper, inks.tint);
  }
}

// The thumb in it: a white box, with a thick line when it has the focus.
void draw_thumb(DrawContext& context, gfx::Rect rect, ControlStateFlags flags) {
  draw_box(context.canvas, rect, inks_of(context.palette).ink,
           context.palette.get(ColorRole::scroll_bar_thumb),
           shows_focus(flags) ? button_line : line_width);
}

}  // namespace

GemControlLook::GemControlLook() : base_(ngui::look::create_flat_look()) {}

LookInfo GemControlLook::info() const {
  // GEM's font belongs to it: the desktop's.
  return {.id = gem_look_id,
          .display_name = "GEM",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> GemControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<GemWindowDecorator>(text);
}

std::optional<Palette> GemControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return gem_palette(dark, accent);
}

// --- Labels ---

layout::Alignment GemControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float GemControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float GemControlLook::default_item_spacing(const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// The flags and the color to draw a label with. NewGUI would draw a disabled
// one in a tone of its own; on a black button and a black tab it is white.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags state,
             const gfx::Color* text_color)
      : flags(state & ~ControlStateFlags(ControlState::disabled)) {
    // check boxes give no color for their labels, buttons and tabs do
    if (state.has(ControlState::disabled) ||
        (text_color != nullptr && is_inverted(state))) {
      own = button_sign_color(palette, state);
    } else {
      given = text_color;
    }
  }

  // The color, or nullptr for NewGUI's.
  [[nodiscard]] const gfx::Color* color() const {
    return own.has_value() ? &*own : given;
  }

  ControlStateFlags flags;
  std::optional<gfx::Color> own;
  const gfx::Color* given = nullptr;
};

}  // namespace

void GemControlLook::draw_label(DrawContext& context, std::string_view label,
                                gfx::Rect rect, const gfx::Color& base,
                                ControlStateFlags flags,
                                const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, style.color());
}

void GemControlLook::draw_label(DrawContext& context, std::string_view label,
                                gfx::Rect rect, const gfx::Color& base,
                                ControlStateFlags flags,
                                const layout::Alignment& alignment,
                                const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.color());
}

void GemControlLook::draw_label(DrawContext& context, std::string_view label,
                                const gfx::Color& base, ControlStateFlags flags,
                                const gfx::Point& where,
                                const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where, style.color());
}

void GemControlLook::draw_label(DrawContext& context, std::string_view label,
                                gfx::ImageHandle icon, gfx::Rect rect,
                                const gfx::Color& base, ControlStateFlags flags,
                                const layout::Alignment& alignment,
                                const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.color());
}

// --- Sizes ---

Insets GemControlLook::frame_insets(const text::TextSystem& text,
                                    FrameType frame_type,
                                    ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
      return even(button_frame(flags));
    case FrameType::text_control:
      return even(field_line);
    case FrameType::menu_field:
      return {.left = line_width,
              .top = line_width,
              .right = line_width + shadow_width,
              .bottom = line_width + shadow_width};
    case FrameType::group:
    case FrameType::scroll_view:
      return even(line_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets GemControlLook::background_insets(const text::TextSystem& text,
                                         BackgroundType background_type,
                                         ControlStateFlags flags) const {
  Insets insets = base_->background_insets(text, background_type, flags);
  if (background_type == BackgroundType::button ||
      background_type == BackgroundType::button_with_pop_up) {
    insets.left = insets.right = scaled(button_side_inset, text);
  }
  if (background_type == BackgroundType::button_with_pop_up) {
    insets.right = scaled(menu_sign_width, text);
  }
  return insets;
}

std::optional<float> GemControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs, the page's line and a gap between them
  constexpr float tab_bar_height = 24;
  switch (kind) {
    case ControlKind::button:
      return scaled(button_size, text);
    case ControlKind::menu_field:
    case ControlKind::text_control:
      // the line never lies on the border; both are equally high, as they stand
      // side by side
      return std::max(scaled(field_size, text),
                      text_view_height(text) + (2 * field_line));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets GemControlLook::text_control_insets(const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(field_line, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets GemControlLook::mark_focus_insets(const text::TextSystem& text) const {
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

text::FontRole GemControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> GemControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{.left = 0, .top = 0, .right = 0, .bottom = 0};
}

std::optional<gfx::Size> GemControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  // NewGUI gives the ends of the bar the room for it
  const float across = scaled(slider_size, text);
  const float along = scaled(slider_thumb, text);
  return orientation == layout::Orientation::horizontal
             ? gfx::Size{along, across}
             : gfx::Size{across, along};
}

gfx::Size GemControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void GemControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void GemControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_focus(context, rect, flags, button_sign_color(context.palette, flags));
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void GemControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/,
    layout::Orientation /*orientation*/) const {
  const gfx::Color sign = button_sign_color(context.palette, flags);
  draw_focus(context, rect, flags, sign);
  draw_menu_sign(context, rect, sign);
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void GemControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // a box with a shadow, inside the control's rectangle
  const gfx::Rect box{rect.x0, rect.y0, rect.x1 - shadow_width,
                      rect.y1 - shadow_width};
  if (has_area(box)) {
    const Inks inks = inks_of(context.palette);
    gfx::Rect inside = box;
    draw_shadow(context.canvas, box, inks.ink);
    // not black when pressed: NewGUI draws the value in the color of the text
    draw_box(context.canvas, inside, inks.ink,
             is_inverted(flags) ? inks.tint : inks.paper, line_width, borders);
    if (shows_focus(flags)) {
      draw_lines(context.canvas, inside, inks.ink, borders);
    }
  }
  rect = inset_sides(box, line_width, borders);
}

void GemControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies inside the frame
  if (has_area(rect) && popup_indicator) {
    // the shadow reaches a pixel into it
    draw_menu_sign(context, {rect.x0, rect.y0, rect.x1 - line_width, rect.y1},
                   mark_color(context.palette, flags));
  }
}

void GemControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, inks_of(context.palette).paper);
}

// --- Check boxes and radio buttons ---

void GemControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  rect = begin_mark(rect);
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Inks inks = inks_of(context.palette);
  gfx::Rect inside = rect;
  draw_box(canvas, inside, inks.ink,
           is_pressed(flags) ? inks.tint : inks.paper);
  const gfx::Color color = mark_color(context.palette, flags);
  if (flags.has(ControlState::partially_activated)) {
    // GEM has no such state
    constexpr float length = 8;
    constexpr float thickness = 2;
    const float unit = rect.width() / mark_size;
    fill(
        canvas,
        box_in(rect, {std::round(length * unit), std::round(thickness * unit)}),
        color);
  } else if (flags.has(ControlState::activated)) {
    draw_check(canvas, rect, color);
  }
  // the line becomes thicker
  if (shows_focus(flags) && has_area(inside)) {
    draw_lines(canvas, inside, inks.ink);
  }
}

void GemControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  rect = begin_mark(rect);
  if (!has_area(rect)) {
    return;
  }
  // round, to tell it from a check box, and black when it is on, as the buttons
  // GEM uses for it
  const Inks inks = inks_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  const gfx::Color rest = is_pressed(flags) ? inks.tint : inks.paper;
  if (shows_focus(flags)) {
    draw_round(canvas, rect, inks.ink, inks.ink);
    draw_round(canvas, rect.inset_by_copy(line_width, line_width), inks.ink,
               rest);
  } else {
    draw_round(canvas, rect, inks.ink, rest);
  }
  if (is_on(flags)) {
    constexpr float gap = 3;
    const float around = std::round(gap * rect.width() / mark_size);
    const gfx::Color color = mark_color(context.palette, flags);
    draw_round(canvas, rect.inset_by_copy(around, around), color, color);
  }
}

// --- Text fields ---

std::optional<gfx::Color> GemControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags /*flags*/) const {
  return palette.get(ColorRole::document_background);
}

void GemControlLook::draw_text_control_border(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& base,
                                              ControlStateFlags flags,
                                              BorderFlags borders) const {
  if (has_area(rect)) {
    const Palette& palette = context.palette;
    const Inks inks = inks_of(palette);
    const bool invalid =
        flags.has(ControlState::invalid) && !flags.has(ControlState::disabled);
    gfx::Rect inside = rect;
    draw_box(context.canvas, inside,
             invalid ? palette.get(ColorRole::failure) : inks.ink,
             text_control_background(palette, base, flags)
                 .value_or(palette.get(ColorRole::document_background)),
             invalid || shows_focus(flags) ? field_line : line_width, borders);
  }
  rect = inset_sides(rect, field_line, borders);
}

void GemControlLook::draw_spinner_button(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags flags,
                                         BorderFlags /*borders*/) const {
  // NewGUI's spinner says "activated" for the button the mouse holds. Not black
  // then: NewGUI draws the sign in the color of the text.
  if (has_area(rect)) {
    const Inks inks = inks_of(context.palette);
    const bool held = is_inverted(flags) && !flags.has(ControlState::disabled);
    draw_box(context.canvas, rect, inks.ink, held ? inks.tint : inks.paper);
  }
}

std::optional<gfx::Color> GemControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // not black, since NewGUI keeps the text's color
  return inks_of(palette).tint;
}

// --- Sliders ---

gfx::Color GemControlLook::slider_bar_color(const Palette& palette,
                                            const gfx::Color& /*base*/) const {
  return palette.get(ColorRole::panel_background);
}

void GemControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // The middle of the thumb goes from the bar's second pixel to its last but
  // one: the box begins where the thumb does at one end and ends where it
  // does at the other.
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const float across = scaled(slider_size, context.text);
  const float along = scaled(slider_thumb, context.text);
  const float before = std::floor((along - 1) / 2) - 1;
  const float after = along - before - 3;
  const float middle =
      horizontal ? (rect.y0 + rect.y1) / 2 : (rect.x0 + rect.x1) / 2;
  const float side = std::round(middle - (across / 2));
  gfx::Rect trough =
      horizontal
          ? gfx::Rect{rect.x0 - before, side, rect.x1 + after, side + across}
          : gfx::Rect{side, rect.y0 - before, side + across, rect.y1 + after};
  // the color slider_bar_color() gave stands for the pattern
  const bool own_color =
      right_fill_color == context.palette.get(ColorRole::panel_background);
  draw_trough(context, trough, flags,
              own_color ? std::nullopt : std::optional(right_fill_color));
  if (left_fill_color != right_fill_color) {
    fill(context.canvas, filled_part(trough, slider_scale, orientation),
         left_fill_color);
  }
}

void GemControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                     const gfx::Color& base,
                                     gfx::Color fill_color,
                                     ControlStateFlags flags,
                                     layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}

void GemControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  if (has_area(rect)) {
    draw_thumb(context, rect, flags);
  }
}

void GemControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // GEM has one form of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void GemControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void GemControlLook::draw_slider_hash_marks(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    std::int32_t count, HashMarkLocation location, ControlStateFlags /*flags*/,
    layout::Orientation orientation) const {
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const float start = horizontal ? rect.x0 : rect.y0;
  const float length = (horizontal ? rect.width() : rect.height()) - line_width;
  if (!has_area(rect) || !(length > 0) || !std::isfinite(length)) {
    return;
  }
  // at least the two ends, at most every third pixel: the application's count
  // is unbounded
  constexpr float closest = 3;
  constexpr float most = 4096;
  const auto fit = static_cast<std::int32_t>(
      std::min(std::floor(length / closest) + 1, most));
  const std::int32_t marks =
      std::clamp(count, std::int32_t{2}, std::max(fit, std::int32_t{2}));
  const float step = length / static_cast<float>(marks - 1);
  const gfx::Color ink = inks_of(context.palette).ink;
  // they stand on the box
  const float middle =
      horizontal ? (rect.y0 + rect.y1) / 2 : (rect.x0 + rect.x1) / 2;
  const float frame_size = scaled(slider_size, context.text);
  const float side = std::round(middle - (frame_size / 2));
  const auto draw_row = [&](float across) {
    for (std::int32_t i = 0; i < marks; i++) {
      const float along = std::round(start + (static_cast<float>(i) * step));
      fill(context.canvas,
           horizontal ? gfx::Rect{along, across, along + line_width,
                                  across + tick_length}
                      : gfx::Rect{across, along, across + tick_length,
                                  along + line_width},
           ink);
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
    draw_row(side + frame_size);
  }
}

// --- Switches ---

void GemControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                 const gfx::Color& /*base*/,
                                 ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const bool on = flags.has(ControlState::activated);
  gfx::Rect inside = rect;
  std::optional<gfx::Color> filling;
  if (on) {
    filling = flags.has(ControlState::disabled)
                  ? inks_of(context.palette).gray
                  : context.palette.get(ColorRole::status_bar);
  }
  draw_trough(context, inside, flags, filling);
  // its lines are those of the box
  gfx::Rect knob = rect;
  if (on) {
    knob.x0 += std::floor(rect.width() / 2);
  } else {
    knob.x1 -= std::floor(rect.width() / 2);
  }
  draw_thumb(context, knob, flags);
}

// --- Arrows ---

void GemControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& base,
                                      ArrowDirection direction,
                                      ControlStateFlags flags,
                                      float /*tint*/) const {
  // a filled triangle; NewGUI points at the menus of items with it
  constexpr float depth = 4;
  if (!has_area(rect)) {
    return;
  }
  // The item of a menu points to the side and gives the color of its text,
  // which is another one when it is selected. Others give the color they stand
  // on.
  gfx::Color color = mark_color(context.palette, flags);
  const bool aside =
      direction == ArrowDirection::left || direction == ArrowDirection::right;
  if (aside && !flags.has(ControlState::disabled) &&
      base == context.palette.get(ColorRole::menu_selected_item_text)) {
    color = base;
  }
  // a small button leaves less room than the triangle takes
  const float size = scaled(2 * depth, context.text);
  const float missing = std::max(
      0.0F, std::ceil((size - std::min(rect.width(), rect.height())) / 2));
  draw_arrow(context.canvas, rect.inset_by_copy(-missing, -missing), direction,
             color, scaled(depth, context.text));
}

}  // namespace gemlook::details

namespace gemlook {

std::shared_ptr<const ngui::look::ControlLook> create_gem_look() {
  return std::make_shared<const details::GemControlLook>();
}

std::expected<void, ngui::Error> register_gem_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(gem_look_id), create_gem_look);
}

}  // namespace gemlook

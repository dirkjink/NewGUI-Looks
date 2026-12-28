// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkeramiklook/private/keramik_control_look.hpp>

#include <libkeramiklook/keramik_look.hpp>
#include <libkeramiklook/private/keramik_colors.hpp>
#include <libkeramiklook/private/keramik_drawing.hpp>
#include <libkeramiklook/private/keramik_window_decorator.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/glyph_run.hpp>
#include <libngui/gfx/linear_gradient.hpp>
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

// The controls of the look Keramik: labels, buttons, check boxes, text fields,
// sliders and switches. All sizes and colors: docs/keramik-look.md.

namespace keramiklook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
// with the shadow and a pixel around it
constexpr float button_size = 28;
constexpr float button_side_inset = 12;
// the free row above and below
constexpr float button_margin = 1;
// the hollow around a default button
constexpr float default_frame = 3;
// the part of a drop-down with its arrow, and the three lines before it
constexpr float menu_sign_width = 28;
constexpr float menu_lines_width = 5;
// the dots of the focus, from a control's edge
constexpr float focus_inset = 3;

// --- Sliders, with the shadows ---
constexpr float thumb_length = 19;
constexpr float thumb_width = 13;
constexpr float slider_track = 13;
constexpr float tick_length = 7;

// --- Switches: a slider with two places, since Keramik has none ---
constexpr gfx::Size switch_area{34, 19};

// --- Text fields ---
constexpr float field_size = 20;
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

// Whether something is under the mouse that a click would change.
bool is_hovered(ControlStateFlags flags) {
  return flags.has(ControlState::hover) && !flags.has(ControlState::disabled);
}

// Whether a button has an edge: a flat one only when there is something to say.
bool has_edge(ControlStateFlags flags) {
  return !flags.has(ControlState::flat) || is_on(flags) || is_pressed(flags) ||
         is_hovered(flags) || shows_focus(flags);
}

// The color of what is drawn on a button.
gfx::Color sign_color(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? disabled_color(theme) : theme.text;
}

// How a button looks in the state \a flags.
Raised raised_button(const Theme& theme, ControlStateFlags flags) {
  constexpr float hovered_line = 0.27F;
  Raised raised{.glaze = {.color = theme.button}, .shine = button_shine};
  if (flags.has(ControlState::disabled)) {
    raised.glaze = dull(theme.button);
  } else if (is_pressed(flags) || is_on(flags)) {
    raised.shine = pressed_shine;
    raised.shadow = line_width;
  } else if (is_hovered(flags)) {
    raised.shine = hovered_shine;
    raised.line = hovered_line;
  }
  return raised;
}

// The area of a button without the free rows and its shadow.
gfx::Rect button_body(const gfx::Rect& rect, BorderFlags borders) {
  return body_of(
      inset_sides(rect, button_margin,
                  borders & (BorderFlags(Border::top) | Border::bottom)),
      borders);
}

// The hollow in which a default button lies: dark above, white below.
void draw_default_frame(gfx::Canvas& canvas, const gfx::Rect& rect,
                        const gfx::Color& color, BorderFlags borders) {
  constexpr float radius = 7;
  constexpr float dark = 0.25F;
  constexpr float dark_end = 0.12F;
  constexpr float gray = 0.64F;
  constexpr float gray_at = 0.55F;
  constexpr float white_at = 0.88F;
  constexpr Tone white{.color = 0.68F, .white = 0.4F};
  fill_round(
      canvas, rect, radii_of(borders, radius),
      {.gradient = gfx::LinearGradient{
           .p0 = {rect.x0, rect.y0},
           .p1 = {rect.x0, rect.y1},
           .stops = {{{.offset = 0, .color = times(color, dark)},
                      {.offset = dark_end, .color = times(color, dark)},
                      {.offset = gray_at, .color = times(color, gray)},
                      {.offset = white_at, .color = toned(color, white)}}},
           .count = 4}});
}

// Draws a button or drop-down in \a rect.
void draw_control(DrawContext& context, const gfx::Rect& rect,
                  ControlStateFlags flags, BorderFlags borders) {
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  Raised raised = raised_button(theme, flags);
  gfx::Rect place = button_body(rect, borders);
  if (flags.has(ControlState::default_button) &&
      !flags.has(ControlState::disabled)) {
    draw_default_frame(canvas, rect, theme.button, borders);
    place = inset_sides(rect, default_frame, borders);
    raised.shadow = 0;
  }
  // with the room for the shadow
  place.x1 += borders.has(Border::right) ? shadow_size : 0;
  place.y1 += borders.has(Border::bottom) ? shadow_size : 0;
  draw_raised(canvas, place, theme.panel, raised, borders);
}

// A button in \a rect, which on return is the area inside its line.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  const gfx::Rect body = button_body(rect, borders);
  if (has_area(rect) && has_edge(flags)) {
    draw_control(context, rect, flags, borders);
  }
  rect = inset_sides(body, line_width, borders);
  if (shows_focus(flags)) {
    draw_dotted(context.canvas, inset_sides(body, focus_inset, borders),
                theme_of(context.palette).text);
  }
}

// What a button keeps free at each side of its label. A narrow one, like the
// one beside NewGUI's color control, keeps half of its width for a sign.
float side_inset(const DrawContext& context, const gfx::Rect& rect,
                 float inset) {
  constexpr float part = 4;
  return std::min(scaled(inset, context.text), std::floor(rect.width() / part));
}

// The color of a check mark or dot.
gfx::Color mark_color(const DrawContext& context, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? disabled_color(theme_of(context.palette))
             : context.palette.get(ColorRole::control_mark);
}

// The sign of a drop-down in \a rect, up to its right end: three lines and an
// arrow under a bar.
void draw_menu_sign(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  constexpr float bar_width = 9;
  constexpr float bar_room = 3;
  constexpr float sign_height = 11;
  constexpr float darker = 0.15F;
  gfx::Canvas& canvas = context.canvas;
  const float width = scaled(menu_sign_width, context.text) - line_width;
  if (rect.width() > 2 * width) {
    const float x = rect.x1 - width;
    for (const float line : {0.0F, 2.0F, 4.0F}) {
      fill(canvas,
           {x + line, rect.y0 + (2 * line_width), x + line + line_width,
            rect.y1},
           hex(0x000000, darker));
    }
  }
  const gfx::Rect area{
      std::max(rect.x0,
               rect.x1 - width + scaled(menu_lines_width, context.text)),
      rect.y0, rect.x1, rect.y1};
  const float unit = std::max(line_width, scaled(1, context.text));
  const gfx::Rect sign = box_in(area, {bar_width * unit, sign_height * unit});
  const gfx::Color color = sign_color(theme_of(context.palette), flags);
  if (!has_area(sign) || sign.width() < bar_width * unit ||
      sign.height() < sign_height * unit) {
    draw_arrow(canvas, rect, ArrowDirection::down, color, bar_room);
    return;
  }
  fill(canvas, {sign.x0, sign.y0, sign.x1, sign.y0 + unit}, color);
  draw_stem_arrow(canvas,
                  {sign.x0, sign.y0 + (bar_room * unit), sign.x1, sign.y1},
                  ArrowDirection::down, color, unit);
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

// Draws a groove or thumb in \a rect with the room for its shadow.
void draw_slider_part(DrawContext& context, gfx::Rect rect,
                      const gfx::Color& color, const Shine& shine,
                      ControlStateFlags flags, layout::Orientation orientation,
                      bool hollows) {
  constexpr float groove_line = 0.2F;
  constexpr float thumb_line = 0.31F;
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  const bool level = orientation == layout::Orientation::horizontal;
  draw_raised(context.canvas, rect, theme.panel,
              {.glaze = disabled ? dull(theme.button) : Glaze{.color = color},
               .shine = shine,
               .side = level ? Border::top : Border::left,
               .line = hollows ? groove_line : thumb_line,
               .hollows = hollows});
}

// Draws the raised shape of a check box or radio button, \a radius round.
void draw_mark_shape(DrawContext& context, const gfx::Rect& rect, float radius,
                     ControlStateFlags flags) {
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  gfx::Rect shape = rect;
  draw_raised(
      context.canvas, shape, theme.panel,
      {.glaze = disabled ? dull(theme.button) : Glaze{.color = theme.button},
       .shine = button_shine,
       .radius = radius,
       .hollows = false});
}

// What a check box or radio button is filled with.
gfx::Color mark_filling(const Theme& theme, ControlStateFlags flags) {
  constexpr Tone filling{.color = 0.7F, .white = 0.39F};
  return flags.has(ControlState::disabled) ? toned(dull(theme.button), filling)
                                           : toned(theme.button, filling);
}

}  // namespace

KeramikControlLook::KeramikControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo KeramikControlLook::info() const {
  // KDE's programs take the desktop's fonts.
  return {.id = keramik_look_id,
          .display_name = "Keramik",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> KeramikControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<KeramikWindowDecorator>(text);
}

std::optional<Palette> KeramikControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return keramik_palette(dark, accent);
}

// --- Labels ---

layout::Alignment KeramikControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float KeramikControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float KeramikControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// The flags and the color to draw a label with. NewGUI would draw a disabled
// one in a tone of its own.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags state,
             const gfx::Color* text_color)
      : flags(state & ~ControlStateFlags(ControlState::disabled)) {
    if (state.has(ControlState::disabled)) {
      const Theme theme = theme_of(palette);
      own = disabled_color(theme);
      below = light_line(theme);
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
  // The color of the same label a pixel further to the right and below, which
  // makes a disabled one look engraved.
  std::optional<gfx::Color> below;
  const gfx::Color* given = nullptr;
};

}  // namespace

void KeramikControlLook::draw_label(DrawContext& context,
                                    std::string_view label, gfx::Rect rect,
                                    const gfx::Color& base,
                                    ControlStateFlags flags,
                                    const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  if (style.below.has_value()) {
    base_->draw_label(context, label,
                      rect.offset_by_copy(line_width, line_width), base,
                      style.flags, &*style.below);
  }
  base_->draw_label(context, label, rect, base, style.flags, style.color());
}

void KeramikControlLook::draw_label(DrawContext& context,
                                    std::string_view label, gfx::Rect rect,
                                    const gfx::Color& base,
                                    ControlStateFlags flags,
                                    const layout::Alignment& alignment,
                                    const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  if (style.below.has_value()) {
    base_->draw_label(context, label,
                      rect.offset_by_copy(line_width, line_width), base,
                      style.flags, alignment, &*style.below);
  }
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.color());
}

void KeramikControlLook::draw_label(DrawContext& context,
                                    std::string_view label,
                                    const gfx::Color& base,
                                    ControlStateFlags flags,
                                    const gfx::Point& where,
                                    const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  if (style.below.has_value()) {
    base_->draw_label(context, label, base, style.flags,
                      gfx::Point{where.x + line_width, where.y + line_width},
                      &*style.below);
  }
  base_->draw_label(context, label, base, style.flags, where, style.color());
}

void KeramikControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  if (style.below.has_value()) {
    base_->draw_label(context, label,
                      rect.offset_by_copy(line_width, line_width), base,
                      style.flags, alignment, &*style.below);
  }
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.color());
}

// --- Sizes ---

Insets KeramikControlLook::frame_insets(const text::TextSystem& text,
                                        FrameType frame_type,
                                        ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  constexpr float upper = button_margin + line_width;
  switch (frame_type) {
    case FrameType::button:
    case FrameType::menu_field:
      return {.left = line_width,
              .top = upper,
              .right = line_width + shadow_size,
              .bottom = upper + shadow_size};
    case FrameType::text_control:
    case FrameType::group:
    case FrameType::scroll_view:
      return even(line_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets KeramikControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> KeramikControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs and the upper line of the page
  constexpr float tab_bar_height = 25;
  switch (kind) {
    case ControlKind::button:
    case ControlKind::menu_field:
      return scaled(button_size, text);
    case ControlKind::text_control:
      // the line never lies on the border
      return std::max(scaled(field_size, text),
                      text_view_height(text) + (2 * line_width));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(check_box_size, text);
  }
  return std::nullopt;
}

Insets KeramikControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(line_width, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets KeramikControlLook::mark_focus_insets(
    const text::TextSystem& text) const {
  // widgets::CheckBox puts its box this far from its top but its label in the
  // middle of its height, which is the font's and 7 pixels: the room centers
  // the box beside the label
  constexpr float label_room = 7;
  const text::FontHeight font = text.height(text::FontRole::plain);
  const float height = std::ceil(font.ascent + font.descent) + label_room;
  const float room =
      std::max(0.0F, std::floor((height - scaled(check_box_size, text)) / 2));
  return {.left = 0, .top = room, .right = 0, .bottom = room};
}

text::FontRole KeramikControlLook::button_font_role() const {
  return text::FontRole::plain;
}

text::FontRole KeramikControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> KeramikControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{.left = 0, .top = 0, .right = 0, .bottom = 0};
}

std::optional<gfx::Size> KeramikControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  // NewGUI gives the ends of the bar the room for it
  const gfx::Size level{scaled(thumb_width, text), scaled(thumb_length, text)};
  return orientation == layout::Orientation::horizontal
             ? level
             : gfx::Size{level.h, level.w};
}

gfx::Size KeramikControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void KeramikControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void KeramikControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  const float side = side_inset(context, rect, button_side_inset);
  rect.x0 += borders.has(Border::left) ? side : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? side : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void KeramikControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/,
    layout::Orientation /*orientation*/) const {
  draw_menu_sign(context, rect, flags);
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}
void KeramikControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // the part with the arrow comes with the background
  const gfx::Rect body = button_body(rect, borders);
  if (has_area(rect)) {
    draw_control(context, rect, flags, borders);
    if (shows_focus(flags)) {
      gfx::Rect label = body.inset_by_copy(focus_inset, focus_inset);
      label.x1 = body.x1 - scaled(menu_sign_width, context.text) - line_width;
      draw_dotted(context.canvas, label, theme_of(context.palette).text);
    }
  }
  rect = inset_sides(body, line_width, borders);
}

void KeramikControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  if (has_area(rect) && popup_indicator) {
    draw_menu_sign(context, rect, flags);
  }
}

void KeramikControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  const Raised raised = raised_button(theme_of(context.palette), flags);
  draw_shine(context.canvas, rect, raised.glaze, raised.shine);
}

// --- Check boxes and radio buttons ---

void KeramikControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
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
  const Theme theme = theme_of(context.palette);
  const float unit = rect.width() / check_box_size;
  draw_mark_shape(context, rect, line_width, flags);
  // the sunken square with lines above and at the left, gray in every color
  constexpr float from = 3;
  constexpr float to = 13;
  gfx::Rect inside{
      rect.x0 + std::round(from * unit), rect.y0 + std::round(from * unit),
      rect.x0 + std::round(to * unit), rect.y0 + std::round(to * unit)};
  fill(canvas, inside, mark_filling(theme, flags));
  draw_lines(canvas, inside, hex(0x5D5D5D),
             BorderFlags(Border::top) | Border::left);
  const gfx::Color color = mark_color(context, flags);
  if (flags.has(ControlState::partially_activated)) {
    // four lines
    constexpr float gray = 0.57F;
    const float thick = std::max(line_width, std::round(unit));
    for (const float row : {4.0F, 6.0F, 8.0F, 10.0F}) {
      const float y = rect.y0 + std::round(row * unit);
      fill(canvas, {inside.x0, y, inside.x1, y + thick},
           times(theme.button, gray));
    }
  } else if (flags.has(ControlState::activated)) {
    draw_check(canvas, {rect.x0, rect.y0}, unit, color);
  }
  if (shows_focus(flags)) {
    draw_dotted(canvas, body_of(rect), theme.text);
  }
}

void KeramikControlLook::draw_radio_button(DrawContext& context,
                                           gfx::Rect& rect,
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
  const Theme theme = theme_of(context.palette);
  const gfx::Rect body = body_of(rect);
  if (!has_area(body)) {
    return;
  }
  const float unit = rect.width() / check_box_size;
  draw_mark_shape(context, rect, body.width() / 2, flags);
  // a disk \a inset from the edge
  const auto draw_disk = [&](float inset, const gfx::Color& color) {
    const gfx::Rect disk = body.inset_by_copy(inset * unit, inset * unit);
    if (has_area(disk)) {
      fill_round(canvas, disk, gfx::Radii::uniform(disk.width() / 2),
                 {.color = color});
    }
  };
  draw_disk(2, hex(0x808080));
  draw_disk(3, mark_filling(theme, flags));
  if (is_on(flags)) {
    constexpr float gap = 5;
    draw_disk(gap, mark_color(context, flags));
  }
  if (shows_focus(flags)) {
    draw_dotted(canvas, body, theme.text);
  }
}

// --- Text fields ---
std::optional<gfx::Color> KeramikControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  return palette.get(flags.has(ControlState::disabled)
                         ? ColorRole::panel_background
                         : ColorRole::document_background);
}
void KeramikControlLook::draw_text_control_border(DrawContext& context,
                                                  gfx::Rect& rect,
                                                  const gfx::Color& base,
                                                  ControlStateFlags flags,
                                                  BorderFlags borders) const {
  if (has_area(rect)) {
    // the focus does not change it: the text cursor shows where one types
    const Palette& palette = context.palette;
    const Theme theme = theme_of(palette);
    fill(context.canvas, rect,
         text_control_background(palette, base, flags).value_or(theme.base));
    const bool invalid =
        flags.has(ControlState::invalid) && !flags.has(ControlState::disabled);
    gfx::Rect box = rect;
    if (invalid) {
      draw_lines(context.canvas, box, palette.get(ColorRole::failure), borders);
    } else {
      draw_sunken_lines(context.canvas, box, edge_color(theme),
                        lower_line(theme), borders);
    }
  }
  rect = inset_sides(rect, line_width, borders);
}

void KeramikControlLook::draw_spinner_button(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags flags,
                                             BorderFlags /*borders*/) const {
  // NewGUI's spinner says "activated" for the button the mouse holds.
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  gfx::Rect box = rect;
  draw_sunken_lines(context.canvas, box, edge_color(theme), lower_line(theme));
  const bool held = !disabled && (is_on(flags) || is_pressed(flags));
  const Shine& shine = held ? pressed_shine : spinner_shine;
  draw_shine(context.canvas, box,
             disabled ? dull(theme.button) : Glaze{.color = theme.button},
             shine);
  // darker columns at its sides
  float at = 0;
  for (const float part : {0.12F, 0.19F, 0.16F}) {
    for (const Border side : {Border::left, Border::right}) {
      fill(context.canvas, strip_of(box, side, at, at + line_width),
           hex(0x000000, part));
    }
    at += line_width;
  }
  if (shows_focus(flags)) {
    draw_dotted(context.canvas, box.inset_by_copy(line_width, line_width),
                theme.text);
  }
  rect = box;
}

std::optional<gfx::Color> KeramikControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // NewGUI keeps the text's color, which needs a lighter one below it
  constexpr float part = 0.5F;
  return theme_of(palette).accent.with_alpha(part);
}

// --- Sliders ---

gfx::Color KeramikControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return palette.get(ColorRole::control_background);
}

void KeramikControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // on it the middle of the thumb goes from end to end; NewGUI gives a bar that
  // is thinner than Keramik's groove
  const float thickness = scaled(slider_track, context.text);
  const bool level = orientation == layout::Orientation::horizontal;
  const float missing =
      std::max(0.0F, thickness - (level ? rect.height() : rect.width()));
  const gfx::Rect track = band_of(
      level ? rect.inset_by_copy(0, -missing) : rect.inset_by_copy(-missing, 0),
      thickness, orientation);
  draw_slider_part(context, track, right_fill_color, groove_shine, flags,
                   orientation, true);
  if (left_fill_color != right_fill_color) {
    // Keramik does not show the part before the thumb; this is for applications
    // that ask for it
    const gfx::Rect done = filled_part(track, slider_scale, orientation);
    if (has_area(done)) {
      draw_slider_part(context, done, left_fill_color, groove_shine, flags,
                       orientation, true);
    }
  }
  if (shows_focus(flags)) {
    draw_dotted(context.canvas, body_of(track), theme_of(context.palette).text);
  }
}

void KeramikControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    gfx::Color fill_color, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}
void KeramikControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (has_area(rect)) {
    draw_slider_part(context, rect, theme_of(context.palette).accent,
                     thumb_shine, flags, orientation, false);
  }
}

void KeramikControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the thumb has the same shape everywhere
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void KeramikControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void KeramikControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = theme_of(context.palette).text;
  // they stand beside the thumb
  const float middle =
      horizontal ? (rect.y0 + rect.y1) / 2 : (rect.x0 + rect.x1) / 2;
  const float frame_size = scaled(thumb_length, context.text);
  const float side = std::round(middle - (frame_size / 2));
  const auto draw_row = [&](float across) {
    for (std::int32_t i = 0; i < marks; i++) {
      const float along = std::round(start + (static_cast<float>(i) * step));
      fill(context.canvas,
           horizontal ? gfx::Rect{along, across, along + line_width,
                                  across + tick_length}
                      : gfx::Rect{across, along, across + tick_length,
                                  along + line_width},
           color);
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

void KeramikControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const bool on = flags.has(ControlState::activated);
  constexpr auto along = layout::Orientation::horizontal;
  // the groove, which is a chosen color when on
  const gfx::Rect groove =
      band_of(rect, scaled(slider_track, context.text), along);
  draw_slider_part(context, groove, on ? theme.accent : theme.button,
                   groove_shine, flags, along, false);
  // the knob stands at one of the ends
  gfx::Rect knob = rect;
  const float width = std::floor(rect.width() / 2);
  if (on) {
    knob.x0 = knob.x1 - width;
  } else {
    knob.x1 = knob.x0 + width;
  }
  if (has_area(knob)) {
    draw_slider_part(context, knob, theme.button, button_shine, flags, along,
                     false);
    if (shows_focus(flags)) {
      draw_dotted(context.canvas,
                  body_of(knob).inset_by_copy(focus_inset, focus_inset),
                  theme.text);
    }
  }
}

// --- Arrows ---

void KeramikControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& base,
                                          ArrowDirection direction,
                                          ControlStateFlags flags,
                                          float /*tint*/) const {
  // a filled triangle; NewGUI points at the menus of items with it
  constexpr float depth = 4;
  if (!has_area(rect)) {
    return;
  }
  // The item of a menu points to the side and gives the color of its text.
  // Others give the color they stand on.
  gfx::Color color = sign_color(theme_of(context.palette), flags);
  const bool aside =
      direction == ArrowDirection::left || direction == ArrowDirection::right;
  if (aside && !flags.has(ControlState::disabled) &&
      base == context.palette.get(ColorRole::menu_selected_item_text)) {
    color = base;
  }
  draw_arrow(context.canvas, rect, direction, color,
             scaled(depth, context.text));
}

}  // namespace keramiklook::details

namespace keramiklook {

std::shared_ptr<const ngui::look::ControlLook> create_keramik_look() {
  return std::make_shared<const details::KeramikControlLook>();
}

std::expected<void, ngui::Error> register_keramik_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(keramik_look_id), create_keramik_look);
}

}  // namespace keramiklook

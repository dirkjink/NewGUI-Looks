// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmetallook/private/metal_control_look.hpp>

#include <libmetallook/metal_look.hpp>
#include <libmetallook/private/metal_colors.hpp>
#include <libmetallook/private/metal_drawing.hpp>
#include <libmetallook/private/metal_window_decorator.hpp>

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

// The controls of the look Metal: labels, buttons, check boxes, text fields,
// sliders and switches. All sizes and colors: docs/metal-look.md.

namespace metallook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 25;
constexpr float default_line = 2;
constexpr float button_side_inset = 16;
// where the line of the focus is, inside the button's
constexpr gfx::Size focus_inset{15, 3};
// the end of a drop-down or a button with a menu, with its arrow
constexpr float menu_sign_width = 18;
constexpr float menu_sign_depth = 5;

// --- Radio buttons ---
// They are a pixel smaller than the box, at its right and lower side.
constexpr float mark_ring = 2;

// --- Sliders ---
constexpr float slider_size = 16;
constexpr float slider_thumb = 15;
constexpr float slider_track = 6;
constexpr float tick_length = 4;

// --- Switches: a short slider, since Metal has none ---
constexpr gfx::Size switch_area{32, 16};

// --- Text fields and drop-downs ---
constexpr float field_size = 20;
constexpr float menu_field_size = 24;
constexpr float text_side_inset = 4;
// the room for the line and the light one outside or the shaded one inside it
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

// Whether something is under the mouse that a click would change.
bool is_hovered(ControlStateFlags flags) {
  return flags.has(ControlState::hover) && !flags.has(ControlState::disabled);
}

// Whether a button has an edge: a flat one only when there is something to say.
bool has_edge(ControlStateFlags flags) {
  return !flags.has(ControlState::flat) || is_on(flags) || is_pressed(flags) ||
         is_hovered(flags);
}

// The width of a button's line: the default button's is thicker.
float button_frame(ControlStateFlags flags) {
  return flags.has(ControlState::default_button) ? default_line : line_width;
}

// The color of the line around a control.
gfx::Color line_color(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? disabled_color(theme) : theme.line;
}

// The color of what is drawn on a button.
gfx::Color button_sign_color(const Theme& theme, ControlStateFlags flags) {
  if (!flags.has(ControlState::disabled)) {
    return theme.text;
  }
  return is_on(flags) ? theme.panel : disabled_color(theme);
}

// What a button, check box or radio button in \a rect is filled with.
gfx::Paint filling_of(const Theme& theme, const gfx::Rect& rect,
                      ControlStateFlags flags, bool on) {
  if (is_pressed(flags) || on) {
    return {.color = theme.shade};
  }
  if (flags.has(ControlState::disabled)) {
    return {.color = theme.panel};
  }
  return face_paint(rect, face_of(theme, rect.height()));
}

// A button in \a rect, which on return is the area inside its line.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  const gfx::Rect inside = inset_sides(rect, button_frame(flags), borders);
  if (has_area(rect) && has_edge(flags)) {
    gfx::Canvas& canvas = context.canvas;
    const Theme theme = theme_of(context.palette);
    gfx::Rect rest = rect;
    fill(canvas, rect, filling_of(theme, rect, flags, is_on(flags)));
    if (is_pressed(flags)) {
      // sunk: the line is thicker at the left and above
      draw_lines(canvas, rest, theme.line, borders);
      draw_lines(canvas, rest, theme.line, borders & lit_borders);
    } else if (is_hovered(flags) && !is_on(flags)) {
      // the line lies a pixel further inside, between two in the shade
      draw_lines(canvas, rest, theme.shade, borders);
      draw_lines(canvas, rest, theme.line, borders);
      draw_lines(canvas, rest, theme.shade, borders);
    } else {
      draw_lines(canvas, rest, line_color(theme, flags), borders,
                 button_frame(flags));
    }
  }
  rect = inside;
}

// What a button keeps free at each side of its label. A narrow one, like the
// one beside NewGUI's color control, keeps half of its width for a sign.
float side_inset(const DrawContext& context, const gfx::Rect& rect,
                 float inset) {
  constexpr float part = 4;
  return std::min(scaled(inset, context.text), std::floor(rect.width() / part));
}

// The line of the focus in a button, around the room of its label.
void draw_button_focus(DrawContext& context, const gfx::Rect& rect,
                       ControlStateFlags flags) {
  if (!shows_focus(flags) || !has_area(rect)) {
    return;
  }
  gfx::Rect line = rect.inset_by_copy(side_inset(context, rect, focus_inset.w),
                                      scaled(focus_inset.h, context.text));
  draw_lines(context.canvas, line, theme_of(context.palette).strong);
}

// The color of a sign.
gfx::Color mark_color(const Palette& palette, ControlStateFlags flags) {
  // a disabled check mark has the color of its box
  return palette.get(flags.has(ControlState::disabled)
                         ? ColorRole::control_border
                         : ColorRole::control_mark);
}

// The arrow that stands for a menu, at the right end of \a rect.
void draw_menu_sign(DrawContext& context, const gfx::Rect& rect,
                    const gfx::Color& color) {
  constexpr float tip = 2;
  draw_arrow(
      context.canvas,
      {std::max(rect.x0, rect.x1 - scaled(menu_sign_width, context.text)),
       rect.y0, rect.x1, rect.y1},
      ArrowDirection::down, color, scaled(menu_sign_depth, context.text), tip);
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

// A box in which a thumb moves: its first line inside is darker. \a filling is
// what it is filled with instead of the window's color.
void draw_trough(DrawContext& context, gfx::Rect rect, ControlStateFlags flags,
                 layout::Orientation orientation,
                 const std::optional<gfx::Color>& filling) {
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  gfx::Canvas& canvas = context.canvas;
  draw_box(canvas, rect, disabled ? theme.shade : theme.line,
           filling.value_or(theme.panel));
  if (!disabled) {
    draw_lines(canvas, rect, theme.strong,
               orientation == layout::Orientation::horizontal ? Border::top
                                                              : Border::left);
  }
}

// The thumb of a slider: at the lower or the right side it ends in a point.
void draw_pointer(DrawContext& context, const gfx::Rect& rect,
                  ControlStateFlags flags, layout::Orientation orientation) {
  const bool horizontal = orientation == layout::Orientation::horizontal;
  // its outline and what lies inside the line, in Metal's pixels
  constexpr auto outline = std::to_array<gfx::Point>(
      {{1, 0}, {14, 0}, {15, 1}, {15, 9}, {8, 16}, {7, 16}, {0, 9}, {0, 1}});
  constexpr auto inside = std::to_array<gfx::Point>(
      {{1, 1}, {14, 1}, {14, 8.5F}, {7.5F, 15}, {1, 8.5F}});
  const float along = (horizontal ? rect.width() : rect.height());
  const float across = (horizontal ? rect.height() : rect.width());
  const auto draw = [&](auto points, const gfx::Paint& paint) {
    for (gfx::Point& point : points) {
      const float x = point.x * along / slider_thumb;
      const float y = point.y * across / slider_size;
      point = horizontal ? gfx::Point{rect.x0 + x, rect.y0 + y}
                         : gfx::Point{rect.x0 + y, rect.y0 + x};
    }
    context.canvas.fill_convex_polygon(points, paint);
  };
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  gfx::Color line = disabled ? theme.line : theme.text;
  if (shows_focus(flags)) {
    line = context.palette.get(ColorRole::keyboard_navigation);
  }
  draw(outline, {.color = line});
  draw(inside, disabled ? gfx::Paint{.color = theme.panel}
                        : face_paint(rect, thumb_face_of(theme),
                                     horizontal ? Border::top : Border::left));
}

// The line around the box of a check box or radio button inside its own, which
// shows the mouse; the focus is a thinner one.
std::optional<gfx::Color> ring_color(const Palette& palette,
                                     ControlStateFlags flags) {
  if (shows_focus(flags)) {
    return palette.get(ColorRole::keyboard_navigation);
  }
  if (is_hovered(flags) && !is_pressed(flags)) {
    return theme_of(palette).shade;
  }
  return std::nullopt;
}

// Its width.
float ring_width(ControlStateFlags flags) {
  return shows_focus(flags) ? line_width : mark_ring;
}

}  // namespace

MetalControlLook::MetalControlLook() : base_(ngui::look::create_flat_look()) {}

LookInfo MetalControlLook::info() const {
  // Metal's font is a logical one of Java, which stands for the desktop's.
  return {.id = metal_look_id,
          .display_name = "Metal",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> MetalControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<MetalWindowDecorator>(text);
}

std::optional<Palette> MetalControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return metal_palette(dark, accent);
}

// --- Labels ---

layout::Alignment MetalControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float MetalControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float MetalControlLook::default_item_spacing(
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
      // check boxes give no color for their labels, buttons do; the label of a
      // check box that is on stands on the window
      own = button_sign_color(theme_of(palette),
                              text_color != nullptr
                                  ? state
                                  : ControlStateFlags(ControlState::disabled));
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

void MetalControlLook::draw_label(DrawContext& context, std::string_view label,
                                  gfx::Rect rect, const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, style.color());
}

void MetalControlLook::draw_label(DrawContext& context, std::string_view label,
                                  gfx::Rect rect, const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const layout::Alignment& alignment,
                                  const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.color());
}

void MetalControlLook::draw_label(DrawContext& context, std::string_view label,
                                  const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const gfx::Point& where,
                                  const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where, style.color());
}

void MetalControlLook::draw_label(DrawContext& context, std::string_view label,
                                  gfx::ImageHandle icon, gfx::Rect rect,
                                  const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const layout::Alignment& alignment,
                                  const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.color());
}

// --- Sizes ---

Insets MetalControlLook::frame_insets(const text::TextSystem& text,
                                      FrameType frame_type,
                                      ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
      return even(button_frame(flags));
    case FrameType::text_control:
    case FrameType::menu_field:
      return even(field_line);
    case FrameType::group:
    case FrameType::scroll_view:
      return even(line_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets MetalControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> MetalControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs, the edge of the page and a gap above them
  constexpr float tab_bar_height = 25;
  switch (kind) {
    case ControlKind::button:
      return scaled(button_size, text);
    case ControlKind::menu_field:
      return scaled(menu_field_size, text);
    case ControlKind::text_control:
      // the line never lies on the border
      return std::max(scaled(field_size, text),
                      text_view_height(text) + (2 * field_line));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(check_box_size, text);
  }
  return std::nullopt;
}

Insets MetalControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(field_line, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets MetalControlLook::mark_focus_insets(const text::TextSystem& text) const {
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

text::FontRole MetalControlLook::button_font_role() const {
  return text::FontRole::bold;
}

text::FontRole MetalControlLook::group_label_font_role() const {
  return text::FontRole::bold;
}

std::optional<Insets> MetalControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{.left = 0, .top = 0, .right = 0, .bottom = 0};
}

std::optional<gfx::Size> MetalControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  // NewGUI gives the ends of the bar the room for it
  const float across = scaled(slider_size, text);
  const float along = scaled(slider_thumb, text);
  return orientation == layout::Orientation::horizontal
             ? gfx::Size{along, across}
             : gfx::Size{across, along};
}

gfx::Size MetalControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void MetalControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void MetalControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button_focus(context, rect, flags);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  const float side = side_inset(context, rect, button_side_inset);
  rect.x0 += borders.has(Border::left) ? side : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? side : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void MetalControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/,
    layout::Orientation /*orientation*/) const {
  if (shows_focus(flags)) {
    gfx::Rect line = rect.inset_by_copy(line_width, line_width);
    draw_lines(context.canvas, line, theme_of(context.palette).strong);
  }
  draw_menu_sign(context, rect,
                 button_sign_color(theme_of(context.palette), flags));
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void MetalControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    gfx::Rect inside = rect;
    draw_box(context.canvas, inside, line_color(theme, flags), theme.panel,
             borders);
    draw_lines(context.canvas, inside, theme.shade, borders);
    if (shows_focus(flags)) {
      fill(context.canvas, inside, theme.strong);
    }
  }
  rect = inset_sides(rect, field_line, borders);
}

void MetalControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies inside the frame
  if (!has_area(rect) || !popup_indicator) {
    return;
  }
  // its right end is a button, with a line at its side
  const Theme theme = theme_of(context.palette);
  gfx::Rect button = rect;
  button.x0 =
      std::max(rect.x0, rect.x1 - scaled(menu_sign_width, context.text));
  fill(context.canvas, button, filling_of(theme, button, flags, false));
  draw_lines(context.canvas, button, line_color(theme, flags), Border::left);
  draw_menu_sign(context, button,
                 flags.has(ControlState::disabled) ? theme.shade : theme.text);
}

void MetalControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, theme_of(context.palette).panel);
}

// --- Check boxes and radio buttons ---

void MetalControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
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
  gfx::Rect inside = rect;
  fill(canvas, rect, filling_of(theme, rect, flags, false));
  draw_lines(canvas, inside, theme.line);
  if (is_pressed(flags)) {
    draw_lines(canvas, inside, theme.line, lit_borders);
  } else if (const auto ring = ring_color(context.palette, flags);
             ring.has_value() && has_area(inside)) {
    draw_lines(canvas, inside, *ring, ngui::look::all_borders,
               ring_width(flags));
  }
  const gfx::Color color = mark_color(context.palette, flags);
  const float unit = rect.width() / check_box_size;
  if (flags.has(ControlState::partially_activated)) {
    // Metal has no such state
    constexpr float length = 7;
    constexpr float thickness = 3;
    fill(
        canvas,
        box_in(rect, {std::round(length * unit), std::round(thickness * unit)}),
        color);
  } else if (flags.has(ControlState::activated)) {
    draw_check(canvas, {rect.x0, rect.y0}, unit, color);
  }
}

void MetalControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  rect = begin_mark(rect);
  if (!has_area(rect)) {
    return;
  }
  // a pixel smaller than the box of a check box
  const float smaller = std::round(rect.width() / check_box_size);
  const gfx::Rect ring{rect.x0, rect.y0, rect.x1 - smaller, rect.y1 - smaller};
  if (!has_area(ring)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const gfx::Paint filling = filling_of(
      theme, ring.inset_by_copy(line_width, line_width), flags, false);
  draw_round(canvas, ring, line_color(theme, flags), filling);
  if (const auto color = ring_color(context.palette, flags);
      color.has_value()) {
    const float width = ring_width(flags);
    draw_round(canvas, ring.inset_by_copy(line_width, line_width), *color,
               filling);
    if (width > line_width) {
      draw_round(canvas, ring.inset_by_copy(width, width), *color, filling);
    }
  }
  if (is_on(flags)) {
    constexpr float gap = 3;
    const float around = std::round(gap * rect.width() / check_box_size);
    const gfx::Color color = mark_color(context.palette, flags);
    draw_round(canvas, ring.inset_by_copy(around, around), color,
               {.color = color});
  }
}

// --- Text fields ---

std::optional<gfx::Color> MetalControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags /*flags*/) const {
  return palette.get(ColorRole::document_background);
}

void MetalControlLook::draw_text_control_border(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& base,
                                                ControlStateFlags flags,
                                                BorderFlags borders) const {
  if (has_area(rect)) {
    const Palette& palette = context.palette;
    const Theme theme = theme_of(palette);
    const bool disabled = flags.has(ControlState::disabled);
    gfx::Color line = disabled ? theme.shade : theme.line;
    if (shows_focus(flags)) {
      line = palette.get(ColorRole::keyboard_navigation);
    }
    if (flags.has(ControlState::invalid) && !disabled) {
      line = palette.get(ColorRole::failure);
    }
    // a light line at the right and below, outside the box
    gfx::Rect box = inset_sides(rect, line_width, borders & far_borders);
    fill(context.canvas, rect, theme.panel);
    if (!disabled) {
      fill(context.canvas, {box.x1, rect.y0 + line_width, rect.x1, rect.y1},
           theme.light);
      fill(context.canvas, {rect.x0 + line_width, box.y1, box.x1, rect.y1},
           theme.light);
    }
    draw_box(context.canvas, box, line,
             text_control_background(palette, base, flags)
                 .value_or(palette.get(ColorRole::document_background)),
             borders);
  }
  rect = inset_sides(rect, field_line, borders);
}

void MetalControlLook::draw_spinner_button(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags,
                                           BorderFlags /*borders*/) const {
  // NewGUI's spinner says "activated" for the button the mouse holds.
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    const bool held = (is_on(flags) || is_pressed(flags)) &&
                      !flags.has(ControlState::disabled);
    draw_box(context.canvas, rect, line_color(theme, flags), theme.panel);
    if (held) {
      draw_lines(context.canvas, rect, theme.line, lit_borders);
    }
  }
}

std::optional<gfx::Color> MetalControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  return theme_of(palette).shade;
}

// --- Sliders ---

gfx::Color MetalControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return palette.get(ColorRole::panel_background);
}

void MetalControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // on it the middle of the thumb goes from end to end
  const gfx::Rect track =
      band_of(rect, scaled(slider_track, context.text), orientation);
  // the color slider_bar_color() gave is the window's own
  const bool own_color =
      right_fill_color == context.palette.get(ColorRole::panel_background);
  draw_trough(context, track, flags, orientation,
              own_color ? std::nullopt : std::optional(right_fill_color));
  if (left_fill_color == right_fill_color) {
    return;
  }
  gfx::Rect filled = filled_part(track, slider_scale, orientation);
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  draw_box(context.canvas, filled, disabled ? theme.shade : theme.frame,
           disabled ? theme.shade : left_fill_color);
  if (!disabled && has_area(filled)) {
    draw_lines(context.canvas, filled, theme.light,
               orientation == layout::Orientation::horizontal ? Border::top
                                                              : Border::left);
  }
}

void MetalControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                       const gfx::Color& base,
                                       gfx::Color fill_color,
                                       ControlStateFlags flags,
                                       layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}

void MetalControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (has_area(rect)) {
    draw_pointer(context, rect, flags, orientation);
  }
}

void MetalControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // Metal has one form of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void MetalControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void MetalControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = theme_of(context.palette).strong;
  // they stand beside the thumb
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

void MetalControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                   const gfx::Color& /*base*/,
                                   ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const bool on = flags.has(ControlState::activated);
  std::optional<gfx::Color> filling;
  if (on) {
    filling = flags.has(ControlState::disabled)
                  ? theme.shade
                  : context.palette.get(ColorRole::status_bar);
  }
  draw_trough(context, rect, flags, layout::Orientation::horizontal, filling);
  // the knob is a button, whose lines are those of the box
  gfx::Rect knob = rect;
  if (on) {
    knob.x0 += std::floor(rect.width() / 2);
  } else {
    knob.x1 -= std::floor(rect.width() / 2);
  }
  if (!has_area(knob)) {
    return;
  }
  gfx::Color line =
      flags.has(ControlState::disabled) ? theme.shade : theme.line;
  if (shows_focus(flags)) {
    line = context.palette.get(ColorRole::keyboard_navigation);
  }
  fill(context.canvas, knob, filling_of(theme, knob, flags, false));
  draw_lines(context.canvas, knob, line);
}

// --- Arrows ---

void MetalControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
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
  constexpr float tip = 2;
  draw_arrow(context.canvas, rect.inset_by_copy(-missing, -missing), direction,
             color, scaled(depth, context.text), tip);
}

}  // namespace metallook::details

namespace metallook {

std::shared_ptr<const ngui::look::ControlLook> create_metal_look() {
  return std::make_shared<const details::MetalControlLook>();
}

std::expected<void, ngui::Error> register_metal_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(metal_look_id), create_metal_look);
}

}  // namespace metallook

// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplastiklook/private/plastik_control_look.hpp>

#include <libplastiklook/plastik_look.hpp>
#include <libplastiklook/private/plastik_colors.hpp>
#include <libplastiklook/private/plastik_drawing.hpp>
#include <libplastiklook/private/plastik_window_decorator.hpp>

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
#include <array>
#include <cmath>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

// The controls of the look Plastik: labels, buttons, check boxes, text fields,
// sliders and switches. All sizes and colors: docs/plastik-look.md.

namespace plastiklook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 24;
constexpr float button_side_inset = 12;
// the part of a drop-down with its arrow, and the arrow
constexpr float menu_sign_width = 18;
constexpr float menu_sign_depth = 4;
// the dots of the focus, from a control's edge
constexpr float focus_inset = 4;

// --- Sliders: the thumb points at the scale ---
constexpr float thumb_length = 15;
constexpr float thumb_width = 11;
constexpr float slider_track = 4;
constexpr float tick_length = 6;

// --- Switches: a well with a button in it, since Plastik has none ---
constexpr gfx::Size switch_area{32, 16};

// --- Text fields and drop-downs ---
constexpr float field_size = 22;
constexpr float text_side_inset = 4;
// the room for the line and the one inside it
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
         is_hovered(flags) || shows_focus(flags);
}

// The color of the line around a control.
gfx::Color line_color(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? disabled_line(theme) : theme.line;
}

// The color of what is drawn on a button.
gfx::Color sign_color(const Theme& theme, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? disabled_color(theme) : theme.text;
}

// The surface \a rest as it is drawn in the state \a flags.
Bevel surface_of(const Theme& theme, const Bevel& rest,
                 ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return disabled_bevel(theme);
  }
  if (is_pressed(flags) || is_on(flags)) {
    return pressed_bevel(theme);
  }
  // the buttons of tool bars keep their colors under the mouse
  if (is_hovered(flags) && !flags.has(ControlState::flat)) {
    return tinted(rest, theme);
  }
  return rest;
}

// Whether the edges of a button in the state \a flags glow under the mouse.
bool glows(ControlStateFlags flags) {
  return is_hovered(flags) && !flags.has(ControlState::flat) &&
         !is_pressed(flags) && !is_on(flags);
}

// A control in \a rect with the surface \a rest, which on return is the area
// inside its line.
void draw_control(DrawContext& context, gfx::Rect& rect, const Bevel& rest,
                  ControlStateFlags flags, BorderFlags borders) {
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  gfx::Rect box = rect;
  rect = inset_sides(rect, line_width, borders);
  if (flags.has(ControlState::default_button) &&
      !flags.has(ControlState::disabled)) {
    // one more line, in the place of the others' line
    constexpr float outer = 0.86F;
    constexpr float inner = 0.95F;
    fill_round(canvas, box, radii_of(borders),
               {.color = times(theme.panel, outer)});
    box = inset_sides(box, line_width, borders);
    draw_surface(canvas, box, times(theme.line, inner),
                 surface_of(theme, rest, flags), borders);
  } else {
    draw_surface(canvas, box, line_color(theme, flags),
                 surface_of(theme, rest, flags), borders);
  }
  if (glows(flags)) {
    // above and below only
    gfx::Rect inside = box;
    inside.x0 -= line_width;
    inside.x1 += line_width;
    draw_glow(canvas, inside, theme, BorderFlags(Border::top) | Border::bottom);
  }
}

// A button in \a rect, which on return is the area inside its line.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  const gfx::Rect around = rect;
  const Theme theme = theme_of(context.palette);
  if (has_area(rect) && has_edge(flags)) {
    draw_control(context, rect, button_bevel(theme), flags, borders);
  } else {
    rect = inset_sides(rect, line_width, borders);
  }
  if (shows_focus(flags)) {
    draw_dotted(context.canvas, inset_sides(around, focus_inset, borders),
                theme.text);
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
             ? disabled_line(theme_of(context.palette))
             : context.palette.get(ColorRole::control_mark);
}

// The arrow that stands for a menu, at the right end of \a rect.
void draw_menu_sign(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  draw_arrow(
      context.canvas,
      {std::max(rect.x0, rect.x1 - scaled(menu_sign_width, context.text)),
       rect.y0, rect.x1, rect.y1},
      ArrowDirection::down, sign_color(theme_of(context.palette), flags),
      scaled(menu_sign_depth, context.text));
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

// The groove in which a thumb moves.
void draw_groove(gfx::Canvas& canvas, gfx::Rect rect, const Theme& theme,
                 const gfx::Color& inside) {
  draw_box(canvas, rect, disabled_line(theme), {.color = inside},
           ngui::look::all_borders, line_width);
}

// The thumb of a slider in \a rect. Its end is a tip that points down or to
// the right; the line around it has the color \a line.
void draw_thumb(gfx::Canvas& canvas, const gfx::Rect& rect, const Bevel& bevel,
                const gfx::Color& line, const gfx::Color& surface,
                layout::Orientation orientation) {
  const bool level = orientation == layout::Orientation::horizontal;
  const float width = level ? rect.width() : rect.height();
  const float length = level ? rect.height() : rect.width();
  constexpr float smallest = 7;
  if (!has_area(rect) || width < smallest || length < width) {
    fill(canvas, rect, line);
    return;
  }
  // x goes along the groove, y towards the tip
  const auto at = [&](float x, float y) {
    return level ? gfx::Point{rect.x0 + x, rect.y0 + y}
                 : gfx::Point{rect.x0 + y, rect.y0 + x};
  };
  const float middle = width / 2;
  constexpr float half = 0.5F;
  const float neck = length - middle + half;
  canvas.fill_convex_polygon(
      std::to_array<gfx::Point>({at(1, 0), at(width - 1, 0), at(width, 1),
                                 at(width, neck), at(middle + half, length),
                                 at(middle - half, length), at(0, neck),
                                 at(0, 1)}),
      {.color = line});
  constexpr float slant = 0.4F;
  canvas.fill_convex_polygon(
      std::to_array<gfx::Point>({at(1, 1), at(width - 1, 1),
                                 at(width - 1, neck - slant),
                                 at(middle, length - 1), at(1, neck - slant)}),
      {.gradient =
           gfx::LinearGradient{.p0 = at(0, 0),
                               .p1 = at(0, length),
                               .stops = {{{.offset = 0, .color = bevel.start},
                                          {.offset = 1, .color = bevel.end}}},
                               .count = 2}});
  const auto row = [&](const gfx::Point& from, const gfx::Point& to,
                       const gfx::Color& color) {
    fill(canvas, {from.x, from.y, to.x, to.y}, color);
  };
  row(at(1, 1), at(width - 1, 2), bevel.light);
  constexpr float dots_from = 3;
  for (const float x : {2.0F, width - 4}) {
    draw_dot(canvas, at(x, dots_from), surface);
  }
}

// What a check box or radio button is filled with.
Bevel mark_filling(const Theme& theme, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return disabled_bevel(theme);
  }
  Bevel filling = mark_bevel(theme);
  if (is_hovered(flags)) {
    // the rows at the edge get their blue from the ring
    const Bevel blue = tinted(filling, theme);
    filling.start = blue.start;
    filling.end = blue.end;
  }
  return filling;
}

}  // namespace

PlastikControlLook::PlastikControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo PlastikControlLook::info() const {
  // KDE's programs take the desktop's fonts.
  return {.id = plastik_look_id,
          .display_name = "Plastik",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> PlastikControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<PlastikWindowDecorator>(text);
}

std::optional<Palette> PlastikControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return plastik_palette(dark, accent);
}

// --- Labels ---

layout::Alignment PlastikControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float PlastikControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float PlastikControlLook::default_item_spacing(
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
      below = lit(theme.panel);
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

void PlastikControlLook::draw_label(DrawContext& context,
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

void PlastikControlLook::draw_label(DrawContext& context,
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

void PlastikControlLook::draw_label(DrawContext& context,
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

void PlastikControlLook::draw_label(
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

Insets PlastikControlLook::frame_insets(const text::TextSystem& text,
                                        FrameType frame_type,
                                        ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
      return even(line_width);
    case FrameType::text_control:
    case FrameType::menu_field:
      return even(field_line);
    case FrameType::group:
    case FrameType::scroll_view:
      return even(line_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets PlastikControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> PlastikControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs and the edge of the page
  constexpr float tab_bar_height = 26;
  switch (kind) {
    case ControlKind::button:
      return scaled(button_size, text);
    case ControlKind::menu_field:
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

Insets PlastikControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(field_line, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets PlastikControlLook::mark_focus_insets(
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

text::FontRole PlastikControlLook::button_font_role() const {
  return text::FontRole::plain;
}

text::FontRole PlastikControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> PlastikControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{.left = 0, .top = 0, .right = 0, .bottom = 0};
}

std::optional<gfx::Size> PlastikControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  // NewGUI gives the ends of the bar the room for it
  const gfx::Size level{scaled(thumb_width, text), scaled(thumb_length, text)};
  return orientation == layout::Orientation::horizontal
             ? level
             : gfx::Size{level.h, level.w};
}

gfx::Size PlastikControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void PlastikControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void PlastikControlLook::do_draw_button_background(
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

void PlastikControlLook::do_draw_button_with_pop_up_background(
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
void PlastikControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // the part with the arrow comes with the background
  gfx::Rect box = rect;
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    draw_control(context, box, strong_bevel(theme), flags, borders);
    if (shows_focus(flags)) {
      gfx::Rect label = rect;
      label.x1 -= scaled(menu_sign_width, context.text);
      draw_dotted(context.canvas, label.inset_by_copy(focus_inset, focus_inset),
                  theme.text);
    }
  }
  rect = inset_sides(rect, field_line, borders);
}

void PlastikControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies inside the frame
  if (!has_area(rect) || !popup_indicator) {
    return;
  }
  // the arrow stands behind a line from the upper to the lower one
  const float width = scaled(menu_sign_width, context.text) - field_line;
  if (rect.width() > 2 * width) {
    const float x = rect.x1 - width;
    fill(context.canvas,
         {x - line_width, rect.y0 - line_width, x, rect.y1 + line_width},
         line_color(theme_of(context.palette), flags));
  }
  draw_arrow(context.canvas,
             {std::max(rect.x0, rect.x1 - width), rect.y0, rect.x1, rect.y1},
             ArrowDirection::down, sign_color(theme_of(context.palette), flags),
             scaled(menu_sign_depth, context.text));
}
void PlastikControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  const Theme theme = theme_of(context.palette);
  draw_bevel(context.canvas, rect,
             surface_of(theme, button_bevel(theme), flags),
             ngui::look::all_borders, Border::top, 0);
}

// --- Check boxes and radio buttons ---

void PlastikControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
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
  const bool focused = shows_focus(flags);
  gfx::Rect inside = rect;
  draw_surface(canvas, inside, focused ? theme.focus : line_color(theme, flags),
               mark_filling(theme, flags), ngui::look::all_borders, Border::top,
               line_width);
  if ((is_hovered(flags) || focused) && has_area(inside)) {
    constexpr float part = 0.7F;
    gfx::Rect ring = inside;
    draw_lines(canvas, ring, theme.accent.with_alpha(part));
    draw_glow(canvas, inside, theme, ngui::look::all_borders);
  }
  const gfx::Color color = mark_color(context, flags);
  const float unit = rect.width() / check_box_size;
  if (flags.has(ControlState::partially_activated)) {
    // four lines
    const float line = std::max(line_width, std::round(unit));
    for (const float row : {3.0F, 5.0F, 7.0F, 9.0F}) {
      const float y = rect.y0 + std::round(row * unit);
      fill(canvas,
           {rect.x0 + std::round(2 * unit), y, rect.x1 - std::round(2 * unit),
            y + line},
           color);
    }
  } else if (flags.has(ControlState::activated)) {
    draw_check(canvas, {rect.x0, rect.y0}, unit, color);
  }
}

void PlastikControlLook::draw_radio_button(DrawContext& context,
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
  const bool focused = shows_focus(flags);
  // a disk \a inset from the edge
  const auto draw_disk = [&](float inset, const Bevel& of) {
    const gfx::Rect disk = rect.inset_by_copy(inset, inset);
    if (!has_area(disk)) {
      return;
    }
    fill_round(canvas, disk, gfx::Radii::uniform(disk.width() / 2),
               {.gradient = gfx::LinearGradient{
                    .p0 = {disk.x0, disk.y0},
                    .p1 = {disk.x0, disk.y1},
                    .stops = {{{.offset = 0, .color = of.start},
                               {.offset = 1, .color = of.end}}},
                    .count = 2}});
  };
  const auto even = [](const gfx::Color& color) {
    return Bevel{.light = color, .start = color, .end = color, .shade = color};
  };
  draw_disk(0, even(focused ? theme.focus : line_color(theme, flags)));
  const Bevel filling = mark_filling(theme, flags);
  if (is_hovered(flags) || focused) {
    constexpr float outer = 0.7F;
    constexpr float inner = 0.41F;
    draw_disk(line_width,
              even(over(theme.accent.with_alpha(outer), theme.base)));
    draw_disk(2 * line_width,
              even(over(theme.accent.with_alpha(inner), theme.base)));
    draw_disk(3 * line_width, filling);
  } else {
    draw_disk(line_width, filling);
  }
  // a pale dot says what letting go of the mouse chooses
  if (is_on(flags) || is_pressed(flags)) {
    constexpr float gap = 3;
    constexpr float pale = 0.6F;
    const gfx::Color color = mark_color(context, flags);
    draw_disk(std::round(gap * rect.width() / check_box_size),
              even(is_on(flags) && !is_pressed(flags)
                       ? color
                       : over(color.with_alpha(pale), theme.base)));
  }
}

// --- Text fields ---
std::optional<gfx::Color> PlastikControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  return palette.get(flags.has(ControlState::disabled)
                         ? ColorRole::panel_background
                         : ColorRole::document_background);
}
void PlastikControlLook::draw_text_control_border(DrawContext& context,
                                                  gfx::Rect& rect,
                                                  const gfx::Color& base,
                                                  ControlStateFlags flags,
                                                  BorderFlags borders) const {
  if (has_area(rect)) {
    const Palette& palette = context.palette;
    const Theme theme = theme_of(palette);
    const bool disabled = flags.has(ControlState::disabled);
    const bool invalid = flags.has(ControlState::invalid) && !disabled;
    const bool focused = shows_focus(flags);
    const gfx::Color inside =
        text_control_background(palette, base, flags).value_or(theme.base);
    gfx::Color line = focused ? theme.focus : line_color(theme, flags);
    if (invalid) {
      line = palette.get(ColorRole::failure);
    }
    gfx::Rect box = rect;
    draw_box(context.canvas, box, line, {.color = inside}, borders);
    // darker above and lighter below, of the focus's color with the focus
    constexpr float darker = 0.77F;
    const gfx::Color& around = focused && !invalid ? theme.accent : inside;
    draw_inner_lines(context.canvas, box, times(around, darker),
                     focused && !invalid ? brighter(around) : lit(around),
                     borders);
  }
  rect = inset_sides(rect, field_line, borders);
}

void PlastikControlLook::draw_spinner_button(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags flags,
                                             BorderFlags /*borders*/) const {
  // NewGUI's spinner says "activated" for the button the mouse holds.
  if (has_area(rect)) {
    ControlStateFlags state = flags;
    if (flags.has(ControlState::disabled)) {
      state = ControlState::disabled;
    }
    draw_button(context, rect, state, ngui::look::all_borders);
  }
}

std::optional<gfx::Color> PlastikControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // NewGUI keeps the text's color, which needs a lighter one below it
  constexpr float part = 0.5F;
  return theme_of(palette).accent.with_alpha(part);
}

// --- Sliders ---

gfx::Color PlastikControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return palette.get(ColorRole::panel_background);
}

void PlastikControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // on it the middle of the thumb goes from end to end
  const gfx::Rect track =
      band_of(rect, scaled(slider_track, context.text), orientation);
  const Theme theme = theme_of(context.palette);
  draw_groove(context.canvas, track, theme, right_fill_color);
  if (left_fill_color == right_fill_color) {
    return;
  }
  // Plastik does not show the part before the thumb; this is for applications
  // that ask for it
  const gfx::Rect done = filled_part(track, slider_scale, orientation);
  if (has_area(done)) {
    draw_groove(context.canvas, done, theme,
                flags.has(ControlState::disabled) ? disabled_color(theme)
                                                  : left_fill_color);
  }
}

void PlastikControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    gfx::Color fill_color, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}
void PlastikControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    const bool disabled = flags.has(ControlState::disabled);
    draw_thumb(context.canvas, rect,
               disabled ? disabled_bevel(theme) : strong_bevel(theme),
               shows_focus(flags) ? theme.focus : line_color(theme, flags),
               disabled ? theme.panel : theme.button, orientation);
  }
}

void PlastikControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the thumb always points at the scale
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void PlastikControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void PlastikControlLook::draw_slider_hash_marks(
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

void PlastikControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  // a text field, which is a progress bar when on
  gfx::Rect well = rect;
  if (on && !disabled) {
    const gfx::Color color =
        over(context.palette.get(ColorRole::status_bar), theme.panel);
    draw_surface(context.canvas, well, done_line(theme, color),
                 done_bevel(color));
  } else {
    draw_box(context.canvas, well, line_color(theme, flags),
             {.color = disabled ? theme.panel : theme.base});
  }
  // the knob is a button, whose lines are those of the well
  gfx::Rect knob = rect;
  if (on) {
    knob.x0 += std::floor(rect.width() / 2);
  } else {
    knob.x1 -= std::floor(rect.width() / 2);
  }
  if (has_area(knob)) {
    draw_surface(context.canvas, knob,
                 shows_focus(flags) ? theme.focus : line_color(theme, flags),
                 disabled ? disabled_bevel(theme) : button_bevel(theme));
  }
}

// --- Arrows ---

void PlastikControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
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

}  // namespace plastiklook::details

namespace plastiklook {

std::shared_ptr<const ngui::look::ControlLook> create_plastik_look() {
  return std::make_shared<const details::PlastikControlLook>();
}

std::expected<void, ngui::Error> register_plastik_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(plastik_look_id), create_plastik_look);
}

}  // namespace plastiklook

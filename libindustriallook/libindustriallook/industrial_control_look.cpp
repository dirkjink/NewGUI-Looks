// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libindustriallook/private/industrial_control_look.hpp>

#include <libindustriallook/industrial_look.hpp>
#include <libindustriallook/private/industrial_colors.hpp>
#include <libindustriallook/private/industrial_drawing.hpp>
#include <libindustriallook/private/industrial_window_decorator.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/glyph_run.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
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

// The controls of the look Industrial: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/industrial-look.md.

namespace industriallook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons: a line of text and what lies above and below it ---
constexpr float button_room = 10;
constexpr float menu_field_room = 12;
constexpr float text_field_room = 8;
constexpr float button_side_inset = 4;

// --- Drop-downs: the line before the sign and the middle of the sign, from the
// button's edge; its two arrows ---
constexpr float drop_down_line = 20;
constexpr float drop_down_line_room = 6;
constexpr float drop_down_sign = 10;
constexpr float drop_down_arrow = 7;
constexpr float drop_down_gap = 4;

// --- Check boxes and radio buttons ---
constexpr float mark_size = 13;

// --- Sliders ---
constexpr float slider_groove = 15;
constexpr gfx::Size slider_thumb{31, 15};
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{40, 15};

// --- Text fields ---
constexpr float text_side_inset = 4;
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

bool is_hot(ControlStateFlags flags) {
  return flags.has(ControlState::hover) && !flags.has(ControlState::disabled);
}

// Whether a button shows its border: a flat one only when there is something to
// say.
bool has_surface(ControlStateFlags flags) {
  return !flags.has(ControlState::flat) || is_on(flags) || is_pressed(flags) ||
         is_hot(flags) || shows_focus(flags);
}

// The surface of a button.
gfx::Color face_of(const Theme& theme, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return theme.off;
  }
  if (is_pressed(flags) || is_on(flags)) {
    return theme.pressed;
  }
  return is_hot(flags) ? theme.hover : theme.paper;
}

// How much black there is in the line around it.
float line_part_of(ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return part::off_line;
  }
  return is_hot(flags) && !is_pressed(flags) && !is_on(flags) ? part::hover_line
                                                              : part::line;
}

// A button in \a rect, with its shade unless it is a drop-down.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  ControlStateFlags flags, BorderFlags borders, bool shaded) {
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const gfx::Color face = face_of(theme, flags);
  const bool off = flags.has(ControlState::disabled);
  draw_box(canvas, rect, face, tone(face, line_part_of(flags)), borders);
  if (!off && (is_pressed(flags) || is_on(flags))) {
    draw_sunk_shade(canvas, rect, face);
  } else if (shaded) {
    constexpr float off_strength = 0.5F;
    draw_shade(canvas, rect, face, off ? off_strength : 1);
  }
  if (flags.has(ControlState::default_button) && !off) {
    draw_outline(canvas, rect, theme.ink, borders);
  }
}

// A button in \a rect, which on return is the area for its label.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  if (has_area(rect) && has_surface(flags)) {
    draw_surface(context, rect, flags, borders, true);
    if (shows_focus(flags)) {
      draw_dotted(context.canvas,
                  inset_sides(rect, control_inset - line_width, borders),
                  theme_of(context.palette).ink);
    }
  }
  rect = inset_sides(rect, control_inset, borders);
}

// The part of a button inside the frame draw_button() drew: NewGUI draws the
// two apart, and the shade reaches from the one into the other.
void draw_button_inside(DrawContext& context, const gfx::Rect& rect,
                        ControlStateFlags flags, BorderFlags borders,
                        float inset, bool shaded) {
  if (!has_surface(flags) || !has_area(rect)) {
    return;
  }
  context.canvas.save();
  context.canvas.clip_rect(rect);
  draw_surface(context, inset_sides(rect, -inset, borders), flags, borders,
               shaded);
  context.canvas.restore();
}

// The sign of the drop-down \a rect: a line, and an arrow up above one down.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  const Theme theme = theme_of(context.palette);
  const float line = rect.x1 - scaled(drop_down_line, context.text);
  if (line <= rect.x0) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  fill(canvas,
       gfx::Rect{line, rect.y0 + drop_down_line_room, line + line_width,
                 rect.y1 - drop_down_line_room},
       tone(face_of(theme, flags), line_part_of(flags)));
  const float side = scaled(drop_down_arrow, context.text);
  const float height = std::floor((side + 1) / 2);
  const float left =
      std::floor(rect.x1 - scaled(drop_down_sign, context.text) - (side / 2));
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

// The groove of a slider whose bar is \a rect: NewGUI gives one of another
// thickness.
gfx::Rect groove_of(const gfx::Rect& rect, layout::Orientation orientation) {
  const bool level = orientation == layout::Orientation::horizontal;
  const float missing =
      std::max(0.0F, slider_groove - (level ? rect.height() : rect.width()));
  return band_of(
      level ? rect.inset_by_copy(0, -missing) : rect.inset_by_copy(-missing, 0),
      slider_groove, orientation);
}

}  // namespace

IndustrialControlLook::IndustrialControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo IndustrialControlLook::info() const {
  // the font is the desktop's, as in GTK
  return {.id = industrial_look_id,
          .display_name = "Industrial",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> IndustrialControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<IndustrialWindowDecorator>(text);
}

std::optional<Palette> IndustrialControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return industrial_palette(dark, accent);
}

// --- Labels ---

layout::Alignment IndustrialControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float IndustrialControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float IndustrialControlLook::default_item_spacing(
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

void IndustrialControlLook::draw_label(DrawContext& context,
                                       std::string_view label, gfx::Rect rect,
                                       const gfx::Color& base,
                                       ControlStateFlags flags,
                                       const gfx::Color* text_color) const {
  draw_etched(context.palette, flags, text_color, true,
              [&](float by, ControlStateFlags state, const gfx::Color* color) {
                base_->draw_label(context, label, rect.offset_by_copy(by, by),
                                  base, state, color);
              });
}

void IndustrialControlLook::draw_label(DrawContext& context,
                                       std::string_view label, gfx::Rect rect,
                                       const gfx::Color& base,
                                       ControlStateFlags flags,
                                       const layout::Alignment& alignment,
                                       const gfx::Color* text_color) const {
  draw_etched(context.palette, flags, text_color, true,
              [&](float by, ControlStateFlags state, const gfx::Color* color) {
                base_->draw_label(context, label, rect.offset_by_copy(by, by),
                                  base, state, alignment, color);
              });
}

void IndustrialControlLook::draw_label(DrawContext& context,
                                       std::string_view label,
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

void IndustrialControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  // an icon would be there twice
  draw_etched(context.palette, flags, text_color, icon == gfx::ImageHandle{},
              [&](float by, ControlStateFlags state, const gfx::Color* color) {
                base_->draw_label(context, label, icon,
                                  rect.offset_by_copy(by, by), base, state,
                                  alignment, color);
              });
}

// --- Sizes ---

Insets IndustrialControlLook::frame_insets(const text::TextSystem& text,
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
    case FrameType::text_control:
      return even(field_inset);
    case FrameType::scroll_view:
      return even(line_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets IndustrialControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> IndustrialControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the chosen tab, whose last row is the page's line
  constexpr float tab_bar_room = 11;
  const float line = line_height(text);
  switch (kind) {
    case ControlKind::button:
      return line + button_room;
    case ControlKind::menu_field:
      return line + menu_field_room;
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

Insets IndustrialControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float side = scaled(text_side_inset, text);
  return {
      .left = side, .top = field_inset, .right = side, .bottom = field_inset};
}

Insets IndustrialControlLook::mark_focus_insets(
    const text::TextSystem& text) const {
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

text::FontRole IndustrialControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> IndustrialControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{
      .left = 0, .top = line_width, .right = line_width, .bottom = line_width};
}

std::optional<gfx::Size> IndustrialControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const gfx::Size size{scaled(slider_thumb.w, text),
                       scaled(slider_thumb.h, text)};
  return orientation == layout::Orientation::horizontal
             ? size
             : gfx::Size{size.h, size.w};
}

gfx::Size IndustrialControlLook::switch_size(
    const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void IndustrialControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void IndustrialControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags, borders, control_inset, true);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void IndustrialControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags, borders, control_inset, true);
  if (has_area(rect)) {
    draw_drop_down(context, inset_sides(rect, -control_inset, borders), flags);
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void IndustrialControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  if (has_area(rect)) {
    draw_surface(context, rect, flags, borders, false);
    if (shows_focus(flags)) {
      // beside the line: the bar covers the rest
      draw_dotted(context.canvas, inset_sides(rect, line_width, borders),
                  theme_of(context.palette).ink);
    }
  }
  rect = inset_sides(rect, field_inset, borders);
}

void IndustrialControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies inside the frame
  const ControlStateFlags face = flags & ~ControlStateFlags(ControlState::flat);
  draw_button_inside(context, rect, face, ngui::look::all_borders, field_inset,
                     false);
  if (popup_indicator && has_area(rect)) {
    draw_drop_down(context, rect.inset_by_copy(-field_inset, -field_inset),
                   flags);
  }
}

void IndustrialControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, theme_of(context.palette).paper);
}

// --- Check boxes and radio buttons ---

namespace {

// The colors of a check box or radio button.
struct MarkColors {
  gfx::Color line{};    // around it
  gfx::Color shadow{};  // inside the line, above and at the left
  gfx::Color face{};
  gfx::Color light{};  // inside the line, below and at the right
  gfx::Color sign{};
};

MarkColors mark_colors_of(const Theme& theme, ControlStateFlags flags,
                          bool mixed) {
  if (flags.has(ControlState::disabled)) {
    return {.line = tone(theme.off, 0.18F),
            .shadow = tone(theme.off, 0.055F),
            .face = tone(theme.off, 0.018F),
            .light = theme.off,
            .sign = theme.gray};
  }
  if (is_pressed(flags) || mixed) {
    return {.line = tone(theme.pressed, 0.38F),
            .shadow = tone(theme.pressed, 0.115F),
            .face = tone(theme.pressed, 0.037F),
            .light = theme.pressed,
            .sign = theme.ink};
  }
  const gfx::Color field = is_hot(flags) ? theme.hover : theme.field;
  return {.line = tone(field, is_hot(flags) ? 0.33F : 0.38F),
          .shadow = tone(field, is_hot(flags) ? 0.102F : 0.118F),
          .face = tone(field, is_hot(flags) ? 0.031F : 0.039F),
          .light = field,
          .sign = theme.ink};
}

}  // namespace

void IndustrialControlLook::draw_check_box(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const MarkColors colors = mark_colors_of(
      theme, flags, flags.has(ControlState::partially_activated));
  const gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
  fill(canvas, inside, colors.face);
  constexpr BorderFlags upper = BorderFlags(Border::left) | Border::top;
  gfx::Rect edge = inside;
  draw_lines(canvas, edge, colors.shadow, upper);
  draw_lines(canvas, edge, colors.light, ngui::look::all_borders & ~upper);
  // only the pixels in the corners are lighter
  constexpr float corner = 0.63F;
  draw_rail(canvas, rect, colors.face.with_alpha(0), colors.line);
  for (const float x : {rect.x0, rect.x1 - line_width}) {
    for (const float y : {rect.y0, rect.y1 - line_width}) {
      fill(canvas, gfx::Rect{x, y, x + line_width, y + line_width},
           colors.line.with_alpha(corner));
    }
  }
  if (shows_focus(flags)) {
    draw_dotted(canvas, inside, theme.ink);
  }
  if (is_on(flags)) {
    draw_check(canvas, rect, colors.sign);
  }
}

void IndustrialControlLook::draw_radio_button(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const MarkColors colors = mark_colors_of(theme, flags, false);
  // from the upper left corner to the lower right one
  const auto slanting = [](const gfx::Rect& area, const gfx::Color& from,
                           const gfx::Color& to, float until) {
    return gfx::Paint{.gradient = gfx::LinearGradient{
                          .p0 = {area.x0, area.y0},
                          .p1 = {area.x0 + (area.width() * until),
                                 area.y0 + (area.height() * until)},
                          .stops = {{{.offset = 0, .color = from},
                                     {.offset = 1, .color = to}}},
                          .count = 2}};
  };
  canvas.fill_ellipse(rect, {.color = colors.line});
  gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
  if (!has_area(inside)) {
    return;
  }
  if (shows_focus(flags)) {
    // dots on a circle this small would not look like one
    constexpr float strength = 0.6F;
    canvas.fill_ellipse(inside,
                        {.color = mix(colors.face, theme.ink, strength)});
    inside = inside.inset_by_copy(line_width, line_width);
    if (!has_area(inside)) {
      return;
    }
  }
  constexpr float shadow_end = 0.45F;
  canvas.fill_ellipse(
      inside, slanting(inside, colors.shadow, colors.light, shadow_end));
  if (!is_on(flags)) {
    return;
  }
  // a dark ball lit from the upper left
  constexpr float ball_part = 0.52F;
  constexpr float lit_part = 0.36F;
  constexpr float light = 0.6F;
  const auto centered = [&rect](float size) {
    const float room = rect.width() * (1 - size) / 2;
    return rect.inset_by_copy(room, room);
  };
  canvas.fill_ellipse(centered(ball_part), {.color = colors.sign});
  const gfx::Rect lit = centered(lit_part);
  canvas.fill_ellipse(
      lit, slanting(lit, mix(colors.sign, colors.face, light), colors.sign, 1));
}

// --- Text fields ---

std::optional<gfx::Color> IndustrialControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  const Theme theme = theme_of(palette);
  return flags.has(ControlState::disabled) ? theme.field_off : theme.field;
}

void IndustrialControlLook::draw_text_control_border(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  if (has_area(rect)) {
    // the cursor alone shows the focus
    const Theme theme = theme_of(context.palette);
    const bool off = flags.has(ControlState::disabled);
    const bool wrong = flags.has(ControlState::invalid) && !off;
    // unlike those of a button its corners fade into the window
    fill(context.canvas, inset_sides(rect, line_width, borders),
         off ? theme.field_off : theme.field);
    draw_outline(context.canvas, rect,
                 wrong ? context.palette.get(ColorRole::failure)
                       : tone(theme.paper, part::line),
                 borders);
  }
  rect = inset_sides(rect, field_inset, borders);
}

void IndustrialControlLook::draw_spinner_button(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags,
                                                BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // flat; NewGUI says that a button is on while it is held
  const Theme theme = theme_of(context.palette);
  fill(context.canvas, rect, face_of(theme, flags));
  fill(context.canvas,
       gfx::Rect{rect.x0, rect.y0, rect.x0 + line_width, rect.y1},
       tone(theme.paper, part::line));
  rect.x0 += line_width;
}

std::optional<gfx::Color> IndustrialControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // NewGUI keeps the text's color, which has to be readable on it
  const Theme theme = theme_of(palette);
  constexpr float part = 0.35F;
  return mix(theme.field, theme.chosen, part);
}

// --- Sliders ---

gfx::Color IndustrialControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return tone(theme_of(palette).paper, part::rail);
}

void IndustrialControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect bar = groove_of(rect, orientation);
  const Theme theme = theme_of(context.palette);
  const gfx::Color line =
      tone(theme.paper,
           flags.has(ControlState::disabled) ? part::dot : part::rail_line);
  draw_rail(context.canvas, bar, right_fill_color, line);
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

void IndustrialControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    gfx::Color fill_color, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}

void IndustrialControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // as thick as the groove; held it stays as light as under the mouse
  const Theme theme = theme_of(context.palette);
  const bool off = flags.has(ControlState::disabled);
  const bool hot =
      !off && flags.has_any(ControlState::hover | ControlState::clicked);
  const gfx::Color lit = hot ? theme.hover : theme.paper;
  const gfx::Color face = off ? theme.off : lit;
  const float part = hot ? part::hover_line : part::line;
  const gfx::Color line = tone(face, off ? part::off_line : part);
  draw_box(context.canvas, rect, face, line);
  if (shows_focus(flags)) {
    draw_dotted(context.canvas,
                rect.inset_by_copy(2 * line_width, 2 * line_width), theme.ink);
  }
  draw_grip(context.canvas, rect, line,
            tone(face, hot ? part::hover_dot : part::dot), orientation);
}

void IndustrialControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // there is one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void IndustrialControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void IndustrialControlLook::draw_slider_hash_marks(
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
      tone(theme.paper,
           flags.has(ControlState::disabled) ? part::off_line : part::line);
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

void IndustrialControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // a slider with two places: on, the thumb is at the right end and the rest
  // has the accent
  const Theme theme = theme_of(context.palette);
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  if (on && !disabled) {
    draw_rail(context.canvas, rect, theme.chosen,
              tone(theme.chosen, part::line));
  } else {
    draw_rail(context.canvas, rect, tone(theme.paper, part::rail),
              tone(theme.paper, part::rail_line));
  }
  const float middle = std::floor((rect.x0 + rect.x1) / 2);
  gfx::Rect thumb = rect;
  (on ? thumb.x0 : thumb.x1) = middle;
  if (!has_area(thumb)) {
    return;
  }
  ControlStateFlags state = flags;
  state.set(ControlState::activated, false);
  const gfx::Color face = face_of(theme, state);
  draw_box(context.canvas, thumb, face, tone(face, line_part_of(state)));
  if (shows_focus(flags)) {
    draw_dotted(context.canvas,
                thumb.inset_by_copy(control_inset - line_width,
                                    control_inset - line_width),
                theme.ink);
  }
}

// --- Arrows ---

void IndustrialControlLook::draw_arrow_shape(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ArrowDirection direction, ControlStateFlags flags, float tint) const {
  constexpr float arrow_size = 7;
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
               in_menu ? base : text_color_of(theme_of(palette), flags),
               scaled(arrow_size, context.text));
  }
}

}  // namespace industriallook::details

namespace industriallook {

std::shared_ptr<const ngui::look::ControlLook> create_industrial_look() {
  return std::make_shared<const details::IndustrialControlLook>();
}

std::expected<void, ngui::Error> register_industrial_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(industrial_look_id), create_industrial_look);
}

}  // namespace industriallook

// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbluecurvelook/private/bluecurve_control_look.hpp>

#include <libbluecurvelook/bluecurve_look.hpp>
#include <libbluecurvelook/private/bluecurve_colors.hpp>
#include <libbluecurvelook/private/bluecurve_drawing.hpp>
#include <libbluecurvelook/private/bluecurve_window_decorator.hpp>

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

// The controls of the look Bluecurve: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/bluecurve-look.md.

namespace bluecurvelook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons: a line of text and what lies above and below it ---
constexpr float button_room = 10;
constexpr float menu_field_room = 12;
constexpr float text_field_room = 8;
constexpr float button_side_inset = 4;

// --- Drop-downs: the line before the sign and the sign, from the button's
// edge, and the two pieces of the sign ---
constexpr float drop_down_line = 21;
constexpr float drop_down_sign = 14;
constexpr float drop_down_arrow = 7;
constexpr gfx::Size drop_down_bar{5, 2};

// --- Check boxes and radio buttons ---
constexpr float mark_size = 13;
constexpr float dot_part = 0.46F;

// --- Sliders ---
constexpr float slider_groove = 5;
constexpr gfx::Size slider_thumb{31, 15};
constexpr float tick_length = 4;
constexpr float thumb_corner = 1.5F;
constexpr int thumb_grips = 3;

// --- Switches ---
constexpr gfx::Size switch_area{34, 15};

// --- Text fields ---
constexpr float text_side_inset = 4;
// what widgets::TextView keeps above and below its line
constexpr float text_view_inset = 1;

// The last tone of the gradient in what is chosen.
constexpr float chosen_end = 1.2F;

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

// A button in \a rect, which on return is the area for its label.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  if (has_area(rect) && has_surface(flags)) {
    const Theme theme = theme_of(context.palette);
    draw_raised(context.canvas, rect, theme, face_of(theme, flags),
                is_pressed(flags) || is_on(flags), borders);
    if (flags.has(ControlState::default_button) &&
        !flags.has(ControlState::disabled)) {
      gfx::Rect line = rect;
      draw_lines(context.canvas, line, theme.ink, borders);
    }
    if (shows_focus(flags)) {
      // inside the edges, with a pixel between them
      draw_dotted(context.canvas,
                  inset_sides(rect, control_inset - line_width, borders),
                  theme.line);
    }
  }
  rect = inset_sides(rect, control_inset, borders);
}

// The surface inside the frame draw_button() drew: NewGUI draws the two apart.
void draw_button_inside(DrawContext& context, const gfx::Rect& rect,
                        ControlStateFlags flags) {
  if (has_surface(flags)) {
    fill(context.canvas, rect, face_of(theme_of(context.palette), flags));
  }
}

// The sign of a drop-down, whose surface inside its frame is \a rect: an etched
// line, and an arrow over a bar.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  const Theme theme = theme_of(context.palette);
  const float edge = rect.x1 + control_inset;
  const float line = edge - scaled(drop_down_line, context.text);
  if (line <= rect.x0) {
    return;
  }
  // from edge to edge of the button
  constexpr float reach = control_inset - (2 * line_width);
  const float top = rect.y0 - reach;
  const float bottom = rect.y1 + reach;
  fill(context.canvas, gfx::Rect{line, top, line + line_width, bottom},
       theme.trough);
  fill(context.canvas,
       gfx::Rect{line + line_width, top, line + (2 * line_width), bottom},
       theme.light);
  const float side = scaled(drop_down_arrow, context.text);
  const float left = edge - scaled(drop_down_sign, context.text);
  constexpr float raised = 2;
  draw_arrow(context.canvas,
             {left, rect.y0 - raised, left + side, rect.y1 - raised},
             ArrowDirection::down, sign_color_of(theme, flags), side);
  const float bar_left = left + std::floor((side - drop_down_bar.w) / 2);
  const float below =
      rect.y0 + std::floor(rect.height() / 2) + std::ceil(side / 2);
  fill(context.canvas,
       gfx::Rect{bar_left, below, bar_left + drop_down_bar.w,
                 below + drop_down_bar.h},
       theme.trough);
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

// What is sunk: a slider's groove or a text field. Its upper edge is darker.
void draw_sunk(gfx::Canvas& canvas, gfx::Rect rect, const gfx::Color& line,
               const gfx::Color& inside, const gfx::Color& edge,
               BorderFlags borders = ngui::look::all_borders) {
  draw_lines(canvas, rect, line, borders);
  fill(canvas, rect, inside);
  draw_lines(canvas, rect, edge,
             borders & (BorderFlags(Border::left) | Border::top));
}

}  // namespace

BluecurveControlLook::BluecurveControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo BluecurveControlLook::info() const {
  // the font is the desktop's, as in GTK
  return {.id = bluecurve_look_id,
          .display_name = "Bluecurve",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> BluecurveControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<BluecurveWindowDecorator>(text);
}

std::optional<Palette> BluecurveControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return bluecurve_palette(dark, accent);
}

// --- Labels ---

layout::Alignment BluecurveControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float BluecurveControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float BluecurveControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// Draws a label with \a draw(by, flags, color): once, or disabled twice, in
// gray over a light one a pixel to the lower right.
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
  if (has_shadow) {
    draw(line_width, enabled, &theme.light);
  }
  draw(0.0F, enabled, &theme.gray);
}

}  // namespace

void BluecurveControlLook::draw_label(DrawContext& context,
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

void BluecurveControlLook::draw_label(DrawContext& context,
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

void BluecurveControlLook::draw_label(DrawContext& context,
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

void BluecurveControlLook::draw_label(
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

Insets BluecurveControlLook::frame_insets(const text::TextSystem& text,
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

Insets BluecurveControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> BluecurveControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // a tab, the row the chosen one is higher, and the page's two lines
  constexpr float tab_bar_room = 10;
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

Insets BluecurveControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float side = scaled(text_side_inset, text);
  return {
      .left = side, .top = field_inset, .right = side, .bottom = field_inset};
}

Insets BluecurveControlLook::mark_focus_insets(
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

text::FontRole BluecurveControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> BluecurveControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{
      .left = 0, .top = line_width, .right = line_width, .bottom = line_width};
}

std::optional<gfx::Size> BluecurveControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const gfx::Size size{scaled(slider_thumb.w, text),
                       scaled(slider_thumb.h, text)};
  return orientation == layout::Orientation::horizontal
             ? size
             : gfx::Size{size.h, size.w};
}

gfx::Size BluecurveControlLook::switch_size(
    const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void BluecurveControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void BluecurveControlLook::do_draw_button_background(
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

void BluecurveControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags);
  if (has_area(rect)) {
    draw_drop_down(context, rect, flags);
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void BluecurveControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void BluecurveControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies inside the frame
  fill(context.canvas, rect, face_of(theme_of(context.palette), flags));
  if (popup_indicator && has_area(rect)) {
    draw_drop_down(context, rect, flags);
  }
}

void BluecurveControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, theme_of(context.palette).paper);
}

// --- Check boxes and radio buttons ---

namespace {

// The color of a mark: the accent, or a light tone of it on dark fields.
gfx::Color mark_color(const Theme& theme) {
  constexpr float light = 1.5F;
  return theme.dark ? shade(theme.chosen, light) : theme.chosen;
}

}  // namespace

void BluecurveControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  constexpr float shadow = 0.87F;
  const Theme theme = theme_of(context.palette);
  const gfx::Color inside = is_pressed(flags) ? theme.pressed : theme.field;
  draw_sunk(context.canvas, rect, theme.line, inside, shade(inside, shadow));
  if (shows_focus(flags)) {
    gfx::Rect line = rect.inset_by_copy(line_width, line_width);
    draw_lines(context.canvas, line, mark_color(theme));
  }
  if (flags.has(ControlState::partially_activated)) {
    // a bar three high, a row above the middle
    constexpr float side_part = 0.23F;
    constexpr float height_part = 0.23F;
    const float side = std::round(rect.width() * side_part) - 1;
    const float height = std::round(rect.height() * height_part);
    const float top = rect.y0 + std::floor((rect.height() - height) / 2);
    fill(context.canvas,
         gfx::Rect{rect.x0 + side, top, rect.x1 - side, top + height},
         mark_color(theme));
  } else if (flags.has(ControlState::activated)) {
    draw_check(context.canvas, rect, mark_color(theme));
  }
}

void BluecurveControlLook::draw_radio_button(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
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
  canvas.fill_ellipse(rect, {.color = theme.line});
  gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
  if (!has_area(inside)) {
    return;
  }
  if (shows_focus(flags)) {
    canvas.fill_ellipse(inside, {.color = mark_color(theme)});
    inside = inside.inset_by_copy(line_width, line_width);
    if (!has_area(inside)) {
      return;
    }
  }
  constexpr float shadow = 0.75F;
  constexpr float shadow_end = 0.45F;
  const gfx::Color field = is_pressed(flags) ? theme.pressed : theme.field;
  canvas.fill_ellipse(
      inside, slanting(inside, shade(field, shadow), field, shadow_end));
  if (is_on(flags)) {
    // a ball lit from the upper left
    constexpr float lit = 1.35F;
    constexpr float unlit = 0.55F;
    const float side = std::round(rect.width() * dot_part) + 1;
    const gfx::Rect dot = box_in(rect, {side, side});
    const gfx::Color color = mark_color(theme);
    if (has_area(dot)) {
      canvas.fill_ellipse(
          dot, slanting(dot, shade(color, lit), shade(color, unlit), 1));
    }
  }
}

// --- Text fields ---

std::optional<gfx::Color> BluecurveControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  const Theme theme = theme_of(palette);
  return flags.has(ControlState::disabled) ? theme.field_off : theme.field;
}

void BluecurveControlLook::draw_text_control_border(DrawContext& context,
                                                    gfx::Rect& rect,
                                                    const gfx::Color& /*base*/,
                                                    ControlStateFlags flags,
                                                    BorderFlags borders) const {
  const Theme theme = theme_of(context.palette);
  constexpr float shadow = 0.87F;
  if (has_area(rect)) {
    // the cursor alone shows the focus
    const gfx::Color inside =
        flags.has(ControlState::disabled) ? theme.field_off : theme.field;
    draw_sunk(context.canvas, rect, theme.soft, inside, shade(inside, shadow),
              borders);
    if (flags.has(ControlState::invalid) &&
        !flags.has(ControlState::disabled)) {
      gfx::Rect line = rect;
      draw_lines(context.canvas, line, context.palette.get(ColorRole::failure),
                 borders);
    }
  }
  rect = inset_sides(rect, field_inset, borders);
}

void BluecurveControlLook::draw_spinner_button(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // NewGUI says that a button is on while it is held
  const Theme theme = theme_of(context.palette);
  const bool held =
      (is_on(flags) || is_pressed(flags)) && !flags.has(ControlState::disabled);
  draw_raised(context.canvas, rect, theme, face_of(theme, flags), held,
              Border::left);
  gfx::Rect inside = inset_sides(rect, line_width, Border::left);
  draw_edges(context.canvas, inside, held ? theme.edge : theme.light,
             held ? theme.light : theme.edge);
  fill(context.canvas,
       gfx::Rect{rect.x0, rect.y0, rect.x0 + line_width, rect.y1}, theme.soft);
  rect.x0 += line_width;
}

std::optional<gfx::Color> BluecurveControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // NewGUI keeps the text's color, which has to be readable on it
  const Theme theme = theme_of(palette);
  constexpr float part = 0.35F;
  return mix(theme.field, theme.chosen, part);
}

// --- Sliders ---

gfx::Color BluecurveControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return theme_of(palette).trough;
}

void BluecurveControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags /*flags*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect bar = groove_of(rect, orientation);
  const Theme theme = theme_of(context.palette);
  draw_sunk(
      context.canvas, bar, theme.soft, right_fill_color,
      right_fill_color == theme.trough ? theme.trough_edge : right_fill_color);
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

void BluecurveControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    gfx::Color fill_color, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}

void BluecurveControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // a box without its corners; holding it does not change it
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const bool off = flags.has(ControlState::disabled);
  const gfx::Color hot = is_hot(flags) ? theme.hover : theme.paper;
  canvas.fill_rrect({.rect = rect, .radii = gfx::Radii::uniform(thumb_corner)},
                    {.color = theme.line});
  gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
  fill(canvas, inside, off ? theme.off : hot);
  draw_lines(canvas, inside, theme.light,
             BorderFlags(Border::left) | Border::top);
  if (shows_focus(flags)) {
    draw_dotted(canvas, inside.inset_by_copy(line_width, line_width),
                theme.line);
  }
  draw_grip(canvas, rect, theme, orientation, thumb_grips);
}

void BluecurveControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // there is one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void BluecurveControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void BluecurveControlLook::draw_slider_hash_marks(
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
      flags.has(ControlState::disabled) ? theme.trough : theme.soft;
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

void BluecurveControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // a slider's groove as high as its thumb, which takes the one half or the
  // other; on, the rest has the accent
  const Theme theme = theme_of(context.palette);
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  if (on && !disabled) {
    constexpr float line = 0.72F;
    constexpr float rim = 1.052F;
    draw_colored(context.canvas, rect, theme.chosen, shade(theme.chosen, line),
                 shade(theme.chosen, rim), chosen_end);
  } else {
    draw_sunk(context.canvas, rect, theme.soft, theme.trough,
              theme.trough_edge);
  }
  const float middle = std::floor((rect.x0 + rect.x1) / 2);
  gfx::Rect thumb = rect;
  (on ? thumb.x0 : thumb.x1) = middle;
  if (!has_area(thumb)) {
    return;
  }
  ControlStateFlags face = flags;
  face.set(ControlState::activated, false);
  draw_raised(context.canvas, thumb, theme, face_of(theme, face));
  if (shows_focus(flags)) {
    draw_dotted(context.canvas,
                thumb.inset_by_copy(control_inset - line_width,
                                    control_inset - line_width),
                theme.line);
  }
}

// --- Arrows ---

void BluecurveControlLook::draw_arrow_shape(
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
               in_menu ? base : sign_color_of(theme_of(palette), flags),
               scaled(arrow_size, context.text));
  }
}

}  // namespace bluecurvelook::details

namespace bluecurvelook {

std::shared_ptr<const ngui::look::ControlLook> create_bluecurve_look() {
  return std::make_shared<const details::BluecurveControlLook>();
}

std::expected<void, ngui::Error> register_bluecurve_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(bluecurve_look_id), create_bluecurve_look);
}

}  // namespace bluecurvelook

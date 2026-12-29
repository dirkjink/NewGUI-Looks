// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde2look/private/kde2_control_look.hpp>

#include <libkde2look/kde2_look.hpp>
#include <libkde2look/private/kde2_colors.hpp>
#include <libkde2look/private/kde2_drawing.hpp>
#include <libkde2look/private/kde2_window_decorator.hpp>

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

// The controls of the look KDE 2: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/kde2-look.md.

namespace kde2look::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons: a line of text and what lies above and below it ---
constexpr float button_room = 11;
constexpr float field_room = 7;
constexpr float button_side_inset = 4;

// --- Drop-downs: the room at the right, the middle of the arrow from there and
// the arrow ---
constexpr float drop_down_width = 18;
constexpr float drop_down_sign = 9;
constexpr float drop_down_arrow = 8;

// --- Check boxes and radio buttons ---
constexpr float mark_size = 13;

// --- Sliders ---
constexpr float slider_groove = 7;
constexpr gfx::Size slider_thumb{18, 16};
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{40, 16};

// --- The arrow of a spinner's button ---
constexpr float stepper_arrow = 7;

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

// A button within \a rect: a line around it, in it a darker one, and in that
// two light ones above and at the left. What is held or on is dark, with a
// light line below and at the right.
void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
              ControlStateFlags flags, BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  const bool chosen = flags.has(ControlState::default_button) &&
                      !flags.has(ControlState::disabled);
  gfx::Rect inside = inset_sides(rect, line_width, borders);
  fill(canvas, inside, theme.mid);
  draw_outline(canvas, rect, chosen ? line_color : theme.edge, borders);
  if (is_pressed(flags) || is_on(flags)) {
    draw_full_edge(canvas, inside, theme.mid, theme.light, borders);
    return;
  }
  inside = inset_sides(inside, line_width, borders);
  if (!has_area(inside)) {
    return;
  }
  const gfx::Rect face =
      inset_sides(inside, 2 * line_width, borders & upper_sides);
  fill(canvas, {inside.x0, inside.y0, face.x0, inside.y1}, theme.light);
  fill(canvas, {inside.x0, inside.y0, inside.x1, face.y0}, theme.light);
  if (borders.has(Border::top) && borders.has(Border::right)) {
    // the second line ends a pixel earlier
    fill(canvas,
         {inside.x1 - line_width, inside.y0 + line_width, inside.x1, face.y0},
         theme.mid);
  }
  if (is_hot(flags)) {
    fill(canvas, face, theme.midlight);
  } else {
    fill_gradient(canvas, face, theme, gradient_length(face.height()));
  }
}

// A flat button, as in a tool bar, when there is something to say.
void draw_flat_box(gfx::Canvas& canvas, const gfx::Rect& rect,
                   const Theme& theme, ControlStateFlags flags,
                   BorderFlags borders) {
  const gfx::Rect face = inset_sides(rect, field_inset, borders);
  fill_gradient(canvas, face, theme, gradient_length(face.height()));
  draw_raised_edge(canvas, rect, theme, is_pressed(flags) || is_on(flags),
                   borders);
}

// A button in \a rect.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  ControlStateFlags flags, BorderFlags borders) {
  const Theme theme = theme_of(context.palette);
  if (flags.has(ControlState::flat)) {
    draw_flat_box(context.canvas, rect, theme, flags, borders);
  } else {
    draw_box(context.canvas, rect, theme, flags, borders);
  }
}

// A button in \a rect, which on return is the area for its label.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  if (has_area(rect) && has_surface(flags)) {
    draw_surface(context, rect, flags, borders);
    if (shows_focus(flags)) {
      draw_dotted(context.canvas, inset_sides(rect, focus_inset, borders),
                  theme_of(context.palette).ink);
    }
  }
  rect = inset_sides(rect, control_inset, borders);
}

// The part of a button inside the frame draw_button() drew: NewGUI draws the
// two apart, each with its own idea of where the mouse is.
void draw_button_inside(DrawContext& context, const gfx::Rect& rect,
                        ControlStateFlags flags, BorderFlags borders) {
  if (!has_surface(flags) || !has_area(rect)) {
    return;
  }
  context.canvas.save();
  context.canvas.clip_rect(rect);
  draw_surface(context, inset_sides(rect, -control_inset, borders), flags,
               borders);
  context.canvas.restore();
}

// The box of a drop-down: the line of a button, a light line in it above and at
// the left and a darker one on the other sides. Nothing changes it.
void draw_field_box(gfx::Canvas& canvas, const gfx::Rect& rect,
                    const Theme& theme, BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect inside = inset_sides(rect, line_width, borders);
  const gfx::Rect face = inset_sides(inside, line_width, borders);
  fill_gradient(canvas, face, theme, gradient_length(face.height()));
  draw_edge(canvas, inside, theme.light, theme.mid, borders);
  if (borders.has(Border::top)) {
    // up to the right end, and at the left a pixel of the line around it
    fill(canvas, {inside.x0, inside.y0, inside.x1, face.y0}, theme.light);
    if (borders.has(Border::left)) {
      fill(canvas, {inside.x0, inside.y0, face.x0, face.y0}, theme.edge);
    }
  }
  draw_outline(canvas, rect, theme.edge, borders);
}

// The arrow of the drop-down \a rect, which stays black when it is disabled.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect) {
  const float side = scaled(drop_down_arrow, context.text);
  const float left =
      std::floor(rect.x1 - scaled(drop_down_sign, context.text) - (side / 2));
  if (left <= rect.x0) {
    return;
  }
  draw_arrow(context.canvas, {left, rect.y0, left + side, rect.y1},
             ArrowDirection::down, theme_of(context.palette).ink, side, true);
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

Kde2ControlLook::Kde2ControlLook() : base_(ngui::look::create_flat_look()) {}

LookInfo Kde2ControlLook::info() const {
  // the font is the desktop's, as in KDE
  return {.id = kde2_look_id,
          .display_name = "KDE 2",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> Kde2ControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<Kde2WindowDecorator>(text);
}

std::optional<Palette> Kde2ControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return kde2_palette(dark, accent);
}

// --- Labels ---

layout::Alignment Kde2ControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float Kde2ControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float Kde2ControlLook::default_item_spacing(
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
  const Theme theme = theme_of(palette);
  if (!flags.has(ControlState::disabled)) {
    draw(0.0F, flags, text_color);
    return;
  }
  const ControlStateFlags enabled =
      flags & ~ControlStateFlags(ControlState::disabled);
  if (has_shadow) {
    const gfx::Color light = theme.light;
    draw(line_width, enabled, &light);
  }
  draw(0.0F, enabled, &theme.pale);
}

}  // namespace

void Kde2ControlLook::draw_label(DrawContext& context, std::string_view label,
                                 gfx::Rect rect, const gfx::Color& base,
                                 ControlStateFlags flags,
                                 const gfx::Color* text_color) const {
  draw_etched(context.palette, flags, text_color, true,
              [&](float by, ControlStateFlags state, const gfx::Color* color) {
                base_->draw_label(context, label, rect.offset_by_copy(by, by),
                                  base, state, color);
              });
}

void Kde2ControlLook::draw_label(DrawContext& context, std::string_view label,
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

void Kde2ControlLook::draw_label(DrawContext& context, std::string_view label,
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

void Kde2ControlLook::draw_label(DrawContext& context, std::string_view label,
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

Insets Kde2ControlLook::frame_insets(const text::TextSystem& text,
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
    case FrameType::scroll_view:
      return even(field_inset);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets Kde2ControlLook::background_insets(const text::TextSystem& text,
                                          BackgroundType background_type,
                                          ControlStateFlags flags) const {
  Insets insets = base_->background_insets(text, background_type, flags);
  if (background_type == BackgroundType::button ||
      background_type == BackgroundType::button_with_pop_up) {
    insets.left = insets.right = scaled(button_side_inset, text);
  }
  if (background_type == BackgroundType::button_with_pop_up) {
    insets.right = scaled(drop_down_width, text);
  }
  return insets;
}

std::optional<float> Kde2ControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the chosen tab, whose last row is the page's line
  constexpr float tab_bar_room = 9;
  const float line = line_height(text);
  switch (kind) {
    case ControlKind::button:
      return line + button_room;
    case ControlKind::menu_field:
      return line + field_room;
    case ControlKind::text_control:
      return std::max(line + field_room,
                      text_view_height(text) + (2 * field_inset));
    case ControlKind::tab_bar:
      return line + tab_bar_room;
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets Kde2ControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float side = scaled(text_side_inset, text);
  return {
      .left = side, .top = field_inset, .right = side, .bottom = field_inset};
}

Insets Kde2ControlLook::mark_focus_insets(const text::TextSystem& text) const {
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

text::FontRole Kde2ControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

bool Kde2ControlLook::has_stepper() const { return true; }

std::optional<gfx::Size> Kde2ControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const gfx::Size size{scaled(slider_thumb.w, text),
                       scaled(slider_thumb.h, text)};
  return orientation == layout::Orientation::horizontal
             ? size
             : gfx::Size{size.h, size.w};
}

gfx::Size Kde2ControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void Kde2ControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void Kde2ControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags, borders);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void Kde2ControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags, borders);
  if (has_area(rect)) {
    draw_drop_down(context, inset_sides(rect, -control_inset, borders));
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void Kde2ControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  if (has_area(rect)) {
    draw_field_box(context.canvas, rect, theme_of(context.palette), borders);
    if (shows_focus(flags)) {
      // beside the line: the bar covers the rest
      draw_dotted(context.canvas, inset_sides(rect, line_width, borders),
                  theme_of(context.palette).ink);
    }
  }
  rect = inset_sides(rect, field_inset, borders);
}

void Kde2ControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags /*flags*/) const {
  // widgets::MenuField's bar, which draws this, lies inside the frame
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect field = rect.inset_by_copy(-field_inset, -field_inset);
  context.canvas.save();
  context.canvas.clip_rect(rect);
  draw_field_box(context.canvas, field, theme_of(context.palette),
                 ngui::look::all_borders);
  if (popup_indicator) {
    draw_drop_down(context, field);
  }
  context.canvas.restore();
}

void Kde2ControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, theme_of(context.palette).paper);
}

// --- Check boxes and radio buttons ---

namespace {

// The pixels of a radio button, as measured: its two dark edges, the light one
// around it, its face, and the dot of one that is on.
constexpr auto radio_rows = std::to_array<std::string_view>(
    {"....mmmmm....", "..mmdddddmm..", ".mddfffffd.l.", ".mdfffffff.l.",
     "mdfffooofff.l", "mdffoooooff.l", "mdffoooooff.l", "mdffoooooff.l",
     "mdfffooofff.l", ".mdfffffff.l.", ".m..fffff..l.", "..ll.....ll..",
     "....lllll...."});

// The mark of a check box, with the box around it
constexpr auto check_rows = std::to_array<std::string_view>(
    {".............", ".............", ".............", "...##...##...",
     "...###.###...", "....#####....", ".....###.....", "....#####....",
     "...###.###...", "...##...##...", ".............", ".............",
     "............."});

// The lines of one that is neither on nor off, and the edge around them
constexpr auto mixed_rows = std::to_array<std::string_view>(
    {".............", ".............", "..ddddddddd..", "..dfffffffd..",
     "..d#######d..", "..dfffffffd..", "..d#######d..", "..dfffffffd..",
     "..d#######d..", "..dfffffffd..", "..ddddddddd..", ".............",
     "............."});

// The dots of the focus, beside the edge
constexpr auto mark_focus = std::to_array<std::string_view>(
    {".............", ".............", "..#.#.#.#.#..", ".............",
     "..#.......#..", ".............", "..#.......#..", ".............",
     "..#.......#..", ".............", "..#.#.#.#.#..", ".............",
     "............."});

// The dots of the focus in a radio button
constexpr auto radio_focus = std::to_array<std::string_view>(
    {".............", ".............", ".............", ".....#.#.....",
     "...#.....#...", ".............", "..#.......#..", ".............",
     "...#.....#...", ".....#.#.....", ".............", ".............",
     "............."});

}  // namespace

void Kde2ControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  fill(canvas, rect, is_pressed(flags) ? theme.paper : theme.light);
  draw_sunk_edge(canvas, rect, theme, theme.edge);
  // the mark stays black when it is disabled
  if (flags.has(ControlState::activated)) {
    draw_pattern(canvas, rect, check_rows, '#', theme.ink);
  } else if (flags.has(ControlState::partially_activated)) {
    draw_pattern(canvas, rect, mixed_rows, 'd', theme.edge);
    draw_pattern(canvas, rect, mixed_rows, 'f', theme.light);
    draw_pattern(canvas, rect, mixed_rows, '#', theme.ink);
  }
  if (shows_focus(flags)) {
    draw_pattern(canvas, rect, mark_focus, '#', theme.ink);
  }
}

void Kde2ControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags) const {
  rect = mark_square(rect);
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const gfx::Color face = is_pressed(flags) ? theme.paper : theme.light;
  draw_pattern(canvas, rect, radio_rows, 'm', theme.mid);
  draw_pattern(canvas, rect, radio_rows, 'd', theme.edge);
  draw_pattern(canvas, rect, radio_rows, 'l', theme.light);
  draw_pattern(canvas, rect, radio_rows, 'f', face);
  draw_pattern(canvas, rect, radio_rows, 'o', is_on(flags) ? theme.ink : face);
  if (shows_focus(flags)) {
    draw_pattern(canvas, rect, radio_focus, '#', theme.ink);
  }
}

// --- Text fields ---

std::optional<gfx::Color> Kde2ControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  const Theme theme = theme_of(palette);
  return flags.has(ControlState::disabled) ? theme.paper : theme.field;
}

void Kde2ControlLook::draw_text_control_border(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               BorderFlags borders) const {
  if (has_area(rect)) {
    // the cursor alone shows the focus
    const Theme theme = theme_of(context.palette);
    const bool off = flags.has(ControlState::disabled);
    fill(context.canvas, rect, off ? theme.paper : theme.field);
    const gfx::Color inner = flags.has(ControlState::invalid) && !off
                                 ? context.palette.get(ColorRole::failure)
                                 : theme.edge;
    draw_sunk_edge(context.canvas, rect, theme, inner, borders);
  }
  rect = inset_sides(rect, field_inset, borders);
}

void Kde2ControlLook::draw_stepper_button(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags,
                                          ArrowDirection direction) const {
  if (!has_area(rect)) {
    return;
  }
  // a small button each; NewGUI says that it is on while it is held
  const Theme theme = theme_of(context.palette);
  draw_box(context.canvas, rect, theme, flags, ngui::look::all_borders);
  // the arrow moves with the button
  const bool held = is_on(flags) || is_pressed(flags);
  const float by = held ? line_width : 0;
  gfx::Color sign = held ? theme.light : theme.ink;
  if (flags.has(ControlState::disabled)) {
    sign = theme.mid;
  }
  draw_arrow(context.canvas, rect.offset_by_copy(by, by), direction, sign,
             scaled(stepper_arrow, context.text), false);
}

std::optional<gfx::Color> Kde2ControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // NewGUI keeps the text's color, which has to be readable on it
  const Theme theme = theme_of(palette);
  constexpr float part = 0.35F;
  return mix(theme.field, theme.chosen, part);
}

// --- Sliders ---

gfx::Color Kde2ControlLook::slider_bar_color(const Palette& palette,
                                             const gfx::Color& /*base*/) const {
  return theme_of(palette).edge;
}

void Kde2ControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags /*flags*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  const bool level = orientation == layout::Orientation::horizontal;
  const gfx::Rect bar = groove_of(rect, orientation);
  const Theme theme = theme_of(context.palette);
  const float run = level ? bar.width() : bar.height();
  // a rectangle by its distance from the ends and from the upper or left edge
  const auto part = [&](float from, float to, float upper, float lower,
                        const gfx::Color& color) {
    fill(context.canvas,
         level ? gfx::Rect{bar.x0 + from, bar.y0 + upper, bar.x1 - to,
                           std::min(bar.y0 + lower, bar.y1)}
               : gfx::Rect{bar.x0 + upper, bar.y0 + from,
                           std::min(bar.x0 + lower, bar.x1), bar.y1 - to},
         color);
  };
  // a round groove, as measured: a dark line above, a light one below, and a
  // black one within them
  part(2, 2, 0, 1, theme.edge);
  part(0, run - 1, 2, 5, theme.edge);
  part(run - 2, 1, 1, 2, theme.edge);
  part(2, 2, 6, 7, theme.light);
  part(run - 1, 0, 2, 5, theme.light);
  part(1, run - 2, 5, 6, theme.light);
  part(run - 2, 1, 5, 6, theme.light);
  part(1, 2, 1, 2, line_color);
  part(2, 2, 5, 6, line_color);
  part(1, run - 2, 2, 5, line_color);
  part(run - 2, 1, 2, 5, line_color);
  part(2, 2, 2, 5, right_fill_color);
  // the part before the thumb only when the application asked for a color
  if (left_fill_color == right_fill_color) {
    return;
  }
  const float scale =
      std::isfinite(slider_scale) ? std::clamp(slider_scale, 0.0F, 1.0F) : 0;
  const float before = (run - 4) * scale;
  if (level) {
    part(2, run - 2 - before, 2, 5, left_fill_color);
  } else {
    part(run - 2 - before, 2, 2, 5, left_fill_color);
  }
}

void Kde2ControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                      const gfx::Color& base,
                                      gfx::Color fill_color,
                                      ControlStateFlags flags,
                                      layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}

void Kde2ControlLook::draw_slider_thumb(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags,
                                        layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // neither the mouse nor holding it changes it
  const Theme theme = theme_of(context.palette);
  draw_thumb(context.canvas, rect, theme, orientation);
  if (shows_focus(flags)) {
    draw_dotted(context.canvas, rect.inset_by_copy(field_inset, field_inset),
                theme.ink);
  }
}

void Kde2ControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // there is one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void Kde2ControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void Kde2ControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = theme_of(context.palette).ink;
  // they stand beside the thumb, a pixel from it
  const float thickness =
      scaled(slider_thumb.h, context.text) + (2 * line_width);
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

void Kde2ControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                  const gfx::Color& /*base*/,
                                  ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // a field with the thumb of a slider: on, it is at the right end and the rest
  // has the accent
  const Theme theme = theme_of(context.palette);
  const bool on = flags.has(ControlState::activated);
  gfx::Color inside = on ? theme.chosen : theme.mid;
  if (flags.has(ControlState::disabled)) {
    inside = theme.paper;
  }
  fill(context.canvas, rect, inside);
  draw_sunk_edge(context.canvas, rect, theme, theme.edge);
  gfx::Rect thumb = rect.inset_by_copy(field_inset, field_inset);
  const float middle = std::floor((rect.x0 + rect.x1) / 2);
  (on ? thumb.x0 : thumb.x1) = middle;
  if (!has_area(thumb)) {
    return;
  }
  draw_thumb(context.canvas, thumb, theme, layout::Orientation::horizontal);
  if (shows_focus(flags)) {
    draw_dotted(context.canvas, thumb.inset_by_copy(field_inset, field_inset),
                theme.ink);
  }
}

// --- Arrows ---

void Kde2ControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& base,
                                       ArrowDirection direction,
                                       ControlStateFlags flags,
                                       float tint) const {
  constexpr float arrow_size = 8;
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
    const Theme theme = theme_of(palette);
    const gfx::Color plain =
        flags.has(ControlState::disabled) ? theme.mid : theme.ink;
    draw_arrow(context.canvas, rect, direction, in_menu ? base : plain,
               scaled(arrow_size, context.text), true);
  }
}

}  // namespace kde2look::details

namespace kde2look {

std::shared_ptr<const ngui::look::ControlLook> create_kde2_look() {
  return std::make_shared<const details::Kde2ControlLook>();
}

std::expected<void, ngui::Error> register_kde2_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(kde2_look_id), create_kde2_look);
}

}  // namespace kde2look

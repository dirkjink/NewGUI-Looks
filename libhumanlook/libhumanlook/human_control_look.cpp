// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libhumanlook/private/human_control_look.hpp>

#include <libhumanlook/human_look.hpp>
#include <libhumanlook/private/human_colors.hpp>
#include <libhumanlook/private/human_drawing.hpp>
#include <libhumanlook/private/human_window_decorator.hpp>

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
#include <array>
#include <cmath>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

// The controls of the look Human: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/human-look.md.

namespace humanlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons: a line of text and what lies above and below it ---
constexpr float button_room = 13;
constexpr float menu_field_room = 15;
constexpr float text_field_room = 11;
constexpr float button_side_inset = 4;

// --- Drop-downs: the line before the sign and the middle of the sign, from the
// button's edge; its two arrows ---
constexpr float drop_down_line = 22;
constexpr float drop_down_line_room = 5;
constexpr float drop_down_sign = 11;
constexpr float drop_down_arrow = 7;
constexpr float drop_down_gap = 4;

// --- Check boxes and radio buttons, with their shadow ---
constexpr float mark_size = 14;

// --- Sliders ---
constexpr float slider_groove = 5;
constexpr gfx::Size slider_thumb{31, 15};
constexpr float thumb_end = 4;
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{40, 19};

// --- Text fields ---
constexpr float text_side_inset = 5;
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
Gloss face_of(const Theme& theme, ControlStateFlags flags) {
  constexpr std::array<float, 4> rest{1.045F, 1.02F, 0.98F, 1.02F};
  constexpr std::array<float, 4> hot{1.07F, 1.04F, 1, 1.04F};
  constexpr std::array<float, 4> held{0.94F, 0.917F, 0.885F, 0.912F};
  constexpr std::array<float, 4> off{1.005F, 0.99F, 0.97F, 0.985F};
  if (flags.has(ControlState::disabled)) {
    return gloss_of(theme.paper, off);
  }
  if (is_pressed(flags) || is_on(flags)) {
    return gloss_of(theme.paper, held);
  }
  return gloss_of(theme.paper, is_hot(flags) ? hot : rest);
}

// Whether a button has the accent around it: under the mouse, and if it is the
// default one.
bool is_glowing(ControlStateFlags flags) {
  return !flags.has(ControlState::disabled) && !is_pressed(flags) &&
         !is_on(flags) &&
         flags.has_any(ControlState::hover | ControlState::default_button);
}

Relief relief_of(ControlStateFlags flags) {
  if (is_pressed(flags) || is_on(flags)) {
    return Relief::sunk;
  }
  return is_hot(flags) ? Relief::glowing : Relief::raised;
}

gfx::Color line_of(const Theme& theme, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return shade(theme.paper, factor::off_line);
  }
  return is_glowing(flags) ? shade(theme.accent, factor::accent_line)
                           : shade(theme.paper, factor::button_line);
}

// A button in \a rect, with what lies around it.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  ControlStateFlags flags, BorderFlags borders) {
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  draw_relief(canvas, theme, rect, relief_of(flags), corner_radius, borders);
  const gfx::Rect box = inset_sides(rect, margin, borders);
  gfx::Rect inside = inset_sides(box, line_width, borders);
  draw_box(canvas, box, corner_radius, glossy(inside, face_of(theme, flags)),
           {.color = line_of(theme, flags)}, borders);
  if (flags.has(ControlState::default_button) && is_glowing(flags)) {
    // two lines in the accent inside it, the outer one stronger below
    constexpr std::array<float, 4> outer{factor::glow, factor::glow, 1.05F,
                                         1.05F};
    const gfx::Rect second = inset_sides(inside, line_width, borders);
    draw_box(canvas, inside, corner_radius - line_width,
             {.color = shade(theme.accent, factor::glow)},
             glossy(inside, gloss_of(theme.accent, outer)), borders);
    fill_round(canvas, inset_sides(second, line_width, borders), line_width,
               glossy(inside, face_of(theme, flags)), borders);
    return;
  }
  // a fine shade inside: above when it is pressed, else below
  const bool down = is_pressed(flags) || is_on(flags);
  constexpr std::array<float, 3> held{0.08F, 0.05F, 0.02F};
  constexpr std::array<float, 3> rest{0.018F, 0.011F, 0.005F};
  const Border side = down ? Border::top : Border::bottom;
  if (!borders.has(side) || (!down && flags.has(ControlState::disabled))) {
    return;
  }
  for (const float each : down ? held : rest) {
    gfx::Rect row = inset_sides(inside, line_width,
                                BorderFlags(Border::left) | Border::right);
    draw_lines(canvas, row, shadow(each), side);
    inside = inset_sides(inside, line_width, side);
  }
}

// A button in \a rect, which on return is the area for its label.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  if (has_area(rect) && has_surface(flags)) {
    draw_surface(context, rect, flags, borders);
    if (shows_focus(flags)) {
      draw_dotted(context.canvas,
                  inset_sides(rect, control_inset - line_width, borders),
                  theme_of(context.palette).ink);
    }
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

// The sign of the drop-down \a rect: a line, and an arrow up above one down.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  const Theme theme = theme_of(context.palette);
  const float line = rect.x1 - scaled(drop_down_line, context.text);
  if (line <= rect.x0) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  gfx::Rect rule{line, rect.y0 + drop_down_line_room, line + (2 * line_width),
                 rect.y1 - drop_down_line_room};
  draw_etched_lines(canvas, theme, rule, Border::left);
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

HumanControlLook::HumanControlLook() : base_(ngui::look::create_flat_look()) {}

LookInfo HumanControlLook::info() const {
  // the font is the desktop's, as in GTK
  return {.id = human_look_id,
          .display_name = "Human",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> HumanControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<HumanWindowDecorator>(text);
}

std::optional<Palette> HumanControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return human_palette(dark, accent);
}

// --- Labels ---

layout::Alignment HumanControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float HumanControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float HumanControlLook::default_item_spacing(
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

void HumanControlLook::draw_label(DrawContext& context, std::string_view label,
                                  gfx::Rect rect, const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const gfx::Color* text_color) const {
  draw_etched(context.palette, flags, text_color, true,
              [&](float by, ControlStateFlags state, const gfx::Color* color) {
                base_->draw_label(context, label, rect.offset_by_copy(by, by),
                                  base, state, color);
              });
}

void HumanControlLook::draw_label(DrawContext& context, std::string_view label,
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

void HumanControlLook::draw_label(DrawContext& context, std::string_view label,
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

void HumanControlLook::draw_label(DrawContext& context, std::string_view label,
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

Insets HumanControlLook::frame_insets(const text::TextSystem& text,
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

Insets HumanControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> HumanControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the chosen tab, whose last row is the page's line
  constexpr float tab_bar_room = 8;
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

Insets HumanControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float side = scaled(text_side_inset, text);
  return {
      .left = side, .top = field_inset, .right = side, .bottom = field_inset};
}

Insets HumanControlLook::mark_focus_insets(const text::TextSystem& text) const {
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

text::FontRole HumanControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> HumanControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  // inside the line of the field
  constexpr float edge = margin + line_width;
  return Insets{.left = 0, .top = edge, .right = edge, .bottom = edge};
}

std::optional<gfx::Size> HumanControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const gfx::Size size{scaled(slider_thumb.w, text),
                       scaled(slider_thumb.h, text)};
  return orientation == layout::Orientation::horizontal
             ? size
             : gfx::Size{size.h, size.w};
}

gfx::Size HumanControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void HumanControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void HumanControlLook::do_draw_button_background(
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

void HumanControlLook::do_draw_button_with_pop_up_background(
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

void HumanControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  if (has_area(rect)) {
    // the bar covers all but the line and the margin, so that the focus shows
    // as the mouse does
    ControlStateFlags state = flags;
    state.set(ControlState::hover, shows_focus(flags));
    draw_surface(context, rect, state, borders);
  }
  rect = inset_sides(rect, menu_field_inset, borders);
}

void HumanControlLook::do_draw_menu_field_background(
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

void HumanControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, theme_of(context.palette).paper);
}

// --- Check boxes and radio buttons ---

namespace {

// The colors of a check box or radio button.
struct MarkColors {
  gfx::Color line{};
  gfx::Color from{};  // its surface at the upper left
  gfx::Color to{};    // and at the lower right
  float rim = 0;      // how much white the rim of the surface has
  bool raised = true;
  gfx::Color sign{};
};

MarkColors mark_colors_of(const Theme& theme, ControlStateFlags flags) {
  constexpr float strong_rim = 0.42F;
  if (flags.has(ControlState::disabled)) {
    return {.line = shade(theme.paper, factor::bar_line),
            .from = theme.paper,
            .to = theme.paper,
            .rim = strong_rim,
            .raised = false,
            .sign = theme.gray};
  }
  constexpr float line = 0.62F;
  if (is_pressed(flags) || is_on(flags)) {
    return {.line = shade(theme.accent, line),
            .from = shade(theme.accent, 1.42F),
            .to = shade(theme.accent, 1.03F),
            .rim = strong_rim,
            .raised = true,
            .sign = hex(0x000000)};
  }
  // under the mouse it ends in the color of the window
  constexpr float field_line = 0.4F;
  const bool hot = is_hot(flags);
  return {.line = hot ? shade(theme.accent, factor::accent_line)
                      : shade(theme.field, field_line),
          .from = shade(theme.field, 0.985F),
          .to = hot ? shade(theme.paper, 0.93F) : shade(theme.field, 0.885F),
          .rim = strong_rim,
          .raised = true,
          .sign = theme.ink};
}

// A gradient from the upper left corner of \a area to the lower right one.
gfx::Paint slanting(const gfx::Rect& area, const gfx::Color& from,
                    const gfx::Color& to) {
  return {
      .gradient = gfx::LinearGradient{
          .p0 = {area.x0, area.y0},
          .p1 = {area.x1, area.y1},
          .stops = {{{.offset = 0, .color = from}, {.offset = 1, .color = to}}},
          .count = 2}};
}

}  // namespace

void HumanControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags) const {
  rect = mark_square(rect);
  // a row for the glow, the box and a row for the shadow
  const gfx::Rect box = rect.inset_by_copy(line_width, line_width);
  if (!has_area(box)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const MarkColors colors = mark_colors_of(theme, flags);
  constexpr float radius = 1.6F;
  constexpr float below = 0.2F;
  constexpr float glow = 0.5F;
  if (is_hot(flags) && !is_pressed(flags)) {
    fill_round(canvas, rect, radius + line_width,
               {.color = shade(theme.accent, factor::glow).with_alpha(glow)});
  }
  if (colors.raised) {
    canvas.save();
    canvas.clip_out_rect(box);
    fill_round(canvas, box.offset_by_copy(line_width, line_width), radius,
               {.color = shadow(below)});
    canvas.restore();
  }
  gfx::Rect inside = box.inset_by_copy(line_width, line_width);
  draw_box(canvas, box, radius, slanting(inside, colors.from, colors.to),
           {.color = colors.line});
  draw_lines(canvas, inside, gleam(theme, colors.rim));
  if (shows_focus(flags)) {
    // GTK has the dots around the label, which NewGUI draws itself
    draw_dotted(canvas, inside, colors.sign);
  }
  if (flags.has(ControlState::partially_activated)) {
    constexpr gfx::Size bar{6, 2};
    fill(
        canvas,
        box_in(box, {scaled(bar.w, context.text), scaled(bar.h, context.text)}),
        colors.sign);
  } else if (flags.has(ControlState::activated)) {
    draw_check(canvas, rect, colors.sign);
  }
}

void HumanControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags flags) const {
  rect = mark_square(rect);
  // its shadow or its glow lies half beside it
  constexpr float half = 0.5F;
  const gfx::Rect circle = rect.inset_by_copy(half, half);
  const gfx::Rect inside = circle.inset_by_copy(line_width, line_width);
  if (!has_area(inside)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const MarkColors colors = mark_colors_of(theme, flags);
  constexpr float below = 0.15F;
  if (is_hot(flags) && !is_pressed(flags)) {
    canvas.fill_ellipse(rect.inset_by_copy(-half, -half),
                        {.color = shade(theme.accent, factor::glow)});
  } else if (colors.raised) {
    canvas.fill_ellipse(circle.offset_by_copy(line_width, line_width),
                        {.color = shadow(below)});
  }
  canvas.fill_ellipse(circle, {.color = colors.line});
  canvas.fill_ellipse(
      inside,
      slanting(inside,
               mix(colors.from, hex(0xFFFFFF), theme.dark ? 0 : colors.rim),
               mix(colors.to, hex(0xFFFFFF), theme.dark ? 0 : colors.rim)));
  if (const gfx::Rect face = inside.inset_by_copy(line_width, line_width);
      has_area(face)) {
    canvas.fill_ellipse(face, slanting(face, colors.from, colors.to));
  }
  // of the size of the font, on the circle's middle
  const auto centered = [&](float size) {
    const float room =
        std::max(0.0F, (circle.width() - scaled(size, context.text)) / 2);
    return circle.inset_by_copy(room, room);
  };
  if (shows_focus(flags)) {
    // dots on a circle this small would not look like one
    constexpr float strength = 0.6F;
    canvas.stroke_arc(inside.inset_by_copy(half, half), 0, 360,
                      {.color = colors.sign.with_alpha(strength)});
  }
  if (!is_on(flags)) {
    return;
  }
  // a dark ball lit from the upper left
  constexpr float ball = 5;
  constexpr float light = 0.37F;
  const gfx::Rect dot = centered(ball);
  if (has_area(dot)) {
    canvas.fill_ellipse(dot, {.color = colors.sign});
    const gfx::Color white = hex(0xFFFFFF);
    canvas.fill_ellipse(dot,
                        slanting(dot, white.with_alpha(theme.dark ? 0 : light),
                                 white.with_alpha(0)));
  }
}

// --- Text fields ---

std::optional<gfx::Color> HumanControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  const Theme theme = theme_of(palette);
  return flags.has(ControlState::disabled) ? theme.paper : theme.field;
}

void HumanControlLook::draw_text_control_border(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags,
                                                BorderFlags borders) const {
  if (has_area(rect)) {
    gfx::Canvas& canvas = context.canvas;
    const Theme theme = theme_of(context.palette);
    const bool off = flags.has(ControlState::disabled);
    const bool wrong = flags.has(ControlState::invalid) && !off;
    const bool focus = shows_focus(flags) && !wrong;
    gfx::Color line = shade(theme.paper, off ? factor::off_line : factor::line);
    if (wrong) {
      line = context.palette.get(ColorRole::failure);
    } else if (focus) {
      line = shade(theme.accent, factor::accent_line);
    }
    draw_relief(canvas, theme, rect, Relief::sunk, corner_radius, borders);
    const gfx::Rect box = inset_sides(rect, margin, borders);
    draw_box(canvas, box, corner_radius,
             {.color = off ? theme.paper : theme.field}, {.color = line},
             borders);
    // the glow of the focus lies inside, else a shade above and at the left
    constexpr float shade_strength = 0.1F;
    constexpr float off_strength = 0.06F;
    gfx::Rect edge = inset_sides(box, line_width, borders);
    if (focus) {
      draw_lines(canvas, edge, shade(theme.accent, factor::glow), borders);
    } else {
      draw_lines(canvas, edge, shadow(off ? off_strength : shade_strength),
                 borders & (BorderFlags(Border::left) | Border::top));
    }
  }
  rect = inset_sides(rect, field_inset, borders);
}

void HumanControlLook::draw_spinner_button(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags,
                                           BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // flat; NewGUI says that a button is on while it is held
  const Theme theme = theme_of(context.palette);
  fill(context.canvas, rect, glossy(rect, face_of(theme, flags)));
  fill(context.canvas,
       gfx::Rect{rect.x0, rect.y0, rect.x0 + line_width, rect.y1},
       shade(theme.paper, flags.has(ControlState::disabled) ? factor::off_line
                                                            : factor::line));
  rect.x0 += line_width;
}

std::optional<gfx::Color> HumanControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // NewGUI keeps the text's color, which has to be readable on it
  const Theme theme = theme_of(palette);
  constexpr float part = 0.45F;
  return is_light(theme.chosen) == is_light(theme.field)
             ? theme.chosen
             : mix(theme.field, theme.chosen, part);
}

// --- Sliders ---

gfx::Color HumanControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  constexpr float groove = 0.86F;
  return shade(theme_of(palette).paper, groove);
}

void HumanControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Rect bar = groove_of(rect, orientation);
  const gfx::Rect inside = bar.inset_by_copy(line_width, line_width);
  const Theme theme = theme_of(context.palette);
  const bool off = flags.has(ControlState::disabled);
  const bool level = orientation == layout::Orientation::horizontal;
  // darker above, or at the left; a sunken line around it
  const auto lit = [&](const gfx::Color& color, float from, float to) {
    return gradient(inside, shade(color, from), shade(color, to),
                    level ? layout::Orientation::horizontal
                          : layout::Orientation::vertical);
  };
  constexpr float above = 0.04F;
  constexpr float below = 0.5F;
  fill(canvas, bar.offset_by_copy(0, -line_width), shadow(above));
  fill(canvas, bar.offset_by_copy(0, line_width), gleam(theme, below));
  const gfx::Color line = shade(theme.paper, factor::line);
  fill(canvas, bar, off ? shade(theme.paper, factor::off_line) : line);
  fill(canvas, inside, lit(right_fill_color, 0.975F, 1.025F));
  if (off) {
    return;
  }
  // the part before the thumb has the accent, or the application's color
  const gfx::Color color =
      left_fill_color == right_fill_color ? theme.accent : left_fill_color;
  const float scale =
      std::isfinite(slider_scale) ? std::clamp(slider_scale, 0.0F, 1.0F) : 0;
  gfx::Rect before = bar;
  if (level) {
    before.x1 = before.x0 + std::round(before.width() * scale);
  } else {
    before.y0 = before.y1 - std::round(before.height() * scale);
  }
  if (!has_area(before)) {
    return;
  }
  fill(canvas, before, shade(color, factor::accent_line));
  fill(canvas, before.inset_by_copy(line_width, line_width),
       lit(color, 1.11F, 1.34F));
}

void HumanControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                       const gfx::Color& base,
                                       gfx::Color fill_color,
                                       ControlStateFlags flags,
                                       layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}

void HumanControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // a row above and two below are the shadow's and the margin
  const Theme theme = theme_of(context.palette);
  constexpr float radius = 3;
  draw_relief(context.canvas, theme, rect, Relief::raised, radius);
  draw_thumb(context.canvas, theme, rect.inset_by_copy(margin, margin), flags,
             orientation, radius, thumb_end);
  if (shows_focus(flags)) {
    // GTK has the dots around the whole slider, which NewGUI does not hand over
    const gfx::Rect dots = rect.inset_by_copy(margin + (2 * line_width),
                                              margin + (2 * line_width));
    draw_dotted(context.canvas, dots, theme.ink);
  }
}

void HumanControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // there is one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void HumanControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void HumanControlLook::draw_slider_hash_marks(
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
      shade(theme.paper, flags.has(ControlState::disabled) ? factor::off_line
                                                           : factor::line);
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

void HumanControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                   const gfx::Color& /*base*/,
                                   ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // a field with a button in it: on, the button is at the right end and the
  // rest has the accent
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  const bool lit = on && !disabled;
  draw_relief(canvas, theme, rect, Relief::sunk);
  const gfx::Rect groove = rect.inset_by_copy(margin, margin);
  const gfx::Rect inside = groove.inset_by_copy(line_width, line_width);
  gfx::Color line = shade(theme.paper, factor::line);
  if (disabled) {
    line = shade(theme.paper, factor::off_line);
  } else if (lit) {
    line = shade(theme.accent, factor::accent_line);
  }
  constexpr std::array<float, 4> filled{1.54F, 1.32F, 1.04F, 1.16F};
  constexpr std::array<float, 4> empty{0.79F, 0.82F, 0.82F, 0.85F};
  draw_box(canvas, groove, corner_radius,
           glossy(inside, lit ? gloss_of(theme.accent, filled)
                              : gloss_of(theme.paper, empty)),
           {.color = line});
  const float middle = std::floor((groove.x0 + groove.x1) / 2);
  gfx::Rect thumb = groove;
  (on ? thumb.x0 : thumb.x1) = middle;
  const gfx::Rect face = thumb.inset_by_copy(line_width, line_width);
  if (!has_area(face)) {
    return;
  }
  ControlStateFlags state = flags;
  state.set(ControlState::activated, false);
  state.set(ControlState::clicked, false);
  draw_box(canvas, thumb, corner_radius, glossy(face, face_of(theme, state)),
           {.color = line_of(theme, state)});
  if (shows_focus(flags)) {
    draw_dotted(canvas, thumb.inset_by_copy(3 * line_width, 3 * line_width),
                theme.ink);
  }
}

// --- Arrows ---

void HumanControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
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

}  // namespace humanlook::details

namespace humanlook {

std::shared_ptr<const ngui::look::ControlLook> create_human_look() {
  return std::make_shared<const details::HumanControlLook>();
}

std::expected<void, ngui::Error> register_human_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(human_look_id), create_human_look);
}

}  // namespace humanlook

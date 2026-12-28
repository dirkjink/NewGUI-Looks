// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmotiflook/private/motif_control_look.hpp>

#include <libmotiflook/motif_look.hpp>
#include <libmotiflook/private/motif_colors.hpp>
#include <libmotiflook/private/motif_drawing.hpp>
#include <libmotiflook/private/motif_window_decorator.hpp>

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

// The controls of the look Motif: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/motif-look.md.

namespace motiflook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 28;
constexpr float menu_field_size = 30;
constexpr float button_side_inset = 6;
// A default button has a sunken edge around its own, this far outside it
constexpr float default_distance = 2;

// The sign of a drop-down: a raised bar, this far from the button's edge
constexpr gfx::Size drop_down_bar{16, 6};
constexpr float drop_down_inset = 8;
constexpr float drop_down_room = 28;

// --- Check boxes and radio buttons, in a square with the focus' line ---
constexpr float mark_size = 22;
constexpr float check_size = 16;
constexpr float radio_size = 20;

// --- Sliders ---
constexpr gfx::Size slider_thumb{30, 15};
constexpr float slider_groove = 15;
constexpr float tick_length = 4;

// --- Switches: a slider's groove and a short thumb, since Motif has none ---
constexpr gfx::Size switch_area{42, 17};

// --- Text fields ---
constexpr float field_size = 34;
constexpr float text_side_inset = 7;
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

bool is_sunken(ControlStateFlags flags) {
  return is_on(flags) || (flags.has(ControlState::clicked) &&
                          !flags.has(ControlState::disabled));
}

// Whether a button shows its surface: a flat one only when there is something
// to say.
bool has_surface(ControlStateFlags flags) {
  return !flags.has(ControlState::flat) || is_sunken(flags) ||
         (flags.has(ControlState::hover) && !flags.has(ControlState::disabled));
}

// The color of a button's label.
gfx::Color label_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? panel_shades(palette).dark
             : palette.get(ColorRole::control_text);
}

// The line of the focus around a control, in the room \a rect has for it.
void draw_focus(DrawContext& context, gfx::Rect rect, ControlStateFlags flags,
                BorderFlags borders = ngui::look::all_borders) {
  if (shows_focus(flags)) {
    draw_lines(context.canvas, rect, accent_of(context.palette), borders);
  }
}

// What lies between a button's edge and its label.
float frame_inset(ControlStateFlags flags) {
  return flags.has(ControlState::default_button)
             ? control_inset + default_distance
             : control_inset;
}

gfx::Color button_fill(const Shades& shades, ControlStateFlags flags) {
  return is_sunken(flags) ? shades.select : shades.surface;
}

// A button in \a rect, which on return is the area inside its edge.
void draw_button(DrawContext& context, gfx::Rect& rect, const Shades& shades,
                 ControlStateFlags flags, BorderFlags borders) {
  gfx::Rect body = inset_sides(rect, focus_room, borders);
  if (has_area(rect) && has_area(body)) {
    draw_focus(context, rect, flags, borders);
    if (has_surface(flags)) {
      gfx::Canvas& canvas = context.canvas;
      if (flags.has(ControlState::default_button)) {
        draw_surface(canvas, body, shades, Relief::sunken, shades.surface,
                     borders);
        body = inset_sides(body, default_distance - line_width, borders);
      }
      draw_surface(canvas, body, shades,
                   is_sunken(flags) ? Relief::sunken : Relief::raised,
                   button_fill(shades, flags), borders);
    }
  }
  rect = inset_sides(rect, frame_inset(flags), borders);
}

// The surface inside the edge draw_button() drew: NewGUI draws the two apart.
void draw_button_inside(DrawContext& context, const gfx::Rect& rect,
                        const Shades& shades, ControlStateFlags flags) {
  if (has_surface(flags)) {
    fill(context.canvas, rect, button_fill(shades, flags));
  }
}

// The sign of a drop-down, whose surface inside its edge is \a rect.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    const Shades& shades) {
  const float end = rect.x1 - scaled(drop_down_inset, context.text);
  const float width = scaled(drop_down_bar.w, context.text);
  if (end - width < rect.x0) {
    return;
  }
  gfx::Rect bar = box_in({end - width, rect.y0, end, rect.y1},
                         {width, scaled(drop_down_bar.h, context.text)});
  draw_edge(context.canvas, bar, shades, Relief::raised);
}

// The surface of a check box or radio button: pressed it shows what a click
// will make of it, as in Motif.
bool shows_on(ControlStateFlags flags) {
  const bool pressed =
      flags.has(ControlState::clicked) && !flags.has(ControlState::disabled);
  return is_on(flags) != pressed;
}

// The square of a check box or radio button in \a rect, with its focus.
gfx::Rect begin_mark(DrawContext& context, const gfx::Rect& rect,
                     ControlStateFlags flags) {
  const float side = std::min(rect.width(), rect.height());
  const gfx::Rect square = box_in(rect, {side, side});
  if (has_area(square)) {
    draw_focus(context, square, flags);
  }
  return square;
}

// The groove of a slider in \a bar.
void draw_slider_groove(DrawContext& context, gfx::Rect bar,
                        const gfx::Color& color) {
  if (has_area(bar)) {
    draw_surface(context.canvas, bar, panel_shades(context.palette),
                 Relief::sunken, color);
  }
}

}  // namespace

MotifControlLook::MotifControlLook() : base_(ngui::look::create_flat_look()) {}

LookInfo MotifControlLook::info() const {
  // Motif takes the font of the desktop's settings.
  return {.id = motif_look_id,
          .display_name = "Motif",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> MotifControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<MotifWindowDecorator>(text);
}

std::optional<Palette> MotifControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return motif_palette(dark, accent);
}

// --- Labels ---

layout::Alignment MotifControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float MotifControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float MotifControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// How the base look draws a label: disabled in Motif's gray instead of the
// base's own.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags given,
             const gfx::Color* text_color)
      : flags(given) {
    if (given.has(ControlState::disabled)) {
      color = label_color(palette, given);
      flags = given & ~ControlStateFlags(ControlState::disabled);
    } else if (text_color != nullptr) {
      color = *text_color;
    }
  }

  [[nodiscard]] const gfx::Color* text_color() const {
    return color.has_value() ? &*color : nullptr;
  }

  ControlStateFlags flags;
  std::optional<gfx::Color> color;
};

}  // namespace

void MotifControlLook::draw_label(DrawContext& context, std::string_view label,
                                  gfx::Rect rect, const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void MotifControlLook::draw_label(DrawContext& context, std::string_view label,
                                  gfx::Rect rect, const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const layout::Alignment& alignment,
                                  const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void MotifControlLook::draw_label(DrawContext& context, std::string_view label,
                                  const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const gfx::Point& where,
                                  const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void MotifControlLook::draw_label(DrawContext& context, std::string_view label,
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

Insets MotifControlLook::frame_insets(const text::TextSystem& text,
                                      FrameType frame_type,
                                      ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
      return even(frame_inset(flags));
    case FrameType::menu_field:
    case FrameType::group:
    case FrameType::text_control:
      return even(control_inset);
    case FrameType::scroll_view:
      return even(line_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets MotifControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> MotifControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs and the two lines of light of the page below
  constexpr float tab_bar_height = 44;
  switch (kind) {
    case ControlKind::button:
      return scaled(button_size, text);
    case ControlKind::menu_field:
      return scaled(menu_field_size, text);
    case ControlKind::text_control:
      // the line never lies on the border
      return std::max(scaled(field_size, text),
                      text_view_height(text) + (2 * control_inset));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets MotifControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room = std::max(
      control_inset, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets MotifControlLook::mark_focus_insets(const text::TextSystem& text) const {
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

text::FontRole MotifControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> MotifControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{.left = 0,
                .top = control_inset,
                .right = control_inset,
                .bottom = control_inset};
}

std::optional<gfx::Size> MotifControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const float along = scaled(slider_thumb.w, text);
  const float across = scaled(slider_thumb.h, text);
  return orientation == layout::Orientation::horizontal
             ? gfx::Size{along, across}
             : gfx::Size{across, along};
}

gfx::Size MotifControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void MotifControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, panel_shades(context.palette), flags, borders);
}

void MotifControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, panel_shades(context.palette), flags);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void MotifControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, panel_shades(context.palette), flags);
  if (has_area(rect)) {
    draw_drop_down(context, rect, panel_shades(context.palette));
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void MotifControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, menu_shades(context.palette), flags, borders);
}

void MotifControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies just inside the edge. Its
  // text has the color of the menus', so that it has their surface.
  draw_button_inside(context, rect, menu_shades(context.palette), flags);
  if (popup_indicator && has_area(rect)) {
    draw_drop_down(context, rect, menu_shades(context.palette));
  }
}

void MotifControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  draw_button_inside(context, rect, menu_shades(context.palette), flags);
}

// --- Check boxes and radio buttons ---

void MotifControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags) const {
  rect = begin_mark(context, rect, flags);
  const float side = std::round(rect.width() * check_size / mark_size);
  const gfx::Rect box = box_in(rect, {side, side});
  if (!has_area(rect) || !has_area(box)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  const Shades shades = panel_shades(palette);
  const gfx::Color sign = palette.get(ColorRole::control_mark);
  gfx::Rect inside = box;
  if (flags.has(ControlState::partially_activated)) {
    // Motif draws every other pixel of a box that is on, which looks like the
    // mean of the two
    constexpr float every_other = 0.5F;
    const gfx::Color below =
        over(shades.select.with_alpha(every_other), shades.surface);
    const gfx::Color line = over(sign.with_alpha(every_other), below);
    fill(canvas, box, below);
    draw_lines(canvas, inside, line);
    draw_check(canvas, box, line);
    return;
  }
  const bool on = shows_on(flags);
  draw_surface(canvas, inside, shades, on ? Relief::sunken : Relief::raised,
               on ? shades.select : shades.surface);
  if (on) {
    draw_check(canvas, box, sign);
  }
}

void MotifControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags flags) const {
  rect = begin_mark(context, rect, flags);
  const float side = std::round(rect.width() * radio_size / mark_size);
  const gfx::Rect disk = box_in(rect, {side, side});
  if (!has_area(rect) || !has_area(disk)) {
    return;
  }
  const Shades shades = panel_shades(context.palette);
  const bool on = shows_on(flags);
  // the edge: one color at the upper left, the other one at the lower right
  const gfx::Color first = on ? shades.dark : shades.light;
  const gfx::Color second = on ? shades.light : shades.dark;
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_ellipse(disk, {.gradient = gfx::LinearGradient{
                                 .p0 = {disk.x0, disk.y0},
                                 .p1 = {disk.x1, disk.y1},
                                 .stops = {{{.offset = 0, .color = first},
                                            {.offset = 0.5F, .color = first},
                                            {.offset = 0.5F, .color = second},
                                            {.offset = 1, .color = second}}},
                                 .count = 4}});
  if (const gfx::Rect inside = disk.inset_by_copy(line_width, line_width);
      has_area(inside)) {
    canvas.fill_ellipse(
        inside, {.color = on ? accent_of(context.palette) : shades.surface});
  }
}

// --- Text fields ---

std::optional<gfx::Color> MotifControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags /*flags*/) const {
  return palette.get(ColorRole::document_background);
}

void MotifControlLook::draw_text_control_border(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags,
                                                BorderFlags borders) const {
  gfx::Rect body = inset_sides(rect, focus_room, borders);
  if (has_area(rect) && has_area(body)) {
    gfx::Canvas& canvas = context.canvas;
    const Palette& palette = context.palette;
    if (flags.has(ControlState::invalid) &&
        !flags.has(ControlState::disabled)) {
      gfx::Rect line = rect;
      draw_lines(canvas, line, palette.get(ColorRole::failure), borders);
    } else {
      draw_focus(context, rect, flags, borders);
    }
    const Shades shades = field_shades(palette);
    draw_surface(canvas, body, shades, Relief::sunken, shades.surface, borders);
  }
  rect = inset_sides(rect, control_inset, borders);
}

void MotifControlLook::draw_spinner_button(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags,
                                           BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // The arrows stand beside the field, on the window. NewGUI has them inside
  // its edge, where the field ends with a line of light.
  const Palette& palette = context.palette;
  const Shades shades = panel_shades(palette);
  gfx::Canvas& canvas = context.canvas;
  fill(canvas, rect, button_fill(shades, flags));
  fill(canvas, {rect.x0, rect.y0, rect.x0 + line_width, rect.y1},
       field_shades(palette).light);
  rect.x0 += line_width;
}

std::optional<gfx::Color> MotifControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // Motif exchanges the colors of the field and its text; NewGUI keeps the
  // text's, which stands out on the dark shade
  return field_shades(palette).dark;
}

// --- Sliders ---

gfx::Color MotifControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return panel_shades(palette).select;
}

void MotifControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags /*flags*/, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_groove, orientation);
  if (!has_area(bar)) {
    return;
  }
  draw_slider_groove(context, bar, right_fill_color);
  // Motif fills no part of it: only when the application asked for a color
  if (left_fill_color == right_fill_color) {
    return;
  }
  const float scale =
      std::isfinite(slider_scale) ? std::clamp(slider_scale, 0.0F, 1.0F) : 0;
  gfx::Rect before = bar;
  if (orientation == layout::Orientation::horizontal) {
    before.x1 = bar.x0 + (bar.width() * scale);
  } else {
    before.y0 = bar.y1 - (bar.height() * scale);
  }
  if (!has_area(before)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  canvas.save();
  canvas.clip_rect(before);
  draw_slider_groove(context, bar, left_fill_color);
  canvas.restore();
}

void MotifControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                       const gfx::Color& /*base*/,
                                       gfx::Color fill_color,
                                       ControlStateFlags /*flags*/,
                                       layout::Orientation orientation) const {
  draw_slider_groove(context, band_of(rect, slider_groove, orientation),
                     fill_color);
}

void MotifControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  gfx::Rect body = rect.inset_by_copy(focus_room, focus_room);
  if (!has_area(rect) || !has_area(body)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  draw_focus(context, rect, flags);
  const Shades shades = panel_shades(context.palette);
  draw_surface(canvas, body, shades, Relief::raised, shades.surface);
  // the line in its middle: the edges of two halves
  if (orientation == layout::Orientation::horizontal) {
    const float x = std::floor((rect.x0 + rect.x1) / 2);
    fill(canvas, {x - line_width, body.y0, x, body.y1}, shades.dark);
    fill(canvas, {x, body.y0, x + line_width, body.y1}, shades.light);
  } else {
    const float y = std::floor((rect.y0 + rect.y1) / 2);
    fill(canvas, {body.x0, y - line_width, body.x1, y}, shades.dark);
    fill(canvas, {body.x0, y, body.x1, y + line_width}, shades.light);
  }
}

void MotifControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // Motif has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void MotifControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void MotifControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = panel_shades(context.palette).dark;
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
    draw_row(horizontal ? rect.y0 : rect.x0);
  }
  if (has(HashMarkLocation::bottom_or_right)) {
    draw_row((horizontal ? rect.y1 : rect.x1) - tick_length);
  }
}

// --- Switches ---

void MotifControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                   const gfx::Color& /*base*/,
                                   ControlStateFlags flags) const {
  gfx::Rect groove = rect.inset_by_copy(focus_room, focus_room);
  if (!has_area(rect) || !has_area(groove)) {
    return;
  }
  draw_focus(context, rect, flags);
  const Shades shades = panel_shades(context.palette);
  const bool on = flags.has(ControlState::activated);
  // on it has the color of a radio button that is on
  draw_surface(context.canvas, groove, shades, Relief::sunken,
               on ? accent_of(context.palette) : shades.select);
  const float middle = std::floor((groove.x0 + groove.x1) / 2);
  gfx::Rect thumb = groove;
  (on ? thumb.x0 : thumb.x1) = middle;
  if (has_area(thumb)) {
    draw_surface(context.canvas, thumb, shades, Relief::raised, shades.surface);
  }
}

// --- Arrows ---

void MotifControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& base,
                                        ArrowDirection direction,
                                        ControlStateFlags flags,
                                        float /*tint*/) const {
  // Edges alone, as on spinners and on the items of submenus, whose color the
  // caller does not tell: a menu's item gives that of its text.
  constexpr float arrow_size = 13;
  const Palette& palette = context.palette;
  const bool in_menu = base == palette.get(ColorRole::menu_item_text) ||
                       base == palette.get(ColorRole::menu_selected_item_text);
  if (has_area(rect)) {
    draw_edged_arrow(context.canvas, rect, direction,
                     in_menu ? menu_shades(palette) : panel_shades(palette),
                     is_sunken(flags) ? Relief::sunken : Relief::raised,
                     scaled(arrow_size, context.text));
  }
}

}  // namespace motiflook::details

namespace motiflook {

std::shared_ptr<const ngui::look::ControlLook> create_motif_look() {
  return std::make_shared<const details::MotifControlLook>();
}

std::expected<void, ngui::Error> register_motif_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(motif_look_id), create_motif_look);
}

}  // namespace motiflook

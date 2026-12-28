// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libriscoslook/private/risc_os_control_look.hpp>

#include <libriscoslook/private/risc_os_colors.hpp>
#include <libriscoslook/private/risc_os_drawing.hpp>
#include <libriscoslook/private/risc_os_window_decorator.hpp>
#include <libriscoslook/risc_os_look.hpp>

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

// The controls of the look RISC OS: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors:
// docs/risc-os-look.md.

namespace riscoslook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 26;
constexpr float button_side_inset = 10;
// the default button lies this far inside a frame of its own: a line and two
// of cream
constexpr float default_ring = 3;
// the button beside a drop-down's value, and the room between the two
constexpr float menu_button_size = 22;
constexpr float menu_button_gap = 3;
constexpr gfx::Size menu_sign{16, 15};
constexpr float sign_line = 0.65F;

// --- Check boxes and radio buttons ---
constexpr float mark_size = 22;
constexpr float radio_disk = 18;
constexpr float radio_ball = 10;

// --- Sliders: a bar in a frame, without a thumb ---
constexpr float slider_bar = 8;
constexpr float slider_margin = 4;
constexpr float slider_thumb = 2;
constexpr float tick_length = 4;
// how far NewGUI lets the marks reach out from the bar
constexpr float tick_reach = 6;

// --- Switches: a slider with a button in it, since RISC OS has none ---
constexpr gfx::Size switch_area{40, 20};

// --- Text fields ---
constexpr float field_size = 26;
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

bool is_sunken(ControlStateFlags flags) {
  return is_on(flags) || is_pressed(flags);
}

// Whether a button has an edge: a flat one only when there is something to say.
bool has_edge(ControlStateFlags flags) {
  return !flags.has(ControlState::flat) || is_sunken(flags) ||
         (flags.has(ControlState::hover) && !flags.has(ControlState::disabled));
}

// The colors a control is drawn with.
Shades control_shades(const Palette& palette, ControlStateFlags flags) {
  const Shades shades = panel_shades(palette);
  return flags.has(ControlState::disabled) ? faded(shades) : shades;
}

// The width of a button's edge, with the frame of the default button.
float button_frame(ControlStateFlags flags) {
  // the frame takes a line of the edge: such a button is not always higher
  return flags.has(ControlState::default_button) ? default_ring + line_width
                                                 : edge_width;
}

// A button in \a rect, which on return is the area inside its edge.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  if (has_area(rect) && has_edge(flags)) {
    const Shades shades = control_shades(context.palette, flags);
    gfx::Rect inside = rect;
    if (flags.has(ControlState::default_button)) {
      draw_edge(context.canvas, inside, shades, Edge::sunken, borders, 1);
      fill(context.canvas, inside, context.palette.get(ColorRole::window_tab));
      inside = inset_sides(rect, default_ring, borders);
    }
    const bool sunken = is_sunken(flags);
    fill(context.canvas, inside, sunken ? shades.groove : shades.surface);
    draw_edge(context.canvas, inside, shades,
              sunken ? Edge::sunken : Edge::raised, borders,
              flags.has(ControlState::default_button) ? 1 : 2);
  }
  rect = inset_sides(rect, button_frame(flags), borders);
}

// The button beside the value of a drop-down that takes up \a rect.
gfx::Rect menu_button_in(const gfx::Rect& rect, const text::TextSystem& text) {
  const float side = std::min(
      {scaled(menu_button_size, text), rect.width() / 2, rect.height()});
  const float top = rect.y0 + std::floor((rect.height() - side) / 2);
  return {rect.x1 - side, top, rect.x1, top + side};
}

// The sign for a menu in \a rect: a menu with a title, and a triangle that
// points to it.
void draw_menu_sign(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  const Shades shades = control_shades(context.palette, flags);
  const gfx::Rect box = box_in(rect, {scaled(menu_sign.w, context.text),
                                      scaled(menu_sign.h, context.text)});
  if (!has_area(rect) || !has_area(box)) {
    return;
  }
  const float unit = box.width() / menu_sign.w;
  const float left = box.x0 + std::round(4 * unit);
  gfx::Rect menu{left, box.y0, box.x1, box.y1};
  const gfx::Color line = flags.has(ControlState::disabled)
                              ? shades.disabled
                              : sign_gray(shades, sign_line);
  fill(context.canvas, menu, context.palette.get(ColorRole::menu_background));
  draw_lines(context.canvas, menu, line);
  const float title = std::min(menu.y0 + std::round(3 * unit), menu.y1);
  fill(context.canvas, {menu.x0, menu.y0, menu.x1, title}, shades.dark);
  fill(context.canvas,
       {menu.x0, title, menu.x1, std::min(title + line_width, menu.y1)}, line);
  draw_arrow(context.canvas, {box.x0, box.y0, left, box.y1},
             ArrowDirection::right, shades.dark, 3);
}

// The square of a check box or radio button in \a rect.
gfx::Rect begin_mark(const gfx::Rect& rect) {
  const float side = std::min(rect.width(), rect.height());
  return box_in(rect, {side, side});
}

// A square in the middle of that of begin_mark(), which is \a size in RISC OS.
gfx::Rect part_of_mark(const gfx::Rect& square, float size) {
  const float side = std::round(square.width() * size / mark_size);
  return box_in(square, {side, side});
}

// The sign in them.
gfx::Color mark_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? panel_shades(palette).disabled
             : palette.get(ColorRole::control_mark);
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

// The color that fills sliders and switches.
gfx::Color filling(const Palette& palette, ControlStateFlags flags) {
  const gfx::Color color = palette.get(ColorRole::status_bar);
  constexpr float half = 0.5F;
  return flags.has(ControlState::disabled)
             ? over(color.with_alpha(half),
                    palette.get(ColorRole::panel_background))
             : color;
}

}  // namespace

RiscOsControlLook::RiscOsControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo RiscOsControlLook::info() const {
  // Homerton, the font of RISC OS, belongs to it: the desktop's.
  return {.id = risc_os_look_id,
          .display_name = "RISC OS",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> RiscOsControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<RiscOsWindowDecorator>(text);
}

std::optional<Palette> RiscOsControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return risc_os_palette(dark, accent);
}

// --- Labels ---

layout::Alignment RiscOsControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float RiscOsControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float RiscOsControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// The flags and the color to draw a label with. NewGUI would draw a disabled
// one in a tone of its own; RISC OS has a gray for it.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags state,
             const gfx::Color* text_color)
      : flags(state & ~ControlStateFlags(ControlState::disabled)) {
    if (state.has(ControlState::disabled)) {
      own = panel_shades(palette).disabled;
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

void RiscOsControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::Rect rect, const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, style.color());
}

void RiscOsControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::Rect rect, const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const layout::Alignment& alignment,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.color());
}

void RiscOsControlLook::draw_label(DrawContext& context, std::string_view label,
                                   const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const gfx::Point& where,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where, style.color());
}

void RiscOsControlLook::draw_label(DrawContext& context, std::string_view label,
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

Insets RiscOsControlLook::frame_insets(const text::TextSystem& text,
                                       FrameType frame_type,
                                       ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
      return even(button_frame(flags));
    case FrameType::group:
      return even(2 * edge_width);
    case FrameType::menu_field:
    case FrameType::text_control:
    case FrameType::scroll_view:
      return even(edge_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets RiscOsControlLook::background_insets(const text::TextSystem& text,
                                            BackgroundType background_type,
                                            ControlStateFlags flags) const {
  Insets insets = base_->background_insets(text, background_type, flags);
  if (background_type == BackgroundType::button ||
      background_type == BackgroundType::button_with_pop_up) {
    insets.left = insets.right = scaled(button_side_inset, text);
  }
  if (background_type == BackgroundType::button_with_pop_up) {
    insets.right = scaled(menu_button_size, text);
  }
  return insets;
}

std::optional<float> RiscOsControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs, the page's edge and a gap between them
  constexpr float tab_bar_height = 32;
  switch (kind) {
    case ControlKind::button:
      return scaled(button_size, text);
    case ControlKind::menu_field:
    case ControlKind::text_control:
      // the line never lies on the border; both are equally high, as they stand
      // side by side
      return std::max(scaled(field_size, text),
                      text_view_height(text) + (2 * edge_width));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets RiscOsControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(edge_width, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets RiscOsControlLook::mark_focus_insets(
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

text::FontRole RiscOsControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> RiscOsControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{.left = 0, .top = 0, .right = 0, .bottom = 0};
}

std::optional<gfx::Size> RiscOsControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  // nothing is drawn there, but it gives the frame its room
  const float across = scaled(slider_bar, text) +
                       (2 * (scaled(slider_margin, text) + edge_width));
  return orientation == layout::Orientation::horizontal
             ? gfx::Size{slider_thumb, across}
             : gfx::Size{across, slider_thumb};
}

gfx::Size RiscOsControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void RiscOsControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void RiscOsControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_focus(context, rect, flags);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void RiscOsControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/,
    layout::Orientation /*orientation*/) const {
  draw_focus(context, rect, flags);
  const float room = scaled(menu_button_size, context.text);
  draw_menu_sign(context,
                 {std::max(rect.x0, rect.x1 - room), rect.y0, rect.x1, rect.y1},
                 flags);
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void RiscOsControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // the value in a sunken box, the button with the menu beside it
  if (has_area(rect)) {
    const Shades shades = control_shades(context.palette, flags);
    gfx::Rect button = menu_button_in(rect, context.text);
    gfx::Rect value = rect;
    value.x1 =
        std::max(rect.x0, button.x0 - scaled(menu_button_gap, context.text));
    fill(context.canvas, rect, panel_shades(context.palette).surface);
    draw_surface(context.canvas, value, shades, Edge::sunken, shades.surface,
                 borders);
    draw_focus(context, value, flags);
    const bool sunken = is_sunken(flags);
    draw_surface(context.canvas, button, shades,
                 sunken ? Edge::sunken : Edge::raised,
                 sunken ? shades.sunken : shades.surface, borders);
  }
  rect = inset_sides(rect, edge_width, borders);
}

void RiscOsControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies inside the frame
  if (has_area(rect) && popup_indicator) {
    draw_menu_sign(context,
                   menu_button_in(rect.inset_by_copy(-edge_width, -edge_width),
                                  context.text),
                   flags);
  }
}

void RiscOsControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, panel_shades(context.palette).surface);
}

// --- Check boxes and radio buttons ---

void RiscOsControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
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
  const Shades shades = control_shades(context.palette, flags);
  const bool sunken = is_sunken(flags);
  gfx::Rect inside = rect;
  draw_surface(canvas, inside, shades, sunken ? Edge::sunken : Edge::raised,
               sunken ? shades.sunken : shades.surface);
  const gfx::Color color = mark_color(context.palette, flags);
  if (flags.has(ControlState::partially_activated)) {
    // RISC OS has no such state
    constexpr float length = 10;
    constexpr float thickness = 3;
    const float unit = rect.width() / mark_size;
    fill(
        canvas,
        box_in(rect, {std::round(length * unit), std::round(thickness * unit)}),
        color);
  } else if (flags.has(ControlState::activated)) {
    draw_check(canvas, rect, color);
  }
  draw_focus(context, inside, flags);
}

void RiscOsControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  rect = begin_mark(rect);
  const gfx::Rect disk = part_of_mark(rect, radio_disk);
  if (!has_area(disk)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = control_shades(context.palette, flags);
  const bool sunken = is_sunken(flags);
  draw_round(canvas, disk, shades, sunken ? Edge::sunken : Edge::raised,
             sunken ? shades.sunken : shades.surface);
  if (is_on(flags)) {
    // a green ball
    const bool disabled = flags.has(ControlState::disabled);
    const auto shown = [&](const gfx::Color& color) {
      constexpr float half = 0.5F;
      return disabled ? over(color.with_alpha(half), shades.surface) : color;
    };
    const gfx::Rect outside = part_of_mark(rect, radio_ball);
    const gfx::Rect middle = outside.inset_by_copy(line_width, line_width);
    if (has_area(outside)) {
      canvas.fill_ellipse(outside, {.color = shown(ball_edge)});
    }
    if (has_area(middle)) {
      canvas.fill_ellipse(middle, {.color = shown(ball)});
    }
  }
  draw_focus(context, rect, flags);
}

// --- Text fields ---

std::optional<gfx::Color> RiscOsControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags /*flags*/) const {
  return palette.get(ColorRole::document_background);
}

void RiscOsControlLook::draw_text_control_border(DrawContext& context,
                                                 gfx::Rect& rect,
                                                 const gfx::Color& base,
                                                 ControlStateFlags flags,
                                                 BorderFlags borders) const {
  if (!has_area(rect)) {
    rect = inset_sides(rect, edge_width, borders);
    return;
  }
  const Palette& palette = context.palette;
  fill(context.canvas, rect,
       text_control_background(palette, base, flags)
           .value_or(palette.get(ColorRole::document_background)));
  // a black line, a second one with the focus
  const bool disabled = flags.has(ControlState::disabled);
  const bool invalid = flags.has(ControlState::invalid) && !disabled;
  gfx::Color color = palette.get(ColorRole::control_border);
  if (disabled) {
    color = panel_shades(palette).disabled;
  } else if (invalid) {
    color = palette.get(ColorRole::failure);
  }
  gfx::Rect lines = rect;
  draw_lines(context.canvas, lines, color, borders);
  if (invalid || shows_focus(flags)) {
    draw_lines(context.canvas, lines, color, borders);
  }
  rect = inset_sides(rect, edge_width, borders);
}

void RiscOsControlLook::draw_spinner_button(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags,
                                            BorderFlags /*borders*/) const {
  // NewGUI's spinner says "activated" for the button the mouse holds
  if (has_area(rect)) {
    const Shades shades = control_shades(context.palette, flags);
    const bool held = is_sunken(flags) && !flags.has(ControlState::disabled);
    fill(context.canvas, rect, held ? shades.sunken : shades.surface);
    draw_edge(context.canvas, rect, shades, held ? Edge::sunken : Edge::raised,
              ngui::look::all_borders, 1);
  }
}

std::optional<gfx::Color> RiscOsControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // RISC OS exchanges black and white; NewGUI keeps the text's
  // color, which stands out on a light tone of it
  constexpr float tone = 0.25F;
  const gfx::Color text = palette.get(ColorRole::document_text);
  return over(text.with_alpha(tone),
              palette.get(ColorRole::document_background));
}

// --- Sliders ---

gfx::Color RiscOsControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return palette.get(ColorRole::panel_background);
}

void RiscOsControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect.inset_by_copy(-edge_width, -edge_width),
                                scaled(slider_bar, context.text), orientation);
  // from end to end of the given bar, as the value is
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const gfx::Rect shaft = horizontal
                              ? gfx::Rect{rect.x0, bar.y0, rect.x1, bar.y1}
                              : gfx::Rect{bar.x0, rect.y0, bar.x1, rect.y1};
  if (!has_area(rect) || !has_area(shaft)) {
    return;
  }
  const Palette& palette = context.palette;
  // the color slider_bar_color() gave stands for the look's own
  const bool own_color =
      right_fill_color == palette.get(ColorRole::panel_background);
  draw_trough(context.canvas, shaft, control_shades(palette, flags),
              own_color ? palette.get(ColorRole::document_background)
                        : right_fill_color,
              scaled(slider_margin, context.text));
  fill(context.canvas, filled_part(shaft, slider_scale, orientation),
       left_fill_color == right_fill_color ? filling(palette, flags)
                                           : left_fill_color);
  // around the bar, where RISC OS has the line of a field
  draw_focus(context, shaft.inset_by_copy(-line_width, -line_width), flags);
}

void RiscOsControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                        const gfx::Color& base,
                                        gfx::Color fill_color,
                                        ControlStateFlags flags,
                                        layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}

void RiscOsControlLook::draw_slider_thumb(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // the end of the filled part is what one drags
}

void RiscOsControlLook::draw_slider_triangle(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {}

void RiscOsControlLook::draw_slider_triangle(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    const gfx::Color& /*fill*/, ControlStateFlags /*flags*/,
    layout::Orientation /*orientation*/) const {}

void RiscOsControlLook::draw_slider_hash_marks(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    std::int32_t count, HashMarkLocation location, ControlStateFlags /*flags*/,
    layout::Orientation orientation) const {
  // \a rect is the bar with tick_reach on either side
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const float start = horizontal ? rect.x0 : rect.y0;
  const float length = (horizontal ? rect.width() : rect.height()) - edge_width;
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
  const Shades shades = panel_shades(context.palette);
  // they stand on the frame around the bar
  const float around = scaled(slider_margin, context.text) + edge_width;
  const auto draw_row = [&](float across) {
    for (std::int32_t i = 0; i < marks; i++) {
      const float along = std::round(start + (static_cast<float>(i) * step));
      // raised: a light line and a dark one
      if (horizontal) {
        fill(context.canvas,
             {along, across, along + line_width, across + tick_length},
             shades.light);
        fill(context.canvas,
             {along + line_width, across, along + edge_width,
              across + tick_length},
             shades.dark);
      } else {
        fill(context.canvas,
             {across, along, across + tick_length, along + line_width},
             shades.light);
        fill(context.canvas,
             {across, along + line_width, across + tick_length,
              along + edge_width},
             shades.dark);
      }
    }
  };
  const auto has = [location](HashMarkLocation wanted) {
    return (static_cast<std::uint32_t>(location) &
            static_cast<std::uint32_t>(wanted)) != 0;
  };
  if (has(HashMarkLocation::top_or_left)) {
    draw_row((horizontal ? rect.y0 : rect.x0) + tick_reach - around -
             tick_length);
  }
  if (has(HashMarkLocation::bottom_or_right)) {
    draw_row((horizontal ? rect.y1 : rect.x1) - tick_reach + around);
  }
}

// --- Switches ---

void RiscOsControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Shades shades = control_shades(context.palette, flags);
  const bool on = flags.has(ControlState::activated);
  gfx::Canvas& canvas = context.canvas;
  gfx::Rect inside = rect;
  draw_surface(canvas, inside, shades, Edge::sunken,
               on ? filling(context.palette, flags)
                  : context.palette.get(ColorRole::document_background));
  gfx::Rect knob = inside;
  if (on) {
    knob.x0 = std::max(inside.x0, inside.x1 - (rect.width() / 2));
  } else {
    knob.x1 = std::min(inside.x1, inside.x0 + (rect.width() / 2));
  }
  if (!has_area(knob)) {
    return;
  }
  const bool pressed = is_pressed(flags);
  draw_surface(canvas, knob, shades, pressed ? Edge::sunken : Edge::raised,
               pressed ? shades.groove : shades.surface);
  draw_focus(context, knob, flags);
}

// --- Arrows ---

void RiscOsControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ArrowDirection direction,
                                         ControlStateFlags flags,
                                         float /*tint*/) const {
  // the gray triangle of an item with a submenu
  constexpr float depth = 6;
  if (!has_area(rect)) {
    return;
  }
  const Shades shades = panel_shades(context.palette);
  const gfx::Color color =
      flags.has(ControlState::disabled) ? shades.disabled : sign_gray(shades);
  // a small button leaves less room than the triangle takes
  const float size = scaled(2 * depth, context.text);
  const float missing = std::max(
      0.0F, std::ceil((size - std::min(rect.width(), rect.height())) / 2));
  draw_arrow(context.canvas, rect.inset_by_copy(-missing, -missing), direction,
             color, scaled(depth, context.text));
}

}  // namespace riscoslook::details

namespace riscoslook {

std::shared_ptr<const ngui::look::ControlLook> create_risc_os_look() {
  return std::make_shared<const details::RiscOsControlLook>();
}

std::expected<void, ngui::Error> register_risc_os_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(risc_os_look_id), create_risc_os_look);
}

}  // namespace riscoslook

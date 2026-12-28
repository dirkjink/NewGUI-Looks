// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libworkbenchlook/private/workbench_control_look.hpp>

#include <libworkbenchlook/private/workbench_colors.hpp>
#include <libworkbenchlook/private/workbench_drawing.hpp>
#include <libworkbenchlook/private/workbench_window_decorator.hpp>
#include <libworkbenchlook/workbench_look.hpp>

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

// The controls of the look Workbench: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors:
// docs/workbench-look.md.

namespace workbenchlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 20;
constexpr float button_side_inset = 8;
// the end of a drop-down with its sign: two triangles behind a carved line
constexpr float menu_sign_width = 19;
constexpr float menu_sign_depth = 4;
constexpr float menu_sign_gap = 2;

// --- Check boxes and radio buttons ---
constexpr float mark_size = 17;
constexpr float radio_spot = 11;

// --- Sliders ---
constexpr float slider_size = 14;
// the thumb with the edge and the pixel beside it at both ends
constexpr float slider_thumb = 13;
constexpr float tick_length = 4;

// --- Switches: a short slider, since Workbench has none ---
constexpr gfx::Size switch_area{30, 14};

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

// The width of a button's edge; the default button has two.
float button_frame(ControlStateFlags flags) {
  return flags.has(ControlState::default_button) ? ridge_width : edge_width;
}

// A button in \a rect, which on return is the area inside its edge.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  if (has_area(rect) && has_edge(flags)) {
    const Shades shades = control_shades(context.palette, flags);
    gfx::Rect inside = rect;
    const bool sunken = is_sunken(flags);
    draw_surface(context.canvas, inside, shades,
                 sunken ? Edge::sunken : Edge::raised,
                 sunken ? shades.pressed : shades.surface, borders);
    if (flags.has(ControlState::default_button)) {
      draw_edge(context.canvas, inside, shades,
                sunken ? Edge::raised : Edge::sunken, borders);
    }
  }
  rect = inset_sides(rect, button_frame(flags), borders);
}

// The color of a sign.
gfx::Color mark_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? panel_shades(palette).disabled
             : palette.get(ColorRole::control_mark);
}

// The sign for a menu at the right end of \a rect: a carved line, and a
// triangle that points up above one that points down.
void draw_menu_sign(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  gfx::Rect area{
      std::max(rect.x0, rect.x1 - scaled(menu_sign_width, context.text)),
      rect.y0 + line_width, rect.x1, rect.y1 - line_width};
  if (!has_area(rect) || !has_area(area)) {
    return;
  }
  const Shades shades = control_shades(context.palette, flags);
  draw_lines(context.canvas, area, shades.dark, Border::left);
  draw_lines(context.canvas, area, shades.light, Border::left);
  const gfx::Color color = mark_color(context.palette, flags);
  const float depth = scaled(menu_sign_depth, context.text);
  const float gap = scaled(menu_sign_gap, context.text);
  const gfx::Rect both = box_in(area, {area.width(), (2 * depth) + gap});
  draw_arrow(context.canvas, {both.x0, both.y0, both.x1, both.y0 + depth},
             ArrowDirection::up, color, depth);
  draw_arrow(context.canvas, {both.x0, both.y1 - depth, both.x1, both.y1},
             ArrowDirection::down, color, depth);
}

// The square of a check box or radio button in \a rect.
gfx::Rect begin_mark(const gfx::Rect& rect) {
  const float side = std::min(rect.width(), rect.height());
  return box_in(rect, {side, side});
}

// A square in the middle of that of begin_mark(), which is \a size in
// Workbench.
gfx::Rect part_of_mark(const gfx::Rect& square, float size) {
  const float side = std::round(square.width() * size / mark_size);
  return box_in(square, {side, side});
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

// The color that fills switches and the spot of a radio button.
gfx::Color filling(const Palette& palette, ControlStateFlags flags) {
  const gfx::Color color = palette.get(ColorRole::status_bar);
  constexpr float part = 0.25F;
  return flags.has(ControlState::disabled)
             ? over(panel_shades(palette).dark.with_alpha(part),
                    over(color, palette.get(ColorRole::panel_background)))
             : color;
}

// The color of a thumb.
gfx::Color thumb_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? control_shades(palette, flags).light
             : palette.get(ColorRole::scroll_bar_thumb);
}

}  // namespace

WorkbenchControlLook::WorkbenchControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo WorkbenchControlLook::info() const {
  // topaz, the font of Workbench, belongs to it: the desktop's.
  return {.id = workbench_look_id,
          .display_name = "Workbench",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> WorkbenchControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<WorkbenchWindowDecorator>(text);
}

std::optional<Palette> WorkbenchControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return workbench_palette(dark, accent);
}

// --- Labels ---

layout::Alignment WorkbenchControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float WorkbenchControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float WorkbenchControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// The flags and the color to draw a label with. NewGUI would draw a disabled
// one in a tone of its own; Workbench draws every fourth pixel over it.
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

void WorkbenchControlLook::draw_label(DrawContext& context,
                                      std::string_view label, gfx::Rect rect,
                                      const gfx::Color& base,
                                      ControlStateFlags flags,
                                      const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, style.color());
}

void WorkbenchControlLook::draw_label(DrawContext& context,
                                      std::string_view label, gfx::Rect rect,
                                      const gfx::Color& base,
                                      ControlStateFlags flags,
                                      const layout::Alignment& alignment,
                                      const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.color());
}

void WorkbenchControlLook::draw_label(DrawContext& context,
                                      std::string_view label,
                                      const gfx::Color& base,
                                      ControlStateFlags flags,
                                      const gfx::Point& where,
                                      const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where, style.color());
}

void WorkbenchControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.color());
}

// --- Sizes ---

Insets WorkbenchControlLook::frame_insets(const text::TextSystem& text,
                                          FrameType frame_type,
                                          ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
      return even(button_frame(flags));
    case FrameType::group:
    case FrameType::text_control:
      return even(ridge_width);
    case FrameType::menu_field:
    case FrameType::scroll_view:
      return even(edge_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets WorkbenchControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> WorkbenchControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs, the page's edge and a gap between them
  constexpr float tab_bar_height = 23;
  switch (kind) {
    case ControlKind::button:
      return scaled(button_size, text);
    case ControlKind::menu_field:
    case ControlKind::text_control:
      // the line never lies on the border; both are equally high, as they stand
      // side by side
      return std::max(scaled(field_size, text),
                      text_view_height(text) + (2 * ridge_width));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets WorkbenchControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(ridge_width, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets WorkbenchControlLook::mark_focus_insets(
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

text::FontRole WorkbenchControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> WorkbenchControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{.left = 0, .top = 0, .right = 0, .bottom = 0};
}

std::optional<gfx::Size> WorkbenchControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  // NewGUI gives the ends of the bar the room for it
  const float across = scaled(slider_size, text);
  const float along = scaled(slider_thumb, text);
  return orientation == layout::Orientation::horizontal
             ? gfx::Size{along, across}
             : gfx::Size{across, along};
}

gfx::Size WorkbenchControlLook::switch_size(
    const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void WorkbenchControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void WorkbenchControlLook::do_draw_button_background(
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

void WorkbenchControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/,
    layout::Orientation /*orientation*/) const {
  draw_focus(context, rect, flags);
  draw_menu_sign(context, rect, flags);
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void WorkbenchControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // a button that shows its value
  if (has_area(rect)) {
    const Shades shades = control_shades(context.palette, flags);
    const bool sunken = is_sunken(flags);
    gfx::Rect inside = rect;
    draw_surface(context.canvas, inside, shades,
                 sunken ? Edge::sunken : Edge::raised,
                 sunken ? shades.pressed : shades.surface, borders);
    draw_focus(context, inside, flags);
  }
  rect = inset_sides(rect, edge_width, borders);
}

void WorkbenchControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies inside the frame
  if (has_area(rect) && popup_indicator) {
    draw_menu_sign(context, rect, flags);
  }
}

void WorkbenchControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, panel_shades(context.palette).surface);
}

// --- Check boxes and radio buttons ---

void WorkbenchControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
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
  const bool pressed = is_pressed(flags);
  gfx::Rect inside = rect;
  draw_surface(canvas, inside, shades, pressed ? Edge::sunken : Edge::raised,
               pressed ? shades.pressed : shades.surface);
  const gfx::Color color = mark_color(context.palette, flags);
  if (flags.has(ControlState::partially_activated)) {
    // Workbench has no such state
    constexpr float length = 9;
    constexpr float thickness = 2;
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

void WorkbenchControlLook::draw_radio_button(DrawContext& context,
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
  const Shades shades = control_shades(context.palette, flags);
  draw_round(context.canvas, rect, shades,
             is_sunken(flags) ? Edge::sunken : Edge::raised, shades.surface);
  if (const gfx::Rect spot = part_of_mark(rect, radio_spot);
      is_on(flags) && has_area(spot)) {
    constexpr float roundness = 0.25F;
    context.canvas.fill_rrect(
        {.rect = spot,
         .radii = gfx::Radii::uniform(std::round(spot.width() * roundness))},
        {.color = filling(context.palette, flags)});
  }
  draw_focus(context, rect, flags);
}

// --- Text fields ---

std::optional<gfx::Color> WorkbenchControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags /*flags*/) const {
  return palette.get(ColorRole::document_background);
}

void WorkbenchControlLook::draw_text_control_border(DrawContext& context,
                                                    gfx::Rect& rect,
                                                    const gfx::Color& base,
                                                    ControlStateFlags flags,
                                                    BorderFlags borders) const {
  if (!has_area(rect)) {
    rect = inset_sides(rect, ridge_width, borders);
    return;
  }
  const Palette& palette = context.palette;
  fill(context.canvas, rect,
       text_control_background(palette, base, flags)
           .value_or(palette.get(ColorRole::document_background)));
  const bool disabled = flags.has(ControlState::disabled);
  const bool invalid = flags.has(ControlState::invalid) && !disabled;
  gfx::Rect inside = rect;
  if (!invalid && !shows_focus(flags)) {
    draw_ridge(context.canvas, inside, control_shades(palette, flags), borders);
  } else {
    // the inner edge becomes a line
    draw_edge(context.canvas, inside, panel_shades(palette), Edge::raised,
              borders);
    draw_lines(context.canvas, inside,
               palette.get(invalid ? ColorRole::failure
                                   : ColorRole::keyboard_navigation),
               borders);
  }
  rect = inset_sides(rect, ridge_width, borders);
}

void WorkbenchControlLook::draw_spinner_button(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               BorderFlags /*borders*/) const {
  // NewGUI's spinner says "activated" for the button the mouse holds
  if (has_area(rect)) {
    const Shades shades = control_shades(context.palette, flags);
    const bool held = is_sunken(flags) && !flags.has(ControlState::disabled);
    fill(context.canvas, rect, held ? shades.pressed : shades.surface);
    draw_edge(context.canvas, rect, shades, held ? Edge::sunken : Edge::raised);
  }
}

std::optional<gfx::Color> WorkbenchControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // the color of the text cursor; not the accent, since NewGUI keeps the
  // text's color
  return panel_shades(palette).pressed;
}

// --- Sliders ---

gfx::Color WorkbenchControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return palette.get(ColorRole::panel_background);
}

void WorkbenchControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // The middle of the thumb goes from the bar's second pixel to its last but
  // one: the frame begins where the thumb does at one end and ends where it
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
  const Shades shades = control_shades(context.palette, flags);
  // the color slider_bar_color() gave stands for the look's own
  const bool own_color =
      right_fill_color == context.palette.get(ColorRole::panel_background);
  draw_trough(context.canvas, trough, shades,
              own_color ? shades.trough : right_fill_color);
  if (left_fill_color != right_fill_color) {
    fill(context.canvas, filled_part(trough, slider_scale, orientation),
         left_fill_color);
  }
}

void WorkbenchControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    gfx::Color fill_color, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_bar(context, rect, base, fill_color, fill_color, 0, flags,
                  orientation);
}

void WorkbenchControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  const gfx::Rect thumb = rect.inset_by_copy(ridge_width, ridge_width);
  if (!has_area(thumb)) {
    return;
  }
  draw_thumb(context.canvas, thumb, thumb_color(context.palette, flags));
  if (shows_focus(flags)) {
    // black on white, in the dark on gray too
    gfx::Rect line = thumb;
    draw_lines(context.canvas, line, panel_shades(context.palette).dark);
  }
}

void WorkbenchControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // Workbench has one form of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void WorkbenchControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void WorkbenchControlLook::draw_slider_hash_marks(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    std::int32_t count, HashMarkLocation location, ControlStateFlags /*flags*/,
    layout::Orientation orientation) const {
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const float start = horizontal ? rect.x0 : rect.y0;
  const float length =
      (horizontal ? rect.width() : rect.height()) - (2 * line_width);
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
  // they stand on the frame
  const float middle =
      horizontal ? (rect.y0 + rect.y1) / 2 : (rect.x0 + rect.x1) / 2;
  const float frame_size = scaled(slider_size, context.text);
  const float side = std::round(middle - (frame_size / 2));
  const auto draw_row = [&](float across) {
    for (std::int32_t i = 0; i < marks; i++) {
      const float along = std::round(start + (static_cast<float>(i) * step));
      // raised: a light line and a dark one
      if (horizontal) {
        fill(context.canvas,
             {along, across, along + line_width, across + tick_length},
             shades.light);
        fill(context.canvas,
             {along + line_width, across, along + (2 * line_width),
              across + tick_length},
             shades.dark);
      } else {
        fill(context.canvas,
             {across, along, across + tick_length, along + line_width},
             shades.light);
        fill(context.canvas,
             {across, along + line_width, across + tick_length,
              along + (2 * line_width)},
             shades.dark);
      }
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

void WorkbenchControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Shades shades = control_shades(context.palette, flags);
  const bool on = flags.has(ControlState::activated);
  gfx::Rect inside = rect;
  draw_trough(context.canvas, inside, shades,
              on ? filling(context.palette, flags) : shades.trough);
  gfx::Rect knob = inside;
  if (on) {
    knob.x0 = std::max(inside.x0, inside.x1 - (rect.width() / 2));
  } else {
    knob.x1 = std::min(inside.x1, inside.x0 + (rect.width() / 2));
  }
  if (!has_area(knob)) {
    return;
  }
  draw_thumb(context.canvas, knob, thumb_color(context.palette, flags));
  if (shows_focus(flags)) {
    draw_lines(context.canvas, knob, shades.dark);
  }
}

// --- Arrows ---

void WorkbenchControlLook::draw_arrow_shape(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ArrowDirection direction, ControlStateFlags flags, float /*tint*/) const {
  // the triangle of a drop-down
  constexpr float depth = 4;
  if (!has_area(rect)) {
    return;
  }
  // a menu's item gives the color of its text, which is another one when it is
  // selected
  gfx::Color color = mark_color(context.palette, flags);
  if (!flags.has(ControlState::disabled) &&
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

}  // namespace workbenchlook::details

namespace workbenchlook {

std::shared_ptr<const ngui::look::ControlLook> create_workbench_look() {
  return std::make_shared<const details::WorkbenchControlLook>();
}

std::expected<void, ngui::Error> register_workbench_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(workbench_look_id), create_workbench_look);
}

}  // namespace workbenchlook

// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libopenlooklook/private/open_look_control_look.hpp>

#include <libopenlooklook/open_look_look.hpp>
#include <libopenlooklook/private/open_look_colors.hpp>
#include <libopenlooklook/private/open_look_drawing.hpp>
#include <libopenlooklook/private/open_look_window_decorator.hpp>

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

// The controls of the look OPEN LOOK: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors:
// docs/open-look-look.md.

namespace openlooklook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons: a line around round ends ---
constexpr float button_size = 22;
constexpr float button_frame = 3;
constexpr float button_side_inset = 8;
// the second line of the default button lies this far inside the first
constexpr float default_ring = 2;
// the triangle of a button with a menu, and the room it takes at the right
constexpr float arrow_half = 3;
constexpr float button_arrow_room = 18;

// --- Check boxes and radio buttons, in a square the check mark reaches into
constexpr float mark_size = 17;
constexpr float mark_shape = 13;
constexpr float radio_dot = 5;

// --- Sliders ---
constexpr gfx::Size slider_thumb{10, 14};
constexpr float slider_shaft = 5;
constexpr float tick_length = 6;

// --- Switches: a gauge with a button in it, since OPEN LOOK has none ---
constexpr gfx::Size switch_area{32, 15};

// --- Text fields: a line below the text ---
constexpr float field_size = 22;
constexpr float text_side_inset = 3;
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

// The color of an arrow on a control.
gfx::Color sign_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? panel_shades(palette).disabled
             : palette.get(ColorRole::control_text);
}

// The colors a control is drawn with.
Shades control_shades(const Palette& palette, ControlStateFlags flags) {
  const Shades shades = panel_shades(palette);
  return flags.has(ControlState::disabled) ? faded(shades) : shades;
}

// A button in \a rect, which on return is the area inside its edge.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  if (has_area(rect) && has_edge(flags)) {
    const Shades shades = control_shades(context.palette, flags);
    const bool sunken = is_sunken(flags);
    const gfx::Color color = sunken ? shades.groove : shades.surface;
    draw_capsule(context.canvas, rect, shades,
                 sunken ? Edge::sunken : Edge::raised, color, borders);
    if (flags.has(ControlState::default_button)) {
      // a dark line around, as if carved
      Shades line = shades;
      line.light = line.dark;
      draw_capsule(context.canvas, inset_sides(rect, default_ring, borders),
                   line, Edge::sunken, color, borders);
    }
  }
  rect = inset_sides(rect, button_frame, borders);
}

// The focus of the button whose frame draw_button() drew around \a rect; the
// surface is there already.
void draw_button_focus(DrawContext& context, const gfx::Rect& rect,
                       ControlStateFlags flags) {
  draw_focus(context, {rect.x0, rect.y0, rect.x1, rect.y1 + button_frame},
             flags);
}

// The square of a check box or radio button in \a rect.
gfx::Rect begin_mark(const gfx::Rect& rect) {
  const float side = std::min(rect.width(), rect.height());
  return box_in(rect, {side, side});
}

// The box or disk in the square of begin_mark().
gfx::Rect mark_in(const gfx::Rect& square) {
  const float side = std::round(square.width() * mark_shape / mark_size);
  return box_in(square, {side, side});
}

// The sign in them.
gfx::Color mark_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? panel_shades(palette).disabled
             : palette.get(ColorRole::control_mark);
}

// The groove of a slider in \a rect, sunken and with round ends.
void draw_groove(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const Shades& shades, const gfx::Color& color) {
  draw_capsule(canvas, rect, shades, Edge::sunken, color);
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

OpenLookControlLook::OpenLookControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo OpenLookControlLook::info() const {
  // OPEN LOOK's own font, Lucida, may not be passed on: the desktop's.
  return {.id = open_look_look_id,
          .display_name = "OPEN LOOK",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> OpenLookControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<OpenLookWindowDecorator>(text);
}

std::optional<Palette> OpenLookControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return open_look_palette(dark, accent);
}

// --- Labels ---

layout::Alignment OpenLookControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float OpenLookControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float OpenLookControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// The flags and the color to draw a label with. NewGUI would draw a disabled
// one in a tone of its own; OPEN LOOK leaves out every other pixel of it.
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

void OpenLookControlLook::draw_label(DrawContext& context,
                                     std::string_view label, gfx::Rect rect,
                                     const gfx::Color& base,
                                     ControlStateFlags flags,
                                     const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, style.color());
}

void OpenLookControlLook::draw_label(DrawContext& context,
                                     std::string_view label, gfx::Rect rect,
                                     const gfx::Color& base,
                                     ControlStateFlags flags,
                                     const layout::Alignment& alignment,
                                     const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.color());
}

void OpenLookControlLook::draw_label(DrawContext& context,
                                     std::string_view label,
                                     const gfx::Color& base,
                                     ControlStateFlags flags,
                                     const gfx::Point& where,
                                     const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where, style.color());
}

void OpenLookControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.color());
}

// --- Sizes ---

Insets OpenLookControlLook::frame_insets(const text::TextSystem& text,
                                         FrameType frame_type,
                                         ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
    case FrameType::menu_field:
      return even(button_frame);
    case FrameType::group:
    case FrameType::text_control:
    case FrameType::scroll_view:
      return even(edge_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets OpenLookControlLook::background_insets(const text::TextSystem& text,
                                              BackgroundType background_type,
                                              ControlStateFlags flags) const {
  Insets insets = base_->background_insets(text, background_type, flags);
  if (background_type == BackgroundType::button ||
      background_type == BackgroundType::button_with_pop_up) {
    insets.left = insets.right = scaled(button_side_inset, text);
  }
  if (background_type == BackgroundType::button_with_pop_up) {
    insets.right = scaled(button_arrow_room, text);
  }
  return insets;
}

std::optional<float> OpenLookControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs, the page's edge and a gap between them
  constexpr float tab_bar_height = 28;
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

Insets OpenLookControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(edge_width, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets OpenLookControlLook::mark_focus_insets(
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

text::FontRole OpenLookControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> OpenLookControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  // above the line of the field
  return Insets{
      .left = 0, .top = edge_width, .right = 0, .bottom = edge_width + 1};
}

std::optional<gfx::Size> OpenLookControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const float along = scaled(slider_thumb.w, text);
  const float across = scaled(slider_thumb.h, text);
  return orientation == layout::Orientation::horizontal
             ? gfx::Size{along, across}
             : gfx::Size{across, along};
}

gfx::Size OpenLookControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void OpenLookControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void OpenLookControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button_focus(context, rect, flags);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void OpenLookControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/,
    layout::Orientation /*orientation*/) const {
  draw_button_focus(context, rect, flags);
  const float room = scaled(button_arrow_room, context.text);
  draw_carved_arrow(context.canvas, {rect.x1 - room, rect.y0, rect.x1, rect.y1},
                    ArrowDirection::down,
                    control_shades(context.palette, flags),
                    scaled(arrow_half, context.text));
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void OpenLookControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // a button with a menu
  draw_button(context, rect, flags, borders);
}

void OpenLookControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies inside the frame
  if (!has_area(rect)) {
    return;
  }
  if (popup_indicator) {
    const float room = scaled(button_arrow_room, context.text);
    draw_carved_arrow(
        context.canvas,
        {std::max(rect.x0, rect.x1 - room), rect.y0, rect.x1, rect.y1},
        ArrowDirection::down, control_shades(context.palette, flags),
        scaled(arrow_half, context.text));
  }
  draw_focus(context, rect, flags);
}

void OpenLookControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, panel_shades(context.palette).surface);
}

// --- Check boxes and radio buttons ---

void OpenLookControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  rect = begin_mark(rect);
  const gfx::Rect box = mark_in(rect);
  if (!has_area(box)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = control_shades(context.palette, flags);
  gfx::Rect inside = box;
  draw_surface(canvas, inside, shades,
               is_pressed(flags) ? Edge::sunken : Edge::raised,
               is_pressed(flags) ? shades.groove : shades.surface);
  const gfx::Color color = mark_color(context.palette, flags);
  if (flags.has(ControlState::partially_activated)) {
    // OPEN LOOK has no such state
    constexpr float thickness = 3;
    fill(canvas,
         box_in(box, {box.width() - (2 * thickness),
                      scaled(thickness, context.text)}),
         color);
  } else if (flags.has(ControlState::activated)) {
    draw_check(canvas, box, color);
  }
  draw_focus(context, rect, flags);
}

void OpenLookControlLook::draw_radio_button(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  rect = begin_mark(rect);
  const gfx::Rect disk = mark_in(rect);
  if (!has_area(disk)) {
    return;
  }
  // a round button that stays pressed, like the choices of OPEN LOOK
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = control_shades(context.palette, flags);
  const bool sunken = is_sunken(flags);
  draw_capsule(canvas, disk, shades, sunken ? Edge::sunken : Edge::raised,
               sunken ? shades.groove : shades.surface);
  if (is_on(flags)) {
    const float dot = std::round(disk.width() * radio_dot / mark_shape);
    if (const gfx::Rect middle = box_in(disk, {dot, dot}); has_area(middle)) {
      canvas.fill_ellipse(middle,
                          {.color = mark_color(context.palette, flags)});
    }
  }
  draw_focus(context, rect, flags);
}

// --- Text fields ---

std::optional<gfx::Color> OpenLookControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags /*flags*/) const {
  return palette.get(ColorRole::document_background);
}

void OpenLookControlLook::draw_text_control_border(DrawContext& context,
                                                   gfx::Rect& rect,
                                                   const gfx::Color& base,
                                                   ControlStateFlags flags,
                                                   BorderFlags borders) const {
  if (!has_area(rect)) {
    rect = inset_sides(rect, edge_width, borders);
    return;
  }
  const Palette& palette = context.palette;
  const Shades shades = control_shades(palette, flags);
  fill(context.canvas, rect,
       text_control_background(palette, base, flags)
           .value_or(palette.get(ColorRole::document_background)));
  // no box, only a line below: light above dark
  if (borders.has(Border::bottom)) {
    gfx::Color upper = shades.light;
    gfx::Color lower = shades.dark;
    if (flags.has(ControlState::invalid) &&
        !flags.has(ControlState::disabled)) {
      upper = lower = palette.get(ColorRole::failure);
    } else if (shows_focus(flags)) {
      upper = lower = palette.get(ColorRole::keyboard_navigation);
    }
    const float middle = rect.y1 - line_width;
    fill(context.canvas, {rect.x0, middle - line_width, rect.x1, middle},
         upper);
    fill(context.canvas, {rect.x0, middle, rect.x1, rect.y1}, lower);
  }
  rect = inset_sides(rect, edge_width, borders);
}

void OpenLookControlLook::draw_spinner_button(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags,
                                              BorderFlags /*borders*/) const {
  // NewGUI's spinner says "activated" for the button the mouse holds
  if (has_area(rect)) {
    const Shades shades = control_shades(context.palette, flags);
    const bool held = is_sunken(flags) && !flags.has(ControlState::disabled);
    draw_surface(context.canvas, rect, shades,
                 held ? Edge::sunken : Edge::raised,
                 held ? shades.groove : shades.surface);
  }
}

std::optional<gfx::Color> OpenLookControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // OPEN LOOK exchanges black and the window's color; NewGUI keeps the text's
  // color, which stands out on a light tone of it
  constexpr float tone = 0.25F;
  const gfx::Color text = palette.get(ColorRole::document_text);
  return over(text.with_alpha(tone),
              palette.get(ColorRole::document_background));
}

// --- Sliders ---

gfx::Color OpenLookControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return palette.get(ColorRole::panel_background);
}

void OpenLookControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_shaft, orientation);
  if (!has_area(bar)) {
    return;
  }
  const Palette& palette = context.palette;
  const Shades shades = control_shades(palette, flags);
  // the color slider_bar_color() gave stands for the look's own
  const bool own_groove =
      right_fill_color == palette.get(ColorRole::panel_background);
  draw_groove(context.canvas, bar, shades,
              own_groove ? shades.groove : right_fill_color);
  const gfx::Color color = left_fill_color == right_fill_color
                               ? filling(palette, flags)
                               : left_fill_color;
  draw_filling(context.canvas, filled_part(bar, slider_scale, orientation),
               color, shades.groove, orientation);
}

void OpenLookControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color fill_color, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_groove(context.canvas, band_of(rect, slider_shaft, orientation),
              control_shades(context.palette, flags), fill_color);
}

void OpenLookControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  draw_box(context.canvas, rect, control_shades(context.palette, flags),
           is_pressed(flags));
  draw_focus(context, rect, flags);
}

void OpenLookControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // OPEN LOOK has one form of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void OpenLookControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void OpenLookControlLook::draw_slider_hash_marks(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    std::int32_t count, HashMarkLocation location, ControlStateFlags /*flags*/,
    layout::Orientation orientation) const {
  // \a rect is the bar with the marks' length on either side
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
    draw_row(horizontal ? rect.y0 : rect.x0);
  }
  if (has(HashMarkLocation::bottom_or_right)) {
    draw_row((horizontal ? rect.y1 : rect.x1) - tick_length);
  }
}

// --- Switches ---

void OpenLookControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Shades shades = control_shades(context.palette, flags);
  const bool on = flags.has(ControlState::activated);
  gfx::Canvas& canvas = context.canvas;
  draw_capsule(canvas, rect, shades, Edge::sunken,
               on ? filling(context.palette, flags) : shades.groove);
  const float side = std::min(rect.width(), rect.height());
  gfx::Rect knob = rect;
  if (on) {
    knob.x0 = rect.x1 - side;
  } else {
    knob.x1 = rect.x0 + side;
  }
  const bool pressed = is_pressed(flags);
  draw_capsule(canvas, knob, shades, pressed ? Edge::sunken : Edge::raised,
               pressed ? shades.groove : shades.surface);
  draw_focus(context, knob, flags);
}

// --- Arrows ---

void OpenLookControlLook::draw_arrow_shape(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ArrowDirection direction, ControlStateFlags flags, float /*tint*/) const {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  if (direction == ArrowDirection::up || direction == ArrowDirection::down ||
      direction == ArrowDirection::left || direction == ArrowDirection::right) {
    // a small button leaves less room than the triangle takes
    const float half = scaled(arrow_half, context.text);
    const float size = (2 * half) + 1;
    const float missing = std::max(
        0.0F, std::ceil((size - std::min(rect.width(), rect.height())) / 2));
    draw_carved_arrow(context.canvas, rect.inset_by_copy(-missing, -missing),
                      direction, control_shades(palette, flags), half);
    return;
  }
  draw_arrow(context.canvas, rect, direction, sign_color(palette, flags),
             scaled(arrow_half + 1, context.text));
}

}  // namespace openlooklook::details

namespace openlooklook {

std::shared_ptr<const ngui::look::ControlLook> create_open_look_look() {
  return std::make_shared<const details::OpenLookControlLook>();
}

std::expected<void, ngui::Error> register_open_look_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(open_look_look_id), create_open_look_look);
}

}  // namespace openlooklook

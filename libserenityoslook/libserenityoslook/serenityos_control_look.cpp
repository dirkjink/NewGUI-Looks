// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libserenityoslook/private/serenityos_control_look.hpp>

#include <libserenityoslook/private/serenityos_colors.hpp>
#include <libserenityoslook/private/serenityos_drawing.hpp>
#include <libserenityoslook/private/serenityos_window_decorator.hpp>
#include <libserenityoslook/serenityos_look.hpp>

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

// The controls of the look SerenityOS: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors:
// docs/serenityos-look.md.

namespace serenityoslook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 22;
constexpr float button_side_inset = 6;
// the arrow of a button with a menu, and the room it takes at the right
constexpr float button_arrow_room = 16;

// --- Drop-downs: a field with a button of a scroll bar's width ---
constexpr float menu_field_size = 22;
constexpr float drop_down_width = 15;
constexpr float arrow_depth = 3;
// how far the focus lies inside a button
constexpr float focus_inset = 1;

// --- Check boxes and radio buttons, in a square with the focus' dots ---
constexpr float mark_size = 17;
constexpr float check_size = 13;
constexpr float check_inset = 3;
constexpr float radio_size = 12;
constexpr float radio_dot = 4;

// --- Sliders: a dark line and a light one ---
constexpr gfx::Size slider_thumb{8, 20};
constexpr float slider_channel = 2;
constexpr float tick_length = 3;

// --- Switches: a field and a button in it, since SerenityOS has none ---
constexpr gfx::Size switch_area{34, 16};

// --- Text fields ---
constexpr float field_size = 22;
constexpr float text_side_inset = 5;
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

gfx::Color text_color_of(const Palette& palette) {
  return palette.get(ColorRole::control_text);
}

// The focus: dots along the inside of \a rect.
void draw_focus(DrawContext& context, const gfx::Rect& rect,
                ControlStateFlags flags) {
  if (shows_focus(flags)) {
    draw_dotted(context.canvas, rect,
                context.palette.get(ColorRole::keyboard_navigation));
  }
}

// A default button and the one with the focus have a line around their edge,
// which does not move their label.
constexpr float frame_inset = edge_width + line_width;

// Where the sign of a button stands: a pixel further while it is pressed.
gfx::Rect pushed(const gfx::Rect& rect, bool held) {
  const float shift = held ? line_width : 0;
  return {rect.x0 + shift, rect.y0 + shift, rect.x1 + shift, rect.y1 + shift};
}

// Buttons that are on have the pattern of a scroll bar.
gfx::Color button_fill(const Shades& shades, ControlStateFlags flags) {
  if (flags.has(ControlState::hover) && !flags.has(ControlState::disabled) &&
      !flags.has(ControlState::flat)) {
    return shades.hover;
  }
  return is_on(flags) && !is_pressed(flags) ? shades.groove : shades.surface;
}

// A button in \a rect, which on return is the area inside its edge.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  if (has_area(rect) && has_edge(flags)) {
    const Shades shades = button_shades(context.palette);
    gfx::Canvas& canvas = context.canvas;
    gfx::Rect body = rect;
    if (flags.has(ControlState::flat)) {
      // the buttons of tool bars have one line, a pixel further inside
      body = inset_sides(body, line_width, borders);
      draw_surface(canvas, body, shades,
                   is_sunken(flags) ? Edge::thin_sunken : Edge::thin_raised,
                   button_fill(shades, flags), borders);
    } else {
      if (flags.has(ControlState::default_button) || shows_focus(flags)) {
        draw_lines(canvas, body, shades.darkest, borders);
      }
      draw_surface(canvas, body, shades,
                   is_sunken(flags) ? Edge::pressed : Edge::button,
                   button_fill(shades, flags), borders);
    }
  }
  rect = inset_sides(rect, frame_inset, borders);
}

// The surface inside the edge draw_button() drew: NewGUI draws the two apart.
void draw_button_inside(DrawContext& context, const gfx::Rect& rect,
                        ControlStateFlags flags) {
  if (has_edge(flags)) {
    fill(context.canvas, rect,
         button_fill(button_shades(context.palette), flags));
  }
  draw_focus(context, rect.inset_by_copy(focus_inset, focus_inset), flags);
}

// The square of a check box or radio button in \a rect, with its focus.
gfx::Rect begin_mark(DrawContext& context, const gfx::Rect& rect,
                     ControlStateFlags flags) {
  const float side = std::min(rect.width(), rect.height());
  const gfx::Rect square = box_in(rect, {side, side});
  draw_focus(context, square, flags);
  return square;
}

// What a check box and a radio button are filled with. SerenityOS shows a
// disabled radio button by its label alone, NewGUI by its button too.
gfx::Color mark_fill(const Palette& palette, ControlStateFlags flags) {
  const Shades shades = panel_shades(palette);
  if (flags.has(ControlState::disabled)) {
    return shades.surface;
  }
  return flags.has(ControlState::partially_activated)
             ? shades.groove
             : palette.get(ColorRole::document_background);
}

// The sign in them: gray when disabled or between on and off.
gfx::Color mark_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ||
                 flags.has(ControlState::partially_activated)
             ? panel_shades(palette).dark
             : palette.get(ColorRole::control_mark);
}

// A ring whose upper left half has one color and whose lower right the other.
void draw_ring(gfx::Canvas& canvas, const gfx::Rect& disk,
               const gfx::Color& first, const gfx::Color& second) {
  if (!has_area(disk)) {
    return;
  }
  canvas.fill_ellipse(disk, {.gradient = gfx::LinearGradient{
                                 .p0 = {disk.x0, disk.y0},
                                 .p1 = {disk.x1, disk.y1},
                                 .stops = {{{.offset = 0, .color = first},
                                            {.offset = 0.5F, .color = first},
                                            {.offset = 0.5F, .color = second},
                                            {.offset = 1, .color = second}}},
                                 .count = 4}});
}

// The groove of a slider: a dark line and a light one, or two in \a color.
void draw_slider_channel(DrawContext& context, const gfx::Rect& bar,
                         const gfx::Color& color) {
  if (!has_area(bar)) {
    return;
  }
  const Shades shades = panel_shades(context.palette);
  if (color != shades.surface) {
    fill(context.canvas, bar, color);
    return;
  }
  gfx::Rect lines = bar;
  draw_edge(context.canvas, lines, shades, Edge::thin_sunken);
}

// The thumb of a slider: a small button, the other way round when disabled.
void draw_thumb(DrawContext& context, gfx::Rect rect, ControlStateFlags flags) {
  if (has_area(rect)) {
    const Shades shades = button_shades(context.palette);
    const bool disabled = flags.has(ControlState::disabled);
    const bool lit =
        !disabled && flags.has_any(ControlState::hover | ControlState::clicked);
    draw_surface(context.canvas, rect, shades,
                 disabled ? Edge::pressed : Edge::button,
                 lit ? shades.hover : shades.surface);
  }
}

}  // namespace

SerenityOsControlLook::SerenityOsControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo SerenityOsControlLook::info() const {
  // SerenityOS takes the font of its settings.
  return {.id = serenityos_look_id,
          .display_name = "SerenityOS",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> SerenityOsControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<SerenityOsWindowDecorator>(text);
}

std::optional<Palette> SerenityOsControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return serenityos_palette(dark, accent);
}

// --- Labels ---

layout::Alignment SerenityOsControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float SerenityOsControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float SerenityOsControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// Draws a label by \a draw, which gets the distance from its place, its flags
// and its color. Disabled it is embossed: once in the light, once in gray.
template <typename Draw>
void draw_with_emboss(const Palette& palette, ControlStateFlags flags,
                      const gfx::Color* text_color, bool emboss,
                      const Draw& draw) {
  if (!flags.has(ControlState::disabled)) {
    draw(0.0F, flags, text_color);
    return;
  }
  const Shades shades = panel_shades(palette);
  const ControlStateFlags enabled =
      flags & ~ControlStateFlags(ControlState::disabled);
  if (emboss) {
    draw(line_width, enabled, &shades.emboss);
  }
  draw(0.0F, enabled, &shades.disabled);
}

gfx::Rect moved(const gfx::Rect& rect, float by) {
  return {rect.x0 + by, rect.y0 + by, rect.x1 + by, rect.y1 + by};
}

}  // namespace

void SerenityOsControlLook::draw_label(DrawContext& context,
                                       std::string_view label, gfx::Rect rect,
                                       const gfx::Color& base,
                                       ControlStateFlags flags,
                                       const gfx::Color* text_color) const {
  draw_with_emboss(
      context.palette, flags, text_color, true,
      [&](float by, ControlStateFlags state, const gfx::Color* color) {
        base_->draw_label(context, label, moved(rect, by), base, state, color);
      });
}

void SerenityOsControlLook::draw_label(DrawContext& context,
                                       std::string_view label, gfx::Rect rect,
                                       const gfx::Color& base,
                                       ControlStateFlags flags,
                                       const layout::Alignment& alignment,
                                       const gfx::Color* text_color) const {
  draw_with_emboss(
      context.palette, flags, text_color, true,
      [&](float by, ControlStateFlags state, const gfx::Color* color) {
        base_->draw_label(context, label, moved(rect, by), base, state,
                          alignment, color);
      });
}

void SerenityOsControlLook::draw_label(DrawContext& context,
                                       std::string_view label,
                                       const gfx::Color& base,
                                       ControlStateFlags flags,
                                       const gfx::Point& where,
                                       const gfx::Color* text_color) const {
  draw_with_emboss(
      context.palette, flags, text_color, true,
      [&](float by, ControlStateFlags state, const gfx::Color* color) {
        base_->draw_label(context, label, base, state,
                          gfx::Point{where.x + by, where.y + by}, color);
      });
}

void SerenityOsControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  // an icon would be there twice
  draw_with_emboss(
      context.palette, flags, text_color, icon == gfx::ImageHandle{},
      [&](float by, ControlStateFlags state, const gfx::Color* color) {
        base_->draw_label(context, label, icon, moved(rect, by), base, state,
                          alignment, color);
      });
}

// --- Sizes ---

Insets SerenityOsControlLook::frame_insets(const text::TextSystem& text,
                                           FrameType frame_type,
                                           ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
      return even(frame_inset);
    case FrameType::menu_field:
    case FrameType::group:
    case FrameType::text_control:
    case FrameType::scroll_view:
      return even(edge_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets SerenityOsControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> SerenityOsControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the selected tab, which is 2 higher than the others, and the edge of the
  // page below
  constexpr float tab_bar_height = 22;
  switch (kind) {
    case ControlKind::button:
      return scaled(button_size, text);
    case ControlKind::menu_field:
      return scaled(menu_field_size, text);
    case ControlKind::text_control:
      // the line never lies on the border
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

Insets SerenityOsControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(edge_width, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets SerenityOsControlLook::mark_focus_insets(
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

text::FontRole SerenityOsControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

bool SerenityOsControlLook::has_stepper() const { return true; }

std::optional<gfx::Size> SerenityOsControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const float along = scaled(slider_thumb.w, text);
  const float across = scaled(slider_thumb.h, text);
  return orientation == layout::Orientation::horizontal
             ? gfx::Size{along, across}
             : gfx::Size{across, along};
}

gfx::Size SerenityOsControlLook::switch_size(
    const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void SerenityOsControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void SerenityOsControlLook::do_draw_button_background(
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

void SerenityOsControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags);
  const float room = scaled(button_arrow_room, context.text);
  draw_control_arrow(
      context.canvas, {rect.x1 - room, rect.y0, rect.x1, rect.y1},
      ArrowDirection::down, text_color_of(context.palette),
      button_shades(context.palette), flags.has(ControlState::disabled),
      scaled(arrow_depth, context.text), ArrowTip::pair);
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void SerenityOsControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags /*flags*/,
    BorderFlags borders) const {
  if (has_area(rect)) {
    draw_edge(context.canvas, rect, panel_shades(context.palette), Edge::field,
              borders);
  } else {
    rect = inset_sides(rect, edge_width, borders);
  }
}

void SerenityOsControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& base,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies just inside the edge
  if (!has_area(rect)) {
    return;
  }
  do_draw_plain_menu_field_background(context, rect, base, flags,
                                      ngui::look::all_borders);
  gfx::Rect text = rect;
  if (popup_indicator) {
    gfx::Rect button = rect;
    button.x0 =
        std::max(rect.x0, rect.x1 - scaled(drop_down_width, context.text));
    text.x1 = button.x0;
    const Shades shades = button_shades(context.palette);
    const bool held = is_sunken(flags) && !flags.has(ControlState::disabled);
    const bool lit =
        !flags.has(ControlState::disabled) && flags.has(ControlState::hover);
    draw_surface(context.canvas, button, shades,
                 held ? Edge::pressed : Edge::window,
                 lit ? shades.hover : shades.surface);
    draw_control_arrow(context.canvas, pushed(button, held),
                       ArrowDirection::down, text_color_of(context.palette),
                       shades, flags.has(ControlState::disabled),
                       scaled(arrow_depth, context.text), ArrowTip::pair);
  }
  draw_focus(context, text.inset_by_copy(line_width, line_width), flags);
}

void SerenityOsControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  fill(context.canvas, rect,
       context.palette.get(flags.has(ControlState::disabled)
                               ? ColorRole::panel_background
                               : ColorRole::document_background));
}

// --- Check boxes and radio buttons ---

void SerenityOsControlLook::draw_check_box(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  rect = begin_mark(context, rect, flags);
  const float side = std::round(rect.width() * check_size / mark_size);
  const gfx::Rect box = box_in(rect, {side, side});
  if (!has_area(box)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Rect inside = box;
  draw_surface(context.canvas, inside, panel_shades(palette), Edge::field,
               mark_fill(palette, flags));
  if (is_on(flags)) {
    const float inset = side * check_inset / check_size;
    draw_check(context.canvas, box.inset_by_copy(inset, inset),
               mark_color(palette, flags));
  }
}

void SerenityOsControlLook::draw_radio_button(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  rect = begin_mark(context, rect, flags);
  const float side = std::round(rect.width() * radio_size / mark_size);
  gfx::Rect disk = box_in(rect, {side, side});
  if (!has_area(disk)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = panel_shades(context.palette);
  draw_ring(canvas, disk, shades.dark, shades.light);
  disk = disk.inset_by_copy(line_width, line_width);
  draw_ring(canvas, disk, shades.darkest, shades.surface);
  disk = disk.inset_by_copy(line_width, line_width);
  if (has_area(disk)) {
    canvas.fill_ellipse(disk, {.color = mark_fill(context.palette, flags)});
  }
  if (is_on(flags)) {
    const float dot = side * radio_dot / radio_size;
    if (const gfx::Rect middle = disk.inset_by_copy((disk.width() - dot) / 2,
                                                    (disk.height() - dot) / 2);
        has_area(middle)) {
      canvas.fill_ellipse(middle,
                          {.color = mark_color(context.palette, flags)});
    }
  }
}

// --- Text fields ---

std::optional<gfx::Color> SerenityOsControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  return palette.get(flags.has(ControlState::disabled)
                         ? ColorRole::panel_background
                         : ColorRole::document_background);
}

void SerenityOsControlLook::draw_text_control_border(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, BorderFlags borders) const {
  if (!has_area(rect)) {
    rect = inset_sides(rect, edge_width, borders);
    return;
  }
  const Palette& palette = context.palette;
  gfx::Rect inside = rect;
  draw_surface(context.canvas, inside, panel_shades(palette), Edge::field,
               text_control_background(palette, base, flags)
                   .value_or(palette.get(ColorRole::document_background)),
               borders);
  if (flags.has(ControlState::invalid) && !flags.has(ControlState::disabled)) {
    gfx::Rect line = rect;
    draw_lines(context.canvas, line, palette.get(ColorRole::failure), borders);
  }
  rect = inside;
}

void SerenityOsControlLook::draw_stepper_button(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, ArrowDirection direction) const {
  if (!has_area(rect)) {
    return;
  }
  const Shades shades = button_shades(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  const bool held = is_sunken(flags) && !disabled;
  const bool lit = !disabled && (held || flags.has(ControlState::hover));
  gfx::Rect inside = rect;
  draw_surface(context.canvas, inside, shades,
               held ? Edge::pressed : Edge::window,
               lit ? shades.hover : shades.surface);
  draw_control_arrow(context.canvas, pushed(inside, held), direction,
                     text_color_of(context.palette), shades, disabled,
                     scaled(arrow_depth, context.text), ArrowTip::pair);
}

std::optional<gfx::Color> SerenityOsControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // SerenityOS takes the color of selected rows and white text; NewGUI keeps
  // the text's color, which stands out on a light tone of it
  constexpr float tone = 0.35F;
  return over(palette.get(ColorRole::list_selected_background).with_alpha(tone),
              palette.get(ColorRole::document_background));
}

// --- Sliders ---

gfx::Color SerenityOsControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return palette.get(ColorRole::panel_background);
}

void SerenityOsControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags /*flags*/, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_channel, orientation);
  if (!has_area(bar)) {
    return;
  }
  draw_slider_channel(context, bar, right_fill_color);
  // SerenityOS fills no part of it: only when the application asked for a color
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
  draw_slider_channel(context, bar, left_fill_color);
  canvas.restore();
}

void SerenityOsControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color fill_color, ControlStateFlags /*flags*/,
    layout::Orientation orientation) const {
  draw_slider_channel(context, band_of(rect, slider_channel, orientation),
                      fill_color);
}

void SerenityOsControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  draw_thumb(context, rect, flags);
  draw_focus(context, rect.inset_by_copy(edge_width, edge_width), flags);
}

void SerenityOsControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // SerenityOS has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void SerenityOsControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void SerenityOsControlLook::draw_slider_hash_marks(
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

void SerenityOsControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  const Shades shades = panel_shades(palette);
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  gfx::Rect inside = rect;
  // on it has the color of what is selected
  const gfx::Color color = on ? palette.get(ColorRole::list_selected_background)
                              : palette.get(ColorRole::document_background);
  draw_surface(context.canvas, inside, shades, Edge::field,
               disabled ? shades.surface : color);
  if (!has_area(inside)) {
    return;
  }
  const float middle = std::floor((inside.x0 + inside.x1) / 2);
  (on ? inside.x0 : inside.x1) = middle;
  if (has_area(inside)) {
    draw_surface(context.canvas, inside, shades, Edge::window, shades.surface);
    draw_focus(context, inside, flags);
  }
}

// --- Arrows ---

void SerenityOsControlLook::draw_arrow_shape(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ArrowDirection direction, ControlStateFlags flags, float /*tint*/) const {
  // A menu's item gives the color of its text, which is another one when it is
  // selected.
  constexpr float shape_depth = 4;
  const Palette& palette = context.palette;
  const gfx::Color color =
      base == palette.get(ColorRole::menu_selected_item_text)
          ? base
          : text_color_of(palette);
  draw_control_arrow(context.canvas, rect, direction, color,
                     button_shades(palette), flags.has(ControlState::disabled),
                     scaled(shape_depth, context.text));
}

}  // namespace serenityoslook::details

namespace serenityoslook {

std::shared_ptr<const ngui::look::ControlLook> create_serenityos_look() {
  return std::make_shared<const details::SerenityOsControlLook>();
}

std::expected<void, ngui::Error> register_serenityos_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(serenityos_look_id), create_serenityos_look);
}

}  // namespace serenityoslook

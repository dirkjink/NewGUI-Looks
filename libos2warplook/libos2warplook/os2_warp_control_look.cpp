// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libos2warplook/private/os2_warp_control_look.hpp>

#include <libos2warplook/os2_warp_look.hpp>
#include <libos2warplook/private/os2_warp_colors.hpp>
#include <libos2warplook/private/os2_warp_drawing.hpp>
#include <libos2warplook/private/os2_warp_window_decorator.hpp>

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

// The controls of the look OS/2 Warp: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors:
// docs/os2-warp-look.md.

namespace os2warplook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons: two lines around a raised edge ---
constexpr float button_size = 26;
constexpr float button_frame = 2 * edge_width;
constexpr float button_side_inset = 6;
// the arrow of a button with a menu, and the room it takes at the right
constexpr float button_arrow_room = 16;

// --- Drop-downs: a field with a button, a line at whose left separates them
constexpr float menu_field_size = 22;
constexpr float drop_down_width = 16;
constexpr float arrow_depth = 3;
constexpr float arrow_tip = 2;

// --- Check boxes and radio buttons, in a square with the focus' dots ---
constexpr float mark_size = 17;
constexpr float mark_shape = 13;
constexpr float radio_dot = 6;

// --- Sliders ---
constexpr gfx::Size slider_thumb{8, 12};
constexpr float slider_shaft = 8;
constexpr float tick_length = 6;

// --- Switches: a field and a button in it, since OS/2 has none ---
constexpr gfx::Size switch_area{34, 16};

// --- Text fields ---
constexpr float field_size = 22;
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

// The color of an arrow on a control.
gfx::Color sign_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? panel_shades(palette).disabled
             : palette.get(ColorRole::control_text);
}

// The focus: dots along the inside of \a rect.
void draw_focus(DrawContext& context, const gfx::Rect& rect,
                ControlStateFlags flags) {
  if (shows_focus(flags)) {
    draw_dotted(context.canvas, rect,
                context.palette.get(ColorRole::keyboard_navigation));
  }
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
    gfx::Canvas& canvas = context.canvas;
    gfx::Rect body = rect;
    if (flags.has(ControlState::flat)) {
      // the buttons of tool bars have one line
      draw_surface(canvas, body, shades,
                   is_sunken(flags) ? Edge::thin_sunken : Edge::thin_raised,
                   shades.surface, borders);
    } else {
      // the button with the focus is the default one
      draw_button_outline(
          canvas, body, shades,
          flags.has(ControlState::default_button) || shows_focus(flags),
          borders);
      draw_surface(canvas, body, shades,
                   is_sunken(flags) ? Edge::pressed : Edge::raised,
                   shades.surface, borders);
    }
  }
  rect = inset_sides(rect, button_frame, borders);
}

// The surface inside the edge draw_button() drew: NewGUI draws the two apart.
void draw_button_inside(DrawContext& context, const gfx::Rect& rect,
                        ControlStateFlags flags) {
  if (has_edge(flags)) {
    fill(context.canvas, rect, panel_shades(context.palette).surface);
  }
  draw_focus(context, rect.inset_by_copy(line_width, line_width), flags);
}

// The square of a check box or radio button in \a rect, with its focus.
gfx::Rect begin_mark(DrawContext& context, const gfx::Rect& rect,
                     ControlStateFlags flags) {
  const float side = std::min(rect.width(), rect.height());
  const gfx::Rect square = box_in(rect, {side, side});
  draw_focus(context, square, flags);
  return square;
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

// The focus of a slider: a black line around the inside of its shaft, of which
// OS/2 draws the parts above and below.
void draw_shaft_focus(DrawContext& context, const gfx::Rect& inside,
                      ControlStateFlags flags) {
  if (shows_focus(flags)) {
    gfx::Rect line = inside.inset_by_copy(-line_width, -line_width);
    draw_lines(context.canvas, line, panel_shades(context.palette).darkest);
  }
}

// The thumb of a slider: a raised bar with a line across the shaft. With the
// focus its lower right side and the line are black.
void draw_thumb(DrawContext& context, const gfx::Rect& rect,
                ControlStateFlags flags, bool horizontal) {
  if (!has_area(rect)) {
    return;
  }
  const Shades shades = control_shades(context.palette, flags);
  gfx::Canvas& canvas = context.canvas;
  gfx::Rect inside = rect;
  draw_surface(canvas, inside, shades, Edge::raised, shades.surface);
  const bool focus = shows_focus(flags);
  if (focus) {
    gfx::Rect edge = rect;
    draw_lines(canvas, edge, shades.darkest,
               BorderFlags(Border::bottom) | Border::right);
  }
  if (!has_area(inside)) {
    return;
  }
  const gfx::Color dark = focus ? shades.darkest : shades.dark;
  if (horizontal) {
    const float x = std::floor((inside.x0 + inside.x1) / 2);
    fill(canvas, {x - line_width, inside.y0, x, inside.y1}, dark);
    fill(canvas, {x, inside.y0, x + line_width, inside.y1}, shades.light);
  } else {
    const float y = std::floor((inside.y0 + inside.y1) / 2);
    fill(canvas, {inside.x0, y - line_width, inside.x1, y}, dark);
    fill(canvas, {inside.x0, y, inside.x1, y + line_width}, shades.light);
  }
}

// The arrow of an item with a submenu: a stone that points to the right, its
// back in the color of the text.
void draw_submenu_arrow(DrawContext& context, const gfx::Rect& rect,
                        const gfx::Color& back) {
  constexpr gfx::Size size{6, 11};
  const gfx::Rect box = box_in(
      rect, {scaled(size.w, context.text), scaled(size.h, context.text)});
  if (!has_area(box)) {
    return;
  }
  const Shades shades = menu_shades(context.palette);
  const float middle = (box.y0 + box.y1) / 2;
  gfx::Canvas& canvas = context.canvas;
  const auto draw = [&](float less, const gfx::Color& color) {
    canvas.fill_convex_polygon(
        std::to_array<gfx::Point>({{box.x0, box.y0 + less},
                                   {box.x1 - less, middle},
                                   {box.x0, box.y1 - less}}),
        {.color = color});
  };
  draw(0, shades.light);
  draw(line_width, shades.dark);
  fill(canvas,
       {box.x0, box.y0 + line_width, box.x0 + line_width, box.y1 - line_width},
       back);
}

}  // namespace

Os2WarpControlLook::Os2WarpControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo Os2WarpControlLook::info() const {
  // OS/2 takes the font of the desktop's settings.
  return {.id = os2_warp_look_id,
          .display_name = "OS/2 Warp",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> Os2WarpControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<Os2WarpWindowDecorator>(text);
}

std::optional<Palette> Os2WarpControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return os2_warp_palette(dark, accent);
}

// --- Labels ---

layout::Alignment Os2WarpControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float Os2WarpControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float Os2WarpControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// The flags and the color to draw a label with. NewGUI would draw a disabled
// one in a tone of its own; OS/2 leaves out every other pixel of it. The labels
// of controls are black, only those that stand alone have the panel's color.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags state,
             const gfx::Color* text_color)
      : flags(state & ~ControlStateFlags(ControlState::disabled)) {
    if (state.has(ControlState::disabled)) {
      own = panel_shades(palette).disabled;
    } else if (text_color == nullptr
                   ? state.has(ControlState::is_control)
                   : *text_color == palette.get(ColorRole::panel_text)) {
      own = palette.get(ColorRole::control_text);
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

void Os2WarpControlLook::draw_label(DrawContext& context,
                                    std::string_view label, gfx::Rect rect,
                                    const gfx::Color& base,
                                    ControlStateFlags flags,
                                    const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, style.color());
}

void Os2WarpControlLook::draw_label(DrawContext& context,
                                    std::string_view label, gfx::Rect rect,
                                    const gfx::Color& base,
                                    ControlStateFlags flags,
                                    const layout::Alignment& alignment,
                                    const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.color());
}

void Os2WarpControlLook::draw_label(DrawContext& context,
                                    std::string_view label,
                                    const gfx::Color& base,
                                    ControlStateFlags flags,
                                    const gfx::Point& where,
                                    const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where, style.color());
}

void Os2WarpControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.color());
}

// --- Sizes ---

Insets Os2WarpControlLook::frame_insets(const text::TextSystem& text,
                                        FrameType frame_type,
                                        ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
      return even(button_frame);
    case FrameType::menu_field:
    case FrameType::group:
    case FrameType::text_control:
    case FrameType::scroll_view:
      return even(edge_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets Os2WarpControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> Os2WarpControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs, and what the selected one reaches into the page
  constexpr float tab_bar_height = 24;
  switch (kind) {
    case ControlKind::button:
      return scaled(button_size, text);
    case ControlKind::menu_field:
      // as high as a text field, whatever the font needs
      return std::max(scaled(menu_field_size, text),
                      text_view_height(text) + (2 * edge_width));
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

Insets Os2WarpControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(edge_width, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets Os2WarpControlLook::mark_focus_insets(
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

text::FontRole Os2WarpControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> Os2WarpControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{
      .left = 0, .top = edge_width, .right = edge_width, .bottom = edge_width};
}

std::optional<gfx::Size> Os2WarpControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const float along = scaled(slider_thumb.w, text);
  const float across = scaled(slider_thumb.h, text);
  return orientation == layout::Orientation::horizontal
             ? gfx::Size{along, across}
             : gfx::Size{across, along};
}

gfx::Size Os2WarpControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void Os2WarpControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void Os2WarpControlLook::do_draw_button_background(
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

void Os2WarpControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags);
  const float room = scaled(button_arrow_room, context.text);
  draw_arrow(context.canvas, {rect.x1 - room, rect.y0, rect.x1, rect.y1},
             ArrowDirection::down, sign_color(context.palette, flags),
             scaled(arrow_depth, context.text), arrow_tip);
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void Os2WarpControlLook::do_draw_menu_field_frame(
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

void Os2WarpControlLook::do_draw_menu_field_background(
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
    const Shades shades = control_shades(context.palette, flags);
    draw_lines(context.canvas, button, shades.dark, Border::left);
    draw_surface(context.canvas, button, shades,
                 is_sunken(flags) ? Edge::pressed : Edge::raised,
                 shades.surface);
    const float shift = is_sunken(flags) ? line_width : 0;
    draw_arrow(context.canvas,
               {button.x0 + shift, button.y0 + shift, button.x1 + shift,
                button.y1 + shift},
               ArrowDirection::down, sign_color(context.palette, flags),
               scaled(arrow_depth, context.text), arrow_tip);
  }
  draw_focus(context, text.inset_by_copy(line_width, line_width), flags);
}

void Os2WarpControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  // white when disabled too
  fill(context.canvas, rect,
       context.palette.get(ColorRole::document_background));
}

// --- Check boxes and radio buttons ---

void Os2WarpControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  rect = begin_mark(context, rect, flags);
  const gfx::Rect box = mark_in(rect);
  if (!has_area(box)) {
    return;
  }
  // a raised box in a sunken line, turned over while it is pressed
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = control_shades(context.palette, flags);
  gfx::Rect inside = box;
  draw_surface(canvas, inside, shades, Edge::thin_sunken, shades.surface);
  draw_edge(canvas, inside, shades,
            is_pressed(flags) ? Edge::pressed : Edge::raised);
  const gfx::Color color = mark_color(context.palette, flags);
  if (flags.has(ControlState::partially_activated)) {
    // every other pixel, which looks like the mean of the two
    constexpr float half = 0.5F;
    fill(canvas, inside, over(color.with_alpha(half), shades.surface));
  } else if (flags.has(ControlState::activated)) {
    draw_check(canvas, box, color);
  }
}

void Os2WarpControlLook::draw_radio_button(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  rect = begin_mark(context, rect, flags);
  gfx::Rect disk = mark_in(rect);
  if (!has_area(disk)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = control_shades(context.palette, flags);
  const bool pressed = is_pressed(flags);
  const float dot = disk.width() * radio_dot / mark_shape;
  draw_ring(canvas, disk, shades.dark, shades.light);
  disk = disk.inset_by_copy(line_width, line_width);
  draw_ring(canvas, disk, pressed ? shades.dark : shades.light,
            pressed ? shades.light : shades.dark);
  disk = disk.inset_by_copy(line_width, line_width);
  if (has_area(disk)) {
    canvas.fill_ellipse(disk, {.color = shades.surface});
  }
  if (is_on(flags)) {
    if (const gfx::Rect middle = disk.inset_by_copy((disk.width() - dot) / 2,
                                                    (disk.height() - dot) / 2);
        has_area(middle)) {
      canvas.fill_ellipse(middle,
                          {.color = mark_color(context.palette, flags)});
    }
  }
}

// --- Text fields ---

std::optional<gfx::Color> Os2WarpControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags /*flags*/) const {
  // white when disabled too
  return palette.get(ColorRole::document_background);
}

void Os2WarpControlLook::draw_text_control_border(DrawContext& context,
                                                  gfx::Rect& rect,
                                                  const gfx::Color& base,
                                                  ControlStateFlags flags,
                                                  BorderFlags borders) const {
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

void Os2WarpControlLook::draw_spinner_button(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags flags,
                                             BorderFlags /*borders*/) const {
  // NewGUI's spinner says "activated" for the button the mouse holds
  if (has_area(rect)) {
    const Shades shades = control_shades(context.palette, flags);
    const bool held = is_sunken(flags) && !flags.has(ControlState::disabled);
    draw_surface(context.canvas, rect, shades,
                 held ? Edge::pressed : Edge::raised, shades.surface);
  }
}

std::optional<gfx::Color> Os2WarpControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // OS/2 takes the color of selected rows and white text; NewGUI keeps the
  // text's color, which stands out on a light tone of it
  constexpr float tone = 0.5F;
  return over(palette.get(ColorRole::list_selected_background).with_alpha(tone),
              palette.get(ColorRole::document_background));
}

// --- Sliders ---

gfx::Color Os2WarpControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return palette.get(ColorRole::panel_background);
}

void Os2WarpControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_shaft, orientation);
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = control_shades(context.palette, flags);
  gfx::Rect inside = bar;
  draw_shaft(canvas, inside, shades, right_fill_color);
  // OS/2 fills no part of it: only when the application asked for a color
  if (left_fill_color != right_fill_color) {
    const float scale =
        std::isfinite(slider_scale) ? std::clamp(slider_scale, 0.0F, 1.0F) : 0;
    gfx::Rect before = inside;
    if (orientation == layout::Orientation::horizontal) {
      before.x1 = std::min(inside.x1, bar.x0 + (bar.width() * scale));
    } else {
      before.y0 = std::max(inside.y0, bar.y1 - (bar.height() * scale));
    }
    fill(canvas, before, left_fill_color);
  }
  draw_shaft_focus(context, inside, flags);
}

void Os2WarpControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color fill_color, ControlStateFlags flags,
    layout::Orientation orientation) const {
  gfx::Rect bar = band_of(rect, slider_shaft, orientation);
  if (has_area(bar)) {
    draw_shaft(context.canvas, bar, control_shades(context.palette, flags),
               fill_color);
    draw_shaft_focus(context, bar, flags);
  }
}

void Os2WarpControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  draw_thumb(context, rect, flags,
             orientation == layout::Orientation::horizontal);
}

void Os2WarpControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // OS/2 has one form of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void Os2WarpControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void Os2WarpControlLook::draw_slider_hash_marks(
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
      // a dark line and a light one, as if carved
      if (horizontal) {
        fill(context.canvas,
             {along, across, along + line_width, across + tick_length},
             shades.dark);
        fill(context.canvas,
             {along + line_width, across, along + edge_width,
              across + tick_length},
             shades.light);
      } else {
        fill(context.canvas,
             {across, along, across + tick_length, along + line_width},
             shades.dark);
        fill(context.canvas,
             {across, along + line_width, across + tick_length,
              along + edge_width},
             shades.light);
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

void Os2WarpControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  const Shades shades = control_shades(palette, flags);
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  gfx::Rect inside = rect;
  // on it has the color of a selected menu item
  const gfx::Color color = on ? palette.get(ColorRole::menu_selected_background)
                              : palette.get(ColorRole::document_background);
  draw_surface(context.canvas, inside, shades, Edge::field,
               disabled ? shades.surface : color);
  if (!has_area(inside)) {
    return;
  }
  const float middle = std::floor((inside.x0 + inside.x1) / 2);
  (on ? inside.x0 : inside.x1) = middle;
  if (has_area(inside)) {
    draw_surface(context.canvas, inside, shades, Edge::raised, shades.surface);
    draw_focus(context, inside, flags);
  }
}

// --- Arrows ---

void Os2WarpControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& base,
                                          ArrowDirection direction,
                                          ControlStateFlags flags,
                                          float /*tint*/) const {
  // A menu's item gives the color of its text, which is another one when it is
  // selected.
  const Palette& palette = context.palette;
  gfx::Color color = sign_color(palette, flags);
  if (!flags.has(ControlState::disabled) &&
      base == palette.get(ColorRole::menu_selected_item_text)) {
    color = base;
  }
  if (!has_area(rect)) {
    return;
  }
  if (direction == ArrowDirection::right) {
    draw_submenu_arrow(context, rect, color);
    return;
  }
  // a small button leaves less room than the arrow takes
  const float depth = scaled(arrow_depth, context.text);
  const float missing =
      std::max(0.0F, ((2 * depth) - std::min(rect.width(), rect.height())) / 2);
  draw_arrow(context.canvas,
             rect.inset_by_copy(-std::ceil(missing), -std::ceil(missing)),
             direction, color, depth, arrow_tip);
}

}  // namespace os2warplook::details

namespace os2warplook {

std::shared_ptr<const ngui::look::ControlLook> create_os2_warp_look() {
  return std::make_shared<const details::Os2WarpControlLook>();
}

std::expected<void, ngui::Error> register_os2_warp_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(os2_warp_look_id), create_os2_warp_look);
}

}  // namespace os2warplook

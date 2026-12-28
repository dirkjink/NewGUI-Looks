// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libathenalook/private/athena_control_look.hpp>

#include <libathenalook/athena_look.hpp>
#include <libathenalook/private/athena_drawing.hpp>
#include <libathenalook/private/athena_window_decorator.hpp>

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

// The controls of the look Athena: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/athena-look.md.

namespace athenalook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons: a line of text and what lies above and below it ---
constexpr float button_room = 6;
constexpr float menu_field_room = 8;
constexpr float button_side_inset = 4;
// A default button has a second line, this far inside its border
constexpr float default_distance = 2;

// The sign of a drop-down, this far from the button's edge
constexpr float drop_down_arrow = 10;
constexpr float drop_down_inset = 6;
constexpr float drop_down_room = 22;

// --- Check boxes and radio buttons ---
constexpr float mark_size = 14;

// --- Sliders ---
constexpr gfx::Size slider_thumb{12, 20};
constexpr float slider_groove = 8;
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{34, 16};

// --- Text fields ---
constexpr float text_side_inset = 6;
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

// Whether a button is black: while it is pressed and while it is on.
bool is_inverted(ControlStateFlags flags) {
  return is_pressed(flags) || flags.has_any(ControlState::activated |
                                            ControlState::partially_activated);
}

// Whether a button shows its border: a flat one only when there is something to
// say.
bool has_surface(ControlStateFlags flags) {
  return !flags.has(ControlState::flat) || is_inverted(flags) ||
         is_marked(flags);
}

// The color of a button's label.
gfx::Color label_color(const Palette& palette, ControlStateFlags flags) {
  if (is_inverted(flags)) {
    const Inks inks = inks_of(palette);
    return flags.has(ControlState::disabled) ? inks.tint : inks.paper;
  }
  return line_color(palette, flags);
}

// A control's surface in \a rect: its border, a wide one under the mouse and
// with the focus, and \a inside. What is full keeps its border and has the wide
// one in the color of the paper within, as Athena's toggles.
void draw_box(DrawContext& context, const gfx::Rect& rect,
              const gfx::Color& inside, bool is_full, ControlStateFlags flags,
              BorderFlags borders = ngui::look::all_borders) {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  gfx::Rect body = rect;
  fill(canvas, body, inside);
  draw_lines(canvas, body, line_color(palette, flags), borders);
  if (is_marked(flags)) {
    draw_lines(canvas, body,
               is_full ? inks_of(palette).paper : line_color(palette, flags),
               borders, marked_width - line_width);
  }
}

// A button in \a rect, which on return is the area inside its widest border.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  if (has_area(rect) && has_surface(flags)) {
    const Palette& palette = context.palette;
    const bool inverted = is_inverted(flags);
    // pressed it is black from edge to edge
    const ControlStateFlags shown =
        is_pressed(flags) ? ControlStateFlags{} : flags;
    draw_box(context, rect,
             inverted ? line_color(palette, flags) : inks_of(palette).paper,
             inverted, shown, borders);
    if (flags.has(ControlState::default_button) && !inverted) {
      gfx::Rect second = inset_sides(rect, default_distance, borders);
      draw_lines(context.canvas, second, line_color(palette, flags), borders);
    }
  }
  rect = inset_sides(rect, control_inset, borders);
}

// The surface inside the border draw_button() drew: NewGUI draws the two apart.
void draw_button_inside(DrawContext& context, const gfx::Rect& rect,
                        ControlStateFlags flags) {
  if (has_surface(flags)) {
    fill(context.canvas, rect,
         is_inverted(flags) ? line_color(context.palette, flags)
                            : inks_of(context.palette).paper);
  }
}

// The sign of a drop-down, whose surface inside its border is \a rect.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    const gfx::Color& color) {
  const float end = rect.x1 - scaled(drop_down_inset, context.text);
  const float side = scaled(drop_down_arrow, context.text);
  if (end - side >= rect.x0) {
    draw_arrow(context.canvas, {end - side, rect.y0, end, rect.y1},
               ArrowDirection::down, color, side);
  }
}

// The square of a check box or radio button in \a rect.
gfx::Rect mark_square(const gfx::Rect& rect) {
  const float side = std::min(rect.width(), rect.height());
  return box_in(rect, {side, side});
}

// The groove of a slider in \a bar.
void draw_slider_groove(DrawContext& context, gfx::Rect bar,
                        const gfx::Color& color, ControlStateFlags flags) {
  if (has_area(bar)) {
    fill(context.canvas, bar, color);
    draw_lines(context.canvas, bar, line_color(context.palette, flags));
  }
}

std::unique_ptr<WindowDecorator> create_twm_frame(
    const text::TextSystem& text) {
  return std::make_unique<AthenaWindowDecorator>(text);
}

}  // namespace

AthenaControlLook::AthenaControlLook()
    : AthenaControlLook(
          AthenaVariant{.id = athena_look_id,
                        .display_name = "Athena",
                        .palette = athena_palette,
                        .create_window_decorator = create_twm_frame}) {}

AthenaControlLook::AthenaControlLook(const AthenaVariant& variant)
    : variant_(variant), base_(ngui::look::create_flat_look()) {}

LookInfo AthenaControlLook::info() const {
  // Athena's own font is a bitmap of X11; programs of today use the desktop's.
  return {.id = variant_.id,
          .display_name = variant_.display_name,
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> AthenaControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return variant_.create_window_decorator(text);
}

std::optional<Palette> AthenaControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return variant_.palette(dark, accent);
}

// --- Labels ---

layout::Alignment AthenaControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float AthenaControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float AthenaControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// How the base look draws a label: disabled in gray instead of the base's
// own, on a black button in white.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags given,
             const gfx::Color* text_color)
      : flags(given) {
    // check boxes give no color for their labels, buttons do
    const bool is_black = text_color != nullptr && is_inverted(given) &&
                          given.has(ControlState::is_control);
    if (is_black) {
      color = label_color(palette, given);
    } else if (given.has(ControlState::disabled)) {
      color = inks_of(palette).gray;
    } else if (text_color != nullptr) {
      color = *text_color;
    }
    if (given.has(ControlState::disabled)) {
      flags = given & ~ControlStateFlags(ControlState::disabled);
    }
  }

  [[nodiscard]] const gfx::Color* text_color() const {
    return color.has_value() ? &*color : nullptr;
  }

  ControlStateFlags flags;
  std::optional<gfx::Color> color;
};

}  // namespace

void AthenaControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::Rect rect, const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void AthenaControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::Rect rect, const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const layout::Alignment& alignment,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void AthenaControlLook::draw_label(DrawContext& context, std::string_view label,
                                   const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const gfx::Point& where,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void AthenaControlLook::draw_label(DrawContext& context, std::string_view label,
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

Insets AthenaControlLook::frame_insets(const text::TextSystem& text,
                                       FrameType frame_type,
                                       ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
    case FrameType::menu_field:
    case FrameType::group:
    case FrameType::text_control:
      return even(control_inset);
    case FrameType::scroll_view:
      return even(line_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets AthenaControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> AthenaControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // a tab is a label with more room, and the selected one is higher
  constexpr float tab_bar_room = 12;
  const float line = line_height(text);
  switch (kind) {
    case ControlKind::button:
      return line + button_room;
    case ControlKind::menu_field:
      return line + menu_field_room;
    case ControlKind::text_control:
      // the line never lies on the wide border
      return text_view_height(text) + (2 * control_inset);
    case ControlKind::tab_bar:
      return line + tab_bar_room;
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets AthenaControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float side = scaled(text_side_inset, text);
  return {.left = side,
          .top = control_inset,
          .right = side,
          .bottom = control_inset};
}

Insets AthenaControlLook::mark_focus_insets(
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

text::FontRole AthenaControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> AthenaControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{.left = 0,
                .top = control_inset,
                .right = control_inset,
                .bottom = control_inset};
}

std::optional<gfx::Size> AthenaControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const float along = scaled(slider_thumb.w, text);
  const float across = scaled(slider_thumb.h, text);
  return orientation == layout::Orientation::horizontal
             ? gfx::Size{along, across}
             : gfx::Size{across, along};
}

gfx::Size AthenaControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void AthenaControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void AthenaControlLook::do_draw_button_background(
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

void AthenaControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags);
  if (has_area(rect)) {
    draw_drop_down(context, rect, label_color(context.palette, flags));
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void AthenaControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // never black: NewGUI writes the text in the color of the menus' items
  draw_box(context, rect, inks_of(context.palette).paper, false, flags,
           borders);
  rect = inset_sides(rect, control_inset, borders);
}

void AthenaControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies inside the border
  fill(context.canvas, rect, inks_of(context.palette).paper);
  if (popup_indicator && has_area(rect)) {
    draw_drop_down(context, rect, line_color(context.palette, flags));
  }
}

void AthenaControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  fill(context.canvas, rect, inks_of(context.palette).paper);
}

// --- Check boxes and radio buttons ---

void AthenaControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags flags) const {
  // Athena's toggle without its label: black when on
  rect = mark_square(rect);
  const Inks inks = inks_of(context.palette);
  const bool on = flags.has(ControlState::activated);
  const bool between = flags.has(ControlState::partially_activated);
  gfx::Color inside = inks.paper;
  if (between) {
    inside = flags.has(ControlState::disabled) ? inks.tint : inks.gray;
  } else if (on) {
    inside = line_color(context.palette, flags);
  }
  draw_box(context, rect, inside, on || between, flags);
}

void AthenaControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags) const {
  // the same as a disk
  rect = mark_square(rect);
  const gfx::Color paper = inks_of(context.palette).paper;
  const gfx::Color line = line_color(context.palette, flags);
  const bool on = flags.has(ControlState::activated);
  const bool marked = is_marked(flags);
  gfx::Rect disk = rect;
  const auto draw_disk = [&](const gfx::Color& color, float inset) {
    if (has_area(disk)) {
      context.canvas.fill_ellipse(disk, {.color = color});
    }
    disk = disk.inset_by_copy(inset, inset);
  };
  draw_disk(line, line_width);
  if (on && marked) {
    draw_disk(paper, marked_width - line_width);
    draw_disk(line, 0);
  } else if (!on) {
    if (marked) {
      disk = disk.inset_by_copy(marked_width - line_width,
                                marked_width - line_width);
    }
    draw_disk(paper, 0);
  }
}

// --- Text fields ---

std::optional<gfx::Color> AthenaControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags /*flags*/) const {
  return palette.get(ColorRole::document_background);
}

void AthenaControlLook::draw_text_control_border(DrawContext& context,
                                                 gfx::Rect& rect,
                                                 const gfx::Color& /*base*/,
                                                 ControlStateFlags flags,
                                                 BorderFlags borders) const {
  const Palette& palette = context.palette;
  // the mouse alone changes nothing
  const ControlStateFlags shown =
      flags & ~ControlStateFlags(ControlState::hover | ControlState::clicked);
  draw_box(context, rect, palette.get(ColorRole::document_background), false,
           shown, borders);
  if (flags.has(ControlState::invalid) && !flags.has(ControlState::disabled) &&
      has_area(rect)) {
    gfx::Rect line = rect;
    draw_lines(context.canvas, line, palette.get(ColorRole::failure), borders,
               marked_width);
  }
  rect = inset_sides(rect, control_inset, borders);
}

void AthenaControlLook::draw_spinner_button(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags,
                                            BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // Not black when pressed: NewGUI draws the sign in the color of the text.
  const Inks inks = inks_of(context.palette);
  const bool pressed = is_inverted(flags) && !flags.has(ControlState::disabled);
  fill(context.canvas, rect, pressed ? inks.tint : inks.paper);
  fill(context.canvas, {rect.x0, rect.y0, rect.x0 + line_width, rect.y1},
       line_color(context.palette, flags));
  rect.x0 += line_width;
}

std::optional<gfx::Color> AthenaControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // Athena writes white on black; NewGUI keeps the text's color
  return inks_of(palette).tint;
}

// --- Sliders ---

gfx::Color AthenaControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return inks_of(palette).paper;
}

void AthenaControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_groove, orientation);
  if (!has_area(bar)) {
    return;
  }
  draw_slider_groove(context, bar, right_fill_color, flags);
  // the part before the thumb only when the application asked for a color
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
  draw_slider_groove(context, bar, left_fill_color, flags);
  canvas.restore();
}

void AthenaControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                        const gfx::Color& /*base*/,
                                        gfx::Color fill_color,
                                        ControlStateFlags flags,
                                        layout::Orientation orientation) const {
  draw_slider_groove(context, band_of(rect, slider_groove, orientation),
                     fill_color, flags);
}

void AthenaControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  // the thumb of a scroll bar, with a border
  const Inks inks = inks_of(context.palette);
  draw_box(context, rect,
           flags.has(ControlState::disabled) ? inks.tint : inks.gray, false,
           flags);
}

void AthenaControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // there is one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void AthenaControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void AthenaControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = line_color(context.palette, flags);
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

void AthenaControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // on, black with a white thumb at the right; off, white with a gray one at
  // the left
  const Inks inks = inks_of(context.palette);
  const bool on = flags.has(ControlState::activated);
  draw_box(context, rect, on ? line_color(context.palette, flags) : inks.paper,
           on, flags);
  const gfx::Rect inside = rect.inset_by_copy(marked_width, marked_width);
  const float middle = std::floor((inside.x0 + inside.x1) / 2);
  gfx::Rect thumb = inside;
  (on ? thumb.x0 : thumb.x1) = middle;
  fill(context.canvas, thumb, on ? inks.paper : inks.gray);
}

// --- Arrows ---

void AthenaControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& base,
                                         ArrowDirection direction,
                                         ControlStateFlags flags,
                                         float tint) const {
  constexpr float arrow_size = 10;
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
               in_menu ? base : line_color(palette, flags),
               scaled(arrow_size, context.text));
  }
}

}  // namespace athenalook::details

namespace athenalook {

std::shared_ptr<const ngui::look::ControlLook> create_athena_look() {
  return std::make_shared<const details::AthenaControlLook>();
}

std::unique_ptr<ngui::look::ControlLook> create_athena_variant(
    const AthenaVariant& variant) {
  return std::make_unique<details::AthenaControlLook>(variant);
}

std::expected<void, ngui::Error> register_athena_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(athena_look_id), create_athena_look);
}

}  // namespace athenalook

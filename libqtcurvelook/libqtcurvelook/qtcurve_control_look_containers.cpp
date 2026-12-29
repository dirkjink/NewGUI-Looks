// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libqtcurvelook/private/qtcurve_colors.hpp>
#include <libqtcurvelook/private/qtcurve_control_look.hpp>
#include <libqtcurvelook/private/qtcurve_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

// The look QtCurve's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/qtcurve-look.md.

namespace qtcurvelook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
// the upper edge of the page, which lies in the bar: a line and a light one
constexpr float page_top = 2 * line_width;
// the chosen tab is this much higher than the others
constexpr float tab_gap = 2;

// --- Progress bars: with the room for the shadow around them ---
constexpr float bar_height = 22;

// --- Scroll bars ---
constexpr float scroll_bar_size = 15;
constexpr float scroll_groove = 5;

// Turns what is drawn for a tab above its page to the side of \a bar at which
// the tabs stand. `x` goes along the bar and `y` towards the page.
struct TabSpace {
  gfx::Rect bar;
  Border side;

  [[nodiscard]] bool upright() const {
    return side == Border::left || side == Border::right;
  }

  [[nodiscard]] float length() const {
    return upright() ? bar.height() : bar.width();
  }

  [[nodiscard]] float depth() const {
    return upright() ? bar.width() : bar.height();
  }

  [[nodiscard]] gfx::Point point(gfx::Point at) const {
    switch (side) {
      case Border::top:
        return {bar.x0 + at.x, bar.y0 + at.y};
      case Border::bottom:
        return {bar.x0 + at.x, bar.y1 - at.y};
      case Border::left:
        return {bar.x0 + at.y, bar.y0 + at.x};
      case Border::right:
        return {bar.x1 - at.y, bar.y0 + at.x};
    }
    return at;
  }

  [[nodiscard]] gfx::Rect rect(const gfx::Rect& of) const {
    const gfx::Point a = point({of.x0, of.y0});
    const gfx::Point b = point({of.x1, of.y1});
    return {std::min(a.x, b.x), std::min(a.y, b.y), std::max(a.x, b.x),
            std::max(a.y, b.y)};
  }
};

// A tab: a box whose two outer corners are round. The chosen one is open to its
// page and has a light line at its sides.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              bool chosen, ControlStateFlags flags) {
  const TabSpace space{.bar = rect, .side = side};
  const float bottom = space.depth() - page_top;
  if (!has_area(rect) || space.length() <= 2 * corner_radius ||
      bottom <= tab_gap + corner_radius) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  const bool upright = space.upright();
  const BorderFlags borders =
      upright ? BorderFlags(side) | Border::top | Border::bottom
              : BorderFlags(side) | Border::left | Border::right;
  const float top = chosen ? 0 : tab_gap;
  // it gets darker from above or from the left, whichever side the page is at
  const bool after = side == Border::bottom || side == Border::right;
  Face face =
      after ? face_of(theme.panel, 1, 0.955F) : face_of(theme.panel, 1.03F, 1);
  if (!chosen) {
    face = after ? face_of(theme.panel, 0.9F, 0.86F)
                 : face_of(theme.panel, 0.93F, 0.895F);
  }
  const Border from = upright ? Border::left : Border::top;
  const bool focus = shows_focus(flags);
  const bool glowing = focus || (!chosen && flags.has(ControlState::hover) &&
                                 !flags.has(ControlState::disabled));
  const auto layer = [&](float inset, float end, const gfx::Paint& paint) {
    fill_round(canvas,
               space.rect({inset, top + inset, space.length() - inset, end}),
               radii_of(borders, corner_radius - inset), paint);
  };
  float inset = 0;
  if (glowing) {
    // around the line, where the tabs beside it leave room
    layer(inset, bottom,
          {.color = over(shade(theme.accent, factor::glow).with_alpha(0.65F),
                         theme.panel)});
    inset += line_width;
  }
  layer(inset, bottom + (chosen ? line_width : 0),
        {.color = glowing ? shade(theme.accent, factor::line) : theme.line()});
  inset += line_width;
  const float end = chosen ? space.depth() : bottom;
  if (chosen) {
    layer(inset, end, {.color = shade(theme.panel, factor::light)});
    inset += line_width;
  }
  const gfx::Rect surface =
      space.rect({inset, top + inset, space.length() - inset, end});
  if (has_area(surface)) {
    layer(inset, end, face_paint(surface, face, from));
  }
}

// The box of a scroll bar's part that NewGUI gave without the bar's lines at
// the sides.
gfx::Rect across_bar(const gfx::Rect& rect, layout::Orientation orientation) {
  return orientation == layout::Orientation::vertical
             ? gfx::Rect{rect.x0 - line_width, rect.y0, rect.x1 + line_width,
                         rect.y1}
             : gfx::Rect{rect.x0, rect.y0 - line_width, rect.x1,
                         rect.y1 + line_width};
}

// The thumb of a scroll bar, from side to side of it. It looks the same under
// the mouse and while it is held.
void draw_bar_thumb(gfx::Canvas& canvas, const gfx::Rect& rect,
                    const Theme& theme, ControlStateFlags flags,
                    layout::Orientation orientation) {
  const bool level = orientation == layout::Orientation::horizontal;
  const gfx::Color color =
      flags.has(ControlState::disabled) ? theme.panel : theme.button;
  const bool hovered =
      !flags.has(ControlState::disabled) &&
      flags.has_any(ControlState::hover | ControlState::clicked);
  Skin skin = skin_of(color, hovered ? Tone::hover : Tone::rest);
  const gfx::Color grip = skin.line;
  if (hovered) {
    skin.line = shade(theme.accent, factor::thumb_line);
  }
  gfx::Rect box = rect;
  const float half = std::floor(std::min(rect.width(), rect.height()) / 2);
  draw_box(canvas, box, skin, level ? Border::top : Border::left,
           ngui::look::all_borders, std::min(corner_radius, half));
  draw_grip(canvas, rect, grip, orientation);
}

// The line of \a rect at \a side.
gfx::Rect side_of(const gfx::Rect& rect, Border side) {
  switch (side) {
    case Border::left:
      return {rect.x0, rect.y0, rect.x0 + line_width, rect.y1};
    case Border::top:
      return {rect.x0, rect.y0, rect.x1, rect.y0 + line_width};
    case Border::right:
      return {rect.x1 - line_width, rect.y0, rect.x1, rect.y1};
    case Border::bottom:
      return {rect.x0, rect.y1 - line_width, rect.x1, rect.y1};
  }
  return rect;
}

}  // namespace

// --- Progress bars ---
void QtCurveControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         const gfx::Color& bar_color,
                                         float progress_position) const {
  gfx::Rect bar = band_of(rect, scaled(bar_height, context.text),
                          layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  bar = bar.inset_by_copy(around, around);
  if (!has_area(bar)) {
    return;
  }
  constexpr float radius = 3;
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  const gfx::Color color = over(bar_color, theme.panel);
  gfx::Rect done{bar.x0, bar.y0, std::min(bar.x1, progress_position), bar.y1};
  draw_relief(canvas, bar, theme, Relief::sunk, ngui::look::all_borders,
              radius);
  draw_box(canvas, bar,
           {.face = face_of(theme.panel, 0.84F, 0.925F), .line = theme.line()},
           Border::top, ngui::look::all_borders, radius);
  if (!(done.width() > 2 * line_width)) {
    return;
  }
  // a light line inside the dark one, and in it the surface, darkest in the
  // middle
  constexpr float upper = 1.03F;
  constexpr float darkest = 0.935F;
  constexpr float lower = 0.995F;
  const auto layer = [&](float round, const gfx::Paint& paint) {
    fill_round(canvas, done, gfx::Radii::uniform(round), paint);
    done = done.inset_by_copy(line_width, line_width);
    return has_area(done);
  };
  if (!layer(radius, {.color = shade(color, factor::strong)}) ||
      !layer(radius - line_width, {.color = shade(color, factor::glow)})) {
    return;
  }
  const float middle = std::round((done.y0 + done.y1) / 2);
  const gfx::Rect above{done.x0, done.y0, done.x1, middle};
  const gfx::Rect below{done.x0, middle, done.x1, done.y1};
  fill(canvas, above, face_paint(above, face_of(color, upper, darkest)));
  fill(canvas, below, face_paint(below, face_of(color, darkest, lower)));
}

// --- Tabs ---

void QtCurveControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags /*flags*/,
                                        BorderFlags /*borders*/,
                                        BorderStyle /*border_style*/,
                                        Border side) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  fill(context.canvas, rect, theme.panel);
  if (const TabSpace space{.bar = rect, .side = side};
      space.depth() > page_top) {
    // the upper edge of the page
    const float from = space.depth() - page_top;
    fill(context.canvas,
         space.rect({0, from, space.length(), from + line_width}),
         theme.line());
    fill(context.canvas,
         space.rect({0, from + line_width, space.length(), space.depth()}),
         shade(theme.panel, factor::light));
  }
}

void QtCurveControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, flags);
}

void QtCurveControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false, flags);
}

void QtCurveControlLook::draw_tab_content_frame(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                BorderFlags borders) const {
  const Theme theme = theme_of(context.palette);
  if (has_area(rect)) {
    // The side left open belongs to the bar, whose last row of pixels lies in
    // the rectangle: it stays.
    fill(context.canvas,
         inset_sides(rect, line_width, ngui::look::all_borders & ~borders),
         theme.panel);
    gfx::Rect inside = rect;
    draw_lines(context.canvas, inside, theme.line(), borders);
    draw_lines(context.canvas, inside, shade(theme.panel, factor::light),
               borders);
  }
  rect = inset_sides(rect, 2 * line_width, borders);
}

std::optional<gfx::Color> QtCurveControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void QtCurveControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     BorderStyle border_style,
                                     ControlStateFlags /*flags*/,
                                     BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  draw_lines(context.canvas, rect, theme_of(context.palette).line(), borders);
}

void QtCurveControlLook::draw_raised_border(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags /*flags*/,
                                            BorderFlags borders) const {
  draw_lines(context.canvas, rect, theme_of(context.palette).line(), borders);
}

void QtCurveControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          BorderFlags borders) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  // widgets::GroupBox as a separator draws one side: a line that fades towards
  // its ends
  if (borders != ngui::look::all_borders) {
    for (const Border side :
         {Border::left, Border::top, Border::right, Border::bottom}) {
      if (borders.has(side)) {
        draw_fading_line(canvas, side_of(rect, side), theme.line());
      }
    }
    rect = inset_sides(rect, line_width, borders);
    return;
  }
  // a surface a little darker than the window, in one color, because the views
  // on it draw their background in it; the line fades towards the bottom
  constexpr float group_room = 6;
  constexpr float radius = 4;
  const gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
  fill_round(canvas, rect, gfx::Radii::uniform(radius),
             face_paint(rect, {.start = theme.line(), .end = theme.panel}));
  if (has_area(inside)) {
    fill_round(canvas, inside, gfx::Radii::uniform(radius - line_width),
               {.color = shade(theme.panel, factor::group)});
  }
  rect = rect.inset_by_copy(group_room, group_room);
}

std::optional<gfx::Color> QtCurveControlLook::group_background(
    const Palette& palette) const {
  // widgets::GroupBox puts the label above the frame then
  return shade(palette.get(ColorRole::panel_background), factor::group);
}

void QtCurveControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& base,
                                       layout::Orientation /*orientation*/,
                                       ControlStateFlags /*flags*/,
                                       BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  fill(context.canvas, rect, base);
  // a light dot in the middle, with a shadow at its upper left
  constexpr float dot_size = 5;
  constexpr float shadow_part = 0.6F;
  constexpr float dot_light = 1.1F;
  const Theme theme = theme_of(context.palette);
  if (std::min(rect.width(), rect.height()) < dot_size) {
    return;
  }
  gfx::Rect dot = box_in(rect, {dot_size, dot_size});
  constexpr float round = dot_size / 2;
  fill_round(context.canvas, dot, gfx::Radii::uniform(round),
             {.color = theme.line().with_alpha(shadow_part)});
  dot.x0 += line_width;
  dot.y0 += line_width;
  fill_round(context.canvas, dot, gfx::Radii::uniform(round - (line_width / 2)),
             {.color = shade(theme.panel, dot_light)});
}

void QtCurveControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  if (border_style == BorderStyle::plain) {
    draw_lines(
        context.canvas, rect,
        shows_focus(flags) ? shade(theme.accent, factor::line) : theme.line(),
        borders);
    return;
  }
  // the edge of a text field, with a pale line all around; the corners between
  // the scroll bars have the window's color
  constexpr float pale = 0.3F;
  gfx::Canvas& canvas = context.canvas;
  fill(canvas, rect, theme.panel);
  gfx::Rect line = rect;
  draw_hollow(canvas, line, theme, theme.base, borders);
  if (shows_focus(flags)) {
    draw_ring(canvas, rect, shade(theme.accent, factor::line), borders);
  }
  const gfx::Rect inside = inset_sides(line, line_width, borders);
  fill_round(canvas, line, radii_of(borders, corner_radius - line_width),
             {.color = over(theme.line().with_alpha(pale), theme.base)});
  fill(canvas, inside, theme.panel);
  rect = inside;
}

// --- Scroll bars ---

float QtCurveControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool QtCurveControlLook::has_scroll_bar_arrows() const { return true; }

void QtCurveControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the groove between the two arrows; the thumb is drawn over it
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  const bool level = orientation == layout::Orientation::horizontal;
  fill(canvas, rect, theme.panel);
  gfx::Rect groove = band_of(rect, scroll_groove, orientation);
  const gfx::Rect inside = rect.inset_by_copy(level ? scroll_bar_size : 0,
                                              level ? 0 : scroll_bar_size);
  if (level) {
    groove.x0 = inside.x0;
    groove.x1 = inside.x1;
  } else {
    groove.y0 = inside.y0;
    groove.y1 = inside.y1;
  }
  if (!has_area(groove)) {
    return;
  }
  // with nothing to scroll the thumb takes the whole length
  if (flags.has(ControlState::disabled)) {
    draw_bar_thumb(canvas, inside, theme, flags, orientation);
    return;
  }
  constexpr float radius = 2;
  draw_relief(canvas, groove, theme, Relief::sunk, ngui::look::all_borders,
              radius);
  draw_box(canvas, groove,
           {.face = face_of(theme.panel, 0.86F, 0.925F), .line = theme.line()},
           level ? Border::top : Border::left, ngui::look::all_borders, radius);
}

void QtCurveControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void QtCurveControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew it
}

void QtCurveControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  // an arrow without a box; the accent says that it scrolls
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  gfx::Color color = disabled ? disabled_color(theme) : theme.text;
  if (!disabled && (down || flags.has(ControlState::hover))) {
    color = shade(theme.accent, factor::strong);
  }
  draw_arrow(context.canvas, rect, direction, color);
}

void QtCurveControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               layout::Orientation orientation,
                                               KnobStyle /*knob_style*/) const {
  if (flags.has(ControlState::disabled) || !has_area(rect)) {
    return;
  }
  draw_bar_thumb(context.canvas, across_bar(rect, orientation),
                 theme_of(context.palette), flags, orientation);
}

}  // namespace qtcurvelook::details

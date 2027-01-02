// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/private/jugendstil_colors.hpp>
#include <libjugendstillook/private/jugendstil_drawing.hpp>
#include <libjugendstillook/private/jugendstil_tree_drawing.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/control_look.hpp>

#include <algorithm>
#include <cmath>

namespace jugendstillook::details::tree {
namespace {
using ngui::look::ControlState;

// The gallery reserves 17 pixels, including a one-pixel rim either side.
// Keep the original framing and scale of the 32-pixel archive bars.
constexpr float wide_track = 24;
constexpr float wide_inside = wide_track - 2;

gfx::RRect shell(gfx::Rect box, float inset, float radius) {
  return {.rect = box.inset_by_copy(inset, inset),
          .radii = gfx::Radii::uniform(std::max(0.F, radius - inset))};
}

void coat(gfx::Canvas& canvas, gfx::Rect box, float inset, float radius,
          gfx::Color color) {
  canvas.fill_rrect(shell(box, inset, radius), {.color = color});
}

float extent(gfx::Rect box, bool vertical) {
  return vertical ? box.height() : box.width();
}

gfx::Point shift(gfx::Point origin, float amount, bool vertical) {
  return vertical ? gfx::Point{origin.x, origin.y + amount}
                  : gfx::Point{origin.x + amount, origin.y};
}

// Each pair of stems meets its neighbor on the center line. Fit whole
// repeats between the arrow buttons. Narrow the motif across the bar
// more than along it, so each turn of the vine still has room for a leaf.
void narrow_vine(gfx::Canvas& canvas, gfx::Rect box, bool vertical, float unit,
                 float opacity) {
  const float margin = extent(box, !vertical) - 1;
  const float span = extent(box, vertical) - (2 * margin);
  if (span < 12 || margin < 4) {
    return;
  }
  constexpr float repeat = 101.09F;
  const float pitch = repeat * std::sqrt(unit);
  const auto count =
      static_cast<int>(std::clamp(std::round(span / pitch), 1.F, 128.F));
  const auto step = span / static_cast<float>(count);
  const auto start = shift(center(box), -span / 2, vertical);
  for (int i = 0; i < count; ++i) {
    motif(canvas, Motif::vine,
          {.at = shift(start, static_cast<float>(i) * step, vertical),
           .x = step / repeat,
           .y = unit,
           .vertical = vertical,
           .opacity = opacity});
  }
}

}  // namespace

void track(DrawContext& ctx, gfx::Rect box, bool vertical,
           ControlStateFlags flags) {
  const auto across = extent(box, !vertical);
  const float unit = across / 32;
  const bool compact = across < wide_track;
  const bool disabled = flags.has(ControlState::disabled);
  const auto& palette = ctx.palette;
  auto& canvas = ctx.canvas;
  const auto r = 13.4F * unit;
  const auto dark_page = compact ? hex(0x1B3C33) : hex(0x2F5046);
  const auto page = palette.is_dark() ? dark_page : hex(0xF8EECF);
  coat(canvas, box, .3F * unit, r, hex(0x143E33));
  coat(canvas, box, 1.6F * unit, r, trim);
  coat(canvas, box, 2.34F * unit, r, hex(0xFFFBDD));
  coat(canvas, box, 3 * unit, r, hex(0xD7BF87));
  coat(canvas, box, 3.7F * unit, r, page);
  if (disabled && !compact) {
    return;
  }
  canvas.save();
  canvas.clip_rrect(shell(box, 3.7F * unit, r));
  if (compact) {
    narrow_vine(canvas, box, vertical, unit, disabled ? .82F : 1.F);
    canvas.restore();
    return;
  }
  const auto length = extent(box, vertical);
  const auto start = shift(center(box), (-length / 2) + (34 * unit), vertical);
  const auto pitch = 101 * unit;
  // Limit work even for an enormous offscreen rectangle.
  for (int i = 0; i < 128 && static_cast<float>(i) * pitch < length; ++i) {
    motif(canvas, Motif::vine,
          {.at = shift(start, static_cast<float>(i) * pitch, vertical),
           .x = unit,
           .y = unit,
           .vertical = vertical,
           .opacity = .82F});
  }
  canvas.restore();
}

void scroll_button(DrawContext& ctx, gfx::Rect box,
                   ngui::look::ArrowDirection direction,
                   ControlStateFlags flags, bool down) {
  using ngui::look::ArrowDirection;
  const bool vertical =
      direction == ArrowDirection::up || direction == ArrowDirection::down;
  const bool first =
      direction == ArrowDirection::up || direction == ArrowDirection::left;
  const auto unit = std::min(box.width(), box.height()) / 30;
  const auto inset = std::min(1.F, unit);
  const auto active = down ? focus : enamel;
  const auto back = flags.has(ControlState::disabled) ? hex(0x698374) : active;
  auto& canvas = ctx.canvas;
  const auto round = 11 * unit;
  const auto a = first ? round : 0;
  const auto b = first ? 0 : round;
  const gfx::Radii radii = vertical
                               ? gfx::Radii{.tl = a, .tr = a, .br = b, .bl = b}
                               : gfx::Radii{.tl = a, .tr = b, .br = b, .bl = a};
  const gfx::RRect face{.rect = box.inset_by_copy(inset, inset),
                        .radii = radii};
  canvas.fill_rrect(face, {.color = back});
  canvas.stroke_rrect(face, {.color = trim, .stroke_width = unit});
  motif(canvas, Motif::arrow,
        {.at = center(box),
         .x = first ? unit : -unit,
         .y = unit,
         .vertical = vertical});
}

void scroll_thumb(DrawContext& ctx, gfx::Rect box, bool vertical,
                  ControlStateFlags flags) {
  auto& canvas = ctx.canvas;
  const auto across = extent(box, !vertical);
  const auto unit = across / 30;
  const auto length = extent(box, vertical);
  const auto disabled = flags.has(ControlState::disabled);
  const auto compact = across < wide_inside;
  // NewGUI keeps partially_activated on scrollable bars when a window
  // loses focus. Keep that position visible, but leave short lists clear.
  if (compact && disabled && !flags.has(ControlState::partially_activated)) {
    return;
  }
  const auto base =
      compact ? mix(enamel, ctx.palette.get(ColorRole::scroll_bar_thumb), .3F)
              : enamel;
  const auto resting =
      lookcommon::is_hot(flags) ? mix(base, ivory, .15F) : base;
  const auto held =
      lookcommon::is_pressed(flags) || flags.has(ControlState::activated);
  const auto active = held ? focus : resting;
  const auto face = disabled ? hex(0x989685) : active;
  const auto r = 10.8F * unit;
  coat(canvas, box, 0, r, hex(0x0E382D));
  coat(canvas, box, .9F * unit, r, hex(0xBD8C3A));
  coat(canvas, box, 1.72F * unit, r, hex(0xFFE5A0));
  coat(canvas, box, 2.25F * unit, r, face);
  const auto at = center(box);
  if (length < 14 * unit || across < 8) {
    return;
  }
  canvas.save();
  canvas.clip_rrect(shell(box, 2 * unit, r));
  const float alpha = disabled ? .45F : 1.F;
  if (length > 65 * unit) {
    const auto natural = compact ? std::sqrt(unit) : unit;
    const auto spread = std::min(natural, (length - (12 * unit)) / 158);
    for (const float sign : {1.F, -1.F}) {
      motif(canvas, Motif::feather,
            {.at = at,
             .x = sign * spread,
             .y = unit,
             .vertical = vertical,
             .opacity = alpha});
    }
  }
  const auto seal = std::min(unit, length / 32);
  motif(
      canvas, vertical ? Motif::violet_seal : Motif::red_seal,
      {.at = at, .x = seal, .y = seal, .vertical = vertical, .opacity = alpha});
  canvas.restore();
}

}  // namespace jugendstillook::details::tree

// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/private/jugendstil_colors.hpp>
#include <libjugendstillook/private/jugendstil_drawing.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/path.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>

namespace jugendstillook::details {
namespace {

// A local coordinate system for the repeated, reflected and rotated parts.
// Paths go to Canvas at the actual control size, including at fractional DPI.
struct Motif {
  gfx::Point origin;
  gfx::Point along;
  gfx::Point across;

  gfx::Point operator()(float u, float v) const {
    return {origin.x + (along.x * u) + (across.x * v),
            origin.y + (along.y * u) + (across.y * v)};
  }
};

Motif axes(const Spray& spray) {
  const float x = spray.reverse ? -spray.length : spray.length;
  const float y = spray.height / 2;
  if (spray.vertical) {
    return {.origin = spray.origin, .along = {0, x}, .across = {y, 0}};
  }
  return {.origin = spray.origin, .along = {x, 0}, .across = {0, y}};
}

// A scalloped petal. The long ridges converge on the seed capsule.
void petal(gfx::Canvas& canvas, const Motif& p, gfx::Color red, float radius) {
  gfx::Path path;
  path.move_to(p(0, 0.12F));
  path.cubic_to(p(-0.2F, -0.02F), p(-0.84F, -0.38F), p(-0.59F, -0.69F));
  path.cubic_to(p(-0.54F, -0.86F), p(-0.4F, -0.84F), p(-0.32F, -0.92F));
  path.cubic_to(p(-0.22F, -1.03F), p(-0.12F, -0.95F), p(0, -0.99F));
  path.cubic_to(p(0.1F, -1.01F), p(0.24F, -1.01F), p(0.35F, -0.91F));
  path.cubic_to(p(0.63F, -0.89F), p(0.71F, -0.66F), p(0.58F, -0.48F));
  path.cubic_to(p(0.43F, -0.21F), p(0.16F, -0.22F), p(0, 0.12F));
  path.close();
  canvas.fill_path(path, {.color = red});
  if (radius < 6) {
    return;
  }
  const auto line = std::clamp(radius * 0.026F, 0.46F, 1.4F);
  canvas.stroke_path(path, {.color = hex(0x751F15), .stroke_width = line});
  path.clear();
  path.move_to(p(-0.4F, -0.78F));
  path.cubic_to(p(-0.26F, -0.76F), p(-0.09F, -0.58F), p(0, -0.2F));
  path.move_to(p(0.08F, -0.19F));
  path.cubic_to(p(0.15F, -0.6F), p(0.32F, -0.71F), p(0.47F, -0.78F));
  canvas.stroke_path(path,
                     {.color = hex(0xFFAF52, 0.78F), .stroke_width = line});
  if (radius >= 11) {
    path.clear();
    path.move_to(p(-0.15F, -0.91F));
    path.cubic_to(p(-0.22F, -0.66F), p(0.01F, -0.51F), p(0, -0.13F));
    path.move_to(p(0.33F, -0.85F));
    path.cubic_to(p(0.32F, -0.59F), p(0.02F, -0.56F), p(0.02F, -0.2F));
    path.move_to(p(-0.5F, -0.66F));
    path.cubic_to(p(-0.37F, -0.52F), p(-0.27F, -0.57F), p(-0.1F, -0.25F));
    canvas.stroke_path(
        path, {.color = hex(0x8B170C, 0.64F), .stroke_width = line * 0.68F});
  }
}

// One of the two curving leaves, in coordinates relative to the branch.
void lance(gfx::Canvas& canvas, const Motif& p, gfx::Color color) {
  gfx::Path blade;
  blade.move_to(p(0, 0));
  blade.cubic_to(p(0.38F, 0.12F), p(0.43F, 1.08F), p(1, 0.82F));
  blade.cubic_to(p(0.8F, 0.7F), p(0.86F, 0.46F), p(0.51F, 0.32F));
  blade.cubic_to(p(0.69F, 0.31F), p(0.77F, 0.35F), p(0.81F, 0.27F));
  blade.cubic_to(p(0.45F, 0.34F), p(0.33F, -0.08F), p(0, 0));
  blade.close();
  canvas.fill_path(blade, {.color = color});
}

void scroll(gfx::Canvas& canvas, const Motif& p, gfx::Color color,
            float width) {
  gfx::Path path;
  path.move_to(p(0, 0));
  path.cubic_to(p(0.38F, -0.14F), p(0.32F, -0.86F), p(0.68F, -0.84F));
  path.cubic_to(p(1.07F, -0.83F), p(1.03F, 0.31F), p(0.71F, 0.21F));
  path.cubic_to(p(0.54F, 0.16F), p(0.65F, -0.4F), p(0.76F, -0.19F));
  canvas.stroke_path(
      path,
      {.color = color, .stroke_width = width, .cap = gfx::Paint::Cap::round});
  canvas.fill_ellipse(disk(p(0.76F, -0.19F), width * 1.12F), {.color = color});
}

}  // namespace

// Dragonfly with two pairs of translucent wings and a segmented abdomen.
// It occupies the space opposite the three window buttons on wide frames.
void dragonfly(gfx::Canvas& canvas, gfx::Point origin, bool active) {
  const auto trim = active ? gold : hex(0xCABF9D);
  const auto wing = active ? hex(0x59B9B0) : hex(0x8BADA2);
  const auto glass = active ? hex(0x206E66) : hex(0x546F65);
  for (const float side : {-1.0F, 1.0F}) {
    const Motif p{.origin = origin, .along = {side, 0}, .across = {0, 1}};
    gfx::Path wings;
    wings.move_to(p(1, -5));
    wings.cubic_to(p(8, -11), p(24, -16), p(32, -12));
    wings.cubic_to(p(36, -9), p(22, -5), p(10, -5));
    wings.cubic_to(p(15, -3), p(27, -4), p(26, 1));
    wings.cubic_to(p(24, 7), p(8, 0), p(1, -3));
    wings.close();
    canvas.fill_path(wings,
                     lookcommon::falling_paint(disk(origin, 12), wing, glass));
    canvas.stroke_path(wings, {.color = trim, .stroke_width = 0.85F});
    gfx::Path veins;
    veins.move_to(p(1, -5));
    veins.cubic_to(p(8, -6), p(17, -11), p(31, -11));
    veins.move_to(p(2, -4));
    veins.cubic_to(p(12, -5), p(16, 1), p(25, 1));
    veins.move_to(p(13, -6));
    veins.line_to(p(20, -10));
    veins.line_to(p(17, -13));
    veins.move_to(p(13, 1));
    veins.line_to(p(17, -1));
    veins.line_to(p(21, -3));
    canvas.stroke_path(veins, {.color = ivory, .stroke_width = 0.55F});
    canvas.fill_ellipse(disk(p(26, -10), 1.5F), {.color = trim});
    canvas.fill_ellipse(disk(p(1.4F, -8), 1.5F), {.color = trim});
  }
  const auto [x, y] = origin;
  diamond(canvas, {x, y + 6}, 2.1F, 10, trim);
  for (int i = 0; i < 4; i++) {
    canvas.fill_ellipse(disk({x, y + 1 + (static_cast<float>(i) * 3)}, 1.06F),
                        {.color = glass});
  }
  canvas.fill_ellipse(disk({x, y - 4}, 4), {.color = trim});
  canvas.fill_ellipse(disk({x, y - 4}, 2.8F),
                      {.color = active ? poppy : glass});
  canvas.fill_ellipse(disk({x - 1, y - 5}, 0.84F), {.color = ivory});
}

void blossom(gfx::Canvas& canvas, gfx::Point point, float radius) {
  if (radius < 2) {
    return;
  }
  // Alternate rear and front petals. A slightly broader front lip gives
  // the poppy its cupped silhouette even on the smallest radio buttons.
  constexpr auto directions = std::to_array<gfx::Point>({{-0.51F, -0.73F},
                                                         {0.62F, -0.66F},
                                                         {-0.1F, -0.98F},
                                                         {-0.95F, 0.06F},
                                                         {0.95F, 0.13F},
                                                         {0.0F, 0.83F}});
  constexpr std::array colors{hex(0xBF2913), hex(0xD63412), poppy,
                              hex(0xFF5624), hex(0xE33414), poppy};
  for (std::size_t i = 0; i < directions.size(); ++i) {
    const auto [x, y] = directions.at(i);
    petal(canvas,
          {.origin = point,
           .along = {-y * radius, x * radius},
           .across = {-x * radius, -y * radius}},
          colors.at(i), radius);
  }
  // A solid eye survives at icon sizes. Larger medallions have a ring
  // of individual stamens and a fluted seed head.
  if (radius < 7) {
    canvas.fill_ellipse(disk(point, radius * 0.32F), {.color = night});
    canvas.fill_ellipse(disk(point, radius * 0.17F), {.color = gold});
    return;
  }
  const int count = radius < 12 ? 10 : 22;
  const float step = 2 * std::numbers::pi_v<float> / static_cast<float>(count);
  gfx::Path stamens;
  gfx::Path flutes;
  for (int i = 0; i < count; ++i) {
    const auto angle = static_cast<float>(i) * step;
    const float x = radius * std::cos(angle);
    const float y = radius * std::sin(angle);
    const float h = (i % 2 == 0) ? 0.4F : 0.345F;
    const gfx::Point tip{point.x + (x * h), point.y + (y * h)};
    stamens.move_to(point);
    stamens.line_to(tip);
    canvas.fill_ellipse(disk(tip, std::max(0.55F, radius * 0.046F)),
                        {.color = night});
    if (i % 2 == 0) {
      flutes.move_to(point);
      flutes.line_to({point.x + (x * 0.15F), point.y + (y * 0.15F)});
    }
  }
  canvas.stroke_path(
      stamens,
      {.color = night, .stroke_width = std::max(0.65F, radius * 0.03F)});
  canvas.fill_ellipse(disk(point, radius * 0.245F), {.color = night});
  canvas.fill_ellipse(disk(point, radius * 0.185F), {.color = gold});
  if (radius >= 12) {
    canvas.stroke_path(
        flutes,
        {.color = pine, .stroke_width = std::max(0.65F, radius * 0.035F)});
  }
}

void medallion(gfx::Canvas& canvas, gfx::Rect square, bool flowering,
               gfx::Color edge) {
  if (!lookcommon::has_area(square)) {
    return;
  }
  inlay(canvas, lookcommon::capsule_of(square), edge, gold, ivory);
  const float radius = std::min(square.width(), square.height()) / 2;
  if (flowering) {
    blossom(canvas, center(square), radius * 0.73F);
  } else if (radius >= 4) {
    diamond(canvas, center(square), radius * 0.36F, radius * 0.52F, edge);
  }
}

void sprig(gfx::Canvas& canvas, const Spray& spray, gfx::Color stem,
           gfx::Color foliage) {
  const auto p = axes(spray);
  lance(canvas, p, foliage);
  lance(canvas,
        {.origin = p.origin,
         .along = p.along,
         .across = {-p.across.x, -p.across.y}},
        foliage);
  gfx::Path branch;
  branch.move_to(p(0, 0));
  branch.cubic_to(p(0.4F, 0.21F), p(0.64F, -0.26F), p(0.94F, 0));
  branch.cubic_to(p(0.6F, -0.04F), p(0.49F, 0.38F), p(0, 0));
  branch.close();
  canvas.fill_path(branch, {.color = stem});
  canvas.fill_ellipse(disk(p(0.92F, 0), 0.95F), {.color = stem});
}

void button_spray(gfx::Canvas& canvas, const Spray& spray, gfx::Color stem,
                  gfx::Color foliage) {
  const auto p = axes(spray);
  gfx::Path twigs;
  for (const float sign : {1.F, -1.F}) {
    gfx::Path blade;
    blade.move_to(p(0, 0));
    blade.cubic_to(p(0.36F, 0.4F * sign), p(0.27F, 0.91F * sign),
                   p(0.89F, 0.9F * sign));
    blade.cubic_to(p(0.67F, 0.74F * sign), p(0.64F, 0.46F * sign),
                   p(0.32F, 0.33F * sign));
    blade.close();
    canvas.fill_path(blade, {.color = foliage});
    twigs.move_to(p(0, 0));
    twigs.cubic_to(p(0.48F, 0.46F * sign), p(0.27F, 1.08F * sign),
                   p(1, 1.01F * sign));
  }
  canvas.stroke_path(twigs, {.color = stem, .stroke_width = 0.85F});
  if (spray.length >= 13) {
    scroll(canvas,
           {.origin = p(0.26F, 0),
            .along = {p.along.x * 0.78F, 0},
            .across = {0, p.across.y * 0.46F}},
           stem, 0.95F);
    diamond(canvas, p(0.78F, 0.31F), 2.7F, 1.25F, stem);
  }
}

void flourish(gfx::Canvas& canvas, const Spray& spray, bool active) {
  const auto p = axes(spray);
  const auto metal_color = active ? gold : hex(0xC2B693);
  const auto foliage = active ? hex(0xA9BD6B) : hex(0x9EAE98);
  const float sign = spray.reverse ? -1.0F : 1.0F;
  const float reach = std::min(78.0F, spray.length * 0.65F);
  const float half = spray.height / 2;
  const auto at = [&](float offset) {
    return gfx::Point{p.origin.x + (sign * offset), p.origin.y};
  };

  // The straight part takes up spare width. The curls and leaves keep
  // their proportions as the window is resized.
  const auto root = at(reach);
  const auto end = at(spray.length);
  gfx::Path stem;
  stem.move_to(p.origin);
  stem.cubic_to({at(reach * 0.46F).x, p.origin.y + (half * 1.55F)},
                {at(reach * 0.69F).x, p.origin.y - (half * 0.32F)}, root);
  stem.line_to(end);
  canvas.stroke_path(stem, {.color = metal_color, .stroke_width = 1.05F});
  scroll(canvas,
         {.origin = p.origin,
          .along = {sign * reach * 0.77F, 0},
          .across = {0, half}},
         metal_color, 1.1F);
  lance(canvas,
        {.origin = at(4),
         .along = {sign * reach * 0.55F, 0},
         .across = {0, half}},
        foliage);
  lance(canvas,
        {.origin = at(reach * 0.31F),
         .along = {sign * reach * 0.56F, 0},
         .across = {0, -half}},
        foliage);
  lance(canvas,
        {.origin = at(reach * 0.54F),
         .along = {sign * reach * 0.52F, 0},
         .across = {0, half * 0.83F}},
        metal_color);
  diamond(canvas, root, 4, 2.4F, metal_color);
  diamond(canvas, end, 4, 2.4F, metal_color);
  if (spray.length > 140) {
    sprig(
        canvas,
        {.origin = end, .length = 33, .height = 15, .reverse = !spray.reverse},
        metal_color, foliage);
    diamond(canvas, at(spray.length - 40), 2.8F, 1.5F, metal_color);
  }
  if (active) {
    medallion(canvas, disk(p.origin, half * 0.86F), true, brass);
  } else {
    diamond(canvas, p.origin, 5, 8, metal_color);
  }
}

}  // namespace jugendstillook::details

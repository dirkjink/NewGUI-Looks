// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/colors.hpp>
#include <liblookcommon/drawing.hpp>
#include <liblookcommon/shadow.hpp>
#include <liblookcommon/testing/controls.hpp>
#include <liblookcommon/testing/pixels.hpp>
#include <liblookcommon/testing/text_systems.hpp>

#include <gtest/gtest.h>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/flat_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/test/image.hpp>
#include <libngui/text/text_system.hpp>

#include <array>
#include <functional>
#include <limits>
#include <string>
#include <string_view>

namespace {

using namespace ngui;
using namespace lookcommon;
namespace helpers = lookcommon::testing;
using layout::Orientation;
using look::ArrowDirection;
using look::Border;
using look::BorderFlags;
using look::ControlState;
using look::ControlStateFlags;

constexpr gfx::Rect box{1, 1, 7, 6};
constexpr gfx::Color red = helpers::color(0xFF0000);

// What \a draw leaves on a white image of 8 x 7.
test::Image drawn(const std::function<void(gfx::Canvas&)>& draw) {
  return helpers::draw_control(
      *look::create_flat_look(), look::Palette::light(), 8, 7,
      [&draw](const look::ControlLook& /*look*/, look::DrawContext& context,
              gfx::Rect& rect) {
        context.canvas.fill_rect(rect, {.color = helpers::color(0xFFFFFF)});
        draw(context.canvas);
      });
}

// The red pixels of that image as '#'.
std::string red_pixels(const std::function<void(gfx::Canvas&)>& draw) {
  return helpers::pattern(drawn(draw), {0, 0, 8, 7}, helpers::rgb(0xFF0000));
}

TEST(GeometryTest, KeepsPartsInsideTheirRectangle) {
  // What is tested: band_of(), box_in(), square_in(), inset_sides() and both
  //   strip_of() for parts that fit, and for ones larger than the rectangle.
  // Success criteria: the measured places, on whole pixels where promised; a
  //   part that is too large is as large as the rectangle.
  // Why it matters: every look places its grooves, marks and borders with
  //   them, and views hand over rectangles of any size.
  constexpr gfx::Rect rect{10, 20, 17, 26};
  constexpr float huge = 100;
  EXPECT_EQ(band_of(rect, 3, Orientation::horizontal),
            (gfx::Rect{10, 21, 17, 24}));
  EXPECT_EQ(band_of(rect, 2, Orientation::vertical),
            (gfx::Rect{12, 20, 14, 26}));
  EXPECT_EQ(band_of(rect, huge, Orientation::horizontal), rect);
  EXPECT_EQ(box_in(rect, {4, 3}), (gfx::Rect{11, 21, 15, 24}));
  EXPECT_EQ(box_in(rect, {4, 3}, false),
            (gfx::Rect{11.5F, 21.5F, 15.5F, 24.5F}));
  EXPECT_EQ(box_in(rect, {huge, huge}), rect);
  EXPECT_EQ(square_in(rect, 4), (gfx::Rect{11.5F, 21, 15.5F, 25}));
  EXPECT_EQ(square_in(rect, huge), (gfx::Rect{10.5F, 20, 16.5F, 26}));
  EXPECT_EQ(inset_sides(rect, 2, Border::top | Border::right),
            (gfx::Rect{10, 22, 15, 26}));
  EXPECT_EQ(inset_sides(rect, 2, {}), rect);

  struct Strip {
    Border side;
    gfx::Rect outer;
    gfx::Rect second;
  };
  constexpr std::array<Strip, 4> strips{{{.side = Border::top,
                                          .outer = {10, 20, 17, 22},
                                          .second = {10, 22, 17, 23}},
                                         {.side = Border::bottom,
                                          .outer = {10, 24, 17, 26},
                                          .second = {10, 23, 17, 24}},
                                         {.side = Border::left,
                                          .outer = {10, 20, 12, 26},
                                          .second = {12, 20, 13, 26}},
                                         {.side = Border::right,
                                          .outer = {15, 20, 17, 26},
                                          .second = {14, 20, 15, 26}}}};
  for (const Strip& strip : strips) {
    SCOPED_TRACE(static_cast<int>(strip.side));
    EXPECT_EQ(strip_of(rect, strip.side, 2), strip.outer);
    EXPECT_EQ(strip_of(rect, strip.side, 2, 3), strip.second);
    EXPECT_EQ(strip_of(rect, strip.side, huge), rect);
    EXPECT_FALSE(has_area(strip_of(rect, strip.side, huge, 2 * huge)));
  }
}

TEST(GeometryTest, KnowsWhatHasAnArea) {
  // What is tested: has_area() for a rectangle, an empty one, a turned one and
  //   one that is not finite.
  // Success criteria: only the first one has an area.
  // Why it matters: it is what keeps the looks from drawing with sizes that no
  //   canvas accepts.
  constexpr float infinite = std::numeric_limits<float>::infinity();
  EXPECT_TRUE(has_area({0, 0, 1, 1}));
  EXPECT_FALSE(has_area({0, 0, 0, 1}));
  EXPECT_FALSE(has_area({2, 0, 1, 1}));
  EXPECT_FALSE(has_area({0, 0, infinite, 1}));
}

TEST(GeometryTest, RoundsOnlyCornersBetweenBorders) {
  // What is tested: radii_of() without the left border, and inner_radii() by
  //   less and by more than a radius.
  // Success criteria: the corners at the missing border are square; radii
  //   inside shrink and end at 0.
  // Why it matters: joined buttons are square where they meet, and a negative
  //   radius would be an invalid shape.
  const gfx::Radii radii =
      radii_of(3, Border::top | Border::right | Border::bottom);
  EXPECT_EQ(radii, (gfx::Radii{.tl = 0, .tr = 3, .br = 3, .bl = 0}));
  EXPECT_EQ(inner_radii(radii, 1),
            (gfx::Radii{.tl = 0, .tr = 2, .br = 2, .bl = 0}));
  EXPECT_EQ(inner_radii(radii, 4), gfx::Radii::uniform(0));
}

TEST(GeometryTest, PointsTrianglesTheirWay) {
  // What is tested: triangle_in() and is_diagonal() for a straight and a
  //   diagonal direction, and page_side() for all sides.
  // Success criteria: the tip lies in the middle of the side or in the corner
  //   the arrow points to; the page lies opposite its tab's side.
  // Why it matters: arrows and tabs that point the wrong way mislead.
  EXPECT_EQ(triangle_in({0, 0, 4, 2}, ArrowDirection::up)[0],
            (gfx::Point{2, 0}));
  EXPECT_EQ(triangle_in({0, 0, 4, 2}, ArrowDirection::down)[0],
            (gfx::Point{2, 2}));
  EXPECT_EQ(triangle_in({0, 0, 2, 4}, ArrowDirection::left)[0],
            (gfx::Point{0, 2}));
  EXPECT_EQ(triangle_in({0, 0, 2, 4}, ArrowDirection::right)[0],
            (gfx::Point{2, 2}));
  EXPECT_TRUE(is_diagonal(ArrowDirection::right_down));
  EXPECT_FALSE(is_diagonal(ArrowDirection::down));
  EXPECT_EQ(page_side(Border::top), Border::bottom);
  EXPECT_EQ(page_side(Border::bottom), Border::top);
  EXPECT_EQ(page_side(Border::left), Border::right);
  EXPECT_EQ(page_side(Border::right), Border::left);
}

TEST(GeometryTest, MeasuresALineOfText) {
  // What is tested: line_height() with a made-up font of a height that is not
  //   a whole number.
  // Success criteria: ascent, descent and leading together, rounded up.
  // Why it matters: controls are as high as their text; rounded down, its
  //   lowest row of pixels would be cut off.
  class Text final : public helpers::OneGlyphText {
   public:
    [[nodiscard]] text::FontHeight height(
        text::FontRole /*role*/) const override {
      return {.ascent = 11.25F, .descent = 3.25F, .leading = 0.75F};
    }
  };
  EXPECT_FLOAT_EQ(line_height(Text()), 16);
}

TEST(StatesTest, DisabledControlsDoNotReact) {
  // What is tested: is_on(), is_pressed() and shows_focus() with their states,
  //   alone and together with disabled.
  // Success criteria: on also counts for a part and for a disabled control;
  //   pressed and focused do not count for a disabled one.
  // Why it matters: a disabled control that looks pressed or focused seems to
  //   work.
  const ControlStateFlags off;
  EXPECT_FALSE(is_on(off));
  EXPECT_TRUE(is_on(ControlState::activated | ControlState::disabled));
  EXPECT_TRUE(is_on(ControlState::partially_activated));
  EXPECT_FALSE(is_pressed(off));
  EXPECT_TRUE(is_pressed(ControlState::clicked));
  EXPECT_FALSE(is_pressed(ControlState::clicked | ControlState::disabled));
  EXPECT_FALSE(shows_focus(off));
  EXPECT_TRUE(shows_focus(ControlState::focused));
  EXPECT_FALSE(shows_focus(ControlState::focused | ControlState::disabled));
}

TEST(LinesTest, DrawsTheGivenSides) {
  // What is tested: draw_lines() on all sides, and two pixels wide on two; the
  //   rectangle it leaves.
  // Success criteria: exactly the pixels of these sides; the rectangle is what
  //   the lines enclose.
  // Why it matters: nearly every frame of every look is drawn with it, and the
  //   caller fills what it leaves.
  gfx::Rect rect = box;
  EXPECT_EQ(red_pixels([&](gfx::Canvas& c) { draw_lines(c, rect, red); }),
            "........\n.######.\n.#....#.\n.#....#.\n.#....#.\n.######.\n"
            "........\n");
  EXPECT_EQ(rect, (gfx::Rect{2, 2, 6, 5}));
  rect = box;
  EXPECT_EQ(red_pixels([&](gfx::Canvas& c) {
              draw_lines(c, rect, red, Border::top | Border::left, 2);
            }),
            "........\n.######.\n.######.\n.##.....\n.##.....\n.##.....\n"
            "........\n");
  EXPECT_EQ(rect, (gfx::Rect{3, 3, 7, 6}));
}

TEST(LinesTest, StayInsideNarrowRectangles) {
  // What is tested: draw_lines() with lines wider than the rectangle, and
  //   fill() with a rectangle without area.
  // Success criteria: no pixel outside the rectangle, and none without one.
  // Why it matters: views become narrower than their borders, and lines beside
  //   them would stay on the screen.
  gfx::Rect rect{3, 1, 4, 6};
  EXPECT_EQ(red_pixels([&](gfx::Canvas& c) {
              draw_lines(c, rect, red, Border::left | Border::right, 3);
              fill(c, gfx::Rect{5, 5, 5, 6}, red);
            }),
            "........\n...#....\n...#....\n...#....\n...#....\n...#....\n"
            "........\n");
}

TEST(LinesTest, DotsEveryOtherPixel) {
  // What is tested: draw_dotted() with and without its first corner, and
  //   draw_dotted_sides(), around 6 x 5 pixels.
  // Success criteria: the first goes on around the corners; the second has the
  //   dots of opposite sides beside each other.
  // Why it matters: this is the focus of many looks, measured pixel by pixel
  //   in the originals.
  const std::string around =
      "........\n.#.#.#..\n......#.\n.#......\n......#.\n.#.#.#..\n........\n";
  EXPECT_EQ(red_pixels([](gfx::Canvas& c) { draw_dotted(c, box, red); }),
            around);
  std::string without = around;
  without[10] = '.';
  EXPECT_EQ(red_pixels([](gfx::Canvas& c) { draw_dotted(c, box, red, false); }),
            without);
  EXPECT_EQ(red_pixels([](gfx::Canvas& c) { draw_dotted_sides(c, box, red); }),
            "........\n.#.#.#..\n........\n.#....#.\n........\n.#.#.#..\n"
            "........\n");
}

TEST(PatternTest, DrawsTheWantedPixels) {
  // What is tested: draw_pattern() in its own size.
  // Success criteria: the pixels with the wanted character, no others.
  // Why it matters: arrows and check marks of many looks are such patterns.
  constexpr auto rows = std::to_array<std::string_view>({"#.x", ".##", "x.#"});
  EXPECT_EQ(red_pixels([&](gfx::Canvas& c) {
              draw_pattern(c, {2, 1, 5, 4}, rows, '#', red);
            }),
            "........\n..#.....\n...##...\n....#...\n........\n........\n"
            "........\n");
}

TEST(ColorsTest, ComputesWithChannels) {
  // What is tested: hex(), over(), mix() and Shade::for_palette().
  // Success criteria: components in their places; half a color on another one
  //   and half a mixture are the middle; over() is opaque; a shade follows the
  //   palette.
  // Why it matters: the looks write and derive their measured colors this way.
  const auto pixel = [](const gfx::Color& color) {
    return helpers::pixel(color);
  };
  EXPECT_EQ(pixel(hex(0x123456)), helpers::rgb(0x123456));
  EXPECT_FLOAT_EQ(hex(0x123456, 0.25F).a, 0.25F);
  const gfx::Color seen = over(hex(0xFF0000, 0.5F), hex(0x0000FF));
  EXPECT_TRUE(helpers::is_near(pixel(seen), 0x800080, 1));
  EXPECT_FLOAT_EQ(seen.a, 1);
  EXPECT_TRUE(helpers::is_near(pixel(mix(hex(0xFF0000), hex(0x0000FF), 0.5F)),
                               0x800080, 1));
  EXPECT_EQ(mix(hex(0x102030), hex(0xFFFFFF), 0), hex(0x102030));
  constexpr Shade shade{.light = hex(0x111111), .dark = hex(0xEEEEEE)};
  EXPECT_EQ(shade.for_palette(look::Palette::light()), shade.light);
  EXPECT_EQ(shade.for_palette(look::Palette::dark()), shade.dark);
}

TEST(ShadowTest, FadesAwayFromItsShape) {
  // What is tested: draw_shadow() below a shape, and with a shape without area.
  // Success criteria: it darkens the pixels next to the shape most, and those
  //   beyond reach() not at all; without a shape nothing is drawn.
  // Why it matters: menus and windows make room for reach(); a shadow beyond it
  //   would be cut off.
  constexpr Shadow shadow{.drop = 0, .blur = 3, .spread = 0, .opacity = 0.8F};
  EXPECT_FLOAT_EQ(shadow.reach(), 3);
  const auto shape = [](const gfx::Rect& rect) {
    return gfx::RRect{.rect = rect, .radii = gfx::Radii::uniform(0)};
  };
  const test::Image image = drawn([&](gfx::Canvas& canvas) {
    draw_shadow(canvas, shape({0, 0, 8, 2}), shadow);
  });
  EXPECT_LT(image.at(4, 2).r, image.at(4, 3).r);
  EXPECT_LT(image.at(4, 3).r, 0xFF);
  EXPECT_EQ(image.at(4, 5), helpers::rgb(0xFFFFFF));
  const test::Image nothing = drawn([&](gfx::Canvas& canvas) {
    draw_shadow(canvas, shape({4, 4, 4, 4}), shadow);
  });
  EXPECT_EQ(nothing.at(4, 4), helpers::rgb(0xFFFFFF));
}

}  // namespace

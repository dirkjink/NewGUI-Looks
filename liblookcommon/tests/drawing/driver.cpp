// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/arrows.hpp>
#include <liblookcommon/colors.hpp>
#include <liblookcommon/drawing.hpp>
#include <liblookcommon/hash_marks.hpp>
#include <liblookcommon/shadow.hpp>
#include <liblookcommon/testing/controls.hpp>
#include <liblookcommon/testing/pixels.hpp>
#include <liblookcommon/testing/text_systems.hpp>

#include <gtest/gtest.h>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/flat_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/test/image.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <string>
#include <string_view>
#include <vector>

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

TEST(GeometryTest, PlacesThePartsOfControls) {
  // What is tested: mark_square(), groove_of() in a bar with and without room
  //   for it, capsule_of() and joined_radii().
  // Success criteria: the mark is the largest square in the middle; the groove
  //   keeps its thickness also in a thinner bar; the capsule's radius is half
  //   its short side; a joined button is square at the side without a border.
  // Why it matters: nearly all looks place their marks and grooves with them.
  constexpr gfx::Rect rect{10, 20, 30, 26};
  EXPECT_EQ(mark_square(rect), (gfx::Rect{17, 20, 23, 26}));
  EXPECT_EQ(groove_of(rect, Orientation::horizontal, 4),
            (gfx::Rect{10, 21, 30, 25}));
  EXPECT_EQ(groove_of(rect, Orientation::vertical, 4),
            (gfx::Rect{18, 20, 22, 26}));
  EXPECT_FLOAT_EQ(groove_of(rect, Orientation::horizontal, 10).height(), 10);
  EXPECT_EQ(capsule_of(rect).rect, rect);
  EXPECT_EQ(capsule_of(rect).radii, gfx::Radii::uniform(3));
  EXPECT_EQ(joined_radii({.tl = 1, .tr = 2, .br = 3, .bl = 4},
                         look::all_borders & ~BorderFlags(Border::right)),
            (gfx::Radii{.tl = 1, .tr = 0, .br = 0, .bl = 4}));
}

TEST(GeometryTest, FillsAPartOfABar) {
  // What is tested: filled_part() for a third and for values that are no part,
  //   in both directions.
  // Success criteria: from the left or from below, on whole pixels; never less
  //   than nothing or more than the bar; nothing for what is not a number.
  // Why it matters: applications give the progress unchecked.
  constexpr gfx::Rect bar{10, 20, 20, 30};
  constexpr float none = std::numeric_limits<float>::quiet_NaN();
  constexpr float third = 1.0F / 3;
  EXPECT_EQ(filled_part(bar, third, Orientation::horizontal),
            (gfx::Rect{10, 20, 13, 30}));
  EXPECT_EQ(filled_part(bar, third, Orientation::vertical),
            (gfx::Rect{10, 27, 20, 30}));
  for (const Orientation to :
       {Orientation::horizontal, Orientation::vertical}) {
    EXPECT_EQ(filled_part(bar, 7, to), bar);
    EXPECT_FALSE(has_area(filled_part(bar, -7, to)));
    EXPECT_FALSE(has_area(filled_part(bar, none, to)));
  }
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

TEST(StatesTest, FlatButtonsShowTheirSurfaceInUse) {
  // What is tested: has_surface(), has_edge(), is_sunken() and is_hot() for a
  //   flat button in every state, and for a plain one.
  // Success criteria: a flat button has a surface when it is on, held down,
  //   under the mouse or focused, but no edge for the focus alone; a disabled
  //   one only when it is on; a plain one always.
  // Why it matters: tool bars are made of such buttons; one without a surface
  //   under the mouse does not look like a button.
  constexpr ControlStateFlags flat = ControlState::flat;
  constexpr ControlStateFlags off = flat | ControlState::disabled;
  EXPECT_TRUE(has_surface({}));
  EXPECT_TRUE(has_edge({}));
  EXPECT_FALSE(has_surface(flat));
  EXPECT_FALSE(has_edge(flat));
  EXPECT_FALSE(is_sunken(flat));
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked, ControlState::activated,
        ControlState::partially_activated, ControlState::focused}) {
    SCOPED_TRACE(static_cast<int>(state));
    const bool on = state == ControlState::activated ||
                    state == ControlState::partially_activated;
    EXPECT_TRUE(has_surface(flat | state));
    EXPECT_EQ(has_edge(flat | state), state != ControlState::focused);
    EXPECT_EQ(is_sunken(flat | state), on || state == ControlState::clicked);
    EXPECT_EQ(is_hot(flat | state), state == ControlState::hover);
    EXPECT_EQ(has_surface(off | state), on);
    EXPECT_FALSE(is_hot(off | state));
  }
  EXPECT_TRUE(is_sidebar(look::ListKind::sidebar_list));
  EXPECT_TRUE(is_sidebar(look::ListKind::sidebar_outline));
  EXPECT_FALSE(is_sidebar(look::ListKind::outline));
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

TEST(LinesTest, DashesEverySide) {
  // What is tested: draw_dashed() with dashes of 2 every 3 pixels, around
  //   6 x 5 pixels and in a rectangle without room for a line.
  // Success criteria: each side starts with a dash, the vertical ones below the
  //   upper line; nothing without room.
  // Why it matters: this is the focus of the looks from GTK+.
  constexpr Dashes dashes{.length = 2, .period = 3};
  EXPECT_EQ(
      red_pixels([&](gfx::Canvas& c) { draw_dashed(c, box, red, dashes); }),
      "........\n.##.##..\n.#....#.\n.#....#.\n........\n.##.##..\n"
      "........\n");
  EXPECT_EQ(red_pixels([&](gfx::Canvas& c) {
              draw_dashed(c, {1, 1, 3, 5}, red, dashes);
            }),
            red_pixels([](gfx::Canvas& /*c*/) {}));
}

TEST(LinesTest, EdgesHaveTheLowerLineBelow) {
  // What is tested: draw_edge() around 6 x 5 pixels, with all sides and
  //   without the lower one; the upper line is red, the lower one blue.
  // Success criteria: the lower right corner and both ends of the upper line
  //   belong to the lower line; a side that is not there leaves no gap.
  // Why it matters: whose the corners are tells a raised edge from a sunken
  //   one.
  const gfx::Color blue = helpers::color(0x0000FF);
  const auto edge = [&](BorderFlags borders) {
    return [&blue, borders](gfx::Canvas& canvas) {
      draw_edge(canvas, box, red, blue, borders);
    };
  };
  EXPECT_EQ(red_pixels(edge(look::all_borders)),
            "........\n.#####..\n.#......\n.#......\n.#......\n........\n"
            "........\n");
  EXPECT_EQ(helpers::pattern(drawn(edge(look::all_borders)), {0, 0, 8, 7},
                             helpers::rgb(0x0000FF)),
            "........\n......#.\n......#.\n......#.\n......#.\n.######.\n"
            "........\n");
  EXPECT_EQ(red_pixels(edge(look::all_borders & ~BorderFlags(Border::bottom))),
            "........\n.#####..\n.#......\n.#......\n.#......\n.#......\n"
            "........\n");
}

TEST(LinesTest, FillsFromAboveToBelow) {
  // What is tested: fill_round() with falling_paint() from red to blue and
  //   from red to red, and without an area.
  // Success criteria: above there is more red, below more blue; one color
  //   needs no gradient; without an area nothing is drawn.
  // Why it matters: these are the faces of buttons in several looks.
  const gfx::Color blue = helpers::color(0x0000FF);
  const test::Image image = drawn([&](gfx::Canvas& canvas) {
    fill_round(canvas, box, gfx::Radii::uniform(0),
               falling_paint(box, red, blue));
  });
  EXPECT_GT(image.at(3, 1).r, image.at(3, 5).r);
  EXPECT_LT(image.at(3, 1).b, image.at(3, 5).b);
  EXPECT_FALSE(falling_paint(box, red, red).gradient.has_value());
  EXPECT_EQ(falling_paint(box, red, red).color, red);
  EXPECT_EQ(red_pixels([](gfx::Canvas& c) {
              fill_round(c, {5, 5, 2, 2}, gfx::Radii::uniform(1),
                         {.color = red});
            }),
            red_pixels([](gfx::Canvas& /*c*/) {}));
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

// The four arrows that do not point into a corner, five pixels at their base.
struct Straight {
  ArrowDirection direction;
  std::string pixels;
};

std::array<Straight, 4> straight_arrows() {
  return {{{.direction = ArrowDirection::up,
            .pixels = "........\n........\n...#....\n..###...\n.#####..\n"
                      "........\n........\n"},
           {.direction = ArrowDirection::down,
            .pixels = "........\n........\n.#####..\n..###...\n...#....\n"
                      "........\n........\n"},
           {.direction = ArrowDirection::left,
            .pixels = "........\n....#...\n...##...\n..###...\n...##...\n"
                      "....#...\n........\n"},
           {.direction = ArrowDirection::right,
            .pixels = "........\n..#.....\n..##....\n..###...\n..##....\n"
                      "..#.....\n........\n"}}};
}

constexpr std::array<ArrowDirection, 8> all_directions{
    ArrowDirection::left,       ArrowDirection::right,
    ArrowDirection::up,         ArrowDirection::down,
    ArrowDirection::left_up,    ArrowDirection::right_up,
    ArrowDirection::right_down, ArrowDirection::left_down};

TEST(ArrowsTest, StepInWholePixels) {
  // What is tested: draw_stepped_arrow(), draw_tipped_arrow(),
  //   draw_scaled_arrow() and draw_pattern_arrow() with measures that give the
  //   same arrow, in the four straight directions of a square of 5 pixels.
  // Success criteria: all of them draw the same steps from a tip of one pixel
  //   to a base of five, in the middle of the square.
  // Why it matters: most looks draw their arrows with one of them, measured
  //   pixel by pixel in the originals.
  constexpr gfx::Rect square{1, 1, 6, 6};
  constexpr auto left =
      std::to_array<std::string_view>({"..#", ".##", "###", ".##", "..#"});
  constexpr auto right =
      std::to_array<std::string_view>({"#..", "##.", "###", "##.", "#.."});
  constexpr auto up =
      std::to_array<std::string_view>({"..#..", ".###.", "#####"});
  constexpr auto down =
      std::to_array<std::string_view>({"#####", ".###.", "..#.."});
  const ArrowRows rows{.left = left, .right = right, .up = up, .down = down};
  for (const Straight& arrow : straight_arrows()) {
    const ArrowDirection to = arrow.direction;
    SCOPED_TRACE(static_cast<int>(to));
    EXPECT_EQ(red_pixels([&](gfx::Canvas& c) {
                draw_stepped_arrow(c, square, to, red, 5);
              }),
              arrow.pixels);
    EXPECT_EQ(red_pixels([&](gfx::Canvas& c) {
                draw_tipped_arrow(c, square, to, red, 3);
              }),
              arrow.pixels);
    EXPECT_EQ(red_pixels([&](gfx::Canvas& c) {
                draw_scaled_arrow(c, square, to, red, 1, 3);
              }),
              arrow.pixels);
    EXPECT_EQ(red_pixels([&](gfx::Canvas& c) {
                draw_pattern_arrow(c, square, to, red, 1, rows);
              }),
              arrow.pixels);
  }
}

TEST(ArrowsTest, HaveTheWantedTip) {
  // What is tested: draw_tipped_arrow() with a tip of two pixels, and one that
  //   points into the corner; draw_stepped_arrow() with less room than wanted.
  // Success criteria: the base is wider than the tip by two for each further
  //   row; the diagonal one has steps, too; the one without room is smaller and
  //   keeps its shape.
  // Why it matters: some originals have such tips, and a cut off arrow would
  //   look like a bar.
  EXPECT_EQ(
      red_pixels([](gfx::Canvas& c) {
        draw_tipped_arrow(c, {1, 1, 7, 5}, ArrowDirection::up, red, 2, 2);
      }),
      "........\n........\n...##...\n..####..\n........\n........\n........\n");
  EXPECT_EQ(
      red_pixels([](gfx::Canvas& c) {
        draw_tipped_arrow(c, {1, 1, 6, 6}, ArrowDirection::left_up, red, 3);
      }),
      "........\n........\n..###...\n..##....\n..#.....\n........\n........\n");
  EXPECT_EQ(
      red_pixels([](gfx::Canvas& c) {
        draw_stepped_arrow(c, {1, 1, 4, 5}, ArrowDirection::down, red, 5);
      }),
      "........\n........\n.###....\n..#.....\n........\n........\n........\n");
}

TEST(ArrowsTest, PointWhereTheyShould) {
  // What is tested: arrow_angle(), and arrow_points() beside triangle_in(), in
  //   all eight directions.
  // Success criteria: the tip of the angle is in the middle of its points, high
  //   from the center towards the wanted side or corner, and both ends are as
  //   far from it; the two triangles have the same corners.
  // Why it matters: an arrow that points elsewhere tells the opposite of what a
  //   menu or a scroll bar does.
  constexpr gfx::Rect rect{10, 20, 30, 40};
  constexpr float wide = 6;
  constexpr float high = 4;
  const std::array<gfx::Point, all_directions.size()> tips{{{16, 30},
                                                            {24, 30},
                                                            {20, 26},
                                                            {20, 34},
                                                            {16, 26},
                                                            {24, 26},
                                                            {24, 34},
                                                            {16, 34}}};
  const auto far = [](const gfx::Point& a, const gfx::Point& b) {
    return ((a.x - b.x) * (a.x - b.x)) + ((a.y - b.y) * (a.y - b.y));
  };
  for (std::size_t i = 0; i < tips.size(); i++) {
    const ArrowDirection to = all_directions.at(i);
    SCOPED_TRACE(i);
    const std::array<gfx::Point, 3> angle = arrow_angle(rect, to, wide, high);
    EXPECT_EQ(angle[1], tips.at(i));
    EXPECT_FLOAT_EQ(far(angle[0], angle[1]), far(angle[2], angle[1]));
    EXPECT_FLOAT_EQ(far(angle[0], angle[2]),
                    is_diagonal(to) ? 8 * high * high : 4 * wide * wide);
    EXPECT_TRUE(std::ranges::is_permutation(arrow_points(rect, to),
                                            triangle_in(rect, to)));
  }
}

TEST(ArrowsTest, StayInTheirRectangle) {
  // What is tested: every function that draws an arrow, in all eight
  //   directions, much larger than its rectangle, and in rectangles that are
  //   empty or not finite.
  // Success criteria: the arrow has pixels inside its rectangle and none
  //   outside; without a rectangle nothing is drawn.
  // Why it matters: views hand over whatever their layout gave; an arrow
  //   outside would be left behind when the view draws itself again.
  constexpr auto dot = std::to_array<std::string_view>({"###", "###"});
  constexpr float large = 50;
  constexpr float infinite = std::numeric_limits<float>::infinity();
  using Draw =
      std::function<void(gfx::Canvas&, const gfx::Rect&, ArrowDirection)>;
  const std::array<Draw, 7> functions{
      {[](gfx::Canvas& c, const gfx::Rect& rect, ArrowDirection to) {
         draw_triangle_arrow(c, rect, to, red, {large, large});
       },
       [](gfx::Canvas& c, const gfx::Rect& rect, ArrowDirection to) {
         draw_smooth_arrow(c, rect, to, red, large);
       },
       [](gfx::Canvas& c, const gfx::Rect& rect, ArrowDirection to) {
         draw_rounded_arrow(c, rect, to, red,
                            {.half = large, .height = 0.5F, .rounding = 1});
       },
       [](gfx::Canvas& c, const gfx::Rect& rect, ArrowDirection to) {
         draw_stepped_arrow(c, rect, to, red, large);
       },
       [](gfx::Canvas& c, const gfx::Rect& rect, ArrowDirection to) {
         draw_tipped_arrow(c, rect, to, red, large);
       },
       [](gfx::Canvas& c, const gfx::Rect& rect, ArrowDirection to) {
         draw_scaled_arrow(c, rect, to, red, large);
       },
       [&dot](gfx::Canvas& c, const gfx::Rect& rect, ArrowDirection to) {
         draw_pattern_arrow(
             c, rect, to, red, large,
             {.left = dot, .right = dot, .up = dot, .down = dot});
       }}};
  const auto colored = [](const test::Image& image, bool inside) {
    int number = 0;
    for (int y = 0; y < 7; y++) {
      for (int x = 0; x < 8; x++) {
        const bool within = x >= 1 && x < 7 && y >= 1 && y < 6;
        if (within == inside && image.at(x, y) != helpers::rgb(0xFFFFFF)) {
          number++;
        }
      }
    }
    return number;
  };
  for (std::size_t i = 0; i < functions.size(); i++) {
    for (const ArrowDirection to : all_directions) {
      SCOPED_TRACE(std::to_string(i) + " " +
                   std::to_string(static_cast<int>(to)));
      const auto image = [&](const gfx::Rect& rect) {
        return drawn(
            [&](gfx::Canvas& canvas) { functions.at(i)(canvas, rect, to); });
      };
      EXPECT_GT(colored(image(box), true), 0);
      EXPECT_EQ(colored(image(box), false), 0);
      for (const gfx::Rect& none :
           {gfx::Rect{3, 3, 3, 3}, gfx::Rect{5, 5, 2, 2},
            gfx::Rect{0, 0, infinite, 7}}) {
        EXPECT_EQ(colored(image(none), true), 0);
      }
    }
  }
}

TEST(HashMarksTest, SpreadsThemFromEndToEnd) {
  // What is tested: hash_marks_at() with three marks above, below, on both
  //   sides and on none of a horizontal slider, and of a vertical one.
  // Success criteria: the first mark is at the start of the bar, the last one
  //   ends with it, the others are between them on whole pixels; those above
  //   or left come first.
  // Why it matters: the marks show the values of the slider; one beside its
  //   place would point at another value.
  HashMarks marks{.bar = {10, 0, 22, 20},
                  .count = 3,
                  .location = HashMarkLocation::top_or_left,
                  .orientation = Orientation::horizontal,
                  .length = 4};
  const std::vector<gfx::Rect> above{
      {10, 2, 11, 6}, {16, 2, 17, 6}, {21, 2, 22, 6}};
  const std::vector<gfx::Rect> below{
      {10, 14, 11, 18}, {16, 14, 17, 18}, {21, 14, 22, 18}};
  EXPECT_EQ(hash_marks_at(marks, 2, 14), above);
  marks.location = HashMarkLocation::bottom_or_right;
  EXPECT_EQ(hash_marks_at(marks, 2, 14), below);
  marks.location = HashMarkLocation::both;
  std::vector<gfx::Rect> both = above;
  both.insert(both.end(), below.begin(), below.end());
  EXPECT_EQ(hash_marks_at(marks, 2, 14), both);
  marks.location = HashMarkLocation::none;
  EXPECT_TRUE(hash_marks_at(marks, 2, 14).empty());

  marks.location = HashMarkLocation::top_or_left;
  marks.orientation = Orientation::vertical;
  marks.bar = {0, 10, 20, 22};
  EXPECT_EQ(
      hash_marks_at(marks, 2, 14),
      (std::vector<gfx::Rect>{{2, 10, 6, 11}, {2, 16, 6, 17}, {2, 21, 6, 22}}));
}

TEST(HashMarksTest, KeepsTheirNumberWithinTheBar) {
  // What is tested: hash_marks_at() for counts from below zero to the largest
  //   one, with marks at least 2 and 3 apart, on a bar 13 long and on a very
  //   long one; for bars without room for a mark and ones that are not finite.
  // Success criteria: at least the two ends, at most as many as have room and
  //   never more than 4096; none where a mark has no room.
  // Why it matters: the application gives the count unchecked; a huge one
  //   would draw for minutes.
  constexpr std::int32_t huge = std::numeric_limits<std::int32_t>::max();
  constexpr float infinite = std::numeric_limits<float>::infinity();
  const auto number = [](gfx::Rect bar, std::int32_t count, float closest) {
    return hash_marks_at({.bar = bar,
                          .count = count,
                          .location = HashMarkLocation::top_or_left,
                          .length = 4,
                          .closest = closest},
                         0, 0)
        .size();
  };
  constexpr gfx::Rect bar{0, 0, 13, 20};
  EXPECT_EQ(number(bar, -1, 2), 2U);
  EXPECT_EQ(number(bar, 0, 2), 2U);
  EXPECT_EQ(number(bar, 5, 2), 5U);
  EXPECT_EQ(number(bar, huge, 2), 7U);
  EXPECT_EQ(number(bar, huge, 3), 5U);
  EXPECT_EQ(number({0, 0, 100000, 20}, huge, 2), 4096U);
  EXPECT_EQ(number({0, 0, 1, 20}, 5, 2), 0U);
  EXPECT_EQ(number({0, 0, 13, 0}, 5, 2), 0U);
  EXPECT_EQ(number({0, 0, infinite, 20}, 5, 2), 0U);
}

TEST(HashMarksTest, StandWhereTheLookHasThem) {
  // What is tested: hash_marks_at_edges(), hash_marks_beside_groove() and
  //   hash_marks_beside_thumb() of a horizontal slider 21 high and a vertical
  //   one 21 wide, with a groove and a thumb 4 thick, whose place is 8.5.
  // Success criteria: at the edges, the marks start and end with the bar; the
  //   groove starts at 8, the thumb at 9, and the marks touch them.
  // Why it matters: grooves and thumbs are drawn on whole pixels, each look in
  //   its way; marks rounded the other way would leave a gap or overlap.
  struct Place {
    std::vector<gfx::Rect> marks;
    float before;
    float after;
  };
  for (const Orientation orientation :
       {Orientation::horizontal, Orientation::vertical}) {
    const bool horizontal = orientation == Orientation::horizontal;
    SCOPED_TRACE(horizontal);
    const HashMarks marks{
        .bar = horizontal ? gfx::Rect{0, 0, 50, 21} : gfx::Rect{0, 0, 21, 50},
        .count = 2,
        .location = HashMarkLocation::both,
        .orientation = orientation,
        .length = 3};
    const std::array<Place, 3> places{
        {{.marks = hash_marks_at_edges(marks), .before = 0, .after = 18},
         {.marks = hash_marks_beside_groove(marks, 4),
          .before = 5,
          .after = 12},
         {.marks = hash_marks_beside_thumb(marks, 4),
          .before = 6,
          .after = 13}}};
    for (const Place& place : places) {
      EXPECT_EQ(place.marks, hash_marks_at(marks, place.before, place.after));
      EXPECT_EQ(place.marks.size(), 4U);
    }
  }
}

TEST(HashMarksTest, DrawsThemInOneColorOrTwo) {
  // What is tested: both draw_hash_marks(), the one with two colors for a
  //   horizontal and a vertical slider.
  // Success criteria: in one color the whole mark is red; in two the red line
  //   is the left or the upper one, and the rest is blue.
  // Why it matters: with the light line on the other side a raised mark would
  //   look carved.
  const gfx::Color blue = helpers::color(0x0000FF);
  const std::array<gfx::Rect, 1> mark{{{2, 1, 5, 4}}};
  const auto with_two = [&](Orientation orientation) {
    return [&mark, &blue, orientation](gfx::Canvas& canvas) {
      draw_hash_marks(canvas, mark, orientation, red, blue);
    };
  };
  EXPECT_EQ(
      red_pixels(
          [&](gfx::Canvas& canvas) { draw_hash_marks(canvas, mark, red); }),
      "........\n..###...\n..###...\n..###...\n........\n........\n........\n");
  const auto blue_pixels = [&](Orientation orientation) {
    return helpers::pattern(drawn(with_two(orientation)), {0, 0, 8, 7},
                            helpers::rgb(0x0000FF));
  };
  EXPECT_EQ(
      red_pixels(with_two(Orientation::horizontal)),
      "........\n..#.....\n..#.....\n..#.....\n........\n........\n........\n");
  EXPECT_EQ(
      blue_pixels(Orientation::horizontal),
      "........\n...##...\n...##...\n...##...\n........\n........\n........\n");
  EXPECT_EQ(
      red_pixels(with_two(Orientation::vertical)),
      "........\n..###...\n........\n........\n........\n........\n........\n");
  EXPECT_EQ(
      blue_pixels(Orientation::vertical),
      "........\n........\n..###...\n..###...\n........\n........\n........\n");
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

TEST(ColorsTest, TellsColorsApart) {
  // What is tested: luminance(), contrast() and is_light() for black, white,
  //   and the gray 0x777777, whose contrast to white WCAG 2 gives as 4.48.
  // Success criteria: the values of WCAG 2, in any order of the colors;
  //   yellow is light and blue is not.
  // Why it matters: the looks choose the color of the text on an accent with
  //   them; a wrong one cannot be read.
  constexpr float near = 0.01F;
  EXPECT_FLOAT_EQ(luminance(hex(0x000000)), 0);
  EXPECT_NEAR(luminance(hex(0xFFFFFF)), 1, near);
  EXPECT_NEAR(contrast(hex(0x000000), hex(0xFFFFFF)), 21, near);
  EXPECT_NEAR(contrast(hex(0xFFFFFF), hex(0x777777)), 4.48F, near);
  EXPECT_FLOAT_EQ(contrast(hex(0x777777), hex(0xFFFFFF)),
                  contrast(hex(0xFFFFFF), hex(0x777777)));
  EXPECT_TRUE(is_light(hex(0xFFFF00)));
  EXPECT_FALSE(is_light(hex(0x0000FF)));
  EXPECT_FALSE(is_light(hex(0x999999), 0.7F));
}

TEST(ColorsTest, DerivesLighterAndDarkerOnes) {
  // What is tested: shade() and both toned() for a blue, a gray, black and
  //   white.
  // Success criteria: the factor 1 changes nothing; a smaller one darkens and
  //   keeps the hue; gray stays gray; toned() is not lighter than asked for;
  //   the opacity stays.
  // Why it matters: the looks derive all shades of their surfaces from the
  //   palette with them.
  const gfx::Color blue = hex(0x336699, 0.5F);
  for (const gfx::Color& color :
       {blue, hex(0x808080), hex(0x000000), hex(0xFFFFFF)}) {
    const auto same = [&color](const gfx::Color& other) {
      constexpr float near = 0.001F;
      EXPECT_NEAR(other.r, color.r, near);
      EXPECT_NEAR(other.g, color.g, near);
      EXPECT_NEAR(other.b, color.b, near);
      EXPECT_FLOAT_EQ(other.a, color.a);
    };
    same(shade(color, 1));
    same(toned(color, 1));
    same(toned(color, Tone{.lightness = 1, .saturation = 1}));
  }
  constexpr float half = 0.5F;
  for (const gfx::Color& darker : {shade(blue, half), toned(blue, half)}) {
    EXPECT_LT(darker.b, blue.b);
    EXPECT_LT(darker.r, darker.g);
    EXPECT_LT(darker.g, darker.b);
    EXPECT_FLOAT_EQ(darker.a, half);
  }
  const gfx::Color gray = shade(hex(0x808080), half);
  EXPECT_FLOAT_EQ(gray.r, gray.b);
  const gfx::Color pale = toned(blue, Tone{.lightness = 1, .saturation = 0});
  EXPECT_FLOAT_EQ(pale.r, pale.b);
  const gfx::Color bounded = toned(hex(0x808080), 9, 0.75F);
  EXPECT_FLOAT_EQ(bounded.r, 0.75F);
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

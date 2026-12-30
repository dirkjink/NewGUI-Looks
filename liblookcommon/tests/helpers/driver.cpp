// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/testing/controls.hpp>
#include <liblookcommon/testing/frames.hpp>
#include <liblookcommon/testing/pixels.hpp>
#include <liblookcommon/testing/text_systems.hpp>

#include <gtest/gtest.h>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/flat_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/test/image.hpp>
#include <libngui/test/look_calls.hpp>
#include <libngui/text/text_system.hpp>
#include <libngui/window_defs.hpp>

#include <array>
#include <cstdint>
#include <utility>
#include <vector>

namespace {

using namespace ngui;
using namespace lookcommon::testing;
using look::ControlState;
using test::Rgba8;

constexpr Rgba8 white = rgb(0xFFFFFF);
constexpr Rgba8 red = rgb(0xFF0000);

// A red rectangle in a white image of 5 x 4.
constexpr gfx::Rect spot{1, 2, 3, 3};

test::Image spotted() {
  return draw_control(
      *look::create_flat_look(), look::Palette::light(), 5, 4,
      [](const look::ControlLook& /*look*/, look::DrawContext& context,
         gfx::Rect& rect) {
        context.canvas.fill_rect(rect, {.color = color(0xFFFFFF)});
        context.canvas.fill_rect(spot, {.color = color(0xFF0000)});
      });
}

TEST(PixelsTest, ReadsColorsAsWritten) {
  // What is tested: rgb(), color() and pixel() with a color of three different
  //   components.
  // Success criteria: each component is in its place, opaque; pixel() gives
  //   back what color() was made from.
  // Why it matters: the looks' tests write all measured colors this way; two
  //   components swapped would make every comparison one with a wrong color.
  EXPECT_EQ(rgb(0x123456), (Rgba8{.r = 0x12, .g = 0x34, .b = 0x56, .a = 255}));
  EXPECT_EQ(pixel(color(0x123456)), rgb(0x123456));
}

TEST(PixelsTest, IsNearOnlyWithinTheTolerance) {
  // What is tested: both is_near() at the tolerance and one beyond it, for each
  //   component, upwards and downwards, with the default and with a given
  //   tolerance; the message of a failure.
  // Success criteria: true at the tolerance, false beyond it; the message
  //   names both pixels.
  // Why it matters: nearly every test of a look compares with it; if it
  //   accepted too much, they would all pass with wrong colors.
  constexpr std::uint32_t middle = 0x808080;
  for (const unsigned shift : {0U, 8U, 16U}) {
    SCOPED_TRACE(shift);
    const std::uint32_t one = 1U << shift;
    for (const int tolerance : {0, 2, 12}) {
      SCOPED_TRACE(tolerance);
      const std::uint32_t most = one * static_cast<std::uint32_t>(tolerance);
      for (const std::uint32_t there : {middle + most, middle - most}) {
        EXPECT_TRUE(is_near(rgb(there), rgb(middle), tolerance));
        EXPECT_TRUE(is_near(rgb(there), middle, tolerance));
      }
      for (const std::uint32_t there :
           {middle + most + one, middle - most - one}) {
        EXPECT_FALSE(is_near(rgb(there), rgb(middle), tolerance));
        EXPECT_FALSE(is_near(rgb(there), middle, tolerance));
      }
    }
    EXPECT_TRUE(is_near(rgb(middle + (2 * one)), rgb(middle)));
    EXPECT_FALSE(is_near(rgb(middle + (3 * one)), rgb(middle)));
    EXPECT_TRUE(is_near(rgb(middle + (2 * one)), middle));
    EXPECT_FALSE(is_near(rgb(middle + (3 * one)), middle));
  }
  EXPECT_STREQ(is_near(red, white).message(),
               "(255, 0, 0, 255) instead of (255, 255, 255, 255)");
}

TEST(PixelsTest, WritesAnAreaAsText) {
  // What is tested: pattern() and both picture() on a red spot in a white
  //   image, for an area that is not at its origin.
  // Success criteria: a letter for each pixel and a line for each row of the
  //   area; '?' for a color without a name.
  // Why it matters: the looks compare arrows, check marks and lines with
  //   measured patterns; a shifted area would compare the wrong pixels.
  const test::Image image = spotted();
  EXPECT_EQ(pattern(image, {1, 1, 5, 4}, red), "....\n##..\n....\n");
  EXPECT_EQ(pattern(image, {1, 2, 4, 3}, rgb(0xFF0404), 3), "...\n");
  EXPECT_EQ(pattern(image, {1, 2, 4, 3}, rgb(0xFF0404), 4), "##.\n");
  constexpr std::array<std::pair<char, Rgba8>, 1> names{{{'r', red}}};
  EXPECT_EQ(picture(image, {0, 2, 4, 4}, names), "?rr?\n????\n");
  EXPECT_EQ(
      picture(image, {0, 2, 4, 3},
              [](const Rgba8& there) { return there == white ? 'w' : 'x'; }),
      "wxxw\n");
}

TEST(PixelsTest, CountsOnEachSideOfTheMiddle) {
  // What is tested: balance_of() and balance_on() on a spot that is left of the
  //   middle, below it, and partly in the middle column.
  // Success criteria: both count its two pixels; one more left than right, and
  //   both below.
  // Why it matters: the looks check with it that a check mark is centered.
  const test::Image image = spotted();
  for (const Balance& balance :
       {balance_of(image, 5, 3, red), balance_on(image, 5, 3, white)}) {
    EXPECT_EQ(balance.count, 2);
    EXPECT_EQ(balance.right, -1);
    EXPECT_EQ(balance.below, 2);
  }
  EXPECT_EQ(balance_of(image, 5, 4, rgb(0x00FF00)).count, 0);
}

TEST(ControlsTest, DrawsOnTheWindowsBackground) {
  // What is tested: draw_control() with a drawing that draws nothing, and the
  //   rectangle and look it hands over.
  // Success criteria: the image has the size asked for and shows the palette's
  //   background everywhere; the drawing gets the whole area and that look.
  // Why it matters: the tests of all looks draw with it.
  const auto look = look::create_flat_look();
  const look::Palette palette = look::Palette::dark();
  const test::Image image =
      draw_control(*look, palette, 6, 3,
                   [&look](const look::ControlLook& given,
                           look::DrawContext& /*context*/, gfx::Rect& rect) {
                     EXPECT_EQ(&given, look.get());
                     EXPECT_EQ(rect, (gfx::Rect{0, 0, 6, 3}));
                   });
  EXPECT_EQ(image.width(), 6);
  EXPECT_EQ(image.height(), 3);
  EXPECT_EQ(balance_on(image, 6, 3,
                       pixel(palette.get(look::ColorRole::panel_background)))
                .count,
            0);
}

TEST(ControlsTest, DrawsButtonsAndMarksInTheirState) {
  // What is tested: button_drawing() and mark_drawing() against the calls of
  //   the look they stand for, plain, default and chosen.
  // Success criteria: the same image as the calls; the states differ, and so do
  //   a chosen check box and a chosen radio button.
  // Why it matters: a drawing that lost the state would let the looks' tests of
  //   default or chosen controls look at the plain ones.
  const auto look = look::create_flat_look();
  const auto drawn = [&look](const Drawing& draw) {
    const test::Image image =
        draw_control(*look, look::Palette::light(), 20, 20, draw);
    std::vector<Rgba8> pixels;
    for (std::int32_t y = 0; y < image.height(); y++) {
      for (std::int32_t x = 0; x < image.width(); x++) {
        pixels.push_back(image.at(x, y));
      }
    }
    return pixels;
  };
  for (const look::ControlStateFlags flags :
       {look::ControlStateFlags{},
        look::ControlStateFlags{ControlState::default_button},
        look::ControlStateFlags{ControlState::activated}}) {
    EXPECT_TRUE(drawn(button_drawing(flags)) ==
                drawn([flags](const look::ControlLook& given,
                              look::DrawContext& context, gfx::Rect& rect) {
                  given.draw_button_frame(context, rect, {}, {}, flags);
                  given.draw_button_background(context, rect, {}, flags);
                }));
    EXPECT_TRUE(drawn(mark_drawing(false, flags)) ==
                drawn([flags](const look::ControlLook& given,
                              look::DrawContext& context, gfx::Rect& rect) {
                  given.draw_check_box(context, rect, {}, flags);
                }));
    EXPECT_TRUE(drawn(mark_drawing(true, flags)) ==
                drawn([flags](const look::ControlLook& given,
                              look::DrawContext& context, gfx::Rect& rect) {
                  given.draw_radio_button(context, rect, {}, flags);
                }));
  }
  EXPECT_FALSE(drawn(button_drawing({})) ==
               drawn(button_drawing(ControlState::default_button)));
  for (const bool radio : {false, true}) {
    EXPECT_FALSE(drawn(mark_drawing(radio, {})) ==
                 drawn(mark_drawing(radio, ControlState::activated)));
  }
  EXPECT_FALSE(drawn(mark_drawing(true, ControlState::activated)) ==
               drawn(mark_drawing(false, ControlState::activated)));
}

TEST(ControlsTest, KnowsEveryCall) {
  // What is tested: every_call().
  // Success criteria: as many calls as the test kit's two lists have together.
  // Why it matters: the looks draw everything at any size with it; a list left
  //   out would leave methods untested in all of them.
  const auto look = look::create_flat_look();
  EXPECT_EQ(every_call(*look).size(),
            test::every_look_call(*look).size() +
                test::every_added_look_call(*look).size());
}

TEST(FramesTest, MakesTheFrameAskedFor) {
  // What is tested: make_frame() with and without flags and size.
  // Success criteria: the content has the size, 300 x 200 by default; a window
  //   that cannot be closed has no button for it; a window without a border has
  //   no title bar.
  // Why it matters: the frame tests of all looks start with it.
  using Region = look::WindowDecorator::Region;
  const auto look = look::create_flat_look();
  const auto plain = make_frame(*look, "Flat", WindowLook::titled);
  EXPECT_EQ(plain->content_size(), (gfx::Size{300, 200}));
  EXPECT_FALSE(plain->button_rect(Region::close_button).is_empty());
  const auto open = make_frame(*look, "Flat", WindowLook::titled,
                               WindowFlag::not_closable, {80, 60});
  EXPECT_EQ(open->content_size(), (gfx::Size{80, 60}));
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  const auto bare = make_frame(*look, "Flat", WindowLook::no_border);
  EXPECT_TRUE(bare->title_bar_rect().is_empty());
}

TEST(FramesTest, FindsPixelsFromTheContentOn) {
  // What is tested: draw_frame() with a background, and pixel_at(), count_in()
  //   and pattern() on its image, inside the content and in the title bar.
  // Success criteria: the content shows the background, by every pixel_at(), in
  //   the count and as '_' in the pattern; the title bar does not, and is '?'
  //   where its color has no name; an image without a background is white in
  //   the content.
  // Why it matters: frames begin left of and above the content; an offset
  //   forgotten would compare other pixels than the measured ones.
  constexpr std::uint32_t outside = 0xFF00FF;
  constexpr std::array<std::pair<char, std::uint32_t>, 1> names{
      {{'.', outside}}};
  const auto look = look::create_flat_look();
  const auto frame =
      make_frame(*look, "Flat", WindowLook::titled, {}, {40, 30});
  const look::Palette palette = look::Palette::light();
  const test::Image image = draw_frame(*frame, palette, color(outside));
  EXPECT_EQ(image.width(), static_cast<std::int32_t>(frame->bounds().width()));
  EXPECT_EQ(pixel_at(image, *frame, 0, 0), rgb(outside));
  EXPECT_EQ(pixel_at(image, *frame, 39.5F, 29.5F), rgb(outside));
  EXPECT_FALSE(is_near(pixel_at(image, *frame, 20, -4), outside));
  EXPECT_FALSE(is_near(pixel_at(image, *frame, 20.5F, -3.5F), outside));
  EXPECT_FALSE(is_near(pixel_at(image, *frame, 20.5F, -4), outside));
  EXPECT_EQ(count_in(image, *frame, {0, 0, 40, 30}, outside), 40 * 30);
  EXPECT_EQ(count_in(image, *frame, {20, -4, 22, 1}, outside), 2);
  EXPECT_EQ(pattern(image, *frame, {20, -1, 22, 1}, names, outside),
            "??\n__\n");
  EXPECT_EQ(pixel_at(draw_frame(*frame, palette), *frame, 5, 5), white);
}

TEST(FramesTest, FindsTheTitle) {
  // What is tested: runs_of() with OneGlyphText and SevenWideText.
  // Success criteria: one text of one glyph with the first, with the second one
  //   of as many glyphs as the title has letters.
  // Why it matters: the looks check color and place of the title with it; no
  //   text found would leave nothing to check.
  const auto look = look::create_flat_look();
  const auto palette = look::Palette::light();
  const OneGlyphText one;
  const SevenWideText seven;
  const auto runs = [&](const text::TextSystem& text) {
    const auto frame = look->create_window_decorator(text);
    frame->set_window_look(WindowLook::titled);
    frame->set_content_size({300, 200});
    frame->set_title("Flat");
    return runs_of(*frame, palette, text).size();
  };
  EXPECT_EQ(runs(one), 1U);
  EXPECT_EQ(runs(seven), 1U);
  EXPECT_FLOAT_EQ(seven.string_width("Flat", text::FontRole::plain), 28);
  EXPECT_EQ(seven.truncate("Flat", 15, {}, text::FontRole::plain), "Fl");
  EXPECT_EQ(seven.shape("Flat", text::FontRole::plain).glyphs.size(), 4U);
  EXPECT_EQ(one.shape("Flat", text::FontRole::plain).glyphs.size(), 1U);
}

}  // namespace

// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplan9look/plan9_look.hpp>

#include <gtest/gtest.h>
#include <liblookcommon/testing/frame_checks.hpp>
#include <liblookcommon/testing/frames.hpp>
#include <liblookcommon/testing/pixels.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/test/image.hpp>
#include <libngui/window_defs.hpp>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <set>
#include <string>

namespace {

using namespace ngui;
using Region = look::WindowDecorator::Region;
using lookcommon::testing::check_frames_without_title;
using lookcommon::testing::check_resize_areas;
using lookcommon::testing::draw_frame;
using lookcommon::testing::is_near;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {}) {
  return lookcommon::testing::make_frame(*plan9look::create_plan9_look(),
                                         "Plan 9", window_look, flags);
}

gfx::Point middle(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

TEST(Plan9WindowTest, PutsItsButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: from the right end close, maximize and minimize, boxes of
  //   14 in a title of 20, with a line of 1 below it and rio's border of 4
  //   around both; every part answers to a click in its middle.
  // Why it matters: Plan 9 has no such buttons; they are where most systems
  //   have them, so that nobody has to look for them.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(middle(frame->button_rect(Region::close_button)),
            (gfx::Point{290, -11}));
  EXPECT_EQ(middle(frame->button_rect(Region::zoom_button)),
            (gfx::Point{273, -11}));
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{256, -11}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -21, 300, -1}));
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-4, -25, 304, 204}));
  EXPECT_EQ(frame->region_at({256, -11}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({273, -11}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({290, -11}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -11}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(Plan9WindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be closed.
  // Success criteria: it has no such button, and maximize takes its place.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(middle(open->button_rect(Region::zoom_button)),
            (gfx::Point{290, -11}));
}

TEST(Plan9WindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the frame but no title bar and no
  //   buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  check_frames_without_title(*plan9look::create_plan9_look());
  EXPECT_EQ(make_frame(WindowLook::bordered)->bounds(),
            (gfx::Rect{-4, -4, 304, 204}));
}

TEST(Plan9WindowTest, ResizesByItsFrame) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: every point of the frame resizes, by the corner within 20
  //   of it; the areas lie in the frame's bounds and in none of the buttons or
  //   the content; none for a fixed window.
  // Why it matters: an area over the close button would resize instead of
  //   close, one over the content would take the application's clicks.
  check_resize_areas(
      *plan9look::create_plan9_look(),
      {{.where = {-3, -24}, .region = Region::left_top_corner},
       {.where = {15, -24}, .region = Region::left_top_corner},
       {.where = {-3, -10}, .region = Region::left_top_corner},
       {.where = {150, -22}, .region = Region::top_border},
       {.where = {295, -24}, .region = Region::right_top_corner},
       {.where = {-1, 100}, .region = Region::left_border},
       {.where = {303, 100}, .region = Region::right_border},
       {.where = {150, 203}, .region = Region::bottom_border},
       {.where = {-1, 195}, .region = Region::left_bottom_corner},
       {.where = {290, 201}, .region = Region::right_bottom_corner},
       {.where = {303, 203}, .region = Region::right_bottom_corner},
       {.where = {301, 190}, .region = Region::right_bottom_corner}});
}

test::Image drawn(look::WindowDecorator& frame) {
  return draw_frame(frame, plan9look::plan9_palette(false));
}

TEST(Plan9WindowTest, DrawsTheFrameOfRio) {
  // What is tested: the frame of a window with and without the focus, rendered:
  //   its edges, the title, the line below it and the content.
  // Success criteria: the measured colors: a border of 4 pixels, green blue
  // with
  //   the focus and pale without it, around a tag of Acme with its purple line;
  //   the content is left untouched.
  // Why it matters: the border is what tells the active window; drawing into
  //   the content would cover the application.
  for (const bool focus : {true, false}) {
    SCOPED_TRACE(focus);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(focus);
    const gfx::Rect bounds = frame->bounds();
    const test::Image image = drawn(*frame);
    const auto at = [&](float x, float y) {
      return image.at(static_cast<std::int32_t>(x - bounds.x0),
                      static_cast<std::int32_t>(y - bounds.y0));
    };
    const std::uint32_t border = focus ? 0x55AAAA : 0x9EEEEE;
    for (const float depth : {0.0F, 3.0F}) {
      SCOPED_TRACE(depth);
      EXPECT_TRUE(is_near(at(-4 + depth, 100), border));
      EXPECT_TRUE(is_near(at(300 + depth, 100), border));
      EXPECT_TRUE(is_near(at(150, 200 + depth), border));
      EXPECT_TRUE(is_near(at(150, -25 + depth), border));
    }
    EXPECT_TRUE(is_near(at(150, -21), 0xEAFFFF));
    EXPECT_TRUE(is_near(at(150, -2), 0xEAFFFF));
    EXPECT_TRUE(is_near(at(150, -1), 0x8888CC));
    EXPECT_EQ(at(150, 100), (test::Rgba8{255, 255, 255, 255}));
  }
}

TEST(Plan9WindowTest, FillsThePressedButton) {
  // What is tested: the three buttons at rest and pressed: their border, their
  //   surface and the black pixels of their signs.
  // Success criteria: Acme's purple border on the tag; filled with its color
  //   when pressed; three different signs.
  // Why it matters: the filling is the only answer to the click, the sign is
  //   what tells the buttons apart.
  std::set<std::string> signs;
  for (const Region button :
       {Region::minimize_button, Region::close_button, Region::zoom_button}) {
    SCOPED_TRACE(static_cast<int>(button));
    const auto frame = make_frame(WindowLook::titled);
    const gfx::Rect bounds = frame->bounds();
    const gfx::Rect area = frame->button_rect(button);
    const auto at = [&](const test::Image& image, int x, int y) {
      return image.at(static_cast<std::int32_t>(area.x0 - bounds.x0) + x,
                      static_cast<std::int32_t>(area.y0 - bounds.y0) + y);
    };
    const test::Image rest = drawn(*frame);
    EXPECT_TRUE(is_near(at(rest, 7, 1), 0x8888CC));
    EXPECT_TRUE(is_near(at(rest, 2, 2), 0xEAFFFF));
    std::string sign;
    for (int y = 2; y < 12; y++) {
      for (int x = 2; x < 12; x++) {
        sign += at(rest, x, y).g < 0x80 ? '#' : '.';
      }
    }
    EXPECT_NE(sign.find('#'), std::string::npos);
    signs.insert(sign);
    frame->set_pressed(button, true);
    EXPECT_TRUE(is_near(at(drawn(*frame), 2, 2), 0x8888CC));
  }
  EXPECT_EQ(signs.size(), 3U);
}

}  // namespace

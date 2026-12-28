// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnextsteplook/nextstep_look.hpp>

#include <gtest/gtest.h>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/skia_backend.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/test/image.hpp>
#include <libngui/test/render.hpp>
#include <libngui/text/text_system.hpp>
#include <libngui/window_defs.hpp>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <utility>
#include <vector>

namespace {

using namespace ngui;
using Region = look::WindowDecorator::Region;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {}) {
  auto frame = nextsteplook::create_nextstep_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("NeXTSTEP");
  return frame;
}

TEST(NextstepWindowTest, PutsMinimizeLeftAndCloseRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: minimize at the left end of the title bar, close at its
  //   right end, squares of 25, and no button that maximizes; a black line
  //   around everything and a bar of 8 below the content; every part answers to
  //   a click in its middle.
  // Why it matters: it is NeXTSTEP's order, the opposite of others; users find
  //   the buttons without looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{0, -26, 25, -1}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{275, -26, 300, -1}));
  EXPECT_TRUE(frame->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -26, 300, -1}));
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-1, -27, 301, 209}));
  EXPECT_EQ(frame->region_at({12, -13}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({287, -13}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -13}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(NextstepWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the line around it but no title
  // bar,
  //   no buttons and no bar below; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-1, -1, 301, 201}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(NextstepWindowTest, ResizesByTheBarBelow) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: the bar resizes downwards, its last 29 pixels at either
  //   side also sideways, and nothing else does; the areas lie in the frame's
  //   bounds and in neither the title nor the content; a fixed window has no
  //   bar.
  // Why it matters: an area over the content would take the application's
  //   clicks, a bar that does nothing would mislead.
  for (const gfx::Size size : {gfx::Size{300, 200}, gfx::Size{4, 3}}) {
    SCOPED_TRACE(size.w);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_content_size(size);
    const gfx::Rect bounds = frame->bounds();
    EXPECT_TRUE(bounds.contains(frame->resize_rect()));
    for (const look::WindowDecorator::ResizeArea& area :
         frame->resize_areas()) {
      if (area.rect.is_empty()) {
        continue;
      }
      EXPECT_TRUE(bounds.contains(area.rect));
      EXPECT_FALSE(area.rect.intersects({0, 0, size.w, size.h}));
      EXPECT_FALSE(area.rect.intersects(frame->title_bar_rect()));
    }
  }
  const auto frame = make_frame(WindowLook::titled);
  const auto region_at = [&frame](gfx::Point where) {
    if (frame->resize_rect().contains(where)) {
      return Region::right_bottom_corner;
    }
    for (const look::WindowDecorator::ResizeArea& area :
         frame->resize_areas()) {
      if (area.rect.contains(where)) {
        return area.region;
      }
    }
    return Region::none;
  };
  EXPECT_EQ(region_at({5, 204}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({28, 204}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({30, 204}), Region::bottom_border);
  EXPECT_EQ(region_at({270, 204}), Region::bottom_border);
  EXPECT_EQ(region_at({272, 204}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({150, -27}), Region::none);
  EXPECT_EQ(region_at({-1, 100}), Region::none);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
  EXPECT_EQ(fixed->bounds(), (gfx::Rect{-1, -27, 301, 201}));
}

test::Image drawn(look::WindowDecorator& frame) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  const look::Palette palette = nextsteplook::nextstep_palette(false);
  look::DrawContext context{.canvas = canvas,
                            .caps = caps,
                            .palette = palette,
                            .text = text::TextSystem::get_default(),
                            .scale = 1};
  frame.draw(context);
  gfx::SkiaBackend backend;
  auto image = test::render_to_image(backend, *canvas.finish());
  EXPECT_TRUE(image.has_value());
  return image.has_value() ? *std::move(image) : test::Image{};
}

bool is_near(const test::Rgba8& pixel, std::uint32_t color) {
  constexpr int tolerance = 2;
  const auto channel = [color](unsigned shift) {
    return static_cast<int>((color >> shift) & 0xFFU);
  };
  return std::abs(pixel.r - channel(16)) <= tolerance &&
         std::abs(pixel.g - channel(8)) <= tolerance &&
         std::abs(pixel.b - channel(0)) <= tolerance;
}

TEST(NextstepWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the frame of a window with and without the focus and of one
  //   without buttons, rendered: the line around it, the title bar, the bar
  //   below, and the content.
  // Success criteria: the measured colors: a black title bar with the focus and
  //   a light gray one without it, each part raised and black lines between
  //   them; without buttons the title takes their place; the content is left
  //   untouched.
  // Why it matters: the black is what tells the active window; drawing into the
  //   content would cover the application.
  struct Case {
    bool focus = false;
    std::uint32_t surface = 0;
    std::uint32_t light = 0;
    std::uint32_t dark = 0;
  };
  for (const Case& check : {Case{.focus = true,
                                 .surface = 0x000000,
                                 .light = 0xB6B6B6,
                                 .dark = 0x616161},
                            Case{.focus = false,
                                 .surface = 0xAAAAAA,
                                 .light = 0xFFFFFF,
                                 .dark = 0x555555}}) {
    SCOPED_TRACE(check.focus);
    for (const bool buttons : {true, false}) {
      SCOPED_TRACE(buttons);
      const auto frame = make_frame(
          WindowLook::titled,
          buttons ? WindowFlags{}
                  : WindowFlag::not_minimizable | WindowFlag::not_closable);
      frame->set_focus(check.focus);
      const gfx::Rect bounds = frame->bounds();
      const test::Image image = drawn(*frame);
      const auto at = [&](float x, float y) {
        return image.at(static_cast<std::int32_t>(x - bounds.x0),
                        static_cast<std::int32_t>(y - bounds.y0));
      };
      for (const gfx::Point& line :
           {gfx::Point{60, -27}, gfx::Point{60, -1}, gfx::Point{-1, 100},
            gfx::Point{300, 100}, gfx::Point{60, 208}}) {
        EXPECT_TRUE(is_near(at(line.x, line.y), 0x000000));
      }
      EXPECT_TRUE(is_near(at(60, -26), check.light));
      EXPECT_TRUE(is_near(at(60, -13), check.surface));
      EXPECT_TRUE(is_near(at(60, -2), check.dark));
      // between the button and the title
      EXPECT_TRUE(is_near(at(24, -13), buttons ? check.dark : check.surface));
      EXPECT_TRUE(is_near(at(25, -13), buttons ? 0x000000 : check.surface));
      EXPECT_TRUE(is_near(at(26, -13), buttons ? check.light : check.surface));
      // the bar below has the window's colors with and without the focus
      EXPECT_TRUE(is_near(at(60, 200), 0x555555));
      EXPECT_TRUE(is_near(at(60, 201), 0xFFFFFF));
      EXPECT_TRUE(is_near(at(60, 204), 0xAAAAAA));
      EXPECT_TRUE(is_near(at(28, 204), 0x555555));
      EXPECT_TRUE(is_near(at(29, 204), 0xFFFFFF));
      EXPECT_TRUE(is_near(at(270, 204), 0x555555));
      EXPECT_TRUE(is_near(at(271, 204), 0xFFFFFF));
      EXPECT_EQ(at(150, 100), (test::Rgba8{255, 255, 255, 255}));
    }
  }
}

TEST(NextstepWindowTest, WhitensThePressedButton) {
  // What is tested: both buttons at rest and pressed: their surface and their
  //   symbols.
  // Success criteria: black with a white symbol at rest, white with a black one
  //   when pressed; the two symbols differ.
  // Why it matters: the white is the only answer to the click, the symbol is
  //   what tells the buttons apart.
  std::vector<int> sizes;
  for (const Region button : {Region::minimize_button, Region::close_button}) {
    SCOPED_TRACE(static_cast<int>(button));
    const auto frame = make_frame(WindowLook::titled);
    const gfx::Rect bounds = frame->bounds();
    const gfx::Rect area = frame->button_rect(button);
    const auto count = [&](const test::Image& image, std::uint32_t color) {
      int found = 0;
      for (int y = 2; y < 23; y++) {
        for (int x = 2; x < 23; x++) {
          found +=
              is_near(
                  image.at(static_cast<std::int32_t>(area.x0 - bounds.x0) + x,
                           static_cast<std::int32_t>(area.y0 - bounds.y0) + y),
                  color)
                  ? 1
                  : 0;
        }
      }
      return found;
    };
    const test::Image rest = drawn(*frame);
    EXPECT_GT(count(rest, 0x000000), 300);
    EXPECT_GT(count(rest, 0xFFFFFF), 10);
    sizes.push_back(count(rest, 0xFFFFFF));
    frame->set_pressed(button, true);
    const test::Image held = drawn(*frame);
    EXPECT_GT(count(held, 0xFFFFFF), 300);
    EXPECT_GT(count(held, 0x000000), 10);
  }
  EXPECT_NE(sizes.at(0), sizes.at(1));
}

}  // namespace

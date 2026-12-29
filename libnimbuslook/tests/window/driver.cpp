// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnimbuslook/nimbus_look.hpp>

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

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <tuple>
#include <utility>
#include <vector>

namespace {

using namespace ngui;
using Region = look::WindowDecorator::Region;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {}) {
  auto frame = nimbuslook::create_nimbus_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Open");
  return frame;
}

TEST(NimbusWindowTest, PutsTheButtonsAtTheRightEnd) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at(); the same of a
  //   floating one.
  // Success criteria: the measured places: a frame of 6 at the sides and below,
  // and
  //   over its whole width a title bar of 25, whose upper 4 resize; at its
  //   right end the buttons that minimize, maximize and close, 18 x 17, 2
  //   apart, 4 from the top; the last ends where the content does, and the
  //   floating window has it alone.
  // Why it matters: users find the buttons without looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -21, 300, 0}));
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-6, -25, 306, 206}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{282, -21, 300, -4}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{262, -21, 280, -4}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{242, -21, 260, -4}));
  EXPECT_EQ(frame->region_at({290, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({270, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({250, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({281, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);

  const auto floating = make_frame(WindowLook::floating);
  EXPECT_EQ(floating->title_bar_rect(), frame->title_bar_rect());
  EXPECT_EQ(floating->button_rect(Region::close_button),
            frame->button_rect(Region::close_button));
  EXPECT_TRUE(floating->button_rect(Region::zoom_button).is_empty());
  EXPECT_TRUE(floating->button_rect(Region::minimize_button).is_empty());
}

TEST(NimbusWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has a line but no title bar and no
  //   buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered =
      make_frame(WindowLook::bordered, WindowFlag::not_resizable);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-1, -1, 301, 201}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(NimbusWindowTest, ResizesByItsFrame) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: the frame resizes, by the corner within 16 of it; the
  // areas
  //   lie in the window's bounds, and none covers the content or the title bar;
  //   none for a fixed window.
  // Why it matters: an area over the close button would resize instead of
  //   close, one over the content would take the application's clicks.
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
  EXPECT_EQ(region_at({-3, -23}), Region::left_top_corner);
  EXPECT_EQ(region_at({8, -23}), Region::left_top_corner);
  EXPECT_EQ(region_at({-3, -13}), Region::left_top_corner);
  EXPECT_EQ(region_at({150, -24}), Region::top_border);
  EXPECT_EQ(region_at({150, -20}), Region::none);
  EXPECT_EQ(region_at({295, -23}), Region::right_top_corner);
  EXPECT_EQ(region_at({-3, 100}), Region::left_border);
  EXPECT_EQ(region_at({304, 100}), Region::right_border);
  EXPECT_EQ(region_at({150, 204}), Region::bottom_border);
  EXPECT_EQ(region_at({-3, 195}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({290, 202}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({302, 202}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({302, 190}), Region::right_bottom_corner);
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
}

test::Image drawn(look::WindowDecorator& frame) {
  gfx::Canvas canvas(frame.bounds());
  // in the place of the application, whose content stays
  canvas.fill_rect(frame.bounds(), {.color = gfx::Color{1, 0, 1, 1}});
  const gfx::extension::Caps caps;
  const look::Palette palette = nimbuslook::nimbus_palette(false);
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

bool is_near(const test::Rgba8& pixel, std::uint32_t color, int tolerance = 3) {
  const auto channel = [color](unsigned shift) {
    return static_cast<int>((color >> shift) & 0xFFU);
  };
  return std::abs(pixel.r - channel(16)) <= tolerance &&
         std::abs(pixel.g - channel(8)) <= tolerance &&
         std::abs(pixel.b - channel(0)) <= tolerance;
}

// How many pixels of \a area of the window have \a color in \a image.
int count_in(const test::Image& image, const look::WindowDecorator& frame,
             const gfx::Rect& area, std::uint32_t color) {
  const gfx::Rect bounds = frame.bounds();
  const auto x0 = static_cast<std::int32_t>(area.x0 - bounds.x0);
  const auto y0 = static_cast<std::int32_t>(area.y0 - bounds.y0);
  const auto width = static_cast<std::int32_t>(area.width());
  const auto height = static_cast<std::int32_t>(area.height());
  int count = 0;
  for (std::int32_t y = 0; y < height; y++) {
    for (std::int32_t x = 0; x < width; x++) {
      count += is_near(image.at(x0 + x, y0 + y), color) ? 1 : 0;
    }
  }
  return count;
}

// The pixel of \a image, which shows \a frame, at \a x and \a y of the window.
test::Rgba8 pixel_at(const test::Image& image,
                     const look::WindowDecorator& frame, float x, float y) {
  const gfx::Rect bounds = frame.bounds();
  return image.at(static_cast<std::int32_t>(x - bounds.x0),
                  static_cast<std::int32_t>(y - bounds.y0));
}

// Compares the colors of a frame at places of its window.
void expect_places(
    look::WindowDecorator& frame,
    const std::vector<std::tuple<float, float, std::uint32_t>>& places) {
  const test::Image image = drawn(frame);
  for (const auto& [x, y, color] : places) {
    EXPECT_TRUE(is_near(pixel_at(image, frame, x, y), color)) << x << ", " << y;
  }
}

TEST(NimbusWindowTest, DrawsTheFrameOfNimbus) {
  // What is tested: the frame of a window with and without the focus, rendered:
  //   its lines, its title bar and the content.
  // Success criteria: the measured ones: a title bar with a gradient that ends
  //   in the frame's gray, lighter and with less contrast without the focus;
  //   around it a dark line and a light one, at the content two more; round
  //   corners; nothing is drawn on the content.
  // Why it matters: the colors are what tells the active window; drawing into
  //   the content would cover the application.
  const auto frame = make_frame(WindowLook::titled);
  expect_places(
      *frame, {{0, 0, 0xFF00FF},     {150, 100, 0xFF00FF}, {299, 199, 0xFF00FF},
               {40, -25, 0x2B2E33},  {-6, -10, 0x2B2E33},  {305, -10, 0x2B2E33},
               {40, -24, 0xF0F1F2},  {40, -23, 0xE3E5E8},  {40, -17, 0xC6C9D0},
               {40, -10, 0xB8BCC5},  {40, -2, 0xACB1BA},   {40, -1, 0x6C7280},
               {-6, 100, 0x2B2E33},  {-5, 100, 0xCCCFD5},  {-4, 100, 0xABB0BA},
               {-2, 100, 0x959EA7},  {-1, 100, 0x6C7280},  {300, 100, 0x6C7280},
               {303, 100, 0xABB0BA}, {305, 100, 0x2B2E33}, {150, 200, 0x6C7280},
               {150, 204, 0xEBECEE}, {150, 205, 0x2B2E33}});
  frame->set_focus(false);
  expect_places(*frame, {{0, 0, 0xFF00FF},
                         {150, 100, 0xFF00FF},
                         {40, -25, 0x888D97},
                         {305, -10, 0x888D97},
                         {40, -24, 0xAAAEB7},
                         {40, -23, 0xABAFB8},
                         {40, -12, 0xB6BAC2},
                         {40, -2, 0xBFC3CA},
                         {40, -1, 0x9EA3AD},
                         {-6, 100, 0x888D97},
                         {-5, 100, 0xC0C4CB},
                         {-4, 100, 0xC0C4CB},
                         {-2, 100, 0xCBCFD5},
                         {-1, 100, 0x9EA3AD},
                         {150, 200, 0x9EA3AD},
                         {150, 204, 0xD3D6DB},
                         {150, 205, 0x888D97}});
  // round corners, which show what is behind the window
  const test::Image image = drawn(*frame);
  EXPECT_GT(pixel_at(image, *frame, -6, -25).r, 0xB0);
  EXPECT_GT(pixel_at(image, *frame, 305, -25).r, 0xB0);
}

TEST(NimbusWindowTest, FramesDialogs) {
  // What is tested: a modal window, which has no title bar.
  // Success criteria: the frame of the others all around, and no title bar.
  // Why it matters: the frame says that the dialog is a window of its own.
  const auto dialog = make_frame(WindowLook::modal, WindowFlag::not_resizable);
  EXPECT_EQ(dialog->bounds(), (gfx::Rect{-6, -6, 306, 206}));
  EXPECT_TRUE(dialog->title_bar_rect().is_empty());
  const test::Image image = drawn(*dialog);
  EXPECT_TRUE(is_near(image.at(0, 100), 0x2B2E33));
  EXPECT_TRUE(is_near(image.at(100, 0), 0x2B2E33));
  EXPECT_TRUE(is_near(image.at(100, 3), 0xABB0BA));
  EXPECT_TRUE(is_near(image.at(100, 5), 0x6C7280));
  EXPECT_TRUE(is_near(image.at(100, 6), 0xFF00FF));
  EXPECT_TRUE(is_near(image.at(311, 100), 0x2B2E33));
  EXPECT_TRUE(is_near(image.at(100, 211), 0x2B2E33));
}

TEST(NimbusWindowTest, ResizesAThinLineFromOutsideToo) {
  // What is tested: a bordered window, whose frame is a line, that can be
  //   resized: its bounds, the areas that resize it, and what is drawn there.
  // Success criteria: 4 pixels from the content outwards resize; only the line
  //   is drawn.
  // Why it matters: a line alone is hard to hit with the mouse.
  const auto frame = make_frame(WindowLook::bordered);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-4, -4, 304, 204}));
  EXPECT_TRUE(std::ranges::any_of(
      frame->resize_areas(), [](const look::WindowDecorator::ResizeArea& area) {
        return area.region == Region::left_border &&
               area.rect.contains(gfx::Point{-4, 100}) &&
               area.rect.contains(gfx::Point{-1, 100});
      }));
  const test::Image image = drawn(*frame);
  EXPECT_TRUE(is_near(pixel_at(image, *frame, -1, 100), 0x2B2E33));
  EXPECT_TRUE(is_near(pixel_at(image, *frame, -2, 100), 0xFF00FF));
}

TEST(NimbusWindowTest, AnswersThePressedButton) {
  // What is tested: the three buttons at rest, under the mouse and pressed, and
  //   in a window without the focus; the number of white pixels of their signs.
  // Success criteria: the measured colors in the middle of their left side,
  //   orange, green and red: lighter under the mouse, darker when pressed; gray
  //   without the focus, but colored under the mouse; no two have the same
  //   sign.
  // Why it matters: this is the only answer to the click, the sign is what
  //   tells the buttons apart.
  struct Colors {
    Region button;
    std::uint32_t rest;
    std::uint32_t hover;
    std::uint32_t pressed;
  };
  std::vector<int> signs;
  for (const Colors& check : {Colors{.button = Region::minimize_button,
                                     .rest = 0xC06405,
                                     .hover = 0xD47A1D,
                                     .pressed = 0xB54900},
                              Colors{.button = Region::zoom_button,
                                     .rest = 0x647806,
                                     .hover = 0x8C9718,
                                     .pressed = 0x4A6003},
                              Colors{.button = Region::close_button,
                                     .rest = 0xA21A0D,
                                     .hover = 0xB93124,
                                     .pressed = 0x910000}}) {
    SCOPED_TRACE(static_cast<int>(check.button));
    const auto frame = make_frame(WindowLook::titled);
    const gfx::Rect area = frame->button_rect(check.button);
    const auto side = [&] {
      return pixel_at(drawn(*frame), *frame, area.x0 + 2, area.y0 + 11);
    };
    constexpr int tolerance = 5;
    signs.push_back(count_in(drawn(*frame), *frame, area, 0xFFFFFF));
    EXPECT_GE(signs.back(), 14);
    EXPECT_TRUE(is_near(side(), check.rest, tolerance));
    frame->set_hover(check.button);
    EXPECT_TRUE(is_near(side(), check.hover, tolerance));
    frame->set_pressed(check.button, true);
    EXPECT_TRUE(is_near(side(), check.pressed, tolerance));
    frame->set_pressed(check.button, false);
    frame->set_focus(false);
    EXPECT_TRUE(is_near(side(), check.hover, tolerance));
    frame->set_hover(Region::none);
    EXPECT_TRUE(is_near(side(), 0xBABEC5, tolerance));
  }
  EXPECT_NE(signs.at(0), signs.at(1));
  EXPECT_NE(signs.at(1), signs.at(2));
  EXPECT_NE(signs.at(0), signs.at(2));
}

TEST(NimbusWindowTest, LeavesOutTheButtonsAWindowDoesWithout) {
  // What is tested: windows that cannot be maximized, neither maximized nor
  //   minimized, and not closed.
  // Success criteria: the buttons are missing, the others move to the right
  //   end.
  // Why it matters: a button that looks as if it worked but does nothing would
  //   look broken.
  const gfx::Rect last{282, -21, 300, -4};
  const gfx::Rect second{262, -21, 280, -4};
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::minimize_button), second);
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button), last);
  EXPECT_EQ(open->button_rect(Region::minimize_button), second);

  const auto dialog =
      make_frame(WindowLook::titled,
                 WindowFlag::not_zoomable | WindowFlag::not_minimizable);
  EXPECT_EQ(dialog->button_rect(Region::close_button), last);
  EXPECT_EQ(dialog->region_at({270, -10}), Region::title_bar);
}

}  // namespace

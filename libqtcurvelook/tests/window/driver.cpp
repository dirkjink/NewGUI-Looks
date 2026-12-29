// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libqtcurvelook/qtcurve_look.hpp>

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
#include <array>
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
  auto frame = qtcurvelook::create_qtcurve_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Open");
  return frame;
}

TEST(QtCurveWindowTest, PutsTheButtonsAtTheRightEnd) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at(); the same of a
  //   floating one.
  // Success criteria: the measured places: a frame of 4 at the sides and below,
  //   and over its whole width a title bar of 19, whose upper 3 resize; at its
  //   right end the buttons that minimize, maximize and close, 13 x 13, 3 from
  //   the edges, the last one 20 from the others, which are 4 apart; the
  //   floating window has the last one alone.
  // Why it matters: users find the buttons without looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -16, 300, 0}));
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-4, -19, 304, 204}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{288, -16, 301, -3}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{255, -16, 268, -3}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{238, -16, 251, -3}));
  EXPECT_EQ(frame->region_at({295, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({260, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({245, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({278, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);

  const auto floating = make_frame(WindowLook::floating);
  EXPECT_EQ(floating->title_bar_rect(), frame->title_bar_rect());
  EXPECT_EQ(floating->button_rect(Region::close_button),
            frame->button_rect(Region::close_button));
  EXPECT_TRUE(floating->button_rect(Region::zoom_button).is_empty());
  EXPECT_TRUE(floating->button_rect(Region::minimize_button).is_empty());
}

TEST(QtCurveWindowTest, FramesWindowsByTheirLook) {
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

TEST(QtCurveWindowTest, ResizesByItsFrame) {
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
  EXPECT_EQ(region_at({-3, -18}), Region::left_top_corner);
  EXPECT_EQ(region_at({8, -18}), Region::left_top_corner);
  EXPECT_EQ(region_at({-3, -8}), Region::left_top_corner);
  EXPECT_EQ(region_at({150, -18}), Region::top_border);
  EXPECT_EQ(region_at({150, -15}), Region::none);
  EXPECT_EQ(region_at({295, -18}), Region::right_top_corner);
  EXPECT_EQ(region_at({-3, 100}), Region::left_border);
  EXPECT_EQ(region_at({302, 100}), Region::right_border);
  EXPECT_EQ(region_at({150, 202}), Region::bottom_border);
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
  const look::Palette palette = qtcurvelook::qtcurve_palette(false);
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

TEST(QtCurveWindowTest, DrawsTheFrameOfQtCurve) {
  // What is tested: the frame of a window with and without the focus, rendered:
  //   its lines, its title bar and the content.
  // Success criteria: the measured ones: the accent, or without the focus the
  //   window's color, lighter in the upper 10 rows of the title bar; round
  //   corners; nothing is drawn on the content.
  // Why it matters: the colors are what tells the active window; drawing into
  //   the content would cover the application.
  const auto frame = make_frame(WindowLook::titled);
  expect_places(*frame, {{0, 0, 0xFF00FF},
                         {150, 100, 0xFF00FF},
                         {299, 199, 0xFF00FF},
                         {40, -19, 0x69C4F9},
                         {40, -18, 0x65C1F6},
                         {40, -16, 0x5BBBF2},
                         {40, -13, 0x4EB3EC},
                         {40, -10, 0x43ACE8},
                         {40, -9, 0x43ACE8},
                         {40, -1, 0x43ACE8},
                         {-4, 100, 0x43ACE8},
                         {-1, 100, 0x43ACE8},
                         {300, 100, 0x43ACE8},
                         {303, 100, 0x43ACE8},
                         {150, 200, 0x43ACE8},
                         {150, 203, 0x43ACE8}});
  frame->set_focus(false);
  // the title bar's middle, where the picture has a title, is left out
  expect_places(*frame, {{0, 0, 0xFF00FF},
                         {150, 100, 0xFF00FF},
                         {40, -19, 0xFAFAFA},
                         {40, -18, 0xF6F5F5},
                         {40, -16, 0xEDECEB},
                         {40, -3, 0xD6D2D0},
                         {-4, 100, 0xD6D2D0},
                         {303, 100, 0xD6D2D0},
                         {150, 203, 0xD6D2D0}});
  // round corners, which show what is behind the window
  const test::Image image = drawn(*frame);
  EXPECT_LT(pixel_at(image, *frame, -4, -19).g, 0x40);
  EXPECT_LT(pixel_at(image, *frame, 303, -19).g, 0x40);
}

TEST(QtCurveWindowTest, FramesDialogs) {
  // What is tested: a modal window, which has no title bar.
  // Success criteria: the frame of the others all around, and no title bar.
  // Why it matters: the frame says that the dialog is a window of its own.
  const auto dialog = make_frame(WindowLook::modal, WindowFlag::not_resizable);
  EXPECT_EQ(dialog->bounds(), (gfx::Rect{-4, -4, 304, 204}));
  EXPECT_TRUE(dialog->title_bar_rect().is_empty());
  expect_places(*dialog, {{-4, 100, 0x43ACE8},
                          {150, -4, 0x43ACE8},
                          {150, -1, 0x43ACE8},
                          {150, 0, 0xFF00FF},
                          {303, 100, 0x43ACE8},
                          {150, 203, 0x43ACE8}});
}

TEST(QtCurveWindowTest, ResizesAThinLineFromOutsideToo) {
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
  EXPECT_TRUE(is_near(pixel_at(image, *frame, -1, 100), 0x2E82B1));
  EXPECT_TRUE(is_near(pixel_at(image, *frame, -2, 100), 0xFF00FF));
}

TEST(QtCurveWindowTest, AnswersThePressedButton) {
  // What is tested: the three buttons at rest, under the mouse and pressed: the
  //   colors inside their edge above, below, at the left and at the right, and
  //   the pixels of their signs; the sign of the one that closes under the
  //   mouse.
  // Success criteria: the measured colors: a disk in the frame's color, darker
  //   below and as a whole when pressed; signs of 14, 29 and 33 pixels, that of
  //   the last one red under the mouse; white and moved by a pixel to the right
  //   and down when pressed.
  // Why it matters: this is the only answer to the click, the sign is what
  //   tells the buttons apart.
  struct Colors {
    Region button = Region::none;
    std::array<std::uint32_t, 4> rest{};
    std::array<std::uint32_t, 4> hover{};
    std::array<std::uint32_t, 4> pressed{};
    int sign = 0;
  };
  for (const Colors& check :
       {Colors{.button = Region::minimize_button,
               .rest = {0x51B4EE, 0x38A2DE, 0x45ABE6, 0x45ABE5},
               .hover = {0x57B8F0, 0x3CA6E1, 0x4AAFE9, 0x49AFE8},
               .pressed = {0x2D97D4, 0x2B8FC9, 0x2C93CF, 0x2C93CE},
               .sign = 14},
        Colors{.button = Region::zoom_button,
               .rest = {0x51B4EE, 0x38A2DE, 0x45ABE6, 0x45ABE5},
               .hover = {0x57B8F0, 0x3CA6E1, 0x4AAFE9, 0x49AFE8},
               .pressed = {0x2D97D4, 0x2B8FC9, 0x2C93CF, 0x2C93CE},
               .sign = 29},
        Colors{.button = Region::close_button,
               .rest = {0x51B4EE, 0x38A2DE, 0x45ABE6, 0x45ABE5},
               .hover = {0x57B8F0, 0x3CA6E1, 0x4AAFE9, 0x49AFE8},
               .pressed = {0x2D97D4, 0x2B8FC9, 0x2C93CF, 0x2C93CE},
               .sign = 33}}) {
    SCOPED_TRACE(static_cast<int>(check.button));
    const auto frame = make_frame(WindowLook::titled);
    const gfx::Rect area = frame->button_rect(check.button);
    const auto expect_disk = [&](const std::array<std::uint32_t, 4>& colors) {
      const test::Image image = drawn(*frame);
      constexpr int tolerance = 10;
      const float x = area.x0;
      const float y = area.y0;
      EXPECT_TRUE(is_near(pixel_at(image, *frame, x + 6, y + 1), colors.at(0),
                          tolerance));
      EXPECT_TRUE(is_near(pixel_at(image, *frame, x + 6, y + 11), colors.at(1),
                          tolerance));
      EXPECT_TRUE(is_near(pixel_at(image, *frame, x + 1, y + 6), colors.at(2),
                          tolerance));
      EXPECT_TRUE(is_near(pixel_at(image, *frame, x + 11, y + 6), colors.at(3),
                          tolerance));
    };
    // the disk and its line have little red
    const auto expect_sign = [&](float x, float y) {
      const test::Image image = drawn(*frame);
      int inside = 0;
      int all = 0;
      for (int place = 0; place < 13 * 13; place++) {
        const auto column = static_cast<float>(place % 13);
        const int line = place / 13;
        const auto row = static_cast<float>(line);
        if (pixel_at(image, *frame, area.x0 + column, area.y0 + row).r < 0xA0) {
          continue;
        }
        all++;
        const bool within =
            column >= x && column < x + 7 && row >= y && row < y + 7;
        inside += within ? 1 : 0;
      }
      EXPECT_EQ(all, check.sign);
      EXPECT_EQ(inside, check.sign);
    };
    expect_disk(check.rest);
    expect_sign(3, 3);
    frame->set_hover(check.button);
    expect_disk(check.hover);
    expect_sign(3, 3);
    const test::Rgba8 middle =
        pixel_at(drawn(*frame), *frame, area.x0 + 6, area.y0 + 6);
    EXPECT_EQ(is_near(middle, 0xBE5252), check.button == Region::close_button);
    frame->set_pressed(check.button, true);
    expect_disk(check.pressed);
    expect_sign(4, 4);
  }
}

TEST(QtCurveWindowTest, LeavesOutTheButtonsAWindowDoesWithout) {
  // What is tested: windows that cannot be maximized, neither maximized nor
  //   minimized, and not closed.
  // Success criteria: the buttons are missing, the others move to the right
  //   end.
  // Why it matters: a button that looks as if it worked but does nothing would
  //   look broken.
  const gfx::Rect last{288, -16, 301, -3};
  const gfx::Rect second{255, -16, 268, -3};
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::minimize_button), second);
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button), last);
  // only the one that closes stands apart
  EXPECT_EQ(open->button_rect(Region::minimize_button),
            (gfx::Rect{271, -16, 284, -3}));

  const auto dialog =
      make_frame(WindowLook::titled,
                 WindowFlag::not_zoomable | WindowFlag::not_minimizable);
  EXPECT_EQ(dialog->button_rect(Region::close_button), last);
  EXPECT_EQ(dialog->region_at({260, -10}), Region::title_bar);
}

}  // namespace

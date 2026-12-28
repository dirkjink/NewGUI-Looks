// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libclearlookslook/clearlooks_look.hpp>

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

namespace {

using namespace ngui;
using Region = look::WindowDecorator::Region;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {}) {
  auto frame =
      clearlookslook::create_clearlooks_look()->create_window_decorator(
          text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Clearlooks");
  return frame;
}

gfx::Point middle(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

TEST(ClearlooksWindowTest, PutsTheButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: minimize, maximize, close from the left, with their
  //   middles 62, 38 and 14 from the content's right edge and 13 above it; the
  //   title bar is 25 high and a pixel wider than the content at each side;
  //   every part answers to a click in its middle.
  // Why it matters: it is Marco's order; users close windows without
  // looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(middle(frame->button_rect(Region::close_button)),
            (gfx::Point{286, -13}));
  EXPECT_EQ(middle(frame->button_rect(Region::zoom_button)),
            (gfx::Point{262, -13}));
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{238, -13}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{-1, -25, 301, 0}));
  EXPECT_EQ(frame->region_at({286, -13}), Region::close_button);
  EXPECT_EQ(frame->region_at({262, -13}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({238, -13}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -12}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(ClearlooksWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be maximized.
  // Success criteria: it has no such button, and minimize takes its place
  //   beside close.
  // Why it matters: Marco leaves such a button out; a gap would look like a
  //   button that failed to draw.
  const auto frame = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(frame->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{262, -13}));
}

TEST(ClearlooksWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the shadow but no title bar and
  //   no buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_LT(bordered->bounds().x0, 0);
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(ClearlooksWindowTest, ResizesAtEveryEdge) {
  // What is tested: resize_areas() and resize_rect() of a resizable window and
  //   of one that is not.
  // Success criteria: seven areas and the right bottom corner, all in the
  //   bounds and in none of the buttons; none for a fixed window.
  // Why it matters: an area over the close button would resize instead of
  //   close, one outside the bounds would get no mouse.
  const auto frame = make_frame(WindowLook::titled);
  ASSERT_EQ(frame->resize_areas().size(), 7U);
  EXPECT_TRUE(frame->bounds().contains(frame->resize_rect()));
  for (const look::WindowDecorator::ResizeArea& area : frame->resize_areas()) {
    EXPECT_TRUE(frame->bounds().contains(area.rect));
    for (const Region button :
         {Region::close_button, Region::zoom_button, Region::minimize_button}) {
      EXPECT_FALSE(area.rect.intersects(frame->button_rect(button)));
    }
  }
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
}

test::Image drawn(look::WindowDecorator& frame) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  const look::Palette palette = clearlookslook::clearlooks_palette(false);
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

TEST(ClearlooksWindowTest, DrawsTheTitleBarOfTheTheme) {
  // What is tested: the frame of a window with and without the focus,
  //   rendered: the first, a middle and the last row of the title bar, the line
  //   beside it and the ones beside the content, the shadow next to them, and
  //   the content.
  // Success criteria: the colors and opacities measured in the theme: blue with
  //   the focus and gray without it; the line around the content is light at
  //   the left and dark at the right and below; the content is left untouched.
  // Why it matters: the blue is what tells the active window; drawing into the
  //   content would cover the application.
  struct Case {
    bool focus;
    std::uint8_t first;
    std::uint8_t second;
    std::uint8_t last;
    std::uint8_t bar_line;
    std::uint8_t line;
    std::uint8_t light;
  };
  for (const Case& check : {Case{.focus = true,
                                 .first = 0xB2,
                                 .second = 0x98,
                                 .last = 0x4E,
                                 .bar_line = 0x45,
                                 .line = 0x6D,
                                 .light = 0xFF},
                            Case{.focus = false,
                                 .first = 0xF9,
                                 .second = 0xEA,
                                 .last = 0x9D,
                                 .bar_line = 0x85,
                                 .line = 0x85,
                                 .light = 0xF4}}) {
    SCOPED_TRACE(check.focus);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(check.focus);
    const gfx::Rect bounds = frame->bounds();
    const test::Image image = drawn(*frame);
    const auto at = [&](float x, float y) {
      return image.at(static_cast<std::int32_t>(x - bounds.x0),
                      static_cast<std::int32_t>(y - bounds.y0));
    };
    EXPECT_LE(std::abs(at(20, -25).r - check.first), 1);
    EXPECT_LE(std::abs(at(20, -24).r - check.second), 2);
    EXPECT_LE(std::abs(at(20, -1).r - check.last), 1);
    EXPECT_LE(std::abs(at(150, -26).r - check.bar_line), 1);
    EXPECT_LE(std::abs(at(-2, -10).r - check.bar_line), 1);
    EXPECT_LE(std::abs(at(-2, 100).r - check.line), 1);
    EXPECT_LE(std::abs(at(150, 201).r - check.line), 1);
    EXPECT_LE(std::abs(at(-1, 100).r - check.light), 1);
    EXPECT_LE(std::abs(at(300, 100).r - 0xD2), 1);
    EXPECT_LE(std::abs(at(150, 200).r - 0xD2), 1);
    // over white
    const auto opacity = [&at](float x, float y) {
      return 1 - (static_cast<float>(at(x, y).r) / 255);
    };
    EXPECT_NEAR(opacity(-3, 100), 0.149F, 0.015F);
    EXPECT_NEAR(opacity(150, -27), 0.149F, 0.015F);
    EXPECT_NEAR(opacity(150, 202), 0.149F, 0.015F);
    EXPECT_EQ(at(150, 100), (test::Rgba8{255, 255, 255, 255}));
  }
}

TEST(ClearlooksWindowTest, MarksTheButtonUnderTheMouse) {
  // What is tested: the squares of minimize, maximize and close at rest,
  //   under the mouse, pressed and without the focus: their border, their
  //   surface above the symbol, and the symbol.
  // Success criteria: the measured colors: paler under the mouse, darker
  //   pressed, white without the focus; each symbol has light and dark pixels
  //   with the focus.
  // Why it matters: the surface is what tells which button a click will hit.
  const auto is_near = [](const test::Rgba8& pixel, std::uint32_t color) {
    constexpr int tolerance = 5;
    const auto channel = [color](unsigned shift) {
      return static_cast<int>((color >> shift) & 0xFFU);
    };
    return std::abs(pixel.r - channel(16)) <= tolerance &&
           std::abs(pixel.g - channel(8)) <= tolerance &&
           std::abs(pixel.b - channel(0)) <= tolerance;
  };
  for (const Region button :
       {Region::minimize_button, Region::zoom_button, Region::close_button}) {
    SCOPED_TRACE(static_cast<int>(button));
    const auto frame = make_frame(WindowLook::titled);
    const gfx::Rect bounds = frame->bounds();
    const gfx::Point center = middle(frame->button_rect(button));
    const auto square = [&](float x, float y) {
      return drawn(*frame).at(
          static_cast<std::int32_t>(std::floor(center.x + x - bounds.x0)),
          static_cast<std::int32_t>(std::floor(center.y + y - bounds.y0)));
    };
    EXPECT_TRUE(is_near(square(0, -10), 0x48668A));
    EXPECT_TRUE(is_near(square(0, -7), 0x9ABAE3));
    int light = 0;
    int dark = 0;
    const test::Image image = drawn(*frame);
    for (int y = -7; y < 7; y++) {
      for (int x = -7; x < 7; x++) {
        const test::Rgba8 pixel =
            image.at(static_cast<std::int32_t>(center.x - bounds.x0) + x,
                     static_cast<std::int32_t>(center.y - bounds.y0) + y);
        light += is_near(pixel, 0xE1EAF6) ? 1 : 0;
        // the diagonal lines of a cross are blended with what lies beside them
        dark += pixel.r < 0x70 ? 1 : 0;
      }
    }
    EXPECT_GT(light, 10);
    EXPECT_GT(dark, 10);
    frame->set_hover(button);
    EXPECT_TRUE(is_near(square(0, -7), 0xAEC8E8));
    frame->set_pressed(button, true);
    EXPECT_TRUE(is_near(square(0, -7), 0x7AA1D1));
    frame->set_pressed(button, false);
    frame->set_hover(Region::none);
    frame->set_focus(false);
    EXPECT_TRUE(is_near(square(0, -10), 0x918E8A));
    EXPECT_TRUE(is_near(square(0, -7), 0xFFFFFF));
  }
}

}  // namespace

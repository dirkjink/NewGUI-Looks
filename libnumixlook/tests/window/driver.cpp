// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnumixlook/numix_look.hpp>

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

#include <cstdint>
#include <cstdlib>
#include <memory>
#include <utility>

namespace {

using namespace ngui;
using Region = look::WindowDecorator::Region;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {}) {
  auto frame = numixlook::create_numix_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Numix");
  return frame;
}

gfx::Point middle(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

TEST(NumixWindowTest, PutsTheButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: minimize, maximize, close from the left, with their
  //   middles 70, 43 and 16 from the right edge and 12 below the top; the
  //   title bar is 26 high; every part answers to a click in its middle.
  // Why it matters: it is the desktop's order; users close windows without
  // looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(middle(frame->button_rect(Region::close_button)),
            (gfx::Point{283.5F, -13.5F}));
  EXPECT_EQ(middle(frame->button_rect(Region::zoom_button)),
            (gfx::Point{256.5F, -13.5F}));
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{229.5F, -13.5F}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -26, 300, 0}));
  EXPECT_EQ(frame->region_at({283, -14}), Region::close_button);
  EXPECT_EQ(frame->region_at({256, -14}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({229, -14}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -14}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(NumixWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be maximized.
  // Success criteria: it has no such button, and minimize takes its place
  //   beside close.
  // Why it matters: Marco leaves such a button out; a gap would look like a
  //   button that failed to draw.
  const auto frame = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(frame->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{256.5F, -13.5F}));
}

TEST(NumixWindowTest, FramesWindowsByTheirLook) {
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

TEST(NumixWindowTest, ResizesAtEveryEdge) {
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

test::Image drawn(look::WindowDecorator& frame, bool dark) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  const look::Palette palette = numixlook::numix_palette(dark);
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

bool is_near(const test::Rgba8& pixel, std::uint32_t color, int tolerance = 2) {
  return std::abs(pixel.r - static_cast<int>(color >> 16U)) <= tolerance &&
         std::abs(pixel.g - static_cast<int>((color >> 8U) & 0xFFU)) <=
             tolerance &&
         std::abs(pixel.b - static_cast<int>(color & 0xFFU)) <= tolerance;
}

TEST(NumixWindowTest, DrawsTheTitleBarOfTheTheme) {
  // What is tested: the frame of a window with and without the focus, light
  //   and dark, rendered: the first and last row of the title bar, the pixels
  //   beside and below the window, and the content.
  // Success criteria: the colors and opacities measured in the theme, the same
  //   dark gray in both variants, also for the line around the window; the
  //   content is left untouched.
  // Why it matters: line and shadow set windows of the same color apart;
  //   drawing into the content would cover the application.
  for (const bool dark : {false, true}) {
    for (const bool focus : {true, false}) {
      SCOPED_TRACE(testing::Message() << dark << focus);
      const auto frame = make_frame(WindowLook::titled);
      frame->set_focus(focus);
      const gfx::Rect bounds = frame->bounds();
      const test::Image image = drawn(*frame, dark);
      const auto at = [&](float x, float y) {
        return image.at(static_cast<std::int32_t>(x - bounds.x0),
                        static_cast<std::int32_t>(y - bounds.y0));
      };
      for (const gfx::Point& where :
           {gfx::Point{30, -27}, gfx::Point{30, -26}, gfx::Point{30, -1},
            gfx::Point{-1, 100}, gfx::Point{300, 100}, gfx::Point{150, 200}}) {
        EXPECT_TRUE(is_near(at(where.x, where.y), 0x444444));
      }
      // over white: the shadow beyond the line
      const auto opacity = [&at](float x, float y) {
        return 1 - (static_cast<float>(at(x, y).r) / 255);
      };
      EXPECT_NEAR(opacity(-2, 100), 0.149F, 0.02F);
      EXPECT_NEAR(opacity(150, 201), 0.149F, 0.02F);
      EXPECT_NEAR(opacity(150, 209), focus ? 0.071F : 0.059F, 0.02F);
      EXPECT_EQ(at(150, 100), (test::Rgba8{255, 255, 255, 255}));
    }
  }
}

TEST(NumixWindowTest, MarksTheButtonUnderTheMouse) {
  // What is tested: the signs of the three buttons at rest, under the mouse,
  //   pressed, and in a window without the focus, light and dark.
  // Success criteria: the measured colors: a light sign, grayer without the
  //   focus, in the accent under the mouse and in its darker tone pressed; the
  //   title bar's color beside it.
  // Why it matters: the sign's color is what tells which button a click will
  //   hit.
  for (const bool dark : {false, true}) {
    for (const Region button :
         {Region::minimize_button, Region::zoom_button, Region::close_button}) {
      SCOPED_TRACE(testing::Message() << dark << static_cast<int>(button));
      const auto frame = make_frame(WindowLook::titled);
      const gfx::Rect bounds = frame->bounds();
      const gfx::Point center = middle(frame->button_rect(button));
      const auto expect = [&](std::uint32_t sign, int tolerance = 2) {
        const test::Image image = drawn(*frame, dark);
        const auto at = [&](float x, float y) {
          return image.at(static_cast<std::int32_t>(center.x + x - bounds.x0),
                          static_cast<std::int32_t>(center.y + y - bounds.y0));
        };
        // the cross is full in its middle, the others at their left
        EXPECT_TRUE(is_near(at(button == Region::close_button ? 0 : -3, 0),
                            sign, tolerance));
        EXPECT_TRUE(is_near(at(-6, 0), 0x444444));
      };
      expect(0xDDDDDD);
      frame->set_hover(button);
      expect(0xF0544C);
      frame->set_pressed(button, true);
      expect(0xE32115, 12);
      frame->set_pressed(button, false);
      frame->set_hover(Region::none);
      frame->set_focus(false);
      expect(0xAAAAAA);
    }
  }
}

}  // namespace

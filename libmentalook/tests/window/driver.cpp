// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmentalook/menta_look.hpp>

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
  auto frame = mentalook::create_menta_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Menta");
  return frame;
}

gfx::Point middle(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

TEST(MentaWindowTest, PutsTheButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: minimize, maximize, close from the left, with their
  //   middles 74.5, 46.5 and 18.5 from the right edge and 13.5 below the top;
  //   the title bar is 30 high; every part answers to a click in its middle.
  // Why it matters: it is Marco's order; users close windows without
  // looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(middle(frame->button_rect(Region::close_button)),
            (gfx::Point{281.5F, -16.5F}));
  EXPECT_EQ(middle(frame->button_rect(Region::zoom_button)),
            (gfx::Point{253.5F, -16.5F}));
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{225.5F, -16.5F}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -30, 300, 0}));
  EXPECT_EQ(frame->region_at({281.5F, -16.5F}), Region::close_button);
  EXPECT_EQ(frame->region_at({253.5F, -16.5F}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({225.5F, -16.5F}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -11}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(MentaWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be maximized.
  // Success criteria: it has no such button, and minimize takes its place
  //   beside close.
  // Why it matters: Marco leaves such a button out; a gap would look like a
  //   button that failed to draw.
  const auto frame = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(frame->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{253.5F, -16.5F}));
}

TEST(MentaWindowTest, FramesWindowsByTheirLook) {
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

TEST(MentaWindowTest, ResizesAtEveryEdge) {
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
  const look::Palette palette = mentalook::menta_palette(false);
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

TEST(MentaWindowTest, DrawsTheTitleBarOfTheTheme) {
  // What is tested: the frame of a window with and without the focus,
  //   rendered: the first, second and last row of the title bar, the line
  //   beside, above and below the window, the shadow next to it, and the
  //   content.
  // Success criteria: the colors and opacities measured in the theme: line and
  //   shadow are paler without the focus; the content is left untouched.
  // Why it matters: line and shadow set windows of the same gray apart;
  //   drawing into the content would cover the application.
  struct Case {
    bool focus;
    std::uint8_t line;
    float shadow;
  };
  for (const Case& check :
       {Case{.focus = true, .line = 0x6A, .shadow = 0.149F},
        Case{.focus = false, .line = 0x7F, .shadow = 0.149F}}) {
    SCOPED_TRACE(check.focus);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(check.focus);
    const gfx::Rect bounds = frame->bounds();
    const test::Image image = drawn(*frame);
    const auto at = [&](float x, float y) {
      return image.at(static_cast<std::int32_t>(x - bounds.x0),
                      static_cast<std::int32_t>(y - bounds.y0));
    };
    EXPECT_LE(std::abs(at(30, -30).r - 0xFF), 1);
    EXPECT_LE(std::abs(at(30, -29).r - 0xE7), 1);
    EXPECT_LE(std::abs(at(30, -1).r - 0xD4), 1);
    EXPECT_LE(std::abs(at(-1, 100).r - check.line), 1);
    EXPECT_LE(std::abs(at(150, -31).r - check.line), 1);
    EXPECT_LE(std::abs(at(150, 200).r - check.line), 1);
    // over white
    const auto opacity = [&at](float x, float y) {
      return 1 - (static_cast<float>(at(x, y).r) / 255);
    };
    EXPECT_NEAR(opacity(-2, 100), check.shadow, 0.015F);
    EXPECT_NEAR(opacity(150, -32), check.shadow, 0.015F);
    EXPECT_NEAR(opacity(150, 201), check.shadow, 0.015F);
    EXPECT_EQ(at(150, 100), (test::Rgba8{255, 255, 255, 255}));
  }
}

TEST(MentaWindowTest, MarksTheButtonUnderTheMouse) {
  // What is tested: the disks of minimize, maximize and close at rest, under
  //   the mouse and pressed, above their symbol and at their edge, and the tips
  //   of the two arrows.
  // Success criteria: the measured grays: paler under the mouse, darker
  //   pressed; minimize points down, maximize up.
  // Why it matters: the disk's color is what tells which button a click will
  //   hit.
  const auto is_near = [](const test::Rgba8& pixel, int gray, int tolerance) {
    return std::abs(pixel.r - gray) <= tolerance &&
           std::abs(pixel.b - gray) <= tolerance;
  };
  for (const Region button :
       {Region::minimize_button, Region::zoom_button, Region::close_button}) {
    SCOPED_TRACE(static_cast<int>(button));
    const auto frame = make_frame(WindowLook::titled);
    const gfx::Rect bounds = frame->bounds();
    const gfx::Point center = middle(frame->button_rect(button));
    const auto disk = [&](float x, float y) {
      return drawn(*frame).at(
          static_cast<std::int32_t>(std::floor(center.x + x - bounds.x0)),
          static_cast<std::int32_t>(std::floor(center.y + y - bounds.y0)));
    };
    EXPECT_TRUE(is_near(disk(0, -5), 0xF1, 3));
    EXPECT_TRUE(is_near(disk(-8, 0), 0xBA, 6));
    const bool points_down = disk(0, 1).r < disk(0, -2).r;
    if (button != Region::close_button) {
      EXPECT_EQ(points_down, button == Region::minimize_button);
    }
    frame->set_hover(button);
    EXPECT_TRUE(is_near(disk(0, -5), 0xFB, 3));
    frame->set_pressed(button, true);
    EXPECT_TRUE(is_near(disk(0, -5), 0xCD, 3));
  }
}

}  // namespace

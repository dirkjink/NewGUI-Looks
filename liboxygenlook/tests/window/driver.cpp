// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboxygenlook/oxygen_look.hpp>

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
  auto frame = oxygenlook::create_oxygen_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Oxygen");
  return frame;
}

gfx::Point middle(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

TEST(OxygenWindowTest, PutsTheButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: minimize, maximize, close from the left, with their
  //   middles 72, 44 and 16 from the right edge and 16 below the top; the
  //   title bar is 32 high; every part answers to a click in its middle.
  // Why it matters: it is KWin's order; users close windows without looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(middle(frame->button_rect(Region::close_button)),
            (gfx::Point{284, -16}));
  EXPECT_EQ(middle(frame->button_rect(Region::zoom_button)),
            (gfx::Point{256, -16}));
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{228, -16}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -32, 300, 0}));
  EXPECT_EQ(frame->region_at({284, -16}), Region::close_button);
  EXPECT_EQ(frame->region_at({256, -16}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({228, -16}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -16}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(OxygenWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be maximized.
  // Success criteria: it has no such button, and minimize takes its place
  //   beside close.
  // Why it matters: KWin leaves such a button out; a gap would look like a
  //   button that failed to draw.
  const auto frame = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(frame->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{256, -16}));
}

TEST(OxygenWindowTest, FramesWindowsByTheirLook) {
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

TEST(OxygenWindowTest, ResizesAtEveryEdge) {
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
  const look::Palette palette = oxygenlook::oxygen_palette(dark);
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

TEST(OxygenWindowTest, DrawsTheTitleBarOfTheTheme) {
  // What is tested: the frame of a window with and without the focus, light
  //   and dark, rendered: the title bar at its side and in its middle, its
  //   first row, the glow or shadow beside the window, and the content.
  // Success criteria: the measured colors and opacities; the glow is blue in
  //   the active window, the shadow black in the other one; the content is left
  //   untouched.
  // Why it matters: the light around it is what tells the active window;
  // drawing
  //   into the content would cover the application.
  struct Case {
    bool dark;
    bool focus;
    std::uint32_t first;
    std::uint32_t side;
    std::uint32_t middle;
  };
  for (const Case& check : {Case{.dark = false,
                                 .focus = true,
                                 .first = 0xFFFFFF,
                                 .side = 0xE1DEDD,
                                 .middle = 0xF8F7F7},
                            Case{.dark = false,
                                 .focus = false,
                                 .first = 0xFFFFFF,
                                 .side = 0xE3DEDB,
                                 .middle = 0xF8F6F6},
                            Case{.dark = true,
                                 .focus = true,
                                 .first = 0x534E4C,
                                 .side = 0x32302E,
                                 .middle = 0x484442},
                            Case{.dark = true,
                                 .focus = false,
                                 .first = 0x554E4B,
                                 .side = 0x342F2D,
                                 .middle = 0x49433F}}) {
    SCOPED_TRACE(testing::Message() << check.dark << check.focus);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(check.focus);
    frame->set_title("");
    const gfx::Rect bounds = frame->bounds();
    const test::Image image = drawn(*frame, check.dark);
    const auto at = [&](float x, float y) {
      return image.at(static_cast<std::int32_t>(x - bounds.x0),
                      static_cast<std::int32_t>(y - bounds.y0));
    };
    EXPECT_TRUE(is_near(at(150, -32), check.first));
    EXPECT_TRUE(is_near(at(3, -16), check.side));
    EXPECT_TRUE(is_near(at(150, -16), check.middle));
    // over white: what a black shadow leaves; the glow keeps its blue
    const test::Rgba8 beside = at(-2, 100);
    const test::Rgba8 below = at(150, 205);
    if (check.focus) {
      EXPECT_TRUE(is_near(beside, 0x9FDCF9, 4));
      EXPECT_GT(below.b, below.r + 50);
    } else {
      EXPECT_TRUE(is_near(beside, 0x8D8D8D, 4));
      EXPECT_EQ(below.b, below.r);
      EXPECT_LT(below.r, 0xD8);
    }
    EXPECT_EQ(at(150, 100), (test::Rgba8{255, 255, 255, 255}));
  }
}

TEST(OxygenWindowTest, MarksTheButtonUnderTheMouse) {
  // What is tested: the buttons at rest, under the mouse, pressed, and in a
  //   window without the focus, light: the middle of the cross, and the pixel
  //   above each button's surface.
  // Success criteria: the text's color at rest, paler without the focus; under
  //   the mouse the glow and symbol of close are red, the glow of the others is
  //   the measured blue.
  // Why it matters: the light around a button is what tells which one a click
  //   will hit.
  const auto frame = make_frame(WindowLook::titled);
  const gfx::Rect bounds = frame->bounds();
  const auto pixel = [&](Region button, float y) {
    const gfx::Point center = middle(frame->button_rect(button));
    return drawn(*frame, false)
        .at(static_cast<std::int32_t>(center.x - bounds.x0),
            static_cast<std::int32_t>(center.y + y - bounds.y0));
  };
  constexpr float above = -8;
  const Region close = Region::close_button;
  constexpr int smooth = 24;
  EXPECT_TRUE(is_near(pixel(close, 0), 0x221F1E, smooth));
  EXPECT_GT(pixel(close, above).r, 0x90);
  frame->set_hover(close);
  EXPECT_TRUE(is_near(pixel(close, 0), 0xBF0303, smooth));
  EXPECT_TRUE(is_near(pixel(close, above), 0xC41A1A, smooth));
  frame->set_pressed(close, true);
  EXPECT_TRUE(is_near(pixel(close, 0), 0xBF0303, smooth));
  frame->set_pressed(close, false);
  for (const Region button : {Region::minimize_button, Region::zoom_button}) {
    SCOPED_TRACE(static_cast<int>(button));
    frame->set_hover(button);
    EXPECT_TRUE(is_near(pixel(button, above), 0x78D8FE, smooth));
  }
  frame->set_hover(Region::none);
  frame->set_focus(false);
  EXPECT_TRUE(is_near(pixel(close, 0), 0x908C8B, smooth));
}

}  // namespace

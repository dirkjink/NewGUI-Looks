// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libukuilook/ukui_look.hpp>

#include <gtest/gtest.h>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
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
  auto frame = ukuilook::create_ukui_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("UKUI");
  return frame;
}

gfx::Point middle(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

TEST(UKUIWindowTest, PutsTheButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: minimize, maximize, close from the left, with their
  //   middles 83, 51 and 19 from the right edge and 19 below the top;
  //   the title bar is 38 high; every part answers to a click in its middle.
  // Why it matters: it is UKUI's order; users close windows without
  // looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(middle(frame->button_rect(Region::close_button)),
            (gfx::Point{281, -19}));
  EXPECT_EQ(middle(frame->button_rect(Region::zoom_button)),
            (gfx::Point{249, -19}));
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{217, -19}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -38, 300, 0}));
  EXPECT_EQ(frame->region_at({281, -19}), Region::close_button);
  EXPECT_EQ(frame->region_at({249, -19}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({217, -19}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -19}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(UKUIWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be maximized.
  // Success criteria: it has no such button, and minimize takes its place
  //   beside close.
  // Why it matters: UKUI leaves such a button out; a gap would look like a
  //   button that failed to draw.
  const auto frame = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(frame->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{249, -19}));
}

TEST(UKUIWindowTest, FramesWindowsByTheirLook) {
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

TEST(UKUIWindowTest, ResizesAtEveryEdge) {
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
  const look::Palette palette = ukuilook::ukui_palette(dark);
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

TEST(UKUIWindowTest, RoundsTheContentsLowerCorners) {
  // What is tested: content_shape() of a titled and of a bordered window.
  // Success criteria: the window's radius of 12 at the bottom of the titled
  //   one, square corners at its title bar and for the bordered one.
  // Why it matters: the content is cut to this shape; a square one would stick
  //   out of the window's round corners.
  const gfx::RRect titled = make_frame(WindowLook::titled)->content_shape();
  EXPECT_EQ(titled.rect, (gfx::Rect{0, 0, 300, 200}));
  EXPECT_EQ(titled.radii.tl, 0);
  EXPECT_EQ(titled.radii.bl, 12);
  EXPECT_EQ(titled.radii.br, 12);
  EXPECT_EQ(make_frame(WindowLook::bordered)->content_shape().radii.br, 0);
}

TEST(UKUIWindowTest, DrawsTheTitleBarOfTheTheme) {
  // What is tested: the frame of a window with and without the focus, light
  //   and dark, rendered: the title bar, the line around the window, the shadow
  //   beside, above and below it, and the content.
  // Success criteria: the colors and opacities measured in the theme, the
  //   shadow weaker without the focus; the content is left untouched.
  // Why it matters: line and shadow set windows of the same color apart;
  //   drawing into the content would cover the application.
  struct Case {
    bool dark;
    bool focus;
    std::uint8_t bar;
    // of the shadow, four pixels from the edge and six below it
    float beside;
    float below;
    float above;
  };
  for (const Case& check : {Case{.dark = false,
                                 .focus = true,
                                 .bar = 0xFF,
                                 .beside = 0.125F,
                                 .below = 0.259F,
                                 .above = 0.016F},
                            Case{.dark = false,
                                 .focus = false,
                                 .bar = 0xFA,
                                 .beside = 0.075F,
                                 .below = 0.165F,
                                 .above = 0.008F},
                            Case{.dark = true,
                                 .focus = true,
                                 .bar = 0x1E,
                                 .beside = 0.188F,
                                 .below = 0.290F,
                                 .above = 0.082F},
                            Case{.dark = true,
                                 .focus = false,
                                 .bar = 0x22,
                                 .beside = 0.137F,
                                 .below = 0.184F,
                                 .above = 0.051F}}) {
    SCOPED_TRACE(testing::Message() << check.dark << check.focus);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(check.focus);
    const gfx::Rect bounds = frame->bounds();
    const test::Image image = drawn(*frame, check.dark);
    const auto at = [&](float x, float y) {
      return image.at(static_cast<std::int32_t>(x - bounds.x0),
                      static_cast<std::int32_t>(y - bounds.y0));
    };
    EXPECT_LE(std::abs(at(100, -38).r - check.bar), 1);
    EXPECT_LE(std::abs(at(100, -1).r - check.bar), 1);
    // over white
    const auto opacity = [&at](float x, float y) {
      return 1 - (static_cast<float>(at(x, y).r) / 255);
    };
    EXPECT_NEAR(opacity(-4, 100), check.beside, 0.02F);
    EXPECT_NEAR(opacity(150, 206), check.below, 0.02F);
    EXPECT_NEAR(opacity(150, -42), check.above, 0.02F);
    // the line lies over the shadow, white in the dark variant
    EXPECT_EQ(opacity(-1, 100) > opacity(-2, 100), !check.dark);
    EXPECT_EQ(at(150, 100), (test::Rgba8{255, 255, 255, 255}));
  }
}

TEST(UKUIWindowTest, MarksTheButtonUnderTheMouse) {
  // What is tested: the buttons at rest, under the mouse, pressed, and in a
  //   window without the focus, light and dark: a pixel of the symbol and one
  //   of the surface beside it.
  // Success criteria: the measured colors; the surface shows under the mouse
  //   and stronger pressed, red for close, whose symbol is white then; maximize
  //   is an outline, which is empty in its middle.
  // Why it matters: the surface is what tells which button a click will hit.
  struct Case {
    bool dark;
    std::uint32_t bar;
    std::uint32_t rest;
    std::uint32_t surface;
    std::uint32_t pressed;
    std::uint32_t inactive;
  };
  const auto is_near = [](const test::Rgba8& pixel, std::uint32_t color) {
    return std::abs(pixel.r - static_cast<int>(color >> 16U)) <= 2 &&
           std::abs(pixel.b - static_cast<int>(color & 0xFFU)) <= 2;
  };
  for (const Case& check : {Case{.dark = false,
                                 .bar = 0xFFFFFF,
                                 .rest = 0x262626,
                                 .surface = 0xD9D9D9,
                                 .pressed = 0xCCCCCC,
                                 .inactive = 0xA3A3A3},
                            Case{.dark = true,
                                 .bar = 0x1E1E1E,
                                 .rest = 0xE9E9E9,
                                 .surface = 0x404040,
                                 .pressed = 0x4B4B4B,
                                 .inactive = 0x646464}}) {
    for (const Region button : {Region::minimize_button, Region::zoom_button}) {
      SCOPED_TRACE(testing::Message()
                   << check.dark << static_cast<int>(button));
      const auto frame = make_frame(WindowLook::titled);
      const gfx::Rect bounds = frame->bounds();
      const gfx::Point center = middle(frame->button_rect(button));
      const auto at = [&](float x, float y) {
        return drawn(*frame, check.dark)
            .at(static_cast<std::int32_t>(center.x + x - bounds.x0),
                static_cast<std::int32_t>(center.y + y - bounds.y0));
      };
      // the line of minimize, the upper one of maximize
      const float line = button == Region::zoom_button ? -6 : -1;
      EXPECT_TRUE(is_near(at(0, line), check.rest));
      EXPECT_TRUE(is_near(at(0, -3), check.bar));
      EXPECT_TRUE(is_near(at(11, 11), check.bar));
      frame->set_hover(button);
      EXPECT_TRUE(is_near(at(0, line), check.rest));
      EXPECT_TRUE(is_near(at(11, 11), check.surface));
      frame->set_pressed(button, true);
      EXPECT_TRUE(is_near(at(0, line), check.rest));
      EXPECT_TRUE(is_near(at(11, 11), check.pressed));
      frame->set_pressed(button, false);
      frame->set_hover(Region::none);
      frame->set_focus(false);
      EXPECT_TRUE(is_near(at(0, line), check.inactive));
    }

    const auto frame = make_frame(WindowLook::titled);
    const gfx::Rect bounds = frame->bounds();
    const gfx::Point center = middle(frame->button_rect(Region::close_button));
    frame->set_hover(Region::close_button);
    const test::Image image = drawn(*frame, check.dark);
    const auto x = static_cast<std::int32_t>(center.x - bounds.x0);
    const auto y = static_cast<std::int32_t>(center.y - bounds.y0);
    EXPECT_TRUE(is_near(image.at(x + 11, y + 11), 0xE93C3C));
    EXPECT_GT(image.at(x, y).b, 0xA0);
  }
}

}  // namespace

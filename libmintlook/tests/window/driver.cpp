// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmintlook/mint_look.hpp>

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

namespace {

using namespace ngui;
using Region = look::WindowDecorator::Region;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {}) {
  auto frame = mintlook::create_mint_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Mint");
  return frame;
}

gfx::Point middle(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

TEST(MintWindowTest, PutsTheButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: minimize, maximize, close from the left, with their
  //   middles 73, 45 and 17 from the right edge and 16 below the top; the
  //   title bar is 32 high; every part answers to a click in its middle.
  // Why it matters: it is Cinnamon's order; users close windows without
  // looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(middle(frame->button_rect(Region::close_button)),
            (gfx::Point{283, -16}));
  EXPECT_EQ(middle(frame->button_rect(Region::zoom_button)),
            (gfx::Point{255, -16}));
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{227, -16}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -32, 300, 0}));
  EXPECT_EQ(frame->region_at({283, -16}), Region::close_button);
  EXPECT_EQ(frame->region_at({255, -16}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({227, -16}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -16}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(MintWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be maximized.
  // Success criteria: it has no such button, and minimize takes its place
  //   beside close.
  // Why it matters: Cinnamon leaves such a button out; a gap would look like a
  //   button that failed to draw.
  const auto frame = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(frame->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{255, -16}));
}

TEST(MintWindowTest, FramesWindowsByTheirLook) {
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

TEST(MintWindowTest, ResizesAtEveryEdge) {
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

TEST(MintWindowTest, DrawsTheTitleBarOfTheTheme) {
  // What is tested: the frame of a window with and without the focus, light
  //   and dark, rendered: a pixel of the title bar and of its first row, of the
  //   line beside, above and below the window, of the shadow next to it, and of
  //   the content.
  // Success criteria: the colors and opacities measured in the theme; the
  //   content is left untouched.
  // Why it matters: line and shadow set windows of the same gray apart;
  //   drawing into the content would cover the application.
  struct Case {
    bool dark;
    bool focus;
    std::uint8_t bar;
    std::uint8_t top;
    float beside;
    float above;
    float below;
    float shadow;
  };
  for (const Case& check : {Case{.dark = false,
                                 .focus = true,
                                 .bar = 0xE8,
                                 .top = 0xEE,
                                 .beside = 0.412F,
                                 .above = 0.369F,
                                 .below = 0.459F,
                                 .shadow = 0.22F},
                            Case{.dark = false,
                                 .focus = false,
                                 .bar = 0xE8,
                                 .top = 0xEE,
                                 .beside = 0.32F,
                                 .above = 0.302F,
                                 .below = 0.341F,
                                 .shadow = 0.106F},
                            Case{.dark = true,
                                 .focus = true,
                                 .bar = 0x2B,
                                 .top = 0x37,
                                 .beside = 0.808F,
                                 .above = 0.796F,
                                 .below = 0.824F,
                                 .shadow = 0.22F},
                            Case{.dark = true,
                                 .focus = false,
                                 .bar = 0x2B,
                                 .top = 0x37,
                                 .beside = 0.78F,
                                 .above = 0.773F,
                                 .below = 0.784F,
                                 .shadow = 0.106F}}) {
    SCOPED_TRACE(testing::Message() << check.dark << check.focus);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(check.focus);
    const gfx::Rect bounds = frame->bounds();
    gfx::Canvas canvas(bounds);
    const gfx::extension::Caps caps;
    const look::Palette palette = mintlook::mint_palette(check.dark);
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text::TextSystem::get_default(),
                              .scale = 1};
    frame->draw(context);
    gfx::SkiaBackend backend;
    const auto image = test::render_to_image(backend, *canvas.finish());
    ASSERT_TRUE(image.has_value());
    const auto at = [&](float x, float y) {
      return image->at(static_cast<std::int32_t>(x - bounds.x0),
                       static_cast<std::int32_t>(y - bounds.y0));
    };
    EXPECT_LE(std::abs(at(30, -20).r - check.bar), 1);
    EXPECT_LE(std::abs(at(30, -32).r - check.top), 1);
    const auto opacity = [&at](float x, float y) {
      return 1 - (static_cast<float>(at(x, y).r) / 255);
    };
    EXPECT_NEAR(opacity(-1, 100), check.beside, 0.03F);
    EXPECT_NEAR(opacity(150, -33), check.above, 0.03F);
    EXPECT_NEAR(opacity(150, 200), check.below, 0.03F);
    EXPECT_NEAR(opacity(-2, 100), check.shadow, 0.03F);
    EXPECT_EQ(at(150, 100), (test::Rgba8{255, 255, 255, 255}));
  }
}

TEST(MintWindowTest, MarksTheButtonUnderTheMouse) {
  // What is tested: the disk of the buttons at rest, under the mouse and
  //   pressed, light and dark, beside their symbols.
  // Success criteria: the measured colors; close has a disk in the accent also
  //   at rest, the others show the title bar then.
  // Why it matters: the disk is what tells which button a click will hit.
  struct Case {
    Region button;
    bool dark;
    std::uint32_t rest;
    std::uint32_t hover;
    std::uint32_t pressed;
  };
  constexpr Region minimize = Region::minimize_button;
  constexpr Region close = Region::close_button;
  for (const Case& check : {Case{.button = minimize,
                                 .dark = false,
                                 .rest = 0xE8E8E8,
                                 .hover = 0xFDFDFD,
                                 .pressed = 0x909090},
                            Case{.button = minimize,
                                 .dark = true,
                                 .rest = 0x2B2B2B,
                                 .hover = 0x4C4C4C,
                                 .pressed = 0x949494},
                            Case{.button = close,
                                 .dark = false,
                                 .rest = 0x1F9EDE,
                                 .hover = 0x34A8E3,
                                 .pressed = 0x1C8EC8},
                            Case{.button = close,
                                 .dark = true,
                                 .rest = 0x1F9EDE,
                                 .hover = 0x34A8E3,
                                 .pressed = 0x1C8EC8}}) {
    SCOPED_TRACE(testing::Message()
                 << static_cast<int>(check.button) << check.dark);
    const auto frame = make_frame(WindowLook::titled);
    const gfx::Rect bounds = frame->bounds();
    const gfx::Point center = middle(frame->button_rect(check.button));
    const auto beside_symbol = [&] {
      gfx::Canvas canvas(bounds);
      const gfx::extension::Caps caps;
      const look::Palette palette = mintlook::mint_palette(check.dark);
      look::DrawContext context{.canvas = canvas,
                                .caps = caps,
                                .palette = palette,
                                .text = text::TextSystem::get_default(),
                                .scale = 1};
      frame->draw(context);
      gfx::SkiaBackend backend;
      const auto image = test::render_to_image(backend, *canvas.finish());
      return image.has_value()
                 ? image->at(
                       static_cast<std::int32_t>(center.x - 7 - bounds.x0),
                       static_cast<std::int32_t>(center.y - bounds.y0))
                 : test::Rgba8{};
    };
    const auto expect = [](const test::Rgba8& pixel, std::uint32_t color) {
      EXPECT_LE(std::abs(pixel.r - static_cast<int>(color >> 16U)), 2);
      EXPECT_LE(std::abs(pixel.b - static_cast<int>(color & 0xFFU)), 2);
    };
    expect(beside_symbol(), check.rest);
    frame->set_hover(check.button);
    expect(beside_symbol(), check.hover);
    frame->set_pressed(check.button, true);
    expect(beside_symbol(), check.pressed);
  }
}

}  // namespace

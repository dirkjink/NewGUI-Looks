// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libyarulook/yaru_look.hpp>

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
  auto frame = yarulook::create_yaru_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Yaru");
  return frame;
}

gfx::Point middle(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

TEST(YaruWindowTest, PutsTheButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: minimize, maximize, close from the left, with their
  //   middles 86, 52 and 18 from the right edge and 18 below the top; the
  //   title bar is 37 high; every part answers to a click in its middle.
  // Why it matters: it is Ubuntu's order (button-layout
  //   ":minimize,maximize,close"); users close windows without looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(middle(frame->button_rect(Region::close_button)),
            (gfx::Point{282, -19}));
  EXPECT_EQ(middle(frame->button_rect(Region::zoom_button)),
            (gfx::Point{248, -19}));
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{214, -19}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{-1, -38, 301, 0}));
  EXPECT_EQ(frame->region_at({282, -19}), Region::close_button);
  EXPECT_EQ(frame->region_at({248, -19}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({214, -19}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -19}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(YaruWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be maximized.
  // Success criteria: it has no such button, and minimize takes its place
  //   beside close.
  // Why it matters: GNOME leaves such a button out; a gap would look like a
  //   button that failed to draw.
  const auto frame = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(frame->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{248, -19}));
}

TEST(YaruWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the outline but no title bar and
  //   no buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(YaruWindowTest, ResizesAtEveryEdge) {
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

TEST(YaruWindowTest, DrawsTheTitleBarOfTheTheme) {
  // What is tested: the frame of a window with and without the focus, light
  //   and dark, rendered: a pixel of the title bar, of its line, and of the
  //   content.
  // Success criteria: the title bar and line colors measured in the theme; the
  //   content is left untouched.
  // Why it matters: the title bar's color is how one tells the active window;
  //   drawing into the content would cover the application.
  struct Case {
    bool dark;
    bool focus;
    std::uint8_t bar;
    std::uint8_t line;
  };
  for (const Case& check :
       {Case{.dark = false, .focus = true, .bar = 0xEB, .line = 0xBD},
        Case{.dark = false, .focus = false, .bar = 0xFA, .line = 0xD5},
        Case{.dark = true, .focus = true, .bar = 0x22, .line = 0x00},
        Case{.dark = true, .focus = false, .bar = 0x2C, .line = 0x18}}) {
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(check.focus);
    const gfx::Rect bounds = frame->bounds();
    gfx::Canvas canvas(bounds);
    const gfx::extension::Caps caps;
    const look::Palette palette = yarulook::yaru_palette(check.dark);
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
    EXPECT_LE(std::abs(at(30, -30).r - check.bar), 1);
    EXPECT_LE(std::abs(at(30, -1).r - check.line), 1);
    EXPECT_EQ(at(150, 100), (test::Rgba8{255, 255, 255, 255}));
  }
}

TEST(YaruWindowTest, ThrowsItsShadowWithoutAGap) {
  // What is tested: the rows below a window, from its outline outward, with and
  //   without the focus, over white, against the column beside it.
  // Success criteria: the outline is at least as dark below as at the side,
  //   since the shadow lies under it and lower than the window; beyond it the
  //   shadow only fades.
  // Why it matters: the outline is translucent; without the shadow under it a
  //   pale row would lie between the window and its shadow.
  for (const bool focus : {true, false}) {
    SCOPED_TRACE(focus);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(focus);
    const gfx::Rect bounds = frame->bounds();
    gfx::Canvas canvas(bounds);
    const gfx::extension::Caps caps;
    const look::Palette palette = yarulook::yaru_palette(false);
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text::TextSystem::get_default(),
                              .scale = 1};
    frame->draw(context);
    gfx::SkiaBackend backend;
    const auto image = test::render_to_image(backend, *canvas.finish());
    if (!image.has_value()) {
      FAIL() << image.error().message;
    }
    const auto gray = [&](float x, float y) {
      return int{image
                     ->at(static_cast<std::int32_t>(x - bounds.x0),
                          static_cast<std::int32_t>(y - bounds.y0))
                     .g};
    };
    EXPECT_LE(gray(150, 200), gray(-1, 100));
    for (float y = 201; y + 1 < bounds.y1; y++) {
      EXPECT_LE(gray(150, y), gray(150, y + 1)) << y;
    }
  }
}

}  // namespace

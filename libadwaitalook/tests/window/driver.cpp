// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libadwaitalook/adwaita_look.hpp>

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

namespace {

using namespace ngui;
using Region = look::WindowDecorator::Region;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {}) {
  auto frame = adwaitalook::create_adwaita_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("Adwaita");
  return frame;
}

gfx::Point middle(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

TEST(AdwaitaWindowTest, PutsTheButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: minimize, maximize, close from the left, with their
  //   middles 97, 60 and 23 from the right edge and 23 below the top; the
  //   title bar is 47 high; every part answers to a click in its middle.
  // Why it matters: it is the order of a GNOME with all three buttons
  //   (button-layout ":minimize,maximize,close"); users close windows without
  //   looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(middle(frame->button_rect(Region::close_button)),
            (gfx::Point{277, -24}));
  EXPECT_EQ(middle(frame->button_rect(Region::zoom_button)),
            (gfx::Point{240, -24}));
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{203, -24}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{-1, -48, 301, 0}));
  EXPECT_EQ(frame->region_at({277, -24}), Region::close_button);
  EXPECT_EQ(frame->region_at({240, -24}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({203, -24}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -24}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(AdwaitaWindowTest, ClosesTheGapOfAMissingButton) {
  // What is tested: a window that cannot be maximized.
  // Success criteria: it has no such button, and minimize takes its place
  //   beside close.
  // Why it matters: GNOME leaves such a button out; a gap would look like a
  //   button that failed to draw.
  const auto frame = make_frame(WindowLook::titled, WindowFlag::not_zoomable);
  EXPECT_TRUE(frame->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(middle(frame->button_rect(Region::minimize_button)),
            (gfx::Point{240, -24}));
}

TEST(AdwaitaWindowTest, FramesWindowsByTheirLook) {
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

TEST(AdwaitaWindowTest, ResizesAtEveryEdge) {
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

TEST(AdwaitaWindowTest, DrawsTheTitleBarOfTheTheme) {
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
       {Case{.dark = false, .focus = true, .bar = 0xFF, .line = 0xDF},
        Case{.dark = false, .focus = false, .bar = 0xFA, .line = 0xDF},
        Case{.dark = true, .focus = true, .bar = 0x2E, .line = 0x18},
        Case{.dark = true, .focus = false, .bar = 0x22, .line = 0x18}}) {
    const auto frame = make_frame(WindowLook::titled);
    frame->set_focus(check.focus);
    const gfx::Rect bounds = frame->bounds();
    gfx::Canvas canvas(bounds);
    const gfx::extension::Caps caps;
    const look::Palette palette = adwaitalook::adwaita_palette(check.dark);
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

TEST(AdwaitaWindowTest, RoundsTheBottomCorners) {
  // What is tested: the frame of a titled window with a black content that is
  //   cut to content_shape(), as NewGUI does: a content 300 wide, one narrower
  //   than the title bar's buttons, and one lower than the corners; and the
  //   shape of a window without a title bar.
  // Success criteria: the shape's bottom corners have the radius 15, or what
  //   fits; the outermost pixel of each bottom corner shows neither content
  //   nor the window's color, but the shadow; the middle of the bottom edge
  //   shows the content. Without a title bar the content is not cut.
  // Why it matters: the theme's windows are round at every corner; content
  //   left standing in one would stick out over the outline.
  struct Case {
    gfx::Size size;
    float width;
    float radius;
  };
  for (const Case& check :
       {Case{.size = {300, 200}, .width = 300, .radius = 15},
        Case{.size = {60, 200}, .width = 120, .radius = 15},
        Case{.size = {300, 6}, .width = 300, .radius = 6}}) {
    SCOPED_TRACE(check.size.w);
    const auto frame = make_frame(WindowLook::titled);
    frame->set_content_size(check.size);
    const gfx::RRect shape = frame->content_shape();
    EXPECT_EQ(shape.rect, (gfx::Rect{0, 0, check.width, check.size.h}));
    EXPECT_EQ(shape.radii.bl, check.radius);
    EXPECT_EQ(shape.radii.br, check.radius);
    EXPECT_EQ(shape.radii.tl, 0);

    const gfx::Rect bounds = frame->bounds();
    gfx::Canvas canvas(bounds);
    const gfx::extension::Caps caps;
    const look::Palette palette = adwaitalook::adwaita_palette(false);
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text::TextSystem::get_default(),
                              .scale = 1};
    frame->draw(context);
    canvas.save();
    canvas.clip_rrect(shape);
    canvas.fill_rect({0, 0, check.size.w, check.size.h},
                     {.color = {0, 0, 0, 1}});
    canvas.restore();
    gfx::SkiaBackend backend;
    const auto image = test::render_to_image(backend, *canvas.finish());
    ASSERT_TRUE(image.has_value());
    const auto at = [&](float x, float y) {
      return image->at(static_cast<std::int32_t>(x - bounds.x0),
                       static_cast<std::int32_t>(y - bounds.y0));
    };
    const float bottom = check.size.h - 1;
    for (const float x : {0.0F, check.width - 1}) {
      const test::Rgba8 corner = at(x, bottom);
      EXPECT_GT(corner.r, 180) << x;
      EXPECT_LT(corner.r, 245) << x;
    }
    EXPECT_EQ(at(check.size.w / 2, bottom), (test::Rgba8{0, 0, 0, 255}));
  }
  EXPECT_TRUE(
      make_frame(WindowLook::bordered)->content_shape().rect.is_empty());
}

}  // namespace

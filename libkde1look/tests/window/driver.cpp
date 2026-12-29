// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde1look/kde1_look.hpp>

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
#include <string>
#include <utility>

namespace {

using namespace ngui;
using Region = look::WindowDecorator::Region;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {}) {
  auto frame = kde1look::create_kde1_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size({300, 200});
  frame->set_focus(true);
  frame->set_title("KDE 1");
  return frame;
}

TEST(Kde1WindowTest, PutsTheButtonsRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at(); the same of one
  //   that cannot be closed.
  // Success criteria: the measured places: minimize, maximize and, after a gap
  //   of 2, close at the right, 20 x 20 each, 3 below the window's edge, in a
  //   frame of 4; without the last one the others move up.
  // Why it matters: users find the buttons without looking.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -21, 300, 0}));
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-4, -24, 304, 204}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{280, -21, 300, -1}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{258, -21, 278, -1}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{238, -21, 258, -1}));
  EXPECT_EQ(frame->region_at({290, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({272, -10}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({248, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);

  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{280, -21, 300, -1}));
}

TEST(Kde1WindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar and without a border.
  // Success criteria: a bordered window has the frame but no title bar and no
  //   buttons; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-4, -4, 304, 204}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(Kde1WindowTest, ResizesByItsFrame) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: every point of the frame resizes, by the corner within 20
  //   of it; the areas lie in the footprint's bounds and in none of the
  //   buttons, the title or the content; none for a fixed window.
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
  EXPECT_EQ(region_at({-3, -22}), Region::left_top_corner);
  EXPECT_EQ(region_at({15, -22}), Region::left_top_corner);
  EXPECT_EQ(region_at({-3, -6}), Region::left_top_corner);
  EXPECT_EQ(region_at({150, -22}), Region::top_border);
  EXPECT_EQ(region_at({290, -22}), Region::right_top_corner);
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
  const gfx::extension::Caps caps;
  const look::Palette palette = kde1look::kde1_palette(false);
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

bool is_near(const test::Rgba8& pixel, std::uint32_t color) {
  constexpr int tolerance = 2;
  const auto channel = [color](unsigned shift) {
    return static_cast<int>((color >> shift) & 0xFFU);
  };
  return std::abs(pixel.r - channel(16)) <= tolerance &&
         std::abs(pixel.g - channel(8)) <= tolerance &&
         std::abs(pixel.b - channel(0)) <= tolerance;
}

// The pixels of \a area, counted from the content of \a frame, by the names of
// their colors; '?' for any other color.
std::string pattern(const test::Image& image,
                    const look::WindowDecorator& frame, const gfx::Rect& area) {
  constexpr std::array<std::pair<char, std::uint32_t>, 6> names{
      {{'.', 0xC0C0C0},
       {'W', 0xFFFFFF},
       {'m', 0xDCDCDC},
       {'d', 0x606060},
       {'#', 0x000000},
       {'s', 0x707070}}};
  const gfx::Rect bounds = frame.bounds();
  std::string rows;
  for (auto y = static_cast<std::int32_t>(area.y0 - bounds.y0);
       y < static_cast<std::int32_t>(area.y1 - bounds.y0); y++) {
    for (auto x = static_cast<std::int32_t>(area.x0 - bounds.x0);
         x < static_cast<std::int32_t>(area.x1 - bounds.x0); x++) {
      const test::Rgba8 found = image.at(x, y);
      const auto* const name = std::ranges::find_if(
          names,
          [&found](const auto& each) { return is_near(found, each.second); });
      rows += name == names.end() ? '?' : name->first;
    }
    rows += '\n';
  }
  return rows;
}

// The pixel of \a image, which shows \a frame, at \a x and \a y of the window.
test::Rgba8 pixel_at(const test::Image& image,
                     const look::WindowDecorator& frame, float x, float y) {
  const gfx::Rect bounds = frame.bounds();
  return image.at(static_cast<std::int32_t>(x - bounds.x0),
                  static_cast<std::int32_t>(y - bounds.y0));
}

TEST(Kde1WindowTest, DrawsTheFrameOfKde) {
  // What is tested: the corners of the frame of a window with the focus and of
  //   one of fixed size, rendered, with the three buttons.
  // Success criteria: the pixels of the original: a raised edge, embossed signs
  //   without an edge of their own, a marked corner from which one resizes, not
  //   there in a window of fixed size; the content is left untouched.
  // Why it matters: the marked corner says that a window can be resized;
  //   drawing into the content would cover the application.
  const auto frame = make_frame(WindowLook::titled);
  const test::Image image = drawn(*frame);
  EXPECT_EQ(pattern(image, *frame, {-4, -24, 1, -20}),
            "mmmmm\n"
            "mWWWW\n"
            "mW...\n"
            "mW...\n");
  EXPECT_EQ(
      pattern(image, *frame, {240, -24, 304, 0}),
      "mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm#\n"
      "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWd#\n"
      "..............................................................d#\n"
      "..............................................................d#\n"
      "..............................................................d#\n"
      "..............................................................d#\n"
      "..............................................................d#\n"
      "......................WWWWWWWWWWW...........Ws........Ws......d#\n"
      "......................Wssssssssss...........Wss......Wss......d#\n"
      "......................Ws.......Ws............Wss....Wss.......d#\n"
      "......................Ws.......Ws.............Wss..Wss........d#\n"
      ".......WWW............Ws.......Ws..............WssWss.........d#\n"
      ".......W.s............Ws.......Ws...............Wsss..........d#\n"
      ".......Wss............Ws.......Ws...............Wsss..........d#\n"
      "......................Ws.......Ws..............WssWss.........d#\n"
      "......................Ws.......Ws.............Wss..Wss........d#\n"
      "......................WsWWWWWWWWs............Wss....Wss.......d#\n"
      "......................Wssssssssss...........Wss......Wss......d#\n"
      "............................................Ws........Ws......d#\n"
      "..............................................................d#\n"
      "..............................................................d#\n"
      "..............................................................d#\n"
      "..............................................................d#\n"
      "..............................................................d#\n");
  EXPECT_EQ(pattern(image, *frame, {300, 180, 304, 204}),
            "..d#\n"
            "..d#\n"
            "..d#\n"
            "..d#\n"
            "WWWW\n"
            "dddd\n"
            "..Wd\n"
            "..Wd\n"
            "..Wd\n"
            "..Wd\n"
            "..Wd\n"
            "..Wd\n"
            "..Wd\n"
            "..Wd\n"
            "..Wd\n"
            "..Wd\n"
            "..Wd\n"
            "..Wd\n"
            "..Wd\n"
            "..Wd\n"
            "..Wd\n"
            "..Wd\n"
            "WWWd\n"
            "dddd\n");
  EXPECT_EQ(pattern(image, *frame, {276, 200, 304, 204}),
            "........Wd................Wd\n"
            "........Wd................Wd\n"
            "ddddddddWdWWWWWWWWWWWWWWWWWd\n"
            "########Wddddddddddddddddddd\n");
  EXPECT_EQ(pattern(image, *frame, {150, 100, 153, 101}), "WWW\n");

  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_EQ(pattern(drawn(*fixed), *fixed, {276, 200, 304, 204}),
            "..........................d#\n"
            "..........................d#\n"
            "ddddddddddddddddddddddddddd#\n"
            "############################\n");
}

TEST(Kde1WindowTest, SinksTheTitleOfTheActiveWindow) {
  // What is tested: the title bar with and without the focus.
  // Success criteria: a sunken box from 2 beside the frame to 2 before the
  //   buttons, 18 high, whose color goes from the navy to black; none without
  //   the focus.
  // Why it matters: it is what tells the active window.
  const auto frame = make_frame(WindowLook::titled);
  frame->set_title("");
  const test::Image active = drawn(*frame);
  EXPECT_TRUE(is_near(pixel_at(active, *frame, 1, -10), 0xC0C0C0));
  EXPECT_TRUE(is_near(pixel_at(active, *frame, 2, -10), 0x606060));
  EXPECT_TRUE(is_near(pixel_at(active, *frame, 3, -10), 0x000080));
  EXPECT_TRUE(is_near(pixel_at(active, *frame, 119, -10), 0x000040));
  EXPECT_TRUE(is_near(pixel_at(active, *frame, 234, -10), 0x000000));
  EXPECT_TRUE(is_near(pixel_at(active, *frame, 235, -10), 0xFFFFFF));
  EXPECT_TRUE(is_near(pixel_at(active, *frame, 236, -10), 0xC0C0C0));
  EXPECT_TRUE(is_near(pixel_at(active, *frame, 100, -21), 0xC0C0C0));
  EXPECT_TRUE(is_near(pixel_at(active, *frame, 100, -20), 0x606060));
  EXPECT_TRUE(is_near(pixel_at(active, *frame, 100, -3), 0xFFFFFF));
  EXPECT_TRUE(is_near(pixel_at(active, *frame, 100, -2), 0xC0C0C0));

  frame->set_focus(false);
  const test::Image inactive = drawn(*frame);
  for (const float x : {2.0F, 3.0F, 119.0F, 235.0F}) {
    EXPECT_TRUE(is_near(pixel_at(inactive, *frame, x, -10), 0xC0C0C0)) << x;
  }
}

TEST(Kde1WindowTest, RaisesTheButtonUnderTheMouse) {
  // What is tested: the button that closes under the mouse, and the one that
  //   maximizes while it is pressed.
  // Success criteria: the pixels of the original: a raised edge under the
  //   mouse; a sunken one with the sign a pixel to the lower right when
  //   pressed.
  // Why it matters: the edge is the only answer to the mouse and to the click.
  const auto frame = make_frame(WindowLook::titled);
  frame->set_hover(Region::close_button);
  EXPECT_EQ(pattern(drawn(*frame), *frame, {280, -21, 300, -1}),
            "WWWWWWWWWWWWWWWWWWW#\n"
            "Wmmmmmmmmmmmmmmmmmd#\n"
            "Wm................d#\n"
            "Wm................d#\n"
            "Wm..Ws........Ws..d#\n"
            "Wm..Wss......Wss..d#\n"
            "Wm...Wss....Wss...d#\n"
            "Wm....Wss..Wss....d#\n"
            "Wm.....WssWss.....d#\n"
            "Wm......Wsss......d#\n"
            "Wm......Wsss......d#\n"
            "Wm.....WssWss.....d#\n"
            "Wm....Wss..Wss....d#\n"
            "Wm...Wss....Wss...d#\n"
            "Wm..Wss......Wss..d#\n"
            "Wm..Ws........Ws..d#\n"
            "Wm................d#\n"
            "Wm................d#\n"
            "Wdddddddddddddddddd#\n"
            "####################\n");

  frame->set_hover(Region::none);
  frame->set_pressed(Region::zoom_button, true);
  EXPECT_EQ(pattern(drawn(*frame), *frame, {258, -21, 278, -1}),
            "###################W\n"
            "#ddddddddddddddddd.W\n"
            "#d.................W\n"
            "#d.................W\n"
            "#d.................W\n"
            "#d...WWWWWWWWWWW...W\n"
            "#d...Wssssssssss...W\n"
            "#d...Ws.......Ws...W\n"
            "#d...Ws.......Ws...W\n"
            "#d...Ws.......Ws...W\n"
            "#d...Ws.......Ws...W\n"
            "#d...Ws.......Ws...W\n"
            "#d...Ws.......Ws...W\n"
            "#d...Ws.......Ws...W\n"
            "#d...WsWWWWWWWWs...W\n"
            "#d...Wssssssssss...W\n"
            "#d.................W\n"
            "#d.................W\n"
            "#..................W\n"
            "WWWWWWWWWWWWWWWWWWWW\n");
}

}  // namespace

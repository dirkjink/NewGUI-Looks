// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsawfishlook/sawfish_look.hpp>

#include <gtest/gtest.h>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/display_list.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/gfx/skia_backend.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/test/image.hpp>
#include <libngui/test/render.hpp>
#include <libngui/text/text_system.hpp>
#include <libngui/window_defs.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

using namespace ngui;
using Region = look::WindowDecorator::Region;

std::unique_ptr<look::WindowDecorator> make_frame(WindowLook window_look,
                                                  WindowFlags flags = {},
                                                  gfx::Size size = {300, 200}) {
  auto frame = sawfishlook::create_sawfish_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size(size);
  frame->set_focus(true);
  frame->set_title("Sawfish");
  return frame;
}

TEST(SawfishWindowTest, HasThreeButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: minimize, maximize and close, 17 x 16, side
  //   by side and a pixel from the edge; the frame is 6 wide, 19 above.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-6, -19, 306, 206}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -17, 300, 0}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{248, -17, 265, -1}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{265, -17, 282, -1}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{282, -17, 299, -1}));
  EXPECT_EQ(frame->region_at({256, -9}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({273, -9}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({290, -9}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -9}), Region::title_bar);
  EXPECT_EQ(frame->region_at({100, 10}), Region::none);
}

TEST(SawfishWindowTest, LeavesOutAMissingButton) {
  // What is tested: a window that cannot be closed, one that cannot be
  //   minimized, and one that cannot be resized.
  // Success criteria: it has no such button, one that cannot be resized none
  //   that maximizes, and those at its left move up.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::zoom_button),
            (gfx::Rect{282, -17, 299, -1}));
  EXPECT_EQ(open->region_at({256, -9}), Region::title_bar);
  const auto shown =
      make_frame(WindowLook::titled, WindowFlag::not_minimizable);
  EXPECT_TRUE(shown->button_rect(Region::minimize_button).is_empty());
  EXPECT_EQ(shown->button_rect(Region::zoom_button),
            (gfx::Rect{265, -17, 282, -1}));
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::minimize_button),
            (gfx::Rect{265, -17, 282, -1}));
}

TEST(SawfishWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar, without a border, and one that
  //   cannot be resized.
  // Success criteria: a bordered window has the same edge on all four sides
  //   but no title bar and no buttons; a window that cannot be resized has the
  //   frame of the others, as measured; one without border has none at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-6, -6, 306, 206}));
  EXPECT_EQ(make_frame(WindowLook::titled, WindowFlag::not_resizable)->bounds(),
            (gfx::Rect{-6, -19, 306, 206}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(SawfishWindowTest, ResizesByItsEdges) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: the edges at the sides and below resize, the ends of 19
  //   pixels of that below in both directions; the areas lie in the frame's
  //   bounds and in none of the buttons or the content; none for a fixed
  //   window.
  // Why it matters: an area over the close button would resize instead of
  //   close, one over the content would take the application's clicks.
  for (const gfx::Size size : {gfx::Size{300, 200}, gfx::Size{4, 3}}) {
    SCOPED_TRACE(size.w);
    const auto frame = make_frame(WindowLook::titled, {}, size);
    const gfx::Rect bounds = frame->bounds();
    EXPECT_TRUE(bounds.contains(frame->resize_rect()));
    for (const look::WindowDecorator::ResizeArea& area :
         frame->resize_areas()) {
      if (area.rect.is_empty()) {
        continue;
      }
      EXPECT_TRUE(bounds.contains(area.rect));
      EXPECT_FALSE(area.rect.intersects({0, 0, size.w, size.h}));
      for (const Region button : {Region::close_button, Region::zoom_button,
                                  Region::minimize_button}) {
        EXPECT_FALSE(area.rect.intersects(frame->button_rect(button)));
      }
    }
  }
  const auto frame = make_frame(WindowLook::titled);
  const auto region_at = [&frame](gfx::Point where) {
    for (const look::WindowDecorator::ResizeArea& area :
         frame->resize_areas()) {
      if (area.rect.contains(where)) {
        return area.region;
      }
    }
    return Region::none;
  };
  EXPECT_EQ(region_at({-3, 100}), Region::left_border);
  EXPECT_EQ(region_at({303, 100}), Region::right_border);
  EXPECT_EQ(region_at({150, 203}), Region::bottom_border);
  EXPECT_EQ(region_at({-3, 203}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({12, 203}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({14, 203}), Region::bottom_border);
  EXPECT_EQ(region_at({286, 203}), Region::bottom_border);
  EXPECT_EQ(region_at({288, 203}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({150, -18}), Region::none);
  EXPECT_TRUE(frame->resize_rect().contains({303, 203}));
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
}

// What the frame must leave as it was
constexpr std::uint32_t outside = 0x404040;

// A pixel of the original's frame around a window of 300 x 150, counted from
// the content.
struct Place {
  std::int32_t x = 0;
  std::int32_t y = 0;
  std::uint32_t color = 0;
};

// With the focus and without it, as measured
const std::vector<Place> active_places{{.x = 8, .y = -19, .color = 0x4D4D4D},
                                       {.x = 8, .y = -18, .color = 0x333333},
                                       {.x = 8, .y = -17, .color = 0x93ACD4},
                                       {.x = 8, .y = -16, .color = 0x6382C6},
                                       {.x = 8, .y = -15, .color = 0x6382C6},
                                       {.x = 8, .y = -14, .color = 0x6080C1},
                                       {.x = 8, .y = -13, .color = 0x5C7DBD},
                                       {.x = 8, .y = -12, .color = 0x587AB9},
                                       {.x = 8, .y = -11, .color = 0x5577B5},
                                       {.x = 8, .y = -10, .color = 0x5174B1},
                                       {.x = 8, .y = -9, .color = 0x4E71AD},
                                       {.x = 8, .y = -8, .color = 0x4A6FA9},
                                       {.x = 8, .y = -7, .color = 0x466CA5},
                                       {.x = 8, .y = -6, .color = 0x4369A1},
                                       {.x = 8, .y = -5, .color = 0x3F669D},
                                       {.x = 8, .y = -4, .color = 0x3B6399},
                                       {.x = 8, .y = -3, .color = 0x376094},
                                       {.x = 8, .y = -2, .color = 0x376094},
                                       {.x = 8, .y = -1, .color = 0x333333},
                                       {.x = 200, .y = -19, .color = 0x4D4D4D},
                                       {.x = 200, .y = -18, .color = 0x333333},
                                       {.x = 200, .y = -17, .color = 0xF4F4F4},
                                       {.x = 200, .y = -16, .color = 0xEAEAEA},
                                       {.x = 200, .y = -15, .color = 0xE7E7E7},
                                       {.x = 200, .y = -14, .color = 0xE3E3E3},
                                       {.x = 200, .y = -13, .color = 0xDDDDDD},
                                       {.x = 200, .y = -12, .color = 0xDADADA},
                                       {.x = 200, .y = -11, .color = 0xD3D3D3},
                                       {.x = 200, .y = -10, .color = 0xCCCCCC},
                                       {.x = 200, .y = -9, .color = 0xC6C6C6},
                                       {.x = 200, .y = -8, .color = 0xBFBFBF},
                                       {.x = 200, .y = -7, .color = 0xB7B7B7},
                                       {.x = 200, .y = -6, .color = 0xB0B0B0},
                                       {.x = 200, .y = -5, .color = 0xA9A9A9},
                                       {.x = 200, .y = -4, .color = 0xA1A1A1},
                                       {.x = 200, .y = -3, .color = 0x9D9D9D},
                                       {.x = 200, .y = -2, .color = 0x9D9D9D},
                                       {.x = 200, .y = -1, .color = 0x333333},
                                       {.x = -6, .y = -19, .color = 0x4D4D4D},
                                       {.x = -6, .y = -18, .color = 0x4D4D4D},
                                       {.x = -6, .y = -17, .color = 0x4D4D4D},
                                       {.x = -6, .y = -16, .color = 0x4D4D4D},
                                       {.x = -6, .y = -10, .color = 0x4D4D4D},
                                       {.x = -6, .y = -4, .color = 0x4D4D4D},
                                       {.x = -6, .y = -2, .color = 0x4D4D4D},
                                       {.x = -6, .y = -1, .color = 0x4D4D4D},
                                       {.x = -6, .y = 0, .color = 0x4D4D4D},
                                       {.x = -6, .y = 3, .color = 0x4D4D4D},
                                       {.x = -6, .y = 6, .color = 0x4D4D4D},
                                       {.x = -6, .y = 7, .color = 0x4D4D4D},
                                       {.x = -6, .y = 8, .color = 0x4D4D4D},
                                       {.x = -6, .y = 9, .color = 0x4D4D4D},
                                       {.x = -6, .y = 75, .color = 0x4D4D4D},
                                       {.x = -5, .y = -19, .color = 0x4D4D4D},
                                       {.x = -5, .y = -18, .color = 0x333333},
                                       {.x = -5, .y = -17, .color = 0x333333},
                                       {.x = -5, .y = -16, .color = 0x333333},
                                       {.x = -5, .y = -10, .color = 0x333333},
                                       {.x = -5, .y = -4, .color = 0x333333},
                                       {.x = -5, .y = -2, .color = 0x333333},
                                       {.x = -5, .y = -1, .color = 0x333333},
                                       {.x = -5, .y = 0, .color = 0x333333},
                                       {.x = -5, .y = 3, .color = 0x333333},
                                       {.x = -5, .y = 6, .color = 0x333333},
                                       {.x = -5, .y = 7, .color = 0x333333},
                                       {.x = -5, .y = 8, .color = 0x333333},
                                       {.x = -5, .y = 9, .color = 0x333333},
                                       {.x = -5, .y = 75, .color = 0x333333},
                                       {.x = -5, .y = 150, .color = 0x333335},
                                       {.x = -5, .y = 151, .color = 0x333335},
                                       {.x = -5, .y = 152, .color = 0x333335},
                                       {.x = -5, .y = 153, .color = 0x333335},
                                       {.x = -5, .y = 154, .color = 0x333335},
                                       {.x = -4, .y = -19, .color = 0x4D4D4D},
                                       {.x = -4, .y = -18, .color = 0x333333},
                                       {.x = -4, .y = -17, .color = 0x94ABD7},
                                       {.x = -4, .y = -16, .color = 0x94ABD7},
                                       {.x = -4, .y = -10, .color = 0x94ABD7},
                                       {.x = -4, .y = -4, .color = 0x94ABD7},
                                       {.x = -4, .y = -2, .color = 0x94ABD7},
                                       {.x = -4, .y = -1, .color = 0x94ABD7},
                                       {.x = -4, .y = 0, .color = 0x94ABD7},
                                       {.x = -4, .y = 3, .color = 0x94ABD7},
                                       {.x = -4, .y = 6, .color = 0x94ABD7},
                                       {.x = -4, .y = 7, .color = 0x2F466F},
                                       {.x = -4, .y = 8, .color = 0xF3F4EF},
                                       {.x = -4, .y = 9, .color = 0xF3F4EF},
                                       {.x = -4, .y = 75, .color = 0xF3F4EF},
                                       {.x = -4, .y = 150, .color = 0xF3F4EF},
                                       {.x = -4, .y = 151, .color = 0xF3F4EF},
                                       {.x = -4, .y = 152, .color = 0xF3F4EF},
                                       {.x = -4, .y = 154, .color = 0x333335},
                                       {.x = -3, .y = -19, .color = 0x4D4D4D},
                                       {.x = -3, .y = -18, .color = 0x333333},
                                       {.x = -3, .y = -17, .color = 0x94ABD7},
                                       {.x = -3, .y = -16, .color = 0x6382C6},
                                       {.x = -3, .y = -10, .color = 0x5174B1},
                                       {.x = -3, .y = -4, .color = 0x3B6399},
                                       {.x = -3, .y = -2, .color = 0x375F95},
                                       {.x = -3, .y = -1, .color = 0x365D90},
                                       {.x = -3, .y = 0, .color = 0x355A8C},
                                       {.x = -3, .y = 3, .color = 0x32517F},
                                       {.x = -3, .y = 6, .color = 0x2F4873},
                                       {.x = -3, .y = 7, .color = 0x2F466F},
                                       {.x = -3, .y = 8, .color = 0xD9D8DD},
                                       {.x = -3, .y = 9, .color = 0xD9D8DD},
                                       {.x = -3, .y = 75, .color = 0xD9D8DD},
                                       {.x = -3, .y = 150, .color = 0xD9D8DD},
                                       {.x = -3, .y = 151, .color = 0xD9D8DD},
                                       {.x = -3, .y = 152, .color = 0xDADADA},
                                       {.x = -3, .y = 153, .color = 0xAEAEAE},
                                       {.x = -3, .y = 154, .color = 0x333335},
                                       {.x = -2, .y = -19, .color = 0x4D4D4D},
                                       {.x = -2, .y = -18, .color = 0x333333},
                                       {.x = -2, .y = -17, .color = 0x94ABD7},
                                       {.x = -2, .y = -16, .color = 0x6382C6},
                                       {.x = -2, .y = -10, .color = 0x5174B1},
                                       {.x = -2, .y = -4, .color = 0x3B6399},
                                       {.x = -2, .y = -2, .color = 0x376095},
                                       {.x = -2, .y = -1, .color = 0x365D90},
                                       {.x = -2, .y = 0, .color = 0x355A8C},
                                       {.x = -2, .y = 3, .color = 0x32517F},
                                       {.x = -2, .y = 6, .color = 0x2F4873},
                                       {.x = -2, .y = 7, .color = 0x2F466F},
                                       {.x = -2, .y = 8, .color = 0xAFAEAC},
                                       {.x = -2, .y = 9, .color = 0xAFAEAC},
                                       {.x = -2, .y = 75, .color = 0xAFAEAC},
                                       {.x = -2, .y = 150, .color = 0xAFAEAC},
                                       {.x = -2, .y = 152, .color = 0xDADADA},
                                       {.x = -2, .y = 153, .color = 0xAEAEAE},
                                       {.x = -2, .y = 154, .color = 0x333335},
                                       {.x = -1, .y = -19, .color = 0x4D4D4D},
                                       {.x = -1, .y = -18, .color = 0x333333},
                                       {.x = -1, .y = -17, .color = 0x94ABD7},
                                       {.x = -1, .y = -16, .color = 0x6382C6},
                                       {.x = -1, .y = -10, .color = 0x5174B1},
                                       {.x = -1, .y = -4, .color = 0x3B6399},
                                       {.x = -1, .y = -2, .color = 0x376095},
                                       {.x = -1, .y = -1, .color = 0x333333},
                                       {.x = -1, .y = 0, .color = 0x333333},
                                       {.x = -1, .y = 3, .color = 0x333333},
                                       {.x = -1, .y = 6, .color = 0x333333},
                                       {.x = -1, .y = 7, .color = 0x333333},
                                       {.x = -1, .y = 8, .color = 0x333333},
                                       {.x = -1, .y = 9, .color = 0x333333},
                                       {.x = -1, .y = 75, .color = 0x333333},
                                       {.x = -1, .y = 150, .color = 0x333333},
                                       {.x = -1, .y = 151, .color = 0xF3F3F1},
                                       {.x = -1, .y = 152, .color = 0xDADADA},
                                       {.x = -1, .y = 153, .color = 0xAEAEAE},
                                       {.x = -1, .y = 154, .color = 0x333335},
                                       {.x = 299, .y = -19, .color = 0x4D4D4B},
                                       {.x = 299, .y = -18, .color = 0x333333},
                                       {.x = 299, .y = -17, .color = 0xF4F4F4},
                                       {.x = 299, .y = -16, .color = 0xEAEAEA},
                                       {.x = 299, .y = -10, .color = 0xCCCCCC},
                                       {.x = 299, .y = -3, .color = 0x9D9D9D},
                                       {.x = 299, .y = -2, .color = 0x9D9D9D},
                                       {.x = 299, .y = -1, .color = 0x333333},
                                       {.x = 299, .y = 150, .color = 0x323431},
                                       {.x = 299, .y = 151, .color = 0xF3F3F1},
                                       {.x = 299, .y = 152, .color = 0xDADADA},
                                       {.x = 299, .y = 153, .color = 0xAEAEAE},
                                       {.x = 299, .y = 154, .color = 0x333335},
                                       {.x = 300, .y = -19, .color = 0x4D4D4B},
                                       {.x = 300, .y = -18, .color = 0x333333},
                                       {.x = 300, .y = -17, .color = 0xF4F4F4},
                                       {.x = 300, .y = -16, .color = 0xEAEAEA},
                                       {.x = 300, .y = -10, .color = 0xCCCCCC},
                                       {.x = 300, .y = -3, .color = 0x9D9D9D},
                                       {.x = 300, .y = -2, .color = 0x9D9D9D},
                                       {.x = 300, .y = -1, .color = 0x333333},
                                       {.x = 300, .y = 75, .color = 0x333333},
                                       {.x = 300, .y = 150, .color = 0x323431},
                                       {.x = 300, .y = 151, .color = 0xF5F5F5},
                                       {.x = 300, .y = 152, .color = 0xDADADA},
                                       {.x = 300, .y = 153, .color = 0xAEAEAE},
                                       {.x = 300, .y = 154, .color = 0x333335},
                                       {.x = 301, .y = -19, .color = 0x4D4D4B},
                                       {.x = 301, .y = -18, .color = 0x333333},
                                       {.x = 301, .y = -17, .color = 0xF4F4F4},
                                       {.x = 301, .y = -16, .color = 0xF4F4F4},
                                       {.x = 301, .y = -10, .color = 0xF4F4F4},
                                       {.x = 301, .y = -3, .color = 0xF4F4F4},
                                       {.x = 301, .y = -2, .color = 0xF4F4F4},
                                       {.x = 301, .y = -1, .color = 0xF4F4F4},
                                       {.x = 301, .y = 75, .color = 0xF5F5F5},
                                       {.x = 301, .y = 150, .color = 0xF5F5F5},
                                       {.x = 301, .y = 151, .color = 0xF5F5F5},
                                       {.x = 301, .y = 152, .color = 0xDADADA},
                                       {.x = 301, .y = 153, .color = 0xAEAEAE},
                                       {.x = 301, .y = 154, .color = 0x333335},
                                       {.x = 302, .y = -19, .color = 0x4D4D4B},
                                       {.x = 302, .y = -18, .color = 0x333333},
                                       {.x = 302, .y = -17, .color = 0xCFCFCF},
                                       {.x = 302, .y = -16, .color = 0xD0D0D0},
                                       {.x = 302, .y = -10, .color = 0xD3D3D3},
                                       {.x = 302, .y = -3, .color = 0xD7D7D7},
                                       {.x = 302, .y = -2, .color = 0xD7D7D7},
                                       {.x = 302, .y = -1, .color = 0xD8D8D8},
                                       {.x = 302, .y = 75, .color = 0xD9D9D9},
                                       {.x = 302, .y = 150, .color = 0xDADADA},
                                       {.x = 302, .y = 151, .color = 0xDADADA},
                                       {.x = 302, .y = 152, .color = 0xDADADA},
                                       {.x = 302, .y = 153, .color = 0xAEAEAE},
                                       {.x = 302, .y = 154, .color = 0x333335},
                                       {.x = 303, .y = -19, .color = 0x4D4D4B},
                                       {.x = 303, .y = -18, .color = 0x333333},
                                       {.x = 303, .y = -17, .color = 0x828282},
                                       {.x = 303, .y = -16, .color = 0x858585},
                                       {.x = 303, .y = -10, .color = 0x949494},
                                       {.x = 303, .y = -3, .color = 0xA6A6A6},
                                       {.x = 303, .y = -2, .color = 0xA8A8A8},
                                       {.x = 303, .y = -1, .color = 0xABABAB},
                                       {.x = 303, .y = 75, .color = 0xAEAEAE},
                                       {.x = 303, .y = 150, .color = 0xAEAEAE},
                                       {.x = 303, .y = 151, .color = 0xAEAEAE},
                                       {.x = 303, .y = 152, .color = 0xAEAEAE},
                                       {.x = 303, .y = 153, .color = 0xAEAEAE},
                                       {.x = 303, .y = 154, .color = 0x333335},
                                       {.x = 304, .y = -19, .color = 0x4D4D4B},
                                       {.x = 304, .y = -18, .color = 0x333333},
                                       {.x = 304, .y = -17, .color = 0x333333},
                                       {.x = 304, .y = -16, .color = 0x333333},
                                       {.x = 304, .y = -10, .color = 0x333333},
                                       {.x = 304, .y = -3, .color = 0x333333},
                                       {.x = 304, .y = -2, .color = 0x333333},
                                       {.x = 304, .y = -1, .color = 0x333333},
                                       {.x = 304, .y = 75, .color = 0x333333},
                                       {.x = 304, .y = 150, .color = 0x333335},
                                       {.x = 304, .y = 151, .color = 0x333335},
                                       {.x = 304, .y = 152, .color = 0x333335},
                                       {.x = 304, .y = 153, .color = 0x333335},
                                       {.x = 304, .y = 154, .color = 0x333335},
                                       {.x = 305, .y = -19, .color = 0x4D4D4B},
                                       {.x = 305, .y = -18, .color = 0x4D4D4B},
                                       {.x = 305, .y = -17, .color = 0x4D4D4B},
                                       {.x = 305, .y = -16, .color = 0x4D4D4B},
                                       {.x = 305, .y = -10, .color = 0x4D4D4B},
                                       {.x = 305, .y = -3, .color = 0x4D4D4B},
                                       {.x = 305, .y = -2, .color = 0x4D4D4B},
                                       {.x = 305, .y = -1, .color = 0x4D4D4B},
                                       {.x = 305, .y = 75, .color = 0x4D4D4B},
                                       {.x = 150, .y = 150, .color = 0x323431},
                                       {.x = 150, .y = 151, .color = 0xF3F3F1},
                                       {.x = 150, .y = 152, .color = 0xDADADA},
                                       {.x = 150, .y = 153, .color = 0xAEAEAE},
                                       {.x = 150, .y = 154, .color = 0x333335},
                                       {.x = 150, .y = 155, .color = 0x49524F}};
const std::vector<Place> inactive_places{
    {.x = 8, .y = -19, .color = 0x4F4F4F},
    {.x = 8, .y = -18, .color = 0x323232},
    {.x = 8, .y = -17, .color = 0xB7B7B7},
    {.x = 8, .y = -16, .color = 0x949494},
    {.x = 8, .y = -15, .color = 0x909090},
    {.x = 8, .y = -14, .color = 0x8D8D8D},
    {.x = 8, .y = -13, .color = 0x8A8A8A},
    {.x = 8, .y = -12, .color = 0x878787},
    {.x = 8, .y = -11, .color = 0x848484},
    {.x = 8, .y = -10, .color = 0x818181},
    {.x = 8, .y = -9, .color = 0x7E7E7E},
    {.x = 8, .y = -8, .color = 0x7A7A7A},
    {.x = 8, .y = -7, .color = 0x777777},
    {.x = 8, .y = -6, .color = 0x747474},
    {.x = 8, .y = -5, .color = 0x717171},
    {.x = 8, .y = -4, .color = 0x6E6E6E},
    {.x = 8, .y = -3, .color = 0x6B6B6B},
    {.x = 8, .y = -2, .color = 0x6B6B6B},
    {.x = 8, .y = -1, .color = 0x333333},
    {.x = 200, .y = -19, .color = 0x4D4D4D},
    {.x = 200, .y = -18, .color = 0x333333},
    {.x = 200, .y = -17, .color = 0xF4F4F4},
    {.x = 200, .y = -16, .color = 0xEAEAEA},
    {.x = 200, .y = -15, .color = 0xE7E7E7},
    {.x = 200, .y = -14, .color = 0xE3E3E3},
    {.x = 200, .y = -13, .color = 0xDDDDDD},
    {.x = 200, .y = -12, .color = 0xDADADA},
    {.x = 200, .y = -11, .color = 0xD3D3D3},
    {.x = 200, .y = -10, .color = 0xCCCCCC},
    {.x = 200, .y = -9, .color = 0xC6C6C6},
    {.x = 200, .y = -8, .color = 0xBFBFBF},
    {.x = 200, .y = -7, .color = 0xB7B7B7},
    {.x = 200, .y = -6, .color = 0xB0B0B0},
    {.x = 200, .y = -5, .color = 0xA9A9A9},
    {.x = 200, .y = -4, .color = 0xA1A1A1},
    {.x = 200, .y = -3, .color = 0x9D9D9D},
    {.x = 200, .y = -2, .color = 0x9D9D9D},
    {.x = 200, .y = -1, .color = 0x333333},
    {.x = -6, .y = -19, .color = 0x4D4D4D},
    {.x = -6, .y = -18, .color = 0x4D4D4D},
    {.x = -6, .y = -17, .color = 0x4D4D4D},
    {.x = -6, .y = -16, .color = 0x4D4D4D},
    {.x = -6, .y = -10, .color = 0x4D4D4D},
    {.x = -6, .y = -4, .color = 0x4D4D4D},
    {.x = -6, .y = -2, .color = 0x4D4D4D},
    {.x = -6, .y = -1, .color = 0x4D4D4D},
    {.x = -6, .y = 0, .color = 0x4D4D4D},
    {.x = -6, .y = 3, .color = 0x4D4D4D},
    {.x = -6, .y = 6, .color = 0x4D4D4D},
    {.x = -6, .y = 7, .color = 0x4D4D4D},
    {.x = -6, .y = 8, .color = 0x4D4D4D},
    {.x = -6, .y = 9, .color = 0x4D4D4D},
    {.x = -6, .y = 75, .color = 0x4D4D4D},
    {.x = -5, .y = -19, .color = 0x4D4D4D},
    {.x = -5, .y = -18, .color = 0x333333},
    {.x = -5, .y = -17, .color = 0x333333},
    {.x = -5, .y = -16, .color = 0x333333},
    {.x = -5, .y = -10, .color = 0x333333},
    {.x = -5, .y = -4, .color = 0x333333},
    {.x = -5, .y = -2, .color = 0x333333},
    {.x = -5, .y = -1, .color = 0x333333},
    {.x = -5, .y = 0, .color = 0x333333},
    {.x = -5, .y = 3, .color = 0x333333},
    {.x = -5, .y = 6, .color = 0x333333},
    {.x = -5, .y = 7, .color = 0x333333},
    {.x = -5, .y = 8, .color = 0x333333},
    {.x = -5, .y = 9, .color = 0x333333},
    {.x = -5, .y = 75, .color = 0x333333},
    {.x = -5, .y = 150, .color = 0x333335},
    {.x = -5, .y = 151, .color = 0x333335},
    {.x = -5, .y = 152, .color = 0x333335},
    {.x = -5, .y = 153, .color = 0x333335},
    {.x = -5, .y = 154, .color = 0x333335},
    {.x = -4, .y = -19, .color = 0x4D4D4D},
    {.x = -4, .y = -18, .color = 0x333333},
    {.x = -4, .y = -17, .color = 0xB6B6B6},
    {.x = -4, .y = -16, .color = 0xB6B6B6},
    {.x = -4, .y = -10, .color = 0xB6B6B6},
    {.x = -4, .y = -4, .color = 0xB6B6B6},
    {.x = -4, .y = -2, .color = 0xB6B6B6},
    {.x = -4, .y = -1, .color = 0xB6B6B6},
    {.x = -4, .y = 0, .color = 0xB6B6B6},
    {.x = -4, .y = 3, .color = 0xB6B6B6},
    {.x = -4, .y = 6, .color = 0xB6B6B6},
    {.x = -4, .y = 7, .color = 0x4E4E4E},
    {.x = -4, .y = 8, .color = 0xF3F4EF},
    {.x = -4, .y = 9, .color = 0xF3F4EF},
    {.x = -4, .y = 75, .color = 0xF3F4EF},
    {.x = -4, .y = 150, .color = 0xF3F4EF},
    {.x = -4, .y = 151, .color = 0xF3F4EF},
    {.x = -4, .y = 152, .color = 0xF3F4EF},
    {.x = -4, .y = 154, .color = 0x333335},
    {.x = -3, .y = -19, .color = 0x4E4E4E},
    {.x = -3, .y = -18, .color = 0x333333},
    {.x = -3, .y = -17, .color = 0xB6B6B6},
    {.x = -3, .y = -16, .color = 0x949494},
    {.x = -3, .y = -10, .color = 0x818181},
    {.x = -3, .y = -4, .color = 0x6E6E6E},
    {.x = -3, .y = -2, .color = 0x6B6B6B},
    {.x = -3, .y = -1, .color = 0x686868},
    {.x = -3, .y = 0, .color = 0x656565},
    {.x = -3, .y = 3, .color = 0x5C5C5C},
    {.x = -3, .y = 6, .color = 0x535353},
    {.x = -3, .y = 7, .color = 0x505050},
    {.x = -3, .y = 8, .color = 0xD9D8DD},
    {.x = -3, .y = 9, .color = 0xD9D8DD},
    {.x = -3, .y = 75, .color = 0xD9D8DD},
    {.x = -3, .y = 150, .color = 0xD9D8DD},
    {.x = -3, .y = 151, .color = 0xD9D8DD},
    {.x = -3, .y = 152, .color = 0xDADADA},
    {.x = -3, .y = 153, .color = 0xAEAEAE},
    {.x = -3, .y = 154, .color = 0x333335},
    {.x = -2, .y = -19, .color = 0x4F4F4F},
    {.x = -2, .y = -18, .color = 0x323232},
    {.x = -2, .y = -17, .color = 0xB7B7B7},
    {.x = -2, .y = -16, .color = 0x949494},
    {.x = -2, .y = -10, .color = 0x818181},
    {.x = -2, .y = -4, .color = 0x6E6E6E},
    {.x = -2, .y = -2, .color = 0x6B6B6B},
    {.x = -2, .y = -1, .color = 0x686868},
    {.x = -2, .y = 0, .color = 0x656565},
    {.x = -2, .y = 3, .color = 0x5C5C5C},
    {.x = -2, .y = 6, .color = 0x535353},
    {.x = -2, .y = 7, .color = 0x505050},
    {.x = -2, .y = 8, .color = 0xAFAEAC},
    {.x = -2, .y = 9, .color = 0xAFAEAC},
    {.x = -2, .y = 75, .color = 0xAFAEAC},
    {.x = -2, .y = 150, .color = 0xAFAEAC},
    {.x = -2, .y = 152, .color = 0xDADADA},
    {.x = -2, .y = 153, .color = 0xAEAEAE},
    {.x = -2, .y = 154, .color = 0x333335},
    {.x = -1, .y = -19, .color = 0x4E4E4E},
    {.x = -1, .y = -18, .color = 0x333333},
    {.x = -1, .y = -17, .color = 0xB6B6B6},
    {.x = -1, .y = -16, .color = 0x949494},
    {.x = -1, .y = -10, .color = 0x818181},
    {.x = -1, .y = -4, .color = 0x6E6E6E},
    {.x = -1, .y = -2, .color = 0x6B6B6B},
    {.x = -1, .y = -1, .color = 0x333333},
    {.x = -1, .y = 0, .color = 0x333333},
    {.x = -1, .y = 3, .color = 0x333333},
    {.x = -1, .y = 6, .color = 0x333333},
    {.x = -1, .y = 7, .color = 0x333333},
    {.x = -1, .y = 8, .color = 0x333333},
    {.x = -1, .y = 9, .color = 0x333333},
    {.x = -1, .y = 75, .color = 0x333333},
    {.x = -1, .y = 150, .color = 0x333333},
    {.x = -1, .y = 151, .color = 0xF3F3F1},
    {.x = -1, .y = 152, .color = 0xDADADA},
    {.x = -1, .y = 153, .color = 0xAEAEAE},
    {.x = -1, .y = 154, .color = 0x333335},
    {.x = 299, .y = -19, .color = 0x4D4D4B},
    {.x = 299, .y = -18, .color = 0x333333},
    {.x = 299, .y = -17, .color = 0xF4F4F4},
    {.x = 299, .y = -16, .color = 0xEAEAEA},
    {.x = 299, .y = -10, .color = 0xCCCCCC},
    {.x = 299, .y = -3, .color = 0x9D9D9D},
    {.x = 299, .y = -2, .color = 0x9D9D9D},
    {.x = 299, .y = -1, .color = 0x333333},
    {.x = 299, .y = 150, .color = 0x323431},
    {.x = 299, .y = 151, .color = 0xF3F3F1},
    {.x = 299, .y = 152, .color = 0xDADADA},
    {.x = 299, .y = 153, .color = 0xAEAEAE},
    {.x = 299, .y = 154, .color = 0x333335},
    {.x = 300, .y = -19, .color = 0x4D4D4B},
    {.x = 300, .y = -18, .color = 0x333333},
    {.x = 300, .y = -17, .color = 0xF4F4F4},
    {.x = 300, .y = -16, .color = 0xEAEAEA},
    {.x = 300, .y = -10, .color = 0xCCCCCC},
    {.x = 300, .y = -3, .color = 0x9D9D9D},
    {.x = 300, .y = -2, .color = 0x9D9D9D},
    {.x = 300, .y = -1, .color = 0x333333},
    {.x = 300, .y = 75, .color = 0x333333},
    {.x = 300, .y = 150, .color = 0x323431},
    {.x = 300, .y = 151, .color = 0xF5F5F5},
    {.x = 300, .y = 152, .color = 0xDADADA},
    {.x = 300, .y = 153, .color = 0xAEAEAE},
    {.x = 300, .y = 154, .color = 0x333335},
    {.x = 301, .y = -19, .color = 0x4D4D4B},
    {.x = 301, .y = -18, .color = 0x333333},
    {.x = 301, .y = -17, .color = 0xF4F4F4},
    {.x = 301, .y = -16, .color = 0xF4F4F4},
    {.x = 301, .y = -10, .color = 0xF4F4F4},
    {.x = 301, .y = -3, .color = 0xF4F4F4},
    {.x = 301, .y = -2, .color = 0xF4F4F4},
    {.x = 301, .y = -1, .color = 0xF4F4F4},
    {.x = 301, .y = 75, .color = 0xF5F5F5},
    {.x = 301, .y = 150, .color = 0xF5F5F5},
    {.x = 301, .y = 151, .color = 0xF5F5F5},
    {.x = 301, .y = 152, .color = 0xDADADA},
    {.x = 301, .y = 153, .color = 0xAEAEAE},
    {.x = 301, .y = 154, .color = 0x333335},
    {.x = 302, .y = -19, .color = 0x4D4D4B},
    {.x = 302, .y = -18, .color = 0x333333},
    {.x = 302, .y = -17, .color = 0xCFCFCF},
    {.x = 302, .y = -16, .color = 0xD0D0D0},
    {.x = 302, .y = -10, .color = 0xD3D3D3},
    {.x = 302, .y = -3, .color = 0xD7D7D7},
    {.x = 302, .y = -2, .color = 0xD7D7D7},
    {.x = 302, .y = -1, .color = 0xD8D8D8},
    {.x = 302, .y = 75, .color = 0xD9D9D9},
    {.x = 302, .y = 150, .color = 0xDADADA},
    {.x = 302, .y = 151, .color = 0xDADADA},
    {.x = 302, .y = 152, .color = 0xDADADA},
    {.x = 302, .y = 153, .color = 0xAEAEAE},
    {.x = 302, .y = 154, .color = 0x333335},
    {.x = 303, .y = -19, .color = 0x4D4D4B},
    {.x = 303, .y = -18, .color = 0x333333},
    {.x = 303, .y = -17, .color = 0x828282},
    {.x = 303, .y = -16, .color = 0x858585},
    {.x = 303, .y = -10, .color = 0x949494},
    {.x = 303, .y = -3, .color = 0xA6A6A6},
    {.x = 303, .y = -2, .color = 0xA8A8A8},
    {.x = 303, .y = -1, .color = 0xABABAB},
    {.x = 303, .y = 75, .color = 0xAEAEAE},
    {.x = 303, .y = 150, .color = 0xAEAEAE},
    {.x = 303, .y = 151, .color = 0xAEAEAE},
    {.x = 303, .y = 152, .color = 0xAEAEAE},
    {.x = 303, .y = 153, .color = 0xAEAEAE},
    {.x = 303, .y = 154, .color = 0x333335},
    {.x = 304, .y = -19, .color = 0x4D4D4B},
    {.x = 304, .y = -18, .color = 0x333333},
    {.x = 304, .y = -17, .color = 0x333333},
    {.x = 304, .y = -16, .color = 0x333333},
    {.x = 304, .y = -10, .color = 0x333333},
    {.x = 304, .y = -3, .color = 0x333333},
    {.x = 304, .y = -2, .color = 0x333333},
    {.x = 304, .y = -1, .color = 0x333333},
    {.x = 304, .y = 75, .color = 0x333333},
    {.x = 304, .y = 150, .color = 0x333335},
    {.x = 304, .y = 151, .color = 0x333335},
    {.x = 304, .y = 152, .color = 0x333335},
    {.x = 304, .y = 153, .color = 0x333335},
    {.x = 304, .y = 154, .color = 0x333335},
    {.x = 305, .y = -19, .color = 0x4D4D4B},
    {.x = 305, .y = -18, .color = 0x4D4D4B},
    {.x = 305, .y = -17, .color = 0x4D4D4B},
    {.x = 305, .y = -16, .color = 0x4D4D4B},
    {.x = 305, .y = -10, .color = 0x4D4D4B},
    {.x = 305, .y = -3, .color = 0x4D4D4B},
    {.x = 305, .y = -2, .color = 0x4D4D4B},
    {.x = 305, .y = -1, .color = 0x4D4D4B},
    {.x = 305, .y = 75, .color = 0x4D4D4B},
    {.x = 150, .y = 150, .color = 0x323431},
    {.x = 150, .y = 151, .color = 0xF3F3F1},
    {.x = 150, .y = 152, .color = 0xDADADA},
    {.x = 150, .y = 153, .color = 0xAEAEAE},
    {.x = 150, .y = 154, .color = 0x333335},
    {.x = 150, .y = 155, .color = 0x49524F}};

// The gray of the arcs in which the color of the title ends without the focus,
// a row for each of the title bar's between its lines
const std::vector<std::vector<int>> measured_arcs{
    {182, 184, 178, 186, 215, 216, 192, 186, 214, 217, 193, 184, 227, 244},
    {148, 149, 153, 179, 209, 185, 154, 177, 213, 182, 153, 182, 225, 234},
    {144, 148, 161, 200, 203, 160, 153, 199, 208, 156, 153, 214, 233, 231},
    {141, 144, 157, 200, 186, 143, 161, 204, 181, 144, 168, 217, 224, 227},
    {138, 138, 172, 195, 169, 139, 174, 196, 168, 138, 181, 221, 222, 221},
    {135, 136, 175, 193, 158, 135, 174, 192, 159, 138, 187, 219, 216, 218},
    {132, 132, 176, 186, 144, 130, 175, 185, 143, 135, 193, 212, 211, 211},
    {129, 128, 175, 177, 133, 127, 175, 177, 129, 130, 195, 203, 204, 204},
    {126, 125, 170, 170, 128, 125, 171, 171, 124, 128, 194, 197, 196, 198},
    {122, 123, 162, 165, 127, 123, 162, 165, 126, 126, 188, 193, 191, 192},
    {119, 119, 149, 157, 127, 119, 149, 157, 128, 120, 174, 184, 184, 183},
    {116, 115, 139, 151, 127, 115, 139, 151, 127, 113, 161, 175, 175, 176},
    {113, 113, 124, 146, 130, 113, 127, 145, 126, 114, 141, 172, 170, 169},
    {110, 108, 116, 136, 123, 113, 119, 133, 126, 110, 127, 161, 161, 162},
    {107, 104, 110, 121, 129, 108, 104, 126, 136, 109, 108, 149, 158, 157},
    {107, 102, 101, 101, 132, 104, 96, 104, 128, 104, 101, 108, 156, 157}};

test::Image drawn(
    look::WindowDecorator& frame,
    const look::Palette& palette = sawfishlook::sawfish_palette(false),
    const text::TextSystem& text = text::TextSystem::get_default()) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  look::DrawContext context{.canvas = canvas,
                            .caps = caps,
                            .palette = palette,
                            .text = text,
                            .scale = 1};
  constexpr float gray = 64.0F / 255;
  canvas.fill_rect(frame.bounds(), {.color = gfx::Color{gray, gray, gray, 1}});
  frame.draw(context);
  gfx::SkiaBackend backend;
  auto image = test::render_to_image(backend, *canvas.finish());
  EXPECT_TRUE(image.has_value());
  return image.has_value() ? *std::move(image) : test::Image{};
}

bool is_near(const test::Rgba8& pixel, std::uint32_t color) {
  // Sawfish joins pictures of its surfaces, each rounded for itself
  constexpr int tolerance = 5;
  const auto channel = [color](unsigned shift) {
    return static_cast<int>((color >> shift) & 0xFFU);
  };
  return std::abs(pixel.r - channel(16)) <= tolerance &&
         std::abs(pixel.g - channel(8)) <= tolerance &&
         std::abs(pixel.b - channel(0)) <= tolerance;
}

// The pixel of \a image at (x, y), counted from the content of \a frame.
test::Rgba8 pixel_at(const test::Image& image,
                     const look::WindowDecorator& frame, std::int32_t x,
                     std::int32_t y) {
  const gfx::Rect bounds = frame.bounds();
  return image.at(x - static_cast<std::int32_t>(bounds.x0),
                  y - static_cast<std::int32_t>(bounds.y0));
}

// The pixels of a button that have \a color, as '#'.
std::string sign(const test::Image& image, const look::WindowDecorator& frame,
                 Region button, std::uint32_t color) {
  const gfx::Rect area = frame.button_rect(button);
  const auto left = static_cast<std::int32_t>(area.x0);
  const auto top = static_cast<std::int32_t>(area.y0);
  std::string rows;
  for (std::int32_t y = 0; y < 16; y++) {
    for (std::int32_t x = 0; x < 17; x++) {
      rows +=
          is_near(pixel_at(image, frame, left + x, top + y), color) ? '#' : '.';
    }
    rows += '\n';
  }
  return rows;
}

TEST(SawfishWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the frame of a window of 300 x 150 with and without the
  //   focus, rendered, at places of its lines, its title bar and its edges.
  // Success criteria: the measured colors: silver that gets darker downwards,
  //   and a field at the left that is blue with the focus and gray without it
  //   and goes on for some rows beside the content; the content is left
  //   untouched.
  // Why it matters: the frame tells the active window, and drawing into the
  //   content would cover the application.
  for (const bool focus : {true, false}) {
    const auto frame = make_frame(WindowLook::titled, {}, {300, 150});
    frame->set_title("");
    frame->set_focus(focus);
    const test::Image image = drawn(*frame);
    for (const Place& place : focus ? active_places : inactive_places) {
      const test::Rgba8 there = pixel_at(image, *frame, place.x, place.y);
      EXPECT_TRUE(is_near(there, place.color))
          << focus << ", " << place.x << ", " << place.y << ": "
          << static_cast<int>(there.r) << ' ' << static_cast<int>(there.g)
          << ' ' << static_cast<int>(there.b);
    }
    for (const auto& [x, y] : {std::pair{0, 0}, std::pair{299, 0},
                               std::pair{0, 149}, std::pair{299, 149}}) {
      EXPECT_TRUE(is_near(pixel_at(image, *frame, x, y), outside));
    }
  }
}

// A font whose letters are all 7 wide.
class SevenWideText : public text::TextSystem {
 public:
  [[nodiscard]] float font_size(text::FontRole /*role*/) const override {
    return 12;
  }
  [[nodiscard]] text::FontHeight height(
      text::FontRole /*role*/) const override {
    return {.ascent = 11, .descent = 3, .leading = 0};
  }
  [[nodiscard]] float string_width(std::string_view text,
                                   text::FontRole /*role*/) const override {
    return 7 * static_cast<float>(text.size());
  }
  [[nodiscard]] std::string truncate(std::string_view text, float width,
                                     text::TruncationMode /*mode*/,
                                     text::FontRole /*role*/) const override {
    return std::string(text.substr(0, static_cast<std::size_t>(width / 7)));
  }
  [[nodiscard]] text::ShapedText shape(std::string_view text,
                                       text::FontRole role) const override {
    text::ShapedText shaped;
    shaped.font = 1;
    shaped.size_px = font_size(role);
    for (std::size_t i = 0; i < text.size(); i++) {
      shaped.glyphs.push_back(1);
      shaped.positions.emplace_back(7 * static_cast<float>(i), 0.0F);
    }
    shaped.advance = string_width(text, role);
    return shaped;
  }
};

TEST(SawfishWindowTest, EndsTheColorOfTheTitleInArcs) {
  // What is tested: the end of the field behind a title 84 wide, rendered, in a
  //   window without the focus.
  // Success criteria: two bands and the end of the field, bent as measured: the
  //   grays of the original, on average within 12 steps and nowhere further off
  //   than the edge of a band that lies a third of a pixel elsewhere.
  // Why it matters: the arcs are what this title bar is known by.
  const SevenWideText text;
  const auto frame = make_frame(WindowLook::titled, {}, {300, 150});
  frame->set_focus(false);
  frame->set_title(std::string(12, 'x'));
  const test::Image image =
      drawn(*frame, sawfishlook::sawfish_palette(false), text);
  // a pixel before the end of the field, which is 5 + 84 + 9 from the content
  constexpr std::int32_t left = 97;
  constexpr int most = 50;
  int sum = 0;
  int count = 0;
  std::int32_t y = -17;
  for (const std::vector<int>& row : measured_arcs) {
    std::int32_t x = left;
    for (const int gray : row) {
      const int off = std::abs(pixel_at(image, *frame, x, y).r - gray);
      EXPECT_LE(off, most) << x << ", " << y;
      sum += off;
      count++;
      x++;
    }
    y++;
  }
  EXPECT_LT(sum, 12 * count);
}

TEST(SawfishWindowTest, WritesTheTitleOnItsColor) {
  // What is tested: the place and the color of the title, short, empty and too
  //   long for its bar, with and without the focus, in light and in dark
  //   colors, with a font of known width.
  // Success criteria: it begins five pixels from the content's edge, white with
  //   the focus and light gray without it; a long one is cut, so that the arcs
  //   behind it end before the button that minimizes; the color ends with the
  //   title.
  // Why it matters: the title is how one finds a window; one that ran under the
  //   buttons could not be read.
  const SevenWideText text;
  const gfx::extension::Caps caps;
  for (const bool dark : {false, true}) {
    const look::Palette palette = sawfishlook::sawfish_palette(dark);
    for (const bool focus : {true, false}) {
      for (const std::string& title :
           {std::string("Sawfish"), std::string(200, 'x'), std::string()}) {
        SCOPED_TRACE(testing::Message()
                     << dark << ' ' << focus << ' ' << title.size());
        const auto frame = make_frame(WindowLook::titled);
        frame->set_focus(focus);
        frame->set_title(title);
        gfx::Canvas canvas(frame->bounds());
        look::DrawContext context{.canvas = canvas,
                                  .caps = caps,
                                  .palette = palette,
                                  .text = text,
                                  .scale = 1};
        frame->draw(context);
        std::vector<gfx::GlyphRunRecord> runs;
        const gfx::DisplayListRef list = canvas.finish();
        for (const gfx::Op operation : list->ops()) {
          if (operation.code() == gfx::OpCode::draw_glyph_run) {
            runs.push_back(operation.as<gfx::GlyphRunRecord>());
          }
        }
        ASSERT_EQ(runs.size(), title.empty() ? 0U : 1U);
        for (const gfx::GlyphRunRecord& shown : runs) {
          EXPECT_EQ(shown.origin.x, 5);
          EXPECT_LT(shown.origin.y, -3);
          EXPECT_GT(shown.origin.y, -17 + 9);
          EXPECT_NEAR(shown.color.g, focus ? 1.0F : 217.0F / 255, 0.01F);
          const float end = 5 + (7 * static_cast<float>(shown.glyph_count));
          EXPECT_LE(end + 9 + 12, 248);
          EXPECT_EQ(shown.glyph_count, std::min(title.size(), std::size_t{31}));
        }
      }
    }
  }
}

TEST(SawfishWindowTest, ButtonsAnswerToAPress) {
  // What is tested: the three buttons at rest, under the mouse and pressed, and
  //   those of a window without the focus.
  // Success criteria: yellow arrows down and up and a yellow cross on a dark
  //   disk, gray ones without the focus; pressed, the light and the dark edge
  //   of the hollow change places; the mouse alone changes nothing.
  // Why it matters: it is the only answer to the click, the sign is what tells
  //   the buttons apart.
  struct Button {
    Region region;
    std::string sign;
  };
  const std::vector<Button> buttons{{.region = Region::minimize_button,
                                     .sign = ".................\n"
                                             ".................\n"
                                             ".................\n"
                                             ".................\n"
                                             ".......###.......\n"
                                             ".......###.......\n"
                                             ".......###.......\n"
                                             ".....#######.....\n"
                                             "......#####......\n"
                                             ".......###.......\n"
                                             "........#........\n"
                                             ".................\n"
                                             ".................\n"
                                             ".................\n"
                                             ".................\n"
                                             ".................\n"},
                                    {.region = Region::zoom_button,
                                     .sign = ".................\n"
                                             ".................\n"
                                             ".................\n"
                                             ".................\n"
                                             "........#........\n"
                                             ".......###.......\n"
                                             "......#####......\n"
                                             ".....#######.....\n"
                                             ".......###.......\n"
                                             ".......###.......\n"
                                             ".......###.......\n"
                                             ".................\n"
                                             ".................\n"
                                             ".................\n"
                                             ".................\n"
                                             ".................\n"},
                                    {.region = Region::close_button,
                                     .sign = ".................\n"
                                             ".................\n"
                                             ".................\n"
                                             ".................\n"
                                             ".................\n"
                                             "......##.##......\n"
                                             "......#####......\n"
                                             ".......###.......\n"
                                             "......#####......\n"
                                             "......##.##......\n"
                                             ".................\n"
                                             ".................\n"
                                             ".................\n"
                                             ".................\n"
                                             ".................\n"
                                             ".................\n"}};
  constexpr std::uint32_t yellow = 0xDCBE40;
  constexpr std::uint32_t gray = 0xA8A8A8;
  for (const Button& button : buttons) {
    SCOPED_TRACE(static_cast<int>(button.region));
    const auto frame = make_frame(WindowLook::titled);
    const test::Image rest = drawn(*frame);
    EXPECT_EQ(sign(rest, *frame, button.region, yellow), button.sign);
    frame->set_hover(button.region);
    const test::Image hovered = drawn(*frame);
    for (std::int32_t y = 0; y < rest.height(); y++) {
      for (std::int32_t x = 0; x < rest.width(); x++) {
        ASSERT_EQ(hovered.at(x, y), rest.at(x, y));
      }
    }
    frame->set_pressed(button.region, true);
    const test::Image held = drawn(*frame);
    EXPECT_EQ(sign(held, *frame, button.region, yellow), button.sign);
    // beside the disk, at the upper left and at the lower right
    const auto left =
        static_cast<std::int32_t>(frame->button_rect(button.region).x0);
    EXPECT_LT(pixel_at(held, *frame, left + 3, -14).r,
              pixel_at(rest, *frame, left + 3, -14).r - 10);
    EXPECT_GT(pixel_at(held, *frame, left + 13, -6).r,
              pixel_at(rest, *frame, left + 13, -6).r + 10);
    const auto behind = make_frame(WindowLook::titled);
    behind->set_focus(false);
    const test::Image other = drawn(*behind);
    // the hollow has some of that gray too
    EXPECT_GE(
        std::ranges::count(sign(other, *behind, button.region, gray), '#'),
        std::ranges::count(button.sign, '#'));
    EXPECT_EQ(
        std::ranges::count(sign(other, *behind, button.region, yellow), '#'),
        0);
  }
}

}  // namespace

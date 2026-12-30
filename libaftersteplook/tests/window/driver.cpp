// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libaftersteplook/afterstep_look.hpp>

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
  auto frame = aftersteplook::create_afterstep_look()->create_window_decorator(
      text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size(size);
  frame->set_focus(true);
  frame->set_title("AfterStep");
  return frame;
}

TEST(AfterstepWindowTest, HasThreeButtonsAtTheRight) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: maximize, minimize and close, 16 x 16, two
  //   pixels from each other and seven from the edge; a black line around it
  //   all, a title bar of 27 on the content and a bar of 7 below it.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-1, -28, 301, 208}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -27, 300, 0}));
  EXPECT_EQ(frame->button_rect(Region::zoom_button),
            (gfx::Rect{241, -22, 257, -6}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{259, -22, 275, -6}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{277, -22, 293, -6}));
  EXPECT_EQ(frame->region_at({249, -14}), Region::zoom_button);
  EXPECT_EQ(frame->region_at({267, -14}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({285, -14}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -14}), Region::title_bar);
  EXPECT_EQ(frame->region_at({100, 10}), Region::none);
}

TEST(AfterstepWindowTest, LeavesOutAMissingButton) {
  // What is tested: a window that cannot be closed, one that cannot be
  //   minimized, and one that cannot be resized.
  // Success criteria: it has no such button, one that cannot be resized none
  //   that maximizes, and those at its left move up.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->button_rect(Region::minimize_button),
            (gfx::Rect{277, -22, 293, -6}));
  EXPECT_EQ(open->region_at({249, -14}), Region::title_bar);
  const auto shown =
      make_frame(WindowLook::titled, WindowFlag::not_minimizable);
  EXPECT_TRUE(shown->button_rect(Region::minimize_button).is_empty());
  EXPECT_EQ(shown->button_rect(Region::zoom_button),
            (gfx::Rect{259, -22, 275, -6}));
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(fixed->button_rect(Region::minimize_button),
            (gfx::Rect{259, -22, 275, -6}));
}

TEST(AfterstepWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar, without a border, and one that
  //   cannot be resized.
  // Success criteria: a bordered window has the line and the bar below but no
  //   title bar and no buttons; a window that cannot be resized has the bar
  //   below too, as measured; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-1, -1, 301, 208}));
  EXPECT_EQ(make_frame(WindowLook::titled, WindowFlag::not_resizable)->bounds(),
            (gfx::Rect{-1, -28, 301, 208}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(AfterstepWindowTest, ResizesByTheBarBelow) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: the bar below the content resizes, its ends of 27 pixels
  //   sideways too; the areas lie in the frame's bounds and in none of the
  //   buttons or the content; none for a fixed window.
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
  EXPECT_EQ(region_at({2, 203}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({26, 203}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({28, 203}), Region::bottom_border);
  EXPECT_EQ(region_at({272, 203}), Region::bottom_border);
  EXPECT_EQ(region_at({274, 203}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({300, 207}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({-1, 100}), Region::none);
  EXPECT_EQ(region_at({150, -28}), Region::none);
  EXPECT_TRUE(frame->resize_rect().contains({299, 203}));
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
const std::vector<Place> active_places{{.x = -1, .y = -28, .color = 0x000000},
                                       {.x = -1, .y = -14, .color = 0x000000},
                                       {.x = -1, .y = 75, .color = 0x000000},
                                       {.x = -1, .y = 150, .color = 0x000000},
                                       {.x = -1, .y = 157, .color = 0x000000},
                                       {.x = 300, .y = -28, .color = 0x000000},
                                       {.x = 300, .y = -14, .color = 0x000000},
                                       {.x = 300, .y = 75, .color = 0x000000},
                                       {.x = 300, .y = 150, .color = 0x000000},
                                       {.x = 300, .y = 157, .color = 0x000000},
                                       {.x = 150, .y = -28, .color = 0x000000},
                                       {.x = 150, .y = 157, .color = 0x000000},
                                       {.x = 60, .y = -27, .color = 0x7A6754},
                                       {.x = 60, .y = -26, .color = 0x796653},
                                       {.x = 60, .y = -25, .color = 0x41362C},
                                       {.x = 60, .y = -24, .color = 0x42382D},
                                       {.x = 60, .y = -23, .color = 0x45392F},
                                       {.x = 60, .y = -22, .color = 0x473B30},
                                       {.x = 60, .y = -21, .color = 0x483D32},
                                       {.x = 60, .y = -20, .color = 0x4A3F33},
                                       {.x = 60, .y = -19, .color = 0x4C4034},
                                       {.x = 60, .y = -18, .color = 0x4E4235},
                                       {.x = 60, .y = -17, .color = 0x504337},
                                       {.x = 60, .y = -16, .color = 0x524538},
                                       {.x = 60, .y = -15, .color = 0x544739},
                                       {.x = 60, .y = -14, .color = 0x55483A},
                                       {.x = 60, .y = -13, .color = 0x584A3C},
                                       {.x = 60, .y = -12, .color = 0x5A4C3D},
                                       {.x = 60, .y = -11, .color = 0x5B4D3F},
                                       {.x = 60, .y = -10, .color = 0x5D4E40},
                                       {.x = 60, .y = -9, .color = 0x5F5041},
                                       {.x = 60, .y = -8, .color = 0x615243},
                                       {.x = 60, .y = -7, .color = 0x635444},
                                       {.x = 60, .y = -6, .color = 0x655545},
                                       {.x = 60, .y = -5, .color = 0x675646},
                                       {.x = 60, .y = -4, .color = 0x685747},
                                       {.x = 60, .y = -3, .color = 0x635344},
                                       {.x = 60, .y = -2, .color = 0x5E4E40},
                                       {.x = 60, .y = -1, .color = 0x332B23},
                                       {.x = 0, .y = -26, .color = 0x7A6754},
                                       {.x = 0, .y = -24, .color = 0x7A6754},
                                       {.x = 0, .y = -20, .color = 0x7A6754},
                                       {.x = 0, .y = -7, .color = 0x7A6754},
                                       {.x = 0, .y = -5, .color = 0x7A6754},
                                       {.x = 0, .y = -3, .color = 0x7A6754},
                                       {.x = 0, .y = -1, .color = 0x7A6754},
                                       {.x = 2, .y = -26, .color = 0x796653},
                                       {.x = 2, .y = -24, .color = 0x393027},
                                       {.x = 2, .y = -20, .color = 0x40362C},
                                       {.x = 2, .y = -7, .color = 0x594B3D},
                                       {.x = 2, .y = -5, .color = 0x5D4E40},
                                       {.x = 2, .y = -3, .color = 0x5B4C3D},
                                       {.x = 2, .y = -1, .color = 0x332B23},
                                       {.x = 120, .y = -26, .color = 0x796653},
                                       {.x = 120, .y = -24, .color = 0x4D4135},
                                       {.x = 120, .y = -20, .color = 0x55473A},
                                       {.x = 120, .y = -7, .color = 0x6E5C4B},
                                       {.x = 120, .y = -5, .color = 0x715F4D},
                                       {.x = 120, .y = -3, .color = 0x6C5A4A},
                                       {.x = 120, .y = -1, .color = 0x332B23},
                                       {.x = 235, .y = -26, .color = 0x796653},
                                       {.x = 235, .y = -24, .color = 0x615242},
                                       {.x = 235, .y = -20, .color = 0x685847},
                                       {.x = 235, .y = -7, .color = 0x816D58},
                                       {.x = 235, .y = -5, .color = 0x85705B},
                                       {.x = 235, .y = -3, .color = 0x7E6956},
                                       {.x = 235, .y = -1, .color = 0x332B23},
                                       {.x = 296, .y = -26, .color = 0x796653},
                                       {.x = 296, .y = -24, .color = 0x6B5A49},
                                       {.x = 296, .y = -20, .color = 0x73614E},
                                       {.x = 296, .y = -7, .color = 0x8C7560},
                                       {.x = 296, .y = -5, .color = 0x8F7962},
                                       {.x = 296, .y = -3, .color = 0x836F59},
                                       {.x = 296, .y = -1, .color = 0x332B23},
                                       {.x = 297, .y = -26, .color = 0x796653},
                                       {.x = 297, .y = -24, .color = 0x635444},
                                       {.x = 297, .y = -20, .color = 0x6A5A49},
                                       {.x = 297, .y = -7, .color = 0x806C57},
                                       {.x = 297, .y = -5, .color = 0x846F59},
                                       {.x = 297, .y = -3, .color = 0x86715C},
                                       {.x = 297, .y = -1, .color = 0x332B23},
                                       {.x = 298, .y = -26, .color = 0x796653},
                                       {.x = 298, .y = -24, .color = 0x5D4E3F},
                                       {.x = 298, .y = -20, .color = 0x625343},
                                       {.x = 298, .y = -7, .color = 0x756350},
                                       {.x = 298, .y = -5, .color = 0x786552},
                                       {.x = 298, .y = -3, .color = 0x7B6754},
                                       {.x = 298, .y = -1, .color = 0x191511},
                                       {.x = 299, .y = -26, .color = 0x89735E},
                                       {.x = 299, .y = -24, .color = 0x332B23},
                                       {.x = 299, .y = -20, .color = 0x332B23},
                                       {.x = 299, .y = -7, .color = 0x332B23},
                                       {.x = 299, .y = -5, .color = 0x332B23},
                                       {.x = 299, .y = -3, .color = 0x332B23},
                                       {.x = 299, .y = -1, .color = 0x332B23},
                                       {.x = 0, .y = 150, .color = 0x927B64},
                                       {.x = 0, .y = 151, .color = 0x7A6754},
                                       {.x = 0, .y = 152, .color = 0x7A6754},
                                       {.x = 0, .y = 153, .color = 0x7A6754},
                                       {.x = 0, .y = 154, .color = 0x7A6754},
                                       {.x = 0, .y = 155, .color = 0x7A6754},
                                       {.x = 0, .y = 156, .color = 0x7A6754},
                                       {.x = 2, .y = 150, .color = 0x7A6754},
                                       {.x = 2, .y = 151, .color = 0x796653},
                                       {.x = 2, .y = 152, .color = 0x43382E},
                                       {.x = 2, .y = 153, .color = 0x493D31},
                                       {.x = 2, .y = 154, .color = 0x4D4034},
                                       {.x = 2, .y = 155, .color = 0x504337},
                                       {.x = 2, .y = 156, .color = 0x332B23},
                                       {.x = 10, .y = 150, .color = 0x7A6754},
                                       {.x = 10, .y = 151, .color = 0x796653},
                                       {.x = 10, .y = 152, .color = 0x524539},
                                       {.x = 10, .y = 153, .color = 0x574A3C},
                                       {.x = 10, .y = 154, .color = 0x5A4C3D},
                                       {.x = 10, .y = 155, .color = 0x5B4C3E},
                                       {.x = 10, .y = 156, .color = 0x332B23},
                                       {.x = 25, .y = 150, .color = 0x7A6754},
                                       {.x = 25, .y = 151, .color = 0x796653},
                                       {.x = 25, .y = 152, .color = 0x5F5041},
                                       {.x = 25, .y = 153, .color = 0x645444},
                                       {.x = 25, .y = 154, .color = 0x6A5948},
                                       {.x = 25, .y = 155, .color = 0x705E4D},
                                       {.x = 25, .y = 156, .color = 0x191511},
                                       {.x = 26, .y = 150, .color = 0x8A745F},
                                       {.x = 26, .y = 151, .color = 0x89735E},
                                       {.x = 26, .y = 152, .color = 0x332B23},
                                       {.x = 26, .y = 153, .color = 0x332B23},
                                       {.x = 26, .y = 154, .color = 0x332B23},
                                       {.x = 26, .y = 155, .color = 0x332B23},
                                       {.x = 26, .y = 156, .color = 0x332B23},
                                       {.x = 27, .y = 150, .color = 0x927B64},
                                       {.x = 27, .y = 151, .color = 0x7A6754},
                                       {.x = 27, .y = 152, .color = 0x7A6754},
                                       {.x = 27, .y = 153, .color = 0x7A6754},
                                       {.x = 27, .y = 154, .color = 0x7A6754},
                                       {.x = 27, .y = 155, .color = 0x7A6754},
                                       {.x = 27, .y = 156, .color = 0x7A6754},
                                       {.x = 29, .y = 150, .color = 0x7A6754},
                                       {.x = 29, .y = 151, .color = 0x796653},
                                       {.x = 29, .y = 152, .color = 0x42372D},
                                       {.x = 29, .y = 153, .color = 0x483D31},
                                       {.x = 29, .y = 154, .color = 0x4C4034},
                                       {.x = 29, .y = 155, .color = 0x4E4235},
                                       {.x = 29, .y = 156, .color = 0x332B23},
                                       {.x = 150, .y = 150, .color = 0x7A6754},
                                       {.x = 150, .y = 151, .color = 0x796653},
                                       {.x = 150, .y = 152, .color = 0x5B4D3F},
                                       {.x = 150, .y = 153, .color = 0x615242},
                                       {.x = 150, .y = 154, .color = 0x625343},
                                       {.x = 150, .y = 155, .color = 0x615143},
                                       {.x = 150, .y = 156, .color = 0x332B23},
                                       {.x = 271, .y = 150, .color = 0x7A6754},
                                       {.x = 271, .y = 151, .color = 0x796653},
                                       {.x = 271, .y = 152, .color = 0x635444},
                                       {.x = 271, .y = 153, .color = 0x685848},
                                       {.x = 271, .y = 154, .color = 0x6E5D4B},
                                       {.x = 271, .y = 155, .color = 0x74614F},
                                       {.x = 271, .y = 156, .color = 0x191511},
                                       {.x = 272, .y = 150, .color = 0x8A745F},
                                       {.x = 272, .y = 151, .color = 0x89735E},
                                       {.x = 272, .y = 152, .color = 0x332B23},
                                       {.x = 272, .y = 153, .color = 0x332B23},
                                       {.x = 272, .y = 154, .color = 0x332B23},
                                       {.x = 272, .y = 155, .color = 0x332B23},
                                       {.x = 272, .y = 156, .color = 0x332B23},
                                       {.x = 273, .y = 150, .color = 0x927B64},
                                       {.x = 273, .y = 151, .color = 0x7A6754},
                                       {.x = 273, .y = 152, .color = 0x7A6754},
                                       {.x = 273, .y = 153, .color = 0x7A6754},
                                       {.x = 273, .y = 154, .color = 0x7A6754},
                                       {.x = 273, .y = 155, .color = 0x7A6754},
                                       {.x = 273, .y = 156, .color = 0x7A6754},
                                       {.x = 274, .y = 150, .color = 0x7A6754},
                                       {.x = 274, .y = 151, .color = 0x917A63},
                                       {.x = 274, .y = 152, .color = 0x5D4E40},
                                       {.x = 274, .y = 153, .color = 0x463C30},
                                       {.x = 274, .y = 154, .color = 0x55473A},
                                       {.x = 274, .y = 155, .color = 0x635444},
                                       {.x = 274, .y = 156, .color = 0x8A745F},
                                       {.x = 290, .y = 150, .color = 0x7A6754},
                                       {.x = 290, .y = 151, .color = 0x796653},
                                       {.x = 290, .y = 152, .color = 0x5F5042},
                                       {.x = 290, .y = 153, .color = 0x655545},
                                       {.x = 290, .y = 154, .color = 0x655545},
                                       {.x = 290, .y = 155, .color = 0x655545},
                                       {.x = 290, .y = 156, .color = 0x332B23},
                                       {.x = 298, .y = 150, .color = 0x7A6754},
                                       {.x = 298, .y = 151, .color = 0x796653},
                                       {.x = 298, .y = 152, .color = 0x5F5041},
                                       {.x = 298, .y = 153, .color = 0x645444},
                                       {.x = 298, .y = 154, .color = 0x6A5948},
                                       {.x = 298, .y = 155, .color = 0x705E4D},
                                       {.x = 298, .y = 156, .color = 0x191511},
                                       {.x = 299, .y = 150, .color = 0x8A745F},
                                       {.x = 299, .y = 151, .color = 0x89735E},
                                       {.x = 299, .y = 152, .color = 0x332B23},
                                       {.x = 299, .y = 153, .color = 0x332B23},
                                       {.x = 299, .y = 154, .color = 0x332B23},
                                       {.x = 299, .y = 155, .color = 0x332B23},
                                       {.x = 299, .y = 156, .color = 0x332B23}};
const std::vector<Place> inactive_places{
    {.x = -1, .y = -28, .color = 0x000000},
    {.x = -1, .y = -14, .color = 0x000000},
    {.x = -1, .y = 75, .color = 0x000000},
    {.x = -1, .y = 150, .color = 0x000000},
    {.x = -1, .y = 157, .color = 0x000000},
    {.x = 300, .y = -28, .color = 0x000000},
    {.x = 300, .y = -14, .color = 0x000000},
    {.x = 300, .y = 75, .color = 0x000000},
    {.x = 300, .y = 150, .color = 0x000000},
    {.x = 300, .y = 157, .color = 0x000000},
    {.x = 150, .y = -28, .color = 0x000000},
    {.x = 150, .y = 157, .color = 0x000000},
    {.x = 60, .y = -27, .color = 0x6E6D7A},
    {.x = 60, .y = -26, .color = 0x6D6C79},
    {.x = 60, .y = -25, .color = 0x3B3941},
    {.x = 60, .y = -24, .color = 0x3C3B42},
    {.x = 60, .y = -23, .color = 0x3D3D45},
    {.x = 60, .y = -22, .color = 0x403E47},
    {.x = 60, .y = -21, .color = 0x414048},
    {.x = 60, .y = -20, .color = 0x43424A},
    {.x = 60, .y = -19, .color = 0x44434C},
    {.x = 60, .y = -18, .color = 0x46454E},
    {.x = 60, .y = -17, .color = 0x484750},
    {.x = 60, .y = -16, .color = 0x4A4952},
    {.x = 60, .y = -15, .color = 0x4C4A54},
    {.x = 60, .y = -14, .color = 0x4D4C55},
    {.x = 60, .y = -13, .color = 0x4F4E58},
    {.x = 60, .y = -12, .color = 0x514F5A},
    {.x = 60, .y = -11, .color = 0x52515B},
    {.x = 60, .y = -10, .color = 0x54535D},
    {.x = 60, .y = -9, .color = 0x55545F},
    {.x = 60, .y = -8, .color = 0x585661},
    {.x = 60, .y = -7, .color = 0x595863},
    {.x = 60, .y = -6, .color = 0x5B5A65},
    {.x = 60, .y = -5, .color = 0x5D5B67},
    {.x = 60, .y = -4, .color = 0x5D5C68},
    {.x = 60, .y = -3, .color = 0x595863},
    {.x = 60, .y = -2, .color = 0x54535E},
    {.x = 60, .y = -1, .color = 0x2E2D33},
    {.x = 0, .y = -26, .color = 0x6E6D7A},
    {.x = 0, .y = -24, .color = 0x6E6D7A},
    {.x = 0, .y = -20, .color = 0x6E6D7A},
    {.x = 0, .y = -7, .color = 0x6E6D7A},
    {.x = 0, .y = -5, .color = 0x6E6D7A},
    {.x = 0, .y = -3, .color = 0x6E6D7A},
    {.x = 0, .y = -1, .color = 0x6E6D7A},
    {.x = 2, .y = -26, .color = 0x6D6C79},
    {.x = 2, .y = -24, .color = 0x333239},
    {.x = 2, .y = -20, .color = 0x3A3940},
    {.x = 2, .y = -7, .color = 0x504F59},
    {.x = 2, .y = -5, .color = 0x54525D},
    {.x = 2, .y = -3, .color = 0x51505B},
    {.x = 2, .y = -1, .color = 0x2E2D33},
    {.x = 120, .y = -26, .color = 0x6D6C79},
    {.x = 120, .y = -24, .color = 0x45444D},
    {.x = 120, .y = -20, .color = 0x4C4A55},
    {.x = 120, .y = -7, .color = 0x63616E},
    {.x = 120, .y = -5, .color = 0x666471},
    {.x = 120, .y = -3, .color = 0x615F6C},
    {.x = 120, .y = -1, .color = 0x2E2D33},
    {.x = 235, .y = -26, .color = 0x6D6C79},
    {.x = 235, .y = -24, .color = 0x575561},
    {.x = 235, .y = -20, .color = 0x5E5C68},
    {.x = 235, .y = -7, .color = 0x747281},
    {.x = 235, .y = -5, .color = 0x787585},
    {.x = 235, .y = -3, .color = 0x716F7E},
    {.x = 235, .y = -1, .color = 0x2E2D33},
    {.x = 296, .y = -26, .color = 0x6D6C79},
    {.x = 296, .y = -24, .color = 0x615F6B},
    {.x = 296, .y = -20, .color = 0x676673},
    {.x = 296, .y = -7, .color = 0x7E7C8C},
    {.x = 296, .y = -5, .color = 0x817F8F},
    {.x = 296, .y = -3, .color = 0x767483},
    {.x = 296, .y = -1, .color = 0x2E2D33},
    {.x = 297, .y = -26, .color = 0x6D6C79},
    {.x = 297, .y = -24, .color = 0x595863},
    {.x = 297, .y = -20, .color = 0x5F5D6A},
    {.x = 297, .y = -7, .color = 0x737180},
    {.x = 297, .y = -5, .color = 0x767484},
    {.x = 297, .y = -3, .color = 0x797886},
    {.x = 297, .y = -1, .color = 0x2E2D33},
    {.x = 298, .y = -26, .color = 0x6D6C79},
    {.x = 298, .y = -24, .color = 0x54525D},
    {.x = 298, .y = -20, .color = 0x595762},
    {.x = 298, .y = -7, .color = 0x696875},
    {.x = 298, .y = -5, .color = 0x6C6A78},
    {.x = 298, .y = -3, .color = 0x6F6D7B},
    {.x = 298, .y = -1, .color = 0x171619},
    {.x = 299, .y = -26, .color = 0x7B7A89},
    {.x = 299, .y = -24, .color = 0x2E2D33},
    {.x = 299, .y = -20, .color = 0x2E2D33},
    {.x = 299, .y = -7, .color = 0x2E2D33},
    {.x = 299, .y = -5, .color = 0x2E2D33},
    {.x = 299, .y = -3, .color = 0x2E2D33},
    {.x = 299, .y = -1, .color = 0x2E2D33},
    {.x = 0, .y = 150, .color = 0x848292},
    {.x = 0, .y = 151, .color = 0x6E6D7A},
    {.x = 0, .y = 152, .color = 0x6E6D7A},
    {.x = 0, .y = 153, .color = 0x6E6D7A},
    {.x = 0, .y = 154, .color = 0x6E6D7A},
    {.x = 0, .y = 155, .color = 0x6E6D7A},
    {.x = 0, .y = 156, .color = 0x6E6D7A},
    {.x = 2, .y = 150, .color = 0x6E6D7A},
    {.x = 2, .y = 151, .color = 0x6D6C79},
    {.x = 2, .y = 152, .color = 0x3D3B43},
    {.x = 2, .y = 153, .color = 0x414049},
    {.x = 2, .y = 154, .color = 0x45444D},
    {.x = 2, .y = 155, .color = 0x484650},
    {.x = 2, .y = 156, .color = 0x2E2D33},
    {.x = 10, .y = 150, .color = 0x6E6D7A},
    {.x = 10, .y = 151, .color = 0x6D6C79},
    {.x = 10, .y = 152, .color = 0x4A4952},
    {.x = 10, .y = 153, .color = 0x4F4E57},
    {.x = 10, .y = 154, .color = 0x514F5A},
    {.x = 10, .y = 155, .color = 0x51505B},
    {.x = 10, .y = 156, .color = 0x2E2D33},
    {.x = 25, .y = 150, .color = 0x6E6D7A},
    {.x = 25, .y = 151, .color = 0x6D6C79},
    {.x = 25, .y = 152, .color = 0x56545F},
    {.x = 25, .y = 153, .color = 0x5A5964},
    {.x = 25, .y = 154, .color = 0x5F5D6A},
    {.x = 25, .y = 155, .color = 0x656370},
    {.x = 25, .y = 156, .color = 0x171619},
    {.x = 26, .y = 150, .color = 0x7C7B8A},
    {.x = 26, .y = 151, .color = 0x7B7A89},
    {.x = 26, .y = 152, .color = 0x2E2D33},
    {.x = 26, .y = 153, .color = 0x2E2D33},
    {.x = 26, .y = 154, .color = 0x2E2D33},
    {.x = 26, .y = 155, .color = 0x2E2D33},
    {.x = 26, .y = 156, .color = 0x2E2D33},
    {.x = 27, .y = 150, .color = 0x848292},
    {.x = 27, .y = 151, .color = 0x6E6D7A},
    {.x = 27, .y = 152, .color = 0x6E6D7A},
    {.x = 27, .y = 153, .color = 0x6E6D7A},
    {.x = 27, .y = 154, .color = 0x6E6D7A},
    {.x = 27, .y = 155, .color = 0x6E6D7A},
    {.x = 27, .y = 156, .color = 0x6E6D7A},
    {.x = 29, .y = 150, .color = 0x6E6D7A},
    {.x = 29, .y = 151, .color = 0x6D6C79},
    {.x = 29, .y = 152, .color = 0x3B3A42},
    {.x = 29, .y = 153, .color = 0x414048},
    {.x = 29, .y = 154, .color = 0x44434C},
    {.x = 29, .y = 155, .color = 0x46454E},
    {.x = 29, .y = 156, .color = 0x2E2D33},
    {.x = 150, .y = 150, .color = 0x6E6D7A},
    {.x = 150, .y = 151, .color = 0x6D6C79},
    {.x = 150, .y = 152, .color = 0x52515B},
    {.x = 150, .y = 153, .color = 0x575661},
    {.x = 150, .y = 154, .color = 0x585762},
    {.x = 150, .y = 155, .color = 0x575661},
    {.x = 150, .y = 156, .color = 0x2E2D33},
    {.x = 271, .y = 150, .color = 0x6E6D7A},
    {.x = 271, .y = 151, .color = 0x6D6C79},
    {.x = 271, .y = 152, .color = 0x595863},
    {.x = 271, .y = 153, .color = 0x5E5D68},
    {.x = 271, .y = 154, .color = 0x63626E},
    {.x = 271, .y = 155, .color = 0x686774},
    {.x = 271, .y = 156, .color = 0x171619},
    {.x = 272, .y = 150, .color = 0x7C7B8A},
    {.x = 272, .y = 151, .color = 0x7B7A89},
    {.x = 272, .y = 152, .color = 0x2E2D33},
    {.x = 272, .y = 153, .color = 0x2E2D33},
    {.x = 272, .y = 154, .color = 0x2E2D33},
    {.x = 272, .y = 155, .color = 0x2E2D33},
    {.x = 272, .y = 156, .color = 0x2E2D33},
    {.x = 273, .y = 150, .color = 0x848292},
    {.x = 273, .y = 151, .color = 0x6E6D7A},
    {.x = 273, .y = 152, .color = 0x6E6D7A},
    {.x = 273, .y = 153, .color = 0x6E6D7A},
    {.x = 273, .y = 154, .color = 0x6E6D7A},
    {.x = 273, .y = 155, .color = 0x6E6D7A},
    {.x = 273, .y = 156, .color = 0x6E6D7A},
    {.x = 274, .y = 150, .color = 0x6E6D7A},
    {.x = 274, .y = 151, .color = 0x838191},
    {.x = 274, .y = 152, .color = 0x53525D},
    {.x = 274, .y = 153, .color = 0x3F3F46},
    {.x = 274, .y = 154, .color = 0x4D4C55},
    {.x = 274, .y = 155, .color = 0x595863},
    {.x = 274, .y = 156, .color = 0x7C7B8A},
    {.x = 290, .y = 150, .color = 0x6E6D7A},
    {.x = 290, .y = 151, .color = 0x6D6C79},
    {.x = 290, .y = 152, .color = 0x56555F},
    {.x = 290, .y = 153, .color = 0x5B5A65},
    {.x = 290, .y = 154, .color = 0x5C5A65},
    {.x = 290, .y = 155, .color = 0x5A5965},
    {.x = 290, .y = 156, .color = 0x2E2D33},
    {.x = 298, .y = 150, .color = 0x6E6D7A},
    {.x = 298, .y = 151, .color = 0x6D6C79},
    {.x = 298, .y = 152, .color = 0x56545F},
    {.x = 298, .y = 153, .color = 0x5A5964},
    {.x = 298, .y = 154, .color = 0x5F5D6A},
    {.x = 298, .y = 155, .color = 0x656370},
    {.x = 298, .y = 156, .color = 0x171619},
    {.x = 299, .y = 150, .color = 0x7C7B8A},
    {.x = 299, .y = 151, .color = 0x7B7A89},
    {.x = 299, .y = 152, .color = 0x2E2D33},
    {.x = 299, .y = 153, .color = 0x2E2D33},
    {.x = 299, .y = 154, .color = 0x2E2D33},
    {.x = 299, .y = 155, .color = 0x2E2D33},
    {.x = 299, .y = 156, .color = 0x2E2D33}};

test::Image drawn(
    look::WindowDecorator& frame,
    const look::Palette& palette = aftersteplook::afterstep_palette(false)) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  look::DrawContext context{.canvas = canvas,
                            .caps = caps,
                            .palette = palette,
                            .text = text::TextSystem::get_default(),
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
  // AfterStep dithers its surfaces
  constexpr int tolerance = 4;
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
    for (std::int32_t x = 0; x < 16; x++) {
      rows +=
          is_near(pixel_at(image, frame, left + x, top + y), color) ? '#' : '.';
    }
    rows += '\n';
  }
  return rows;
}

TEST(AfterstepWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the frame of a window of 300 x 150 with and without the
  //   focus, rendered, at places of its lines, its title bar, its buttons and
  //   the bar below.
  // Success criteria: the measured colors: brown with the focus and violet
  //   without it, both lighter to the lower right corner, with bright edges at
  //   the left and above and dark ones on the other sides; the content is left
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

TEST(AfterstepWindowTest, WritesTheTitleBesideTheButtons) {
  // What is tested: the places and the colors of the title, short and too long
  //   for its bar, with and without the focus, in light and in dark colors,
  //   with a font of known width.
  // Success criteria: it ends before the button that maximizes; with the focus
  //   white with a pale copy further up and to the left, without it light gray
  //   with a dark shadow a pixel further down and to the right; a long one is
  //   cut.
  // Why it matters: the title is how one finds a window; one that ran under the
  //   buttons could not be read.
  const SevenWideText text;
  const gfx::extension::Caps caps;
  for (const bool dark : {false, true}) {
    const look::Palette palette = aftersteplook::afterstep_palette(dark);
    for (const bool focus : {true, false}) {
      for (const std::string& title :
           {std::string("AfterStep"), std::string(200, 'x')}) {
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
        ASSERT_EQ(runs.size(), 2U);
        const gfx::GlyphRunRecord& behind = runs.front();
        const gfx::GlyphRunRecord& shown = runs.back();
        const float end =
            shown.origin.x + (7 * static_cast<float>(shown.glyph_count));
        EXPECT_LE(end, 241);
        EXPECT_GT(end, 241 - 7);
        EXPECT_LT(shown.origin.y, -4);
        EXPECT_GT(shown.origin.y, -27 + 11);
        const float moved = focus ? -3 : 1;
        EXPECT_EQ(behind.origin.x, shown.origin.x + moved);
        EXPECT_EQ(behind.origin.y, shown.origin.y + moved);
        EXPECT_NEAR(shown.color.g, focus ? 248.0F / 255 : 230.0F / 255, 0.01F);
        if (focus) {
          EXPECT_LT(behind.color.a, 0.5F);
        } else {
          EXPECT_LT(behind.color.g, 0.25F);
        }
      }
    }
  }
}

TEST(AfterstepWindowTest, ButtonsAnswerToAPress) {
  // What is tested: the three buttons at rest, under the mouse and pressed, and
  //   their signs on a yellow title bar.
  // Success criteria: the measured pixels: a black sign with a light shadow and
  //   nothing around it; pressed, the button gets lighter from the left to the
  //   right and the sign moves by two pixels and loses its shadow; the mouse
  //   alone changes nothing.
  // Why it matters: it is the only answer to the click, the sign is what tells
  //   the buttons apart.
  struct Button {
    Region region;
    std::string sign;
    std::string held;
  };
  const std::vector<Button> buttons{{.region = Region::zoom_button,
                                     .sign = "................\n"
                                             "...###########..\n"
                                             "...###########..\n"
                                             "...###########..\n"
                                             "...#.........#..\n"
                                             "...#.........#..\n"
                                             ".########....#..\n"
                                             ".########....#..\n"
                                             ".#......#....#..\n"
                                             ".#......#....#..\n"
                                             ".#......#....#..\n"
                                             ".#......######..\n"
                                             ".#......#.......\n"
                                             ".########.......\n"
                                             "................\n"
                                             "................\n",
                                     .held = "................\n"
                                             "................\n"
                                             "................\n"
                                             ".....###########\n"
                                             ".....###########\n"
                                             ".....###########\n"
                                             ".....#.........#\n"
                                             ".....#.........#\n"
                                             "...########....#\n"
                                             "...########....#\n"
                                             "...#......#....#\n"
                                             "...#......#....#\n"
                                             "...#......#....#\n"
                                             "...#......######\n"
                                             "...#......#.....\n"
                                             "...########.....\n"},
                                    {.region = Region::minimize_button,
                                     .sign = "................\n"
                                             "................\n"
                                             "...#########....\n"
                                             "..###########...\n"
                                             "...#########....\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n",
                                     .held = "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             ".....#########..\n"
                                             "....###########.\n"
                                             ".....#########..\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"},
                                    {.region = Region::close_button,
                                     .sign = "................\n"
                                             "................\n"
                                             "..##.......##...\n"
                                             "..###.....###...\n"
                                             "...###...###....\n"
                                             "....###.###.....\n"
                                             ".....#####......\n"
                                             "......###.......\n"
                                             ".....#####......\n"
                                             "....###.###.....\n"
                                             "...###...###....\n"
                                             "..###.....###...\n"
                                             "..##.......##...\n"
                                             "................\n"
                                             "................\n"
                                             "................\n",
                                     .held = "................\n"
                                             "................\n"
                                             "................\n"
                                             "................\n"
                                             "....##.......##.\n"
                                             "....###.....###.\n"
                                             ".....###...###..\n"
                                             "......###.###...\n"
                                             ".......#####....\n"
                                             "........###.....\n"
                                             ".......#####....\n"
                                             "......###.###...\n"
                                             ".....###...###..\n"
                                             "....###.....###.\n"
                                             "....##.......##.\n"
                                             "................\n"}};
  constexpr std::uint32_t light = 0xE6E6E6;
  const look::Palette yellow =
      aftersteplook::afterstep_palette(false, gfx::Color{1, 0.88F, 0, 1});
  for (const Button& button : buttons) {
    SCOPED_TRACE(static_cast<int>(button.region));
    const auto frame = make_frame(WindowLook::titled);
    const std::string shadow =
        sign(drawn(*frame), *frame, button.region, light);
    EXPECT_GT(std::ranges::count(shadow, '#'), 10);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, 0x000000),
              button.sign);
    EXPECT_EQ(sign(drawn(*frame, yellow), *frame, button.region, 0x000000),
              button.sign);
    frame->set_hover(button.region);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, 0x000000),
              button.sign);
    frame->set_pressed(button.region, true);
    const test::Image held = drawn(*frame);
    EXPECT_EQ(sign(held, *frame, button.region, 0x000000), button.held);
    EXPECT_EQ(std::ranges::count(sign(held, *frame, button.region, light), '#'),
              0);
    // the ends of the lowest row, where no sign is
    const auto left =
        static_cast<std::int32_t>(frame->button_rect(button.region).x0);
    EXPECT_TRUE(is_near(pixel_at(held, *frame, left, -22), 0x665646));
    EXPECT_TRUE(is_near(pixel_at(held, *frame, left + 15, -22), 0x957E66));
  }
}

}  // namespace

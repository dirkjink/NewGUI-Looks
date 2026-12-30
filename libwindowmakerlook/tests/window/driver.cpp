// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowmakerlook/windowmaker_look.hpp>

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
  auto frame =
      windowmakerlook::create_windowmaker_look()->create_window_decorator(
          text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size(size);
  frame->set_focus(true);
  frame->set_title("Window Maker");
  return frame;
}

TEST(WindowMakerWindowTest, HasAButtonAtEachEndOfItsTitleBar) {
  // What is tested: the frame of a titled window 300 wide: its title bar and
  //   where its buttons are, by button_rect() and region_at().
  // Success criteria: as measured: minimize at the left end, close at the right
  //   one, 22 x 22, none that maximizes; a black line around it all, a title
  //   bar of 22 with a line below it and a bar of 8 below the content.
  // Why it matters: the drawing, the clicks and the application's own layout
  //   have to agree on where a button is.
  const auto frame = make_frame(WindowLook::titled);
  EXPECT_EQ(frame->bounds(), (gfx::Rect{-1, -24, 301, 209}));
  EXPECT_EQ(frame->title_bar_rect(), (gfx::Rect{0, -23, 300, -1}));
  EXPECT_EQ(frame->button_rect(Region::minimize_button),
            (gfx::Rect{0, -23, 22, -1}));
  EXPECT_EQ(frame->button_rect(Region::close_button),
            (gfx::Rect{278, -23, 300, -1}));
  EXPECT_TRUE(frame->button_rect(Region::zoom_button).is_empty());
  EXPECT_EQ(frame->region_at({10, -10}), Region::minimize_button);
  EXPECT_EQ(frame->region_at({290, -10}), Region::close_button);
  EXPECT_EQ(frame->region_at({100, -10}), Region::title_bar);
  EXPECT_EQ(frame->region_at({150, 100}), Region::none);
}

TEST(WindowMakerWindowTest, LeavesOutAMissingButton) {
  // What is tested: a window that cannot be closed and one that cannot be
  //   minimized.
  // Success criteria: it has no such button, the title bar goes on in its
  //   place, and the other button stays where it is.
  // Why it matters: a gap would look like a button that failed to draw.
  const auto open = make_frame(WindowLook::titled, WindowFlag::not_closable);
  EXPECT_TRUE(open->button_rect(Region::close_button).is_empty());
  EXPECT_EQ(open->region_at({290, -10}), Region::title_bar);
  EXPECT_EQ(open->button_rect(Region::minimize_button),
            (gfx::Rect{0, -23, 22, -1}));
  const auto shown =
      make_frame(WindowLook::titled, WindowFlag::not_minimizable);
  EXPECT_TRUE(shown->button_rect(Region::minimize_button).is_empty());
  EXPECT_EQ(shown->region_at({10, -10}), Region::title_bar);
}

TEST(WindowMakerWindowTest, FramesWindowsByTheirLook) {
  // What is tested: windows without a title bar, without a border, and one that
  //   cannot be resized.
  // Success criteria: a bordered window has the line and the bar below but no
  //   title bar and no buttons; a window that cannot be resized has no bar
  //   below; one without border has no frame at all.
  // Why it matters: menus and tool tips are windows without border; a frame
  //   around them would show in every application.
  const auto bordered = make_frame(WindowLook::bordered);
  EXPECT_TRUE(bordered->title_bar_rect().is_empty());
  EXPECT_TRUE(bordered->button_rect(Region::close_button).is_empty());
  EXPECT_FALSE(bordered->footprint().empty());
  EXPECT_EQ(bordered->bounds(), (gfx::Rect{-1, -1, 301, 209}));
  EXPECT_EQ(make_frame(WindowLook::titled, WindowFlag::not_resizable)->bounds(),
            (gfx::Rect{-1, -24, 301, 201}));
  const auto bare = make_frame(WindowLook::no_border);
  EXPECT_TRUE(bare->footprint().empty());
  EXPECT_EQ(bare->bounds(), (gfx::Rect{0, 0, 300, 200}));
}

TEST(WindowMakerWindowTest, ResizesByTheBarBelow) {
  // What is tested: resize_areas() and resize_rect() of a resizable window, of
  //   a very small one and of one that is not resizable.
  // Success criteria: the bar below the content resizes, its ends of 28 pixels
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
      for (const Region button :
           {Region::close_button, Region::minimize_button}) {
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
  EXPECT_EQ(region_at({2, 204}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({27, 204}), Region::left_bottom_corner);
  EXPECT_EQ(region_at({29, 204}), Region::bottom_border);
  EXPECT_EQ(region_at({270, 204}), Region::bottom_border);
  EXPECT_EQ(region_at({273, 204}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({300, 208}), Region::right_bottom_corner);
  EXPECT_EQ(region_at({-1, 100}), Region::none);
  EXPECT_EQ(region_at({150, -24}), Region::none);
  EXPECT_TRUE(frame->resize_rect().contains({299, 204}));
  const auto fixed = make_frame(WindowLook::titled, WindowFlag::not_resizable);
  EXPECT_TRUE(fixed->resize_areas().empty());
  EXPECT_TRUE(fixed->resize_rect().is_empty());
}

// What the frame must leave as it was
constexpr std::uint32_t outside = 0x404040;

// A pixel of the original's frame around a window of 640 x 310, counted from
// the content.
struct Place {
  std::int32_t x = 0;
  std::int32_t y = 0;
  std::uint32_t color = 0;
};

// With the focus and without it, as measured
const std::vector<Place> active_places{{.x = -1, .y = -24, .color = 0x000000},
                                       {.x = 320, .y = -24, .color = 0x000000},
                                       {.x = 640, .y = -24, .color = 0x000000},
                                       {.x = -1, .y = -10, .color = 0x000000},
                                       {.x = 640, .y = -10, .color = 0x000000},
                                       {.x = -1, .y = 100, .color = 0x000000},
                                       {.x = 640, .y = 100, .color = 0x000000},
                                       {.x = 300, .y = -1, .color = 0x000000},
                                       {.x = 0, .y = -23, .color = 0xB25869},
                                       {.x = 0, .y = -22, .color = 0xB25869},
                                       {.x = 0, .y = -12, .color = 0xBA586B},
                                       {.x = 0, .y = -3, .color = 0xC1596D},
                                       {.x = 0, .y = -2, .color = 0x9A3145},
                                       {.x = 1, .y = -23, .color = 0xB25869},
                                       {.x = 1, .y = -22, .color = 0x620819},
                                       {.x = 1, .y = -12, .color = 0x6A081B},
                                       {.x = 1, .y = -3, .color = 0x71091D},
                                       {.x = 1, .y = -2, .color = 0x4A0000},
                                       {.x = 3, .y = -23, .color = 0xB25869},
                                       {.x = 3, .y = -22, .color = 0x620819},
                                       {.x = 3, .y = -12, .color = 0x6A081B},
                                       {.x = 3, .y = -3, .color = 0x71091D},
                                       {.x = 3, .y = -2, .color = 0x4A0000},
                                       {.x = 20, .y = -23, .color = 0xB25869},
                                       {.x = 20, .y = -22, .color = 0x630819},
                                       {.x = 20, .y = -12, .color = 0x6B081B},
                                       {.x = 20, .y = -3, .color = 0x72091D},
                                       {.x = 20, .y = -2, .color = 0x4B0000},
                                       {.x = 21, .y = -23, .color = 0x8A3041},
                                       {.x = 21, .y = -22, .color = 0x3B0000},
                                       {.x = 21, .y = -12, .color = 0x430000},
                                       {.x = 21, .y = -3, .color = 0x4A0000},
                                       {.x = 21, .y = -2, .color = 0x4B0000},
                                       {.x = 23, .y = -23, .color = 0xB25869},
                                       {.x = 23, .y = -22, .color = 0xB35869},
                                       {.x = 23, .y = -12, .color = 0xBB586B},
                                       {.x = 23, .y = -3, .color = 0xC2596D},
                                       {.x = 23, .y = -2, .color = 0x9B3145},
                                       {.x = 24, .y = -23, .color = 0xB25869},
                                       {.x = 24, .y = -22, .color = 0x630819},
                                       {.x = 24, .y = -12, .color = 0x6B081B},
                                       {.x = 24, .y = -3, .color = 0x72091D},
                                       {.x = 24, .y = -2, .color = 0x4B0000},
                                       {.x = 130, .y = -23, .color = 0xB55869},
                                       {.x = 130, .y = -22, .color = 0x66081A},
                                       {.x = 130, .y = -12, .color = 0x6E091C},
                                       {.x = 130, .y = -3, .color = 0x75091D},
                                       {.x = 130, .y = -2, .color = 0x4E0000},
                                       {.x = 400, .y = -23, .color = 0xBC586B},
                                       {.x = 400, .y = -22, .color = 0x6D091C},
                                       {.x = 400, .y = -12, .color = 0x75091E},
                                       {.x = 400, .y = -3, .color = 0x7C0A1F},
                                       {.x = 400, .y = -2, .color = 0x550000},
                                       {.x = 616, .y = -23, .color = 0x9A3145},
                                       {.x = 616, .y = -22, .color = 0x4B0000},
                                       {.x = 616, .y = -12, .color = 0x530000},
                                       {.x = 616, .y = -3, .color = 0x5A0000},
                                       {.x = 616, .y = -2, .color = 0x5B0000},
                                       {.x = 617, .y = -23, .color = 0x000000},
                                       {.x = 617, .y = -22, .color = 0x000000},
                                       {.x = 617, .y = -12, .color = 0x000000},
                                       {.x = 617, .y = -3, .color = 0x000000},
                                       {.x = 617, .y = -2, .color = 0x000000},
                                       {.x = 619, .y = -23, .color = 0xC2596D},
                                       {.x = 619, .y = -22, .color = 0x73091D},
                                       {.x = 619, .y = -12, .color = 0x7B0A1F},
                                       {.x = 619, .y = -3, .color = 0x820A21},
                                       {.x = 619, .y = -2, .color = 0x5B0000},
                                       {.x = 630, .y = -23, .color = 0xC3596D},
                                       {.x = 630, .y = -22, .color = 0x73091D},
                                       {.x = 630, .y = -12, .color = 0xFFFFFF},
                                       {.x = 630, .y = -3, .color = 0x830A21},
                                       {.x = 630, .y = -2, .color = 0x5B0000},
                                       {.x = 638, .y = -23, .color = 0xC3596D},
                                       {.x = 638, .y = -22, .color = 0x74091D},
                                       {.x = 638, .y = -12, .color = 0x7C0A1F},
                                       {.x = 638, .y = -3, .color = 0x830A21},
                                       {.x = 638, .y = -2, .color = 0x5C0000},
                                       {.x = 639, .y = -23, .color = 0x9B3145},
                                       {.x = 639, .y = -22, .color = 0x4C0000},
                                       {.x = 639, .y = -12, .color = 0x540000},
                                       {.x = 639, .y = -3, .color = 0x5B0000},
                                       {.x = 639, .y = -2, .color = 0x5C0000},
                                       {.x = 22, .y = -10, .color = 0x000000},
                                       {.x = 618, .y = -10, .color = 0xCD5A6F},
                                       {.x = 0, .y = 310, .color = 0x544E46},
                                       {.x = 0, .y = 311, .color = 0xFFEDD7},
                                       {.x = 0, .y = 312, .color = 0xA99D8E},
                                       {.x = 0, .y = 317, .color = 0xA99D8E},
                                       {.x = 27, .y = 310, .color = 0x544E46},
                                       {.x = 27, .y = 311, .color = 0xFFEDD7},
                                       {.x = 27, .y = 312, .color = 0xA99D8E},
                                       {.x = 27, .y = 317, .color = 0xA99D8E},
                                       {.x = 28, .y = 310, .color = 0x544E46},
                                       {.x = 28, .y = 311, .color = 0xFFEDD7},
                                       {.x = 28, .y = 312, .color = 0x544E46},
                                       {.x = 28, .y = 317, .color = 0x544E46},
                                       {.x = 29, .y = 310, .color = 0x544E46},
                                       {.x = 29, .y = 311, .color = 0xFFEDD7},
                                       {.x = 29, .y = 312, .color = 0xFFEDD7},
                                       {.x = 29, .y = 317, .color = 0xFFEDD7},
                                       {.x = 30, .y = 310, .color = 0x544E46},
                                       {.x = 30, .y = 311, .color = 0xFFEDD7},
                                       {.x = 30, .y = 312, .color = 0xA99D8E},
                                       {.x = 30, .y = 317, .color = 0xA99D8E},
                                       {.x = 300, .y = 310, .color = 0x544E46},
                                       {.x = 300, .y = 311, .color = 0xFFEDD7},
                                       {.x = 300, .y = 312, .color = 0xA99D8E},
                                       {.x = 300, .y = 317, .color = 0xA99D8E},
                                       {.x = 609, .y = 310, .color = 0x544E46},
                                       {.x = 609, .y = 311, .color = 0xFFEDD7},
                                       {.x = 609, .y = 312, .color = 0xA99D8E},
                                       {.x = 609, .y = 317, .color = 0xA99D8E},
                                       {.x = 610, .y = 310, .color = 0x544E46},
                                       {.x = 610, .y = 311, .color = 0xFFEDD7},
                                       {.x = 610, .y = 312, .color = 0x544E46},
                                       {.x = 610, .y = 317, .color = 0x544E46},
                                       {.x = 611, .y = 310, .color = 0x544E46},
                                       {.x = 611, .y = 311, .color = 0xFFEDD7},
                                       {.x = 611, .y = 312, .color = 0xFFEDD7},
                                       {.x = 611, .y = 317, .color = 0xFFEDD7},
                                       {.x = 612, .y = 310, .color = 0x544E46},
                                       {.x = 612, .y = 311, .color = 0xFFEDD7},
                                       {.x = 612, .y = 312, .color = 0xA99D8E},
                                       {.x = 612, .y = 317, .color = 0xA99D8E},
                                       {.x = 639, .y = 310, .color = 0x544E46},
                                       {.x = 639, .y = 311, .color = 0xFFEDD7},
                                       {.x = 639, .y = 312, .color = 0xA99D8E},
                                       {.x = 639, .y = 317, .color = 0xA99D8E},
                                       {.x = -1, .y = 314, .color = 0x000000},
                                       {.x = 640, .y = 314, .color = 0x000000},
                                       {.x = 300, .y = 318, .color = 0x000000}};
const std::vector<Place> inactive_places{
    {.x = -1, .y = -24, .color = 0x000000},
    {.x = 320, .y = -24, .color = 0x000000},
    {.x = 640, .y = -24, .color = 0x000000},
    {.x = -1, .y = -10, .color = 0x000000},
    {.x = 640, .y = -10, .color = 0x000000},
    {.x = -1, .y = 100, .color = 0x000000},
    {.x = 640, .y = 100, .color = 0x000000},
    {.x = 300, .y = -1, .color = 0x000000},
    {.x = 0, .y = -23, .color = 0xDCD1BD},
    {.x = 0, .y = -22, .color = 0xDDD2BE},
    {.x = 0, .y = -12, .color = 0xEADECD},
    {.x = 0, .y = -3, .color = 0xF6EADA},
    {.x = 0, .y = -2, .color = 0xCFC3B3},
    {.x = 1, .y = -23, .color = 0xDCD1BD},
    {.x = 1, .y = -22, .color = 0x8D826E},
    {.x = 1, .y = -12, .color = 0x9A8F7D},
    {.x = 1, .y = -3, .color = 0xA69A8A},
    {.x = 1, .y = -2, .color = 0x7F7363},
    {.x = 3, .y = -23, .color = 0xDCD1BD},
    {.x = 3, .y = -22, .color = 0x8D826E},
    {.x = 3, .y = -12, .color = 0x9A8F7D},
    {.x = 3, .y = -3, .color = 0xA69A8A},
    {.x = 3, .y = -2, .color = 0x7F7364},
    {.x = 20, .y = -23, .color = 0xDCD1BE},
    {.x = 20, .y = -22, .color = 0x8E836F},
    {.x = 20, .y = -12, .color = 0x9B8F7E},
    {.x = 20, .y = -3, .color = 0xA79B8B},
    {.x = 20, .y = -2, .color = 0x807464},
    {.x = 21, .y = -23, .color = 0xB4A996},
    {.x = 21, .y = -22, .color = 0x665B47},
    {.x = 21, .y = -12, .color = 0x736756},
    {.x = 21, .y = -3, .color = 0x7F7363},
    {.x = 21, .y = -2, .color = 0x807465},
    {.x = 23, .y = -23, .color = 0xDDD2BE},
    {.x = 23, .y = -22, .color = 0xDED3BF},
    {.x = 23, .y = -12, .color = 0xEBDFCE},
    {.x = 23, .y = -3, .color = 0xF7EBDB},
    {.x = 23, .y = -2, .color = 0xD0C4B5},
    {.x = 24, .y = -23, .color = 0xDDD2BE},
    {.x = 24, .y = -22, .color = 0x8E836F},
    {.x = 24, .y = -12, .color = 0x9B907E},
    {.x = 24, .y = -3, .color = 0xA79B8B},
    {.x = 24, .y = -2, .color = 0x807465},
    {.x = 130, .y = -23, .color = 0xE1D6C3},
    {.x = 130, .y = -22, .color = 0x938775},
    {.x = 130, .y = -12, .color = 0xA09483},
    {.x = 130, .y = -3, .color = 0xACA091},
    {.x = 130, .y = -2, .color = 0x85796A},
    {.x = 400, .y = -23, .color = 0xEEE2D1},
    {.x = 400, .y = -22, .color = 0x9F9382},
    {.x = 400, .y = -12, .color = 0xACA091},
    {.x = 400, .y = -3, .color = 0xB8AB9E},
    {.x = 400, .y = -2, .color = 0x918578},
    {.x = 616, .y = -23, .color = 0xCFC3B4},
    {.x = 616, .y = -22, .color = 0x817565},
    {.x = 616, .y = -12, .color = 0x8E8174},
    {.x = 616, .y = -3, .color = 0x9A8D81},
    {.x = 616, .y = -2, .color = 0x9B8E83},
    {.x = 617, .y = -23, .color = 0x000000},
    {.x = 617, .y = -22, .color = 0x000000},
    {.x = 617, .y = -12, .color = 0x000000},
    {.x = 617, .y = -3, .color = 0x000000},
    {.x = 617, .y = -2, .color = 0x000000},
    {.x = 619, .y = -23, .color = 0xF8ECDC},
    {.x = 619, .y = -22, .color = 0xA99D8D},
    {.x = 619, .y = -12, .color = 0xB6AA9C},
    {.x = 619, .y = -3, .color = 0xC2B5A9},
    {.x = 619, .y = -2, .color = 0x9B8E83},
    {.x = 630, .y = -23, .color = 0xF8ECDC},
    {.x = 630, .y = -22, .color = 0xA99D8E},
    {.x = 630, .y = -12, .color = 0x000000},
    {.x = 630, .y = -3, .color = 0xC2B5AA},
    {.x = 630, .y = -2, .color = 0x9C8F83},
    {.x = 638, .y = -23, .color = 0xF8ECDD},
    {.x = 638, .y = -22, .color = 0xAA9E8E},
    {.x = 638, .y = -12, .color = 0xB7AA9D},
    {.x = 638, .y = -3, .color = 0xC3B6AA},
    {.x = 638, .y = -2, .color = 0x9C8F84},
    {.x = 639, .y = -23, .color = 0xD0C4B5},
    {.x = 639, .y = -22, .color = 0x827666},
    {.x = 639, .y = -12, .color = 0x8F8275},
    {.x = 639, .y = -3, .color = 0x9B8E82},
    {.x = 639, .y = -2, .color = 0x9C8F84},
    {.x = 22, .y = -10, .color = 0x000000},
    {.x = 618, .y = -10, .color = 0xFFFCEF},
    {.x = 0, .y = 310, .color = 0x544E46},
    {.x = 0, .y = 311, .color = 0xFFEDD7},
    {.x = 0, .y = 312, .color = 0xA99D8E},
    {.x = 0, .y = 317, .color = 0xA99D8E},
    {.x = 27, .y = 310, .color = 0x544E46},
    {.x = 27, .y = 311, .color = 0xFFEDD7},
    {.x = 27, .y = 312, .color = 0xA99D8E},
    {.x = 27, .y = 317, .color = 0xA99D8E},
    {.x = 28, .y = 310, .color = 0x544E46},
    {.x = 28, .y = 311, .color = 0xFFEDD7},
    {.x = 28, .y = 312, .color = 0x544E46},
    {.x = 28, .y = 317, .color = 0x544E46},
    {.x = 29, .y = 310, .color = 0x544E46},
    {.x = 29, .y = 311, .color = 0xFFEDD7},
    {.x = 29, .y = 312, .color = 0xFFEDD7},
    {.x = 29, .y = 317, .color = 0xFFEDD7},
    {.x = 30, .y = 310, .color = 0x544E46},
    {.x = 30, .y = 311, .color = 0xFFEDD7},
    {.x = 30, .y = 312, .color = 0xA99D8E},
    {.x = 30, .y = 317, .color = 0xA99D8E},
    {.x = 300, .y = 310, .color = 0x544E46},
    {.x = 300, .y = 311, .color = 0xFFEDD7},
    {.x = 300, .y = 312, .color = 0xA99D8E},
    {.x = 300, .y = 317, .color = 0xA99D8E},
    {.x = 609, .y = 310, .color = 0x544E46},
    {.x = 609, .y = 311, .color = 0xFFEDD7},
    {.x = 609, .y = 312, .color = 0xA99D8E},
    {.x = 609, .y = 317, .color = 0xA99D8E},
    {.x = 610, .y = 310, .color = 0x544E46},
    {.x = 610, .y = 311, .color = 0xFFEDD7},
    {.x = 610, .y = 312, .color = 0x544E46},
    {.x = 610, .y = 317, .color = 0x544E46},
    {.x = 611, .y = 310, .color = 0x544E46},
    {.x = 611, .y = 311, .color = 0xFFEDD7},
    {.x = 611, .y = 312, .color = 0xFFEDD7},
    {.x = 611, .y = 317, .color = 0xFFEDD7},
    {.x = 612, .y = 310, .color = 0x544E46},
    {.x = 612, .y = 311, .color = 0xFFEDD7},
    {.x = 612, .y = 312, .color = 0xA99D8E},
    {.x = 612, .y = 317, .color = 0xA99D8E},
    {.x = 639, .y = 310, .color = 0x544E46},
    {.x = 639, .y = 311, .color = 0xFFEDD7},
    {.x = 639, .y = 312, .color = 0xA99D8E},
    {.x = 639, .y = 317, .color = 0xA99D8E},
    {.x = -1, .y = 314, .color = 0x000000},
    {.x = 640, .y = 314, .color = 0x000000},
    {.x = 300, .y = 318, .color = 0x000000}};

test::Image drawn(look::WindowDecorator& frame) {
  gfx::Canvas canvas(frame.bounds());
  const gfx::extension::Caps caps;
  const look::Palette palette = windowmakerlook::windowmaker_palette(false);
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
  constexpr int tolerance = 2;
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
  const auto left = static_cast<std::int32_t>(frame.button_rect(button).x0);
  std::string rows;
  for (std::int32_t y = -23; y < -1; y++) {
    for (std::int32_t x = 0; x < 22; x++) {
      rows += is_near(pixel_at(image, frame, left + x, y), color) ? '#' : '.';
    }
    rows += '\n';
  }
  return rows;
}

TEST(WindowMakerWindowTest, DrawsTheFrameAsMeasured) {
  // What is tested: the frame of a window of 640 x 310 with and without the
  //   focus, rendered, at places of its lines, its title bar, its buttons and
  //   the bar below.
  // Success criteria: the measured colors: dark red with the focus and sand
  //   without it, both darker at the upper left; the content is left untouched.
  // Why it matters: the frame tells the active window, and drawing into the
  //   content would cover the application.
  for (const bool focus : {true, false}) {
    const auto frame = make_frame(WindowLook::titled, {}, {640, 310});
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
    for (const auto& [x, y] : {std::pair{0, 0}, std::pair{639, 0},
                               std::pair{0, 309}, std::pair{639, 309}}) {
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

TEST(WindowMakerWindowTest, WritesTheTitleAtTheLeft) {
  // What is tested: the place and the color of the title, short and too long
  //   for its bar, with and without the focus, in light and in dark colors,
  //   with a font of known width.
  // Success criteria: 6 from the button beside it; white, without the focus
  //   black, in dark colors gray; a long one is cut and ends before the button
  //   that closes.
  // Why it matters: the title is how one finds a window; one that ran under the
  //   buttons could not be read.
  const SevenWideText text;
  const gfx::extension::Caps caps;
  struct Case {
    bool dark = false;
    bool focus = false;
    float shade = 0;
  };
  for (const Case& check :
       {Case{.dark = false, .focus = true, .shade = 1},
        Case{.dark = false, .focus = false, .shade = 0},
        Case{.dark = true, .focus = true, .shade = 1},
        Case{.dark = true, .focus = false, .shade = 208.0F / 255}}) {
    const look::Palette palette =
        windowmakerlook::windowmaker_palette(check.dark);
    for (const std::string& title :
         {std::string("Window Maker"), std::string(200, 'x')}) {
      SCOPED_TRACE(testing::Message()
                   << check.dark << ' ' << check.focus << ' ' << title.size());
      const auto frame = make_frame(WindowLook::titled);
      frame->set_focus(check.focus);
      frame->set_title(title);
      gfx::Canvas canvas(frame->bounds());
      look::DrawContext context{.canvas = canvas,
                                .caps = caps,
                                .palette = palette,
                                .text = text,
                                .scale = 1};
      frame->draw(context);
      int runs = 0;
      const gfx::DisplayListRef list = canvas.finish();
      for (const gfx::Op operation : list->ops()) {
        if (operation.code() != gfx::OpCode::draw_glyph_run) {
          continue;
        }
        runs++;
        const auto& run = operation.as<gfx::GlyphRunRecord>();
        const float end =
            run.origin.x + (7 * static_cast<float>(run.glyph_count));
        EXPECT_EQ(run.origin.x, 29);
        EXPECT_LE(end, 277);
        EXPECT_LT(run.origin.y, -4);
        EXPECT_GT(run.origin.y, -23 + 11);
        EXPECT_NEAR(run.color.g, check.shade, 0.01F);
      }
      EXPECT_EQ(runs, 1);
    }
  }
}

TEST(WindowMakerWindowTest, ButtonsAnswerToAPress) {
  // What is tested: both buttons at rest, under the mouse and pressed.
  // Success criteria: the measured pixels: a white sign; pressed a white button
  //   with a black sign, a pixel further to the lower right; the mouse alone
  //   changes nothing, and the other button stays as it is.
  // Why it matters: it is the only answer to the click, the sign is what tells
  //   the buttons apart.
  struct Button {
    Region region;
    std::string rest;
    std::string pressed;
  };
  const std::vector<Button> buttons{{.region = Region::minimize_button,
                                     .rest = "......................\n"
                                             "......................\n"
                                             "......................\n"
                                             "......................\n"
                                             "......................\n"
                                             "......................\n"
                                             "......##########......\n"
                                             "......##########......\n"
                                             "......##########......\n"
                                             "......#........#......\n"
                                             "......#........#......\n"
                                             "......#........#......\n"
                                             "......#........#......\n"
                                             "......#........#......\n"
                                             "......#........#......\n"
                                             "......##########......\n"
                                             "......................\n"
                                             "......................\n"
                                             "......................\n"
                                             "......................\n"
                                             "......................\n"
                                             "......................\n",
                                     .pressed = "######################\n"
                                                "#.....................\n"
                                                "#.....................\n"
                                                "#.....................\n"
                                                "#.....................\n"
                                                "#.....................\n"
                                                "#.....................\n"
                                                "#......##########.....\n"
                                                "#......##########.....\n"
                                                "#......##########.....\n"
                                                "#......#........#.....\n"
                                                "#......#........#.....\n"
                                                "#......#........#.....\n"
                                                "#......#........#.....\n"
                                                "#......#........#.....\n"
                                                "#......#........#.....\n"
                                                "#......##########.....\n"
                                                "#.....................\n"
                                                "#.....................\n"
                                                "#.....................\n"
                                                "#.....................\n"
                                                "#.....................\n"},
                                    {.region = Region::close_button,
                                     .rest = "......................\n"
                                             "......................\n"
                                             "......................\n"
                                             "......................\n"
                                             "......................\n"
                                             "......................\n"
                                             "......##......##......\n"
                                             "......##......##......\n"
                                             "......................\n"
                                             ".........####.........\n"
                                             ".........####.........\n"
                                             ".........####.........\n"
                                             ".........####.........\n"
                                             "......................\n"
                                             "......##......##......\n"
                                             "......##......##......\n"
                                             "......................\n"
                                             "......................\n"
                                             "......................\n"
                                             "......................\n"
                                             "......................\n"
                                             "......................\n",
                                     .pressed = "######################\n"
                                                "#.....................\n"
                                                "#.....................\n"
                                                "#.....................\n"
                                                "#.....................\n"
                                                "#.....................\n"
                                                "#.....................\n"
                                                "#......##......##.....\n"
                                                "#......##......##.....\n"
                                                "#.....................\n"
                                                "#.........####........\n"
                                                "#.........####........\n"
                                                "#.........####........\n"
                                                "#.........####........\n"
                                                "#.....................\n"
                                                "#......##......##.....\n"
                                                "#......##......##.....\n"
                                                "#.....................\n"
                                                "#.....................\n"
                                                "#.....................\n"
                                                "#.....................\n"
                                                "#.....................\n"}};
  for (const Button& button : buttons) {
    SCOPED_TRACE(static_cast<int>(button.region));
    const auto frame = make_frame(WindowLook::titled);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, 0xFFFFFF),
              button.rest);
    frame->set_hover(button.region);
    EXPECT_EQ(sign(drawn(*frame), *frame, button.region, 0xFFFFFF),
              button.rest);
    frame->set_pressed(button.region, true);
    const test::Image held = drawn(*frame);
    EXPECT_EQ(sign(held, *frame, button.region, 0x000000), button.pressed);
    for (const Button& other : buttons) {
      if (other.region != button.region) {
        EXPECT_EQ(sign(held, *frame, other.region, 0xFFFFFF), other.rest);
      }
    }
  }
}

}  // namespace

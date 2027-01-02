// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/jugendstil_look.hpp>

#include <gtest/gtest.h>
#include <liblookcommon/testing/frame_checks.hpp>
#include <liblookcommon/testing/frames.hpp>
#include <liblookcommon/testing/pixels.hpp>
#include <liblookcommon/testing/text_systems.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/window_defs.hpp>

#include <array>
#include <cmath>
#include <cstddef>

namespace {
using namespace ngui;
using namespace lookcommon::testing;
using jugendstillook::create_jugendstil_look;
using jugendstillook::jugendstil_palette;
using Region = look::WindowDecorator::Region;

constexpr std::array actions{Region::minimize_button, Region::zoom_button,
                             Region::close_button};

gfx::Point center(const gfx::Rect& rect) {
  return {(rect.x0 + rect.x1) / 2, (rect.y0 + rect.y1) / 2};
}

TEST(JugendstilWindowTest, PositionsTheThreeFlowers) {
  // What is tested: the centers of the profile, open poppy and bud.
  // Success criteria: each is over its action, clear of the resize strips.
  //   The stem and the space between flowers belong to the title bar.
  // Why it matters: the three flowers form one continuous ornament.
  const auto look = create_jugendstil_look();
  check_button_row(*look, {.minimize = {218, -26},
                           .zoom = {254, -26},
                           .close = {284, -26},
                           .title_bar = {-5, -44, 305, 0},
                           .title_text = {120, -24}});
  check_seven_resize_areas(*look);
  const auto frame = make_frame(*look, "Archive", WindowLook::titled);
  for (const float x : {218.0F, 236.0F, 254.0F, 270.0F, 284.0F}) {
    EXPECT_EQ(frame->region_at({x, -7}), Region::title_bar);
  }
  EXPECT_EQ(frame->region_at({236, -26}), Region::title_bar);
  EXPECT_EQ(frame->region_at({270, -26}), Region::title_bar);
}

TEST(JugendstilWindowTest, HitTestsOnlyTheFlowerCircles) {
  // What is tested: every pixel center in each bounding square after resizing.
  // Success criteria: only the inscribed disk triggers the action. Its
  //   corners drag the window, even on an unusually small title bar.
  // Why it matters: missing the bud by a few pixels must not close a window.
  const auto frame =
      make_frame(*create_jugendstil_look(), "Archive", WindowLook::titled);
  for (const float width : {300.0F, 815.25F, 4.0F}) {
    frame->set_content_size({width, 80});
    for (const auto action : actions) {
      const auto box = frame->button_rect(action);
      ASSERT_TRUE(frame->title_bar_rect().contains(box));
      ASSERT_EQ(box.width(), box.height());
      ASSERT_GE(box.width(), 24);
      const auto [cx, cy] = center(box);
      const int side = static_cast<int>(box.width());
      for (int row = 0; row < side; ++row) {
        const float y = box.y0 + static_cast<float>(row) + 0.5F;
        for (int column = 0; column < side; ++column) {
          const float x = box.x0 + static_cast<float>(column) + 0.5F;
          const bool inside = std::hypot(x - cx, y - cy) < box.width() / 2;
          EXPECT_EQ(frame->region_at({x, y}),
                    inside ? action : Region::title_bar)
              << x << ", " << y;
        }
      }
    }
  }
}

TEST(JugendstilWindowTest, DisabledFlowersDoNotTakeClicks) {
  // What is tested: a window with each action disabled in turn, then all.
  // Success criteria: disabled flowers are inert. Other actions stay on
  //   their original flowers, also after changing the flags at run time.
  // Why it matters: shifting a different action under the bud could cause
  //   the user to close a window unexpectedly.
  const auto frame =
      make_frame(*create_jugendstil_look(), "Archive", WindowLook::titled);
  const std::array flags{WindowFlag::not_minimizable, WindowFlag::not_zoomable,
                         WindowFlag::not_closable};
  const std::array places{frame->button_rect(actions[0]),
                          frame->button_rect(actions[1]),
                          frame->button_rect(actions[2])};
  for (std::size_t disabled = 0; disabled < actions.size(); ++disabled) {
    frame->set_flags(flags.at(disabled));
    for (std::size_t i = 0; i < actions.size(); ++i) {
      const auto action = actions.at(i);
      if (i == disabled) {
        EXPECT_TRUE(frame->button_rect(action).is_empty());
        EXPECT_EQ(frame->region_at(center(places.at(i))), Region::title_bar);
      } else {
        EXPECT_EQ(frame->button_rect(action), places.at(i));
        EXPECT_EQ(frame->region_at(center(places.at(i))), action);
      }
    }
  }
  frame->set_flags(flags[0] | flags[1] | flags[2]);
  for (const auto& place : places) {
    EXPECT_EQ(frame->region_at(center(place)), Region::title_bar);
  }
}

TEST(JugendstilWindowTest, LeavesTheContentUntouched) {
  // What is tested: bare, bordered and titled windows in both schemes.
  // Success criteria: only a titled window has buttons, the four corners
  //   of its content are unchanged and only an active title has red poppies.
  // Why it matters: the frame lies above the views and would cover their edges.
  const auto look = create_jugendstil_look();
  check_frames_without_title(*look);
  const auto frame =
      make_frame(*look, "Album", WindowLook::titled, {}, {650, 160});
  for (const bool dark : {false, true}) {
    for (const bool active : {true, false}) {
      frame->set_focus(active);
      const auto image = draw_frame(*frame, jugendstil_palette(dark));
      for (const int x : {0, 649}) {
        for (const int y : {0, 159}) {
          EXPECT_EQ(pixel_at(image, *frame, x, y), rgb(0xFFFFFF));
        }
      }
      const int petals =
          count_in(image, *frame, {140, -40, 510, -4}, 0xED4826, 5);
      EXPECT_EQ(petals > 10, active);
    }
  }
}

TEST(JugendstilWindowTest, FitsLongTitlesBesideTheButtons) {
  // What is tested: a long title with a predictable seven-pixel font.
  // Success criteria: the visible glyphs fit to the left of minimize.
  // Why it matters: decorative space must yield to the title in small windows.
  const auto frame = make_frame(*create_jugendstil_look(),
                                "An exceptionally long name for a small window",
                                WindowLook::titled);
  const auto runs = runs_of(*frame, jugendstil_palette(false), SevenWideText{});
  ASSERT_EQ(runs.size(), 1U);
  EXPECT_GE(runs.front().origin.x, 0);
  EXPECT_LT(runs.front().origin.x +
                (static_cast<float>(runs.front().glyph_count) * 7 * 1.16F),
            frame->button_rect(Region::minimize_button).x0);
}

TEST(JugendstilWindowTest, ShowsHoverAndPress) {
  // What is tested: each flower under the pointer and while pressed.
  // Success criteria: hover and press change only the targeted flower,
  //   with distinct colors for both states, in both palettes.
  // Why it matters: the user must see which button will act on release.
  const auto frame =
      make_frame(*create_jugendstil_look(), "Album", WindowLook::titled);
  for (const bool dark : {false, true}) {
    const auto palette = jugendstil_palette(dark);
    const auto rest = draw_frame(*frame, palette);
    for (const auto button : actions) {
      frame->set_hover(button);
      const auto hover = draw_frame(*frame, palette);
      frame->set_pressed(button, true);
      const auto pressed = draw_frame(*frame, palette);
      frame->set_pressed(button, false);
      frame->set_hover(Region::none);
      for (const auto flower : actions) {
        const auto [x, y] = center(frame->button_rect(flower));
        const auto normal = pixel_at(rest, *frame, x, y);
        const auto hot = pixel_at(hover, *frame, x, y);
        const auto down = pixel_at(pressed, *frame, x, y);
        if (flower == button) {
          EXPECT_NE(normal, hot);
          EXPECT_NE(hot, down);
          EXPECT_NE(normal, down);
        } else {
          EXPECT_EQ(normal, hot);
          EXPECT_EQ(normal, down);
        }
      }
    }
  }
}
}  // namespace

// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libyarulook/yaru_look.hpp>

#include <gtest/gtest.h>
#include <liblookcommon/testing/controls.hpp>
#include <liblookcommon/testing/look_checks.hpp>
#include <liblookcommon/testing/pixels.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/test/image.hpp>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <optional>
#include <vector>

namespace {

using namespace ngui;
using look::ColorRole;
using look::ControlState;
using look::ControlStateFlags;
using lookcommon::testing::button_drawing;
using lookcommon::testing::check_font_sizes;
using lookcommon::testing::check_odd_rectangles;
using lookcommon::testing::check_registration;
using lookcommon::testing::check_tool_button_icon;
using lookcommon::testing::color;
using lookcommon::testing::draw_control;
using lookcommon::testing::Drawing;
using lookcommon::testing::is_near;
using lookcommon::testing::rgb;

// What \a draw leaves on the window's background, width x height pixels at
// scale 1; \a draw gets the whole area as its rectangle.
test::Image drawn(bool dark, float width, float height, const Drawing& draw) {
  return draw_control(*yarulook::create_yaru_look(),
                      yarulook::yaru_palette(dark), width, height, draw);
}

test::Image button(bool dark, ControlStateFlags flags) {
  return drawn(dark, 80, 34, button_drawing(flags));
}

TEST(YaruLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_yaru_look() twice in one registry, and find() for
  //   a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "yaru", the name "Yaru"
  //   and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  check_registration(yarulook::register_yaru_look, yarulook::yaru_look_id,
                     "yaru", "Yaru");
}

TEST(YaruLookTest, SuppliesTheThemesColors) {
  // What is tested: yaru_palette() light and dark, without an accent and with
  //   Yaru's own orange, and ControlLook::colors().
  // Success criteria: the measured window, text and selection colors; dark is
  //   recognized as dark; the orange given as accent changes nothing; the look
  //   supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors, and
  //   Palette::is_dark() chooses the variant of everything the look draws.
  const look::Palette light = yarulook::yaru_palette(false);
  const look::Palette dark = yarulook::yaru_palette(true);
  EXPECT_FALSE(light.is_dark());
  EXPECT_TRUE(dark.is_dark());
  EXPECT_EQ(light.get(ColorRole::panel_background), color(0xFAFAFA));
  EXPECT_EQ(dark.get(ColorRole::panel_background), color(0x2C2C2C));
  EXPECT_EQ(light.get(ColorRole::panel_text), color(0x3D3D3D));
  EXPECT_EQ(dark.get(ColorRole::panel_text), color(0xF7F7F7));
  EXPECT_EQ(light.get(ColorRole::list_selected_background), color(0xE95420));
  EXPECT_EQ(dark.get(ColorRole::list_selected_background), color(0xE95420));

  for (const bool is_dark : {false, true}) {
    const look::Palette own = yarulook::yaru_palette(is_dark, color(0xE95420));
    const look::Palette none = yarulook::yaru_palette(is_dark);
    const auto supplied =
        yarulook::create_yaru_look()->colors(is_dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(ColorRole::failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(own.get(role), none.get(role)) << i;
      EXPECT_EQ(supplied->get(role), none.get(role)) << i;
    }
  }
}

TEST(YaruLookTest, FollowsAnotherAccent) {
  // What is tested: yaru_palette() with a blue accent and with an invalid one.
  // Success criteria: the selection and the progress bar are the blue, the
  //   check mark and the focus are blue tones, the window stays gray; the
  //   invalid color (a NaN) gives the theme's own palette.
  // Why it matters: Ubuntu offers Yaru in several accents; an orange left over
  //   beside a blue selection would look broken, a NaN would draw nothing.
  const gfx::Color blue = color(0x0073E5);
  const look::Palette palette = yarulook::yaru_palette(false, blue);
  EXPECT_EQ(palette.get(ColorRole::list_selected_background), blue);
  EXPECT_EQ(palette.get(ColorRole::status_bar), blue);
  for (const ColorRole role :
       {ColorRole::control_mark, ColorRole::keyboard_navigation,
        ColorRole::link_text, ColorRole::link_visited}) {
    const gfx::Color tone = palette.get(role);
    EXPECT_GT(tone.b, tone.r) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xFAFAFA));

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(
      yarulook::yaru_palette(false, broken).get(ColorRole::control_highlight),
      color(0xE95420));
}

TEST(YaruLookTest, DrawsButtonsInTheThemesColors) {
  // What is tested: a button of 80 x 34 at rest, under the mouse, pressed,
  //   disabled, as default button and focused, light and dark; its border at
  //   the middle of the left side and its surface.
  // Success criteria: the colors measured in the theme; the corner pixel is
  //   the window's; the focus ring is two pixels wide, inside the button.
  // Why it matters: these are the most frequent control and the states users
  //   tell apart by color alone.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t border;
    std::uint32_t light;
    std::uint32_t dark_border;
    std::uint32_t dark;
  };
  const std::vector<Case> cases{
      {.name = "rest",
       .flags = {},
       .border = 0xCCCCCC,
       .light = 0xFFFFFF,
       .dark_border = 0x131313,
       .dark = 0x3C3C3C},
      {.name = "hover",
       .flags = ControlState::hover,
       .border = 0xCCCCCC,
       .light = 0xFAFAFA,
       .dark_border = 0x131313,
       .dark = 0x414141},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .border = 0xCCCCCC,
       .light = 0xDBDBDB,
       .dark_border = 0x131313,
       .dark = 0x1B1B1B},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .border = 0xCCCCCC,
       .light = 0xFCFCFC,
       .dark_border = 0x131313,
       .dark = 0x2A2A2A},
      {.name = "default",
       .flags = ControlState::default_button,
       .border = 0x073F0F,
       .light = 0x11A428,
       .dark_border = 0x021104,
       .dark = 0x0E7F1F},
  };
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image light = button(false, check.flags);
    EXPECT_TRUE(is_near(light.at(0, 17), rgb(check.border)));
    EXPECT_TRUE(is_near(light.at(40, 17), rgb(check.light)));
    EXPECT_TRUE(is_near(light.at(0, 0), rgb(0xFAFAFA), 4));
    const test::Image dark = button(true, check.flags);
    EXPECT_TRUE(is_near(dark.at(0, 17), rgb(check.dark_border)));
    EXPECT_TRUE(is_near(dark.at(40, 17), rgb(check.dark)));
  }

  // the ring at 70 % over the border, then over the surface
  const test::Image focused = button(false, ControlState::focused);
  EXPECT_TRUE(is_near(focused.at(0, 17), rgb(0xE59B81), 3));
  EXPECT_TRUE(is_near(focused.at(1, 17), rgb(0xF4AA90), 3));
  EXPECT_TRUE(is_near(focused.at(2, 17), rgb(0xFFFFFF)));
}

TEST(YaruLookTest, FlatButtonsShowOnlyUnderTheMouse) {
  // What is tested: a flat button at rest, under the mouse, and disabled under
  //   the mouse.
  // Success criteria: at rest and disabled only the window's color, under the
  //   mouse #DBDBDB up to its edge.
  // Why it matters: tool bars are made of them; one drawn at rest would make a
  //   tool bar a row of boxes.
  const ControlStateFlags hover = ControlState::flat | ControlState::hover;
  EXPECT_TRUE(
      is_near(button(false, ControlState::flat).at(40, 17), rgb(0xFAFAFA)));
  EXPECT_TRUE(is_near(button(false, hover | ControlState::disabled).at(40, 17),
                      rgb(0xFAFAFA)));
  const test::Image shown = button(false, hover);
  EXPECT_TRUE(is_near(shown.at(0, 17), rgb(0xDBDBDB)));
  EXPECT_TRUE(is_near(shown.at(40, 17), rgb(0xDBDBDB)));
}

TEST(YaruLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: a check box and a radio button of 16 x 16, off, on, mixed
  //   and disabled: a pixel of the surface beside the mark and one of it.
  // Success criteria: off white with a gray border and no mark, on #EB6637
  //   with a white mark, disabled light gray with a gray mark.
  // Why it matters: whether an option is on must be plain at a glance, also
  //   while it cannot be changed.
  const auto mark = [](bool radio, ControlStateFlags flags) {
    return drawn(false, 16, 16,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   if (radio) {
                     look.draw_radio_button(context, rect, {}, flags);
                   } else {
                     look.draw_check_box(context, rect, {}, flags);
                   }
                 });
  };
  const ControlStateFlags on = ControlState::activated;
  for (const bool radio : {false, true}) {
    SCOPED_TRACE(radio);
    const test::Image off = mark(radio, {});
    EXPECT_TRUE(is_near(off.at(8, 0), rgb(0xBDBDBD), 12));
    EXPECT_TRUE(is_near(off.at(8, 8), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(mark(radio, on).at(8, 2), rgb(0xEB6637)));
    EXPECT_TRUE(is_near(mark(radio, on | ControlState::disabled).at(8, 2),
                        rgb(0xFCFCFC)));
  }
  EXPECT_TRUE(is_near(mark(true, on).at(8, 8), rgb(0xFFFFFF)));
  // the check mark's valley
  EXPECT_GT(mark(false, on).at(7, 10).b, 200);
  const test::Image mixed = mark(false, ControlState::partially_activated);
  EXPECT_TRUE(is_near(mixed.at(5, 8), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(mixed.at(5, 5), rgb(0xEB6637)));
}

TEST(YaruLookTest, DrawsTheIconOfAToolButton) {
  // What is tested: a flat button of 30 x 30 with an icon of 20 x 20 and no
  //   label, as in a tool bar: its frame, background and label drawn by the
  //   linked look.
  // Success criteria: the icon's red in the middle, the window's color at the
  //   edge.
  // Why it matters: such a button has nothing but its icon; a look that leaves
  //   it out shows an empty tool bar.
  check_tool_button_icon(*yarulook::create_yaru_look(),
                         yarulook::yaru_palette(false), rgb(0xFAFAFA));
}

TEST(YaruLookTest, SwitchesMoveTheirKnob) {
  // What is tested: a switch of 50 x 26, off and on.
  // Success criteria: off, the knob is at the left on gray, on, at the right
  //   on the accent.
  // Why it matters: the knob's side is what tells the state without color.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(false, 50, 26,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const test::Image off = toggle({});
  EXPECT_TRUE(is_near(off.at(13, 13), rgb(0xFCFCFC)));
  EXPECT_TRUE(is_near(off.at(40, 13), rgb(0xCCCCCC)));
  const test::Image on = toggle(ControlState::activated);
  EXPECT_TRUE(is_near(on.at(10, 13), rgb(0xEB6637)));
  EXPECT_TRUE(is_near(on.at(37, 13), rgb(0xFCFCFC)));
}

TEST(YaruLookTest, FillsBarsUpToTheirPosition) {
  // What is tested: a progress bar and a slider's bar of 100 x 10 at 40 %,
  //   horizontal, and a vertical slider's bar.
  // Success criteria: the accent before the position and the trough after it,
  //   in the middle 4 pixels only; the vertical one fills from below; a
  //   disabled slider shows no accent.
  // Why it matters: the bar's only message is where the color ends.
  const test::Image progress =
      drawn(false, 100, 10,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_status_bar(context, rect, {}, color(0xE95420), 40);
            });
  EXPECT_TRUE(is_near(progress.at(30, 5), rgb(0xE95420)));
  EXPECT_TRUE(is_near(progress.at(50, 5), rgb(0xE3E3E3)));
  EXPECT_TRUE(is_near(progress.at(30, 1), rgb(0xFAFAFA)));

  const auto slider = [](layout::Orientation orientation, float width,
                         float height, ControlStateFlags flags) {
    return drawn(false, width, height,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   const gfx::Color bar =
                       look.slider_bar_color(context.palette, {});
                   look.draw_slider_bar(context, rect, {}, bar, bar, 0.4F,
                                        flags, orientation);
                 });
  };
  const test::Image across =
      slider(layout::Orientation::horizontal, 100, 10, {});
  EXPECT_TRUE(is_near(across.at(30, 5), rgb(0xE95420)));
  EXPECT_TRUE(is_near(across.at(50, 5), rgb(0xE3E3E3)));
  const test::Image upright =
      slider(layout::Orientation::vertical, 10, 100, {});
  EXPECT_TRUE(is_near(upright.at(5, 70), rgb(0xE95420)));
  EXPECT_TRUE(is_near(upright.at(5, 50), rgb(0xE3E3E3)));
  const test::Image disabled =
      slider(layout::Orientation::horizontal, 100, 10, ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(30, 5), rgb(0xFCFCFC)));
}

TEST(YaruLookTest, UnderlinesTheSelectedTab) {
  // What is tested: the selected tab at each side of a tab view.
  // Success criteria: three pixels of the accent at the side of the page, none
  //   at the opposite side.
  // Why it matters: the line is the only sign of the selected tab, and tabs
  //   can be at any side of their page.
  struct Case {
    look::Border side;
    std::int32_t x;
    std::int32_t y;
  };
  for (const Case& check :
       {Case{.side = look::Border::top, .x = 20, .y = 37},
        Case{.side = look::Border::bottom, .x = 20, .y = 2},
        Case{.side = look::Border::left, .x = 37, .y = 20},
        Case{.side = look::Border::right, .x = 2, .y = 20}}) {
    SCOPED_TRACE(static_cast<int>(check.side));
    const test::Image tab =
        drawn(false, 40, 40,
              [&check](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                look.draw_active_tab(context, rect, {}, {}, look::all_borders,
                                     check.side);
              });
    EXPECT_TRUE(is_near(tab.at(check.x, check.y), rgb(0xE95420)));
    EXPECT_TRUE(is_near(tab.at(39 - check.x, 39 - check.y), rgb(0xFAFAFA)));
    EXPECT_TRUE(is_near(tab.at(20, 20), rgb(0xFAFAFA)));
  }
}

TEST(YaruLookTest, UnderlinesTheOpenTitleOfAMenuBar) {
  // What is tested: The background of an open title of 60 x 26 in a menu bar,
  //   light and dark, and the color of its text.
  // Success criteria: The three lowest rows have the accent, the row above
  //   them the window's color; the text has the links' color.
  // Why it matters: The theme underlines the open title; the gray of a menu's
  //   selected item looks like a button in the bar.
  for (const bool dark : {false, true}) {
    // Given
    const look::Palette palette = yarulook::yaru_palette(dark);

    // When
    const test::Image image =
        drawn(dark, 60, 26,
              [](const look::ControlLook& look, look::DrawContext& context,
                 gfx::Rect& rect) {
                look.draw_menu_bar_item_background(context, rect, {},
                                                   ControlState::activated);
              });

    // Then
    EXPECT_TRUE(is_near(image.at(30, 24), rgb(0xE95420)));
    EXPECT_TRUE(is_near(image.at(30, 23), rgb(0xE95420)));
    EXPECT_TRUE(is_near(image.at(30, 22), rgb(dark ? 0x2C2C2C : 0xFAFAFA)));
    EXPECT_EQ(yarulook::create_yaru_look()->menu_bar_item_text_color(palette),
              palette.get(ColorRole::link_text));
  }
}

TEST(YaruLookTest, SpinnerButtonsLieInTheirField) {
  // What is tested: A field of 110 x 34 with the button for counting up in its
  //   end, 32 x 32, at rest, under the mouse and with the focus.
  // Success criteria: At rest the button shows the field; under the mouse it
  //   is #EDEDED up to the border; with the focus as well, the ring is 2 wide
  //   on the button as beside it. The sign's area is 16 x 16 in the middle.
  // Why it matters: The theme has one frame and one focus ring around text
  //   and buttons; the button is drawn over a part of the ring.
  const auto field = [](ControlStateFlags flags, gfx::Rect* sign) {
    return drawn(false, 110, 34,
                 [flags, sign](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_text_control_border(
                       context, rect, {},
                       flags & ~ControlStateFlags(ControlState::hover));
                   gfx::Rect button{77, 1, 109, 33};
                   look.draw_spinner_button(context, button, {}, flags,
                                            look::Border::top |
                                                look::Border::bottom |
                                                look::Border::right);
                   *sign = button;
                 });
  };
  gfx::Rect sign{};

  // When
  const test::Image rest = field({}, &sign);
  const test::Image hover = field(ControlState::hover, &sign);
  const test::Image focus =
      field(ControlState::focused | ControlState::hover, &sign);

  // Then
  EXPECT_TRUE(is_near(rest.at(90, 5), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(hover.at(90, 1), rgb(0xEDEDED)));
  EXPECT_TRUE(is_near(hover.at(90, 0), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(focus.at(90, 1), focus.at(40, 1)));
  EXPECT_TRUE(is_near(focus.at(90, 2), rgb(0xEDEDED)));
  EXPECT_FALSE(is_near(focus.at(90, 1), rgb(0xFFFFFF)));
  EXPECT_EQ(sign.width(), sign.height());
  EXPECT_LT(sign.width(), 32);
}

TEST(YaruLookTest, SelectsRowsByTheKindOfList) {
  // What is tested: a selected row without the focus in a list and in a
  //   sidebar, and the color of its text.
  // Success criteria: in a list the accent from edge to edge with white text,
  //   in a sidebar a gray rounded row, in from the sides, with the window's
  //   text color.
  // Why it matters: white text on the sidebar's gray, or dark text on the
  //   accent, could not be read.
  const auto row = [](look::ListKind kind) {
    return drawn(false, 100, 24,
                 [kind](const look::ControlLook& look,
                        look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {},
                                      ControlState::activated, kind);
                 });
  };
  EXPECT_TRUE(is_near(row(look::ListKind::list).at(0, 0), rgb(0xE95420)));
  const test::Image sidebar = row(look::ListKind::sidebar_list);
  EXPECT_TRUE(is_near(sidebar.at(2, 12), rgb(0xFAFAFA)));
  EXPECT_TRUE(is_near(sidebar.at(50, 12), rgb(0xEBEBEB)));

  const auto look = yarulook::create_yaru_look();
  const look::Palette palette = yarulook::yaru_palette(false);
  EXPECT_EQ(look->list_item_text_color(palette, ControlState::activated,
                                       look::ListKind::list),
            color(0xFFFFFF));
  EXPECT_EQ(look->list_item_text_color(palette, ControlState::activated,
                                       look::ListKind::sidebar_list),
            color(0x3D3D3D));
}

TEST(YaruLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the sizes of switch and
  //   slider thumb against the plain font in use.
  // Success criteria: 34, 34, 37 and 16 pixels, 50 x 26 and 20 times the
  //   font's size over the theme's 11 pt (14.67 pixels), rounded; a text field
  //   has room for its line and the focus ring.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  check_font_sizes(*yarulook::create_yaru_look(), {.font = 11.0F * 96 / 72,
                                                   .button = 34,
                                                   .menu_field = 34,
                                                   .tab_bar = 37,
                                                   .mark = 16,
                                                   .switch_size = {50, 26},
                                                   .inset = 2});
}

TEST(YaruLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, light and dark, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  check_odd_rectangles(
      *yarulook::create_yaru_look(),
      {yarulook::yaru_palette(false), yarulook::yaru_palette(true)});
}

}  // namespace

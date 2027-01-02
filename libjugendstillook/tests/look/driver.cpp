// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/jugendstil_look.hpp>

#include <gtest/gtest.h>
#include <liblookcommon/colors.hpp>
#include <liblookcommon/testing/controls.hpp>
#include <liblookcommon/testing/look_checks.hpp>
#include <liblookcommon/testing/pixels.hpp>
#include <libngui/error.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/test/image.hpp>
#include <libngui/text/text_system.hpp>

#include <cmath>
#include <optional>

namespace {
using namespace ngui;
using namespace lookcommon::testing;
using jugendstillook::create_jugendstil_look;
using jugendstillook::jugendstil_palette;
using layout::Orientation;
using look::ColorRole;
using look::ControlState;
using look::ControlStateFlags;

test::Image drawn(float width, float height, const Drawing& draw,
                  bool dark = false) {
  return draw_control(*create_jugendstil_look(), jugendstil_palette(dark),
                      width, height, draw);
}

bool has_poppy(const test::Image& image, int from, int to) {
  for (int y = 0; y < image.height(); ++y) {
    for (int x = from; x < to; ++x) {
      const auto p = image.at(x, y);
      if (p.r > 190 && p.g < 105 && p.b < 70) {
        return true;
      }
    }
  }
  return false;
}

bool has_iris(const test::Image& image, int from, int to) {
  for (int y = from; y < to; ++y) {
    for (int x = 0; x < image.width(); ++x) {
      const auto p = image.at(x, y);
      if (p.b > p.r + 20 && p.b > p.g + 30) {
        return true;
      }
    }
  }
  return false;
}

TEST(JugendstilLookTest, RegistersUnderThePluginId) {
  // What is tested: registration, discovery and the two color schemes.
  // Success criteria: one registration, a C2 look and the public palettes.
  // Why it matters: linking the look and loading it must give the same theme.
  look::LookRegistry registry;
  ASSERT_TRUE(jugendstillook::register_jugendstil_look(registry));
  const auto again = jugendstillook::register_jugendstil_look(registry);
  ASSERT_FALSE(again);
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);
  const auto found = registry.find("jugendstil", gfx::extension::Caps{});
  ASSERT_TRUE(found);
  EXPECT_EQ((*found)->info().id, jugendstillook::jugendstil_look_id);
  EXPECT_EQ((*found)->info().display_name, "Jugendstil");
  EXPECT_EQ((*found)->info().required, look::ConformanceLevel::c2);
  const auto fonts = (*found)->info().fonts;
  EXPECT_EQ(fonts.plain.family, "Federo");
  EXPECT_EQ(fonts.plain.style, "Regular");
  EXPECT_EQ(fonts.bold.family, "Federant");
  EXPECT_EQ(fonts.bold.style, "Regular");
  EXPECT_TRUE(fonts.fixed.family.empty());
  EXPECT_EQ((*found)->button_font_role(), text::FontRole::plain);
  EXPECT_EQ((*found)->group_label_font_role(), text::FontRole::bold);
  EXPECT_EQ((*found)->column_title_font_role(), text::FontRole::bold);
  for (const bool dark : {false, true}) {
    EXPECT_EQ((*found)->colors(dark, std::nullopt), jugendstil_palette(dark));
    const auto palette = jugendstil_palette(dark, color(0xF9BD78));
    const auto highlight =
        (*found)->text_selection_background(palette, ControlState::focused);
    ASSERT_TRUE(highlight.has_value());
    EXPECT_GE(lookcommon::contrast(highlight.value_or(gfx::Color{}),
                                   palette.get(ColorRole::document_text)),
              4.5F);
  }
}

TEST(JugendstilLookTest, MeasuresTheControls) {
  // What is tested: button, field, mark, switch and tab sizes.
  // Success criteria: the measures fit the ornaments and clear the text.
  // Why it matters: the label and the art share a button's width.
  check_font_sizes(*create_jugendstil_look(), {.button = 34,
                                               .menu_field = 31,
                                               .tab_bar = 31,
                                               .mark = 18,
                                               .switch_size = {50, 25},
                                               .switch_rim = 6,
                                               .inset = 3});
}

TEST(JugendstilLookTest, ReservesTheCenterOfTheButton) {
  // What is tested: a full button, a narrow one, and an icon-only tool.
  // Success criteria: the flowers stay outside the label and disappear
  //   on compact controls. The flat tool still shows the whole icon.
  // Why it matters: flowers must not interfere with the action's name.
  for (const bool dark : {false, true}) {
    const auto palette = jugendstil_palette(dark);
    const auto button =
        drawn(126, 34, button_drawing(ControlState::default_button), dark);
    EXPECT_TRUE(has_poppy(button, 0, 24));
    EXPECT_TRUE(has_poppy(button, 102, 126));
    EXPECT_FALSE(has_poppy(button, 24, 102));
    EXPECT_TRUE(
        is_near(button.at(63, 17),
                pixel(palette.get(ColorRole::list_selected_background))));
    const auto tiny = drawn(32, 34, button_drawing({}), dark);
    EXPECT_FALSE(has_poppy(tiny, 0, 32));
    check_tool_button_icon(*create_jugendstil_look(), palette,
                           pixel(palette.get(ColorRole::panel_background)));
  }
}

TEST(JugendstilLookTest, DistinguishesButtonStates) {
  // What is tested: hover, press, disabled, focus and default states.
  // Success criteria: changes are visible, disabled buttons ignore hover
  //   and a focused default button still has an independent focus ring.
  // Why it matters: keyboard and pointer users need different cues.
  const auto button = [](ControlStateFlags flags) {
    return drawn(110, 34, button_drawing(flags));
  };
  EXPECT_NE(button({}), button(ControlState::hover));
  EXPECT_NE(button(ControlState::hover), button(ControlState::clicked));
  EXPECT_NE(button(ControlState::default_button | ControlState::hover),
            button(ControlState::default_button | ControlState::activated |
                   ControlState::hover));
  EXPECT_NE(button(ControlState::default_button),
            button(ControlState::hover | ControlState::default_button));
  EXPECT_NE(button(ControlState::default_button),
            button(ControlState::focused | ControlState::default_button));
  EXPECT_EQ(button(ControlState::disabled),
            button(ControlState::disabled | ControlState::hover));
}

TEST(JugendstilLookTest, MarksSelectionAndKeyboardFocus) {
  // What is tested: two-state and three-state checks, radios and their rings.
  // Success criteria: checks have different marks, the poppy appears only
  //   on a selected radio, the focus is visible around either control.
  // Why it matters: state should be recognizable without relying on hue.
  const auto mark = [](bool radio, ControlStateFlags flags, bool dark) {
    return drawn(
        24, 24,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          rect.inset_by(3, 3);
          mark_drawing(radio, flags)(look, context, rect);
        },
        dark);
  };
  check_focus_of_marks(mark, 24);
  for (const bool dark : {false, true}) {
    EXPECT_NE(mark(false, {}, dark),
              mark(false, ControlState::activated, dark));
    EXPECT_NE(mark(false, ControlState::activated, dark),
              mark(false, ControlState::partially_activated, dark));
    EXPECT_NE(mark(false, ControlState::activated, dark),
              mark(false, ControlState::activated | ControlState::hover, dark));
    EXPECT_NE(mark(false, ControlState::clicked, dark),
              mark(false, ControlState::hover, dark));
    EXPECT_TRUE(has_poppy(mark(true, ControlState::activated, dark), 0, 24));
    EXPECT_FALSE(has_poppy(mark(true, {}, dark), 0, 24));
  }
}

TEST(JugendstilLookTest, MovesTheSwitch) {
  // What is tested: the two switch positions.
  // Success criteria: the medallion and poppy move to the right on activation.
  // Why it matters: the thumb's position is the primary indication of state.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(
        56, 31,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) { look.draw_switch(context, rect, {}, flags); });
  };
  EXPECT_TRUE(has_poppy(toggle(ControlState::activated), 28, 56));
  EXPECT_FALSE(has_poppy(toggle({}), 0, 56));
  EXPECT_NE(toggle(ControlState::hover), toggle(ControlState::clicked));
  EXPECT_NE(toggle(ControlState::disabled),
            toggle(ControlState::disabled | ControlState::activated));
}

TEST(JugendstilLookTest, ShowsTheFieldState) {
  // What is tested: the text border and the embedded spinner buttons.
  // Success criteria: focus and invalid use their palette colors, the
  //   buttons give feedback while pressed and stop when disabled.
  // Why it matters: an error must stay visible while the user corrects it.
  const auto palette = jugendstil_palette(false);
  const auto edge = [](ControlStateFlags flags, int y = 0) {
    return drawn(100, 31,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_text_control_border(context, rect, {}, flags);
                 })
        .at(45, y);
  };
  EXPECT_EQ(edge(ControlState::focused),
            pixel(palette.get(ColorRole::keyboard_navigation)));
  EXPECT_EQ(edge(ControlState::focused | ControlState::invalid),
            pixel(palette.get(ColorRole::failure)));
  EXPECT_EQ(edge(ControlState::focused | ControlState::invalid, 2),
            pixel(palette.get(ColorRole::keyboard_navigation)));
  check_pressed_spinner_button(*create_jugendstil_look(), palette, {24, 24},
                               rgb(0xE2C79D));
}

TEST(JugendstilLookTest, FillsTheBarsInTheRightDirection) {
  // What is tested: two slider orientations and progress positions.
  // Success criteria: the supplied fill extends to 40 percent from the
  //   left or the bottom, and no bloom appears beyond either endpoint.
  // Why it matters: the ornament must not misrepresent progress.
  const auto slider = [](Orientation orientation) {
    const bool across = orientation == Orientation::horizontal;
    return drawn(across ? 100 : 9, across ? 9 : 100,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_slider_bar(context, rect, {}, color(0x123456),
                                        color(0xABCDEF), 0.4F, {}, orientation);
                 });
  };
  const auto across = slider(Orientation::horizontal);
  const auto up = slider(Orientation::vertical);
  EXPECT_EQ(across.at(39, 4), rgb(0x123456));
  EXPECT_EQ(across.at(40, 4), rgb(0xABCDEF));
  EXPECT_EQ(up.at(4, 59), rgb(0xABCDEF));
  EXPECT_EQ(up.at(4, 60), rgb(0x123456));
  const auto progress = [](float position) {
    return drawn(120, 16,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(0x114C3E),
                                        position);
                 });
  };
  EXPECT_EQ(progress(-100), progress(0));
  EXPECT_EQ(progress(120), progress(200));
  EXPECT_NE(progress(0), progress(120));
  EXPECT_TRUE(has_poppy(progress(50), 42, 58));
  EXPECT_EQ(progress(50).at(70, 7), progress(0).at(70, 7));
}

TEST(JugendstilLookTest, KeepsPopUpAndJoinedButtonsClear) {
  // What is tested: the arrow part of a pop-up button and an open right edge.
  // Success criteria: only the left side of the pop-up has a flower. Joined
  //   controls have no ornament at the join and the fill touches that edge.
  // Why it matters: the menu part needs its own space beside the label.
  const auto popup =
      drawn(132, 34,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_button_frame(context, rect, {}, {});
              look.draw_button_with_pop_up_background(context, rect, {});
              EXPECT_GE(rect.x0, 31);
              EXPECT_LE(rect.x1, 132 - 23);
              EXPECT_GT(rect.width(), 60);
            });
  EXPECT_TRUE(has_poppy(popup, 0, 31));
  EXPECT_FALSE(has_poppy(popup, 31, 132));
  const auto joined =
      drawn(132, 34,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              const auto sides =
                  look::Border::left | look::Border::top | look::Border::bottom;
              look.draw_button_frame(context, rect, {}, {}, {}, sides);
              look.draw_button_background(context, rect, {}, {}, sides);
              EXPECT_EQ(rect.x1, 132);
            });
  EXPECT_FALSE(has_poppy(joined, 0, 132));
  EXPECT_EQ(
      joined.at(131, 17),
      pixel(jugendstil_palette(false).get(ColorRole::control_background)));
}

TEST(JugendstilLookTest, JoinsTabsToThePageOnEachSide) {
  // What is tested: active, inactive and hovered tabs on all four sides.
  // Success criteria: only the active tab reaches the page with the selection
  //   color. An inactive tab reacts to the pointer.
  // Why it matters: the same shape must work on vertical tab strips.
  using look::Border;
  for (const auto side :
       {Border::top, Border::bottom, Border::left, Border::right}) {
    const bool vertical = side == Border::left || side == Border::right;
    const auto tab = [=](bool active, ControlStateFlags flags) {
      return drawn(vertical ? 31 : 90, vertical ? 90 : 31,
                   [=](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                     if (active) {
                       look.draw_active_tab(context, rect, {}, flags,
                                            look::all_borders, side);
                     } else {
                       look.draw_inactive_tab(context, rect, {}, flags,
                                              look::all_borders, side);
                     }
                   });
    };
    const int edge = side == Border::top || side == Border::left ? 30 : 0;
    const int x = vertical ? edge : 45;
    const int y = vertical ? 45 : edge;
    const auto palette = jugendstil_palette(false);
    EXPECT_EQ(tab(true, {}).at(x, y),
              pixel(palette.get(ColorRole::list_selected_background)));
    EXPECT_EQ(tab(false, {}).at(x, y),
              pixel(palette.get(ColorRole::panel_background)));
    EXPECT_NE(tab(false, {}), tab(false, ControlState::hover));
  }
}

TEST(JugendstilLookTest, MarksSelectedRowsAndMenus) {
  // What is tested: a list, a sidebar and both kinds of menu selection.
  // Success criteria: the accent fills each selection, the sidebar has a
  //   small gold diamond before the text and a hovered row is distinct.
  // Why it matters: the menu title and the item must remain legible on a
  //   custom accent, even when it resembles the panel.
  using look::ListKind;
  const auto theme = create_jugendstil_look();
  for (const bool dark : {false, true}) {
    const auto palette = jugendstil_palette(dark, color(0xFAE6B9));
    const auto selected = palette.get(ColorRole::list_selected_background);
    const auto row = [&](ListKind kind, ControlStateFlags state) {
      return draw_control(*theme, palette, 110, 24,
                          [=](const look::ControlLook& look,
                              look::DrawContext& context, gfx::Rect& rect) {
                            look.draw_list_row(context, rect, {}, state, kind);
                          });
    };
    const auto sidebar = row(ListKind::sidebar_list, ControlState::activated);
    EXPECT_EQ(sidebar.at(55, 12), pixel(selected));
    EXPECT_NE(sidebar.at(4, 12),
              row(ListKind::list, ControlState::activated).at(4, 12));
    EXPECT_NE(row(ListKind::columns, ControlState::hover),
              row(ListKind::columns, {}));
    EXPECT_GE(
        lookcommon::contrast(
            selected, theme->list_item_text_color(
                          palette, ControlState::activated, ListKind::columns)),
        4.5F);
    const auto menu =
        draw_control(*theme, palette, 110, 24,
                     [](const look::ControlLook& look,
                        look::DrawContext& context, gfx::Rect& rect) {
                       look.draw_menu_item_background(context, rect, {},
                                                      ControlState::activated);
                     });
    const auto bar =
        draw_control(*theme, palette, 110, 24,
                     [](const look::ControlLook& look,
                        look::DrawContext& context, gfx::Rect& rect) {
                       look.draw_menu_bar_item_background(
                           context, rect, {}, ControlState::activated);
                     });
    EXPECT_EQ(menu.at(55, 12), pixel(selected));
    EXPECT_EQ(bar, menu);
    EXPECT_GE(lookcommon::contrast(selected,
                                   theme->menu_bar_item_text_color(palette)),
              4.5F);
  }
}

void check_vine(const test::Image& bar, bool across, test::Rgba8 panel) {
  const auto at = [&](int pos, int offset) {
    return across ? bar.at(pos, offset) : bar.at(offset, pos);
  };
  // Four pixels of padding, a 16-pixel end, then four repeats.
  for (int start = 20; start < 316; start += 74) {
    int changes = 0;
    for (int i = start + 1; i < start + 74; ++i) {
      if (at(i, 12) != at(i - 1, 12)) {
        ++changes;
      }
    }
    EXPECT_GT(changes, 12);
    EXPECT_TRUE(is_near(at(start, 3), panel));
    EXPECT_TRUE(is_near(at(start, 21), panel));
  }
}

TEST(JugendstilLookTest, FitsTheVineBetweenGalleryArrows) {
  // What is tested: the slim gallery tracks in both palettes.
  // Success criteria: the vine repeats on active and inactive tracks.
  //   Neither side spills into the surrounding view.
  // Why it matters: the gallery opens with short lists in both panes.
  for (const auto orientation :
       {Orientation::horizontal, Orientation::vertical}) {
    const bool across = orientation == Orientation::horizontal;
    const auto& system = text::TextSystem::get_default();
    EXPECT_EQ(
        create_jugendstil_look()->scroll_bar_width(system, orientation) + 1,
        17);
    for (const bool dark : {false, true}) {
      const auto track = [=](ControlStateFlags flags) {
        return drawn(
            across ? 336 : 25, across ? 25 : 336,
            [=](const look::ControlLook& look, look::DrawContext& context,
                gfx::Rect& rect) {
              rect.inset_by(4, 4);
              look.draw_scroll_bar_border(context, rect, {}, flags,
                                          orientation);
            },
            dark);
      };
      const auto live = track(ControlState::partially_activated);
      const auto idle = track(ControlState::disabled);
      EXPECT_NE(live, idle);
      const auto panel =
          pixel(jugendstil_palette(dark).get(ColorRole::panel_background));
      check_vine(live, across, panel);
      check_vine(idle, across, panel);
    }
  }
}

TEST(JugendstilLookTest, ShowsADraggableThumbOnlyOnLiveScrollBars) {
  // What is tested: the gallery's 15-pixel grips inside their 17-pixel tracks.
  // Success criteria: a central poppy or iris, distinct hover and press colors
  //   and a clear track when scrolling is disabled.
  // Why it matters: a static track should never suggest it can be dragged.
  for (const auto orientation :
       {Orientation::horizontal, Orientation::vertical}) {
    const bool across = orientation == Orientation::horizontal;
    const auto thumb = [=](ControlStateFlags flags, bool grip = true) {
      return drawn(
          across ? 82 : 17, across ? 17 : 82,
          [=](const look::ControlLook& look, look::DrawContext& context,
              gfx::Rect& rect) {
            look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
            if (grip) {
              rect.inset_by(1, 1);
              look.draw_scroll_bar_thumb(context, rect, {}, flags, orientation);
            }
          });
    };
    const auto rest = thumb({});
    if (across) {
      EXPECT_TRUE(has_poppy(rest, 35, 47));
    } else {
      EXPECT_TRUE(has_iris(rest, 35, 47));
    }
    EXPECT_EQ(rest, thumb(ControlState::partially_activated));
    EXPECT_NE(thumb(ControlState::partially_activated),
              thumb(ControlState::partially_activated | ControlState::hover));
    EXPECT_NE(rest, thumb(ControlState::hover));
    EXPECT_NE(thumb(ControlState::hover), thumb(ControlState::clicked));
    const auto inactive =
        ControlState::disabled | ControlState::partially_activated;
    EXPECT_NE(thumb(inactive), rest);
    EXPECT_NE(thumb(inactive), thumb(inactive, false));
    EXPECT_EQ(thumb(inactive), thumb(inactive | ControlState::hover));
    EXPECT_EQ(thumb(ControlState::disabled),
              thumb(ControlState::disabled, false));
  }
}

TEST(JugendstilLookTest, HandlesOddRectangles) {
  // What is tested: all drawing methods on empty, single pixel, reversed,
  //   infinite and NaN rectangles.
  // Success criteria: the canvas discards no drawing operation.
  // Why it matters: window resizing can leave a control without space.
  check_odd_rectangles(*create_jugendstil_look(),
                       {jugendstil_palette(false), jugendstil_palette(true)});
}
}  // namespace

// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfvwmlook/fvwm_look.hpp>

#include <gtest/gtest.h>
#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>

namespace {

using namespace ngui;
using look::ColorRole;

constexpr gfx::Color color(std::uint32_t value) {
  return gfx::Color::from_rgba8(static_cast<std::uint8_t>(value >> 16U),
                                static_cast<std::uint8_t>(value >> 8U),
                                static_cast<std::uint8_t>(value), 255);
}

TEST(FvwmLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_fvwm_look() twice in one registry, and find() for
  // a
  //   backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id and name "fvwm" and
  //   conformance level C1.
  // Why it matters: the look is made of Athena's controls; under Athena's id
  // one
  //   of the two could not be registered.
  look::LookRegistry registry;
  ASSERT_TRUE(fvwmlook::register_fvwm_look(registry).has_value());
  const auto again = fvwmlook::register_fvwm_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);
  const auto found =
      registry.find(fvwmlook::fvwm_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  EXPECT_EQ((*found)->info().id, "fvwm");
  EXPECT_EQ((*found)->info().display_name, "fvwm");
  EXPECT_EQ((*found)->info().required, look::ConformanceLevel::c1);
}

TEST(FvwmLookTest, HasTheColorsOfOpenBsd) {
  // What is tested: fvwm_palette() in both variants, and what the look
  // supplies. Success criteria: a blue frame for the active window, a dark red
  // one for the
  //   others, gray titles in both variants; the controls are black on white and
  //   the other way round; the look supplies the same palette.
  // Why it matters: the frame of fvwm takes its colors from the palette; with
  //   Athena's it would be green.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const look::Palette palette = fvwmlook::fvwm_palette(dark);
    EXPECT_EQ(palette.get(ColorRole::window_tab), color(0x0000FF));
    EXPECT_EQ(palette.get(ColorRole::window_inactive_tab), color(0x8B0000));
    EXPECT_EQ(palette.get(ColorRole::window_text), color(0xBEBEBE));
    EXPECT_EQ(palette.get(ColorRole::window_inactive_text), color(0xBEBEBE));
    EXPECT_EQ(palette.get(ColorRole::panel_background),
              color(dark ? 0x000000 : 0xFFFFFF));
    EXPECT_EQ(palette.get(ColorRole::panel_text),
              color(dark ? 0xFFFFFF : 0x000000));
    const auto supplied =
        fvwmlook::create_fvwm_look()->colors(dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(ColorRole::failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(FvwmLookTest, FramesTheActiveWindowInTheAccent) {
  // What is tested: fvwm_palette() with a green accent, a yellow one and an
  //   invalid one.
  // Success criteria: the active window has the green, the others stay dark
  // red;
  //   the title on the yellow is black; the invalid color (a NaN) gives
  //   OpenBSD's blue.
  // Why it matters: gray on yellow could not be read, a NaN would draw nothing.
  const look::Palette green = fvwmlook::fvwm_palette(false, color(0x3A9104));
  EXPECT_EQ(green.get(ColorRole::window_tab), color(0x3A9104));
  EXPECT_EQ(green.get(ColorRole::window_text), color(0xBEBEBE));
  EXPECT_EQ(green.get(ColorRole::window_inactive_tab), color(0x8B0000));
  EXPECT_EQ(fvwmlook::fvwm_palette(false, color(0xF9E440))
                .get(ColorRole::window_text),
            color(0x000000));
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(fvwmlook::fvwm_palette(false, broken).get(ColorRole::window_tab),
            color(0x0000FF));
}

TEST(FvwmLookTest, HasTheControlsOfAthena) {
  // What is tested: signs of Athena's controls in the look: no arrows in scroll
  //   bars, black menu selections, a button's height of a line and 6 pixels.
  // Success criteria: all three.
  // Why it matters: OpenBSD's own programs are drawn by the Athena widgets;
  // with
  //   other controls the look would be fvwm around a stranger.
  const auto look = fvwmlook::create_fvwm_look();
  EXPECT_FALSE(look->has_scroll_bar_arrows());
  const look::Palette palette = fvwmlook::fvwm_palette(false);
  EXPECT_EQ(look->list_item_text_color(palette, look::ControlState::activated,
                                       look::ListKind::list),
            color(0xFFFFFF));
  const text::TextSystem& system = text::TextSystem::get_default();
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_EQ(look->control_height(look::ControlKind::button, system),
            std::ceil(font.ascent + font.descent + font.leading) + 6);
}

}  // namespace

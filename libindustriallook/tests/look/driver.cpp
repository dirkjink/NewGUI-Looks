// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libindustriallook/industrial_look.hpp>

#include <gtest/gtest.h>
#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/display_list.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/image_registry.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/gfx/skia_backend.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/test/image.hpp>
#include <libngui/test/look_calls.hpp>
#include <libngui/test/render.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <limits>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// The names GoogleTest looks up beside the type.
namespace ngui::test {
// NOLINTNEXTLINE(readability-identifier-naming,misc-use-internal-linkage)
void PrintTo(const Rgba8& color, std::ostream* out) {
  *out << '(' << int{color.r} << ", " << int{color.g} << ", " << int{color.b}
       << ", " << int{color.a} << ')';
}
}  // namespace ngui::test

namespace {

using namespace ngui;
using look::ColorRole;
using look::ControlState;
using look::ControlStateFlags;
using test::Rgba8;

constexpr Rgba8 rgb(std::uint32_t value) {
  return {.r = static_cast<std::uint8_t>(value >> 16U),
          .g = static_cast<std::uint8_t>(value >> 8U),
          .b = static_cast<std::uint8_t>(value),
          .a = 255};
}

constexpr gfx::Color color(std::uint32_t value) {
  const Rgba8 pixel = rgb(value);
  return gfx::Color::from_rgba8(pixel.r, pixel.g, pixel.b, 255);
}

using Drawing = std::function<void(const look::ControlLook&, look::DrawContext&,
                                   gfx::Rect&)>;

// What \a draw leaves on the window's background, width x height pixels at
// scale 1; \a draw gets the whole area as its rectangle.
test::Image drawn(float width, float height, const Drawing& draw,
                  bool dark = false) {
  const look::Palette palette = industriallook::industrial_palette(dark);
  const gfx::Rect area{0, 0, width, height};
  gfx::Canvas canvas(area);
  canvas.fill_rect(area, {.color = palette.get(ColorRole::panel_background)});
  const gfx::extension::Caps caps;
  look::DrawContext context{.canvas = canvas,
                            .caps = caps,
                            .palette = palette,
                            .text = text::TextSystem::get_default(),
                            .scale = 1};
  gfx::Rect rect = area;
  draw(*industriallook::create_industrial_look(), context, rect);
  gfx::SkiaBackend backend;
  auto image = test::render_to_image(backend, *canvas.finish());
  if (!image.has_value()) {
    ADD_FAILURE() << image.error().message;
    return {};
  }
  return *image;
}

// Whether two pixels are the same but for rounding.
testing::AssertionResult is_near(const Rgba8& actual, const Rgba8& expected,
                                 int tolerance = 2) {
  if (std::abs(actual.r - expected.r) <= tolerance &&
      std::abs(actual.g - expected.g) <= tolerance &&
      std::abs(actual.b - expected.b) <= tolerance) {
    return testing::AssertionSuccess();
  }
  return testing::AssertionFailure()
         << testing::PrintToString(actual) << " instead of "
         << testing::PrintToString(expected);
}

Rgba8 pixel(const gfx::Color& given) {
  const auto channel = [](float value) {
    return static_cast<std::uint8_t>(std::lround(value * 255));
  };
  return {.r = channel(given.r),
          .g = channel(given.g),
          .b = channel(given.b),
          .a = 255};
}

constexpr Rgba8 white = rgb(0xFFFFFF);
constexpr Rgba8 black = rgb(0x000000);

// The colors measured with GTK 2.6 in Debian 3.1 (docs/industrial-look.md,
// "Colors" and "Tones").
constexpr Rgba8 paper = rgb(0xF6F6F6);
constexpr Rgba8 pressed = rgb(0xD9D9D9);
constexpr Rgba8 off = rgb(0xD9D9D9);
constexpr Rgba8 line = rgb(0x9A9A9A);
constexpr Rgba8 hover_line = rgb(0xABABAB);
constexpr Rgba8 pressed_line = rgb(0x888888);
constexpr Rgba8 off_line = rgb(0xB4B4B4);
constexpr Rgba8 corner = rgb(0xC8C8C8);
constexpr Rgba8 rail = rgb(0xD3D3D3);
constexpr Rgba8 rail_line = rgb(0xC2C2C2);
constexpr Rgba8 lane = rgb(0xDBDBDB);
constexpr Rgba8 lane_line = rgb(0xCDCDCD);
constexpr Rgba8 bar_line = rgb(0xADADAD);
constexpr Rgba8 gray = rgb(0x757575);
constexpr Rgba8 chosen = rgb(0x6484A4);
constexpr Rgba8 chosen_line = rgb(0x3D5368);

float seen(const gfx::Color& given) {
  return (0.3F * given.r) + (0.59F * given.g) + (0.11F * given.b);
}

// The pixels of \a image from (x, y) on that are near \a wanted, a row a line.
std::string pattern(const test::Image& image, const gfx::Rect& area,
                    const Rgba8& wanted) {
  std::string rows;
  for (auto y = static_cast<std::int32_t>(area.y0);
       y < static_cast<std::int32_t>(area.y1); y++) {
    for (auto x = static_cast<std::int32_t>(area.x0);
         x < static_cast<std::int32_t>(area.x1); x++) {
      rows += is_near(image.at(x, y), wanted) ? '#' : '.';
    }
    rows += '\n';
  }
  return rows;
}

std::int64_t count(const std::string& rows) {
  return std::ranges::count(rows, '#');
}

test::Image button(ControlStateFlags flags, bool dark = false) {
  return drawn(
      80, 25,
      [flags](const look::ControlLook& look, look::DrawContext& context,
              gfx::Rect& rect) {
        const gfx::Color base{};
        look.draw_button_frame(context, rect, base, base, flags);
        look.draw_button_background(context, rect, base, flags);
      },
      dark);
}

// Shapes each text as one glyph, so that its color is recorded; the default
// text system of a test has no font.
class OneGlyphText : public text::TextSystem {
 public:
  [[nodiscard]] float font_size(text::FontRole /*role*/) const override {
    return 14;
  }
  [[nodiscard]] text::FontHeight height(
      text::FontRole /*role*/) const override {
    return {.ascent = 11, .descent = 3, .leading = 0};
  }
  [[nodiscard]] float string_width(std::string_view /*text*/,
                                   text::FontRole /*role*/) const override {
    return 10;
  }
  [[nodiscard]] std::string truncate(std::string_view text, float /*width*/,
                                     text::TruncationMode /*mode*/,
                                     text::FontRole /*role*/) const override {
    return std::string(text);
  }
  [[nodiscard]] text::ShapedText shape(std::string_view /*text*/,
                                       text::FontRole /*role*/) const override {
    text::ShapedText shaped;
    shaped.font = 1;
    shaped.size_px = 14;
    shaped.glyphs.push_back(1);
    shaped.positions.emplace_back(0.0F, 0.0F);
    shaped.advance = 10;
    return shaped;
  }
};

std::vector<test::LookCall> every_call(const look::ControlLook& look) {
  std::vector<test::LookCall> calls = test::every_look_call(look);
  for (test::LookCall& call : test::every_added_look_call(look)) {
    calls.push_back(std::move(call));
  }
  return calls;
}

TEST(IndustrialLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_industrial_look() twice in one registry, and
  // find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "industrial", the name
  //   "Industrial" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(industriallook::register_industrial_look(registry).has_value());
  const auto again = industriallook::register_industrial_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(industriallook::industrial_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "industrial");
  EXPECT_EQ(info.display_name, "Industrial");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(IndustrialLookTest, HasTheColorsOfXimian) {
  // What is tested: industrial_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors in the light variant; in both, text
  //   can be read on what it stands on; the look supplies the same.
  // Why it matters: the colors are most of what one knows a look by; NewGUI
  //   writes menu bars and drop-downs in the color of the menus' items, which
  //   on a dark window must not be black.
  using enum ColorRole;
  const look::Palette light = industriallook::industrial_palette(false);
  struct Role {
    ColorRole role = ColorRole::panel_background;
    Rgba8 expected{};
  };
  for (const Role& check :
       {Role{.role = panel_background, .expected = paper},
        Role{.role = menu_background, .expected = paper},
        Role{.role = panel_text, .expected = black},
        Role{.role = list_background, .expected = white},
        Role{.role = list_selected_background, .expected = chosen},
        Role{.role = list_selected_item_text, .expected = white},
        Role{.role = menu_selected_background, .expected = chosen},
        Role{.role = window_tab, .expected = chosen},
        Role{.role = window_text, .expected = white},
        Role{.role = window_inactive_tab, .expected = paper},
        Role{.role = window_inactive_text, .expected = rgb(0xA8A8A8)},
        Role{.role = window_border, .expected = black},
        Role{.role = status_bar, .expected = white},
        Role{.role = tool_tip_background, .expected = rgb(0xE6E6E6)}}) {
    EXPECT_TRUE(is_near(pixel(light.get(check.role)), check.expected))
        << static_cast<int>(check.role);
  }
  struct Pair {
    ColorRole text;
    ColorRole below;
  };
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const look::Palette palette = industriallook::industrial_palette(dark);
    for (const Pair& pair :
         {Pair{.text = panel_text, .below = panel_background},
          Pair{.text = document_text, .below = document_background},
          Pair{.text = menu_item_text, .below = menu_background},
          Pair{.text = menu_item_text, .below = panel_background},
          Pair{.text = menu_selected_item_text,
               .below = menu_selected_background},
          Pair{.text = list_item_text, .below = list_background},
          Pair{.text = list_selected_item_text,
               .below = list_selected_background},
          Pair{.text = window_text, .below = window_tab},
          Pair{.text = tool_tip_text, .below = tool_tip_background}}) {
      EXPECT_GT(std::fabs(seen(palette.get(pair.text)) -
                          seen(palette.get(pair.below))),
                0.4F)
          << static_cast<int>(pair.text) << " on "
          << static_cast<int>(pair.below);
    }
    const auto supplied =
        industriallook::create_industrial_look()->colors(dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(IndustrialLookTest, FollowsTheAccent) {
  // What is tested: industrial_palette() with a green, a yellow and an invalid
  //   accent.
  // Success criteria: what is chosen and the title bar are the accent, windows
  //   and progress bars keep their color; text on yellow is black; the invalid
  //   color (a NaN) gives the look's own.
  // Why it matters: white on yellow cannot be read, and a NaN would draw
  //   nothing.
  const gfx::Color accent = color(0x4E9A06);
  const look::Palette palette =
      industriallook::industrial_palette(false, accent);
  for (const ColorRole role :
       {ColorRole::list_selected_background,
        ColorRole::menu_selected_background, ColorRole::window_tab,
        ColorRole::keyboard_navigation}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xF6F6F6));
  EXPECT_EQ(palette.get(ColorRole::status_bar), color(0xFFFFFF));
  const look::Palette yellow =
      industriallook::industrial_palette(false, color(0xFFE000));
  for (const ColorRole role :
       {ColorRole::list_selected_item_text, ColorRole::menu_selected_item_text,
        ColorRole::window_text}) {
    EXPECT_EQ(yellow.get(role), color(0x000000)) << static_cast<int>(role);
  }
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(industriallook::industrial_palette(false, broken)
                .get(ColorRole::window_tab),
            color(0x6484A4));
}

TEST(IndustrialLookTest, DrawsButtonsAsMeasured) {
  // What is tested: a button of 80 x 25 in every state: its line, the pixels in
  //   the upper left corner, the first two inside the line above, the last ones
  //   below, and the middle.
  // Success criteria: the measured ones: a fine line that leaves out the pixel
  //   in the corner; at rest flat with a soft shade in the lower right; white
  //   under the mouse; pressed or on darker, with a shade above and at the
  //   left; a black line for a default button.
  // Why it matters: the shades are so faint that only numbers show whether they
  //   are there, and they are what makes a flat button look raised or sunk.
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    Rgba8 outline{};
    Rgba8 corner{};
    Rgba8 first{};
    Rgba8 second{};
    Rgba8 last{};
    Rgba8 before_last{};
    Rgba8 face{};
  };
  const ControlStateFlags on = ControlState::activated;
  for (const Case& check : {Case{.name = "rest",
                                 .flags = {},
                                 .outline = line,
                                 .corner = corner,
                                 .first = paper,
                                 .second = paper,
                                 .last = paper,
                                 .before_last = rgb(0xEDEDED),
                                 .face = paper},
                            Case{.name = "hover",
                                 .flags = ControlState::hover,
                                 .outline = hover_line,
                                 .corner = rgb(0xD5D5D5),
                                 .first = white,
                                 .second = white,
                                 .last = white,
                                 .before_last = rgb(0xF7F7F7),
                                 .face = white},
                            Case{.name = "pressed",
                                 .flags = ControlState::clicked,
                                 .outline = pressed_line,
                                 .corner = rgb(0xB0B0B0),
                                 .first = rgb(0xBBBBBB),
                                 .second = rgb(0xCBCBCB),
                                 .last = rgb(0xD1D1D1),
                                 .before_last = rgb(0xD2D2D2),
                                 .face = pressed},
                            Case{.name = "on",
                                 .flags = on,
                                 .outline = pressed_line,
                                 .corner = rgb(0xB0B0B0),
                                 .first = rgb(0xBBBBBB),
                                 .second = rgb(0xCBCBCB),
                                 .last = rgb(0xD1D1D1),
                                 .before_last = rgb(0xD2D2D2),
                                 .face = pressed},
                            Case{.name = "disabled",
                                 .flags = ControlState::disabled,
                                 .outline = off_line,
                                 .corner = rgb(0xC6C6C6),
                                 .first = off,
                                 .second = off,
                                 .last = off,
                                 .before_last = rgb(0xD5D5D5),
                                 .face = off},
                            Case{.name = "default",
                                 .flags = ControlState::default_button,
                                 .outline = black,
                                 .corner = rgb(0x4D4D4D),
                                 .first = paper,
                                 .second = paper,
                                 .last = paper,
                                 .before_last = rgb(0xEDEDED),
                                 .face = paper}}) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    EXPECT_TRUE(is_near(image.at(0, 0), paper));
    for (const auto& [x, y] :
         std::vector<std::pair<std::int32_t, std::int32_t>>{
             {1, 0}, {0, 1}, {78, 0}, {79, 23}, {78, 24}}) {
      if (!check.flags.has(ControlState::default_button)) {
        EXPECT_TRUE(is_near(image.at(x, y), check.corner)) << x << ' ' << y;
      }
    }
    for (const auto& [x, y] :
         std::vector<std::pair<std::int32_t, std::int32_t>>{
             {40, 0}, {0, 12}, {40, 24}, {79, 12}, {1, 1}, {78, 23}}) {
      EXPECT_TRUE(is_near(image.at(x, y), check.outline)) << x << ' ' << y;
    }
    EXPECT_TRUE(is_near(image.at(40, 1), check.first));
    EXPECT_TRUE(is_near(image.at(1, 12), check.first));
    EXPECT_TRUE(is_near(image.at(40, 2), check.second));
    EXPECT_TRUE(is_near(image.at(40, 23), check.last));
    EXPECT_TRUE(is_near(image.at(78, 12), check.last));
    EXPECT_TRUE(is_near(image.at(40, 22), check.before_last));
    EXPECT_TRUE(is_near(image.at(77, 12), check.before_last));
    EXPECT_TRUE(is_near(image.at(40, 12), check.face));
  }
}

TEST(IndustrialLookTest, DotsTheFocus) {
  // What is tested: the row and column 3 from the edges of a button with the
  //   focus, in both variants, and of a disabled one that has it.
  // Success criteria: every other pixel has the text's color, as measured, and
  //   can be told from the surface; none when disabled.
  // Why it matters: whoever works with the keyboard sees only by it which
  //   button the space bar presses.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const test::Image image = button(ControlState::focused, dark);
    const Rgba8 dot = dark ? rgb(0xE6E6E6) : black;
    const Rgba8 face = image.at(40, 12);
    EXPECT_GT(std::abs(dot.g - face.g), 30);
    EXPECT_EQ(pattern(image, {3, 3, 13, 4}, dot), "#.#.#.#.#.\n");
    EXPECT_EQ(pattern(image, {3, 3, 4, 9}, dot), "#\n.\n#\n.\n#\n.\n");
  }
  const test::Image disabled =
      button(ControlStateFlags(ControlState::focused) | ControlState::disabled);
  EXPECT_EQ(count(pattern(disabled, {3, 3, 77, 22}, black)), 0);
}

TEST(IndustrialLookTest, FlatButtonsRiseUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, pressed
  //   and on.
  // Success criteria: nothing in the first two cases; else a button's line and
  //   surface.
  // Why it matters: tool bars are made of them; the mouse is what shows that
  //   they are buttons.
  const ControlStateFlags flat = ControlState::flat;
  EXPECT_TRUE(is_near(button(flat).at(40, 0), paper));
  EXPECT_TRUE(is_near(button(flat | ControlState::disabled).at(40, 0), paper));
  struct Case {
    ControlState state = ControlState::hover;
    Rgba8 outline{};
    Rgba8 face{};
  };
  for (const Case& check :
       {Case{
            .state = ControlState::hover, .outline = hover_line, .face = white},
        Case{.state = ControlState::clicked,
             .outline = pressed_line,
             .face = pressed},
        Case{.state = ControlState::activated,
             .outline = pressed_line,
             .face = pressed}}) {
    const test::Image image = button(flat | check.state);
    EXPECT_TRUE(is_near(image.at(40, 0), check.outline));
    EXPECT_TRUE(is_near(image.at(40, 12), check.face));
  }
}

TEST(IndustrialLookTest, EtchesDisabledLabels) {
  // What is tested: the colors and places a label is written in, the
  //   application's color being the text's: at rest, on and disabled.
  // Success criteria: once in the text's color; disabled twice, first in white
  //   a pixel to the lower right and over it in gray, as GTK does.
  // Why it matters: drawn in the other order the gray would lie under the
  //   white and could not be read.
  const OneGlyphText text;
  struct Written {
    Rgba8 color{};
    gfx::Point origin{};
  };
  const auto label = [&text](ControlStateFlags flags) {
    const look::Palette palette = industriallook::industrial_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color given = palette.get(ColorRole::control_text);
    industriallook::create_industrial_look()->draw_label(
        context, "Look", area, {}, flags | ControlState::is_control,
        layout::Alignment{.horizontal = layout::HorizontalAlignment::center,
                          .vertical = layout::VerticalAlignment::middle},
        &given);
    std::vector<Written> written;
    const gfx::DisplayListRef list = canvas.finish();
    for (const gfx::Op operation : list->ops()) {
      if (operation.code() == gfx::OpCode::draw_glyph_run) {
        const auto& run = operation.as<gfx::GlyphRunRecord>();
        written.push_back({.color = pixel(run.color), .origin = run.origin});
      }
    }
    return written;
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::activated)}) {
    const std::vector<Written> once = label(flags);
    ASSERT_EQ(once.size(), 1U);
    EXPECT_TRUE(is_near(once.front().color, black));
  }
  const std::vector<Written> twice = label(ControlState::disabled);
  ASSERT_EQ(twice.size(), 2U);
  EXPECT_TRUE(is_near(twice.front().color, white));
  EXPECT_TRUE(is_near(twice.back().color, gray));
  EXPECT_FLOAT_EQ(twice.front().origin.x, twice.back().origin.x + 1);
  EXPECT_FLOAT_EQ(twice.front().origin.y, twice.back().origin.y + 1);
}

test::Image mark(bool radio, ControlStateFlags flags, bool dark = false) {
  return drawn(
      13, 13,
      [=](const look::ControlLook& look, look::DrawContext& context,
          gfx::Rect& rect) {
        if (radio) {
          look.draw_radio_button(context, rect, {}, flags);
        } else {
          look.draw_check_box(context, rect, {}, flags);
        }
      },
      dark);
}

TEST(IndustrialLookTest, ChecksInBlack) {
  // What is tested: a check box and a radio button of 13 x 13 off, on, under
  // the
  //   mouse, pressed and disabled, a check box between on and off, and both
  //   variants.
  // Success criteria: the measured line, shadow, surface and light edge; the
  //   measured pixels of the mark that are all black; between on and off the
  //   surface is gray and has the mark; the radio button's ball is lighter at
  //   its upper left; in the dark the marks can be told from the field.
  // Why it matters: the mark is the control's value, and all that tells the two
  //   kinds apart.
  const ControlStateFlags on = ControlState::activated;
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    Rgba8 outline{};
    Rgba8 shadow{};
    Rgba8 face{};
    Rgba8 light{};
  };
  for (const Case& check : {Case{.name = "rest",
                                 .flags = {},
                                 .outline = rgb(0x9E9E9E),
                                 .shadow = rgb(0xE1E1E1),
                                 .face = rgb(0xF5F5F5),
                                 .light = white},
                            Case{.name = "hover",
                                 .flags = ControlState::hover,
                                 .outline = rgb(0xAAAAAA),
                                 .shadow = rgb(0xE5E5E5),
                                 .face = rgb(0xF7F7F7),
                                 .light = white},
                            Case{.name = "pressed",
                                 .flags = ControlState::clicked,
                                 .outline = rgb(0x868686),
                                 .shadow = rgb(0xC0C0C0),
                                 .face = rgb(0xD1D1D1),
                                 .light = rgb(0xDADADA)},
                            Case{.name = "disabled",
                                 .flags = ControlState::disabled,
                                 .outline = rgb(0xB2B2B2),
                                 .shadow = rgb(0xCDCDCD),
                                 .face = rgb(0xD5D5D5),
                                 .light = off}}) {
    SCOPED_TRACE(check.name);
    const test::Image image = mark(false, check.flags);
    EXPECT_TRUE(is_near(image.at(6, 0), check.outline));
    EXPECT_TRUE(is_near(image.at(12, 6), check.outline));
    EXPECT_TRUE(is_near(image.at(6, 1), check.shadow));
    EXPECT_TRUE(is_near(image.at(1, 6), check.shadow));
    EXPECT_TRUE(is_near(image.at(6, 6), check.face));
    EXPECT_TRUE(is_near(image.at(6, 11), check.light));
    EXPECT_TRUE(is_near(image.at(11, 6), check.light));
  }
  for (const ControlState state :
       {ControlState::activated, ControlState::partially_activated}) {
    const test::Image checked = mark(false, state);
    for (const auto& [x, y] :
         std::vector<std::pair<std::int32_t, std::int32_t>>{
             {8, 4}, {7, 5}, {4, 6}, {5, 7}, {6, 7}, {6, 8}}) {
      EXPECT_LT(checked.at(x, y).g, 0x30) << x << ' ' << y;
    }
    for (const auto& [x, y] :
         std::vector<std::pair<std::int32_t, std::int32_t>>{
             {4, 3}, {2, 9}, {10, 8}, {5, 4}}) {
      EXPECT_GT(checked.at(x, y).g, 0xC0) << x << ' ' << y;
    }
  }
  EXPECT_TRUE(is_near(mark(false, ControlState::partially_activated).at(3, 3),
                      rgb(0xCFCFCF)));
  EXPECT_TRUE(is_near(mark(false, on).at(3, 3), rgb(0xF5F5F5)));

  EXPECT_TRUE(is_near(mark(true, {}).at(7, 7), white, 8));
  EXPECT_TRUE(is_near(mark(true, {}).at(6, 0), rgb(0x9E9E9E), 8));
  EXPECT_TRUE(is_near(mark(true, {}).at(0, 0), paper));
  const test::Image dot = mark(true, on);
  EXPECT_GT(dot.at(5, 5).g, dot.at(7, 8).g + 40);
  EXPECT_LT(dot.at(7, 8).g, 0x50);
  EXPECT_GT(dot.at(3, 3).g, 0xB0);
  for (const bool radio : {false, true}) {
    const Rgba8 field = mark(radio, {}, true).at(7, 7);
    const Rgba8 marked = mark(radio, on, true).at(7, 7);
    EXPECT_GT(marked.g, field.g + 80) << radio;
  }
}

TEST(IndustrialLookTest, MarksTheFocusOfCheckBoxes) {
  // What is tested: a check box and a radio button with the focus, on and off,
  //   in both variants, against one without it.
  // Success criteria: more than eight pixels inside the line differ clearly.
  // Why it matters: in GTK the dots are around the label, which NewGUI draws
  //   without the look; without a sign in the box one would not find the focus.
  for (const bool dark : {false, true}) {
    for (const bool radio : {false, true}) {
      for (const ControlStateFlags state :
           {ControlStateFlags{}, ControlStateFlags(ControlState::activated)}) {
        const test::Image without = mark(radio, state, dark);
        const test::Image with =
            mark(radio, state | ControlState::focused, dark);
        int differing = 0;
        for (std::int32_t i = 0; i < 13 * 13; i++) {
          const int step = std::abs(with.at(i % 13, i / 13).g -
                                    without.at(i % 13, i / 13).g);
          differing += step > 40 ? 1 : 0;
        }
        EXPECT_GT(differing, 8) << dark << radio;
      }
    }
  }
}

TEST(IndustrialLookTest, DrawsTheIconOfAToolButton) {
  // What is tested: a flat button of 30 x 30 with an icon of 20 x 20 and no
  //   label, as in a tool bar: its frame, background and label drawn by the
  //   linked look.
  // Success criteria: the icon's red in the middle, the window's color at the
  //   edge.
  // Why it matters: such a button has nothing but its icon; a look that leaves
  //   it out shows an empty tool bar.
  const std::vector<std::uint8_t> red = [] {
    std::vector<std::uint8_t> bytes;
    for (int i = 0; i < 20 * 20; i++) {
      bytes.insert(bytes.end(), {255, 0, 0, 255});
    }
    return bytes;
  }();
  gfx::ImageRegistry& images = gfx::ImageRegistry::get_default();
  const auto icon =
      images.add({.width = 20, .height = 20, .stride = 80, .bytes = red});
  if (!icon.has_value()) {
    FAIL() << icon.error().message;
  }
  const test::Image tool = drawn(
      30, 30,
      [&icon](const look::ControlLook& look, look::DrawContext& context,
              gfx::Rect& rect) {
        const gfx::Color base{};
        const ControlStateFlags flat = ControlState::flat;
        look.draw_button_frame(context, rect, base, base, flat);
        look.draw_button_background(context, rect, base, flat);
        look.draw_label(
            context, "", *icon, rect, base, flat,
            layout::Alignment{.horizontal = layout::HorizontalAlignment::center,
                              .vertical = layout::VerticalAlignment::middle});
      });
  EXPECT_TRUE(is_near(tool.at(15, 15), rgb(0xFF0000)));
  EXPECT_TRUE(is_near(tool.at(1, 1), paper));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(IndustrialLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 40 x 15, off, on, and on but disabled.
  // Success criteria: off, the thumb is in the left half and the groove gray;
  //   on, it is in the right one and the rest has the accent; no accent when
  //   disabled.
  // Why it matters: NewGUI has this control and GTK 2 has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(40, 15,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const ControlStateFlags on = ControlState::activated;
  EXPECT_TRUE(is_near(toggle({}).at(10, 7), paper));
  EXPECT_TRUE(is_near(toggle({}).at(10, 0), line));
  EXPECT_TRUE(is_near(toggle({}).at(30, 7), rail));
  EXPECT_TRUE(is_near(toggle(on).at(30, 7), paper));
  EXPECT_TRUE(is_near(toggle(on).at(10, 0), chosen_line));
  EXPECT_TRUE(is_near(toggle(on).at(10, 7), chosen));
  EXPECT_TRUE(is_near(toggle(on | ControlState::disabled).at(10, 7), rail));
}

TEST(IndustrialLookTest, FillsProgressBarsInWhite) {
  // What is tested: a progress bar of 100 x 20 filled to 40 in the palette's
  //   color and in a color of the application, and one that has not begun.
  // Success criteria: the measured colors: a gray groove without the pixels in
  //   its corners, in it a white box with a line; the application's color takes
  //   the place of the white.
  // Why it matters: a bar's only message is where the color ends; white is what
  //   Industrial has there, not the accent.
  const auto progress = [](float position, std::uint32_t bar) {
    return drawn(100, 20,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(bar),
                                        position);
                 });
  };
  const test::Image image = progress(40, 0xFFFFFF);
  EXPECT_TRUE(is_near(image.at(0, 0), paper));
  EXPECT_TRUE(is_near(image.at(20, 0), rail_line));
  EXPECT_TRUE(is_near(image.at(0, 10), rail_line));
  EXPECT_TRUE(is_near(image.at(20, 1), hover_line));
  EXPECT_TRUE(is_near(image.at(20, 2), white));
  EXPECT_TRUE(is_near(image.at(20, 17), white));
  EXPECT_TRUE(is_near(image.at(20, 18), hover_line));
  EXPECT_TRUE(is_near(image.at(39, 10), hover_line));
  EXPECT_TRUE(is_near(image.at(40, 10), rail));
  EXPECT_TRUE(is_near(progress(40, 0x00C000).at(20, 10), rgb(0x00C000)));
  EXPECT_TRUE(is_near(progress(0, 0xFFFFFF).at(1, 10), rail));
}

// The dots of a grip and the pixels beside them, as measured.
constexpr std::string_view grip_rows =
    ".o...o...o...o...o.\n"
    "o#o.o#o.o#o.o#o.o#o\n"
    ".o.o.o.o.o.o.o.o.o.\n"
    "..o#o.o#o.o#o.o#o..\n"
    ".o.o.o.o.o.o.o.o.o.\n"
    "o#o.o#o.o#o.o#o.o#o\n"
    ".o...o...o...o...o.\n";

// The pixels of a grip in \a area; an upright one is laid down.
std::string grip(const test::Image& image, const gfx::Rect& area, bool upright,
                 const Rgba8& dot, const Rgba8& around) {
  std::string rows;
  for (std::int32_t across = 0; across < 7; across++) {
    for (std::int32_t along = 0; along < 19; along++) {
      const auto x = static_cast<std::int32_t>(area.x0);
      const auto y = static_cast<std::int32_t>(area.y0);
      const Rgba8 seen_there = upright ? image.at(x + across, y + along)
                                       : image.at(x + along, y + across);
      if (is_near(seen_there, dot)) {
        rows += '#';
      } else {
        rows += is_near(seen_there, around) ? 'o' : '.';
      }
    }
    rows += '\n';
  }
  return rows;
}

TEST(IndustrialLookTest, DrawsSliders) {
  // What is tested: a slider's bar that NewGUI makes 7 thick in a view of
  //   100 x 30, with one color and with two at 40 percent, in both directions;
  //   the size of the thumb, and the thumb at rest, under the mouse, held and
  //   disabled.
  // Success criteria: a groove 15 thick whatever NewGUI gives, of one color
  //   unless the application gives two, filled from below when upright; a thumb
  //   of 31 x 15 at a font of 12, along the groove, with the measured dots.
  // Why it matters: the thumb is what one takes; one that lay across the groove
  //   would be another look's.
  const auto slider = [](layout::Orientation orientation, bool filled) {
    const bool level = orientation == layout::Orientation::horizontal;
    return drawn(
        level ? 100 : 30, level ? 30 : 100,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& /*rect*/) {
          const gfx::Color bar = look.slider_bar_color(context.palette, {});
          look.draw_slider_bar(
              context,
              level ? gfx::Rect{0, 12, 100, 19} : gfx::Rect{12, 0, 19, 100}, {},
              filled ? color(0x00FF00) : bar, bar, 0.4F, {}, orientation);
        });
  };
  const auto across = layout::Orientation::horizontal;
  const auto upright = layout::Orientation::vertical;
  const test::Image one = slider(across, false);
  EXPECT_TRUE(is_near(one.at(50, 7), paper));
  EXPECT_TRUE(is_near(one.at(50, 8), rail_line));
  EXPECT_TRUE(is_near(one.at(50, 9), rail));
  EXPECT_TRUE(is_near(one.at(50, 21), rail));
  EXPECT_TRUE(is_near(one.at(50, 22), rail_line));
  EXPECT_TRUE(is_near(one.at(50, 23), paper));
  EXPECT_TRUE(is_near(one.at(0, 8), paper));
  EXPECT_TRUE(is_near(slider(across, true).at(20, 15), rgb(0x00FF00)));
  EXPECT_TRUE(is_near(slider(across, true).at(60, 15), rail));
  EXPECT_TRUE(is_near(slider(upright, true).at(15, 80), rgb(0x00FF00)));
  EXPECT_TRUE(is_near(slider(upright, true).at(15, 40), rail));

  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto look = industriallook::create_industrial_look();
  const gfx::Size size{std::round(31 * factor), std::round(15 * factor)};
  EXPECT_EQ(look->slider_thumb_size(system, across), size);
  EXPECT_EQ(look->slider_thumb_size(system, upright),
            (gfx::Size{size.h, size.w}));
  const auto thumb = [&](ControlStateFlags flags) {
    return drawn(31, 15,
                 [=](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                   given.draw_slider_thumb(context, rect, {}, flags, across);
                 });
  };
  const test::Image rest = thumb({});
  EXPECT_TRUE(is_near(rest.at(15, 0), line));
  EXPECT_TRUE(is_near(rest.at(1, 0), corner));
  EXPECT_TRUE(is_near(rest.at(5, 7), paper));
  EXPECT_EQ(grip(rest, {6, 4, 25, 11}, false, line, rgb(0xD4D4D4)), grip_rows);
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked}) {
    EXPECT_TRUE(is_near(thumb(state).at(15, 0), hover_line));
    EXPECT_TRUE(is_near(thumb(state).at(3, 7), white));
    EXPECT_EQ(
        grip(thumb(state), {6, 4, 25, 11}, false, hover_line, rgb(0xE1E1E1)),
        grip_rows)
        << static_cast<int>(state);
  }
  EXPECT_TRUE(is_near(thumb(ControlState::disabled).at(15, 0), off_line));
  EXPECT_TRUE(is_near(thumb(ControlState::disabled).at(3, 7), off));
}

TEST(IndustrialLookTest, TabsOpenToTheirPage) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, in the bar the look draws.
  // Success criteria: the selected one is two pixels higher, has the color of
  // the
  //   page and no line towards it; the other is darker, with a light edge
  //   outside and a shade towards the page, and stands on the page's line.
  // Why it matters: tabs can be at any side of their page; a line in between
  //   would cut the selected tab from what it belongs to.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const auto tab = [side](bool selected) {
      return drawn(40, 40,
                   [=](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                     gfx::Rect bar = rect;
                     look.draw_tab_frame(context, bar, {}, {},
                                         look::all_borders, BorderStyle::fancy,
                                         side);
                     if (selected) {
                       look.draw_active_tab(context, rect, {}, {},
                                            look::all_borders, side);
                     } else {
                       look.draw_inactive_tab(context, rect, {}, {},
                                              look::all_borders, side);
                     }
                   });
    };
    // the pixel \a depth from the bar's outer edge, in the middle of the tab
    const auto at_depth = [side](const test::Image& image, std::int32_t depth) {
      switch (side) {
        case look::Border::top:
          return image.at(20, depth);
        case look::Border::bottom:
          return image.at(20, 39 - depth);
        case look::Border::left:
          return image.at(depth, 20);
        case look::Border::right:
          return image.at(39 - depth, 20);
      }
      return Rgba8{};
    };
    const test::Image selected = tab(true);
    EXPECT_TRUE(is_near(at_depth(selected, 0), line));
    for (const std::int32_t depth : {1, 2, 20, 38, 39}) {
      EXPECT_TRUE(is_near(at_depth(selected, depth), paper)) << depth;
    }
    const test::Image other = tab(false);
    EXPECT_TRUE(is_near(at_depth(other, 1), paper));
    EXPECT_TRUE(is_near(at_depth(other, 2), pressed_line));
    EXPECT_TRUE(is_near(at_depth(other, 3), rgb(0xE8E8E8)));
    EXPECT_TRUE(is_near(at_depth(other, 20), pressed));
    EXPECT_TRUE(is_near(at_depth(other, 35), rgb(0xD3D3D3)));
    EXPECT_TRUE(is_near(at_depth(other, 38), rgb(0xD0D0D0)));
    EXPECT_TRUE(is_near(at_depth(other, 39), line));
  }
}

TEST(IndustrialLookTest, DrawsTheScrollBar) {
  // What is tested: a scroll bar of 15 x 100 and one of 100 x 15 with a thumb
  //   from 20 to 60, at rest and with nothing to scroll; whether the look has
  //   buttons at the ends; such a button at rest and pressed.
  // Success criteria: the measured groove, a thumb over its lines with a fine
  //   edge and the grip's dots, white under the mouse; with nothing to scroll
  //   the thumb takes the whole bar and the buttons stay as they are; arrows of
  //   the measured shape; a pressed button is darker.
  // Why it matters: the thumb shows which part of the document one sees.
  const auto bar = [](layout::Orientation orientation,
                      ControlStateFlags flags) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 15 : 100, upright ? 100 : 15,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 20, 14, 60} : gfx::Rect{20, 1, 60, 14};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const test::Image upright = bar(layout::Orientation::vertical, {});
  const test::Image across = bar(layout::Orientation::horizontal, {});
  // \a depth across the bar, \a along it
  const auto expect_at = [&](std::int32_t depth, std::int32_t along,
                             const Rgba8& expected) {
    SCOPED_TRACE(testing::Message() << depth << ", " << along);
    EXPECT_TRUE(is_near(upright.at(depth, along), expected));
    EXPECT_TRUE(is_near(across.at(along, depth), expected));
  };
  expect_at(0, 10, lane_line);
  expect_at(7, 10, lane);
  expect_at(14, 10, lane_line);
  expect_at(0, 40, bar_line);
  expect_at(1, 25, paper);
  expect_at(13, 25, rgb(0xEFEFEF));
  expect_at(7, 58, rgb(0xEFEFEF));
  expect_at(7, 19, lane);
  expect_at(7, 20, bar_line);
  expect_at(7, 59, bar_line);
  expect_at(7, 60, lane);
  const gfx::Rect dots{4, 30, 11, 49};
  EXPECT_EQ(grip(upright, dots, true, bar_line, lane), grip_rows);
  EXPECT_EQ(grip(across, {30, 4, 49, 11}, false, bar_line, lane), grip_rows);
  const test::Image hot =
      bar(layout::Orientation::vertical, ControlState::hover);
  EXPECT_TRUE(is_near(hot.at(7, 25), white));
  EXPECT_TRUE(is_near(hot.at(0, 40), hover_line));
  const test::Image idle =
      bar(layout::Orientation::vertical, ControlState::disabled);
  EXPECT_TRUE(is_near(idle.at(7, 0), bar_line));
  EXPECT_TRUE(is_near(idle.at(7, 10), paper));
  EXPECT_TRUE(
      industriallook::create_industrial_look()->has_scroll_bar_arrows());

  const auto end = [](ControlStateFlags flags, bool down) {
    return drawn(15, 15,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& /*rect*/) {
                   look.draw_scroll_bar_button(context, {1, 1, 14, 14}, {}, {},
                                               flags, look::ArrowDirection::up,
                                               layout::Orientation::vertical,
                                               down);
                 });
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::disabled)}) {
    const test::Image rest = end(flags, false);
    EXPECT_TRUE(is_near(rest.at(7, 0), bar_line));
    EXPECT_TRUE(is_near(rest.at(7, 1), paper));
    EXPECT_TRUE(is_near(rest.at(13, 7), rgb(0xEFEFEF)));
    EXPECT_EQ(pattern(rest, {4, 4, 11, 10}, rgb(0x333333)),
              ".......\n"
              "...#...\n"
              "..###..\n"
              ".#####.\n"
              "#######\n"
              ".......\n");
  }
  EXPECT_TRUE(is_near(end(ControlState::hover, false).at(3, 3), white));
  EXPECT_TRUE(is_near(end({}, true).at(3, 3), pressed));
  EXPECT_TRUE(is_near(end({}, true).at(7, 0), pressed_line));
}

TEST(IndustrialLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 24 with an open title; a menu of 66 x 70
  //   with a selected item of 21, the marks of items and the arrow of one with
  //   a submenu; the room for a shadow; the color of an open title's text.
  // Success criteria: the measured lines of bar and menu; the item is a box in
  //   the accent with a darker line, a pixel beside the menu's line; the open
  //   title is the same; mark and arrow have the color of the text beside them,
  //   and the mark stands in a box; no shadow.
  // Why it matters: the selected item is what a click chooses; an arrow in the
  //   color of the item would vanish.
  const test::Image bar =
      drawn(60, 24,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_menu_bar_background(context, rect, {}, {});
              gfx::Rect title{4, 1, 40, 22};
              look.draw_menu_bar_item_background(context, title, {},
                                                 ControlState::activated);
            });
  EXPECT_TRUE(is_near(bar.at(50, 0), rgb(0xE4E4E4)));
  EXPECT_TRUE(is_near(bar.at(50, 5), paper));
  EXPECT_TRUE(is_near(bar.at(50, 23), rgb(0xE4E4E4)));
  EXPECT_TRUE(is_near(bar.at(20, 1), chosen_line));
  EXPECT_TRUE(is_near(bar.at(20, 2), chosen));
  EXPECT_TRUE(is_near(bar.at(20, 21), chosen_line));

  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const test::Image menu = drawn(
      66, 70,
      [](const look::ControlLook& look, look::DrawContext& context,
         gfx::Rect& rect) {
        const gfx::Color text = context.palette.get(ColorRole::menu_item_text);
        const gfx::Color selected =
            context.palette.get(ColorRole::menu_selected_item_text);
        look.draw_menu_background(context, rect, {}, {});
        EXPECT_EQ(rect, (gfx::Rect{1, 1, 65, 69}));
        gfx::Rect item{1, 2, 65, 23};
        look.draw_menu_item_background(context, item, {},
                                       ControlState::activated);
        gfx::Rect arrow{44, 2, 60, 23};
        look.draw_arrow_shape(context, arrow, selected,
                              look::ArrowDirection::right, {}, menu_tint);
        look.draw_menu_item_mark(context, {1, 40, 30, 61}, text, {});
      });
  EXPECT_TRUE(is_near(menu.at(0, 35), rail_line));
  EXPECT_TRUE(is_near(menu.at(1, 35), paper));
  EXPECT_TRUE(is_near(menu.at(65, 35), rail_line));
  EXPECT_TRUE(is_near(menu.at(1, 12), paper));
  EXPECT_TRUE(is_near(menu.at(2, 12), chosen_line));
  EXPECT_TRUE(is_near(menu.at(3, 12), chosen));
  EXPECT_TRUE(is_near(menu.at(30, 2), chosen_line));
  EXPECT_TRUE(is_near(menu.at(30, 22), chosen_line));
  EXPECT_EQ(count(pattern(menu, {44, 6, 60, 21}, white)), 16);
  int dark_pixels = 0;
  for (std::int32_t i = 0; i < 12 * 12; i++) {
    dark_pixels += menu.at(10 + (i % 12), 44 + (i / 12)).g < 0x60 ? 1 : 0;
  }
  EXPECT_GE(dark_pixels, 10);
  EXPECT_TRUE(is_near(menu.at(16, 44), rgb(0x9E9E9E), 6));
  for (const bool dark : {false, true}) {
    EXPECT_EQ(
        industriallook::create_industrial_look()->menu_bar_item_text_color(
            industriallook::industrial_palette(dark)),
        color(0xFFFFFF));
  }
  EXPECT_EQ(industriallook::create_industrial_look()->menu_shadow_insets(),
            look::Insets{});
}

TEST(IndustrialLookTest, DropDownsHaveTwoArrows) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 27 at rest, with
  //   the focus, under the mouse and disabled: its border, surface and what is
  //   at its right.
  // Success criteria: a flat box; 20 from its end a line that leaves 6 pixels
  //   free above and below; behind that the two measured arrows; the focus dots
  //   lie beside the line, which NewGUI leaves visible; gray when disabled.
  // Why it matters: the sign tells it from a button.
  const auto field = [](ControlStateFlags flags) {
    return drawn(80, 27,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   look.draw_menu_field_frame(context, rect, base, base, flags);
                   // the bar knows nothing of the focus
                   ControlStateFlags bar = flags;
                   bar.set(ControlState::focused, false);
                   look.draw_menu_field_background(context, rect, base, true,
                                                   bar);
                 });
  };
  const float factor =
      text::TextSystem::get_default().font_size(text::FontRole::plain) / 12;
  if (factor != 1) {
    GTEST_SKIP() << "the pixels are those of a font of 12";
  }
  const test::Image rest = field({});
  EXPECT_TRUE(is_near(rest.at(40, 0), line));
  EXPECT_TRUE(is_near(rest.at(1, 0), corner));
  EXPECT_TRUE(is_near(rest.at(40, 22), paper));
  EXPECT_EQ(count(pattern(rest, {60, 1, 61, 26}, line)), 15);
  EXPECT_TRUE(is_near(rest.at(60, 6), line));
  EXPECT_TRUE(is_near(rest.at(60, 20), line));
  EXPECT_EQ(pattern(rest, {65, 7, 74, 19}, black),
            "....#....\n"
            "...###...\n"
            "..#####..\n"
            ".#######.\n"
            ".........\n"
            ".........\n"
            ".........\n"
            ".........\n"
            ".#######.\n"
            "..#####..\n"
            "...###...\n"
            "....#....\n");
  EXPECT_EQ(pattern(field(ControlState::focused), {1, 1, 11, 2}, black),
            "#.#.#.#.#.\n");
  EXPECT_TRUE(is_near(field(ControlState::hover).at(40, 13), white));
  EXPECT_TRUE(is_near(field(ControlState::hover).at(40, 0), hover_line));
  const test::Image disabled = field(ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(40, 13), off));
  EXPECT_EQ(count(pattern(disabled, {62, 3, 77, 24}, black)), 0);
  EXPECT_EQ(count(pattern(disabled, {62, 3, 77, 24}, gray)), 32);
}

TEST(IndustrialLookTest, SpinnerButtonsLieBesideTheField) {
  // What is tested: a spinner's button of 20 x 23 at rest, pressed as NewGUI's
  //   spinner says it (activated) and as other controls do (clicked), and
  //   disabled.
  // Success criteria: a flat button behind the field's line; both ways of
  //   pressing it make it darker; the sign's area is right of the line.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  gfx::Rect area{};
  const auto spinner = [&area](ControlStateFlags flags) {
    return drawn(20, 23,
                 [flags, &area](const look::ControlLook& look,
                                look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_spinner_button(context, rect, {}, flags,
                                            look::Border::top |
                                                look::Border::bottom |
                                                look::Border::right);
                   area = rect;
                 });
  };
  const test::Image rest = spinner({});
  EXPECT_TRUE(is_near(rest.at(0, 11), line));
  EXPECT_TRUE(is_near(rest.at(1, 11), paper));
  EXPECT_TRUE(is_near(rest.at(10, 11), paper));
  EXPECT_EQ(area, (gfx::Rect{1, 0, 20, 23}));
  EXPECT_TRUE(is_near(spinner(ControlState::hover).at(10, 11), white));
  for (const ControlState held :
       {ControlState::activated, ControlState::clicked}) {
    EXPECT_TRUE(is_near(spinner(held).at(10, 11), pressed));
  }
  EXPECT_TRUE(is_near(spinner(ControlState::disabled).at(10, 11), off));
}

TEST(IndustrialLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 100 x 23 in its states and
  //   both variants, and the backgrounds the look names for its text and for
  //   selected text.
  // Success criteria: a line with cut corners around white, or a pale brown;
  //   neither the mouse nor the focus changes them; red when invalid; the
  //   background named is the one drawn; text can be read on the selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text.
  const auto look = industriallook::create_industrial_look();
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    Rgba8 inside{};
  };
  const look::Palette light = industriallook::industrial_palette(false);
  for (const Case& check :
       {Case{.name = "rest", .flags = {}, .inside = white},
        Case{.name = "hover", .flags = ControlState::hover, .inside = white},
        Case{.name = "focus", .flags = ControlState::focused, .inside = white},
        Case{.name = "disabled",
             .flags = ControlState::disabled,
             .inside = rgb(0xEEEBE7)}}) {
    SCOPED_TRACE(check.name);
    const test::Image image =
        drawn(100, 23,
              [&](const look::ControlLook& given, look::DrawContext& context,
                  gfx::Rect& rect) {
                given.draw_text_control_border(context, rect, {}, check.flags);
              });
    EXPECT_TRUE(is_near(image.at(50, 0), line));
    EXPECT_TRUE(is_near(image.at(50, 22), line));
    EXPECT_TRUE(is_near(image.at(1, 0), corner));
    EXPECT_TRUE(is_near(image.at(50, 1), check.inside));
    EXPECT_TRUE(is_near(image.at(1, 11), check.inside));
    EXPECT_TRUE(is_near(image.at(50, 21), check.inside));
    EXPECT_TRUE(is_near(image.at(50, 11), check.inside));
    const auto background =
        look->text_control_background(light, {}, check.flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), check.inside));
  }
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const test::Image invalid = drawn(
        100, 23,
        [](const look::ControlLook& given, look::DrawContext& context,
           gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, {},
                                         ControlState::invalid);
        },
        dark);
    EXPECT_GT(invalid.at(50, 0).r, invalid.at(50, 0).b + 80);
    const look::Palette palette = industriallook::industrial_palette(dark);
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_GT(std::fabs(seen(*selection) -
                        seen(palette.get(ColorRole::document_text))),
              0.4F);
  }
}

TEST(IndustrialLookTest, FramesGroupsAndLists) {
  // What is tested: the frame of a group of 60 x 40 and its inside; that of a
  //   scroll view at rest and with the focus.
  // Success criteria: a group has a fine line with cut corners and room within;
  // a list has a gray line, which with the focus takes the accent. Why it
  // matters: NewGUI marks the chosen row alike with and without the
  //   focus; without the accent one could not see where the arrow keys go.
  gfx::Rect inside{};
  const test::Image group =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  EXPECT_TRUE(is_near(group.at(30, 0), line));
  EXPECT_TRUE(is_near(group.at(30, 1), paper));
  EXPECT_TRUE(is_near(group.at(1, 0), corner));
  EXPECT_TRUE(is_near(group.at(59, 20), line));
  EXPECT_TRUE(is_near(group.at(30, 20), paper));
  EXPECT_GE(inside.x0, 2);
  EXPECT_LE(inside.y1, 38);

  const auto list = [](ControlStateFlags flags) {
    return drawn(60, 40,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_scroll_view_frame(context, rect, {}, {}, {},
                                               BorderStyle::fancy, flags);
                 });
  };
  EXPECT_TRUE(is_near(list({}).at(30, 0), line));
  EXPECT_TRUE(is_near(list(ControlState::focused).at(30, 0), chosen));
}

TEST(IndustrialLookTest, SplittersHaveAGrip) {
  // What is tested: the splitter of a split view beside each other, 7 x 100,
  //   and of one above each other, 100 x 7; one of a single pixel.
  // Success criteria: the measured dots in the middle, along the splitter, and
  //   nothing else; nothing where there is no room.
  // Why it matters: the dots are all that shows that one can take it.
  const auto splitter = [](float width, float height) {
    return drawn(width, height,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_splitter(
                       context, rect,
                       context.palette.get(ColorRole::panel_background),
                       width < height ? layout::Orientation::horizontal
                                      : layout::Orientation::vertical);
                 });
  };
  const Rgba8 around = rgb(0xD4D4D4);
  EXPECT_EQ(grip(splitter(7, 100), {0, 40, 7, 59}, true, line, around),
            grip_rows);
  EXPECT_EQ(grip(splitter(100, 7), {40, 0, 59, 7}, false, line, around),
            grip_rows);
  EXPECT_EQ(count(pattern(splitter(7, 100), {0, 0, 7, 40}, paper)), 7 * 40);
  EXPECT_EQ(count(pattern(splitter(1, 100), {0, 0, 1, 100}, paper)), 100);
}

TEST(IndustrialLookTest, LabelsHaveOneWeightAndTheSystemsFont) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: no label is bold, the titles have the color of the ink;
  //   the look wants the desktop's font.
  // Why it matters: without the font of its settings a program stands out on
  //   the desktop.
  const auto look = industriallook::create_industrial_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(
      look->column_title_text_color(industriallook::industrial_palette(false)),
      color(0x000000));
  EXPECT_EQ(
      look->column_title_text_color(industriallook::industrial_palette(true)),
      color(0xE6E6E6));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(IndustrialLookTest, FillsTheChosenRow) {
  // What is tested: a row of 100 x 21 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest, under the mouse and pressed; the
  //   triangle of a closed and an open row.
  // Success criteria: the accent from edge to edge with white text; the mouse
  //   marks nothing; column titles are buttons; the triangles have a black
  //   outline and are white inside.
  // Why it matters: the selection is what the next command acts on.
  const auto look = industriallook::create_industrial_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const bool dark : {false, true}) {
    const look::Palette palette = industriallook::industrial_palette(dark);
    for (const look::ListKind kind :
         {look::ListKind::list, look::ListKind::outline,
          look::ListKind::columns, look::ListKind::sidebar_list,
          look::ListKind::sidebar_outline}) {
      SCOPED_TRACE(testing::Message()
                   << dark << ", " << static_cast<int>(kind));
      const auto row = [&](ControlStateFlags flags) {
        return drawn(
            100, 21,
            [kind, flags](const look::ControlLook& given,
                          look::DrawContext& context, gfx::Rect& rect) {
              given.draw_list_row(context, rect, {}, flags, kind);
            },
            dark);
      };
      EXPECT_TRUE(is_near(row(selected).at(0, 0), chosen));
      EXPECT_TRUE(is_near(row(selected).at(99, 20), chosen));
      EXPECT_EQ(row(ControlState::hover).at(50, 10), row({}).at(50, 10));
      EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
                color(0xFFFFFF));
      EXPECT_EQ(look->list_item_text_color(palette, {}, kind),
                color(dark ? 0xE6E6E6 : 0x000000));
      EXPECT_EQ(look->list_background(palette, kind),
                color(dark ? 0x2B2B2B : 0xFFFFFF));
    }
  }
  const auto title = [](ControlStateFlags flags) {
    return drawn(60, 25,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_column_title_background(context, rect, {}, flags);
                 });
  };
  EXPECT_TRUE(is_near(title({}).at(30, 0), line));
  EXPECT_TRUE(is_near(title({}).at(30, 12), paper));
  EXPECT_TRUE(is_near(title({}).at(30, 22), rgb(0xEDEDED)));
  EXPECT_TRUE(is_near(title({}).at(30, 24), line));
  EXPECT_TRUE(is_near(title(ControlState::hover).at(30, 12), white));
  EXPECT_TRUE(is_near(title(ControlState::clicked).at(30, 12), pressed));
  for (const bool open : {false, true}) {
    const test::Image latch =
        drawn(21, 21,
              [open](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                given.draw_list_latch(context, rect, {}, open, {},
                                      look::ListKind::outline);
              });
    const std::string outline = pattern(latch, {0, 0, 21, 21}, black);
    EXPECT_GT(count(outline), 6) << outline;
    EXPECT_TRUE(is_near(latch.at(open ? 10 : 9, open ? 9 : 10), white));
  }
}

TEST(IndustrialLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: a line of the font and 10 pixels for buttons, 12 for
  //   drop-downs and at least 8 for text fields, as measured; the marks and the
  //   switch are 13 and 40 x 15 times the font's size over 12, rounded.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = industriallook::create_industrial_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const text::FontHeight font = system.height(text::FontRole::plain);
  const float text_line = std::ceil(font.ascent + font.descent + font.leading);
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), text_line + 10);
  EXPECT_EQ(height(look::ControlKind::menu_field), text_line + 12);
  EXPECT_GE(height(look::ControlKind::text_control), text_line + 8);
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(13 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(40 * factor), std::round(15 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 2);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(IndustrialLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = industriallook::create_industrial_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = industriallook::industrial_palette(false);
  for (const test::LookCall& call : every_call(*look)) {
    for (const ControlState state :
         {ControlState::focused, ControlState::clicked, ControlState::activated,
          ControlState::hover, ControlState::disabled,
          ControlState::default_button}) {
      for (const gfx::Rect& given : rects) {
        SCOPED_TRACE(std::string(call.name) + " state " +
                     std::to_string(static_cast<unsigned>(state)) + " x0 " +
                     std::to_string(given.x0) + " x1 " +
                     std::to_string(given.x1));
        gfx::Canvas canvas({0, 0, 100, 40});
        look::DrawContext context{.canvas = canvas,
                                  .caps = caps,
                                  .palette = palette,
                                  .text = text::TextSystem::get_default(),
                                  .scale = 1};
        gfx::Rect rect = given;
        call.draw(context, rect, state);
        EXPECT_EQ(canvas.discarded_operations(), 0U);
      }
    }
  }
}

}  // namespace

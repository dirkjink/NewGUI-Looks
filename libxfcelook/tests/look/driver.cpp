// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libxfcelook/xfce_look.hpp>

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
  const look::Palette palette = xfcelook::xfce_palette(dark);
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
  draw(*xfcelook::create_xfce_look(), context, rect);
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

// The colors measured with GTK 2.6 and the theme of Xfce 4.0 in Debian 3.1
// (docs/xfce-look.md, "Colors" and "Shades").
constexpr Rgba8 paper = rgb(0xEAE7E4);
constexpr Rgba8 line = rgb(0xAAA29A);
constexpr Rgba8 mid = rgb(0xD5D1CD);
constexpr Rgba8 pressed = rgb(0xBFBDBB);
constexpr Rgba8 pressed_line = rgb(0x878482);
constexpr Rgba8 pressed_light = rgb(0xF7F6F6);
constexpr Rgba8 gray = rgb(0x7F7F79);
constexpr Rgba8 chosen = rgb(0x606080);
constexpr Rgba8 chosen_line = rgb(0x464656);
constexpr Rgba8 chosen_light = rgb(0x7D7DA6);
constexpr Rgba8 chosen_mid = rgb(0x62627E);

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
      80, 29,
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

TEST(XfceLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_xfce_look() twice in one registry, and
  // find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "xfce", the name
  //   "Xfce" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(xfcelook::register_xfce_look(registry).has_value());
  const auto again = xfcelook::register_xfce_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(xfcelook::xfce_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "xfce");
  EXPECT_EQ(info.display_name, "Xfce");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(XfceLookTest, HasItsMeasuredColors) {
  // What is tested: xfce_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors in the light variant; in both, text
  //   can be read on what it stands on; the look supplies the same.
  // Why it matters: the colors are most of what one knows a look by; NewGUI
  //   writes menu bars and drop-downs in the color of the menus' items, which
  //   on a dark window must not be black.
  using enum ColorRole;
  const look::Palette light = xfcelook::xfce_palette(false);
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
        Role{.role = window_inactive_tab, .expected = pressed},
        Role{.role = window_inactive_text, .expected = black},
        Role{.role = window_border, .expected = black},
        Role{.role = status_bar, .expected = chosen},
        Role{.role = tool_tip_background, .expected = paper}}) {
    EXPECT_TRUE(is_near(pixel(light.get(check.role)), check.expected))
        << static_cast<int>(check.role);
  }
  struct Pair {
    ColorRole text;
    ColorRole below;
  };
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const look::Palette palette = xfcelook::xfce_palette(dark);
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
        xfcelook::create_xfce_look()->colors(dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(XfceLookTest, FollowsTheAccent) {
  // What is tested: xfce_palette() with a green, a yellow and an invalid
  //   accent.
  // Success criteria: what is chosen, the title bar and progress bars are the
  //   accent, windows keep their color; text on yellow is black; the invalid
  //   color (a NaN) gives the look's own.
  // Why it matters: white on yellow cannot be read, and a NaN would draw
  //   nothing.
  const gfx::Color accent = color(0x4E9A06);
  const look::Palette palette = xfcelook::xfce_palette(false, accent);
  for (const ColorRole role :
       {ColorRole::list_selected_background,
        ColorRole::menu_selected_background, ColorRole::window_tab,
        ColorRole::keyboard_navigation, ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xEAE7E4));
  const look::Palette yellow = xfcelook::xfce_palette(false, color(0xFFE000));
  for (const ColorRole role :
       {ColorRole::list_selected_item_text, ColorRole::menu_selected_item_text,
        ColorRole::window_text}) {
    EXPECT_EQ(yellow.get(role), color(0x000000)) << static_cast<int>(role);
  }
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(xfcelook::xfce_palette(false, broken).get(ColorRole::window_tab),
            color(0x606080));
}

TEST(XfceLookTest, DrawsButtonsAsMeasured) {
  // What is tested: a button of 80 x 29 in every state: its line and corners,
  //   the edges inside the line, and three rows of the gradient.
  // Success criteria: the measured ones: a dark line with lighter corners; a
  //   light edge above and at the left; a gradient that gets lighter downwards;
  //   the accent under the mouse; pressed or on darker with the light edge
  //   below and at the right; disabled and default buttons like one at rest.
  // Why it matters: the gradient and the edges are what one knows Xfce 4.0 by,
  //   and the edges alone tell a button that is on from one that is not.
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    Rgba8 outline{};
    Rgba8 corner{};
    Rgba8 upper{};
    Rgba8 lower{};
    Rgba8 first{};
    Rgba8 middle{};
    Rgba8 last{};
  };
  const Case rest{.name = "rest",
                  .flags = {},
                  .outline = line,
                  .corner = mid,
                  .upper = white,
                  .lower = mid,
                  .first = rgb(0xC4BEB7),
                  .middle = rgb(0xDFDBD7),
                  .last = rgb(0xF9F8F7)};
  Case off = rest;
  off.name = "disabled";
  off.flags = ControlState::disabled;
  Case standard = rest;
  standard.name = "default";
  standard.flags = ControlState::default_button;
  const Case held{.name = "pressed",
                  .flags = ControlState::clicked,
                  .outline = pressed_line,
                  .corner = pressed,
                  .upper = pressed,
                  .lower = pressed_light,
                  .first = rgb(0xA19E9C),
                  .middle = rgb(0xCBCAC8),
                  .last = rgb(0xF5F5F4)};
  Case on = held;
  on.name = "on";
  on.flags = ControlState::activated;
  const Case hot{.name = "hover",
                 .flags = ControlState::hover,
                 .outline = chosen_line,
                 .corner = chosen_mid,
                 .upper = chosen_light,
                 .lower = chosen_mid,
                 .first = rgb(0x57576C),
                 .middle = rgb(0x848499),
                 .last = rgb(0xB1B1CC)};
  for (const Case& check : {rest, off, standard, held, on, hot}) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    const auto expect_all =
        [&](const std::vector<std::pair<std::int32_t, std::int32_t>>& places,
            const Rgba8& expected) {
          for (const auto& [x, y] : places) {
            EXPECT_TRUE(is_near(image.at(x, y), expected)) << x << ' ' << y;
          }
        };
    expect_all({{0, 0}, {79, 0}, {0, 28}, {79, 28}}, check.corner);
    expect_all({{1, 0}, {40, 0}, {0, 14}, {40, 28}, {79, 14}}, check.outline);
    expect_all({{1, 1}, {40, 1}, {1, 14}}, check.upper);
    expect_all({{78, 27}, {40, 27}, {78, 14}}, check.lower);
    expect_all({{2, 2}, {40, 2}, {77, 2}}, check.first);
    expect_all({{40, 26}}, check.last);
    EXPECT_TRUE(is_near(image.at(40, 14), check.middle, 4));
  }
}

TEST(XfceLookTest, DotsTheFocus) {
  // What is tested: the row and column 4 from the edges of a button with the
  //   focus, in both variants, and of a disabled one that has it.
  // Success criteria: every other pixel has the text's color, as measured, and
  //   can be told from the surface; none when disabled.
  // Why it matters: whoever works with the keyboard sees only by it which
  //   button the space bar presses.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const test::Image image = button(ControlState::focused, dark);
    const Rgba8 dot = dark ? rgb(0xE6E6E6) : black;
    const Rgba8 face = image.at(40, 14);
    EXPECT_GT(std::abs(dot.g - face.g), 30);
    EXPECT_EQ(pattern(image, {4, 4, 14, 5}, dot), "#.#.#.#.#.\n");
    EXPECT_EQ(pattern(image, {4, 4, 5, 10}, dot), "#\n.\n#\n.\n#\n.\n");
  }
  const test::Image disabled =
      button(ControlStateFlags(ControlState::focused) | ControlState::disabled);
  EXPECT_EQ(count(pattern(disabled, {3, 3, 77, 26}, black)), 0);
}

TEST(XfceLookTest, FlatButtonsRiseUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, pressed
  //   and on.
  // Success criteria: nothing in the first two cases; else a button's line and
  //   edge.
  // Why it matters: tool bars are made of them; the mouse is what shows that
  //   they are buttons.
  const ControlStateFlags flat = ControlState::flat;
  EXPECT_TRUE(is_near(button(flat).at(40, 0), paper));
  EXPECT_TRUE(is_near(button(flat | ControlState::disabled).at(40, 0), paper));
  struct Case {
    ControlState state = ControlState::hover;
    Rgba8 outline{};
    Rgba8 upper{};
  };
  for (const Case& check : {Case{.state = ControlState::hover,
                                 .outline = chosen_line,
                                 .upper = chosen_light},
                            Case{.state = ControlState::clicked,
                                 .outline = pressed_line,
                                 .upper = pressed},
                            Case{.state = ControlState::activated,
                                 .outline = pressed_line,
                                 .upper = pressed}}) {
    const test::Image image = button(flat | check.state);
    EXPECT_TRUE(is_near(image.at(40, 0), check.outline));
    EXPECT_TRUE(is_near(image.at(40, 1), check.upper));
  }
}

TEST(XfceLookTest, WritesLabelsInTheColorOfTheState) {
  // What is tested: the colors and places a label is written in, the
  //   application's color being the text's: at rest, on, under the mouse and
  //   disabled; and one without a color of the application, as that of a check
  //   box, under the mouse.
  // Success criteria: once in the text's color; under the mouse white on the
  //   accent of a button, black beside a check box; disabled twice, first in
  //   white a pixel to the lower right and over it in gray, as GTK does.
  // Why it matters: drawn in the other order the gray would lie under the
  //   white and could not be read, nor could black on the accent.
  const OneGlyphText text;
  struct Written {
    Rgba8 color{};
    gfx::Point origin{};
  };
  const auto label = [&text](ControlStateFlags flags, bool is_button = true) {
    const look::Palette palette = xfcelook::xfce_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color given = palette.get(ColorRole::control_text);
    xfcelook::create_xfce_look()->draw_label(
        context, "Look", area, {}, flags | ControlState::is_control,
        layout::Alignment{.horizontal = layout::HorizontalAlignment::center,
                          .vertical = layout::VerticalAlignment::middle},
        is_button ? &given : nullptr);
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
  for (const bool is_button : {false, true}) {
    const std::vector<Written> hot = label(ControlState::hover, is_button);
    ASSERT_EQ(hot.size(), 1U);
    EXPECT_TRUE(is_near(hot.front().color, is_button ? white : black));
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
      11, 11,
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

TEST(XfceLookTest, ChecksInBlack) {
  // What is tested: a check box and a radio button of 11 x 11 off, on, under
  //   the mouse, pressed and disabled, a check box between on and off, and both
  //   variants.
  // Success criteria: the measured pixels: a dark edge above and at the left, a
  //   light one below and at the right, a white face, the window's color under
  //   the mouse and disabled; the mark is a cross of 7 x 7, the dot 5 x 5, both
  //   black; between on and off there is something of its own in the box.
  // Why it matters: the mark is the control's value, and all that tells the two
  //   kinds apart.
  const ControlStateFlags on = ControlState::activated;
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    Rgba8 dark{};
    Rgba8 light{};
    Rgba8 face{};
  };
  for (const Case& check : {Case{.name = "rest",
                                 .flags = {},
                                 .dark = line,
                                 .light = white,
                                 .face = white},
                            Case{.name = "hover",
                                 .flags = ControlState::hover,
                                 .dark = line,
                                 .light = white,
                                 .face = paper},
                            Case{.name = "pressed",
                                 .flags = ControlState::clicked,
                                 .dark = pressed_line,
                                 .light = pressed_light,
                                 .face = pressed},
                            Case{.name = "disabled",
                                 .flags = ControlState::disabled,
                                 .dark = line,
                                 .light = white,
                                 .face = paper}}) {
    SCOPED_TRACE(check.name);
    const test::Image box = mark(false, check.flags);
    for (std::int32_t i = 0; i < 11; i++) {
      EXPECT_TRUE(is_near(box.at(i, 0), check.dark)) << i;
      EXPECT_TRUE(is_near(box.at(0, i), check.dark)) << i;
    }
    for (std::int32_t i = 1; i < 11; i++) {
      EXPECT_TRUE(is_near(box.at(i, 10), check.light)) << i;
      EXPECT_TRUE(is_near(box.at(10, i), check.light)) << i;
    }
    EXPECT_TRUE(is_near(box.at(5, 5), check.face));
    const test::Image radio = mark(true, check.flags);
    EXPECT_TRUE(is_near(radio.at(5, 0), check.dark));
    EXPECT_TRUE(is_near(radio.at(0, 5), check.dark));
    EXPECT_TRUE(is_near(radio.at(5, 10), check.light));
    EXPECT_TRUE(is_near(radio.at(10, 5), check.light));
    EXPECT_TRUE(is_near(radio.at(5, 5), check.face));
    EXPECT_TRUE(is_near(radio.at(0, 0), paper));
  }
  EXPECT_EQ(pattern(mark(false, on), {0, 0, 11, 11}, black),
            "...........\n"
            "...........\n"
            "..##...##..\n"
            "..###.###..\n"
            "...#####...\n"
            "....###....\n"
            "...#####...\n"
            "..###.###..\n"
            "..##...##..\n"
            "...........\n"
            "...........\n");
  EXPECT_EQ(pattern(mark(true, on), {3, 2, 8, 9}, black),
            ".....\n"
            ".###.\n"
            "#####\n"
            "#####\n"
            "#####\n"
            ".###.\n"
            ".....\n");
  EXPECT_EQ(pattern(mark(true, {}), {0, 0, 11, 11}, line),
            "...#####...\n"
            "..#.....#..\n"
            ".#.........\n"
            "#..........\n"
            "#..........\n"
            "#..........\n"
            "#..........\n"
            "#..........\n"
            ".#.........\n"
            "...........\n"
            "...........\n");
  for (const bool dark : {false, true}) {
    const Rgba8 off = mark(false, {}, dark).at(5, 5);
    const Rgba8 between =
        mark(false, ControlState::partially_activated, dark).at(5, 5);
    const Rgba8 marked = mark(false, on, dark).at(5, 5);
    EXPECT_GT(std::abs(between.g - off.g), 60) << dark;
    EXPECT_GT(std::abs(between.g - marked.g), 60) << dark;
  }
}

TEST(XfceLookTest, MarksTheFocusOfCheckBoxes) {
  // What is tested: a check box and a radio button with the focus, on and off,
  //   in both variants, against one without it.
  // Success criteria: more than eight pixels inside the edge differ clearly.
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
        for (std::int32_t i = 0; i < 11 * 11; i++) {
          const int step = std::abs(with.at(i % 11, i / 11).g -
                                    without.at(i % 11, i / 11).g);
          differing += step > 40 ? 1 : 0;
        }
        EXPECT_GT(differing, 8) << dark << radio;
      }
    }
  }
}

TEST(XfceLookTest, DrawsTheIconOfAToolButton) {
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

TEST(XfceLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 40 x 17, off, on, and on but disabled.
  // Success criteria: off, the thumb's light edge begins at the left end and
  // the
  //   groove is gray; on, it is in the right half and the rest has the accent;
  //   no accent when disabled.
  // Why it matters: NewGUI has this control and GTK 2 has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(40, 17,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const ControlStateFlags on = ControlState::activated;
  // the thumb's edge, which is white below its line
  EXPECT_TRUE(is_near(toggle({}).at(10, 2), white));
  EXPECT_TRUE(is_near(toggle({}).at(10, 0), pressed_line));
  EXPECT_FALSE(is_near(toggle({}).at(30, 2), white, 40));
  EXPECT_TRUE(is_near(toggle(on).at(30, 2), white));
  EXPECT_TRUE(is_near(toggle(on).at(10, 0), chosen_line));
  EXPECT_GT(toggle(on).at(10, 8).b, toggle(on).at(10, 8).g + 15);
  const Rgba8 disabled = toggle(on | ControlState::disabled).at(10, 8);
  EXPECT_LT(std::abs(disabled.b - disabled.g), 8);
}

TEST(XfceLookTest, FillsProgressBarsInTheAccent) {
  // What is tested: a progress bar of 90 x 20 filled to 36 in the palette's
  //   color and in a color of the application, and one that has not begun.
  // Success criteria: the measured colors: a groove with a gradient, dark above
  //   and at the left, light below and at the right; in it a box with edges the
  //   other way round and lighter corners; the application's color takes the
  //   place of the accent.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position, const Rgba8& bar) {
    return drawn(90, 20,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(
                       context, rect, {},
                       color((static_cast<std::uint32_t>(bar.r) << 16U) |
                             (static_cast<std::uint32_t>(bar.g) << 8U) | bar.b),
                       position);
                 });
  };
  const test::Image image = progress(36, chosen);
  EXPECT_TRUE(is_near(image.at(20, 0), line));
  EXPECT_TRUE(is_near(image.at(0, 10), line));
  EXPECT_TRUE(is_near(image.at(60, 19), white));
  EXPECT_TRUE(is_near(image.at(89, 10), white));
  EXPECT_TRUE(is_near(image.at(1, 1), chosen_mid));
  EXPECT_TRUE(is_near(image.at(35, 18), chosen_mid));
  EXPECT_TRUE(is_near(image.at(20, 1), chosen_light));
  EXPECT_TRUE(is_near(image.at(1, 10), chosen_light));
  EXPECT_TRUE(is_near(image.at(20, 18), chosen_line));
  EXPECT_TRUE(is_near(image.at(35, 10), chosen_line));
  EXPECT_LT(image.at(20, 2).g, image.at(20, 17).g - 60);
  EXPECT_LT(image.at(60, 1).g, image.at(60, 18).g - 40);
  EXPECT_FALSE(is_near(image.at(36, 10), chosen_line, 20));
  const Rgba8 green = progress(36, rgb(0x4E9A06)).at(20, 1);
  EXPECT_TRUE(is_near(green, rgb(0x65D000)));
  EXPECT_FALSE(is_near(progress(0, chosen).at(1, 10), chosen_light, 40));
}

// The pixels of a grip in \a area, line by line along the bar; one that lies in
// an upright bar is laid down. '#' is \a dark, 'o' its light copy.
std::string grip(const test::Image& image, const gfx::Rect& area, bool upright,
                 const Rgba8& dark) {
  std::string rows;
  const auto x0 = static_cast<std::int32_t>(area.x0);
  const auto y0 = static_cast<std::int32_t>(area.y0);
  const auto width = static_cast<std::int32_t>(area.width());
  const auto height = static_cast<std::int32_t>(area.height());
  for (std::int32_t across = 0; across < (upright ? width : height); across++) {
    for (std::int32_t along = 0; along < (upright ? height : width); along++) {
      const Rgba8 there = upright ? image.at(x0 + across, y0 + along)
                                  : image.at(x0 + along, y0 + across);
      if (is_near(there, dark)) {
        rows += '#';
      } else {
        rows += is_near(there, white) ? 'o' : '.';
      }
    }
    rows += '\n';
  }
  return rows;
}

// A grip of lines this long, with a row and a column around it.
std::string grip_of(int length) {
  const std::string empty = "............\n";
  std::string rows = empty;
  for (int i = 0; i < length; i++) {
    rows += ".#o#o#o#o#o.\n";
  }
  return rows + empty;
}

TEST(XfceLookTest, DrawsSliders) {
  // What is tested: a slider's bar that NewGUI makes 7 thick in a view of
  //   100 x 30, with one color and with two at 40 percent, in both directions;
  //   the size of the thumb, and the thumb at rest, under the mouse, held and
  //   disabled.
  // Success criteria: a groove 17 thick whatever NewGUI gives, dark at its line
  //   and light within below and at the right, of one color unless the
  //   application gives two, filled from below when upright; a thumb of 31 x 15
  //   at a font of 12, along the groove, with five measured pairs of lines,
  //   which has the accent under the mouse and held.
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
  EXPECT_TRUE(is_near(one.at(50, 6), paper));
  EXPECT_TRUE(is_near(one.at(50, 7), pressed_line));
  EXPECT_TRUE(is_near(one.at(50, 8), pressed_line));
  EXPECT_TRUE(is_near(one.at(50, 9), rgb(0xA6A4A1)));
  EXPECT_TRUE(is_near(one.at(50, 22), pressed_light));
  EXPECT_TRUE(is_near(one.at(50, 23), pressed_line));
  EXPECT_TRUE(is_near(one.at(50, 24), paper));
  // twice the green of the surface, whatever row
  const auto is_green = [](const Rgba8& pixel) {
    return pixel.g > pixel.r + 80 && pixel.g > pixel.b + 80;
  };
  EXPECT_TRUE(is_green(slider(across, true).at(20, 12)));
  EXPECT_FALSE(is_green(slider(across, true).at(60, 12)));
  EXPECT_TRUE(is_green(slider(upright, true).at(12, 62)));
  EXPECT_FALSE(is_green(slider(upright, true).at(12, 40)));

  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto look = xfcelook::create_xfce_look();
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
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::disabled)}) {
    const test::Image rest = thumb(flags);
    EXPECT_TRUE(is_near(rest.at(15, 0), line));
    EXPECT_TRUE(is_near(rest.at(0, 0), mid));
    EXPECT_TRUE(is_near(rest.at(5, 1), white));
    EXPECT_TRUE(is_near(rest.at(5, 13), mid));
    EXPECT_EQ(grip(rest, {9, 4, 21, 11}, false, line), grip_of(5));
  }
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked}) {
    EXPECT_TRUE(is_near(thumb(state).at(15, 0), chosen_line));
    EXPECT_TRUE(is_near(thumb(state).at(5, 1), chosen_light));
  }
}

TEST(XfceLookTest, TabsOpenToTheirPage) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, in the bar the look draws.
  // Success criteria: the selected one is two pixels higher, has the color of
  // the
  //   page and no line towards it; the other is darker and stands on the page's
  //   edge; the light comes from above and the left at every side.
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
    const bool lit = side == look::Border::top || side == look::Border::left;
    const test::Image selected = tab(true);
    EXPECT_TRUE(is_near(at_depth(selected, 0), lit ? white : line));
    for (const std::int32_t depth : {1, 2, 20, 38, 39}) {
      EXPECT_TRUE(is_near(at_depth(selected, depth), paper)) << depth;
    }
    const test::Image other = tab(false);
    EXPECT_TRUE(is_near(at_depth(other, 1), paper));
    EXPECT_TRUE(
        is_near(at_depth(other, 2), lit ? pressed_light : pressed_line));
    for (const std::int32_t depth : {3, 20, 38}) {
      EXPECT_TRUE(is_near(at_depth(other, depth), pressed)) << depth;
    }
    EXPECT_TRUE(is_near(at_depth(other, 39), lit ? white : line));
  }
}

TEST(XfceLookTest, DrawsTheScrollBar) {
  // What is tested: a scroll bar of 17 x 100 and one of 100 x 17 with a thumb
  //   from 20 to 60, at rest, under the mouse, held and with nothing to scroll;
  //   whether the look has buttons at the ends; such a button in every state.
  // Success criteria: the measured groove, whose gradient runs across it; the
  //   thumb with its edges and lines; neither the mouse nor a press changes it;
  //   with nothing to scroll the thumb takes the whole bar and the buttons stay
  //   as they are; arrows of the measured shape; a pressed button is darker.
  // Why it matters: the thumb shows which part of the document one sees.
  const auto bar = [](layout::Orientation orientation,
                      ControlStateFlags flags) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 17 : 100, upright ? 100 : 17,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 20, 16, 60} : gfx::Rect{20, 1, 60, 16};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover),
        ControlStateFlags(ControlState::activated)}) {
    const test::Image upright = bar(layout::Orientation::vertical, flags);
    const test::Image across = bar(layout::Orientation::horizontal, flags);
    // \a depth across the bar, \a along it
    const auto expect_at = [&](std::int32_t depth, std::int32_t along,
                               const Rgba8& expected, int tolerance) {
      SCOPED_TRACE(testing::Message() << depth << ", " << along);
      EXPECT_TRUE(is_near(upright.at(depth, along), expected, tolerance));
      EXPECT_TRUE(is_near(across.at(along, depth), expected, tolerance));
    };
    expect_at(0, 10, pressed_line, 2);
    expect_at(1, 10, pressed_line, 2);
    expect_at(2, 10, rgb(0xA6A4A1), 5);
    expect_at(15, 10, pressed_light, 2);
    expect_at(16, 10, pressed_line, 2);
    expect_at(1, 40, line, 2);
    expect_at(2, 25, white, 2);
    expect_at(14, 25, mid, 2);
    expect_at(15, 25, line, 2);
    expect_at(8, 20, line, 2);
    expect_at(8, 21, white, 2);
    expect_at(8, 58, mid, 2);
    expect_at(8, 59, line, 2);
    EXPECT_EQ(grip(upright, {4, 34, 13, 46}, true, line), grip_of(7));
    EXPECT_EQ(grip(across, {34, 4, 46, 13}, false, line), grip_of(7));
  }
  const test::Image idle =
      bar(layout::Orientation::vertical, ControlState::disabled);
  EXPECT_TRUE(is_near(idle.at(8, 1), line));
  EXPECT_TRUE(is_near(idle.at(8, 2), white));
  EXPECT_TRUE(is_near(idle.at(8, 98), line));
  EXPECT_TRUE(xfcelook::create_xfce_look()->has_scroll_bar_arrows());

  const auto end = [](ControlStateFlags flags, bool down) {
    return drawn(17, 17,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& /*rect*/) {
                   look.draw_scroll_bar_button(context, {1, 1, 16, 16}, {}, {},
                                               flags, look::ArrowDirection::up,
                                               layout::Orientation::vertical,
                                               down);
                 });
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover),
        ControlStateFlags(ControlState::disabled)}) {
    const test::Image rest = end(flags, false);
    EXPECT_TRUE(is_near(rest.at(8, 1), line));
    EXPECT_TRUE(is_near(rest.at(8, 2), white));
    EXPECT_TRUE(is_near(rest.at(14, 8), mid));
    EXPECT_EQ(count(pattern(rest, {3, 3, 14, 14}, black)), 16);
  }
  EXPECT_TRUE(is_near(end({}, true).at(8, 1), pressed_line));
  EXPECT_TRUE(is_near(end({}, true).at(8, 2), pressed_line));
  EXPECT_TRUE(is_near(end({}, true).at(14, 4), pressed_light));
}

TEST(XfceLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 24 with an open title; a menu of 66 x 70
  //   with a selected item of 21, the marks of items and the arrow of one with
  //   a submenu; the room for a shadow; the color of an open title's text.
  // Success criteria: a bar without an edge; the measured edges of the menu;
  // the
  //   item is a box in the accent with a gradient, a pixel beside the menu's
  //   edge; the open title is the same; mark and arrow have the color of the
  //   text beside them, the mark the measured shape; no shadow.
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
  for (const std::int32_t y : {0, 5, 23}) {
    EXPECT_TRUE(is_near(bar.at(50, y), paper));
  }
  EXPECT_TRUE(is_near(bar.at(20, 1), chosen_line));
  EXPECT_TRUE(is_near(bar.at(20, 2), chosen_light));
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
  EXPECT_TRUE(is_near(menu.at(0, 35), white));
  EXPECT_TRUE(is_near(menu.at(1, 35), paper));
  EXPECT_TRUE(is_near(menu.at(65, 35), line));
  EXPECT_TRUE(is_near(menu.at(30, 0), white));
  EXPECT_TRUE(is_near(menu.at(30, 69), line));
  EXPECT_TRUE(is_near(menu.at(1, 12), paper));
  EXPECT_TRUE(is_near(menu.at(2, 12), chosen_line));
  EXPECT_TRUE(is_near(menu.at(3, 12), chosen_light));
  EXPECT_TRUE(is_near(menu.at(30, 2), chosen_line));
  EXPECT_TRUE(is_near(menu.at(30, 22), chosen_line));
  EXPECT_EQ(count(pattern(menu, {44, 6, 60, 21}, white)), 16);
  EXPECT_EQ(pattern(menu, {7, 45, 19, 56}, black),
            "..........##\n"
            "........####\n"
            ".......###..\n"
            "......###...\n"
            ".....###....\n"
            "##..###.....\n"
            "######......\n"
            ".#####......\n"
            "..###.......\n"
            "...##.......\n"
            "...#........\n");
  for (const bool dark : {false, true}) {
    EXPECT_EQ(xfcelook::create_xfce_look()->menu_bar_item_text_color(
                  xfcelook::xfce_palette(dark)),
              color(0xFFFFFF));
  }
  EXPECT_EQ(xfcelook::create_xfce_look()->menu_shadow_insets(), look::Insets{});
}

TEST(XfceLookTest, DropDownsHaveTwoArrows) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 31 at rest, with
  //   the focus and disabled: its edges, surface and what is at its right.
  // Success criteria: a button's box; 11 from its end the two measured arrows;
  //   the focus dots lie beside the edge, which NewGUI leaves visible; the
  //   arrows gray with a light copy when disabled.
  // Why it matters: the sign tells it from a button.
  const auto field = [](ControlStateFlags flags) {
    return drawn(80, 31,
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
  EXPECT_TRUE(is_near(rest.at(0, 0), mid));
  EXPECT_TRUE(is_near(rest.at(40, 1), white));
  EXPECT_TRUE(is_near(rest.at(40, 2), rgb(0xC4BEB7), 4));
  EXPECT_TRUE(is_near(rest.at(40, 29), mid));
  EXPECT_EQ(pattern(rest, {64, 9, 73, 23}, black),
            ".........\n"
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
            "....#....\n"
            ".........\n");
  EXPECT_EQ(pattern(field(ControlState::focused), {1, 1, 11, 2}, black),
            "#.#.#.#.#.\n");
  const test::Image disabled = field(ControlState::disabled);
  EXPECT_EQ(count(pattern(disabled, {62, 3, 77, 28}, black)), 0);
  EXPECT_EQ(count(pattern(disabled, {62, 3, 77, 28}, gray)), 32);
}

TEST(XfceLookTest, SpinnersHaveAButtonAboveTheOther) {
  // What is tested: whether the look has a stepper; its upper button of 21 x 13
  //   at rest, pressed as NewGUI's spinner says it (activated) and disabled.
  // Success criteria: it has; the measured edges and flat surface; pressed a
  //   darker one with the edges the other way round; an arrow of 5 x 3 in the
  //   middle, gray with a light copy when disabled.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  EXPECT_TRUE(xfcelook::create_xfce_look()->has_stepper());
  const auto button_of = [](ControlStateFlags flags) {
    return drawn(21, 13,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_stepper_button(context, rect, {}, flags,
                                            look::ArrowDirection::up);
                 });
  };
  const test::Image rest = button_of({});
  EXPECT_TRUE(is_near(rest.at(10, 0), line));
  EXPECT_TRUE(is_near(rest.at(0, 0), mid));
  EXPECT_TRUE(is_near(rest.at(10, 1), white));
  EXPECT_TRUE(is_near(rest.at(10, 11), mid));
  EXPECT_TRUE(is_near(rest.at(4, 3), paper));
  EXPECT_TRUE(is_near(rest.at(4, 9), paper));
  EXPECT_EQ(pattern(rest, {7, 4, 14, 9}, black),
            ".......\n"
            "...#...\n"
            "..###..\n"
            ".#####.\n"
            ".......\n");
  const test::Image held = button_of(ControlState::activated);
  EXPECT_TRUE(is_near(held.at(10, 0), pressed_line));
  EXPECT_TRUE(is_near(held.at(10, 1), pressed));
  EXPECT_TRUE(is_near(held.at(10, 11), pressed_light));
  EXPECT_TRUE(is_near(held.at(4, 9), pressed));
  const test::Image disabled = button_of(ControlState::disabled);
  EXPECT_EQ(count(pattern(disabled, {7, 4, 15, 10}, gray)), 9);
  EXPECT_GT(count(pattern(disabled, {7, 4, 15, 10}, white)), 2);
}

TEST(XfceLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 100 x 25 in its states and
  //   both variants, and the backgrounds the look names for its text and for
  //   selected text.
  // Success criteria: a dark line and a second one within, lighter below and at
  //   the right, around white, or the window's color when disabled; neither the
  //   mouse nor the focus changes them; red when invalid; the background named
  //   is the one drawn; text can be read on the selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text.
  const auto look = xfcelook::create_xfce_look();
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    Rgba8 inside{};
  };
  const look::Palette light = xfcelook::xfce_palette(false);
  for (const Case& check :
       {Case{.name = "rest", .flags = {}, .inside = white},
        Case{.name = "hover", .flags = ControlState::hover, .inside = white},
        Case{.name = "focus", .flags = ControlState::focused, .inside = white},
        Case{.name = "disabled",
             .flags = ControlState::disabled,
             .inside = paper}}) {
    SCOPED_TRACE(check.name);
    const test::Image image =
        drawn(100, 25,
              [&](const look::ControlLook& given, look::DrawContext& context,
                  gfx::Rect& rect) {
                given.draw_text_control_border(context, rect, {}, check.flags);
              });
    EXPECT_TRUE(is_near(image.at(50, 0), line));
    EXPECT_TRUE(is_near(image.at(0, 12), line));
    EXPECT_TRUE(is_near(image.at(50, 1), mid));
    EXPECT_TRUE(is_near(image.at(50, 23), white));
    EXPECT_TRUE(is_near(image.at(50, 24), line));
    EXPECT_TRUE(is_near(image.at(0, 0), mid));
    EXPECT_TRUE(is_near(image.at(50, 2), check.inside));
    EXPECT_TRUE(is_near(image.at(2, 12), check.inside));
    EXPECT_TRUE(is_near(image.at(50, 22), check.inside));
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
        100, 25,
        [](const look::ControlLook& given, look::DrawContext& context,
           gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, {},
                                         ControlState::invalid);
        },
        dark);
    EXPECT_GT(invalid.at(50, 0).r, invalid.at(50, 0).b + 80);
    const look::Palette palette = xfcelook::xfce_palette(dark);
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_GT(std::fabs(seen(*selection) -
                        seen(palette.get(ColorRole::document_text))),
              0.4F);
  }
}

TEST(XfceLookTest, FramesGroupsAndLists) {
  // What is tested: the frame of a group of 60 x 40 and its inside; that of a
  //   scroll view at rest and with the focus.
  // Success criteria: a group has a dark line with a light copy a pixel to the
  //   lower right, and room within; a list has a dark line, which with the
  //   focus takes the accent.
  // Why it matters: NewGUI marks the chosen row alike with and without the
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
  EXPECT_TRUE(is_near(group.at(30, 1), white));
  EXPECT_TRUE(is_near(group.at(30, 2), paper));
  EXPECT_TRUE(is_near(group.at(58, 20), line));
  EXPECT_TRUE(is_near(group.at(59, 20), white));
  EXPECT_TRUE(is_near(group.at(30, 38), line));
  EXPECT_TRUE(is_near(group.at(30, 39), white));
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

TEST(XfceLookTest, SplittersHaveAGrip) {
  // What is tested: the splitter of a split view beside each other, 8 x 100,
  //   and of one above each other, 100 x 8; one of a single pixel.
  // Success criteria: the measured lines in the middle, across the splitter,
  // and
  //   nothing else; nothing where there is no room.
  // Why it matters: the lines are all that shows that one can take it.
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
  EXPECT_EQ(grip(splitter(8, 100), {1, 44, 7, 56}, true, line), grip_of(4));
  EXPECT_EQ(grip(splitter(100, 8), {44, 1, 56, 7}, false, line), grip_of(4));
  EXPECT_EQ(count(pattern(splitter(8, 100), {0, 0, 8, 40}, paper)), 8 * 40);
  EXPECT_EQ(count(pattern(splitter(1, 100), {0, 0, 1, 100}, paper)), 100);
}

TEST(XfceLookTest, LabelsHaveOneWeightAndTheSystemsFont) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: no label is bold, the titles have the color of the ink;
  //   the look wants the desktop's font.
  // Why it matters: without the font of its settings a program stands out on
  //   the desktop.
  const auto look = xfcelook::create_xfce_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(xfcelook::xfce_palette(false)),
            color(0x000000));
  EXPECT_EQ(look->column_title_text_color(xfcelook::xfce_palette(true)),
            color(0xE6E6E6));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(XfceLookTest, FillsTheChosenRow) {
  // What is tested: a row of 100 x 21 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest, under the mouse and pressed; the
  //   triangle of a closed and an open row.
  // Success criteria: the accent from edge to edge with white text; the mouse
  //   marks nothing; column titles are buttons; the triangles have a black
  //   outline and are white inside.
  // Why it matters: the selection is what the next command acts on.
  const auto look = xfcelook::create_xfce_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const bool dark : {false, true}) {
    const look::Palette palette = xfcelook::xfce_palette(dark);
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
                color(dark ? 0x282624 : 0xFFFFFF));
    }
  }
  const auto title = [](ControlStateFlags flags) {
    return drawn(60, 29,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_column_title_background(context, rect, {}, flags);
                 });
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover)}) {
    EXPECT_TRUE(is_near(title(flags).at(30, 0), line));
    EXPECT_TRUE(is_near(title(flags).at(30, 1), white));
    EXPECT_TRUE(is_near(title(flags).at(30, 2), rgb(0xC4BEB7)));
    EXPECT_TRUE(is_near(title(flags).at(30, 27), mid));
    EXPECT_TRUE(is_near(title(flags).at(30, 28), line));
  }
  EXPECT_TRUE(is_near(title(ControlState::clicked).at(30, 1), pressed));
  EXPECT_TRUE(is_near(title(ControlState::clicked).at(30, 27), pressed_light));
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

TEST(XfceLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: a line of the font and 14 pixels for buttons, 12 for
  //   drop-downs and at least 10 for text fields; the marks and the switch are
  //   11 and 40 x 17 times the font's size over 12, rounded.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = xfcelook::create_xfce_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const text::FontHeight font = system.height(text::FontRole::plain);
  const float text_line = std::ceil(font.ascent + font.descent + font.leading);
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), text_line + 14);
  EXPECT_EQ(height(look::ControlKind::menu_field), text_line + 12);
  EXPECT_GE(height(look::ControlKind::text_control), text_line + 10);
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(11 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(40 * factor), std::round(17 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 2);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(XfceLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = xfcelook::create_xfce_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = xfcelook::xfce_palette(false);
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

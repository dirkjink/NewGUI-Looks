// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libraleighlook/raleigh_look.hpp>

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
#include <array>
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
  const look::Palette palette = raleighlook::raleigh_palette(dark);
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
  draw(*raleighlook::create_raleigh_look(), context, rect);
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

// The colors measured with GTK 2.6 without a theme in Debian 3.1
// (docs/raleigh-look.md, "Colors" and "Shades").
constexpr Rgba8 paper = rgb(0xDCDAD5);
constexpr Rgba8 line = rgb(0x9E9A91);
constexpr Rgba8 mid = rgb(0xCFCDC8);
constexpr Rgba8 hover = rgb(0xEEEBE7);
constexpr Rgba8 hover_line = rgb(0xAFA699);
constexpr Rgba8 pressed = rgb(0xC4C2BD);
constexpr Rgba8 pressed_line = rgb(0x8C8982);
constexpr Rgba8 pressed_light = rgb(0xFBFBFA);
constexpr Rgba8 gray = rgb(0x757575);
constexpr Rgba8 chosen = rgb(0x4B6983);
constexpr Rgba8 chosen_line = rgb(0x3A4956);
constexpr Rgba8 chosen_light = rgb(0x5B89B1);

// The names of the measured colors in the patterns of picture().
constexpr std::array<std::pair<char, Rgba8>, 15> names{{{'#', black},
                                                        {'W', white},
                                                        {'p', paper},
                                                        {'d', line},
                                                        {'m', mid},
                                                        {'v', hover},
                                                        {'o', hover_line},
                                                        {'g', pressed},
                                                        {'D', pressed_line},
                                                        {'l', pressed_light},
                                                        {'t', gray},
                                                        {'F', chosen},
                                                        {'K', chosen_line},
                                                        {'L', chosen_light},
                                                        {'h', rgb(0x7F7F7F)}}};

// The pixels of \a area by the names of their colors, a row a line; '?' for any
// other color.
std::string picture(const test::Image& image, const gfx::Rect& area) {
  std::string rows;
  for (auto y = static_cast<std::int32_t>(area.y0);
       y < static_cast<std::int32_t>(area.y1); y++) {
    for (auto x = static_cast<std::int32_t>(area.x0);
         x < static_cast<std::int32_t>(area.x1); x++) {
      const Rgba8 there = image.at(x, y);
      const auto* const name =
          std::ranges::find_if(names, [&there](const auto& each) {
            return static_cast<bool>(is_near(there, each.second));
          });
      rows += name == names.end() ? '?' : name->first;
    }
    rows += '\n';
  }
  return rows;
}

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

TEST(RaleighLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_raleigh_look() twice in one registry, and
  // find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "raleigh", the name
  //   "Raleigh" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(raleighlook::register_raleigh_look(registry).has_value());
  const auto again = raleighlook::register_raleigh_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(raleighlook::raleigh_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "raleigh");
  EXPECT_EQ(info.display_name, "Raleigh");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(RaleighLookTest, HasItsMeasuredColors) {
  // What is tested: raleigh_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors in the light variant; in both, text
  //   can be read on what it stands on; the look supplies the same.
  // Why it matters: the colors are most of what one knows a look by; NewGUI
  //   writes menu bars and drop-downs in the color of the menus' items, which
  //   on a dark window must not be black.
  using enum ColorRole;
  const look::Palette light = raleighlook::raleigh_palette(false);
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
        Role{.role = window_inactive_tab, .expected = rgb(0xC6C4C0)},
        Role{.role = window_inactive_text, .expected = rgb(0x4F4D48)},
        Role{.role = window_border, .expected = black},
        Role{.role = status_bar, .expected = chosen},
        Role{.role = tool_tip_background, .expected = rgb(0xEEE1B3)}}) {
    EXPECT_TRUE(is_near(pixel(light.get(check.role)), check.expected))
        << static_cast<int>(check.role);
  }
  struct Pair {
    ColorRole text;
    ColorRole below;
  };
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const look::Palette palette = raleighlook::raleigh_palette(dark);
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
        raleighlook::create_raleigh_look()->colors(dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(RaleighLookTest, FollowsTheAccent) {
  // What is tested: raleigh_palette() with a green, a yellow and an invalid
  //   accent.
  // Success criteria: what is chosen, the title bar and progress bars are the
  //   accent, windows keep their color; text on yellow is black; the invalid
  //   color (a NaN) gives the look's own.
  // Why it matters: white on yellow cannot be read, and a NaN would draw
  //   nothing.
  const gfx::Color accent = color(0x4E9A06);
  const look::Palette palette = raleighlook::raleigh_palette(false, accent);
  for (const ColorRole role :
       {ColorRole::list_selected_background,
        ColorRole::menu_selected_background, ColorRole::window_tab,
        ColorRole::keyboard_navigation, ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xDCDAD5));
  const look::Palette yellow =
      raleighlook::raleigh_palette(false, color(0xFFE000));
  for (const ColorRole role :
       {ColorRole::list_selected_item_text, ColorRole::menu_selected_item_text,
        ColorRole::window_text}) {
    EXPECT_EQ(yellow.get(role), color(0x000000)) << static_cast<int>(role);
  }
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(
      raleighlook::raleigh_palette(false, broken).get(ColorRole::window_tab),
      color(0x4B6983));
}

TEST(RaleighLookTest, DrawsButtonsAsMeasured) {
  // What is tested: the upper left and the lower right corner of a button of
  //   80 x 25 in every state.
  // Success criteria: the measured pixels: at rest a white line above and at
  // the
  //   left, a black and within it a dark one on the other sides, and one color
  //   inside; lighter under the mouse; pressed or on darker, with a dark and a
  //   black line above and at the left; a black line around the default button;
  //   disabled as at rest.
  // Why it matters: the edges are all that tells a button from the window, and
  //   one that is on from one that is not.
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    std::string upper;
    std::string lower;
  };
  const std::vector<Case> cases{{.name = "rest",
                                 .flags = {},
                                 .upper = "WWWW\nWppp\nWppp\nWppp\n",
                                 .lower = "ppd#\nppd#\nddd#\n####\n"},
                                {.name = "disabled",
                                 .flags = ControlState::disabled,
                                 .upper = "WWWW\nWppp\nWppp\nWppp\n",
                                 .lower = "ppd#\nppd#\nddd#\n####\n"},
                                {.name = "hover",
                                 .flags = ControlState::hover,
                                 .upper = "WWWW\nWvvv\nWvvv\nWvvv\n",
                                 .lower = "vvo#\nvvo#\nooo#\n####\n"},
                                {.name = "pressed",
                                 .flags = ControlState::clicked,
                                 .upper = "DDDD\nD###\nD#gg\nD#gg\n",
                                 .lower = "gggl\ngggl\ngggl\nllll\n"},
                                {.name = "on",
                                 .flags = ControlState::activated,
                                 .upper = "DDDD\nD###\nD#gg\nD#gg\n",
                                 .lower = "gggl\ngggl\ngggl\nllll\n"},
                                {.name = "default",
                                 .flags = ControlState::default_button,
                                 .upper = "####\n#WWW\n#Wpp\n#Wpp\n",
                                 .lower = "pd##\ndd##\n####\n####\n"}};
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    EXPECT_EQ(picture(image, {0, 0, 4, 4}), check.upper);
    EXPECT_EQ(picture(image, {76, 21, 80, 25}), check.lower);
  }
}

TEST(RaleighLookTest, DotsTheFocus) {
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
    const Rgba8 face = image.at(40, 14);
    EXPECT_GT(std::abs(dot.g - face.g), 80);
    EXPECT_EQ(pattern(image, {3, 3, 13, 4}, dot), "#.#.#.#.#.\n");
    EXPECT_EQ(pattern(image, {3, 3, 4, 9}, dot), "#\n.\n#\n.\n#\n.\n");
  }
  const test::Image disabled =
      button(ControlStateFlags(ControlState::focused) | ControlState::disabled);
  EXPECT_EQ(count(pattern(disabled, {3, 3, 77, 22}, black)), 0);
}

TEST(RaleighLookTest, FlatButtonsRiseUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, pressed
  //   and on.
  // Success criteria: nothing in the first two cases; else a button's edges.
  // Why it matters: tool bars are made of them; the mouse is what shows that
  //   they are buttons.
  const ControlStateFlags flat = ControlState::flat;
  EXPECT_TRUE(is_near(button(flat).at(40, 0), paper));
  EXPECT_TRUE(is_near(button(flat | ControlState::disabled).at(40, 0), paper));
  EXPECT_EQ(picture(button(flat | ControlState::hover), {0, 0, 3, 3}),
            "WWW\nWvv\nWvv\n");
  for (const ControlState state :
       {ControlState::clicked, ControlState::activated}) {
    EXPECT_EQ(picture(button(flat | state), {0, 0, 3, 3}), "DDD\nD##\nD#g\n");
  }
}

TEST(RaleighLookTest, WritesLabelsInTheColorOfTheState) {
  // What is tested: the colors and places a label is written in, the
  //   application's color being the text's: at rest, on, under the mouse and
  //   disabled; and one without a color of the application, as that of a check
  //   box, under the mouse.
  // Success criteria: once in the text's color; disabled twice, first in white
  //   a pixel to the lower right and over it in gray, as GTK does.
  // Why it matters: drawn in the other order the gray would lie under the
  //   white and could not be read.
  const OneGlyphText text;
  struct Written {
    Rgba8 color{};
    gfx::Point origin{};
  };
  const auto label = [&text](ControlStateFlags flags, bool is_button = true) {
    const look::Palette palette = raleighlook::raleigh_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color given = palette.get(ColorRole::control_text);
    raleighlook::create_raleigh_look()->draw_label(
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
    EXPECT_TRUE(is_near(hot.front().color, black));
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

TEST(RaleighLookTest, ChecksInBlack) {
  // What is tested: a check box and a radio button of 13 x 13 off, on, under
  //   the mouse, pressed and disabled, and a check box between on and off.
  // Success criteria: the measured pixels: a dark and a black line above and at
  //   the left, a white and a paler one on the other sides, a white face,
  //   darker when pressed; the check mark, the bar of one in between and the
  //   dot, which are gray when disabled.
  // Why it matters: the mark is the control's value, and all that tells the two
  //   kinds apart.
  const ControlStateFlags on = ControlState::activated;
  EXPECT_EQ(picture(mark(false, on), {0, 0, 13, 13}),
            "ddddddddddddd\n"
            "d###########W\n"
            "d#WWWWWWWWWmW\n"
            "d#WWWWWWW#hmW\n"
            "d#WWWWWW##WmW\n"
            "d#WWWWW##WWmW\n"
            "d#WhhWh#WWWmW\n"
            "d#W##h#hWWWmW\n"
            "d#WWh##WWWWmW\n"
            "d#WWWW#WWWWmW\n"
            "d#WWWWWWWWWmW\n"
            "d#mmmmmmmmmmW\n"
            "dWWWWWWWWWWWW\n");
  EXPECT_EQ(
      picture(mark(false, ControlState::partially_activated), {2, 5, 11, 9}),
      "WWWWWWWWW\n"
      "W#######W\n"
      "W#######W\n"
      "WWWWWWWWW\n");
  EXPECT_EQ(picture(mark(true, on), {0, 0, 13, 13}),
            "ppppddddppppp\n"
            "ppdd#####dppp\n"
            "pd##WWWWW#dpp\n"
            "pd#WWWWWWWdpp\n"
            "d#WWW###WWWdp\n"
            "d#WW#####WWdW\n"
            "d#WW#####WWdW\n"
            "d#WW#####WWdW\n"
            "p#WWW###WWWdW\n"
            "pd#WWWWWWWdWp\n"
            "ppddWWWWWddWp\n"
            "ppppdddddWWpp\n"
            "pppppWWWWpppp\n");
  // the corner and the first pixel inside
  const auto corner = [](bool radio, ControlStateFlags flags) {
    const test::Image image = mark(radio, flags);
    return radio ? picture(image, {0, 6, 3, 7}) : picture(image, {0, 2, 3, 3});
  };
  for (const bool radio : {false, true}) {
    SCOPED_TRACE(radio);
    EXPECT_EQ(corner(radio, {}), "d#W\n");
    EXPECT_EQ(corner(radio, ControlState::hover), "o#W\n");
    EXPECT_EQ(corner(radio, ControlState::clicked), "D#g\n");
    EXPECT_EQ(corner(radio, ControlState::disabled), "d#v\n");
    const test::Image disabled = mark(radio, on | ControlState::disabled);
    EXPECT_GT(count(pattern(disabled, {2, 2, 11, 11}, gray)), 8);
    EXPECT_EQ(count(pattern(disabled, {3, 3, 11, 11}, black)), 0);
  }
  for (const bool dark : {false, true}) {
    const Rgba8 off = mark(false, {}, dark).at(6, 6);
    const Rgba8 between =
        mark(false, ControlState::partially_activated, dark).at(6, 6);
    EXPECT_GT(std::abs(between.g - off.g), 60) << dark;
  }
}

TEST(RaleighLookTest, MarksTheFocusOfCheckBoxes) {
  // What is tested: a check box and a radio button with the focus, on and off,
  //   in both variants, against one without it.
  // Success criteria: more than five pixels inside the edge differ clearly.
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
        EXPECT_GT(differing, 5) << dark << radio;
      }
    }
  }
}

TEST(RaleighLookTest, DrawsTheIconOfAToolButton) {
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

TEST(RaleighLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 40 x 16, off, on, and on but disabled.
  // Success criteria: off, the thumb's light edge begins at the left end and
  // the
  //   groove is gray; on, it is in the right half and the rest has the accent;
  //   no accent when disabled.
  // Why it matters: NewGUI has this control and GTK 2 has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(40, 16,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const ControlStateFlags on = ControlState::activated;
  EXPECT_EQ(picture(toggle({}), {0, 0, 4, 3}), "DDDD\nDWWW\nDWpp\n");
  EXPECT_EQ(picture(toggle({}), {18, 7, 22, 8}), "d#gg\n");
  EXPECT_EQ(picture(toggle(on), {0, 7, 3, 8}), "KFF\n");
  EXPECT_EQ(picture(toggle(on), {18, 7, 22, 8}), "FFWp\n");
  EXPECT_EQ(picture(toggle(on), {36, 7, 40, 8}), "pd#L\n");
  const Rgba8 disabled = toggle(on | ControlState::disabled).at(10, 8);
  EXPECT_LT(std::abs(disabled.b - disabled.g), 8);
}

TEST(RaleighLookTest, FillsProgressBarsInTheAccent) {
  // What is tested: a progress bar of 90 x 20 filled to 36 in the palette's
  //   color and in a color of the application, and one that has not begun.
  // Success criteria: the measured pixels: a groove with one line, dark above
  //   and at the left, light on the other sides; in it, a pixel away, a raised
  //   box in the accent or in the application's color.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position, std::uint32_t bar) {
    return drawn(90, 20,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(bar),
                                        position);
                 });
  };
  const test::Image image = progress(36, 0x4B6983);
  EXPECT_EQ(picture(image, {0, 0, 5, 5}),
            "DDDDD\n"
            "Dgggg\n"
            "DgLLL\n"
            "DgLFF\n"
            "DgLFF\n");
  EXPECT_EQ(picture(image, {32, 14, 38, 20}),
            "FFK#gg\n"
            "FFK#gg\n"
            "KKK#gg\n"
            "####gg\n"
            "gggggg\n"
            "llllll\n");
  EXPECT_EQ(picture(image, {87, 9, 90, 10}), "ggl\n");
  const test::Image green = progress(36, 0x4E9A06);
  EXPECT_TRUE(is_near(green.at(20, 2), rgb(0x65D000)));
  EXPECT_TRUE(is_near(green.at(20, 10), rgb(0x4E9A06)));
  EXPECT_EQ(count(pattern(progress(0, 0x4B6983), {1, 1, 89, 19}, pressed)),
            88 * 18);
}

TEST(RaleighLookTest, DrawsSliders) {
  // What is tested: a slider's bar that NewGUI makes 7 thick in a view of
  //   100 x 30, with one color and with two at 40 percent, in both directions;
  //   the size of the thumb, and the thumb at rest, under the mouse, held and
  //   disabled, in both directions.
  // Success criteria: a groove 16 thick whatever NewGUI gives, of one color
  //   unless the application gives two, filled from below when upright; a thumb
  //   of 31 x 14 at a font of 12, along the groove, with the measured edges and
  //   the line across its middle, lighter under the mouse and held.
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
  EXPECT_EQ(count(pattern(one, {50, 0, 51, 30}, pressed_line)), 1);
  EXPECT_EQ(count(pattern(one, {50, 0, 51, 30}, pressed)), 14);
  EXPECT_EQ(count(pattern(one, {50, 0, 51, 30}, pressed_light)), 1);
  const Rgba8 green = rgb(0x00FF00);
  EXPECT_TRUE(is_near(slider(across, true).at(20, 12), green));
  EXPECT_TRUE(is_near(slider(across, true).at(60, 12), pressed));
  EXPECT_TRUE(is_near(slider(upright, true).at(12, 62), green));
  EXPECT_TRUE(is_near(slider(upright, true).at(12, 40), pressed));

  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto look = raleighlook::create_raleigh_look();
  const gfx::Size size{std::round(31 * factor), std::round(14 * factor)};
  EXPECT_EQ(look->slider_thumb_size(system, across), size);
  EXPECT_EQ(look->slider_thumb_size(system, upright),
            (gfx::Size{size.h, size.w}));
  const auto thumb = [&](ControlStateFlags flags,
                         layout::Orientation orientation) {
    const bool level = orientation == layout::Orientation::horizontal;
    return drawn(level ? 31 : 14, level ? 14 : 31,
                 [=](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                   given.draw_slider_thumb(context, rect, {}, flags,
                                           orientation);
                 });
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::disabled)}) {
    const test::Image rest = thumb(flags, across);
    EXPECT_EQ(picture(rest, {12, 0, 31, 14}),
              "WWWWWWWWWWWWWWWWWW#\n"
              "pppppppppppppppppd#\n"
              "pppddppppppppppppd#\n"
              "pppdWppppppppppppd#\n"
              "pppdWppppppppppppd#\n"
              "pppdWppppppppppppd#\n"
              "pppdWppppppppppppd#\n"
              "pppdWppppppppppppd#\n"
              "pppdWppppppppppppd#\n"
              "pppdWppppppppppppd#\n"
              "pppdWppppppppppppd#\n"
              "pppWWppppppppppppd#\n"
              "dddddddddddddddddd#\n"
              "###################\n");
  }
  EXPECT_EQ(picture(thumb({}, upright), {0, 13, 14, 18}),
            "Wpppppppppppd#\n"
            "Wpppppppppppd#\n"
            "WpdddddddddWd#\n"
            "WpdWWWWWWWWWd#\n"
            "Wpppppppppppd#\n");
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked}) {
    EXPECT_EQ(picture(thumb(state, across), {0, 0, 4, 2}), "WWWW\nWvvv\n");
  }
}

TEST(RaleighLookTest, TabsOpenToTheirPage) {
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
    EXPECT_TRUE(is_near(at_depth(selected, 0), lit ? white : black));
    EXPECT_TRUE(is_near(at_depth(selected, 1), lit ? paper : line));
    for (const std::int32_t depth : {2, 20, 38, 39}) {
      EXPECT_TRUE(is_near(at_depth(selected, depth), paper)) << depth;
    }
    const test::Image other = tab(false);
    EXPECT_TRUE(is_near(at_depth(other, 1), paper));
    EXPECT_TRUE(is_near(at_depth(other, 2), lit ? pressed_light : black));
    EXPECT_TRUE(is_near(at_depth(other, 3), lit ? pressed : pressed_line));
    for (const std::int32_t depth : {4, 20, 38}) {
      EXPECT_TRUE(is_near(at_depth(other, depth), pressed)) << depth;
    }
    EXPECT_TRUE(is_near(at_depth(other, 39), lit ? white : black));
  }
}

TEST(RaleighLookTest, DrawsTheScrollBar) {
  // What is tested: a scroll bar of 16 x 100 and one of 100 x 16 with a thumb
  //   from 20 to 60, at rest, under the mouse, held and with nothing to scroll;
  //   whether the look has buttons at the ends; such buttons in every state and
  //   direction.
  // Success criteria: the measured groove; a raised thumb, lighter under the
  //   mouse and held; with nothing to scroll the thumb takes the whole bar and
  //   the arrows stay black; the measured arrows, which do not move when the
  //   button is pressed.
  // Why it matters: the thumb shows which part of the document one sees.
  const auto bar = [](layout::Orientation orientation,
                      ControlStateFlags flags) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 16 : 100, upright ? 100 : 16,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 20, 15, 60} : gfx::Rect{20, 1, 60, 15};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const auto upright = layout::Orientation::vertical;
  const auto across = layout::Orientation::horizontal;
  EXPECT_EQ(picture(bar(upright, {}), {0, 18, 16, 23}),
            "Dggggggggggggggl\n"
            "Dggggggggggggggl\n"
            "DWWWWWWWWWWWWW#l\n"
            "DWpppppppppppd#l\n"
            "DWpppppppppppd#l\n");
  EXPECT_EQ(picture(bar(across, {}), {56, 11, 62, 16}),
            "ppd#gg\n"
            "ppd#gg\n"
            "ddd#gg\n"
            "####gg\n"
            "llllll\n");
  for (const ControlState state :
       {ControlState::hover, ControlState::activated}) {
    EXPECT_EQ(picture(bar(upright, state), {0, 40, 16, 41}),
              "DWvvvvvvvvvvvo#l\n");
  }
  const test::Image idle = bar(upright, ControlState::disabled);
  EXPECT_EQ(picture(idle, {0, 0, 16, 3}),
            "DDDDDDDDDDDDDDDD\n"
            "DWWWWWWWWWWWWW#l\n"
            "DWpppppppppppd#l\n");
  EXPECT_EQ(picture(idle, {0, 40, 16, 41}), "DWpppppppppppd#l\n");
  EXPECT_TRUE(raleighlook::create_raleigh_look()->has_scroll_bar_arrows());

  const auto end = [](ControlStateFlags flags, bool down,
                      look::ArrowDirection direction) {
    return drawn(14, 14,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_scroll_bar_button(
                       context, rect, {}, {}, flags, direction,
                       layout::Orientation::vertical, down);
                 });
  };
  const auto up = look::ArrowDirection::up;
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::disabled)}) {
    EXPECT_EQ(picture(end(flags, false, up), {0, 0, 14, 14}),
              "WWWWWWWWWWWWW#\n"
              "Wpppppppppppd#\n"
              "Wpppppppppppd#\n"
              "Wpppppppppppd#\n"
              "Wppppp#pppppd#\n"
              "Wpppp###ppppd#\n"
              "Wppp#####pppd#\n"
              "Wpp#######ppd#\n"
              "Wpppppppppppd#\n"
              "Wpppppppppppd#\n"
              "Wpppppppppppd#\n"
              "Wpppppppppppd#\n"
              "Wdddddddddddd#\n"
              "##############\n");
  }
  EXPECT_EQ(picture(end(ControlState::hover, false, up), {0, 7, 14, 8}),
            "Wvv#######vvo#\n");
  EXPECT_EQ(picture(end({}, true, up), {0, 7, 14, 8}), "D#g#######gggl\n");
  // where the rows or columns of the arrow lie: its place in the button
  const std::string down =
      pattern(end({}, false, look::ArrowDirection::down), {3, 4, 10, 9}, black);
  EXPECT_EQ(down, ".......\n#######\n.#####.\n..###..\n...#...\n");
  EXPECT_EQ(
      pattern(end({}, false, look::ArrowDirection::left), {3, 3, 9, 10}, black),
      "....#.\n...##.\n..###.\n.####.\n..###.\n...##.\n....#.\n");
  EXPECT_EQ(pattern(end({}, false, look::ArrowDirection::right), {4, 3, 10, 10},
                    black),
            ".#....\n.##...\n.###..\n.####.\n.###..\n.##...\n.#....\n");
}

TEST(RaleighLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 24 with an open title; a menu of 66 x 70
  //   with a selected item of 21, the marks of items and the arrow of one with
  //   a submenu; the room for a shadow; the color of an open title's text.
  // Success criteria: the measured edges of bar and menu; the item and the open
  //   title are flat in the accent; mark and arrow have the color of the text
  //   beside them, the mark the measured shape; no shadow.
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
  EXPECT_EQ(picture(bar, {55, 0, 60, 3}), "WWWW#\npppd#\npppd#\n");
  EXPECT_EQ(picture(bar, {50, 21, 53, 24}), "ppp\nddd\n###\n");
  EXPECT_EQ(picture(bar, {3, 5, 7, 6}), "pFFF\n");
  EXPECT_TRUE(is_near(bar.at(20, 1), chosen));

  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const test::Image menu = drawn(
      66, 70,
      [](const look::ControlLook& look, look::DrawContext& context,
         gfx::Rect& rect) {
        const gfx::Color text = context.palette.get(ColorRole::menu_item_text);
        const gfx::Color selected =
            context.palette.get(ColorRole::menu_selected_item_text);
        look.draw_menu_background(context, rect, {}, {});
        EXPECT_EQ(rect, (gfx::Rect{2, 2, 64, 68}));
        gfx::Rect item{2, 2, 64, 23};
        look.draw_menu_item_background(context, item, {},
                                       ControlState::activated);
        gfx::Rect arrow{44, 2, 60, 23};
        look.draw_arrow_shape(context, arrow, selected,
                              look::ArrowDirection::right, {}, menu_tint);
        look.draw_menu_item_mark(context, {2, 40, 30, 61}, text, {});
      });
  EXPECT_EQ(picture(menu, {0, 0, 4, 3}), "####\n#WWW\n#WFF\n");
  EXPECT_EQ(picture(menu, {62, 34, 66, 35}), "ppd#\n");
  EXPECT_EQ(picture(menu, {30, 66, 31, 70}), "p\np\nd\n#\n");
  EXPECT_EQ(picture(menu, {30, 21, 31, 24}), "F\nF\np\n");
  EXPECT_EQ(count(pattern(menu, {44, 6, 60, 21}, white)), 16);
  const std::string shown = pattern(menu, {11, 47, 19, 54}, black);
  EXPECT_EQ(shown,
            "......#.\n"
            ".....##.\n"
            "....##..\n"
            "....#...\n"
            "##.#....\n"
            "..##....\n"
            "...#....\n");
  for (const bool dark : {false, true}) {
    EXPECT_EQ(raleighlook::create_raleigh_look()->menu_bar_item_text_color(
                  raleighlook::raleigh_palette(dark)),
              color(0xFFFFFF));
  }
  EXPECT_EQ(raleighlook::create_raleigh_look()->menu_shadow_insets(),
            look::Insets{});
}

TEST(RaleighLookTest, DropDownsHaveTwoArrows) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 27 at rest, with
  //   the focus and disabled: its edges, surface and what is at its right.
  // Success criteria: a button's box; the measured groove 21 from its end and
  //   behind it the two measured arrows;
  //   the focus dots lie beside the edge, which NewGUI leaves visible; the
  //   arrows gray with a light copy when disabled.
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
  EXPECT_EQ(picture(rest, {0, 0, 3, 3}), "WWW\nWpp\nWpp\n");
  EXPECT_EQ(picture(rest, {54, 0, 80, 27}),
            "WWWWWWWWWWWWWWWWWWWWWWWWW#\n"
            "ppppppppppppppppppppppppd#\n"
            "ppppppppppppppppppppppppd#\n"
            "pppppddpppppppppppppppppd#\n"
            "pppppdWpppppppppppppppppd#\n"
            "pppppdWpppppppppppppppppd#\n"
            "pppppdWpppppppppppppppppd#\n"
            "pppppdWpppppppp#ppppppppd#\n"
            "pppppdWppppppp###pppppppd#\n"
            "pppppdWpppppp#####ppppppd#\n"
            "pppppdWppppp#######pppppd#\n"
            "pppppdWpppppppppppppppppd#\n"
            "pppppdWpppppppppppppppppd#\n"
            "pppppdWpppppppppppppppppd#\n"
            "pppppdWpppppppppppppppppd#\n"
            "pppppdWppppp#######pppppd#\n"
            "pppppdWpppppp#####ppppppd#\n"
            "pppppdWppppppp###pppppppd#\n"
            "pppppdWpppppppp#ppppppppd#\n"
            "pppppdWpppppppppppppppppd#\n"
            "pppppdWpppppppppppppppppd#\n"
            "pppppdWpppppppppppppppppd#\n"
            "pppppWWpppppppppppppppppd#\n"
            "ppppppppppppppppppppppppd#\n"
            "ppppppppppppppppppppppppd#\n"
            "ddddddddddddddddddddddddd#\n"
            "##########################\n");
  EXPECT_EQ(pattern(field(ControlState::focused), {1, 1, 11, 2}, black),
            "#.#.#.#.#.\n");
  const test::Image disabled = field(ControlState::disabled);
  EXPECT_EQ(count(pattern(disabled, {62, 3, 77, 24}, black)), 0);
  EXPECT_EQ(count(pattern(disabled, {62, 3, 77, 24}, gray)), 32);
}

TEST(RaleighLookTest, SpinnersHaveAButtonAboveTheOther) {
  // What is tested: whether the look has a stepper; both buttons of 21 x 10 at
  //   rest; the upper one under the mouse, pressed as NewGUI's spinner says it
  //   (activated) and disabled.
  // Success criteria: it has; the measured edges, with one black line around
  //   both buttons; lighter under the mouse; pressed a darker one with a dark
  //   line above; an arrow of 5 x 3, gray when disabled.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  EXPECT_TRUE(raleighlook::create_raleigh_look()->has_stepper());
  const auto button_of = [](ControlStateFlags flags,
                            look::ArrowDirection direction) {
    return drawn(21, 10,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_stepper_button(context, rect, {}, flags,
                                            direction);
                 });
  };
  const auto up = look::ArrowDirection::up;
  EXPECT_EQ(picture(button_of({}, up), {0, 0, 21, 10}),
            "#####################\n"
            "#WWWWWWWWWWWWWWWWWWW#\n"
            "#ppppppppppppppppppp#\n"
            "#ppppppppp#ppppppppp#\n"
            "#pppppppp###pppppppp#\n"
            "#ppppppp#####ppppppp#\n"
            "#ppppppppppppppppppp#\n"
            "#ppppppppppppppppppp#\n"
            "#ppppppppppppppppppp#\n"
            "#ddddddddddddddddddd#\n");
  EXPECT_EQ(picture(button_of({}, look::ArrowDirection::down), {8, 0, 21, 10}),
            "WWWWWWWWWWWW#\n"
            "pppppppppppp#\n"
            "pppppppppppp#\n"
            "#####ppppppp#\n"
            "p###pppppppp#\n"
            "pp#ppppppppp#\n"
            "pppppppppppp#\n"
            "pppppppppppp#\n"
            "dddddddddddd#\n"
            "#############\n");
  EXPECT_EQ(picture(button_of(ControlState::hover, up), {0, 1, 3, 3}),
            "#WW\n#vv\n");
  const test::Image held = button_of(ControlState::activated, up);
  EXPECT_EQ(picture(held, {0, 0, 3, 3}), "###\n#DD\n#gg\n");
  EXPECT_EQ(picture(held, {0, 8, 3, 10}), "#gg\n#DD\n");
  const test::Image disabled = button_of(ControlState::disabled, up);
  EXPECT_EQ(count(pattern(disabled, {7, 2, 15, 9}, gray)), 9);
  EXPECT_GT(count(pattern(disabled, {7, 2, 15, 9}, white)), 2);
}

TEST(RaleighLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 100 x 23 in its states and
  //   both variants, and the backgrounds the look names for its text and for
  //   selected text.
  // Success criteria: the measured sunk lines around white, or a gray when
  //   disabled; neither the mouse nor the focus changes them; red when invalid;
  //   the background named is the one drawn; text can be read on the selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text.
  const auto look = raleighlook::create_raleigh_look();
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    Rgba8 inside{};
  };
  const look::Palette light = raleighlook::raleigh_palette(false);
  for (const Case& check :
       {Case{.name = "rest", .flags = {}, .inside = white},
        Case{.name = "hover", .flags = ControlState::hover, .inside = white},
        Case{.name = "focus", .flags = ControlState::focused, .inside = white},
        Case{.name = "disabled",
             .flags = ControlState::disabled,
             .inside = hover}}) {
    SCOPED_TRACE(check.name);
    const test::Image image =
        drawn(100, 23,
              [&](const look::ControlLook& given, look::DrawContext& context,
                  gfx::Rect& rect) {
                given.draw_text_control_border(context, rect, {}, check.flags);
              });
    EXPECT_EQ(picture(image, {0, 0, 2, 3}), "dd\nd#\nd#\n");
    EXPECT_EQ(picture(image, {98, 0, 100, 3}), "dd\n#W\npW\n");
    EXPECT_EQ(picture(image, {98, 21, 100, 23}), "pW\nWW\n");
    EXPECT_EQ(picture(image, {0, 21, 3, 23}), "d#p\ndWW\n");
    EXPECT_TRUE(is_near(image.at(50, 2), check.inside));
    EXPECT_TRUE(is_near(image.at(2, 12), check.inside));
    EXPECT_TRUE(is_near(image.at(97, 20), check.inside));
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
    EXPECT_GT(invalid.at(50, 1).r, invalid.at(50, 1).b + 80);
    const look::Palette palette = raleighlook::raleigh_palette(dark);
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_GT(std::fabs(seen(*selection) -
                        seen(palette.get(ColorRole::document_text))),
              0.4F);
  }
}

TEST(RaleighLookTest, FramesGroupsAndLists) {
  // What is tested: the frame of a group of 60 x 40 and its inside; that of a
  //   scroll view at rest and with the focus.
  // Success criteria: a group has a dark line with a light copy a pixel to the
  //   lower right, and room within; a list has the lines of a text field, of
  //   which the inner one takes the accent with the focus.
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
  EXPECT_EQ(picture(list({}), {0, 0, 3, 3}), "ddd\nd##\nd#p\n");
  EXPECT_EQ(picture(list({}), {57, 37, 60, 40}), "ppW\nppW\nWWW\n");
  EXPECT_EQ(picture(list(ControlState::focused), {0, 0, 3, 3}),
            "ddd\ndFF\ndFp\n");
}

TEST(RaleighLookTest, SplittersHaveDots) {
  // What is tested: the splitter of a split view beside each other, 6 x 100,
  //   and of one above each other, 100 x 6; a short one and one of a single
  //   pixel.
  // Success criteria: the measured dots, 5 apart, in a row in the middle, along
  //   the splitter, and nothing else; fewer where there is less room, none
  //   where there is not enough for one.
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
  const test::Image upright = splitter(6, 100);
  const std::string dots = "pWWppp\npWp#pp\npp##pp\npppppp\npppppp\n";
  const test::Image level = splitter(100, 6);
  const std::int64_t most = count(pattern(upright, {0, 0, 6, 100}, black)) / 3;
  EXPECT_EQ(most, 7);
  EXPECT_EQ(count(pattern(level, {0, 0, 100, 6}, black)), 3 * most);
  EXPECT_EQ(picture(upright, {0, 33, 6, 38}), dots);
  EXPECT_EQ(picture(upright, {0, 63, 6, 68}), dots);
  EXPECT_EQ(picture(level, {33, 1, 41, 4}), "WWpppWWp\nWp#ppWp#\np##ppp##\n");
  EXPECT_EQ(count(pattern(splitter(6, 9), {0, 0, 6, 9}, black)), 6);
  EXPECT_EQ(count(pattern(splitter(1, 100), {0, 0, 1, 100}, paper)), 100);
}

TEST(RaleighLookTest, LabelsHaveOneWeightAndTheSystemsFont) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: no label is bold, the titles have the color of the ink;
  //   the look wants the desktop's font.
  // Why it matters: without the font of its settings a program stands out on
  //   the desktop.
  const auto look = raleighlook::create_raleigh_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(raleighlook::raleigh_palette(false)),
            color(0x000000));
  EXPECT_EQ(look->column_title_text_color(raleighlook::raleigh_palette(true)),
            color(0xE6E6E6));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(RaleighLookTest, FillsTheChosenRow) {
  // What is tested: a row of 100 x 21 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest, under the mouse and pressed; the
  //   triangle of a closed and an open row.
  // Success criteria: the accent from edge to edge with white text; the mouse
  //   marks nothing; column titles are buttons; the triangles have a black
  //   outline and are white inside.
  // Why it matters: the selection is what the next command acts on.
  const auto look = raleighlook::create_raleigh_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const bool dark : {false, true}) {
    const look::Palette palette = raleighlook::raleigh_palette(dark);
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
                color(dark ? 0x262524 : 0xFFFFFF));
    }
  }
  const auto title = [](ControlStateFlags flags) {
    return drawn(60, 24,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_column_title_background(context, rect, {}, flags);
                 });
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover)}) {
    EXPECT_EQ(picture(title(flags), {0, 0, 3, 3}), "WWW\nWpp\nWpp\n");
    EXPECT_EQ(picture(title(flags), {57, 21, 60, 24}), "pd#\ndd#\n###\n");
  }
  EXPECT_EQ(picture(title(ControlState::clicked), {0, 0, 3, 3}),
            "DDD\nD##\nD#g\n");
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

TEST(RaleighLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: a line of the font and 10 pixels for buttons, 12 for
  //   drop-downs and at least 8 for text fields; the marks and the switch are
  //   13 and 40 x 16 times the font's size over 12, rounded.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = raleighlook::create_raleigh_look();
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
            (gfx::Size{std::round(40 * factor), std::round(16 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 2);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(RaleighLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = raleighlook::create_raleigh_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = raleighlook::raleigh_palette(false);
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

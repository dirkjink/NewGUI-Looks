// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmistlook/mist_look.hpp>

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
  const look::Palette palette = mistlook::mist_palette(dark);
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
  draw(*mistlook::create_mist_look(), context, rect);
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

// The colors measured with the theme Mist in Debian 3.1 (docs/mist-look.md,
// "Colors" and "Shades").
constexpr Rgba8 paper = rgb(0xEAEAEA);
constexpr Rgba8 line = rgb(0xA4A4A4);
constexpr Rgba8 pressed = rgb(0xCDCDCD);
constexpr Rgba8 pressed_line = rgb(0x909090);
constexpr Rgba8 off = rgb(0xDDDDDD);
constexpr Rgba8 gray = rgb(0x888888);
constexpr Rgba8 chosen = rgb(0x4A5E7D);

// The names of the measured colors in the patterns of picture(). Those with
// more than one row are the original's own pixels (docs/mist-look.md,
// "Measuring again").
constexpr std::array<std::pair<char, Rgba8>, 13> names{{{'#', black},
                                                        {'W', white},
                                                        {'p', paper},
                                                        {'d', line},
                                                        {'v', rgb(0xF6F6F6)},
                                                        {'o', rgb(0xACACAC)},
                                                        {'g', pressed},
                                                        {'D', pressed_line},
                                                        {'e', off},
                                                        {'n', rgb(0x9B9B9B)},
                                                        {'t', gray},
                                                        {'F', chosen},
                                                        {'K', rgb(0x394352)}}};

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
      80, 23,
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

TEST(MistLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_mist_look() twice in one registry, and
  // find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "mist", the name
  //   "Mist" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(mistlook::register_mist_look(registry).has_value());
  const auto again = mistlook::register_mist_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(mistlook::mist_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "mist");
  EXPECT_EQ(info.display_name, "Mist");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(MistLookTest, HasItsMeasuredColors) {
  // What is tested: mist_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors in the light variant; in both, text
  //   can be read on what it stands on; the look supplies the same.
  // Why it matters: the colors are most of what one knows a look by; NewGUI
  //   writes menu bars and drop-downs in the color of the menus' items, which
  //   on a dark window must not be black.
  using enum ColorRole;
  const look::Palette light = mistlook::mist_palette(false);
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
    const look::Palette palette = mistlook::mist_palette(dark);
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
        mistlook::create_mist_look()->colors(dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(MistLookTest, FollowsTheAccent) {
  // What is tested: mist_palette() with a green, a yellow and an invalid
  //   accent.
  // Success criteria: what is chosen, the title bar and progress bars are the
  //   accent, windows keep their color; text on yellow is black; the invalid
  //   color (a NaN) gives the look's own.
  // Why it matters: white on yellow cannot be read, and a NaN would draw
  //   nothing.
  const gfx::Color accent = color(0x4E9A06);
  const look::Palette palette = mistlook::mist_palette(false, accent);
  for (const ColorRole role :
       {ColorRole::list_selected_background,
        ColorRole::menu_selected_background, ColorRole::window_tab,
        ColorRole::keyboard_navigation, ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xEAEAEA));
  const look::Palette yellow = mistlook::mist_palette(false, color(0xFFE000));
  for (const ColorRole role :
       {ColorRole::list_selected_item_text, ColorRole::menu_selected_item_text,
        ColorRole::window_text}) {
    EXPECT_EQ(yellow.get(role), color(0x000000)) << static_cast<int>(role);
  }
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(mistlook::mist_palette(false, broken).get(ColorRole::window_tab),
            color(0x4A5E7D));
}

TEST(MistLookTest, DrawsButtonsAsMeasured) {
  // What is tested: the upper left and the lower right corner of a button of
  //   80 x 23 in every state.
  // Success criteria: the pixels of the original: at rest a white line above
  //   and at the left and a gray one on the other sides; lighter under the
  //   mouse; pressed or on darker, with the two lines exchanged; disabled one
  //   gray line all around; a black line around the default button.
  // Why it matters: the edges are all that tells a button from the window, and
  //   one that is on from one that is not.
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    std::string upper;
    std::string lower;
  };
  const std::vector<Case> cases{
      {.name = "rest",
       .flags = {},
       .upper = "WWWW\n"
                "Wppp\n"
                "Wppp\n"
                "Wppp\n",
       .lower = "pppd\n"
                "pppd\n"
                "pppd\n"
                "dddd\n"},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .upper = "nnnn\n"
                "neee\n"
                "neee\n"
                "neee\n",
       .lower = "eeen\n"
                "eeen\n"
                "eeen\n"
                "nnnn\n"},
      {.name = "hover",
       .flags = ControlState::hover,
       .upper = "WWWW\n"
                "Wvvv\n"
                "Wvvv\n"
                "Wvvv\n",
       .lower = "vvvo\n"
                "vvvo\n"
                "vvvo\n"
                "oooo\n"},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .upper = "DDDD\n"
                "Dggg\n"
                "Dggg\n"
                "Dggg\n",
       .lower = "gggW\n"
                "gggW\n"
                "gggW\n"
                "WWWW\n"},
      {.name = "on",
       .flags = ControlState::activated,
       .upper = "DDDD\n"
                "Dggg\n"
                "Dggg\n"
                "Dggg\n",
       .lower = "gggW\n"
                "gggW\n"
                "gggW\n"
                "WWWW\n"},
      {.name = "on, disabled",
       .flags =
           ControlStateFlags(ControlState::activated) | ControlState::disabled,
       .upper = "nnnn\n"
                "neee\n"
                "neee\n"
                "neee\n",
       .lower = "eeen\n"
                "eeen\n"
                "eeen\n"
                "nnnn\n"},
      {.name = "default",
       .flags = ControlState::default_button,
       .upper = "####\n"
                "#WWW\n"
                "#Wpp\n"
                "#Wpp\n",
       .lower = "ppd#\n"
                "ppd#\n"
                "ddd#\n"
                "####\n"}};
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    EXPECT_EQ(picture(image, {0, 0, 4, 4}), check.upper);
    EXPECT_EQ(picture(image, {76, 19, 80, 23}), check.lower);
  }
}

TEST(MistLookTest, DotsTheFocus) {
  // What is tested: both ends of a pressed button with the focus, and the dots
  //   of one in dark windows and of a disabled one.
  // Success criteria: the pixels of the original: every other pixel is black,
  //   2 from the edge, on and on around the corners; in dark windows a light
  //   color; none when disabled.
  // Why it matters: whoever works with the keyboard sees only by it which
  //   button the space bar presses.
  const test::Image held =
      button(ControlStateFlags(ControlState::focused) | ControlState::clicked);
  EXPECT_EQ(picture(held, {0, 0, 10, 23}),
            "DDDDDDDDDD\n"
            "Dggggggggg\n"
            "Dg#g#g#g#g\n"
            "Dggggggggg\n"
            "Dg#ggggggg\n"
            "Dggggggggg\n"
            "Dg#ggggggg\n"
            "Dggggggggg\n"
            "Dg#ggggggg\n"
            "Dggggggggg\n"
            "Dg#ggggggg\n"
            "Dggggggggg\n"
            "Dg#ggggggg\n"
            "Dggggggggg\n"
            "Dg#ggggggg\n"
            "Dggggggggg\n"
            "Dg#ggggggg\n"
            "Dggggggggg\n"
            "Dg#ggggggg\n"
            "Dggggggggg\n"
            "Dg#g#g#g#g\n"
            "Dggggggggg\n"
            "WWWWWWWWWW\n");
  EXPECT_EQ(picture(held, {70, 0, 80, 23}),
            "DDDDDDDDDW\n"
            "gggggggggW\n"
            "#g#g#g#ggW\n"
            "ggggggg#gW\n"
            "gggggggggW\n"
            "ggggggg#gW\n"
            "gggggggggW\n"
            "ggggggg#gW\n"
            "gggggggggW\n"
            "ggggggg#gW\n"
            "gggggggggW\n"
            "ggggggg#gW\n"
            "gggggggggW\n"
            "ggggggg#gW\n"
            "gggggggggW\n"
            "ggggggg#gW\n"
            "gggggggggW\n"
            "ggggggg#gW\n"
            "gggggggggW\n"
            "ggggggg#gW\n"
            "#g#g#g#ggW\n"
            "gggggggggW\n"
            "WWWWWWWWWW\n");
  const test::Image dark = button(ControlState::focused, true);
  EXPECT_EQ(pattern(dark, {2, 2, 12, 3}, rgb(0xE6E6E6)), "#.#.#.#.#.\n");
  const test::Image disabled =
      button(ControlStateFlags(ControlState::focused) | ControlState::disabled);
  EXPECT_EQ(count(pattern(disabled, {1, 1, 79, 22}, black)), 0);
}

TEST(MistLookTest, FlatButtonsRiseUnderTheMouse) {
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
    EXPECT_EQ(picture(button(flat | state), {0, 0, 3, 3}), "DDD\nDgg\nDgg\n");
  }
}

TEST(MistLookTest, WritesLabelsInTheColorOfTheState) {
  // What is tested: the colors and places a label is written in, the
  //   application's color being the text's: at rest, on, under the mouse and
  //   disabled; and one without a color of the application, as that of a check
  //   box, under the mouse.
  // Success criteria: once in the text's color; disabled in the measured gray,
  // also
  //   once: Mist has no light copy below it.
  // Why it matters: the gray is what tells that a click does nothing.
  const OneGlyphText text;
  struct Written {
    Rgba8 color{};
    gfx::Point origin{};
  };
  const auto label = [&text](ControlStateFlags flags, bool is_button = true) {
    const look::Palette palette = mistlook::mist_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color given = palette.get(ColorRole::control_text);
    mistlook::create_mist_look()->draw_label(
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
  const std::vector<Written> disabled = label(ControlState::disabled);
  ASSERT_EQ(disabled.size(), 1U);
  EXPECT_TRUE(is_near(disabled.front().color, gray));
  EXPECT_EQ(disabled.front().origin, label({}).front().origin);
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

TEST(MistLookTest, ChecksWithASquare) {
  // What is tested: a check box and a radio button in their room of 13 x 13
  // off,
  //   on, under the mouse, pressed and disabled, and a check box in between.
  // Success criteria: the pixels of the original: a gray line, white inside,
  // and
  //   in it a square or a dot in the accent, or every other pixel of the square
  //   in between; only the line of the radio button changes with the state.
  // Why it matters: the mark is the control's value, and all that tells the two
  //   kinds apart.
  const ControlStateFlags on = ControlState::activated;
  const ControlStateFlags disabled = ControlState::disabled;
  const gfx::Rect box{2, 2, 11, 11};
  EXPECT_EQ(picture(mark(false, {}), box),
            "ddddddddd\n"
            "dWWWWWWWd\n"
            "dWWWWWWWd\n"
            "dWWWWWWWd\n"
            "dWWWWWWWd\n"
            "dWWWWWWWd\n"
            "dWWWWWWWd\n"
            "dWWWWWWWd\n"
            "ddddddddd\n");
  const std::string checked =
      "ddddddddd\n"
      "dWWWWWWWd\n"
      "dWFFFFFWd\n"
      "dWFFFFFWd\n"
      "dWFFFFFWd\n"
      "dWFFFFFWd\n"
      "dWFFFFFWd\n"
      "dWWWWWWWd\n"
      "ddddddddd\n";
  for (const ControlStateFlags flags : {on, on | disabled}) {
    EXPECT_EQ(picture(mark(false, flags), box), checked);
  }
  EXPECT_EQ(picture(mark(false, ControlState::partially_activated), box),
            "ddddddddd\n"
            "dWWWWWWWd\n"
            "dWFWFWFWd\n"
            "dWWFWFWWd\n"
            "dWFWFWFWd\n"
            "dWWFWFWWd\n"
            "dWFWFWFWd\n"
            "dWWWWWWWd\n"
            "ddddddddd\n");
  EXPECT_EQ(picture(mark(false, on), {0, 0, 13, 2}),
            "ppppppppppppp\nppppppppppppp\n");

  const gfx::Rect circle{0, 0, 12, 12};
  EXPECT_EQ(picture(mark(true, {}), circle),
            "ppppddddpppp\n"
            "ppddWWWWddpp\n"
            "pdWWWWWWWWdp\n"
            "pdWWWWWWWWdp\n"
            "dWWWWWWWWWWd\n"
            "dWWWWWWWWWWd\n"
            "dWWWWWWWWWWd\n"
            "dWWWWWWWWWWd\n"
            "pdWWWWWWWWdp\n"
            "pdWWWWWWWWdp\n"
            "ppddWWWWddpp\n"
            "ppppddddpppp\n");
  EXPECT_EQ(picture(mark(true, on), circle),
            "ppppddddpppp\n"
            "ppddWWWWddpp\n"
            "pdWWWWWWWWdp\n"
            "pdWWFFFFWWdp\n"
            "dWWFFFFFFWWd\n"
            "dWWFFFFFFWWd\n"
            "dWWFFFFFFWWd\n"
            "dWWFFFFFFWWd\n"
            "pdWWFFFFWWdp\n"
            "pdWWWWWWWWdp\n"
            "ppddWWWWddpp\n"
            "ppppddddpppp\n");
  EXPECT_EQ(picture(mark(true, on | disabled), circle),
            "ppppnnnnpppp\n"
            "ppnnWWWWnnpp\n"
            "pnWWWWWWWWnp\n"
            "pnWWFFFFWWnp\n"
            "nWWFFFFFFWWn\n"
            "nWWFFFFFFWWn\n"
            "nWWFFFFFFWWn\n"
            "nWWFFFFFFWWn\n"
            "pnWWFFFFWWnp\n"
            "pnWWWWWWWWnp\n"
            "ppnnWWWWnnpp\n"
            "ppppnnnnpppp\n");
  // the first pixels of a row in the middle
  EXPECT_EQ(picture(mark(true, ControlState::hover), {0, 6, 3, 7}), "oWW\n");
  EXPECT_EQ(picture(mark(true, ControlState::clicked), {0, 6, 3, 7}), "DWW\n");
}

TEST(MistLookTest, MarksTheFocusOfCheckBoxes) {
  // What is tested: a check box and a radio button with the focus, on and off,
  //   in both variants, against one without it.
  // Success criteria: more than five pixels of its room differ clearly.
  // Why it matters: in GTK the dots are around the label, which NewGUI draws
  //   without the look; without dots around the sign one would not find the
  //   focus.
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

TEST(MistLookTest, DrawsTheIconOfAToolButton) {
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

TEST(MistLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 40 x 15, off, on, and on but disabled.
  // Success criteria: off, the thumb is in the left half and the rest is gray;
  //   on, it is in the right half and the rest has the accent; no accent when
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
  EXPECT_EQ(picture(toggle({}), {0, 0, 4, 2}), "dddd\ndppp\n");
  EXPECT_EQ(picture(toggle({}), {18, 7, 22, 8}), "pdgg\n");
  EXPECT_EQ(picture(toggle({}), {37, 7, 40, 8}), "ggd\n");
  EXPECT_EQ(picture(toggle(on), {0, 7, 3, 8}), "dFF\n");
  EXPECT_EQ(picture(toggle(on), {18, 7, 22, 8}), "FFdp\n");
  EXPECT_EQ(picture(toggle(on), {37, 7, 40, 8}), "ppd\n");
  EXPECT_EQ(picture(toggle(on | ControlState::disabled), {18, 7, 22, 8}),
            "eene\n");
}

TEST(MistLookTest, FillsProgressBarsInTheAccent) {
  // What is tested: a progress bar of 90 x 20 filled to 36 in the palette's
  //   color and in a color of the application, and one that has not begun.
  // Success criteria: the pixels of the original: a gray line around the color
  //   of windows, and in it a flat box in the accent, or in the application's
  //   color, with a darker line.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position, std::uint32_t bar) {
    return drawn(90, 20,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(bar),
                                        position);
                 });
  };
  const test::Image image = progress(36, 0x4A5E7D);
  EXPECT_EQ(picture(image, {0, 0, 5, 5}),
            "ddddd\n"
            "dKKKK\n"
            "dKFFF\n"
            "dKFFF\n"
            "dKFFF\n");
  EXPECT_EQ(picture(image, {32, 15, 38, 20}),
            "FFFKpp\n"
            "FFFKpp\n"
            "FFFKpp\n"
            "KKKKpp\n"
            "dddddd\n");
  EXPECT_EQ(picture(image, {87, 9, 90, 10}), "ppd\n");
  const test::Image green = progress(36, 0x4E9A06);
  EXPECT_TRUE(is_near(green.at(20, 1), rgb(0x375C13)));
  EXPECT_TRUE(is_near(green.at(20, 10), rgb(0x4E9A06)));
  EXPECT_EQ(count(pattern(progress(0, 0x4A5E7D), {1, 1, 89, 19}, paper)),
            88 * 18);
}

TEST(MistLookTest, DrawsSliders) {
  // What is tested: a slider's bar that NewGUI makes 7 thick in a view of
  //   100 x 30, with one color and with two at 40 percent, in both directions;
  //   the size of the thumb, and the thumb at rest, under the mouse, held and
  //   disabled, in both directions.
  // Success criteria: a groove 15 thick whatever NewGUI gives, of one color
  //   unless the application gives two, filled from below when upright; a thumb
  //   of 31 x 15 at a font of 12, along the groove, with the measured edges and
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
  EXPECT_EQ(count(pattern(one, {50, 0, 51, 30}, line)), 2);
  EXPECT_EQ(count(pattern(one, {50, 0, 51, 30}, pressed)), 13);
  const Rgba8 green = rgb(0x00FF00);
  EXPECT_TRUE(is_near(slider(across, true).at(20, 12), green));
  EXPECT_TRUE(is_near(slider(across, true).at(60, 12), pressed));
  EXPECT_TRUE(is_near(slider(upright, true).at(12, 62), green));
  EXPECT_TRUE(is_near(slider(upright, true).at(12, 40), pressed));

  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto look = mistlook::create_mist_look();
  const gfx::Size size{std::round(31 * factor), std::round(15 * factor)};
  EXPECT_EQ(look->slider_thumb_size(system, across), size);
  EXPECT_EQ(look->slider_thumb_size(system, upright),
            (gfx::Size{size.h, size.w}));
  const auto thumb = [&](ControlStateFlags flags,
                         layout::Orientation orientation) {
    const bool level = orientation == layout::Orientation::horizontal;
    return drawn(level ? 31 : 15, level ? 15 : 31,
                 [=](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                   given.draw_slider_thumb(context, rect, {}, flags,
                                           orientation);
                 });
  };
  EXPECT_EQ(picture(thumb({}, across), {0, 0, 31, 15}),
            "ddddddddddddddddddddddddddddddd\n"
            "dppppppppppppppdppppppppppppppd\n"
            "dppppppppppppppdppppppppppppppd\n"
            "dppppppppppppppdppppppppppppppd\n"
            "dppppppppppppppdppppppppppppppd\n"
            "dppppppppppppppdppppppppppppppd\n"
            "dppppppppppppppdppppppppppppppd\n"
            "dppppppppppppppdppppppppppppppd\n"
            "dppppppppppppppdppppppppppppppd\n"
            "dppppppppppppppdppppppppppppppd\n"
            "dppppppppppppppdppppppppppppppd\n"
            "dppppppppppppppdppppppppppppppd\n"
            "dppppppppppppppdppppppppppppppd\n"
            "dppppppppppppppdppppppppppppppd\n"
            "ddddddddddddddddddddddddddddddd\n");
  EXPECT_EQ(picture(thumb({}, upright), {0, 13, 15, 18}),
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "ddddddddddddddd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n");
  EXPECT_EQ(picture(thumb(ControlState::disabled, across), {0, 0, 18, 2}),
            "nnnnnnnnnnnnnnnnnn\n"
            "neeeeeeeeeeeeeenee\n");
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked}) {
    EXPECT_EQ(picture(thumb(state, across), {0, 0, 18, 2}),
              "oooooooooooooooooo\n"
              "ovvvvvvvvvvvvvvovv\n");
  }
}

TEST(MistLookTest, TabsOpenToTheirPage) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, in the bar the look draws.
  // Success criteria: the selected one is a pixel higher, has the color of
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
    EXPECT_TRUE(is_near(at_depth(other, 0), paper));
    EXPECT_TRUE(is_near(at_depth(other, 1), lit ? white : pressed_line));
    for (const std::int32_t depth : {2, 20, 38}) {
      EXPECT_TRUE(is_near(at_depth(other, depth), pressed)) << depth;
    }
    EXPECT_TRUE(is_near(at_depth(other, 39), lit ? white : line));
  }
}

TEST(MistLookTest, DrawsTabsAsMeasured) {
  // What is tested: both ends of the selected tab above its page and below it,
  //   32 x 24, the right end of another one, and the corner of the page.
  // Success criteria: the pixels of the original: a white line above and at the
  //   left, a gray one at the right, and the page's line, which is open between
  //   the edges of the tab.
  // Why it matters: a pixel too much of the page's line shows as a notch.
  const auto tab = [](look::Border side, bool selected,
                      ControlStateFlags flags) {
    return drawn(32, 24,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   gfx::Rect bar = rect;
                   look.draw_tab_frame(context, bar, {}, {}, look::all_borders,
                                       BorderStyle::fancy, side);
                   if (selected) {
                     look.draw_active_tab(context, rect, {}, flags,
                                          look::all_borders, side);
                   } else {
                     look.draw_inactive_tab(context, rect, {}, flags,
                                            look::all_borders, side);
                   }
                 });
  };
  const test::Image above = tab(look::Border::top, true, {});
  EXPECT_EQ(picture(above, {0, 0, 4, 24}),
            "WWWW\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n");
  EXPECT_EQ(picture(above, {28, 0, 32, 24}),
            "WWWd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppW\n");
  const test::Image below = tab(look::Border::bottom, true, {});
  EXPECT_EQ(picture(below, {0, 0, 4, 24}),
            "dppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n"
            "dddd\n");
  EXPECT_EQ(picture(below, {28, 0, 32, 24}),
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "dddd\n");
  EXPECT_EQ(picture(tab(look::Border::top, false, {}), {28, 0, 32, 24}),
            "pppp\n"
            "WWWD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "WWWW\n");
  EXPECT_EQ(picture(tab(look::Border::bottom, false, {}), {28, 0, 32, 24}),
            "dddd\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "gggD\n"
            "DDDD\n"
            "pppp\n");
  const test::Image focused =
      tab(look::Border::top, true, ControlState::focused);
  EXPECT_EQ(picture(focused, {0, 0, 5, 24}),
            "WWWWW\n"
            "Wpppp\n"
            "Wpppp\n"
            "Wpp#p\n"
            "Wpppp\n"
            "Wpp#p\n"
            "Wpppp\n"
            "Wpp#p\n"
            "Wpppp\n"
            "Wpp#p\n"
            "Wpppp\n"
            "Wpp#p\n"
            "Wpppp\n"
            "Wpp#p\n"
            "Wpppp\n"
            "Wpp#p\n"
            "Wpppp\n"
            "Wpp#p\n"
            "Wpppp\n"
            "Wpp#p\n"
            "Wppp#\n"
            "Wpppp\n"
            "Wpppp\n"
            "Wpppp\n");
  EXPECT_EQ(picture(focused, {27, 0, 32, 24}),
            "WWWWd\n"
            "ppppd\n"
            "ppppd\n"
            "#pppd\n"
            "p#ppd\n"
            "ppppd\n"
            "p#ppd\n"
            "ppppd\n"
            "p#ppd\n"
            "ppppd\n"
            "p#ppd\n"
            "ppppd\n"
            "p#ppd\n"
            "ppppd\n"
            "p#ppd\n"
            "ppppd\n"
            "p#ppd\n"
            "ppppd\n"
            "p#ppd\n"
            "ppppd\n"
            "p#ppd\n"
            "ppppd\n"
            "ppppd\n"
            "ppppW\n");

  gfx::Rect inside{};
  const test::Image page =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_tab_content_frame(
                  context, rect, {},
                  look::all_borders & ~look::BorderFlags(look::Border::top));
              inside = rect;
            });
  EXPECT_EQ(picture(page, {57, 37, 60, 40}),
            "ppd\n"
            "ppd\n"
            "ddd\n");
  EXPECT_EQ(picture(page, {0, 37, 3, 40}),
            "Wpp\n"
            "Wpp\n"
            "ddd\n");
  EXPECT_EQ(inside, (gfx::Rect{1, 0, 59, 39}));
}

TEST(MistLookTest, DrawsTheScrollBar) {
  // What is tested: a scroll bar of 15 x 150 and one of 150 x 15 with a thumb
  //   at the original's place, at rest, under the mouse, held and with nothing
  //   to scroll, with its buttons at rest, under the mouse and pressed.
  // Success criteria: the pixels of the original: buttons and thumb are flat
  //   boxes as wide as the bar, lighter under the mouse; a pressed button is
  //   darker; with nothing to scroll the thumb takes the whole bar and the
  //   arrows stay black.
  // Why it matters: the thumb shows which part of the document one sees.
  const auto bar = [](layout::Orientation orientation, ControlStateFlags flags,
                      ControlStateFlags button_flags = {},
                      bool pressed_button = false) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 15 : 150, upright ? 150 : 15,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          // NewGUI keeps a pixel for the bar's line on every side
          look.draw_scroll_bar_button(
              context, {1, 1, 14, 14}, {}, {}, button_flags,
              upright ? look::ArrowDirection::up : look::ArrowDirection::left,
              orientation, pressed_button);
          look.draw_scroll_bar_button(
              context,
              upright ? gfx::Rect{1, 136, 14, 149} : gfx::Rect{136, 1, 149, 14},
              {}, {}, button_flags,
              upright ? look::ArrowDirection::down
                      : look::ArrowDirection::right,
              orientation, pressed_button);
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 49, 14, 83} : gfx::Rect{49, 1, 83, 14};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const auto upright = layout::Orientation::vertical;
  const auto across = layout::Orientation::horizontal;
  const test::Image rest = bar(upright, {});
  EXPECT_EQ(picture(rest, {0, 0, 15, 17}),
            "ddddddddddddddd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "dpppppp#ppppppd\n"
            "dppppp###pppppd\n"
            "dpppp#####ppppd\n"
            "dppp#######pppd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "ddddddddddddddd\n"
            "dgggggggggggggd\n"
            "dgggggggggggggd\n");
  EXPECT_EQ(picture(rest, {0, 47, 15, 52}),
            "dgggggggggggggd\n"
            "dgggggggggggggd\n"
            "ddddddddddddddd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n");
  EXPECT_EQ(picture(rest, {0, 133, 15, 150}),
            "dgggggggggggggd\n"
            "dgggggggggggggd\n"
            "ddddddddddddddd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "dppp#######pppd\n"
            "dpppp#####ppppd\n"
            "dppppp###pppppd\n"
            "dpppppp#ppppppd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "ddddddddddddddd\n");
  const test::Image level = bar(across, {});
  EXPECT_EQ(picture(level, {0, 0, 17, 15}),
            "ddddddddddddddddd\n"
            "dpppppppppppppdgg\n"
            "dpppppppppppppdgg\n"
            "dpppppppppppppdgg\n"
            "dppppppp#pppppdgg\n"
            "dpppppp##pppppdgg\n"
            "dppppp###pppppdgg\n"
            "dpppp####pppppdgg\n"
            "dppppp###pppppdgg\n"
            "dpppppp##pppppdgg\n"
            "dppppppp#pppppdgg\n"
            "dpppppppppppppdgg\n"
            "dpppppppppppppdgg\n"
            "dpppppppppppppdgg\n"
            "ddddddddddddddddd\n");
  EXPECT_EQ(picture(level, {133, 0, 150, 15}),
            "ddddddddddddddddd\n"
            "ggdpppppppppppppd\n"
            "ggdpppppppppppppd\n"
            "ggdpppppppppppppd\n"
            "ggdppppp#pppppppd\n"
            "ggdppppp##ppppppd\n"
            "ggdppppp###pppppd\n"
            "ggdppppp####ppppd\n"
            "ggdppppp###pppppd\n"
            "ggdppppp##ppppppd\n"
            "ggdppppp#pppppppd\n"
            "ggdpppppppppppppd\n"
            "ggdpppppppppppppd\n"
            "ggdpppppppppppppd\n"
            "ddddddddddddddddd\n");
  EXPECT_EQ(picture(level, {46, 0, 52, 15}),
            "dddddd\n"
            "gggdpp\n"
            "gggdpp\n"
            "gggdpp\n"
            "gggdpp\n"
            "gggdpp\n"
            "gggdpp\n"
            "gggdpp\n"
            "gggdpp\n"
            "gggdpp\n"
            "gggdpp\n"
            "gggdpp\n"
            "gggdpp\n"
            "gggdpp\n"
            "dddddd\n");
  for (const ControlState state :
       {ControlState::hover, ControlState::activated}) {
    EXPECT_EQ(picture(bar(upright, state), {0, 47, 15, 52}),
              "dgggggggggggggd\n"
              "dgggggggggggggd\n"
              "ooooooooooooooo\n"
              "ovvvvvvvvvvvvvo\n"
              "ovvvvvvvvvvvvvo\n");
  }
  EXPECT_EQ(picture(bar(upright, {}, ControlState::hover), {0, 0, 15, 17}),
            "ooooooooooooooo\n"
            "ovvvvvvvvvvvvvo\n"
            "ovvvvvvvvvvvvvo\n"
            "ovvvvvvvvvvvvvo\n"
            "ovvvvvvvvvvvvvo\n"
            "ovvvvvv#vvvvvvo\n"
            "ovvvvv###vvvvvo\n"
            "ovvvv#####vvvvo\n"
            "ovvv#######vvvo\n"
            "ovvvvvvvvvvvvvo\n"
            "ovvvvvvvvvvvvvo\n"
            "ovvvvvvvvvvvvvo\n"
            "ovvvvvvvvvvvvvo\n"
            "ovvvvvvvvvvvvvo\n"
            "ooooooooooooooo\n"
            "dgggggggggggggd\n"
            "dgggggggggggggd\n");
  const test::Image held = bar(upright, {}, {}, true);
  EXPECT_EQ(picture(held, {0, 0, 15, 15}),
            "DDDDDDDDDDDDDDD\n"
            "DgggggggggggggD\n"
            "DgggggggggggggD\n"
            "DgggggggggggggD\n"
            "DgggggggggggggD\n"
            "Dgggggg#ggggggD\n"
            "Dggggg###gggggD\n"
            "Dgggg#####ggggD\n"
            "Dggg#######gggD\n"
            "DgggggggggggggD\n"
            "DgggggggggggggD\n"
            "DgggggggggggggD\n"
            "DgggggggggggggD\n"
            "DgggggggggggggD\n"
            "DDDDDDDDDDDDDDD\n");
  const test::Image idle =
      bar(upright, ControlState::disabled, ControlState::disabled);
  EXPECT_EQ(picture(idle, {0, 0, 15, 15}),
            "ddddddddddddddd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "dpppppp#ppppppd\n"
            "dppppp###pppppd\n"
            "dpppp#####ppppd\n"
            "dppp#######pppd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "dpppppppppppppd\n"
            "ddddddddddddddd\n");
  EXPECT_EQ(picture(idle, {0, 60, 15, 61}), "dpppppppppppppd\n");
  EXPECT_TRUE(mistlook::create_mist_look()->has_scroll_bar_arrows());
}

TEST(MistLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 21 with an open title; a menu of
  //   124 x 109 with the original's items: one that is selected and marked, one
  //   with a submenu; the room for a shadow; the color of an open title's text.
  // Success criteria: the pixels of the original: a line below the bar and one
  //   around the menu; the item and the open title are flat in the accent; the
  //   mark is a box with a square; the arrow has the color of the text beside
  //   it; no shadow.
  // Why it matters: the selected item is what a click chooses; an arrow in the
  //   color of the item would vanish.
  const test::Image bar =
      drawn(60, 21,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_menu_bar_background(context, rect, {}, {});
              gfx::Rect title{2, 1, 34, 20};
              look.draw_menu_bar_item_background(context, title, {},
                                                 ControlState::activated);
            });
  EXPECT_EQ(picture(bar, {0, 0, 6, 21}),
            "pppppp\n"
            "ppFFFF\n"
            "ppFFFF\n"
            "ppFFFF\n"
            "ppFFFF\n"
            "ppFFFF\n"
            "ppFFFF\n"
            "ppFFFF\n"
            "ppFFFF\n"
            "ppFFFF\n"
            "ppFFFF\n"
            "ppFFFF\n"
            "ppFFFF\n"
            "ppFFFF\n"
            "ppFFFF\n"
            "ppFFFF\n"
            "ppFFFF\n"
            "ppFFFF\n"
            "ppFFFF\n"
            "ppFFFF\n"
            "dddddd\n");
  EXPECT_EQ(picture(bar, {30, 17, 36, 21}),
            "FFFFpp\n"
            "FFFFpp\n"
            "FFFFpp\n"
            "dddddd\n");

  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const auto draw_menu = [](bool selected, bool marked) {
    return drawn(
        124, 109,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          const gfx::Color text =
              context.palette.get(ColorRole::menu_item_text);
          look.draw_menu_background(context, rect, {}, {});
          EXPECT_EQ(rect, (gfx::Rect{2, 3, 122, 106}));
          gfx::Rect item{2, 22, 122, 41};
          if (selected) {
            look.draw_menu_item_background(context, item, {},
                                           ControlState::activated);
          }
          if (marked) {
            look.draw_menu_item_mark(context, {2, 22, 23, 41}, text, {});
          }
          gfx::Rect arrow{110, 68, 120, 87};
          look.draw_arrow_shape(context, arrow, text,
                                look::ArrowDirection::right, {}, menu_tint);
        });
  };
  const test::Image menu = draw_menu(false, true);
  // the first row of the original's menu is the line of the bar
  EXPECT_EQ(picture(menu, {0, 1, 20, 21}),
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n");
  EXPECT_EQ(picture(menu, {0, 22, 20, 41}),
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppdddddddddpp\n"
            "dppppppppdWWWWWWWdpp\n"
            "dppppppppdWFFFFFWdpp\n"
            "dppppppppdWFFFFFWdpp\n"
            "dppppppppdWFFFFFWdpp\n"
            "dppppppppdWFFFFFWdpp\n"
            "dppppppppdWFFFFFWdpp\n"
            "dppppppppdWWWWWWWdpp\n"
            "dppppppppdddddddddpp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n"
            "dppppppppppppppppppp\n");
  EXPECT_EQ(picture(menu, {118, 95, 124, 109}),
            "pppppd\n"
            "pppppd\n"
            "pppppd\n"
            "pppppd\n"
            "pppppd\n"
            "pppppd\n"
            "pppppd\n"
            "pppppd\n"
            "pppppd\n"
            "pppppd\n"
            "pppppd\n"
            "pppppd\n"
            "pppppd\n"
            "dddddd\n");
  EXPECT_EQ(count(pattern(menu, {104, 68, 122, 87}, black)), 16);
  EXPECT_EQ(picture(draw_menu(true, true), {0, 21, 20, 42}),
            "dppppppppppppppppppp\n"
            "dpFFFFFFFFFFFFFFFFFF\n"
            "dpFFFFFFFFFFFFFFFFFF\n"
            "dpFFFFFFFFFFFFFFFFFF\n"
            "dpFFFFFFFFFFFFFFFFFF\n"
            "dpFFFFFFFdddddddddFF\n"
            "dpFFFFFFFdWWWWWWWdFF\n"
            "dpFFFFFFFdWFFFFFWdFF\n"
            "dpFFFFFFFdWFFFFFWdFF\n"
            "dpFFFFFFFdWFFFFFWdFF\n"
            "dpFFFFFFFdWFFFFFWdFF\n"
            "dpFFFFFFFdWFFFFFWdFF\n"
            "dpFFFFFFFdWWWWWWWdFF\n"
            "dpFFFFFFFdddddddddFF\n"
            "dpFFFFFFFFFFFFFFFFFF\n"
            "dpFFFFFFFFFFFFFFFFFF\n"
            "dpFFFFFFFFFFFFFFFFFF\n"
            "dpFFFFFFFFFFFFFFFFFF\n"
            "dpFFFFFFFFFFFFFFFFFF\n"
            "dpFFFFFFFFFFFFFFFFFF\n"
            "dppppppppppppppppppp\n");
  const auto look = mistlook::create_mist_look();
  for (const bool dark : {false, true}) {
    EXPECT_EQ(look->menu_bar_item_text_color(mistlook::mist_palette(dark)),
              color(0xFFFFFF));
  }
  EXPECT_EQ(look->menu_shadow_insets(), look::Insets{});
}

TEST(MistLookTest, DropDownsHaveALineAndAnArrow) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 25 at rest, under
  //   the mouse, with the focus and disabled.
  // Success criteria: the pixels of the original: a button's box and at its
  //   right a line and an arrow, gray with a white copy when disabled; the dots
  //   of the focus beside its line, where NewGUI leaves them visible.
  // Why it matters: the sign tells it from a button.
  const auto field = [](ControlStateFlags flags) {
    return drawn(80, 25,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   look.draw_menu_field_frame(context, rect, base, base, flags);
                   // NewGUI puts its bar 2 inside, whatever the frame leaves;
                   // the bar knows nothing of the focus
                   rect = {2, 2, 78, 23};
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
  const gfx::Rect sign{58, 0, 80, 25};
  EXPECT_EQ(picture(field({}), {0, 0, 6, 25}),
            "WWWWWW\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "dddddd\n");
  EXPECT_EQ(picture(field({}), sign),
            "WWWWWWWWWWWWWWWWWWWWWd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "ppppdppppppppppppppppd\n"
            "ppppdppppppppppppppppd\n"
            "ppppdppppppppppppppppd\n"
            "ppppdppppppppppppppppd\n"
            "ppppdppppppppppppppppd\n"
            "ppppdppppp#####ppppppd\n"
            "ppppdpppppp###pppppppd\n"
            "ppppdppppppp#ppppppppd\n"
            "ppppdppppppppppppppppd\n"
            "ppppdppppppppppppppppd\n"
            "ppppdppppppppppppppppd\n"
            "ppppdppppppppppppppppd\n"
            "ppppdppppppppppppppppd\n"
            "ppppdppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "dddddddddddddddddddddd\n");
  EXPECT_EQ(picture(field(ControlState::hover), sign),
            "WWWWWWWWWWWWWWWWWWWWWo\n"
            "vvvvvvvvvvvvvvvvvvvvvo\n"
            "vvvvvvvvvvvvvvvvvvvvvo\n"
            "vvvvvvvvvvvvvvvvvvvvvo\n"
            "vvvvvvvvvvvvvvvvvvvvvo\n"
            "vvvvvvvvvvvvvvvvvvvvvo\n"
            "vvvvovvvvvvvvvvvvvvvvo\n"
            "vvvvovvvvvvvvvvvvvvvvo\n"
            "vvvvovvvvvvvvvvvvvvvvo\n"
            "vvvvovvvvvvvvvvvvvvvvo\n"
            "vvvvovvvvvvvvvvvvvvvvo\n"
            "vvvvovvvvv#####vvvvvvo\n"
            "vvvvovvvvvv###vvvvvvvo\n"
            "vvvvovvvvvvv#vvvvvvvvo\n"
            "vvvvovvvvvvvvvvvvvvvvo\n"
            "vvvvovvvvvvvvvvvvvvvvo\n"
            "vvvvovvvvvvvvvvvvvvvvo\n"
            "vvvvovvvvvvvvvvvvvvvvo\n"
            "vvvvovvvvvvvvvvvvvvvvo\n"
            "vvvvovvvvvvvvvvvvvvvvo\n"
            "vvvvvvvvvvvvvvvvvvvvvo\n"
            "vvvvvvvvvvvvvvvvvvvvvo\n"
            "vvvvvvvvvvvvvvvvvvvvvo\n"
            "vvvvvvvvvvvvvvvvvvvvvo\n"
            "oooooooooooooooooooooo\n");
  EXPECT_EQ(picture(field(ControlState::disabled), sign),
            "nnnnnnnnnnnnnnnnnnnnnn\n"
            "eeeeeeeeeeeeeeeeeeeeen\n"
            "eeeeeeeeeeeeeeeeeeeeen\n"
            "eeeeeeeeeeeeeeeeeeeeen\n"
            "eeeeeeeeeeeeeeeeeeeeen\n"
            "eeeeeeeeeeeeeeeeeeeeen\n"
            "eeeeneeeeeeeeeeeeeeeen\n"
            "eeeeneeeeeeeeeeeeeeeen\n"
            "eeeeneeeeeeeeeeeeeeeen\n"
            "eeeeneeeeeeeeeeeeeeeen\n"
            "eeeeneeeeeeeeeeeeeeeen\n"
            "eeeeneeeeettttteeeeeen\n"
            "eeeeneeeeeetttWWeeeeen\n"
            "eeeeneeeeeeetWWeeeeeen\n"
            "eeeeneeeeeeeeWeeeeeeen\n"
            "eeeeneeeeeeeeeeeeeeeen\n"
            "eeeeneeeeeeeeeeeeeeeen\n"
            "eeeeneeeeeeeeeeeeeeeen\n"
            "eeeeneeeeeeeeeeeeeeeen\n"
            "eeeeneeeeeeeeeeeeeeeen\n"
            "eeeeeeeeeeeeeeeeeeeeen\n"
            "eeeeeeeeeeeeeeeeeeeeen\n"
            "eeeeeeeeeeeeeeeeeeeeen\n"
            "eeeeeeeeeeeeeeeeeeeeen\n"
            "nnnnnnnnnnnnnnnnnnnnnn\n");
  EXPECT_EQ(picture(field(ControlState::focused), {0, 0, 6, 25}),
            "WWWWWW\n"
            "W#p#p#\n"
            "Wppppp\n"
            "W#pppp\n"
            "Wppppp\n"
            "W#pppp\n"
            "Wppppp\n"
            "W#pppp\n"
            "Wppppp\n"
            "W#pppp\n"
            "Wppppp\n"
            "W#pppp\n"
            "Wppppp\n"
            "W#pppp\n"
            "Wppppp\n"
            "W#pppp\n"
            "Wppppp\n"
            "W#pppp\n"
            "Wppppp\n"
            "W#pppp\n"
            "Wppppp\n"
            "W#pppp\n"
            "Wppppp\n"
            "W#p#p#\n"
            "dddddd\n");
}

TEST(MistLookTest, SpinnersHaveAButtonAboveTheOther) {
  // What is tested: whether the look has a stepper; both buttons at rest, under
  //   the mouse, held as NewGUI's spinner says it (activated) and disabled.
  // Success criteria: it has; the pixels of the original: a raised box each,
  //   lighter under the mouse and darker while held; flat when disabled, the
  //   arrow then gray with a white copy.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  EXPECT_TRUE(mistlook::create_mist_look()->has_stepper());
  // the original's are 10 wide, the arrow half a pixel left of the middle; one
  // of 9 has the same pixels but for the last column before the edge
  const auto button_of = [](ControlStateFlags flags,
                            look::ArrowDirection direction) {
    const bool first = direction == look::ArrowDirection::up;
    return drawn(9, first ? 10 : 11,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_stepper_button(context, rect, {}, flags,
                                            direction);
                 });
  };
  const auto up = look::ArrowDirection::up;
  const auto down = look::ArrowDirection::down;
  EXPECT_EQ(picture(button_of({}, up), {0, 0, 8, 10}),
            "WWWWWWWW\n"
            "Wppppppp\n"
            "Wppppppp\n"
            "Wppppppp\n"
            "Wppppppp\n"
            "Wppp#ppp\n"
            "Wpp###pp\n"
            "Wppppppp\n"
            "Wppppppp\n"
            "dddddddd\n");
  EXPECT_EQ(picture(button_of({}, down), {0, 0, 8, 11}),
            "WWWWWWWW\n"
            "Wppppppp\n"
            "Wppppppp\n"
            "Wpp###pp\n"
            "Wppp#ppp\n"
            "Wppppppp\n"
            "Wppppppp\n"
            "Wppppppp\n"
            "Wppppppp\n"
            "Wppppppp\n"
            "dddddddd\n");
  EXPECT_EQ(picture(button_of(ControlState::hover, up), {0, 0, 8, 10}),
            "WWWWWWWW\n"
            "Wvvvvvvv\n"
            "Wvvvvvvv\n"
            "Wvvvvvvv\n"
            "Wvvvvvvv\n"
            "Wvvv#vvv\n"
            "Wvv###vv\n"
            "Wvvvvvvv\n"
            "Wvvvvvvv\n"
            "oooooooo\n");
  EXPECT_EQ(picture(button_of(ControlState::activated, up), {0, 0, 8, 10}),
            "WWWWWWWW\n"
            "Wggggggg\n"
            "Wggggggg\n"
            "Wggggggg\n"
            "Wggggggg\n"
            "Wggg#ggg\n"
            "Wgg###gg\n"
            "Wggggggg\n"
            "Wggggggg\n"
            "DDDDDDDD\n");
  EXPECT_EQ(picture(button_of(ControlState::disabled, up), {0, 0, 8, 10}),
            "nnnnnnnn\n"
            "neeeeeee\n"
            "neeeeeee\n"
            "neeeeeee\n"
            "neeeeeee\n"
            "neeeteee\n"
            "neetttee\n"
            "neeeWWWe\n"
            "neeeeeee\n"
            "nnnnnnnn\n");
  EXPECT_EQ(picture(button_of(ControlState::disabled, down), {0, 0, 8, 11}),
            "nnnnnnnn\n"
            "neeeeeee\n"
            "neeeeeee\n"
            "neetttee\n"
            "neeetWWe\n"
            "neeeeWee\n"
            "neeeeeee\n"
            "neeeeeee\n"
            "neeeeeee\n"
            "neeeeeee\n"
            "nnnnnnnn\n");
  EXPECT_EQ(picture(button_of({}, up), {6, 0, 9, 10}),
            "WWd\n"
            "ppd\n"
            "ppd\n"
            "ppd\n"
            "ppd\n"
            "ppd\n"
            "ppd\n"
            "ppd\n"
            "ppd\n"
            "ddd\n");
}

TEST(MistLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 80 x 21 in its states and
  //   both variants, and the backgrounds the look names for its text and for
  //   selected text.
  // Success criteria: the pixels of the original: one gray line around white,
  //   which neither the mouse, the focus nor the state changes; red when
  //   invalid; the background named is the one drawn; text can be read on the
  //   selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text.
  const auto look = mistlook::create_mist_look();
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    Rgba8 inside{};
  };
  const look::Palette light = mistlook::mist_palette(false);
  for (const Case& check :
       {Case{.name = "rest", .flags = {}, .inside = white},
        Case{.name = "hover", .flags = ControlState::hover, .inside = white},
        Case{.name = "focus", .flags = ControlState::focused, .inside = white},
        Case{.name = "disabled",
             .flags = ControlState::disabled,
             .inside = white}}) {
    SCOPED_TRACE(check.name);
    const test::Image image =
        drawn(80, 21,
              [&](const look::ControlLook& given, look::DrawContext& context,
                  gfx::Rect& rect) {
                given.draw_text_control_border(context, rect, {}, check.flags);
              });
    EXPECT_EQ(picture(image, {0, 0, 3, 21}),
              "ddd\n"
              "dWW\n"
              "dWW\n"
              "dWW\n"
              "dWW\n"
              "dWW\n"
              "dWW\n"
              "dWW\n"
              "dWW\n"
              "dWW\n"
              "dWW\n"
              "dWW\n"
              "dWW\n"
              "dWW\n"
              "dWW\n"
              "dWW\n"
              "dWW\n"
              "dWW\n"
              "dWW\n"
              "dWW\n"
              "ddd\n");
    EXPECT_EQ(picture(image, {77, 0, 80, 21}),
              "ddd\n"
              "WWd\n"
              "WWd\n"
              "WWd\n"
              "WWd\n"
              "WWd\n"
              "WWd\n"
              "WWd\n"
              "WWd\n"
              "WWd\n"
              "WWd\n"
              "WWd\n"
              "WWd\n"
              "WWd\n"
              "WWd\n"
              "WWd\n"
              "WWd\n"
              "WWd\n"
              "WWd\n"
              "WWd\n"
              "ddd\n");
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
        80, 21,
        [](const look::ControlLook& given, look::DrawContext& context,
           gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, {},
                                         ControlState::invalid);
        },
        dark);
    EXPECT_GT(invalid.at(50, 0).r, invalid.at(50, 0).b + 80);
    const look::Palette palette = mistlook::mist_palette(dark);
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_GT(std::fabs(seen(*selection) -
                        seen(palette.get(ColorRole::document_text))),
              0.4F);
  }
}

TEST(MistLookTest, FramesGroupsAndLists) {
  // What is tested: the frame of a group of 60 x 40 and its inside; that of a
  //   scroll view at rest and with the focus.
  // Success criteria: the pixels of the original: one gray line, with room
  // within
  //   a group; that of a list takes the accent with the focus.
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
  EXPECT_EQ(picture(group, {57, 37, 60, 40}),
            "ppd\n"
            "ppd\n"
            "ddd\n");
  EXPECT_EQ(picture(group, {0, 37, 3, 40}),
            "dpp\n"
            "dpp\n"
            "ddd\n");
  EXPECT_EQ(picture(group, {57, 0, 60, 3}), "ddd\nppd\nppd\n");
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
  EXPECT_EQ(picture(list({}), {0, 0, 3, 3}), "ddd\ndpp\ndpp\n");
  EXPECT_EQ(picture(list({}), {57, 37, 60, 40}), "ppd\nppd\nddd\n");
  EXPECT_EQ(picture(list(ControlState::focused), {0, 0, 3, 3}),
            "FFF\nFpp\nFpp\n");
}

TEST(MistLookTest, SplittersHaveDots) {
  // What is tested: the splitter of a split view beside each other, 5 x 80,
  //   and of one above each other, 80 x 5; a short one and one of a single
  //   pixel.
  // Success criteria: the pixels of the original: three dots, 4 apart, in the
  //   middle, along the splitter, and nothing else; fewer where there is less
  //   room, none where there is not enough for one.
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
  EXPECT_EQ(picture(splitter(5, 80), {0, 30, 5, 50}),
            "ppppp\n"
            "ppppp\n"
            "ppppp\n"
            "ppppp\n"
            "ppppp\n"
            "pddpp\n"
            "pdpWp\n"
            "ppWWp\n"
            "ppppp\n"
            "pddpp\n"
            "pdpWp\n"
            "ppWWp\n"
            "ppppp\n"
            "pddpp\n"
            "pdpWp\n"
            "ppWWp\n"
            "ppppp\n"
            "ppppp\n"
            "ppppp\n"
            "ppppp\n");
  EXPECT_EQ(picture(splitter(80, 5), {35, 1, 46, 4}),
            "ddppddppddp\n"
            "dpWpdpWpdpW\n"
            "pWWppWWppWW\n");
  EXPECT_EQ(count(pattern(splitter(5, 80), {0, 0, 5, 80}, line)), 9);
  EXPECT_EQ(count(pattern(splitter(5, 8), {0, 0, 5, 8}, line)), 6);
  EXPECT_EQ(count(pattern(splitter(1, 80), {0, 0, 1, 80}, paper)), 80);
}

TEST(MistLookTest, LabelsHaveOneWeightAndTheSystemsFont) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: no label is bold, the titles have the color of the ink;
  //   the look wants the desktop's font.
  // Why it matters: without the font of its settings a program stands out on
  //   the desktop.
  const auto look = mistlook::create_mist_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(mistlook::mist_palette(false)),
            color(0x000000));
  EXPECT_EQ(look->column_title_text_color(mistlook::mist_palette(true)),
            color(0xE6E6E6));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(MistLookTest, FillsTheChosenRow) {
  // What is tested: a row of 100 x 21 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest, under the mouse and pressed; the
  //   triangle of a closed and an open row.
  // Success criteria: the accent from edge to edge with white text; the mouse
  //   marks nothing; column titles are buttons; the triangles have the
  //   pixels of the original: a black line, white inside.
  // Why it matters: the selection is what the next command acts on.
  const auto look = mistlook::create_mist_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const bool dark : {false, true}) {
    const look::Palette palette = mistlook::mist_palette(dark);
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
                color(dark ? 0x262626 : 0xFFFFFF));
    }
  }
  const auto title = [](ControlStateFlags flags) {
    return drawn(80, 23,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_column_title_background(context, rect, {}, flags);
                 });
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover)}) {
    EXPECT_EQ(picture(title(flags), {0, 0, 4, 4}),
              "WWWW\n"
              "Wppp\n"
              "Wppp\n"
              "Wppp\n");
    EXPECT_EQ(picture(title(flags), {76, 19, 80, 23}),
              "pppd\n"
              "pppd\n"
              "pppd\n"
              "dddd\n");
  }
  EXPECT_EQ(picture(title(ControlState::clicked), {0, 0, 2, 23}),
            "DD\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "Dg\n"
            "WW\n");
  const auto latch = [](bool open) {
    return drawn(9, 9,
                 [open](const look::ControlLook& given,
                        look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_list_latch(context, rect, {}, open, {},
                                         look::ListKind::outline);
                 });
  };
  const auto black_of = [](std::string rows) {
    std::ranges::replace_if(
        rows, [](char each) { return each == 'g' || each == 'p'; }, '.');
    return rows;
  };
  // on a chosen row in the first picture, on a white one in the second
  EXPECT_EQ(black_of(picture(latch(true), {0, 2, 9, 7})),
            black_of("#########\n"
                     "g#WWWWW#g\n"
                     "gg#WWW#gg\n"
                     "ggg#W#ggg\n"
                     "gggg#gggg\n"));
  EXPECT_EQ(pattern(latch(false), {2, 0, 7, 9}, black),
            "#....\n##...\n#.#..\n#..#.\n#...#\n#..#.\n#.#..\n##...\n#....\n");
  EXPECT_TRUE(is_near(latch(false).at(3, 4), white));
}

TEST(MistLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: a line of the font and 8 pixels for buttons, 10 for
  //   drop-downs and at least 6 for text fields; the marks and the switch are
  //   13 and 40 x 15 times the font's size over 12, rounded.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = mistlook::create_mist_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const text::FontHeight font = system.height(text::FontRole::plain);
  const float text_line = std::ceil(font.ascent + font.descent + font.leading);
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), text_line + 8);
  EXPECT_EQ(height(look::ControlKind::menu_field), text_line + 10);
  EXPECT_GE(height(look::ControlKind::text_control), text_line + 6);
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(13 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(40 * factor), std::round(15 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 1);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(MistLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = mistlook::create_mist_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = mistlook::mist_palette(false);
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

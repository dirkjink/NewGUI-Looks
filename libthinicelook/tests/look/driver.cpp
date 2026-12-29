// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libthinicelook/thinice_look.hpp>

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
  const look::Palette palette = thinicelook::thinice_palette(dark);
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
  draw(*thinicelook::create_thinice_look(), context, rect);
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

// The colors measured with the theme ThinIce in Debian 3.1
// (docs/thinice-look.md, "Colors" and "Shades").
constexpr Rgba8 paper = rgb(0xD3D3DD);
constexpr Rgba8 field = rgb(0xE5E5F7);
constexpr Rgba8 line = rgb(0x8E8EA1);
constexpr Rgba8 pressed = rgb(0xC1C1CC);
constexpr Rgba8 pressed_line = rgb(0x838393);
constexpr Rgba8 gray = rgb(0x747474);
constexpr Rgba8 chosen = rgb(0x336699);

// The names of the measured colors in the patterns of picture(). Those with
// more than one row are the original's own pixels (docs/thinice-look.md,
// "Measuring again").
constexpr std::array<std::pair<char, Rgba8>, 12> names{{{'#', black},
                                                        {'W', white},
                                                        {'p', paper},
                                                        {'d', line},
                                                        {'v', field},
                                                        {'o', rgb(0x8686C8)},
                                                        {'g', pressed},
                                                        {'D', pressed_line},
                                                        {'t', gray},
                                                        {'F', chosen},
                                                        {'K', rgb(0x2E4760)},
                                                        {'k', rgb(0x3585D4)}}};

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

TEST(ThinIceLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_thinice_look() twice in one registry, and
  // find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "thinice", the name
  //   "ThinIce" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(thinicelook::register_thinice_look(registry).has_value());
  const auto again = thinicelook::register_thinice_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(thinicelook::thinice_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "thinice");
  EXPECT_EQ(info.display_name, "ThinIce");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(ThinIceLookTest, HasItsMeasuredColors) {
  // What is tested: thinice_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors in the light variant; in both, text
  //   can be read on what it stands on; the look supplies the same.
  // Why it matters: the colors are most of what one knows a look by; NewGUI
  //   writes menu bars and drop-downs in the color of the menus' items, which
  //   on a dark window must not be black.
  using enum ColorRole;
  const look::Palette light = thinicelook::thinice_palette(false);
  struct Role {
    ColorRole role = ColorRole::panel_background;
    Rgba8 expected{};
  };
  for (const Role& check :
       {Role{.role = panel_background, .expected = paper},
        Role{.role = menu_background, .expected = paper},
        Role{.role = panel_text, .expected = black},
        Role{.role = list_background, .expected = field},
        Role{.role = list_selected_background, .expected = chosen},
        Role{.role = list_selected_item_text, .expected = white},
        Role{.role = menu_selected_background, .expected = chosen},
        Role{.role = window_tab, .expected = chosen},
        Role{.role = window_text, .expected = white},
        Role{.role = window_inactive_tab, .expected = rgb(0xBEBEC7)},
        Role{.role = window_inactive_text, .expected = rgb(0x474750)},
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
    const look::Palette palette = thinicelook::thinice_palette(dark);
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
        thinicelook::create_thinice_look()->colors(dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(ThinIceLookTest, FollowsTheAccent) {
  // What is tested: thinice_palette() with a green, a yellow and an invalid
  //   accent.
  // Success criteria: what is chosen, the title bar and progress bars are the
  //   accent, windows keep their color; text on yellow is black; the invalid
  //   color (a NaN) gives the look's own.
  // Why it matters: white on yellow cannot be read, and a NaN would draw
  //   nothing.
  const gfx::Color accent = color(0x4E9A06);
  const look::Palette palette = thinicelook::thinice_palette(false, accent);
  for (const ColorRole role :
       {ColorRole::list_selected_background,
        ColorRole::menu_selected_background, ColorRole::window_tab,
        ColorRole::keyboard_navigation, ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xD3D3DD));
  const look::Palette yellow =
      thinicelook::thinice_palette(false, color(0xFFE000));
  for (const ColorRole role :
       {ColorRole::list_selected_item_text, ColorRole::menu_selected_item_text,
        ColorRole::window_text}) {
    EXPECT_EQ(yellow.get(role), color(0x000000)) << static_cast<int>(role);
  }
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(
      thinicelook::thinice_palette(false, broken).get(ColorRole::window_tab),
      color(0x336699));
}

TEST(ThinIceLookTest, DrawsButtonsAsMeasured) {
  // What is tested: the upper left and the lower right corner of a button of
  //   80 x 25 in every state.
  // Success criteria: the pixels of the original: at rest a white line above
  //   and at the left and a gray one on the other sides; lighter under the
  //   mouse; pressed or on darker, with the two lines exchanged; disabled in
  //   the color as at rest; a triangle in the accent in the corner of the
  //   default button.
  // Why it matters: the edges are all that tells a button from the window, and
  //   one that is on from one that is not; the triangle tells what the return
  //   key does.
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
       .upper = "WWWW\n"
                "Wppp\n"
                "Wppp\n"
                "Wppp\n",
       .lower = "pppd\n"
                "pppd\n"
                "pppd\n"
                "dddd\n"},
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
       .upper = "dddd\n"
                "dppp\n"
                "dppp\n"
                "dppp\n",
       .lower = "pppW\n"
                "pppW\n"
                "pppW\n"
                "WWWW\n"},
      {.name = "default",
       .flags = ControlState::default_button,
       .upper = "WWWW\n"
                "Wppp\n"
                "Wpdd\n"
                "WpdF\n",
       .lower = "pppd\n"
                "pppd\n"
                "pppd\n"
                "dddd\n"}};
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    EXPECT_EQ(picture(image, {0, 0, 4, 4}), check.upper);
    EXPECT_EQ(picture(image, {76, 21, 80, 25}), check.lower);
  }
  const float factor =
      text::TextSystem::get_default().font_size(text::FontRole::plain) / 12;
  if (factor != 1) {
    GTEST_SKIP() << "the triangle is that of a font of 12";
  }
  EXPECT_EQ(picture(button(ControlState::default_button), {0, 0, 14, 14}),
            "WWWWWWWWWWWWWW\n"
            "Wppppppppppppp\n"
            "Wpdddddddddppp\n"
            "WpdFFFFFFFWppp\n"
            "WpdFFFFFFWpppp\n"
            "WpdFFFFFWppppp\n"
            "WpdFFFFWpppppp\n"
            "WpdFFFWppppppp\n"
            "WpdFFWpppppppp\n"
            "WpdFWppppppppp\n"
            "WpdWpppppppppp\n"
            "Wppppppppppppp\n"
            "Wppppppppppppp\n"
            "Wppppppppppppp\n");
}

TEST(ThinIceLookTest, DotsTheFocus) {
  // What is tested: both ends of a pressed button with the focus, and the dots
  //   of one in dark windows and of a disabled one.
  // Success criteria: the pixels of the original: every other pixel is black,
  //   3 from the edge, on and on around the corners; in dark windows a light
  //   color; none when disabled.
  // Why it matters: whoever works with the keyboard sees only by it which
  //   button the space bar presses.
  const test::Image held =
      button(ControlStateFlags(ControlState::focused) | ControlState::clicked);
  EXPECT_EQ(picture(held, {0, 0, 10, 25}),
            "DDDDDDDDDD\n"
            "Dggggggggg\n"
            "Dggggggggg\n"
            "Dgg#g#g#g#\n"
            "Dggggggggg\n"
            "Dgg#gggggg\n"
            "Dggggggggg\n"
            "Dgg#gggggg\n"
            "Dggggggggg\n"
            "Dgg#gggggg\n"
            "Dggggggggg\n"
            "Dgg#gggggg\n"
            "Dggggggggg\n"
            "Dgg#gggggg\n"
            "Dggggggggg\n"
            "Dgg#gggggg\n"
            "Dggggggggg\n"
            "Dgg#gggggg\n"
            "Dggggggggg\n"
            "Dgg#gggggg\n"
            "Dggggggggg\n"
            "Dgg#g#g#g#\n"
            "Dggggggggg\n"
            "Dggggggggg\n"
            "WWWWWWWWWW\n");
  EXPECT_EQ(picture(held, {70, 0, 80, 25}),
            "DDDDDDDDDW\n"
            "gggggggggW\n"
            "gggggggggW\n"
            "g#g#g#gggW\n"
            "gggggg#ggW\n"
            "gggggggggW\n"
            "gggggg#ggW\n"
            "gggggggggW\n"
            "gggggg#ggW\n"
            "gggggggggW\n"
            "gggggg#ggW\n"
            "gggggggggW\n"
            "gggggg#ggW\n"
            "gggggggggW\n"
            "gggggg#ggW\n"
            "gggggggggW\n"
            "gggggg#ggW\n"
            "gggggggggW\n"
            "gggggg#ggW\n"
            "gggggggggW\n"
            "gggggg#ggW\n"
            "g#g#g#gggW\n"
            "gggggggggW\n"
            "gggggggggW\n"
            "WWWWWWWWWW\n");
  const test::Image dark = button(ControlState::focused, true);
  EXPECT_EQ(pattern(dark, {3, 3, 13, 4}, rgb(0xE6E6E6)), "#.#.#.#.#.\n");
  const test::Image disabled =
      button(ControlStateFlags(ControlState::focused) | ControlState::disabled);
  EXPECT_EQ(count(pattern(disabled, {1, 1, 79, 24}, black)), 0);
}

TEST(ThinIceLookTest, FlatButtonsRiseUnderTheMouse) {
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

TEST(ThinIceLookTest, WritesLabelsInTheColorOfTheState) {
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
    const look::Palette palette = thinicelook::thinice_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color given = palette.get(ColorRole::control_text);
    thinicelook::create_thinice_look()->draw_label(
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
      14, 14,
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

TEST(ThinIceLookTest, SinksWhatIsChecked) {
  // What is tested: a check box and a radio button in their room of 14 x 14
  //   off, on, under the mouse, pressed and disabled, and a check box in
  //   between; and in dark windows.
  // Success criteria: the pixels of the original: off they are raised, on they
  //   are sunk and darker, without any mark; in between a check box is a line;
  //   disabled it is one line, a pixel larger, and unlike the original darker
  //   when on; in dark windows what is on has the accent.
  // Why it matters: the shade is the control's value; there is no mark that
  //   would tell it.
  const ControlStateFlags on = ControlState::activated;
  const ControlStateFlags disabled = ControlState::disabled;
  const gfx::Rect box{2, 2, 12, 12};
  EXPECT_EQ(picture(mark(false, {}), box),
            "WWWWWWWWWd\n"
            "Wppppppppd\n"
            "Wppppppppd\n"
            "Wppppppppd\n"
            "Wppppppppd\n"
            "Wppppppppd\n"
            "Wppppppppd\n"
            "Wppppppppd\n"
            "Wppppppppd\n"
            "dddddddddd\n");
  EXPECT_EQ(picture(mark(false, on), box),
            "dddddddddW\n"
            "dggggggggW\n"
            "dggggggggW\n"
            "dggggggggW\n"
            "dggggggggW\n"
            "dggggggggW\n"
            "dggggggggW\n"
            "dggggggggW\n"
            "dggggggggW\n"
            "WWWWWWWWWW\n");
  EXPECT_EQ(picture(mark(false, ControlState::partially_activated), box),
            "dddddddddp\n"
            "dWWWWWWWdW\n"
            "dWppppppdW\n"
            "dWppppppdW\n"
            "dWppppppdW\n"
            "dWppppppdW\n"
            "dWppppppdW\n"
            "dWppppppdW\n"
            "dddddddddW\n"
            "pWWWWWWWWW\n");
  EXPECT_EQ(picture(mark(false, disabled), {2, 2, 13, 13}),
            "ddddddddddd\n"
            "dpppppppppd\n"
            "dpppppppppd\n"
            "dpppppppppd\n"
            "dpppppppppd\n"
            "dpppppppppd\n"
            "dpppppppppd\n"
            "dpppppppppd\n"
            "dpppppppppd\n"
            "dpppppppppd\n"
            "ddddddddddd\n");
  EXPECT_EQ(picture(mark(false, on | disabled), {2, 2, 5, 4}), "ddd\ndgg\n");
  EXPECT_EQ(picture(mark(false, ControlState::hover), {2, 2, 5, 4}),
            "WWW\n"
            "Wvv\n");
  EXPECT_EQ(picture(mark(false, ControlState::clicked), {2, 2, 5, 4}),
            "WWW\n"
            "Wpp\n");

  const gfx::Rect circle{1, 1, 12, 12};
  EXPECT_EQ(picture(mark(true, {}), circle),
            "pppWWWWWppp\n"
            "ppWpppppdpp\n"
            "pWpppppppdp\n"
            "Wpppppppppd\n"
            "Wpppppppppd\n"
            "Wpppppppppd\n"
            "Wpppppppppd\n"
            "Wpppppppppd\n"
            "pWpppppppdp\n"
            "ppdpppppdpp\n"
            "pppdddddppp\n");
  EXPECT_EQ(picture(mark(true, on), circle),
            "pppdddddppp\n"
            "ppdgggggWpp\n"
            "pdgggggggWp\n"
            "dgggggggggW\n"
            "dgggggggggW\n"
            "dgggggggggW\n"
            "dgggggggggW\n"
            "dgggggggggW\n"
            "pdgggggggWp\n"
            "ppWgggggWpp\n"
            "pppWWWWWppp\n");
  EXPECT_EQ(picture(mark(true, on | disabled), circle),
            "pppdddddppp\n"
            "ppdgggggWpp\n"
            "pdgggggggWp\n"
            "dgggggggggW\n"
            "dgggggggggW\n"
            "dgggggggggW\n"
            "dgggggggggW\n"
            "dgggggggggW\n"
            "pdgggggggWp\n"
            "ppWgggggWpp\n"
            "pppWWWWWppp\n");
  // the first pixels of a row in the middle
  EXPECT_EQ(picture(mark(true, ControlState::hover), {1, 6, 4, 7}), "Wvv\n");
  EXPECT_EQ(picture(mark(true, ControlState::clicked), {1, 6, 4, 7}), "Wgg\n");

  for (const bool radio : {false, true}) {
    EXPECT_TRUE(is_near(mark(radio, on, true).at(6, 6), chosen));
    EXPECT_FALSE(is_near(mark(radio, on | disabled, true).at(6, 6), chosen));
  }
}

TEST(ThinIceLookTest, MarksTheFocusOfCheckBoxes) {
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
        for (std::int32_t i = 0; i < 14 * 14; i++) {
          const int step = std::abs(with.at(i % 14, i / 14).g -
                                    without.at(i % 14, i / 14).g);
          differing += step > 40 ? 1 : 0;
        }
        EXPECT_GT(differing, 5) << dark << radio;
      }
    }
  }
}

TEST(ThinIceLookTest, DrawsTheIconOfAToolButton) {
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

TEST(ThinIceLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 40 x 13, off, on, and on but disabled.
  // Success criteria: off, the handle is in the left half and the rest is gray;
  //   on, it is in the right half and the rest has the accent; no accent when
  //   disabled.
  // Why it matters: NewGUI has this control and GTK 2 has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(40, 13,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const ControlStateFlags on = ControlState::activated;
  EXPECT_EQ(picture(toggle({}), {0, 7, 3, 8}), "DWp\n");
  EXPECT_EQ(picture(toggle({}), {15, 7, 22, 8}), "ppdgggg\n");
  EXPECT_EQ(picture(toggle({}), {37, 7, 40, 8}), "ggW\n");
  EXPECT_EQ(picture(toggle(on), {0, 7, 3, 8}), "KFF\n");
  EXPECT_EQ(picture(toggle(on), {18, 7, 22, 8}), "FFWp\n");
  EXPECT_EQ(picture(toggle(on), {37, 7, 40, 8}), "FFk\n");
  EXPECT_EQ(picture(toggle(on | ControlState::disabled), {18, 7, 22, 8}),
            "ppWp\n");
}

TEST(ThinIceLookTest, FillsProgressBarsInTheAccent) {
  // What is tested: a progress bar of 90 x 20 filled to 35 in the palette's
  //   color and in a color of the application, and one that has not begun.
  // Success criteria: the pixels of the original: a sunk box, and in it, 3 from
  //   its edges, the accent, or the application's color, without edges.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position, std::uint32_t bar) {
    return drawn(90, 20,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(bar),
                                        position);
                 });
  };
  const test::Image image = progress(35, 0x336699);
  EXPECT_EQ(picture(image, {0, 0, 5, 5}),
            "DDDDD\n"
            "Dgggg\n"
            "Dgggg\n"
            "DggFF\n"
            "DggFF\n");
  EXPECT_EQ(picture(image, {31, 15, 37, 20}),
            "FFFFgg\n"
            "FFFFgg\n"
            "gggggg\n"
            "gggggg\n"
            "WWWWWW\n");
  EXPECT_EQ(picture(image, {87, 9, 90, 10}), "ggW\n");
  const test::Image green = progress(35, 0x4E9A06);
  EXPECT_TRUE(is_near(green.at(20, 3), rgb(0x4E9A06)));
  EXPECT_TRUE(is_near(green.at(20, 2), pressed));
  EXPECT_EQ(count(pattern(progress(0, 0x336699), {1, 1, 89, 19}, pressed)),
            88 * 18);
}

TEST(ThinIceLookTest, DrawsSliders) {
  // What is tested: a slider's bar that NewGUI makes 7 thick in a view of
  //   100 x 30, with one color and with two at 40 percent, in both directions;
  //   the size of the thumb, and the thumb at rest, under the mouse, held and
  //   disabled, in both directions.
  // Success criteria: a groove 13 thick whatever NewGUI gives, of one color
  //   unless the application gives two, filled from below when upright; a thumb
  //   of 31 x 11 at a font of 12, along the groove, with the measured slanted
  //   corners and slashes, lighter under the mouse and held; with the focus it
  //   has dots in the place of the slashes.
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
  EXPECT_EQ(count(pattern(one, {50, 0, 51, 30}, pressed)), 11);
  const Rgba8 green = rgb(0x00FF00);
  EXPECT_TRUE(is_near(slider(across, true).at(20, 12), green));
  EXPECT_TRUE(is_near(slider(across, true).at(60, 12), pressed));
  EXPECT_TRUE(is_near(slider(upright, true).at(12, 62), green));
  EXPECT_TRUE(is_near(slider(upright, true).at(12, 40), pressed));

  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto look = thinicelook::create_thinice_look();
  const gfx::Size size{std::round(31 * factor), std::round(11 * factor)};
  EXPECT_EQ(look->slider_thumb_size(system, across), size);
  EXPECT_EQ(look->slider_thumb_size(system, upright),
            (gfx::Size{size.h, size.w}));
  const auto thumb = [&](ControlStateFlags flags,
                         layout::Orientation orientation) {
    const bool level = orientation == layout::Orientation::horizontal;
    return drawn(level ? 31 : 11, level ? 11 : 31,
                 [=](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                   if (!flags.has(ControlState::disabled)) {
                     context.canvas.fill_rect(rect, {.color = color(0xC1C1CC)});
                   }
                   given.draw_slider_thumb(context, rect, {}, flags,
                                           orientation);
                 });
  };
  const gfx::Rect whole{0, 0, 31, 11};
  EXPECT_EQ(picture(thumb({}, across), whole),
            "ggggggWWWWWWWWWWWWWWWWWWWWWWWWd\n"
            "gggggWppppppppppppppppppppppppd\n"
            "ggggWpppppppppppdWppdWppppppppd\n"
            "gggWpppppppppppdWppdWpppppppppd\n"
            "ggWpppppppppppdWppdWppppppppppd\n"
            "gWpppppppppppdWppdWppppppppppdg\n"
            "WpppppppppppdWppdWppppppppppdgg\n"
            "WppppppppppdWppdWppppppppppdggg\n"
            "WpppppppppdWppdWppppppppppdgggg\n"
            "Wppppppppppppppppppppppppdggggg\n"
            "dddddddddddddddddddddddddgggggg\n");
  EXPECT_EQ(picture(thumb({}, upright), {0, 0, 11, 31}),
            "ggggggWWWWd\n"
            "gggggWppppd\n"
            "ggggWpppppd\n"
            "gggWppppppd\n"
            "ggWpppppppd\n"
            "gWppppppppd\n"
            "Wpppppppppd\n"
            "Wpppppppppd\n"
            "Wpppppppppd\n"
            "Wpppppppppd\n"
            "Wpppppppdpd\n"
            "WppppppdWpd\n"
            "WpppppdWppd\n"
            "WppppdWpppd\n"
            "WpppdWppdpd\n"
            "WppdWppdWpd\n"
            "WpdWppdWppd\n"
            "WpWppdWpppd\n"
            "WpppdWppppd\n"
            "WppdWpppppd\n"
            "WpdWppppppd\n"
            "WpWpppppppd\n"
            "Wpppppppppd\n"
            "Wpppppppppd\n"
            "Wpppppppppd\n"
            "Wppppppppdg\n"
            "Wpppppppdgg\n"
            "Wppppppdggg\n"
            "Wpppppdgggg\n"
            "Wppppdggggg\n"
            "dddddgggggg\n");
  EXPECT_EQ(picture(thumb(ControlState::disabled, across), whole),
            "ppppppWWWWWWWWWWWWWWWWWWWWWWWWd\n"
            "pppppWppppppppppppppppppppppppd\n"
            "ppppWpppppppppppdWppdWppppppppd\n"
            "pppWpppppppppppdWppdWpppppppppd\n"
            "ppWpppppppppppdWppdWppppppppppd\n"
            "pWpppppppppppdWppdWppppppppppdp\n"
            "WpppppppppppdWppdWppppppppppdpp\n"
            "WppppppppppdWppdWppppppppppdppp\n"
            "WpppppppppdWppdWppppppppppdpppp\n"
            "Wppppppppppppppppppppppppdppppp\n"
            "dddddddddddddddddddddddddpppppp\n");
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked}) {
    EXPECT_EQ(picture(thumb(state, across), {0, 5, 31, 6}),
              "gWvvvvvvvvvvvoWvvoWvvvvvvvvvvog\n");
  }
  const test::Image focused = thumb(ControlState::focused, across);
  EXPECT_GT(count(pattern(focused, whole, black)), 10);
  EXPECT_EQ(picture(focused, {0, 5, 4, 6}), "gWpp\n");
}

TEST(ThinIceLookTest, TabsOpenToTheirPage) {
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
    EXPECT_TRUE(is_near(at_depth(other, 0), paper));
    EXPECT_TRUE(is_near(at_depth(other, 1), paper));
    EXPECT_TRUE(is_near(at_depth(other, 2), lit ? white : pressed_line));
    for (const std::int32_t depth : {3, 20, 38}) {
      EXPECT_TRUE(is_near(at_depth(other, depth), pressed)) << depth;
    }
    EXPECT_TRUE(is_near(at_depth(other, 39), lit ? white : line));
  }
}

TEST(ThinIceLookTest, DrawsTabsAsMeasured) {
  // What is tested: both ends of the selected tab above its page and below it,
  //   34 x 26, the right end of another one, and the corner of the page.
  // Success criteria: the pixels of the original: a white line above and at the
  //   left, a gray one at the right, and the page's line, which is open between
  //   the edges of the tab.
  // Why it matters: a pixel too much of the page's line shows as a notch.
  const auto tab = [](look::Border side, bool selected,
                      ControlStateFlags flags) {
    return drawn(34, 26,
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
  EXPECT_EQ(picture(above, {0, 0, 4, 26}),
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
            "Wppp\n"
            "Wppp\n"
            "Wppp\n");
  EXPECT_EQ(picture(above, {30, 0, 34, 26}),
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
            "pppd\n"
            "pppd\n"
            "pppW\n");
  const test::Image below = tab(look::Border::bottom, true, {});
  EXPECT_EQ(picture(below, {0, 0, 4, 26}),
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
            "Wppp\n"
            "Wppp\n"
            "dddd\n");
  EXPECT_EQ(picture(below, {30, 0, 34, 26}),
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
            "pppd\n"
            "pppd\n"
            "dddd\n");
  EXPECT_EQ(picture(tab(look::Border::top, false, {}), {30, 0, 34, 26}),
            "pppp\n"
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
            "gggD\n"
            "WWWW\n");
  EXPECT_EQ(picture(tab(look::Border::bottom, false, {}), {30, 0, 34, 26}),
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
            "gggD\n"
            "DDDD\n"
            "pppp\n"
            "pppp\n");
  const test::Image focused =
      tab(look::Border::top, true, ControlState::focused);
  EXPECT_EQ(picture(focused, {0, 0, 6, 26}),
            "WWWWWW\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppp#p\n"
            "Wppppp\n"
            "Wppp#p\n"
            "Wppppp\n"
            "Wppp#p\n"
            "Wppppp\n"
            "Wppp#p\n"
            "Wppppp\n"
            "Wppp#p\n"
            "Wppppp\n"
            "Wppp#p\n"
            "Wppppp\n"
            "Wppp#p\n"
            "Wppppp\n"
            "Wppp#p\n"
            "Wppppp\n"
            "Wppp#p\n"
            "Wppppp\n"
            "Wppp#p\n"
            "Wppppp\n"
            "Wppppp\n"
            "Wppppp\n");
  EXPECT_EQ(picture(focused, {28, 0, 34, 26}),
            "WWWWWd\n"
            "pppppd\n"
            "pppppd\n"
            "pppppd\n"
            "#ppppd\n"
            "p#pppd\n"
            "pppppd\n"
            "p#pppd\n"
            "pppppd\n"
            "p#pppd\n"
            "pppppd\n"
            "p#pppd\n"
            "pppppd\n"
            "p#pppd\n"
            "pppppd\n"
            "p#pppd\n"
            "pppppd\n"
            "p#pppd\n"
            "pppppd\n"
            "p#pppd\n"
            "pppppd\n"
            "p#pppd\n"
            "#ppppd\n"
            "pppppd\n"
            "pppppd\n"
            "pppppW\n");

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

TEST(ThinIceLookTest, DrawsTheScrollBar) {
  // What is tested: a scroll bar of 13 x 150 and one of 150 x 13 with a thumb
  //   at the original's place, at rest, under the mouse, held and with nothing
  //   to scroll, with its buttons at rest, under the mouse and pressed.
  // Success criteria: the pixels of the original: a sunk box, in it raised
  //   buttons and a thumb with two slanted corners and two slashes, lighter
  //   under the mouse; a pressed button is sunk; with nothing to scroll the
  //   thumb takes all the room and the arrows stay black.
  // Why it matters: the thumb shows which part of the document one sees.
  const auto bar = [](layout::Orientation orientation, ControlStateFlags flags,
                      ControlStateFlags button_flags = {},
                      bool pressed_button = false) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 13 : 150, upright ? 150 : 13,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          // NewGUI keeps a pixel for the bar's line on every side
          look.draw_scroll_bar_button(
              context, {1, 1, 12, 12}, {}, {}, button_flags,
              upright ? look::ArrowDirection::up : look::ArrowDirection::left,
              orientation, pressed_button);
          look.draw_scroll_bar_button(
              context,
              upright ? gfx::Rect{1, 138, 12, 149} : gfx::Rect{138, 1, 149, 12},
              {}, {}, button_flags,
              upright ? look::ArrowDirection::down
                      : look::ArrowDirection::right,
              orientation, pressed_button);
          if (flags.has(ControlState::disabled)) {
            return;
          }
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 48, 12, 84} : gfx::Rect{48, 1, 84, 12};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const auto upright = layout::Orientation::vertical;
  const auto across = layout::Orientation::horizontal;
  const test::Image rest = bar(upright, {});
  EXPECT_EQ(picture(rest, {0, 0, 13, 14}),
            "DDDDDDDDDDDDW\n"
            "DWWWWWWWWWWdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppp#ppppdW\n"
            "DWppp###pppdW\n"
            "DWpp#####ppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DdddddddddddW\n"
            "DgggggggggggW\n"
            "DgggggggggggW\n");
  EXPECT_EQ(picture(rest, {0, 46, 13, 86}),
            "DgggggggggggW\n"
            "DgggggggggggW\n"
            "DggggggWWWWdW\n"
            "DgggggWppppdW\n"
            "DggggWpppppdW\n"
            "DgggWppppppdW\n"
            "DggWpppppppdW\n"
            "DgWppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppdpdW\n"
            "DWppppppdWpdW\n"
            "DWpppppdWppdW\n"
            "DWppppdWpppdW\n"
            "DWpppdWppdpdW\n"
            "DWppdWppdWpdW\n"
            "DWpdWppdWppdW\n"
            "DWpWppdWpppdW\n"
            "DWpppdWppppdW\n"
            "DWppdWpppppdW\n"
            "DWpdWppppppdW\n"
            "DWpWpppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWppppppppdgW\n"
            "DWpppppppdggW\n"
            "DWppppppdgggW\n"
            "DWpppppdggggW\n"
            "DWppppdgggggW\n"
            "DdddddggggggW\n"
            "DgggggggggggW\n"
            "DgggggggggggW\n");
  EXPECT_EQ(picture(rest, {0, 136, 13, 150}),
            "DgggggggggggW\n"
            "DgggggggggggW\n"
            "DWWWWWWWWWWdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpp#####ppdW\n"
            "DWppp###pppdW\n"
            "DWpppp#ppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DdddddddddddW\n"
            "WWWWWWWWWWWWW\n");
  const test::Image level = bar(across, {});
  EXPECT_EQ(picture(level, {0, 0, 14, 13}),
            "DDDDDDDDDDDDDD\n"
            "DWWWWWWWWWWdgg\n"
            "DWpppppppppdgg\n"
            "DWpppppppppdgg\n"
            "DWppppp#pppdgg\n"
            "DWpppp##pppdgg\n"
            "DWppp###pppdgg\n"
            "DWpppp##pppdgg\n"
            "DWppppp#pppdgg\n"
            "DWpppppppppdgg\n"
            "DWpppppppppdgg\n"
            "Ddddddddddddgg\n"
            "WWWWWWWWWWWWWW\n");
  EXPECT_EQ(picture(level, {136, 0, 150, 13}),
            "DDDDDDDDDDDDDW\n"
            "ggWWWWWWWWWWdW\n"
            "ggWpppppppppdW\n"
            "ggWpppppppppdW\n"
            "ggWppp#pppppdW\n"
            "ggWppp##ppppdW\n"
            "ggWppp###pppdW\n"
            "ggWppp##ppppdW\n"
            "ggWppp#pppppdW\n"
            "ggWpppppppppdW\n"
            "ggWpppppppppdW\n"
            "ggdddddddddddW\n"
            "WWWWWWWWWWWWWW\n");
  EXPECT_EQ(picture(level, {46, 0, 86, 13}),
            "DDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDD\n"
            "ggggggggWWWWWWWWWWWWWWWWWWWWWWWWWWWWWdgg\n"
            "gggggggWpppppppppppppppppppppppppppppdgg\n"
            "ggggggWpppppppppppppdWppdWpppppppppppdgg\n"
            "gggggWpppppppppppppdWppdWppppppppppppdgg\n"
            "ggggWpppppppppppppdWppdWpppppppppppppdgg\n"
            "gggWpppppppppppppdWppdWpppppppppppppdggg\n"
            "ggWpppppppppppppdWppdWpppppppppppppdgggg\n"
            "ggWppppppppppppdWppdWpppppppppppppdggggg\n"
            "ggWpppppppppppdWppdWpppppppppppppdgggggg\n"
            "ggWpppppppppppppppppppppppppppppdggggggg\n"
            "ggddddddddddddddddddddddddddddddgggggggg\n"
            "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW\n");
  for (const ControlState state :
       {ControlState::hover, ControlState::activated}) {
    EXPECT_EQ(picture(bar(upright, state), {0, 46, 13, 56}),
              "DgggggggggggW\n"
              "DgggggggggggW\n"
              "DggggggWWWWoW\n"
              "DgggggWvvvvoW\n"
              "DggggWvvvvvoW\n"
              "DgggWvvvvvvoW\n"
              "DggWvvvvvvvoW\n"
              "DgWvvvvvvvvoW\n"
              "DWvvvvvvvvvoW\n"
              "DWvvvvvvvvvoW\n");
  }
  EXPECT_EQ(picture(bar(upright, {}, ControlState::hover), {0, 0, 13, 14}),
            "DDDDDDDDDDDDW\n"
            "DWWWWWWWWWWoW\n"
            "DWvvvvvvvvvoW\n"
            "DWvvvvvvvvvoW\n"
            "DWvvvvvvvvvoW\n"
            "DWvvvv#vvvvoW\n"
            "DWvvv###vvvoW\n"
            "DWvv#####vvoW\n"
            "DWvvvvvvvvvoW\n"
            "DWvvvvvvvvvoW\n"
            "DWvvvvvvvvvoW\n"
            "DoooooooooooW\n"
            "DgggggggggggW\n"
            "DgggggggggggW\n");
  const test::Image held = bar(upright, {}, {}, true);
  EXPECT_EQ(picture(held, {0, 0, 13, 14}),
            "DDDDDDDDDDDDW\n"
            "DDDDDDDDDDDWW\n"
            "DDgggggggggWW\n"
            "DDgggggggggWW\n"
            "DDgggggggggWW\n"
            "DDgggg#ggggWW\n"
            "DDggg###gggWW\n"
            "DDgg#####ggWW\n"
            "DDgggggggggWW\n"
            "DDgggggggggWW\n"
            "DDgggggggggWW\n"
            "DWWWWWWWWWWWW\n"
            "DgggggggggggW\n"
            "DgggggggggggW\n");
  const test::Image idle =
      bar(upright, ControlState::disabled, ControlState::disabled);
  EXPECT_EQ(picture(idle, {0, 0, 13, 20}),
            "DDDDDDDDDDDDW\n"
            "DWWWWWWWWWWdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppp#ppppdW\n"
            "DWppp###pppdW\n"
            "DWpp#####ppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DdddddddddddW\n"
            "DggggggWWWWdW\n"
            "DgggggWppppdW\n"
            "DggggWpppppdW\n"
            "DgggWppppppdW\n"
            "DggWpppppppdW\n"
            "DgWppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n");
  EXPECT_EQ(picture(idle, {0, 66, 13, 84}),
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppdpdW\n"
            "DWppppppdWpdW\n"
            "DWpppppdWppdW\n"
            "DWppppdWpppdW\n"
            "DWpppdWppdpdW\n"
            "DWppdWppdWpdW\n"
            "DWpdWppdWppdW\n"
            "DWpWppdWpppdW\n"
            "DWpppdWppppdW\n"
            "DWppdWpppppdW\n"
            "DWpdWppppppdW\n"
            "DWpWpppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n"
            "DWpppppppppdW\n");
  EXPECT_TRUE(thinicelook::create_thinice_look()->has_scroll_bar_arrows());
}

TEST(ThinIceLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 25 with an open title; a menu of
  //   124 x 109 with the original's items: one that is selected and marked, one
  //   with a submenu; the room for a shadow; the color of an open title's text.
  // Success criteria: the pixels of the original: the bar and the menu are
  // raised; the
  //   item and the open title are flat in the accent; the mark is a check box
  //   that is on, on a chosen item with edges in shades of the accent; the
  //   arrow has the color of the text beside it; no shadow.
  // Why it matters: the selected item is what a click chooses; an arrow in the
  //   color of the item would vanish.
  const test::Image bar =
      drawn(60, 25,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_menu_bar_background(context, rect, {}, {});
              gfx::Rect title{3, 2, 37, 23};
              look.draw_menu_bar_item_background(context, title, {},
                                                 ControlState::activated);
            });
  // below these rows the original's menu lies over the bar
  EXPECT_EQ(picture(bar, {0, 0, 6, 23}),
            "WWWWWW\n"
            "Wppppp\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n"
            "WppFFF\n");
  EXPECT_EQ(picture(bar, {34, 17, 40, 23}),
            "FFFppp\n"
            "FFFppp\n"
            "FFFppp\n"
            "FFFppp\n"
            "FFFppp\n"
            "FFFppp\n");
  EXPECT_EQ(picture(bar, {50, 23, 52, 25}), "pp\ndd\n");

  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const auto draw_menu = [](bool selected, bool marked) {
    return drawn(124, 109,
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
                     look.draw_menu_item_mark(
                         context, {2, 22, 23, 41}, text,
                         selected ? ControlStateFlags(ControlState::activated)
                                  : ControlStateFlags{});
                   }
                   gfx::Rect arrow{110, 68, 120, 87};
                   look.draw_arrow_shape(context, arrow, text,
                                         look::ArrowDirection::right, {},
                                         menu_tint);
                 });
  };
  const test::Image menu = draw_menu(false, true);
  EXPECT_EQ(picture(menu, {0, 0, 20, 21}),
            "WWWWWWWWWWWWWWWWWWWW\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n");
  EXPECT_EQ(picture(menu, {0, 22, 20, 41}),
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "WppppppppdddddddddWp\n"
            "WppppppppdggggggggWp\n"
            "WppppppppdggggggggWp\n"
            "WppppppppdggggggggWp\n"
            "WppppppppdggggggggWp\n"
            "WppppppppdggggggggWp\n"
            "WppppppppdggggggggWp\n"
            "WppppppppdggggggggWp\n"
            "WppppppppdggggggggWp\n"
            "WppppppppWWWWWWWWWWp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n");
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
            "Wppppppppppppppppppp\n"
            "WpFFFFFFFFFFFFFFFFFF\n"
            "WpFFFFFFFFFFFFFFFFFF\n"
            "WpFFFFFFFFFFFFFFFFFF\n"
            "WpFFFFFFFFFFFFFFFFFF\n"
            "WpFFFFFFFKKKKKKKKKkF\n"
            "WpFFFFFFFKggggggggkF\n"
            "WpFFFFFFFKggggggggkF\n"
            "WpFFFFFFFKggggggggkF\n"
            "WpFFFFFFFKggggggggkF\n"
            "WpFFFFFFFKggggggggkF\n"
            "WpFFFFFFFKggggggggkF\n"
            "WpFFFFFFFKggggggggkF\n"
            "WpFFFFFFFKggggggggkF\n"
            "WpFFFFFFFkkkkkkkkkkF\n"
            "WpFFFFFFFFFFFFFFFFFF\n"
            "WpFFFFFFFFFFFFFFFFFF\n"
            "WpFFFFFFFFFFFFFFFFFF\n"
            "WpFFFFFFFFFFFFFFFFFF\n"
            "WpFFFFFFFFFFFFFFFFFF\n"
            "Wppppppppppppppppppp\n");
  const auto look = thinicelook::create_thinice_look();
  for (const bool dark : {false, true}) {
    EXPECT_EQ(
        look->menu_bar_item_text_color(thinicelook::thinice_palette(dark)),
        color(0xFFFFFF));
  }
  EXPECT_EQ(look->menu_shadow_insets(), look::Insets{});
}

TEST(ThinIceLookTest, DropDownsHaveATriangle) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 25 at rest, under
  //   the mouse, with the focus and disabled.
  // Success criteria: the pixels of the original: a button's box and at its
  //   right the edges of a triangle, also when disabled; the dots of the focus
  //   beside its line, where NewGUI leaves them visible.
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
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppdddddddddWppd\n"
            "ppppppppppdWpppppdWppd\n"
            "ppppppppppdWppppdWpppd\n"
            "pppppppppppdWpppdWpppd\n"
            "pppppppppppdWppdWppppd\n"
            "ppppppppppppdWpdWppppd\n"
            "ppppppppppppdWdWpppppd\n"
            "pppppppppppppddWpppppd\n"
            "pppppppppppppdWppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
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
            "vvvvvvvvvvvvvvvvvvvvvo\n"
            "vvvvvvvvvvvvvvvvvvvvvo\n"
            "vvvvvvvvvoooooooooWvvo\n"
            "vvvvvvvvvvoWvvvvvoWvvo\n"
            "vvvvvvvvvvoWvvvvoWvvvo\n"
            "vvvvvvvvvvvoWvvvoWvvvo\n"
            "vvvvvvvvvvvoWvvoWvvvvo\n"
            "vvvvvvvvvvvvoWvoWvvvvo\n"
            "vvvvvvvvvvvvoWoWvvvvvo\n"
            "vvvvvvvvvvvvvooWvvvvvo\n"
            "vvvvvvvvvvvvvoWvvvvvvo\n"
            "vvvvvvvvvvvvvvvvvvvvvo\n"
            "vvvvvvvvvvvvvvvvvvvvvo\n"
            "vvvvvvvvvvvvvvvvvvvvvo\n"
            "vvvvvvvvvvvvvvvvvvvvvo\n"
            "vvvvvvvvvvvvvvvvvvvvvo\n"
            "vvvvvvvvvvvvvvvvvvvvvo\n"
            "vvvvvvvvvvvvvvvvvvvvvo\n"
            "oooooooooooooooooooooo\n");
  EXPECT_EQ(picture(field(ControlState::disabled), sign),
            "WWWWWWWWWWWWWWWWWWWWWd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppdddddddddWppd\n"
            "ppppppppppdWpppppdWppd\n"
            "ppppppppppdWppppdWpppd\n"
            "pppppppppppdWpppdWpppd\n"
            "pppppppppppdWppdWppppd\n"
            "ppppppppppppdWpdWppppd\n"
            "ppppppppppppdWdWpppppd\n"
            "pppppppppppppddWpppppd\n"
            "pppppppppppppdWppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "pppppppppppppppppppppd\n"
            "dddddddddddddddddddddd\n");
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

TEST(ThinIceLookTest, SpinnersHaveAButtonAboveTheOther) {
  // What is tested: whether the look has a stepper; both buttons at rest, under
  //   the mouse, held as NewGUI's spinner says it (activated) and disabled.
  // Success criteria: it has; the pixels of the original: a raised box each,
  //   lighter under the mouse, darker and sunk while held; the arrow is gray
  //   with a light copy when disabled, and nearer to the other button's.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  EXPECT_TRUE(thinicelook::create_thinice_look()->has_stepper());
  const auto button_of = [](ControlStateFlags flags,
                            look::ArrowDirection direction) {
    const bool first = direction == look::ArrowDirection::up;
    return drawn(12, first ? 11 : 12,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_stepper_button(context, rect, {}, flags,
                                            direction);
                 });
  };
  const auto up = look::ArrowDirection::up;
  const auto down = look::ArrowDirection::down;
  const gfx::Rect upper{0, 0, 12, 11};
  const gfx::Rect lower{0, 0, 12, 12};
  EXPECT_EQ(picture(button_of({}, up), upper),
            "WWWWWWWWWWWd\n"
            "Wppppppppppd\n"
            "Wppppppppppd\n"
            "Wppppppppppd\n"
            "Wppppppppppd\n"
            "Wpppp#pppppd\n"
            "Wppp###ppppd\n"
            "Wpp#####pppd\n"
            "Wppppppppppd\n"
            "Wppppppppppd\n"
            "dddddddddddd\n");
  EXPECT_EQ(picture(button_of({}, down), lower),
            "WWWWWWWWWWWd\n"
            "Wppppppppppd\n"
            "Wppppppppppd\n"
            "Wpp#####pppd\n"
            "Wppp###ppppd\n"
            "Wpppp#pppppd\n"
            "Wppppppppppd\n"
            "Wppppppppppd\n"
            "Wppppppppppd\n"
            "Wppppppppppd\n"
            "Wppppppppppd\n"
            "dddddddddddd\n");
  EXPECT_EQ(picture(button_of(ControlState::hover, up), upper),
            "WWWWWWWWWWWo\n"
            "Wvvvvvvvvvvo\n"
            "Wvvvvvvvvvvo\n"
            "Wvvvvvvvvvvo\n"
            "Wvvvvvvvvvvo\n"
            "Wvvvv#vvvvvo\n"
            "Wvvv###vvvvo\n"
            "Wvv#####vvvo\n"
            "Wvvvvvvvvvvo\n"
            "Wvvvvvvvvvvo\n"
            "oooooooooooo\n");
  EXPECT_EQ(picture(button_of(ControlState::activated, up), upper),
            "DDDDDDDDDDDW\n"
            "DggggggggggW\n"
            "DggggggggggW\n"
            "DggggggggggW\n"
            "DggggggggggW\n"
            "Dgggg#gggggW\n"
            "Dggg###ggggW\n"
            "Dgg#####gggW\n"
            "DggggggggggW\n"
            "DggggggggggW\n"
            "WWWWWWWWWWWW\n");
  EXPECT_EQ(picture(button_of(ControlState::disabled, up), upper),
            "WWWWWWWWWWWd\n"
            "Wppppppppppd\n"
            "Wppppppppppd\n"
            "Wppppppppppd\n"
            "Wppppppppppd\n"
            "Wpppptpppppd\n"
            "Wppptttppppd\n"
            "Wpptttttpppd\n"
            "WpppWWWWWppd\n"
            "Wppppppppppd\n"
            "dddddddddddd\n");
  EXPECT_EQ(picture(button_of(ControlState::disabled, down), lower),
            "WWWWWWWWWWWd\n"
            "Wppppppppppd\n"
            "Wppppppppppd\n"
            "Wpptttttpppd\n"
            "WppptttWWppd\n"
            "WpppptWWpppd\n"
            "WpppppWppppd\n"
            "Wppppppppppd\n"
            "Wppppppppppd\n"
            "Wppppppppppd\n"
            "Wppppppppppd\n"
            "dddddddddddd\n");
}

TEST(ThinIceLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 80 x 23 in its states and
  //   both variants, and the backgrounds the look names for its text and for
  //   selected text.
  // Success criteria: the pixels of the original: a sunk line around the field,
  //   which neither the mouse, the focus nor the state changes; red when
  //   invalid; the background named is the one drawn; text can be read on the
  //   selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text.
  const auto look = thinicelook::create_thinice_look();
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    Rgba8 inside{};
  };
  const look::Palette light = thinicelook::thinice_palette(false);
  for (const Case& check :
       {Case{.name = "rest", .flags = {}, .inside = field},
        Case{.name = "hover", .flags = ControlState::hover, .inside = field},
        Case{.name = "focus", .flags = ControlState::focused, .inside = field},
        Case{.name = "disabled",
             .flags = ControlState::disabled,
             .inside = field}}) {
    SCOPED_TRACE(check.name);
    const test::Image image =
        drawn(80, 23,
              [&](const look::ControlLook& given, look::DrawContext& context,
                  gfx::Rect& rect) {
                given.draw_text_control_border(context, rect, {}, check.flags);
              });
    EXPECT_EQ(picture(image, {0, 0, 3, 23}),
              "ddd\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "dvv\n"
              "WWW\n");
    EXPECT_EQ(picture(image, {77, 0, 80, 23}),
              "ddW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "vvW\n"
              "WWW\n");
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
        80, 23,
        [](const look::ControlLook& given, look::DrawContext& context,
           gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, {},
                                         ControlState::invalid);
        },
        dark);
    EXPECT_GT(invalid.at(50, 0).r, invalid.at(50, 0).b + 80);
    const look::Palette palette = thinicelook::thinice_palette(dark);
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_GT(std::fabs(seen(*selection) -
                        seen(palette.get(ColorRole::document_text))),
              0.4F);
  }
}

TEST(ThinIceLookTest, FramesGroupsAndLists) {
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
  EXPECT_EQ(picture(list({}), {57, 37, 60, 40}), "ppW\nppW\nWWW\n");
  EXPECT_EQ(picture(list(ControlState::focused), {0, 0, 3, 3}),
            "ddd\ndFF\ndFp\n");
}

TEST(ThinIceLookTest, SplittersHaveDots) {
  // What is tested: the splitter of a split view beside each other, 5 x 80,
  //   and of one above each other, 80 x 5; a short one and one of a single
  //   pixel.
  // Success criteria: the pixels of the original: five dots, 8 apart, in the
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
  EXPECT_EQ(picture(splitter(5, 80), {0, 20, 5, 60}),
            "ppppp\n"
            "ppppp\n"
            "ppppp\n"
            "pddpp\n"
            "pdpWp\n"
            "ppWWp\n"
            "ppppp\n"
            "ppppp\n"
            "ppppp\n"
            "ppppp\n"
            "ppppp\n"
            "pddpp\n"
            "pdpWp\n"
            "ppWWp\n"
            "ppppp\n"
            "ppppp\n"
            "ppppp\n"
            "ppppp\n"
            "ppppp\n"
            "pddpp\n"
            "pdpWp\n"
            "ppWWp\n"
            "ppppp\n"
            "ppppp\n"
            "ppppp\n"
            "ppppp\n"
            "ppppp\n"
            "pddpp\n"
            "pdpWp\n"
            "ppWWp\n"
            "ppppp\n"
            "ppppp\n"
            "ppppp\n"
            "ppppp\n"
            "ppppp\n"
            "pddpp\n"
            "pdpWp\n"
            "ppWWp\n"
            "ppppp\n"
            "ppppp\n");
  EXPECT_EQ(picture(splitter(80, 5), {23, 1, 34, 4}),
            "ddppppppddp\n"
            "dpWpppppdpW\n"
            "pWWppppppWW\n");
  EXPECT_EQ(count(pattern(splitter(5, 80), {0, 0, 5, 80}, line)), 15);
  EXPECT_EQ(count(pattern(splitter(5, 12), {0, 0, 5, 12}, line)), 6);
  EXPECT_EQ(count(pattern(splitter(1, 80), {0, 0, 1, 80}, paper)), 80);
}

TEST(ThinIceLookTest, LabelsHaveOneWeightAndTheSystemsFont) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: no label is bold, the titles have the color of the ink;
  //   the look wants the desktop's font.
  // Why it matters: without the font of its settings a program stands out on
  //   the desktop.
  const auto look = thinicelook::create_thinice_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(thinicelook::thinice_palette(false)),
            color(0x000000));
  EXPECT_EQ(look->column_title_text_color(thinicelook::thinice_palette(true)),
            color(0xE6E6E6));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(ThinIceLookTest, FillsTheChosenRow) {
  // What is tested: a row of 100 x 21 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest, under the mouse and pressed; the
  //   triangle of a closed and an open row.
  // Success criteria: the accent from edge to edge with white text; the mouse
  //   marks nothing; column titles are buttons; the triangles have the
  //   pixels of the original: a black line, the color of the list inside.
  // Why it matters: the selection is what the next command acts on.
  const auto look = thinicelook::create_thinice_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const bool dark : {false, true}) {
    const look::Palette palette = thinicelook::thinice_palette(dark);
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
                color(dark ? 0x26262E : 0xE5E5F7));
    }
  }
  const auto title = [](ControlStateFlags flags) {
    return drawn(80, 25,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_column_title_background(context, rect, {}, flags);
                 });
  };
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked}) {
    const bool hot = state == ControlState::hover;
    EXPECT_EQ(picture(title(state), {0, 0, 2, 25}), hot ? "WW\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "Wv\n"
                                                          "oo\n"
                                                        : "DD\n"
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
                                                          "Dg\n"
                                                          "Dg\n"
                                                          "WW\n");
  }
  EXPECT_EQ(picture(title({}), {0, 0, 4, 4}),
            "WWWW\n"
            "Wppp\n"
            "Wppp\n"
            "Wppp\n");
  EXPECT_EQ(picture(title({}), {76, 21, 80, 25}),
            "pppd\n"
            "pppd\n"
            "pppd\n"
            "dddd\n");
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
  // on a chosen row in the first picture, on that of the list in the second
  EXPECT_EQ(black_of(picture(latch(true), {0, 2, 9, 7})),
            black_of("#########\n"
                     "g#vvvvv#g\n"
                     "gg#vvv#gg\n"
                     "ggg#v#ggg\n"
                     "gggg#gggg\n"));
  EXPECT_EQ(pattern(latch(false), {2, 0, 7, 9}, black),
            "#....\n##...\n#.#..\n#..#.\n#...#\n#..#.\n#.#..\n##...\n#....\n");
  EXPECT_TRUE(is_near(latch(false).at(3, 4), field));
}

TEST(ThinIceLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: a line of the font and 10 pixels for buttons and
  //   drop-downs and at least 8 for text fields; the marks and the switch are
  //   14 and 40 x 13 times the font's size over 12, rounded.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = thinicelook::create_thinice_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const text::FontHeight font = system.height(text::FontRole::plain);
  const float text_line = std::ceil(font.ascent + font.descent + font.leading);
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), text_line + 10);
  EXPECT_EQ(height(look::ControlKind::menu_field), text_line + 10);
  EXPECT_GE(height(look::ControlKind::text_control), text_line + 8);
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(14 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(40 * factor), std::round(13 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 1);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(ThinIceLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = thinicelook::create_thinice_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = thinicelook::thinice_palette(false);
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

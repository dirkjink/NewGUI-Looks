// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgrandcanyonlook/grand_canyon_look.hpp>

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
  const look::Palette palette = grandcanyonlook::grand_canyon_palette(dark);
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
  draw(*grandcanyonlook::create_grand_canyon_look(), context, rect);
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

// The colors measured with Grand Canyon in Debian 3.1
// (docs/grand-canyon-look.md, "Colors").
constexpr Rgba8 paper = rgb(0xEEEEE0);
constexpr Rgba8 sand_line = rgb(0xB0AB8F);
constexpr Rgba8 sand_last = rgb(0xBAB598);
constexpr Rgba8 rose_line = rgb(0x756352);
constexpr Rgba8 rose_last = rgb(0x8C745D);
constexpr Rgba8 gray = rgb(0xBAB598);
constexpr Rgba8 dust = rgb(0xD8C2AD);
constexpr Rgba8 shade = rgb(0xB5B58F);
constexpr Rgba8 rim = rgb(0xA39990);
constexpr Rgba8 rim_light = rgb(0xDDD4CC);

// A pixel of the original.
struct Place {
  std::int32_t x = 0;
  std::int32_t y = 0;
  std::uint32_t color = 0;
};

// Whether the pixels of \a image are near \a places of the original, which are
// images there and drawn here.
testing::AssertionResult has_places(const test::Image& image,
                                    const std::vector<Place>& places,
                                    int tolerance = 3) {
  for (const Place& place : places) {
    testing::AssertionResult there =
        is_near(image.at(place.x, place.y), rgb(place.color), tolerance);
    if (!there) {
      return there << " at " << place.x << ", " << place.y;
    }
  }
  return testing::AssertionSuccess();
}

// A button of 80 x 25
const std::vector<Place> sand_places{{.x = 40, .y = 0, .color = 0xB0AB8F},
                                     {.x = 40, .y = 1, .color = 0xDCD7BB},
                                     {.x = 40, .y = 2, .color = 0xE7E3CC},
                                     {.x = 40, .y = 3, .color = 0xE3DEC4},
                                     {.x = 40, .y = 12, .color = 0xE1DCC2},
                                     {.x = 40, .y = 23, .color = 0xE6E2C9},
                                     {.x = 40, .y = 22, .color = 0xEFECDC},
                                     {.x = 40, .y = 21, .color = 0xECE9D5},
                                     {.x = 40, .y = 20, .color = 0xE8E4CD},
                                     {.x = 40, .y = 19, .color = 0xE3DEC4},
                                     {.x = 40, .y = 24, .color = 0xBAB598},
                                     {.x = 0, .y = 12, .color = 0xB0AB8F},
                                     {.x = 1, .y = 12, .color = 0xDCD7BB},
                                     {.x = 2, .y = 12, .color = 0xE7E3CC},
                                     {.x = 3, .y = 12, .color = 0xE3DEC4},
                                     {.x = 78, .y = 12, .color = 0xE6E2C9},
                                     {.x = 77, .y = 12, .color = 0xEFECDC},
                                     {.x = 76, .y = 12, .color = 0xECE9D5},
                                     {.x = 75, .y = 12, .color = 0xE8E4CD},
                                     {.x = 74, .y = 12, .color = 0xE3DEC4},
                                     {.x = 79, .y = 12, .color = 0xBAB598},
                                     {.x = 3, .y = 3, .color = 0xFAF9F5},
                                     {.x = 4, .y = 4, .color = 0xFAF9F5},
                                     {.x = 5, .y = 4, .color = 0xEFECDA},
                                     {.x = 0, .y = 0, .color = 0xEEEEE0},
                                     {.x = 79, .y = 24, .color = 0xEEEEE0}};
const std::vector<Place> rose_places{{.x = 40, .y = 0, .color = 0x756352},
                                     {.x = 40, .y = 1, .color = 0xC6AB91},
                                     {.x = 40, .y = 2, .color = 0xD8C2AD},
                                     {.x = 40, .y = 3, .color = 0xD1B8A0},
                                     {.x = 40, .y = 12, .color = 0xCFB69E},
                                     {.x = 40, .y = 23, .color = 0xD7BFA8},
                                     {.x = 40, .y = 22, .color = 0xE6D6C7},
                                     {.x = 40, .y = 21, .color = 0xE1CDBA},
                                     {.x = 40, .y = 20, .color = 0xDAC4AF},
                                     {.x = 40, .y = 19, .color = 0xD1B8A0},
                                     {.x = 40, .y = 24, .color = 0x8C745D},
                                     {.x = 0, .y = 12, .color = 0x756352},
                                     {.x = 1, .y = 12, .color = 0xC6AB91},
                                     {.x = 2, .y = 12, .color = 0xD8C2AD},
                                     {.x = 3, .y = 12, .color = 0xD1B8A0},
                                     {.x = 78, .y = 12, .color = 0xD7BFA8},
                                     {.x = 77, .y = 12, .color = 0xE6D6C7},
                                     {.x = 76, .y = 12, .color = 0xE1CDBA},
                                     {.x = 75, .y = 12, .color = 0xDAC4AF},
                                     {.x = 74, .y = 12, .color = 0xD1B8A0},
                                     {.x = 79, .y = 12, .color = 0x8C745D},
                                     {.x = 3, .y = 3, .color = 0xF7F3F0},
                                     {.x = 4, .y = 4, .color = 0xF7F3F0},
                                     {.x = 5, .y = 4, .color = 0xE5D4C4},
                                     {.x = 0, .y = 0, .color = 0xEEEEE0},
                                     {.x = 79, .y = 24, .color = 0xEEEEE0}};

// The name of a color: '#' for black, 'W' for white, 'l' and 'k' for the line
// of sand above and below, 'L' and 'K' for that of rose, 'p' for windows, 'S'
// for the shade of a relief, 'r' and 'i' for the rim of tab pages and the light
// inside it, 'm' for the moss in a lane, 'b' for any other rose, 'g' for any
// other color.
char name_of(const Rgba8& there) {
  struct Name {
    Rgba8 color{};
    char name = ' ';
  };
  for (const Name& check :
       {Name{.color = black, .name = '#'}, Name{.color = white, .name = 'W'},
        Name{.color = sand_line, .name = 'l'},
        Name{.color = sand_last, .name = 'k'},
        Name{.color = rose_line, .name = 'L'},
        Name{.color = rose_last, .name = 'K'},
        Name{.color = paper, .name = 'p'}, Name{.color = shade, .name = 'S'},
        Name{.color = rim, .name = 'r'},
        Name{.color = rim_light, .name = 'i'}}) {
    if (is_near(there, check.color, 1)) {
      return check.name;
    }
  }
  constexpr int least_red = 12;
  constexpr int least_green = 40;
  if (there.r - there.g > least_red) {
    return 'b';
  }
  return there.g - there.b > least_green ? 'm' : 'g';
}

// The pixels of \a area by the names of their colors, a row a line.
std::string picture(const test::Image& image, const gfx::Rect& area) {
  std::string rows;
  for (auto y = static_cast<std::int32_t>(area.y0);
       y < static_cast<std::int32_t>(area.y1); y++) {
    for (auto x = static_cast<std::int32_t>(area.x0);
         x < static_cast<std::int32_t>(area.x1); x++) {
      rows += name_of(image.at(x, y));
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

TEST(GrandCanyonLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_grand_canyon_look() twice in one registry, and
  //   find() for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "grand-canyon", the name
  //   "Grand Canyon" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(
      grandcanyonlook::register_grand_canyon_look(registry).has_value());
  const auto again = grandcanyonlook::register_grand_canyon_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found = registry.find(grandcanyonlook::grand_canyon_look_id,
                                   gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "grand-canyon");
  EXPECT_EQ(info.display_name, "Grand Canyon");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(GrandCanyonLookTest, HasItsMeasuredColors) {
  // What is tested: grand_canyon_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors in the light variant; in both, text
  //   can be read on what it stands on; the look supplies the same.
  // Why it matters: the colors are most of what one knows a look by.
  using enum ColorRole;
  const look::Palette light = grandcanyonlook::grand_canyon_palette(false);
  struct Role {
    ColorRole role = ColorRole::panel_background;
    Rgba8 expected{};
  };
  for (const Role& check :
       {Role{.role = panel_background, .expected = paper},
        Role{.role = menu_background, .expected = paper},
        Role{.role = menu_item_text, .expected = black},
        Role{.role = panel_text, .expected = black},
        Role{.role = list_background, .expected = white},
        Role{.role = document_background, .expected = white},
        Role{.role = list_selected_background, .expected = dust},
        Role{.role = list_selected_item_text, .expected = black},
        Role{.role = menu_selected_item_text, .expected = black},
        Role{.role = menu_selected_border, .expected = rose_line},
        Role{.role = window_text, .expected = black},
        Role{.role = window_inactive_text, .expected = rgb(0x6C6156)},
        Role{.role = window_border, .expected = rgb(0xAD9B8A)},
        Role{.role = window_inactive_border, .expected = rgb(0xAD9B8A)},
        Role{.role = control_border, .expected = sand_line},
        Role{.role = status_bar, .expected = dust},
        Role{.role = tool_tip_background, .expected = paper},
        Role{.role = tool_tip_text, .expected = black}}) {
    EXPECT_TRUE(is_near(pixel(light.get(check.role)), check.expected))
        << static_cast<int>(check.role);
  }
  struct Pair {
    ColorRole text;
    ColorRole below;
  };
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const look::Palette palette = grandcanyonlook::grand_canyon_palette(dark);
    for (const Pair& pair :
         {Pair{.text = panel_text, .below = panel_background},
          Pair{.text = document_text, .below = document_background},
          Pair{.text = menu_item_text, .below = menu_background},
          Pair{.text = control_text, .below = control_background},
          Pair{.text = menu_selected_item_text,
               .below = menu_selected_background},
          Pair{.text = list_item_text, .below = list_background},
          Pair{.text = list_selected_item_text,
               .below = list_selected_background},
          Pair{.text = tool_tip_text, .below = tool_tip_background}}) {
      EXPECT_GT(std::fabs(seen(palette.get(pair.text)) -
                          seen(palette.get(pair.below))),
                0.3F)
          << static_cast<int>(pair.text) << " on "
          << static_cast<int>(pair.below);
    }
    const auto supplied =
        grandcanyonlook::create_grand_canyon_look()->colors(dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(GrandCanyonLookTest, FollowsTheAccent) {
  // What is tested: grand_canyon_palette() with a green, a yellow, a dark red
  // and
  //   an invalid accent, and a button under the mouse and one that is on in
  //   each.
  // Success criteria: chosen rows have the accent, whose text is black on
  //   yellow; the rose surfaces get its tone but stay as bright as the
  //   original's; windows and buttons at rest keep their sand; the invalid
  //   color (a NaN) gives the original's rose.
  // Why it matters: labels on these surfaces are black; a surface as dark as
  //   the accent would swallow them, and a NaN would draw nothing.
  const look::Palette original = grandcanyonlook::grand_canyon_palette(false);
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(grandcanyonlook::grand_canyon_palette(false, broken)
                .get(ColorRole::status_bar),
            color(0xD8C2AD));
  const auto drawn_in = [](const look::Palette& palette,
                           ControlStateFlags flags) {
    const gfx::Rect area{0, 0, 80, 25};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text::TextSystem::get_default(),
                              .scale = 1};
    gfx::Rect rect = area;
    grandcanyonlook::create_grand_canyon_look()->draw_button_frame(
        context, rect, {}, {}, flags);
    gfx::SkiaBackend backend;
    auto image = test::render_to_image(backend, *canvas.finish());
    return image.has_value() ? *std::move(image) : test::Image{};
  };
  const auto bright = [](const Rgba8& there) {
    return (0.3F * static_cast<float>(there.r)) +
           (0.59F * static_cast<float>(there.g)) +
           (0.11F * static_cast<float>(there.b));
  };
  struct Case {
    std::uint32_t accent = 0;
    Rgba8 text{};
  };
  for (const Case& check : {Case{.accent = 0x4E9A06, .text = white},
                            Case{.accent = 0xFFE000, .text = black},
                            Case{.accent = 0x600000, .text = white}}) {
    SCOPED_TRACE(check.accent);
    const look::Palette palette =
        grandcanyonlook::grand_canyon_palette(false, color(check.accent));
    EXPECT_EQ(palette.get(ColorRole::status_bar), color(check.accent));
    EXPECT_EQ(palette.get(ColorRole::list_selected_background),
              color(check.accent));
    EXPECT_TRUE(is_near(pixel(palette.get(ColorRole::list_selected_item_text)),
                        check.text));
    EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xEEEEE0));
    EXPECT_EQ(drawn_in(palette, {}).at(40, 12),
              drawn_in(original, {}).at(40, 12));
    for (const ControlState state :
         {ControlState::hover, ControlState::activated}) {
      const Rgba8 there = drawn_in(palette, state).at(40, 12);
      const Rgba8 there_rose = drawn_in(original, state).at(40, 12);
      EXPECT_NEAR(bright(there), bright(there_rose), 2);
      EXPECT_FALSE(is_near(there, there_rose));
      EXPECT_GT(there.r + there.g, 2 * there.b);
    }
  }
}

TEST(GrandCanyonLookTest, ButtonsAreShells) {
  // What is tested: a button of 80 x 25 in every state against pixels of the
  //   original from all its rims, and the line of the default one.
  // Success criteria: the measured colors: sand at rest, rose under the mouse,
  //   while pressed and when on, with round corners and a spot of light in the
  //   first of them; a disabled one is nothing but an outline; the line of the
  //   default button is two pixels wide.
  // Why it matters: these surfaces are what the whole look is made of.
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    const std::vector<Place>* places = nullptr;
  };
  const ControlStateFlags on = ControlState::activated;
  for (const Case& check :
       {Case{.name = "rest", .flags = {}, .places = &sand_places},
        Case{.name = "hover",
             .flags = ControlState::hover,
             .places = &rose_places},
        Case{.name = "pressed",
             .flags = ControlState::clicked,
             .places = &rose_places},
        Case{.name = "on", .flags = on, .places = &rose_places},
        Case{.name = "on, hover",
             .flags = on | ControlState::hover,
             .places = &rose_places}}) {
    SCOPED_TRACE(check.name);
    EXPECT_TRUE(has_places(button(check.flags), *check.places));
  }
  const test::Image standard = button(ControlState::default_button);
  EXPECT_EQ(picture(standard, {40, 0, 41, 3}), "l\nl\ng\n");
  EXPECT_EQ(picture(standard, {0, 12, 3, 13}), "llg\n");
  const test::Image disabled = button(ControlState::disabled);
  EXPECT_EQ(picture(disabled, {40, 0, 41, 3}), "r\np\np\n");
  EXPECT_EQ(picture(disabled, {40, 22, 41, 25}), "p\ni\nr\n");
  EXPECT_EQ(picture(disabled, {0, 0, 1, 1}), "p\n");
  const test::Image still_on = button(on | ControlState::disabled);
  EXPECT_EQ(picture(still_on, {40, 0, 41, 1}), "r\n");
  EXPECT_FALSE(is_near(still_on.at(40, 12), disabled.at(40, 12), 8));
}

TEST(GrandCanyonLookTest, IsDarkInDarkWindows) {
  // What is tested: a button at rest, under the mouse and on in dark windows.
  // Success criteria: each is darker than half of white; those of rose are
  //   lighter than the one at rest.
  // Why it matters: the original's images stay light in dark windows, where
  //   nobody could read the light text on them.
  const auto middle = [](ControlStateFlags flags) {
    return int{button(flags, true).at(40, 12).r};
  };
  EXPECT_LT(middle({}), middle(ControlState::activated) - 5);
  EXPECT_LT(middle({}), middle(ControlState::hover) - 5);
  EXPECT_LT(middle(ControlState::hover), 0x80);
}

TEST(GrandCanyonLookTest, DotsTheFocus) {
  // What is tested: the upper left corner of a button with the focus, at rest,
  //   disabled and in dark windows.
  // Success criteria: as measured, a line of black dots three pixels inside, in
  //   dark windows of light ones; none when disabled.
  // Why it matters: whoever works with the keyboard sees only by it which
  //   button the space bar presses.
  const ControlStateFlags focused = ControlState::focused;
  EXPECT_EQ(pattern(button(focused), {2, 2, 8, 7}, black),
            "......\n"
            ".#.#.#\n"
            "......\n"
            ".#....\n"
            "......\n");
  EXPECT_EQ(count(pattern(button(focused | ControlState::disabled),
                          {0, 0, 80, 25}, black)),
            0);
  EXPECT_TRUE(is_near(button(focused, true).at(3, 3), rgb(0xE8E6DC)));
}

TEST(GrandCanyonLookTest, FlatButtonsRiseUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, pressed
  //   and on.
  // Success criteria: nothing in the first two cases; else a button.
  // Why it matters: tool bars are made of them; the mouse is what shows that
  //   they are buttons.
  const ControlStateFlags flat = ControlState::flat;
  EXPECT_TRUE(is_near(button(flat).at(40, 0), paper));
  EXPECT_TRUE(is_near(button(flat | ControlState::disabled).at(40, 0), paper));
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked, ControlState::activated}) {
    const test::Image image = button(flat | state);
    EXPECT_TRUE(is_near(image.at(40, 0), rose_line));
    EXPECT_EQ(image.at(40, 12), button(state).at(40, 12));
  }
}

TEST(GrandCanyonLookTest, WritesLabelsInTheColorOfTheState) {
  // What is tested: the color a label is written in, the application's color
  //   being the text's: at rest, under the mouse, on, pressed and disabled; and
  //   one without a color of the application, as that of a check box, in the
  //   same states.
  // Success criteria: as measured, black in every state, also on what is on;
  //   when disabled gray over a white copy a pixel below and to the right; it
  //   does not move while the button is pressed.
  // Why it matters: the original writes black on its rose as on its sand.
  const OneGlyphText text;
  struct Written {
    Rgba8 color{};
    gfx::Point origin{};
  };
  const auto label = [&text](ControlStateFlags flags, bool is_button = true) {
    const look::Palette palette = grandcanyonlook::grand_canyon_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color given = palette.get(ColorRole::control_text);
    grandcanyonlook::create_grand_canyon_look()->draw_label(
        context, "Look", area, palette.get(ColorRole::control_background),
        flags | ControlState::is_control,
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
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover),
        ControlStateFlags(ControlState::activated),
        ControlStateFlags(ControlState::clicked),
        ControlStateFlags(ControlState::disabled),
        ControlStateFlags(ControlState::activated) | ControlState::disabled,
        ControlStateFlags(ControlState::flat),
        ControlStateFlags(ControlState::flat) | ControlState::disabled}) {
    for (const bool is_button : {false, true}) {
      const std::vector<Written> rest = label({}, is_button);
      const std::vector<Written> now = label(flags, is_button);
      const bool disabled = flags.has(ControlState::disabled);
      ASSERT_EQ(rest.size(), 1U);
      ASSERT_EQ(now.size(), disabled ? 2U : 1U);
      EXPECT_TRUE(is_near(now.back().color, disabled ? gray : black));
      EXPECT_EQ(now.back().origin, rest.front().origin);
      if (disabled) {
        EXPECT_TRUE(is_near(now.front().color, white));
        EXPECT_EQ(now.front().origin.x, rest.front().origin.x + 1);
        EXPECT_EQ(now.front().origin.y, rest.front().origin.y + 1);
      }
    }
  }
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

// A check box and the check box that is on, a disk of 13 x 13
const std::vector<Place> sand_disk{{.x = 6, .y = 0, .color = 0xB0AB8F},
                                   {.x = 6, .y = 1, .color = 0xDCD7BB},
                                   {.x = 6, .y = 2, .color = 0xE7E3CC},
                                   {.x = 6, .y = 3, .color = 0xE3DEC4},
                                   {.x = 6, .y = 5, .color = 0xE1DCC2},
                                   {.x = 6, .y = 9, .color = 0xECE9D5},
                                   {.x = 6, .y = 10, .color = 0xEFECDC},
                                   {.x = 6, .y = 11, .color = 0xE6E2C9},
                                   {.x = 6, .y = 12, .color = 0xBAB598},
                                   {.x = 0, .y = 6, .color = 0xB0AB8F},
                                   {.x = 1, .y = 6, .color = 0xDCD7BB},
                                   {.x = 12, .y = 6, .color = 0xBAB598},
                                   {.x = 11, .y = 6, .color = 0xE6E2C9},
                                   {.x = 3, .y = 3, .color = 0xFAF9F5},
                                   {.x = 4, .y = 4, .color = 0xFAF9F5},
                                   {.x = 5, .y = 4, .color = 0xEFECDA},
                                   {.x = 0, .y = 0, .color = 0xEEEEE0},
                                   {.x = 12, .y = 12, .color = 0xEEEEE0}};
const std::vector<Place> rose_disk{
    {.x = 6, .y = 0, .color = 0x756352},  {.x = 6, .y = 1, .color = 0xC6AB91},
    {.x = 6, .y = 2, .color = 0xD8C2AD},  {.x = 6, .y = 10, .color = 0xE6D6C7},
    {.x = 6, .y = 11, .color = 0xD7BFA8}, {.x = 6, .y = 12, .color = 0x8C745D},
    {.x = 0, .y = 6, .color = 0x756352},  {.x = 1, .y = 6, .color = 0xC6AB91},
    {.x = 12, .y = 6, .color = 0x8C745D}, {.x = 11, .y = 6, .color = 0xD7BFA8},
    {.x = 3, .y = 3, .color = 0xF7F3F0},  {.x = 4, .y = 4, .color = 0xF7F3F0},
    {.x = 5, .y = 3, .color = 0xE5D4C4},  {.x = 0, .y = 0, .color = 0xEEEEE0},
    {.x = 12, .y = 12, .color = 0xEEEEE0}};

TEST(GrandCanyonLookTest, MarksWhatIsChecked) {
  // What is tested: a check box and a radio button of 13 x 13 off, on, under
  //   the mouse, pressed and disabled, and a check box in between; and in dark
  //   windows.
  // Success criteria: against pixels of the original: both are disks, of sand
  //   when off and of rose with a black tick or star when on; the mouse changes
  //   nothing, nor does disabling; in between there is a bar.
  // Why it matters: the mark is all that is on.
  const ControlStateFlags on = ControlState::activated;
  EXPECT_TRUE(has_places(mark(false, {}), sand_disk));
  EXPECT_TRUE(has_places(mark(true, {}), sand_disk));
  EXPECT_TRUE(has_places(mark(false, on), rose_disk));
  EXPECT_EQ(pattern(mark(false, on), {3, 3, 9, 10}, black),
            "....##\n"
            "....##\n"
            "...##.\n"
            "##.##.\n"
            "####..\n"
            ".###..\n"
            "..#...\n");
  EXPECT_EQ(pattern(mark(true, on), {2, 2, 11, 11}, black),
            "....#....\n"
            "....#....\n"
            "....#....\n"
            "...###...\n"
            "#########\n"
            "...###...\n"
            "....#....\n"
            "....#....\n"
            "....#....\n");
  EXPECT_EQ(pattern(mark(false, ControlState::partially_activated),
                    {2, 4, 10, 8}, black),
            "........\n"
            ".######.\n"
            ".######.\n"
            "........\n");
  for (const bool radio : {false, true}) {
    SCOPED_TRACE(radio);
    for (const ControlStateFlags state : {ControlStateFlags{}, on}) {
      const test::Image rest = mark(radio, state);
      for (const ControlState other :
           {ControlState::hover, ControlState::clicked,
            ControlState::disabled}) {
        const test::Image changed = mark(radio, state | other);
        for (std::int32_t i = 0; i < 13 * 13; i++) {
          EXPECT_EQ(changed.at(i % 13, i / 13), rest.at(i % 13, i / 13));
        }
      }
    }
    EXPECT_LT(mark(radio, {}, true).at(6, 6).g, 0x60);
    EXPECT_GT(mark(radio, on, true).at(6, 7).g, 0xD0);
  }
}

TEST(GrandCanyonLookTest, MarksTheFocusOfCheckBoxes) {
  // What is tested: a check box and a radio button with the focus, on and off,
  //   in both variants, against one without it.
  // Success criteria: more than five pixels of its room differ clearly.
  // Why it matters: NewGUI draws the label without the look; without a line in
  //   the sign one would not find the focus.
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

TEST(GrandCanyonLookTest, DrawsTheIconOfAToolButton) {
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

TEST(GrandCanyonLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 36 x 16, off, on, with the focus and on but
  //   disabled.
  // Success criteria: a handle of sand, off at the left end of a lane, on at
  //   the right end of a rose surface; only outlines when disabled; dots for
  //   the focus.
  // Why it matters: NewGUI has this control and GNOME 2 has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(36, 16,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const ControlStateFlags on = ControlState::activated;
  const test::Image off = toggle({});
  EXPECT_EQ(picture(off, {1, 8, 2, 9}), "l\n");
  EXPECT_EQ(picture(off, {14, 8, 15, 9}), "k\n");
  EXPECT_EQ(picture(off, {18, 0, 19, 1}), "m\n");
  const test::Image is_set = toggle(on);
  EXPECT_EQ(picture(is_set, {0, 8, 1, 9}), "L\n");
  EXPECT_EQ(picture(is_set, {10, 8, 11, 9}), "b\n");
  EXPECT_EQ(picture(is_set, {21, 8, 22, 9}), "l\n");
  EXPECT_EQ(picture(is_set, {34, 8, 36, 9}), "kK\n");
  const test::Image disabled = toggle(on | ControlState::disabled);
  EXPECT_EQ(picture(disabled, {0, 8, 1, 9}), "r\n");
  EXPECT_EQ(picture(disabled, {21, 8, 22, 9}), "r\n");
  EXPECT_EQ(count(pattern(disabled, {0, 0, 36, 16}, rose_line)), 0);
  EXPECT_GT(
      count(pattern(toggle(ControlState::focused), {0, 0, 36, 16}, black)), 10);
}

TEST(GrandCanyonLookTest, FillsProgressBars) {
  // What is tested: a progress bar of 140 x 20 filled up to 56 in the palette's
  //   color and in a color of the application, one that has not begun and one
  //   that is done.
  // Success criteria: as measured, a handle of sand two pixels inside a lane
  //   that ends at the place given; the lane's shadow at its beginning and
  //   light at its end; the application's color tints the surface.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position, std::uint32_t bar) {
    return drawn(140, 20,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(bar),
                                        position);
                 });
  };
  const test::Image image = progress(56, 0xD8C2AD);
  EXPECT_EQ(picture(image, {52, 10, 60, 11}), "gggkpppp\n");
  EXPECT_EQ(picture(image, {30, 0, 31, 4}), "m\nm\nl\ng\n");
  EXPECT_EQ(picture(image, {70, 0, 71, 1}), "m\n");
  EXPECT_EQ(picture(progress(140, 0xD8C2AD), {136, 10, 138, 11}), "gk\n");
  EXPECT_EQ(picture(progress(0, 0xD8C2AD), {60, 8, 63, 9}), "ppp\n");
  const Rgba8 light = image.at(130, 17);
  EXPECT_GT(light.g, light.b + 14);
  const Rgba8 other = progress(140, 0x4E9A06).at(70, 10);
  EXPECT_GT(other.g, other.r + 10);
  EXPECT_GT(other.g, other.b + 10);
}

TEST(GrandCanyonLookTest, DrawsSliders) {
  // What is tested: a slider's bar that NewGUI makes 7 thick in a view of
  //   100 x 30, with one color and with two at 40 percent, in both directions;
  //   the size of the thumb, and the thumb against pixels of the original,
  //   under the mouse, with the focus and disabled.
  // Success criteria: as measured, a lane of 16 without a line whatever NewGUI
  //   gives, with a shadow at its beginning and a light at its end, and in it a
  //   thumb of 31 x 14 at a font of 12, of sand and under the mouse of rose;
  //   the lane is filled up to the thumb if the application gives a second
  //   color, from below when upright; disabled, there is no lane and of the
  //   thumb only the outline.
  // Why it matters: the thumb is what one takes.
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
  EXPECT_EQ(picture(one, {50, 6, 51, 8}), "p\nm\n");
  EXPECT_EQ(picture(one, {50, 14, 51, 16}), "p\np\n");
  EXPECT_TRUE(is_near(one.at(30, 7), rgb(0xD1D49B), 3));
  EXPECT_TRUE(is_near(one.at(95, 9), paper, 12));
  EXPECT_GT(one.at(90, 21).g, one.at(90, 21).b + 14);
  EXPECT_TRUE(is_near(one.at(30, 21), paper, 4));
  const auto is_green = [](const Rgba8& there) {
    return there.g > 0xF0 && there.r < 0x10 && there.b < 0x10;
  };
  EXPECT_TRUE(is_green(slider(across, true).at(20, 15)));
  EXPECT_FALSE(is_green(slider(across, true).at(60, 15)));
  EXPECT_TRUE(is_green(slider(upright, true).at(15, 62)));
  EXPECT_FALSE(is_green(slider(upright, true).at(15, 40)));

  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto look = grandcanyonlook::create_grand_canyon_look();
  const gfx::Size size{std::round(31 * factor), std::round(14 * factor)};
  EXPECT_EQ(look->slider_thumb_size(system, across), size);
  EXPECT_EQ(look->slider_thumb_size(system, upright),
            (gfx::Size{size.h, size.w}));
  const auto thumb = [&](ControlStateFlags flags) {
    return drawn(31, 14,
                 [=](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                   given.draw_slider_thumb(context, rect, {}, flags, across);
                 });
  };
  const test::Image rest = thumb({});
  EXPECT_EQ(picture(rest, {15, 0, 16, 2}), "l\ng\n");
  EXPECT_TRUE(is_near(rest.at(15, 6), rgb(0xE1DCC2)));
  EXPECT_TRUE(is_near(rest.at(3, 3), rgb(0xFAF9F5)));
  EXPECT_EQ(picture(rest, {0, 0, 1, 1}), "p\n");
  EXPECT_EQ(picture(thumb(ControlState::hover), {15, 0, 16, 2}), "L\nb\n");
  EXPECT_EQ(picture(thumb(ControlState::disabled), {15, 0, 16, 14}),
            "r\np\np\np\np\np\np\np\np\np\np\np\ni\nr\n");
  const test::Image no_lane =
      drawn(100, 30,
            [](const look::ControlLook& given, look::DrawContext& context,
               gfx::Rect& /*rect*/) {
              given.draw_slider_bar(context, {0, 12, 100, 19}, {},
                                    given.slider_bar_color(context.palette, {}),
                                    ControlState::disabled,
                                    layout::Orientation::horizontal);
            });
  EXPECT_EQ(picture(no_lane, {50, 6, 51, 9}), "p\np\np\n");
  EXPECT_TRUE(is_near(thumb(ControlState::focused).at(3, 3), black));
}

TEST(GrandCanyonLookTest, TabsStandInARow) {
  // What is tested: a tab of 60 x 24 above its page and of 40 x 40 at the other
  //   sides, chosen, with the focus and not chosen, in the bar the look draws.
  // Success criteria: as measured, the chosen tab is rose and stands two pixels
  //   over the others, which are of sand and get rose under the mouse; all get
  //   lost in the color of windows toward their page and have round corners
  //   away from it; the line of the page goes on beside them.
  // Why it matters: the chosen tab says which page one sees.
  const auto tab = [](look::Border side, bool selected,
                      ControlStateFlags flags = {}) {
    const bool level =
        side == look::Border::top || side == look::Border::bottom;
    return drawn(
        level ? 80 : 40, level ? 24 : 60,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          gfx::Rect bar = rect;
          look.draw_tab_frame(context, bar, {}, {}, look::all_borders,
                              BorderStyle::fancy, side);
          rect = level ? gfx::Rect{0, 0, 60, 24} : gfx::Rect{0, 0, 40, 40};
          if (selected) {
            look.draw_active_tab(context, rect, {}, flags, look::all_borders,
                                 side, 0, 0, 0, 1);
          } else {
            look.draw_inactive_tab(context, rect, {}, flags, look::all_borders,
                                   side, 1, 0, 0, 1);
          }
        });
  };
  const auto above = look::Border::top;
  const test::Image chosen = tab(above, true);
  const test::Image other = tab(above, false);
  EXPECT_EQ(picture(chosen, {30, 0, 31, 2}), "L\nb\n");
  EXPECT_EQ(picture(other, {30, 0, 31, 4}), "p\np\nl\ng\n");
  EXPECT_EQ(picture(tab(above, false, ControlState::hover), {30, 0, 31, 4}),
            "p\np\nL\nb\n");
  EXPECT_TRUE(is_near(chosen.at(30, 8), rgb(0xCFB69E), 3));
  EXPECT_TRUE(is_near(other.at(30, 11), rgb(0xE1DCC2), 3));
  EXPECT_TRUE(is_near(chosen.at(30, 23), paper, 2));
  EXPECT_TRUE(is_near(other.at(30, 23), paper, 2));
  EXPECT_EQ(picture(chosen, {0, 0, 1, 1}), "p\n");
  EXPECT_TRUE(is_near(tab(above, true, ControlState::focused).at(3, 3), black));
  EXPECT_EQ(picture(other, {70, 21, 71, 24}), "p\np\nr\n");
  const auto below = look::Border::bottom;
  EXPECT_EQ(picture(tab(below, false), {70, 0, 71, 2}), "r\np\n");
  EXPECT_EQ(picture(tab(below, false), {30, 20, 31, 24}), "g\nk\np\np\n");
  EXPECT_EQ(picture(tab(below, true), {30, 22, 31, 24}), "b\nK\n");
  const auto left = look::Border::left;
  EXPECT_EQ(picture(tab(left, false), {38, 50, 40, 51}), "pr\n");
  EXPECT_EQ(picture(tab(left, false), {0, 20, 4, 21}), "pplg\n");
  EXPECT_EQ(picture(tab(left, true), {0, 20, 2, 21}), "Lb\n");
  const auto right = look::Border::right;
  EXPECT_EQ(picture(tab(right, false), {0, 50, 2, 51}), "rp\n");
  EXPECT_EQ(picture(tab(right, true), {38, 20, 40, 21}), "bK\n");
}

TEST(GrandCanyonLookTest, FramesThePageOfTabs) {
  // What is tested: the page of a tab view, 250 x 40, whose upper side is the
  //   bar's.
  // Success criteria: as measured, a line with round lower corners and a light
  //   line inside it at the right and below; none above.
  // Why it matters: a second line below the bar would cut the chosen tab from
  //   its page.
  gfx::Rect inside{};
  const test::Image page =
      drawn(250, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_tab_content_frame(
                  context, rect, {},
                  look::all_borders & ~look::BorderFlags(look::Border::top));
              inside = rect;
            });
  EXPECT_EQ(picture(page, {246, 20, 250, 21}), "ppir\n");
  EXPECT_EQ(picture(page, {100, 36, 101, 40}), "p\np\ni\nr\n");
  EXPECT_EQ(picture(page, {0, 1, 4, 3}), "rppp\nrppp\n");
  EXPECT_EQ(picture(page, {249, 39, 250, 40}), "p\n");
  EXPECT_EQ(inside, (gfx::Rect{3, 0, 247, 37}));
}

TEST(GrandCanyonLookTest, DrawsTheScrollBar) {
  // What is tested: a scroll bar of 100 x 16 and one of 16 x 100 at rest and
  //   with nothing to scroll, with its buttons at rest, pressed and disabled.
  // Success criteria: as measured, a lane without a line, in it round buttons
  //   of sand with black arrows and a handle of sand; what the mouse is over is
  //   rose; with nothing to scroll the handle takes all the room between the
  //   buttons.
  // Why it matters: the handle shows which part of the document one sees.
  const auto bar = [](layout::Orientation orientation, ControlStateFlags flags,
                      bool pressed_button = false) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 16 : 100, upright ? 100 : 16,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          // NewGUI keeps a pixel for the bar's line on every side
          look.draw_scroll_bar_button(
              context, {1, 1, 15, 15}, {}, {}, flags,
              upright ? look::ArrowDirection::up : look::ArrowDirection::left,
              orientation, pressed_button);
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 30, 15, 60} : gfx::Rect{30, 1, 60, 15};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const auto upright = layout::Orientation::vertical;
  const auto across = layout::Orientation::horizontal;
  const test::Image tall = bar(upright, {});
  EXPECT_TRUE(is_near(tall.at(0, 22), rgb(0xD1D49B), 4));
  EXPECT_EQ(picture(tall, {8, 75, 9, 76}), "p\n");
  EXPECT_EQ(picture(tall, {1, 45, 15, 46}), "lggggggggggggk\n");
  EXPECT_EQ(picture(tall, {7, 1, 8, 2}), "l\n");
  EXPECT_TRUE(is_near(tall.at(4, 33), rgb(0xFAF9F5)));
  EXPECT_TRUE(is_near(tall.at(8, 45), rgb(0xE1DCC2)));
  EXPECT_EQ(count(pattern(tall, {3, 3, 13, 13}, black)), 17);
  const test::Image level = bar(across, {});
  EXPECT_EQ(count(pattern(level, {3, 3, 13, 13}, black)), 17);
  EXPECT_EQ(picture(level, {45, 1, 46, 3}), "l\ng\n");
  const test::Image over = bar(upright, ControlState::hover);
  EXPECT_EQ(picture(over, {7, 1, 8, 2}), "L\n");
  EXPECT_EQ(picture(over, {1, 45, 3, 46}), "Lb\n");
  EXPECT_EQ(picture(bar(upright, {}, true), {7, 1, 8, 2}), "L\n");
  for (const auto orientation : {across, upright}) {
    const test::Image still = bar(orientation, ControlState::disabled);
    const bool stands = orientation == upright;
    for (const float at : {20.0F, 75.0F}) {
      EXPECT_EQ(picture(still, stands ? gfx::Rect{1, at, 3, at + 1}
                                      : gfx::Rect{at, 1, at + 1, 3}),
                stands ? "lg\n" : "l\ng\n");
    }
  }
  EXPECT_TRUE(
      grandcanyonlook::create_grand_canyon_look()->has_scroll_bar_arrows());
}

TEST(GrandCanyonLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 25 with an open title; the marks of an
  //   item at rest, chosen and disabled, and the arrow of a submenu; the room
  //   for a shadow; the color of an open title's text; the margins of an item.
  // Success criteria: as measured, both have the plain color of windows in a
  //   relief; the open title and the chosen item are rose surfaces with black
  //   text; an item that is on has the check box of the look with a tick in the
  //   color of the label; no shadow.
  // Why it matters: the selected item is what a click chooses.
  const test::Image bar =
      drawn(60, 25,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_menu_bar_background(context, rect, {}, {});
              gfx::Rect title{3, 1, 37, 22};
              look.draw_menu_bar_item_background(context, title, {},
                                                 ControlState::activated);
            });
  EXPECT_EQ(picture(bar, {1, 12, 6, 13}), "ppLbb\n");
  EXPECT_EQ(picture(bar, {50, 0, 51, 1}), "W\n");
  EXPECT_EQ(picture(bar, {50, 5, 51, 6}), "p\n");
  EXPECT_EQ(picture(bar, {50, 22, 51, 25}), "p\nS\n#\n");

  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const test::Image menu = drawn(
      106, 96,
      [=](const look::ControlLook& look, look::DrawContext& context,
          gfx::Rect& rect) {
        const gfx::Color text = context.palette.get(ColorRole::menu_item_text);
        look.draw_menu_background(context, rect, {}, {});
        gfx::Rect item{1, 32, 105, 53};
        look.draw_menu_item_background(context, item, {},
                                       ControlState::activated);
        look.draw_menu_item_mark(context, {0, 8, 22, 24}, text, {});
        look.draw_menu_item_mark(context, {0, 56, 22, 72}, text,
                                 ControlState::disabled);
        gfx::Rect arrow{90, 8, 100, 24};
        look.draw_arrow_shape(context, arrow, text, look::ArrowDirection::right,
                              {}, menu_tint);
      });
  EXPECT_EQ(picture(menu, {0, 28, 2, 29}), "Wp\n");
  EXPECT_EQ(picture(menu, {104, 28, 106, 29}), "pS\n");
  EXPECT_EQ(picture(menu, {50, 5, 51, 6}), "p\n");
  EXPECT_EQ(picture(menu, {50, 32, 51, 34}), "L\nb\n");
  EXPECT_TRUE(is_near(menu.at(53, 42), rgb(0xCFB69E)));
  EXPECT_TRUE(is_near(menu.at(53, 52), rgb(0x8C745D)));
  const std::string tick =
      "....##\n"
      "....##\n"
      "...##.\n"
      "##.##.\n"
      "####..\n"
      ".###..\n"
      "..#...\n";
  EXPECT_TRUE(is_near(menu.at(7, 15), rose_line, 3));
  EXPECT_EQ(picture(menu, {7, 63, 8, 64}), "r\n");
  EXPECT_EQ(pattern(menu, {10, 12, 16, 19}, black), tick);
  EXPECT_EQ(pattern(menu, {10, 60, 16, 67}, gray), tick);
  EXPECT_EQ(count(pattern(menu, {90, 8, 100, 24}, black)), 17);
  const auto look = grandcanyonlook::create_grand_canyon_look();
  for (const bool dark : {false, true}) {
    EXPECT_EQ(look->menu_bar_item_text_color(
                  grandcanyonlook::grand_canyon_palette(dark)),
              color(dark ? 0xE8E6DC : 0x000000));
  }
  EXPECT_EQ(look->menu_shadow_insets(), look::Insets{});
  const look::Insets margins =
      look->menu_item_margins(text::TextSystem::get_default());
  EXPECT_EQ(margins.top, 3);
  EXPECT_EQ(margins.bottom, 3);
}

// The arrows of a drop-down of 27 pixels, from the original.
const std::string double_arrow =
    "...#...\n"
    "...#...\n"
    "..###..\n"
    "..###..\n"
    ".#####.\n"
    ".#####.\n"
    ".......\n"
    ".......\n"
    ".#####.\n"
    ".#####.\n"
    "..###..\n"
    "..###..\n"
    "...#...\n"
    "...#...\n";

TEST(GrandCanyonLookTest, DropDownsHaveTwoArrows) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 27 at rest, under
  //   the mouse, pressed, with the focus and disabled; a button of the same
  //   size with a menu.
  // Success criteria: as measured, a button of sand with an arrow up and one
  //   down at its end, rose under the mouse and while pressed, whose surface
  //   goes on from the frame into the bar without a seam; disabled, only the
  //   outline and arrows that stay black.
  // Why it matters: the arrows tell it from a button.
  const auto field = [](ControlStateFlags flags) {
    return drawn(80, 27,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   look.draw_menu_field_frame(context, rect, base, base, flags);
                   // NewGUI puts its bar 2 inside, whatever the frame leaves
                   rect = {2, 2, 78, 25};
                   look.draw_menu_field_background(context, rect, base, true,
                                                   flags);
                 });
  };
  const float factor =
      text::TextSystem::get_default().font_size(text::FontRole::plain) / 12;
  if (factor != 1) {
    GTEST_SKIP() << "the pixels are those of a font of 12";
  }
  const gfx::Rect arrows{66, 6, 73, 20};
  EXPECT_EQ(pattern(field({}), arrows, black), double_arrow);
  EXPECT_EQ(pattern(field(ControlState::disabled), arrows, black),
            double_arrow);
  EXPECT_EQ(picture(field({}), {40, 0, 41, 2}), "l\ng\n");
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked}) {
    const test::Image image = field(state);
    EXPECT_EQ(picture(image, {40, 0, 41, 2}), "L\nb\n");
    EXPECT_TRUE(is_near(image.at(40, 2), rgb(0xD8C2AD)));
    EXPECT_TRUE(is_near(image.at(40, 3), rgb(0xD1B8A0)));
    EXPECT_EQ(pattern(image, arrows, black), double_arrow);
  }
  EXPECT_TRUE(is_near(field(ControlState::focused).at(3, 3), black));

  const test::Image with_menu =
      drawn(80, 27,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              const gfx::Color base{};
              look.draw_button_frame(context, rect, base, base, {});
              look.draw_button_with_pop_up_background(context, rect, base, {});
            });
  EXPECT_EQ(pattern(with_menu, arrows, black), double_arrow);
}

TEST(GrandCanyonLookTest, NarrowDropDownsKeepTheirArrows) {
  // What is tested: a button with a menu that is as narrow as the room for the
  //   arrows, 19 x 27.
  // Success criteria: both arrows in its middle.
  // Why it matters: without them it is an empty button, whose menu nobody
  //   finds.
  const float factor =
      text::TextSystem::get_default().font_size(text::FontRole::plain) / 12;
  if (factor != 1) {
    GTEST_SKIP() << "the pixels are those of a font of 12";
  }
  const test::Image narrow =
      drawn(19, 27,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              const gfx::Color base{};
              look.draw_button_frame(context, rect, base, base, {});
              look.draw_button_with_pop_up_background(context, rect, base, {});
            });
  EXPECT_EQ(pattern(narrow, {6, 6, 13, 20}, black), double_arrow);
}

TEST(GrandCanyonLookTest, ColorWellsHaveAnArrow) {
  // What is tested: the button of 24 x 24 that NewGUI draws beside a color
  //   (ColorWellStyle::expanded), at rest and while the picker is open.
  // Success criteria: the whole arrow in it, black on sand and on rose.
  // Why it matters: NewGUI puts the arrow where a label would be; with the
  //   room left beside labels nothing of it would be seen.
  const float factor =
      text::TextSystem::get_default().font_size(text::FontRole::plain) / 12;
  if (factor != 1) {
    GTEST_SKIP() << "the pixels are those of a font of 12";
  }
  const auto well = [](ControlStateFlags flags) {
    return drawn(72, 24,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_color_well(context, rect, {}, color(0xE88A1A),
                                        look::ColorWellStyle::expanded, flags);
                 });
  };
  const gfx::Rect button{52, 6, 68, 18};
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::activated)}) {
    EXPECT_EQ(count(pattern(well(flags), button, black)), 17);
  }
}

TEST(GrandCanyonLookTest, SpinnersHaveAButtonAboveTheOther) {
  // What is tested: whether the look has a stepper; both buttons at rest, under
  //   the mouse, held as NewGUI's spinner says it (activated) and disabled.
  // Success criteria: it has; as measured, flat buttons with a black plus and
  //   minus, in the dusty rose under the mouse and while held, when their
  //   relief is sunken; a gray sign when disabled; nothing shows of what NewGUI
  //   has drawn below.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  EXPECT_TRUE(grandcanyonlook::create_grand_canyon_look()->has_stepper());
  const auto button_of = [](ControlStateFlags flags,
                            look::ArrowDirection direction,
                            std::uint32_t below = 0xEEEEE0) {
    return drawn(12, 10,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   context.canvas.fill_rect(rect, {.color = color(below)});
                   look.draw_stepper_button(context, rect, {}, flags,
                                            direction);
                 });
  };
  const auto up = look::ArrowDirection::up;
  const auto down = look::ArrowDirection::down;
  const gfx::Rect sign{3, 2, 9, 8};
  const std::string plus =
      "..##..\n"
      "..##..\n"
      "######\n"
      "######\n"
      "..##..\n"
      "..##..\n";
  EXPECT_EQ(pattern(button_of({}, up), sign, black), plus);
  EXPECT_EQ(pattern(button_of({}, down), {3, 3, 9, 7}, black),
            "......\n######\n######\n......\n");
  const gfx::Rect column{2, 0, 3, 2};
  EXPECT_EQ(picture(button_of({}, up), column), "W\np\n");
  EXPECT_EQ(picture(button_of(ControlState::hover, up), column), "W\nb\n");
  const test::Image held = button_of(ControlState::activated, up);
  EXPECT_EQ(picture(held, column), "b\nb\n");
  EXPECT_TRUE(is_near(held.at(2, 0), rgb(0xA6876B)));
  EXPECT_TRUE(is_near(held.at(2, 1), dust));
  EXPECT_EQ(pattern(held, sign, black), plus);
  EXPECT_EQ(pattern(button_of(ControlState::disabled, up), sign, gray), plus);
  const test::Image filled = button_of({}, up, 0x606060);
  const test::Image plain = button_of({}, up);
  for (std::int32_t i = 0; i < 12 * 10; i++) {
    EXPECT_EQ(filled.at(i % 12, i / 12), plain.at(i % 12, i / 12));
  }
}

TEST(GrandCanyonLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 80 x 23 in its states and
  //   both variants, and the backgrounds the look names for its text and for
  //   selected text.
  // Success criteria: as measured, a sunken relief around white, which the
  //   focus does not change; disabled the color of windows; a red line when
  //   invalid;
  //   the background named is the one drawn; text can be read on the selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text.
  const auto look = grandcanyonlook::create_grand_canyon_look();
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    std::string first;
    std::string last;
    Rgba8 inside{};
  };
  const std::string first = "SSSS\nS###\nS#WW\nS#WW\n";
  const std::string last = "WWpW\nWWpW\npppW\nWWWW\n";
  const look::Palette light = grandcanyonlook::grand_canyon_palette(false);
  for (const Case& check : {Case{.name = "rest",
                                 .flags = {},
                                 .first = first,
                                 .last = last,
                                 .inside = white},
                            Case{.name = "hover",
                                 .flags = ControlState::hover,
                                 .first = first,
                                 .last = last,
                                 .inside = white},
                            Case{.name = "focus",
                                 .flags = ControlState::focused,
                                 .first = first,
                                 .last = last,
                                 .inside = white},
                            Case{.name = "disabled",
                                 .flags = ControlState::disabled,
                                 .first = "SSSS\nS###\nS#pp\nS#pp\n",
                                 .last = "pppW\npppW\npppW\nWWWW\n",
                                 .inside = paper}}) {
    SCOPED_TRACE(check.name);
    const test::Image image =
        drawn(80, 23,
              [&](const look::ControlLook& given, look::DrawContext& context,
                  gfx::Rect& rect) {
                given.draw_text_control_border(context, rect, {}, check.flags);
              });
    EXPECT_EQ(picture(image, {0, 0, 4, 4}), check.first);
    EXPECT_EQ(picture(image, {76, 19, 80, 23}), check.last);
    EXPECT_TRUE(is_near(image.at(40, 11), check.inside));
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
    EXPECT_GT(invalid.at(50, 2).r, invalid.at(50, 2).b + 80);
    const look::Palette palette = grandcanyonlook::grand_canyon_palette(dark);
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_GT(std::fabs(seen(*selection) -
                        seen(palette.get(ColorRole::document_text))),
              0.4F);
  }
}

TEST(GrandCanyonLookTest, FramesGroupsAndLists) {
  // What is tested: the frame of a group of 60 x 40 and its inside; that of a
  //   scroll view at rest and with the focus.
  // Success criteria: as measured, a groove around a group, a dark line and a
  //   white one beside it, with room within, and a sunken relief around a list;
  //   its inner line is rose with the focus.
  // Why it matters: NewGUI marks the chosen row alike with and without the
  //   focus; without the line one could not see where the arrow keys go.
  gfx::Rect inside{};
  const test::Image group =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  EXPECT_EQ(picture(group, {0, 0, 4, 4}), "SSSS\nSWWW\nSWpp\nSWpp\n");
  EXPECT_EQ(picture(group, {56, 36, 60, 40}), "ppSW\nppSW\nSSSW\nWWWW\n");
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
  EXPECT_EQ(picture(list({}), {0, 0, 3, 3}), "SSS\nS##\nS#p\n");
  EXPECT_EQ(picture(list({}), {57, 37, 60, 40}), "ppW\nppW\nWWW\n");
  EXPECT_EQ(picture(list(ControlState::focused), {0, 0, 3, 3}),
            "SSS\nSbb\nSbp\n");
  EXPECT_EQ(picture(list(ControlState::focused), {57, 37, 60, 40}),
            "pbW\nbbW\nWWW\n");
}

TEST(GrandCanyonLookTest, SplittersHaveKnobs) {
  // What is tested: the splitter of a split view beside each other, 6 x 60,
  //   of one above each other, 60 x 6, and of one of 6 x 12.
  // Success criteria: seven knobs in its middle, each a light and a dark
  //   corner, five pixels apart; fewer in a short one.
  // Why it matters: they are all that shows that one can take it.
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
  const test::Image level = splitter(60, 6);
  const std::string knobs = picture(level, {0, 0, 60, 6});
  EXPECT_EQ(std::ranges::count(knobs, 'W'), 7 * 4);
  EXPECT_EQ(std::ranges::count(knobs, '#'), 7 * 3);
  EXPECT_EQ(picture(level, {13, 1, 22, 4}),
            "WWpppWWpp\nWW#ppWW#p\np##ppp##p\n");
  const std::string tall = picture(splitter(6, 60), {0, 0, 6, 60});
  EXPECT_EQ(std::ranges::count(tall, '#'), 7 * 3);
  const std::string small = picture(splitter(6, 12), {0, 0, 6, 12});
  EXPECT_EQ(std::ranges::count(small, '#'), 2 * 3);
}

TEST(GrandCanyonLookTest, WritesAllLabelsPlain) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: all are plain; the titles have the color of the text on
  //   buttons; the look wants the desktop's font.
  // Why it matters: labels in several fonts would be another look's.
  const auto look = grandcanyonlook::create_grand_canyon_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  for (const bool dark : {false, true}) {
    const look::Palette palette = grandcanyonlook::grand_canyon_palette(dark);
    EXPECT_EQ(look->column_title_text_color(palette),
              palette.get(ColorRole::control_text));
  }
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(GrandCanyonLookTest, FillsTheChosenRow) {
  // What is tested: a row of 100 x 21 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest, under the mouse and pressed; the
  //   arrow of a closed and an open row.
  // Success criteria: as measured with the focus, the rose from edge to edge
  //   with black text; the mouse marks nothing; column titles are buttons;
  //   the arrows are hollow.
  // Why it matters: the selection is what the next command acts on.
  const auto look = grandcanyonlook::create_grand_canyon_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const bool dark : {false, true}) {
    const look::Palette palette = grandcanyonlook::grand_canyon_palette(dark);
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
      for (const auto& [x, y] : {std::pair{0, 0}, std::pair{99, 20}}) {
        EXPECT_TRUE(is_near(row(selected).at(x, y), dust));
      }
      EXPECT_EQ(row(ControlState::hover).at(50, 10), row({}).at(50, 10));
      EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
                color(0x000000));
      EXPECT_EQ(look->list_item_text_color(palette, {}, kind),
                color(dark ? 0xE8E6DC : 0x000000));
      EXPECT_EQ(look->list_background(palette, kind),
                color(dark ? 0x272622 : 0xFFFFFF));
    }
  }
  const auto title = [](ControlStateFlags flags) {
    return drawn(80, 25,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_column_title_background(context, rect, {}, flags);
                   given.draw_column_title_separator(
                       context, rect, {}, {}, layout::Orientation::vertical);
                 });
  };
  EXPECT_TRUE(has_places(title({}), sand_places));
  EXPECT_TRUE(has_places(title(ControlState::hover), rose_places));
  EXPECT_TRUE(has_places(title(ControlState::clicked), rose_places));
  EXPECT_EQ(look->column_title_height(10), 25);
  const auto latch = [](bool open) {
    return drawn(11, 11,
                 [open](const look::ControlLook& given,
                        look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_list_latch(context, rect, {}, open, {},
                                         look::ListKind::outline);
                 });
  };
  EXPECT_EQ(picture(latch(true), {1, 3, 10, 8}),
            "#########\n"
            "p#WWWWW#p\n"
            "pp#WWW#pp\n"
            "ppp#W#ppp\n"
            "pppp#pppp\n");
  EXPECT_EQ(picture(latch(false), {3, 1, 8, 10}),
            "#pppp\n"
            "##ppp\n"
            "#W#pp\n"
            "#WW#p\n"
            "#WWW#\n"
            "#WW#p\n"
            "#W#pp\n"
            "##ppp\n"
            "#pppp\n");
}

TEST(GrandCanyonLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: as measured, a line of the font and 10 pixels for
  //   buttons, 12 for drop-downs and at least 8 for text fields; the marks and
  //   the switch are 13 and 36 x 16 times the font's size over 12, rounded.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = grandcanyonlook::create_grand_canyon_look();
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
            (gfx::Size{std::round(36 * factor), std::round(16 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 1);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(GrandCanyonLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = grandcanyonlook::create_grand_canyon_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = grandcanyonlook::grand_canyon_palette(false);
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

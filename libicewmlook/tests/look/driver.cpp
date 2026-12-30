// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libicewmlook/icewm_look.hpp>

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
  const look::Palette palette = icewmlook::icewm_palette(dark);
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
  draw(*icewmlook::create_icewm_look(), context, rect);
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

// The colors measured with IceWM in Debian 3.1 (docs/icewm-look.md, "Colors"
// and "Shades").
constexpr Rgba8 paper = rgb(0xDCD9D9);
constexpr Rgba8 line = rgb(0x939191);
constexpr Rgba8 gray = rgb(0x808080);
constexpr Rgba8 chosen = rgb(0xC1B9AF);
constexpr Rgba8 dark_chosen = rgb(0x6B6257);

// The names of the measured colors in the patterns of picture(). Those with
// more than one row are the original's own pixels (docs/icewm-look.md,
// "Measuring again").
constexpr std::array<std::pair<char, Rgba8>, 8> names{{{'#', black},
                                                       {'W', white},
                                                       {'p', paper},
                                                       {'d', line},
                                                       {'t', gray},
                                                       {'F', chosen},
                                                       {'K', rgb(0x817B75)},
                                                       {'k', rgb(0xFFF7EA)}}};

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
      82, 25,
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

TEST(IceWMLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_icewm_look() twice in one registry, and
  // find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "icewm", the name
  //   "IceWM" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(icewmlook::register_icewm_look(registry).has_value());
  const auto again = icewmlook::register_icewm_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(icewmlook::icewm_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "icewm");
  EXPECT_EQ(info.display_name, "IceWM");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(IceWMLookTest, HasItsMeasuredColors) {
  // What is tested: icewm_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors in the light variant; in both, text
  //   can be read on what it stands on; the look supplies the same.
  // Why it matters: the colors are most of what one knows a look by; NewGUI
  //   writes menu bars and drop-downs in the color of the menus' items, which
  //   on a dark window must not be black.
  using enum ColorRole;
  const look::Palette light = icewmlook::icewm_palette(false);
  struct Role {
    ColorRole role = ColorRole::panel_background;
    Rgba8 expected{};
  };
  for (const Role& check :
       {Role{.role = panel_background, .expected = paper},
        Role{.role = menu_background, .expected = paper},
        Role{.role = panel_text, .expected = black},
        Role{.role = list_background, .expected = paper},
        Role{.role = document_background, .expected = white},
        Role{.role = list_selected_background, .expected = chosen},
        Role{.role = list_selected_item_text, .expected = black},
        Role{.role = menu_selected_background, .expected = chosen},
        Role{.role = window_tab, .expected = rgb(0xDDC5A7)},
        Role{.role = window_text, .expected = black},
        Role{.role = window_inactive_tab, .expected = rgb(0xC2C2C2)},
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
    const look::Palette palette = icewmlook::icewm_palette(dark);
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
        icewmlook::create_icewm_look()->colors(dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(IceWMLookTest, FollowsTheAccent) {
  // What is tested: icewm_palette() with a green, a yellow and an invalid
  //   accent.
  // Success criteria: what is chosen, the title bar and progress bars are the
  //   accent, windows keep their color; text on yellow is black; the invalid
  //   color (a NaN) gives the look's own.
  // Why it matters: white on yellow cannot be read, and a NaN would draw
  //   nothing.
  const gfx::Color accent = color(0x4E9A06);
  const look::Palette palette = icewmlook::icewm_palette(false, accent);
  for (const ColorRole role :
       {ColorRole::list_selected_background,
        ColorRole::menu_selected_background, ColorRole::window_tab,
        ColorRole::keyboard_navigation, ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xDCD9D9));
  const look::Palette yellow = icewmlook::icewm_palette(false, color(0xFFE000));
  for (const ColorRole role :
       {ColorRole::list_selected_item_text, ColorRole::menu_selected_item_text,
        ColorRole::window_text}) {
    EXPECT_EQ(yellow.get(role), color(0x000000)) << static_cast<int>(role);
  }
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(icewmlook::icewm_palette(false, broken).get(ColorRole::window_tab),
            color(0xDDC5A7));
}

TEST(IceWMLookTest, DrawsButtonsAsMeasured) {
  // What is tested: the upper left and the lower right corner of a button of
  //   82 x 25 in every state.
  // Success criteria: the pixels of the original: at rest and under the mouse a
  //   white line above and at the left, a dark and a black one on the other
  //   sides; pressed these lines exchanged; on in the accent and disabled as at
  //   rest; the default button has a black line around it.
  // Why it matters: the edges are all that tells a button from the window, and
  //   the color what is on from what is only pressed.
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    std::string upper;
    std::string lower;
  };
  const std::string upper =
      "WWWW\n"
      "Wppp\n"
      "Wppp\n"
      "Wppp\n";
  const std::string lower =
      "ppd#\n"
      "ppd#\n"
      "ddd#\n"
      "####\n";
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}, .upper = upper, .lower = lower},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .upper = upper,
       .lower = lower},
      {.name = "hover",
       .flags = ControlState::hover,
       .upper = upper,
       .lower = lower},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .upper = "###\n"
                "#dd\n"
                "#dp\n",
       .lower = "ppW\nppW\nWWW\n"},
      {.name = "on",
       .flags = ControlState::activated,
       .upper = "####\n"
                "#KKK\n"
                "#KFF\n"
                "#KFF\n",
       .lower = "FFFk\n"
                "FFFk\n"
                "FFFk\n"
                "kkkk\n"},
      {.name = "on, disabled",
       .flags =
           ControlStateFlags(ControlState::activated) | ControlState::disabled,
       .upper = "###\n"
                "#dd\n"
                "#dp\n",
       .lower = "ppW\nppW\nWWW\n"},
      {.name = "default",
       .flags = ControlState::default_button,
       .upper = "####\n"
                "#WWW\n"
                "#Wpp\n"
                "#Wpp\n",
       .lower = "pd##\n"
                "dd##\n"
                "####\n"
                "####\n"}};
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    const auto size = static_cast<float>(check.upper.find('\n'));
    EXPECT_EQ(picture(image, {0, 0, size, size}), check.upper);
    EXPECT_EQ(picture(image, {82 - size, 25 - size, 82, 25}), check.lower);
  }
}

TEST(IceWMLookTest, DotsTheFocus) {
  // What is tested: both ends of a button with the focus, at rest and pressed,
  //   and the dots of one in dark windows and of a disabled one.
  // Success criteria: the pixels of the original: every other pixel is dark, 2
  //   from the edge, a pixel further to the lower right when pressed, without
  //   one in the upper left corner; in dark windows a light color; none when
  //   disabled.
  // Why it matters: whoever works with the keyboard sees only by it which
  //   button the space bar presses.
  const test::Image rest = button(ControlState::focused);
  EXPECT_EQ(picture(rest, {0, 0, 10, 25}),
            "WWWWWWWWWW\n"
            "Wppppppppp\n"
            "Wppp#p#p#p\n"
            "Wppppppppp\n"
            "Wp#ppppppp\n"
            "Wppppppppp\n"
            "Wp#ppppppp\n"
            "Wppppppppp\n"
            "Wp#ppppppp\n"
            "Wppppppppp\n"
            "Wp#ppppppp\n"
            "Wppppppppp\n"
            "Wp#ppppppp\n"
            "Wppppppppp\n"
            "Wp#ppppppp\n"
            "Wppppppppp\n"
            "Wp#ppppppp\n"
            "Wppppppppp\n"
            "Wp#ppppppp\n"
            "Wppppppppp\n"
            "Wp#ppppppp\n"
            "Wppppppppp\n"
            "Wp#p#p#p#p\n"
            "Wddddddddd\n"
            "##########\n");
  EXPECT_EQ(picture(rest, {72, 0, 82, 25}),
            "WWWWWWWWW#\n"
            "ppppppppd#\n"
            "#p#p#p#pd#\n"
            "ppppppp#d#\n"
            "ppppppppd#\n"
            "ppppppp#d#\n"
            "ppppppppd#\n"
            "ppppppp#d#\n"
            "ppppppppd#\n"
            "ppppppp#d#\n"
            "ppppppppd#\n"
            "ppppppp#d#\n"
            "ppppppppd#\n"
            "ppppppp#d#\n"
            "ppppppppd#\n"
            "ppppppp#d#\n"
            "ppppppppd#\n"
            "ppppppp#d#\n"
            "ppppppppd#\n"
            "ppppppp#d#\n"
            "ppppppppd#\n"
            "ppppppp#d#\n"
            "#p#p#p#pd#\n"
            "ddddddddd#\n"
            "##########\n");
  const test::Image held =
      button(ControlStateFlags(ControlState::focused) | ControlState::clicked);
  EXPECT_EQ(picture(held, {0, 0, 10, 25}),
            "##########\n"
            "#ddddddddd\n"
            "#dpppppppp\n"
            "#dppp#p#p#\n"
            "#dpppppppp\n"
            "#dp#pppppp\n"
            "#dpppppppp\n"
            "#dp#pppppp\n"
            "#dpppppppp\n"
            "#dp#pppppp\n"
            "#dpppppppp\n"
            "#dp#pppppp\n"
            "#dpppppppp\n"
            "#dp#pppppp\n"
            "#dpppppppp\n"
            "#dp#pppppp\n"
            "#dpppppppp\n"
            "#dp#pppppp\n"
            "#dpppppppp\n"
            "#dp#pppppp\n"
            "#dpppppppp\n"
            "#dp#pppppp\n"
            "#dpppppppp\n"
            "#dp#p#p#p#\n"
            "#WWWWWWWWW\n");
  EXPECT_EQ(picture(held, {72, 0, 82, 25}),
            "##########\n"
            "dddddddddW\n"
            "pppppppppW\n"
            "p#p#p#p#pW\n"
            "pppppppp#W\n"
            "pppppppppW\n"
            "pppppppp#W\n"
            "pppppppppW\n"
            "pppppppp#W\n"
            "pppppppppW\n"
            "pppppppp#W\n"
            "pppppppppW\n"
            "pppppppp#W\n"
            "pppppppppW\n"
            "pppppppp#W\n"
            "pppppppppW\n"
            "pppppppp#W\n"
            "pppppppppW\n"
            "pppppppp#W\n"
            "pppppppppW\n"
            "pppppppp#W\n"
            "pppppppppW\n"
            "pppppppp#W\n"
            "p#p#p#p#pW\n"
            "WWWWWWWWWW\n");
  const test::Image dark = button(ControlState::focused, true);
  EXPECT_EQ(pattern(dark, {2, 2, 12, 3}, rgb(0xE6E6E6)), "..#.#.#.#.\n");
  const test::Image disabled =
      button(ControlStateFlags(ControlState::focused) | ControlState::disabled);
  EXPECT_EQ(count(pattern(disabled, {1, 1, 80, 23}, black)), 0);
}

TEST(IceWMLookTest, FlatButtonsRiseUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, pressed
  //   and on.
  // Success criteria: nothing in the first two cases; else a button's edges.
  // Why it matters: tool bars are made of them; the mouse is what shows that
  //   they are buttons.
  const ControlStateFlags flat = ControlState::flat;
  EXPECT_TRUE(is_near(button(flat).at(40, 0), paper));
  EXPECT_TRUE(is_near(button(flat | ControlState::disabled).at(40, 0), paper));
  EXPECT_EQ(picture(button(flat | ControlState::hover), {0, 0, 3, 3}),
            "WWW\nWpp\nWpp\n");
  EXPECT_EQ(picture(button(flat | ControlState::clicked), {0, 0, 3, 3}),
            "###\n#dd\n#dp\n");
  EXPECT_EQ(picture(button(flat | ControlState::activated), {0, 0, 3, 3}),
            "###\n#KK\n#KF\n");
}

TEST(IceWMLookTest, WritesLabelsInTheColorOfTheState) {
  // What is tested: the colors and places a label is written in, the
  //   application's color being the text's: at rest, on, under the mouse and
  //   disabled; and one without a color of the application, as that of a check
  //   box, under the mouse; both pressed.
  // Success criteria: once in the text's color; that of a pressed button is a
  //   pixel further to the lower right, that of a check box is not; disabled
  //   twice, first in white a pixel to the lower right and over it in gray.
  // Why it matters: drawn in the other order the gray would lie under the
  //   white and could not be read.
  const OneGlyphText text;
  struct Written {
    Rgba8 color{};
    gfx::Point origin{};
  };
  const auto label = [&text](ControlStateFlags flags, bool is_button = true) {
    const look::Palette palette = icewmlook::icewm_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color given = palette.get(ColorRole::control_text);
    icewmlook::create_icewm_look()->draw_label(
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
  for (const bool is_button : {false, true}) {
    const std::vector<Written> rest = label({}, is_button);
    const std::vector<Written> held = label(ControlState::clicked, is_button);
    ASSERT_EQ(rest.size(), 1U);
    ASSERT_EQ(held.size(), 1U);
    const float by = is_button ? 1 : 0;
    EXPECT_FLOAT_EQ(held.front().origin.x, rest.front().origin.x + by);
    EXPECT_FLOAT_EQ(held.front().origin.y, rest.front().origin.y + by);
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
      17, 17,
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

TEST(IceWMLookTest, MarksWhatIsChecked) {
  // What is tested: a check box and a radio button in their room of 17 x 17
  //   off, on, under the mouse, pressed and disabled, and a check box in
  //   between; and in dark windows.
  // Success criteria: a sunk white box of 13 x 13 with a cross or, in between,
  // a
  //   bar, and a sunk diamond with a smaller one in it; the mouse changes
  //   nothing; pressed they have the color of the window; disabled that too,
  //   and a gray mark; in dark windows the mark is light.
  // Why it matters: IceWM has neither control; they must be understood without
  //   the original.
  const ControlStateFlags on = ControlState::activated;
  const ControlStateFlags disabled = ControlState::disabled;
  const gfx::Rect box{2, 2, 15, 15};
  EXPECT_EQ(picture(mark(false, {}), box),
            "ddddddddddddp\n"
            "dWWWWWWWWWWWW\n"
            "dWWWWWWWWWWWW\n"
            "dWWWWWWWWWWWW\n"
            "dWWWWWWWWWWWW\n"
            "dWWWWWWWWWWWW\n"
            "dWWWWWWWWWWWW\n"
            "dWWWWWWWWWWWW\n"
            "dWWWWWWWWWWWW\n"
            "dWWWWWWWWWWWW\n"
            "dWWWWWWWWWWWW\n"
            "dWWWWWWWWWWWW\n"
            "pWWWWWWWWWWWW\n");
  EXPECT_EQ(picture(mark(false, on), box),
            "ddddddddddddp\n"
            "dWWWWWWWWWWWW\n"
            "dWWWWWWWWWWWW\n"
            "dWW##WWW##WWW\n"
            "dWW###W###WWW\n"
            "dWWW#####WWWW\n"
            "dWWWW###WWWWW\n"
            "dWWW#####WWWW\n"
            "dWW###W###WWW\n"
            "dWW##WWW##WWW\n"
            "dWWWWWWWWWWWW\n"
            "dWWWWWWWWWWWW\n"
            "pWWWWWWWWWWWW\n");
  EXPECT_EQ(picture(mark(false, ControlState::partially_activated), box),
            "ddddddddddddp\n"
            "dWWWWWWWWWWWW\n"
            "dWWWWWWWWWWWW\n"
            "dWWWWWWWWWWWW\n"
            "dWWWWWWWWWWWW\n"
            "dWW#######WWW\n"
            "dWW#######WWW\n"
            "dWW#######WWW\n"
            "dWWWWWWWWWWWW\n"
            "dWWWWWWWWWWWW\n"
            "dWWWWWWWWWWWW\n"
            "dWWWWWWWWWWWW\n"
            "pWWWWWWWWWWWW\n");
  EXPECT_EQ(picture(mark(false, on | disabled), box),
            "ddddddddddddp\n"
            "dpppppppppppW\n"
            "dpppppppppppW\n"
            "dppttpppttppW\n"
            "dpptttptttppW\n"
            "dppptttttpppW\n"
            "dpppptttppppW\n"
            "dppptttttpppW\n"
            "dpptttptttppW\n"
            "dppttpppttppW\n"
            "dpppppppppppW\n"
            "dpppppppppppW\n"
            "pWWWWWWWWWWWW\n");
  EXPECT_EQ(picture(mark(true, {}), box),
            "ppppppdpppppp\n"
            "pppppdWdppppp\n"
            "ppppdWWWdpppp\n"
            "pppdWWWWWdppp\n"
            "ppdWWWWWWWdpp\n"
            "pdWWWWWWWWWdp\n"
            "dWWWWWWWWWWWW\n"
            "pWWWWWWWWWWWp\n"
            "ppWWWWWWWWWpp\n"
            "pppWWWWWWWppp\n"
            "ppppWWWWWpppp\n"
            "pppppWWWppppp\n"
            "ppppppWpppppp\n");
  EXPECT_EQ(picture(mark(true, on), box),
            "ppppppdpppppp\n"
            "pppppdWdppppp\n"
            "ppppdWWWdpppp\n"
            "pppdWW#WWdppp\n"
            "ppdWW###WWdpp\n"
            "pdWW#####WWdp\n"
            "dWW#######WWW\n"
            "pWWW#####WWWp\n"
            "ppWWW###WWWpp\n"
            "pppWWW#WWWppp\n"
            "ppppWWWWWpppp\n"
            "pppppWWWppppp\n"
            "ppppppWpppppp\n");
  for (const bool radio : {false, true}) {
    EXPECT_EQ(picture(mark(radio, ControlState::hover), box),
              picture(mark(radio, {}), box));
    EXPECT_TRUE(is_near(mark(radio, ControlState::clicked).at(8, 4), paper));
    EXPECT_TRUE(is_near(mark(radio, on | disabled).at(8, 8), gray));
    EXPECT_TRUE(is_near(mark(radio, on, true).at(8, 8), rgb(0xE6E6E6)));
  }
}

TEST(IceWMLookTest, MarksTheFocusOfCheckBoxes) {
  // What is tested: a check box and a radio button with the focus, on and off,
  //   in both variants, against one without it.
  // Success criteria: more than five pixels of its room differ clearly.
  // Why it matters: NewGUI draws the label without the look; without dots
  // around
  //   the sign one would not find the focus.
  for (const bool dark : {false, true}) {
    for (const bool radio : {false, true}) {
      for (const ControlStateFlags state :
           {ControlStateFlags{}, ControlStateFlags(ControlState::activated)}) {
        const test::Image without = mark(radio, state, dark);
        const test::Image with =
            mark(radio, state | ControlState::focused, dark);
        int differing = 0;
        for (std::int32_t i = 0; i < 17 * 17; i++) {
          const int step = std::abs(with.at(i % 17, i / 17).g -
                                    without.at(i % 17, i / 17).g);
          differing += step > 40 ? 1 : 0;
        }
        EXPECT_GT(differing, 5) << dark << radio;
      }
    }
  }
}

TEST(IceWMLookTest, DrawsTheIconOfAToolButton) {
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

TEST(IceWMLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 40 x 16, off, on, and on but disabled.
  // Success criteria: off, the handle is in the left half and the rest is
  //   white; on, it is in the right half and the rest has the accent; no accent
  //   when disabled.
  // Why it matters: NewGUI has this control and IceWM has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(40, 16,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const ControlStateFlags on = ControlState::activated;
  EXPECT_EQ(picture(toggle({}), {0, 3, 3, 4}), "dWp\n");
  EXPECT_EQ(picture(toggle({}), {16, 3, 22, 4}), "ppd#WW\n");
  EXPECT_EQ(picture(toggle(on), {0, 3, 3, 4}), "dFF\n");
  EXPECT_EQ(picture(toggle(on), {18, 3, 22, 4}), "FFWp\n");
  EXPECT_EQ(picture(toggle(on), {36, 3, 40, 4}), "pd#W\n");
  EXPECT_EQ(picture(toggle(on | ControlState::disabled), {18, 3, 22, 4}),
            "ppWp\n");
}

TEST(IceWMLookTest, FillsProgressBarsInTheAccent) {
  // What is tested: a progress bar of 90 x 16 filled to 35 in the palette's
  //   color and in a color of the application, and one that has not begun.
  // Success criteria: a sunk box like that of a scroll bar, filled from its
  // edge
  //   on in the accent, or in the application's color.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position, std::uint32_t bar) {
    return drawn(90, 16,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(bar),
                                        position);
                 });
  };
  const test::Image image = progress(35, 0xC1B9AF);
  EXPECT_EQ(picture(image, {0, 0, 3, 3}), "ddd\ndFF\ndFF\n");
  EXPECT_EQ(picture(image, {33, 13, 37, 16}), "FFpp\nFFpp\nWWWW\n");
  EXPECT_EQ(picture(image, {87, 9, 90, 10}), "ppW\n");
  EXPECT_TRUE(is_near(progress(35, 0x4E9A06).at(20, 3), rgb(0x4E9A06)));
  EXPECT_EQ(count(pattern(progress(0, 0xC1B9AF), {1, 1, 89, 15}, paper)),
            88 * 14);
}

TEST(IceWMLookTest, DrawsSliders) {
  // What is tested: a slider's bar that NewGUI makes 7 thick in a view of
  //   100 x 30, with one color and with two at 40 percent, in both directions;
  //   the size of the thumb, and the thumb at rest, under the mouse, held and
  //   disabled, in both directions.
  // Success criteria: a groove 16 thick whatever NewGUI gives, of one color
  //   unless the application gives two, filled from below when upright; a thumb
  //   of 30 x 14 at a font of 12, along the groove, that looks like the handle
  //   of a scroll bar, the same under the mouse and held; disabled it has the
  //   color of the window; with the focus it has dots.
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
  EXPECT_EQ(count(pattern(one, {50, 0, 51, 30}, line)), 1);
  EXPECT_EQ(count(pattern(one, {50, 0, 51, 30}, white)), 1);
  const Rgba8 green = rgb(0x00FF00);
  EXPECT_TRUE(is_near(slider(across, true).at(20, 12), green));
  EXPECT_TRUE(is_near(slider(across, true).at(60, 12), paper));
  EXPECT_TRUE(is_near(slider(upright, true).at(12, 62), green));
  EXPECT_TRUE(is_near(slider(upright, true).at(12, 40), paper));

  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto look = icewmlook::create_icewm_look();
  const gfx::Size size{std::round(30 * factor), std::round(14 * factor)};
  EXPECT_EQ(look->slider_thumb_size(system, across), size);
  EXPECT_EQ(look->slider_thumb_size(system, upright),
            (gfx::Size{size.h, size.w}));
  const auto thumb = [&](ControlStateFlags flags,
                         layout::Orientation orientation) {
    const bool level = orientation == layout::Orientation::horizontal;
    return drawn(level ? 30 : 14, level ? 14 : 30,
                 [=](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                   given.draw_slider_thumb(context, rect, {}, flags,
                                           orientation);
                 });
  };
  const gfx::Rect whole{0, 0, 30, 14};
  const test::Image rest = thumb({}, across);
  EXPECT_EQ(picture(rest, whole),
            "kkkkkkkkkkkkkkkkkkkkkkkkkkkkk#\n"
            "kFFFFFFFFFFFFFFFFFFFFFFFFFFFK#\n"
            "kFFFFFFFFFFFFFFFFFFFFFFFFFFFK#\n"
            "kFFFFFFKkKkKkKkKkKkFFFFFFFFFK#\n"
            "kFFFFFFKkKkKkKkKkKkFFFFFFFFFK#\n"
            "kFFFFFFKkKkKkKkKkKkFFFFFFFFFK#\n"
            "kFFFFFFKkKkKkKkKkKkFFFFFFFFFK#\n"
            "kFFFFFFKkKkKkKkKkKkFFFFFFFFFK#\n"
            "kFFFFFFKkKkKkKkKkKkFFFFFFFFFK#\n"
            "kFFFFFFKkKkKkKkKkKkFFFFFFFFFK#\n"
            "kFFFFFFFFFFFFFFFFFFFFFFFFFFFK#\n"
            "kFFFFFFFFFFFFFFFFFFFFFFFFFFFK#\n"
            "kKKKKKKKKKKKKKKKKKKKKKKKKKKKK#\n"
            "##############################\n");
  EXPECT_EQ(picture(thumb({}, upright), {0, 0, 14, 30}),
            "kkkkkkkkkkkkk#\n"
            "kFFFFFFFFFFFK#\n"
            "kFFFFFFFFFFFK#\n"
            "kFFFFFFFFFFFK#\n"
            "kFFFFFFFFFFFK#\n"
            "kFFFFFFFFFFFK#\n"
            "kFFFFFFFFFFFK#\n"
            "kFFFFFFFFFFFK#\n"
            "kFFKKKKKKKFFK#\n"
            "kFFkkkkkkkFFK#\n"
            "kFFKKKKKKKFFK#\n"
            "kFFkkkkkkkFFK#\n"
            "kFFKKKKKKKFFK#\n"
            "kFFkkkkkkkFFK#\n"
            "kFFKKKKKKKFFK#\n"
            "kFFkkkkkkkFFK#\n"
            "kFFKKKKKKKFFK#\n"
            "kFFkkkkkkkFFK#\n"
            "kFFKKKKKKKFFK#\n"
            "kFFkkkkkkkFFK#\n"
            "kFFFFFFFFFFFK#\n"
            "kFFFFFFFFFFFK#\n"
            "kFFFFFFFFFFFK#\n"
            "kFFFFFFFFFFFK#\n"
            "kFFFFFFFFFFFK#\n"
            "kFFFFFFFFFFFK#\n"
            "kFFFFFFFFFFFK#\n"
            "kFFFFFFFFFFFK#\n"
            "kKKKKKKKKKKKK#\n"
            "##############\n");
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked}) {
    EXPECT_EQ(picture(thumb(state, across), whole), picture(rest, whole));
  }
  EXPECT_TRUE(is_near(thumb(ControlState::disabled, across).at(3, 6), paper));
  EXPECT_EQ(picture(thumb(ControlState::focused, across), {0, 2, 8, 3}),
            "kFFF#F#F\n");
}

TEST(IceWMLookTest, TabsOpenToTheirPage) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, in the bar the look draws.
  // Success criteria: the selected one is two pixels higher and has no line
  //   towards the page; the other stands on the page's edge; both have the
  //   edges of a button; the light comes from above and the left at every side.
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
    EXPECT_TRUE(is_near(at_depth(other, 0), paper));
    EXPECT_TRUE(is_near(at_depth(other, 1), paper));
    EXPECT_TRUE(is_near(at_depth(other, 2), lit ? white : black));
    for (const std::int32_t depth : {4, 20, 38}) {
      EXPECT_TRUE(is_near(at_depth(other, depth), paper)) << depth;
    }
    EXPECT_TRUE(is_near(at_depth(other, 39), lit ? white : line));
  }
}

TEST(IceWMLookTest, JoinsTabsToTheirPage) {
  // What is tested: both ends of the selected tab above its page and below it,
  //   34 x 26, the right end of another one, and the corner of the page.
  // Success criteria: the edges of a button, but none at the page, whose line
  // is
  //   open between those of the chosen tab; the dots of the focus 4 from them.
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
  EXPECT_EQ(picture(above, {0, 0, 4, 3}), "WWWW\nWppp\nWppp\n");
  EXPECT_EQ(picture(above, {0, 23, 4, 26}), "Wppp\nWppp\nWppp\n");
  EXPECT_EQ(picture(above, {30, 0, 34, 3}), "WWW#\nppd#\nppd#\n");
  EXPECT_EQ(picture(above, {30, 23, 34, 26}), "ppd#\nppd#\nppWW\n");
  const test::Image below = tab(look::Border::bottom, true, {});
  EXPECT_EQ(picture(below, {0, 0, 4, 3}), "dppp\nWppp\nWppp\n");
  EXPECT_EQ(picture(below, {0, 23, 4, 26}), "Wppp\nWddd\n####\n");
  EXPECT_EQ(picture(below, {30, 0, 34, 3}), "ppdd\nppd#\nppd#\n");
  EXPECT_EQ(picture(below, {30, 23, 34, 26}), "ppd#\nddd#\n####\n");
  const test::Image other = tab(look::Border::top, false, {});
  EXPECT_EQ(picture(other, {30, 0, 34, 4}), "pppp\npppp\nWWW#\nppd#\n");
  EXPECT_EQ(picture(other, {30, 23, 34, 26}), "ppd#\nppd#\nWWWW\n");
  const test::Image other_below = tab(look::Border::bottom, false, {});
  EXPECT_EQ(picture(other_below, {30, 0, 34, 2}), "dddd\nppd#\n");
  EXPECT_EQ(picture(other_below, {30, 21, 34, 26}),
            "ppd#\nddd#\n####\npppp\npppp\n");
  const test::Image focused =
      tab(look::Border::top, true, ControlState::focused);
  EXPECT_EQ(picture(focused, {0, 3, 8, 8}),
            "Wppppppp\n"
            "Wppp#p#p\n"
            "Wppppppp\n"
            "Wppp#ppp\n"
            "Wppppppp\n");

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
            "pdd\n");
  EXPECT_EQ(inside, (gfx::Rect{1, 0, 59, 39}));
}

TEST(IceWMLookTest, DrawsTheScrollBar) {
  // What is tested: a scroll bar of 16 x 334 and one of 484 x 16 with the thumb
  //   at the original's place, at rest, under the mouse, held and with nothing
  //   to scroll, with its buttons at rest, under the mouse, pressed and
  //   disabled.
  // Success criteria: the pixels of the original, whose buttons are one pixel
  //   longer: a sunk box, in it raised buttons and a thumb in the accent with
  //   six lines across it; the mouse changes nothing; a pressed button is sunk;
  //   with nothing to scroll the thumb takes all the room and the arrows are
  //   gray.
  // Why it matters: the thumb shows which part of the document one sees.
  const auto bar = [](layout::Orientation orientation, ControlStateFlags flags,
                      ControlStateFlags button_flags = {},
                      bool pressed_button = false) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 16 : 484, upright ? 334 : 16,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          // NewGUI keeps a pixel for the bar's line on every side
          look.draw_scroll_bar_button(
              context, {1, 1, 15, 15}, {}, {}, button_flags,
              upright ? look::ArrowDirection::up : look::ArrowDirection::left,
              orientation, pressed_button);
          look.draw_scroll_bar_button(
              context,
              upright ? gfx::Rect{1, 319, 15, 333} : gfx::Rect{469, 1, 483, 15},
              {}, {}, button_flags,
              upright ? look::ArrowDirection::down
                      : look::ArrowDirection::right,
              orientation, pressed_button);
          if (flags.has(ControlState::disabled)) {
            return;
          }
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 16, 15, 207} : gfx::Rect{16, 1, 375, 15};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const auto upright = layout::Orientation::vertical;
  const auto across = layout::Orientation::horizontal;
  const test::Image rest = bar(upright, {});
  // the original's list stands at its beginning, where this arrow is gray
  EXPECT_EQ(picture(bar(upright, {}, ControlState::disabled), {0, 0, 16, 12}),
            "dddddddddddddddp\n"
            "dkkkkkkkkkkkkk#W\n"
            "dkFFFFFFFFFFFK#W\n"
            "dkFFFFFFFFFFFK#W\n"
            "dkFFFFFFFFFFFK#W\n"
            "dkFFFFFtFFFFFK#W\n"
            "dkFFFFtttFFFFK#W\n"
            "dkFFFtttttFFFK#W\n"
            "dkFFtttttttFFK#W\n"
            "dkFFFFFFFFFFFK#W\n"
            "dkFFFFFFFFFFFK#W\n"
            "dkFFFFFFFFFFFK#W\n");
  EXPECT_EQ(picture(rest, {0, 16, 16, 19}),
            "dkkkkkkkkkkkkk#W\n"
            "dkFFFFFFFFFFFK#W\n"
            "dkFFFFFFFFFFFK#W\n");
  EXPECT_EQ(picture(rest, {0, 103, 16, 119}),
            "dkFFFFFFFFFFFK#W\n"
            "dkFFFFFFFFFFFK#W\n"
            "dkFFKKKKKKKFFK#W\n"
            "dkFFkkkkkkkFFK#W\n"
            "dkFFKKKKKKKFFK#W\n"
            "dkFFkkkkkkkFFK#W\n"
            "dkFFKKKKKKKFFK#W\n"
            "dkFFkkkkkkkFFK#W\n"
            "dkFFKKKKKKKFFK#W\n"
            "dkFFkkkkkkkFFK#W\n"
            "dkFFKKKKKKKFFK#W\n"
            "dkFFkkkkkkkFFK#W\n"
            "dkFFKKKKKKKFFK#W\n"
            "dkFFkkkkkkkFFK#W\n"
            "dkFFFFFFFFFFFK#W\n"
            "dkFFFFFFFFFFFK#W\n");
  EXPECT_EQ(picture(rest, {0, 203, 16, 210}),
            "dkFFFFFFFFFFFK#W\n"
            "dkFFFFFFFFFFFK#W\n"
            "dkKKKKKKKKKKKK#W\n"
            "d##############W\n"
            "dppppppppppppppW\n"
            "dppppppppppppppW\n"
            "dppppppppppppppW\n");
  EXPECT_EQ(picture(rest, {0, 319, 16, 330}),
            "dkkkkkkkkkkkkk#W\n"
            "dkFFFFFFFFFFFK#W\n"
            "dkFFFFFFFFFFFK#W\n"
            "dkFFFFFFFFFFFK#W\n"
            "dkFFFFFFFFFFFK#W\n"
            "dkFF#######FFK#W\n"
            "dkFFF#####FFFK#W\n"
            "dkFFFF###FFFFK#W\n"
            "dkFFFFF#FFFFFK#W\n"
            "dkFFFFFFFFFFFK#W\n"
            "dkFFFFFFFFFFFK#W\n");
  EXPECT_EQ(picture(rest, {0, 330, 16, 334}),
            "dkFFFFFFFFFFFK#W\n"
            "dkKKKKKKKKKKKK#W\n"
            "d##############W\n"
            "pWWWWWWWWWWWWWWW\n");
  const test::Image level = bar(across, {});
  EXPECT_EQ(picture(bar(across, {}, ControlState::disabled), {0, 0, 12, 15}),
            "dddddddddddd\n"
            "dkkkkkkkkkkk\n"
            "dkFFFFFFFFFF\n"
            "dkFFFFFFFFFF\n"
            "dkFFFFFFtFFF\n"
            "dkFFFFFttFFF\n"
            "dkFFFFtttFFF\n"
            "dkFFFttttFFF\n"
            "dkFFFFtttFFF\n"
            "dkFFFFFttFFF\n"
            "dkFFFFFFtFFF\n"
            "dkFFFFFFFFFF\n"
            "dkFFFFFFFFFF\n"
            "dkKKKKKKKKKK\n"
            "d###########\n");
  EXPECT_EQ(picture(level, {185, 0, 205, 15}),
            "dddddddddddddddddddd\n"
            "kkkkkkkkkkkkkkkkkkkk\n"
            "FFFFFFFFFFFFFFFFFFFF\n"
            "FFFFFFFFFFFFFFFFFFFF\n"
            "FFFKkKkKkKkKkKkFFFFF\n"
            "FFFKkKkKkKkKkKkFFFFF\n"
            "FFFKkKkKkKkKkKkFFFFF\n"
            "FFFKkKkKkKkKkKkFFFFF\n"
            "FFFKkKkKkKkKkKkFFFFF\n"
            "FFFKkKkKkKkKkKkFFFFF\n"
            "FFFKkKkKkKkKkKkFFFFF\n"
            "FFFFFFFFFFFFFFFFFFFF\n"
            "FFFFFFFFFFFFFFFFFFFF\n"
            "KKKKKKKKKKKKKKKKKKKK\n"
            "####################\n");
  EXPECT_EQ(picture(level, {370, 0, 378, 15}),
            "dddddddd\n"
            "kkkk#ppp\n"
            "FFFK#ppp\n"
            "FFFK#ppp\n"
            "FFFK#ppp\n"
            "FFFK#ppp\n"
            "FFFK#ppp\n"
            "FFFK#ppp\n"
            "FFFK#ppp\n"
            "FFFK#ppp\n"
            "FFFK#ppp\n"
            "FFFK#ppp\n"
            "FFFK#ppp\n"
            "KKKK#ppp\n"
            "#####ppp\n");
  EXPECT_EQ(picture(level, {469, 1, 480, 15}),
            "kkkkkkkkkkk\n"
            "kFFFFFFFFFF\n"
            "kFFFFFFFFFF\n"
            "kFFFF#FFFFF\n"
            "kFFFF##FFFF\n"
            "kFFFF###FFF\n"
            "kFFFF####FF\n"
            "kFFFF###FFF\n"
            "kFFFF##FFFF\n"
            "kFFFF#FFFFF\n"
            "kFFFFFFFFFF\n"
            "kFFFFFFFFFF\n"
            "kKKKKKKKKKK\n"
            "###########\n");
  const gfx::Rect whole{0, 0, 16, 334};
  for (const ControlState state :
       {ControlState::hover, ControlState::activated}) {
    EXPECT_EQ(picture(bar(upright, state), whole), picture(rest, whole));
  }
  EXPECT_EQ(picture(bar(upright, {}, ControlState::hover), whole),
            picture(rest, whole));
  // the original leaves a few pixels of the button at rest, which are not drawn
  EXPECT_EQ(picture(bar(upright, {}, {}, true), {0, 319, 16, 333}),
            "d##############W\n"
            "d#FFFFFFFFFFFFkW\n"
            "d#FFFFFFFFFFFFkW\n"
            "d#FFFFFFFFFFFFkW\n"
            "d#FFFFFFFFFFFFkW\n"
            "d#FF#######FFFkW\n"
            "d#FFF#####FFFFkW\n"
            "d#FFFF###FFFFFkW\n"
            "d#FFFFF#FFFFFFkW\n"
            "d#FFFFFFFFFFFFkW\n"
            "d#FFFFFFFFFFFFkW\n"
            "d#FFFFFFFFFFFFkW\n"
            "d#FFFFFFFFFFFFkW\n"
            "d#kkkkkkkkkkkkkW\n");
  const test::Image idle =
      bar(upright, ControlState::disabled, ControlState::disabled);
  EXPECT_EQ(picture(idle, {0, 13, 16, 17}),
            "dkKKKKKKKKKKKK#W\n"
            "d##############W\n"
            "dkkkkkkkkkkkkk#W\n"
            "dkFFFFFFFFFFFK#W\n");
  EXPECT_EQ(picture(idle, {0, 318, 16, 320}),
            "d##############W\n"
            "dkkkkkkkkkkkkk#W\n");
  EXPECT_TRUE(is_near(idle.at(8, 6), gray));
  EXPECT_TRUE(icewmlook::create_icewm_look()->has_scroll_bar_arrows());
}

TEST(IceWMLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 25 with an open title; a menu of
  //   238 x 357 with the original's items: one that is selected, a marked one
  //   that is disabled and one with a submenu; the room for a shadow; the color
  //   of an open title's text.
  // Success criteria: the pixels of the original: the menu has the edges of a
  //   button; the item and the open title are sunk in the accent; the mark is a
  //   diamond, gray when disabled; the arrow has the color of the text beside
  //   it; no shadow.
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
  EXPECT_EQ(picture(bar, {0, 0, 6, 5}),
            "WWWWWW\nWppppp\nWppddd\nWppdFF\nWppdFF\n");
  EXPECT_EQ(picture(bar, {34, 20, 40, 25}),
            "FFWppp\nFFWppp\nWWWppp\npppppp\ndddddd\n");

  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const auto draw_menu = [](bool selected) {
    return drawn(
        238, 357,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          const gfx::Color text =
              context.palette.get(ColorRole::menu_item_text);
          look.draw_menu_background(context, rect, {}, {});
          EXPECT_EQ(rect, (gfx::Rect{2, 2, 235, 354}));
          // the place of "Layer"
          gfx::Rect item{2, 216, 235, 237};
          if (selected) {
            look.draw_menu_item_background(context, item, {},
                                           ControlState::activated);
          }
          gfx::Rect arrow{223, 216, 233, 237};
          look.draw_arrow_shape(context, arrow, text,
                                look::ArrowDirection::right, {}, menu_tint);
          look.draw_menu_item_mark(context, {2, 100, 24, 121}, text,
                                   ControlState::disabled);
          look.draw_menu_item_mark(context, {2, 130, 24, 151}, text, {});
        });
  };
  const test::Image menu = draw_menu(false);
  EXPECT_EQ(picture(menu, {0, 0, 4, 3}), "WWWW\nWppp\nWppp\n");
  EXPECT_EQ(picture(menu, {230, 351, 238, 357}),
            "ppppppd#\n"
            "ppppppd#\n"
            "ppppppd#\n"
            "ppppppd#\n"
            "ddddddd#\n"
            "########\n");
  EXPECT_EQ(picture(menu, {6, 106, 20, 115}),
            "ppppppttpppppp\n"
            "pppppttttppppp\n"
            "ppppttttttpppp\n"
            "pppttttttttppp\n"
            "ppttttttttttpp\n"
            "pppttttttttppp\n"
            "ppppttttttpppp\n"
            "pppppttttppppp\n"
            "ppppppttpppppp\n");
  EXPECT_EQ(count(pattern(menu, {6, 130, 20, 151}, black)), 50);
  // that of an item that is not chosen is a pixel higher in the original
  EXPECT_EQ(picture(menu, {221, 216, 238, 237}),
            "pppppppppppppppd#\n"
            "pppppppppppppppd#\n"
            "pppppppppppppppd#\n"
            "pppppppppppppppd#\n"
            "pppppppppppppppd#\n"
            "pppppppppppppppd#\n"
            "pppp#ppppppppppd#\n"
            "pppp##pppppppppd#\n"
            "pppp###ppppppppd#\n"
            "pppp####pppppppd#\n"
            "pppp#####ppppppd#\n"
            "pppp####pppppppd#\n"
            "pppp###ppppppppd#\n"
            "pppp##pppppppppd#\n"
            "pppp#ppppppppppd#\n"
            "pppppppppppppppd#\n"
            "pppppppppppppppd#\n"
            "pppppppppppppppd#\n"
            "pppppppppppppppd#\n"
            "pppppppppppppppd#\n"
            "pppppppppppppppd#\n");
  const test::Image open = draw_menu(true);
  EXPECT_EQ(picture(open, {0, 215, 14, 238}),
            "Wppppppppppppp\n"
            "Wpdddddddddddd\n"
            "WpdFFFFFFFFFFF\n"
            "WpdFFFFFFFFFFF\n"
            "WpdFFFFFFFFFFF\n"
            "WpdFFFFFFFFFFF\n"
            "WpdFFFFFFFFFFF\n"
            "WpdFFFFFFFFFFF\n"
            "WpdFFFFFFFFFFF\n"
            "WpdFFFFFFFFFFF\n"
            "WpdFFFFFFFFFFF\n"
            "WpdFFFFFFFFFFF\n"
            "WpdFFFFFFFFFFF\n"
            "WpdFFFFFFFFFFF\n"
            "WpdFFFFFFFFFFF\n"
            "WpdFFFFFFFFFFF\n"
            "WpdFFFFFFFFFFF\n"
            "WpdFFFFFFFFFFF\n"
            "WpdFFFFFFFFFFF\n"
            "WpdFFFFFFFFFFF\n"
            "WpdFFFFFFFFFFF\n"
            "WppWWWWWWWWWWW\n"
            "Wppppppppppppp\n");
  // the submenu covers the edge of the original's menu
  EXPECT_EQ(picture(open, {218, 216, 235, 237}),
            "ddddddddddddddddp\n"
            "FFFFFFFFFFFFFFFFW\n"
            "FFFFFFFFFFFFFFFFW\n"
            "FFFFFFFFFFFFFFFFW\n"
            "FFFFFFFFFFFFFFFFW\n"
            "FFFFFFFFFFFFFFFFW\n"
            "FFFFFFF#FFFFFFFFW\n"
            "FFFFFFF##FFFFFFFW\n"
            "FFFFFFF###FFFFFFW\n"
            "FFFFFFF####FFFFFW\n"
            "FFFFFFF#####FFFFW\n"
            "FFFFFFF####FFFFFW\n"
            "FFFFFFF###FFFFFFW\n"
            "FFFFFFF##FFFFFFFW\n"
            "FFFFFFF#FFFFFFFFW\n"
            "FFFFFFFFFFFFFFFFW\n"
            "FFFFFFFFFFFFFFFFW\n"
            "FFFFFFFFFFFFFFFFW\n"
            "FFFFFFFFFFFFFFFFW\n"
            "FFFFFFFFFFFFFFFFW\n"
            "WWWWWWWWWWWWWWWWW\n");
  const auto look = icewmlook::create_icewm_look();
  EXPECT_EQ(look->menu_bar_item_text_color(icewmlook::icewm_palette(false)),
            color(0x000000));
  EXPECT_EQ(look->menu_bar_item_text_color(icewmlook::icewm_palette(true)),
            color(0xFFFFFF));
  EXPECT_EQ(look->menu_shadow_insets(), look::Insets{});
}

TEST(IceWMLookTest, DropDownsHaveAnArrow) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 25 at rest, under
  //   the mouse, with the focus and disabled.
  // Success criteria: a button's edges, and at its right the arrow of a scroll
  //   bar behind a rule; gray with a light copy when disabled; the mouse
  //   changes nothing; the dots of the focus beside its line, where NewGUI
  //   leaves them visible.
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
  const test::Image rest = field({});
  EXPECT_EQ(picture(rest, {0, 0, 3, 3}), "WWW\nWpp\nWpp\n");
  EXPECT_EQ(picture(rest, {58, 3, 80, 22}),
            "ppppppppppppppppppppd#\n"
            "ppdWppppppppppppppppd#\n"
            "ppdWppppppppppppppppd#\n"
            "ppdWppppppppppppppppd#\n"
            "ppdWppppppppppppppppd#\n"
            "ppdWppppppppppppppppd#\n"
            "ppdWppppppppppppppppd#\n"
            "ppdWpppp#######pppppd#\n"
            "ppdWppppp#####ppppppd#\n"
            "ppdWpppppp###pppppppd#\n"
            "ppdWppppppp#ppppppppd#\n"
            "ppdWppppppppppppppppd#\n"
            "ppdWppppppppppppppppd#\n"
            "ppdWppppppppppppppppd#\n"
            "ppdWppppppppppppppppd#\n"
            "ppdWppppppppppppppppd#\n"
            "ppdWppppppppppppppppd#\n"
            "ppdWppppppppppppppppd#\n"
            "ppppppppppppppppppppd#\n");
  const gfx::Rect whole{0, 0, 80, 25};
  EXPECT_EQ(picture(field(ControlState::hover), whole), picture(rest, whole));
  const test::Image disabled = field(ControlState::disabled);
  EXPECT_EQ(count(pattern(disabled, {62, 3, 78, 22}, black)), 0);
  EXPECT_EQ(count(pattern(disabled, {62, 3, 78, 22}, gray)), 16);
  EXPECT_EQ(picture(field(ControlState::focused), {0, 2, 4, 7}),
            "Wppp\n"
            "W#pp\n"
            "Wppp\n"
            "W#pp\n"
            "Wppp\n");
}

TEST(IceWMLookTest, SpinnersHaveAButtonAboveTheOther) {
  // What is tested: whether the look has a stepper; both buttons at rest, under
  //   the mouse, held as NewGUI's spinner says it (activated) and disabled.
  // Success criteria: it has; a button each, sunk while held; the arrow is gray
  //   with a light copy when disabled.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  EXPECT_TRUE(icewmlook::create_icewm_look()->has_stepper());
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
            "WWWWWWWWWWW#\n"
            "Wpppppppppd#\n"
            "Wpppppppppd#\n"
            "Wpppppppppd#\n"
            "Wpppp#ppppd#\n"
            "Wppp###pppd#\n"
            "Wpp#####ppd#\n"
            "Wpppppppppd#\n"
            "Wpppppppppd#\n"
            "Wdddddddddd#\n"
            "############\n");
  EXPECT_EQ(picture(button_of(ControlState::activated, down), lower),
            "############\n"
            "#ddddddddddW\n"
            "#dpppppppppW\n"
            "#dpppppppppW\n"
            "#dp#####pppW\n"
            "#dpp###ppppW\n"
            "#dppp#pppppW\n"
            "#dpppppppppW\n"
            "#dpppppppppW\n"
            "#dpppppppppW\n"
            "#dpppppppppW\n"
            "#WWWWWWWWWWW\n");
  EXPECT_EQ(picture(button_of(ControlState::hover, up), upper),
            picture(button_of({}, up), upper));
  const test::Image disabled = button_of(ControlState::disabled, down);
  EXPECT_EQ(count(pattern(disabled, {1, 1, 10, 10}, gray)), 9);
  EXPECT_EQ(count(pattern(disabled, {1, 1, 10, 10}, white)), 5);
}

TEST(IceWMLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 80 x 23 in its states and
  //   both variants, and the backgrounds the look names for its text and for
  //   selected text.
  // Success criteria: a sunk white box with a line of its own, which neither
  // the
  //   mouse, the focus nor the state changes; red when invalid; the background
  //   named is the one drawn; text can be read on the selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text.
  const auto look = icewmlook::create_icewm_look();
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    Rgba8 inside{};
  };
  const look::Palette light = icewmlook::icewm_palette(false);
  for (const Case& check :
       {Case{.name = "rest", .flags = {}, .inside = white},
        Case{.name = "hover", .flags = ControlState::hover, .inside = white},
        Case{.name = "focus", .flags = ControlState::focused, .inside = white},
        Case{.name = "disabled",
             .flags = ControlState::disabled,
             .inside = white}}) {
    SCOPED_TRACE(check.name);
    const test::Image image =
        drawn(80, 23,
              [&](const look::ControlLook& given, look::DrawContext& context,
                  gfx::Rect& rect) {
                given.draw_text_control_border(context, rect, {}, check.flags);
              });
    EXPECT_EQ(picture(image, {0, 0, 3, 3}), "ddd\ndWW\ndWW\n");
    EXPECT_EQ(picture(image, {77, 0, 80, 3}), "ddp\nWWW\nWWW\n");
    EXPECT_EQ(picture(image, {0, 20, 3, 23}), "dWW\ndWW\npWW\n");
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
    const look::Palette palette = icewmlook::icewm_palette(dark);
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_GT(std::fabs(seen(*selection) -
                        seen(palette.get(ColorRole::document_text))),
              0.4F);
  }
}

TEST(IceWMLookTest, FramesGroupsAndLists) {
  // What is tested: the frame of a group of 60 x 40 and its inside; that of a
  //   scroll view at rest and with the focus.
  // Success criteria: a dark line and a light one inside it around a group,
  // with
  //   room within; a sunk line around a list, with dots inside it when it has
  //   the focus.
  // Why it matters: NewGUI marks the chosen row alike with and without the
  //   focus; without the dots one could not see where the arrow keys go.
  gfx::Rect inside{};
  const test::Image group =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  EXPECT_EQ(picture(group, {57, 37, 60, 40}),
            "pWd\n"
            "WWd\n"
            "ddd\n");
  EXPECT_EQ(picture(group, {0, 37, 3, 40}),
            "dWp\n"
            "dWW\n"
            "ddd\n");
  EXPECT_EQ(picture(group, {57, 0, 60, 3}), "ddd\nWWd\npWd\n");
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
            "ddd\nd#p\ndpp\n");
}

TEST(IceWMLookTest, SplittersHaveAGrip) {
  // What is tested: the splitter of a split view beside each other, 7 x 80,
  //   and of one above each other, 80 x 7; a short one and one of a single
  //   pixel.
  // Success criteria: the grip of a scroll bar's handle in the middle, six dark
  //   lines across with a light one beside each, and nothing else; none where
  //   there is not enough room.
  // Why it matters: the grip is all that shows that one can take it.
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
  EXPECT_EQ(picture(splitter(7, 80), {0, 32, 7, 46}),
            "ppppppp\n"
            "pdddddp\n"
            "pWWWWWp\n"
            "pdddddp\n"
            "pWWWWWp\n"
            "pdddddp\n"
            "pWWWWWp\n"
            "pdddddp\n"
            "pWWWWWp\n"
            "pdddddp\n"
            "pWWWWWp\n"
            "pdddddp\n"
            "pWWWWWp\n"
            "ppppppp\n");
  EXPECT_EQ(picture(splitter(80, 7), {31, 0, 45, 2}),
            "pppppppppppppp\n"
            "pdWdWdWdWdWdWp\n");
  EXPECT_EQ(count(pattern(splitter(7, 80), {0, 0, 7, 80}, line)), 30);
  EXPECT_EQ(count(pattern(splitter(7, 12), {0, 0, 7, 12}, paper)), 84);
  EXPECT_EQ(count(pattern(splitter(1, 80), {0, 0, 1, 80}, paper)), 80);
}

TEST(IceWMLookTest, LabelsHaveOneWeightAndTheSystemsFont) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: no label is bold, the titles have the color of the ink;
  //   the look wants the desktop's font.
  // Why it matters: without the font of its settings a program stands out on
  //   the desktop.
  const auto look = icewmlook::create_icewm_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(icewmlook::icewm_palette(false)),
            color(0x000000));
  EXPECT_EQ(look->column_title_text_color(icewmlook::icewm_palette(true)),
            color(0xE6E6E6));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(IceWMLookTest, FillsTheChosenRow) {
  // What is tested: a row of 100 x 21 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest, under the mouse and pressed; the
  //   arrow of a closed and an open row.
  // Success criteria: the accent from edge to edge with text that can be read;
  //   the mouse marks nothing; column titles are buttons; the arrows are those
  //   of a submenu.
  // Why it matters: the selection is what the next command acts on.
  const auto look = icewmlook::create_icewm_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const bool dark : {false, true}) {
    const look::Palette palette = icewmlook::icewm_palette(dark);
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
      EXPECT_TRUE(is_near(row(selected).at(0, 0), dark ? dark_chosen : chosen));
      EXPECT_TRUE(
          is_near(row(selected).at(99, 20), dark ? dark_chosen : chosen));
      EXPECT_EQ(row(ControlState::hover).at(50, 10), row({}).at(50, 10));
      EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
                color(dark ? 0xFFFFFF : 0x000000));
      EXPECT_EQ(look->list_item_text_color(palette, {}, kind),
                color(dark ? 0xE6E6E6 : 0x000000));
      EXPECT_EQ(look->list_background(palette, kind),
                color(dark ? 0x3C3A3A : 0xDCD9D9));
    }
  }
  const auto title = [](ControlStateFlags flags) {
    return drawn(80, 25,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_column_title_background(context, rect, {}, flags);
                 });
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover)}) {
    EXPECT_EQ(picture(title(flags), {0, 0, 3, 3}), "WWW\nWpp\nWpp\n");
    EXPECT_EQ(picture(title(flags), {77, 22, 80, 25}), "pd#\ndd#\n###\n");
  }
  EXPECT_EQ(picture(title(ControlState::clicked), {0, 0, 3, 3}),
            "###\n#dd\n#dp\n");
  const auto latch = [](bool open) {
    return drawn(9, 9,
                 [open](const look::ControlLook& given,
                        look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_list_latch(context, rect, {}, open, {},
                                         look::ListKind::outline);
                 });
  };
  EXPECT_EQ(pattern(latch(true), {0, 2, 9, 7}, black),
            "#########\n.#######.\n..#####..\n...###...\n....#....\n");
  EXPECT_EQ(pattern(latch(false), {2, 0, 7, 9}, black),
            "#....\n##...\n###..\n####.\n#####\n####.\n###..\n##...\n#....\n");
}

TEST(IceWMLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: a line of the font and 8 pixels for buttons and
  //   drop-downs and at least 8 for text fields; the marks and the switch are
  //   17 and 40 x 16 times the font's size over 12, rounded.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = icewmlook::create_icewm_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const text::FontHeight font = system.height(text::FontRole::plain);
  const float text_line = std::ceil(font.ascent + font.descent + font.leading);
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), text_line + 8);
  EXPECT_EQ(height(look::ControlKind::menu_field), text_line + 8);
  EXPECT_GE(height(look::ControlKind::text_control), text_line + 8);
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(17 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(40 * factor), std::round(16 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 1);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(IceWMLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = icewmlook::create_icewm_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = icewmlook::icewm_palette(false);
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

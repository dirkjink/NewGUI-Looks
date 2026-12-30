// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowmakerlook/windowmaker_look.hpp>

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
  const look::Palette palette = windowmakerlook::windowmaker_palette(dark);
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
  draw(*windowmakerlook::create_windowmaker_look(), context, rect);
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

// The colors measured with Window Maker in Debian 3.1
// (docs/windowmaker-look.md, "Colors" and "Shades").
constexpr Rgba8 paper = rgb(0xAEAAAE);
constexpr Rgba8 dark_edge = rgb(0x515551);
constexpr Rgba8 groove = rgb(0x808080);
constexpr Rgba8 dark_light = rgb(0x6E6C6E);

// The names of the measured colors in the patterns of picture(). Those with
// more than one row are the original's own pixels (docs/windowmaker-look.md,
// "Measuring again"); its pattern of every other pixel is the color between
// the two, 'g'.
constexpr std::array<std::pair<char, Rgba8>, 7> names{{{'#', black},
                                                       {'W', white},
                                                       {'p', paper},
                                                       {'d', dark_edge},
                                                       {'g', groove},
                                                       {'t', rgb(0x848484)},
                                                       {'l', rgb(0xD9D9D9)}}};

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
      80, 24,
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

TEST(WindowMakerLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_windowmaker_look() twice in one registry, and
  // find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "windowmaker", the name
  //   "Window Maker" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(windowmakerlook::register_windowmaker_look(registry).has_value());
  const auto again = windowmakerlook::register_windowmaker_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found = registry.find(windowmakerlook::windowmaker_look_id,
                                   gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "windowmaker");
  EXPECT_EQ(info.display_name, "Window Maker");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(WindowMakerLookTest, HasItsMeasuredColors) {
  // What is tested: windowmaker_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors in the light variant; in both, text
  //   can be read on what it stands on; the look supplies the same.
  // Why it matters: the colors are most of what one knows a look by; NewGUI
  //   writes menu bars and drop-downs in the color of the menus' items, which
  //   on a dark window must not be black.
  using enum ColorRole;
  const look::Palette light = windowmakerlook::windowmaker_palette(false);
  struct Role {
    ColorRole role = ColorRole::panel_background;
    Rgba8 expected{};
  };
  for (const Role& check :
       {Role{.role = panel_background, .expected = paper},
        Role{.role = menu_background, .expected = rgb(0xC6B9AE)},
        Role{.role = panel_text, .expected = black},
        Role{.role = list_background, .expected = paper},
        Role{.role = document_background, .expected = white},
        Role{.role = list_selected_background, .expected = white},
        Role{.role = list_selected_item_text, .expected = black},
        Role{.role = menu_selected_background, .expected = white},
        Role{.role = window_tab, .expected = rgb(0x850B22)},
        Role{.role = window_text, .expected = white},
        Role{.role = window_inactive_tab, .expected = rgb(0xC6B9AE)},
        Role{.role = window_inactive_text, .expected = black},
        Role{.role = window_border, .expected = black},
        Role{.role = status_bar, .expected = dark_edge},
        Role{.role = tool_tip_background, .expected = white}}) {
    EXPECT_TRUE(is_near(pixel(light.get(check.role)), check.expected))
        << static_cast<int>(check.role);
  }
  struct Pair {
    ColorRole text;
    ColorRole below;
  };
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const look::Palette palette = windowmakerlook::windowmaker_palette(dark);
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
        windowmakerlook::create_windowmaker_look()->colors(dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(WindowMakerLookTest, FollowsTheAccent) {
  // What is tested: windowmaker_palette() with a green, a yellow and an invalid
  //   accent.
  // Success criteria: the title bar and progress bars are the accent; windows
  //   and what is chosen keep their colors; a title on yellow is black; the
  //   invalid color (a NaN) gives the look's own.
  // Why it matters: white on yellow cannot be read, and a NaN would draw
  //   nothing.
  const gfx::Color accent = color(0x4E9A06);
  const look::Palette palette =
      windowmakerlook::windowmaker_palette(false, accent);
  for (const ColorRole role : {ColorRole::window_tab, ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xAEAAAE));
  for (const ColorRole role : {ColorRole::list_selected_background,
                               ColorRole::menu_selected_background}) {
    EXPECT_EQ(palette.get(role), color(0xFFFFFF)) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::window_text), color(0xFFFFFF));
  EXPECT_EQ(windowmakerlook::windowmaker_palette(false, color(0xFFE000))
                .get(ColorRole::window_text),
            color(0x000000));
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  const look::Palette own = windowmakerlook::windowmaker_palette(false, broken);
  EXPECT_EQ(own.get(ColorRole::window_tab), color(0x850B22));
  EXPECT_EQ(own.get(ColorRole::status_bar), color(0x515551));
}

TEST(WindowMakerLookTest, DrawsButtonsAsMeasured) {
  // What is tested: the upper left and the lower right corner of a button of
  //   80 x 24 in every state.
  // Success criteria: the pixels of the original: at rest and under the mouse a
  //   white line above and at the left, a dark and a black one on the other
  //   sides; pressed white in a black and a white line; on white in two lines
  //   at every side; pressed while on in the color of the window; the default
  //   button has a black line around it.
  // Why it matters: the edges tell a button from the window, and white is the
  //   only sign of what is on.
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
       .upper = "WWWW\n"
                "Wppp\n"
                "Wppp\n"
                "Wppp\n",
       .lower = "ppd#\n"
                "ppd#\n"
                "ddd#\n"
                "####\n"},
      {.name = "hover",
       .flags = ControlState::hover,
       .upper = "WWWW\n"
                "Wppp\n"
                "Wppp\n"
                "Wppp\n",
       .lower = "ppd#\n"
                "ppd#\n"
                "ddd#\n"
                "####\n"},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .upper = "####\n"
                "#WWW\n"
                "#WWW\n"
                "#WWW\n",
       .lower = "WWWW\n"
                "WWWW\n"
                "WWWW\n"
                "WWWW\n"},
      {.name = "on",
       .flags = ControlState::activated,
       .upper = "dddd\n"
                "d###\n"
                "d#WW\n"
                "d#WW\n",
       .lower = "WWpW\n"
                "WWpW\n"
                "pppW\n"
                "WWWW\n"},
      {.name = "on, pressed",
       .flags =
           ControlStateFlags(ControlState::activated) | ControlState::clicked,
       .upper = "####\n"
                "#ppp\n"
                "#ppp\n"
                "#ppp\n",
       .lower = "pppW\n"
                "pppW\n"
                "pppW\n"
                "WWWW\n"},
      {.name = "on, disabled",
       .flags =
           ControlStateFlags(ControlState::activated) | ControlState::disabled,
       .upper = "dddd\n"
                "d###\n"
                "d#WW\n"
                "d#WW\n",
       .lower = "WWpW\n"
                "WWpW\n"
                "pppW\n"
                "WWWW\n"},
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
    EXPECT_EQ(picture(image, {0, 0, 4, 4}), check.upper);
    EXPECT_EQ(picture(image, {76, 20, 80, 24}), check.lower);
  }
}

TEST(WindowMakerLookTest, DotsTheFocus) {
  // What is tested: the left end of a button with the focus, at rest and
  //   pressed, and the dots of one in dark windows and of a disabled one.
  // Success criteria: every other pixel of a line inside its edges is dark, a
  //   pixel further to the lower right when pressed; in dark windows a light
  //   color; none when disabled.
  // Why it matters: Window Maker shows no focus; whoever works with the
  //   keyboard sees only by the dots which button the space bar presses.
  EXPECT_EQ(picture(button(ControlState::focused), {0, 0, 9, 7}),
            "WWWWWWWWW\n"
            "Wpppppppp\n"
            "Wpppppppp\n"
            "Wpp#p#p#p\n"
            "Wpppppppp\n"
            "Wpp#ppppp\n"
            "Wpppppppp\n");
  EXPECT_EQ(picture(button(ControlStateFlags(ControlState::focused) |
                           ControlState::clicked),
                    {0, 0, 9, 7}),
            "#########\n"
            "#WWWWWWWW\n"
            "#WWWWWWWW\n"
            "#WWWWWWWW\n"
            "#WWW#W#W#\n"
            "#WWWWWWWW\n"
            "#WWW#WWWW\n");
  const test::Image dark = button(ControlState::focused, true);
  EXPECT_EQ(count(pattern(dark, {0, 3, 80, 4}, rgb(0xE8E8E8))), 37);
  const test::Image disabled =
      button(ControlStateFlags(ControlState::focused) | ControlState::disabled);
  EXPECT_EQ(count(pattern(disabled, {1, 1, 78, 22}, black)), 0);
}

TEST(WindowMakerLookTest, FlatButtonsRiseUnderTheMouse) {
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
            "###\n#WW\n#WW\n");
  EXPECT_EQ(picture(button(flat | ControlState::activated), {0, 0, 3, 3}),
            "ddd\nd##\nd#W\n");
}

TEST(WindowMakerLookTest, WritesLabelsInTheColorOfTheState) {
  // What is tested: the colors and places a label is written in, the
  //   application's color being the text's: at rest, on, under the mouse and
  //   disabled; and one without a color of the application, as that of a check
  //   box, under the mouse; both pressed.
  // Success criteria: once, in the text's color or, disabled, in the dark gray;
  //   that of a pressed button is a pixel further to the lower right, that of a
  //   check box is not.
  // Why it matters: the gray is all that tells a disabled label.
  const OneGlyphText text;
  struct Written {
    Rgba8 color{};
    gfx::Point origin{};
  };
  const auto label = [&text](ControlStateFlags flags, bool is_button = true) {
    const look::Palette palette = windowmakerlook::windowmaker_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color given = palette.get(ColorRole::control_text);
    windowmakerlook::create_windowmaker_look()->draw_label(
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
  const std::vector<Written> disabled = label(ControlState::disabled);
  ASSERT_EQ(disabled.size(), 1U);
  EXPECT_TRUE(is_near(disabled.front().color, dark_edge));
}

test::Image mark(bool radio, ControlStateFlags flags, bool dark = false) {
  return drawn(
      20, 20,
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

TEST(WindowMakerLookTest, MarksWhatIsChecked) {
  // What is tested: a check box and a radio button in their room of 20 x 20
  //   off, on, under the mouse, pressed and disabled, and a check box in
  //   between; and in dark windows.
  // Success criteria: the pixels of the original, in which a sign that is
  //   pressed looks as if it were on and the mouse and being disabled change
  //   nothing; in between a bar like the check mark; in dark windows the marks
  //   are light.
  // Why it matters: the check mark and the disk are all that is on.
  const ControlStateFlags on = ControlState::activated;
  const ControlStateFlags disabled = ControlState::disabled;
  const gfx::Rect box{2, 2, 18, 18};
  const std::string empty =
      "WWWWWWWWWWWWWWWd\n"
      "Wpppppppppppppd#\n"
      "Wpppppppppppppd#\n"
      "Wpppppppppppppd#\n"
      "Wpppppppppppppd#\n"
      "Wpppppppppppppd#\n"
      "Wpppppppppppppd#\n"
      "Wpppppppppppppd#\n"
      "Wpppppppppppppd#\n"
      "Wpppppppppppppd#\n"
      "Wpppppppppppppd#\n"
      "Wpppppppppppppd#\n"
      "Wpppppppppppppd#\n"
      "Wpppppppppppppd#\n"
      "Wdddddddddddddd#\n"
      "d###############\n";
  const std::string checked =
      "WWWWWWWWWWWWWWWd\n"
      "Wpppppppppppppd#\n"
      "WpppppppppppWpd#\n"
      "WppppppppppW#pd#\n"
      "WpppppppppW#dpd#\n"
      "WppppppppW#dppd#\n"
      "WpppW#ppW#dpppd#\n"
      "WpppW#dW#dppppd#\n"
      "WpppWdW#dpppppd#\n"
      "WpppWW#dppppppd#\n"
      "WpppW#dpppppppd#\n"
      "Wppp#dppppppppd#\n"
      "Wpppppppppppppd#\n"
      "Wpppppppppppppd#\n"
      "Wdddddddddddddd#\n"
      "d###############\n";
  EXPECT_EQ(picture(mark(false, {}), box), empty);
  EXPECT_EQ(picture(mark(false, disabled), box), empty);
  EXPECT_EQ(picture(mark(false, on), box), checked);
  EXPECT_EQ(picture(mark(false, on | disabled), box), checked);
  EXPECT_EQ(picture(mark(false, ControlState::clicked), box), checked);
  EXPECT_EQ(
      picture(mark(false, ControlState::partially_activated), {4, 7, 16, 12}),
      "ppWWWWWWWWWp\n"
      "ppW#######dp\n"
      "ppdddddddddp\n"
      "pppppppppppp\n"
      "pppppppppppp\n");
  const gfx::Rect round{2, 2, 17, 17};
  const std::string off =
      "pppppdddddppppp\n"
      "pppdd#####ddppp\n"
      "ppd##pppppppdpp\n"
      "pd#dppppppppppp\n"
      "pd#pppppppppppp\n"
      "d#ppppppppppppW\n"
      "d#ppppppppppppW\n"
      "d#ppppppppppppW\n"
      "d#ppppppppppppW\n"
      "d#ppppppppppppW\n"
      "pddppppppppppWp\n"
      "pdpppppppppppWp\n"
      "ppdpppppppppWpp\n"
      "ppppWpppppWWppp\n"
      "pppppWWWWWppppp\n";
  const std::string chosen =
      "pppppdddddppppp\n"
      "pppdd#####ddppp\n"
      "ppd##pppppdpdpp\n"
      "pd#dppWWWWppppp\n"
      "pd#pWWWWWWWWppp\n"
      "d#ppWWWWWWWWppW\n"
      "d#pWWWWWWWWWWpW\n"
      "d#pWWWWWWWWWWpW\n"
      "d#pWWWWWWWWWWpW\n"
      "d#pWWWWWWWWWWpW\n"
      "pddpWWWWWWWWpWp\n"
      "pdppWWWWWWWWpWp\n"
      "ppdpppWWWWppWpp\n"
      "ppppWpppppWWppp\n"
      "pppppWWWWWppppp\n";
  EXPECT_EQ(picture(mark(true, {}), round), off);
  EXPECT_EQ(picture(mark(true, disabled), round), off);
  EXPECT_EQ(picture(mark(true, on), round), chosen);
  EXPECT_EQ(picture(mark(true, ControlState::clicked), round), chosen);
  for (const bool radio : {false, true}) {
    EXPECT_EQ(picture(mark(radio, ControlState::hover), {0, 0, 20, 20}),
              picture(mark(radio, {}), {0, 0, 20, 20}));
    EXPECT_GT(
        count(pattern(mark(radio, on, true), {0, 0, 20, 20}, rgb(0xE8E8E8))),
        7);
  }
}

TEST(WindowMakerLookTest, MarksTheFocusOfCheckBoxes) {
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
        for (std::int32_t i = 0; i < 20 * 20; i++) {
          const int step = std::abs(with.at(i % 20, i / 20).g -
                                    without.at(i % 20, i / 20).g);
          differing += step > 40 ? 1 : 0;
        }
        EXPECT_GT(differing, 5) << dark << radio;
      }
    }
  }
}

TEST(WindowMakerLookTest, DrawsTheIconOfAToolButton) {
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

TEST(WindowMakerLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 40 x 16, off, on, and on but disabled.
  // Success criteria: the groove and the handle of a slider: off, the handle is
  //   in the left half; on, it is in the right half and the rest has the color
  //   of progress bars; the window's when disabled.
  // Why it matters: NewGUI has this control and Window Maker has not; it must
  //   be understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(40, 16,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const ControlStateFlags on = ControlState::activated;
  EXPECT_EQ(picture(toggle({}), {0, 3, 4, 4}), "#WWp\n");
  EXPECT_EQ(picture(toggle({}), {16, 3, 24, 4}), "ppd#gggg\n");
  EXPECT_EQ(picture(toggle({}), {36, 3, 40, 4}), "gggW\n");
  EXPECT_EQ(picture(toggle(on), {0, 3, 4, 4}), "#ddd\n");
  EXPECT_EQ(picture(toggle(on), {18, 3, 22, 4}), "ddWW\n");
  EXPECT_EQ(picture(toggle(on), {36, 3, 40, 4}), "pd#W\n");
  EXPECT_EQ(picture(toggle(on | ControlState::disabled), {18, 3, 22, 4}),
            "ppWW\n");
}

TEST(WindowMakerLookTest, FillsProgressBarsInTheAccent) {
  // What is tested: a progress bar of 140 x 16 filled to 40 percent in the
  //   palette's color and in a color of the application, and one that has not
  //   begun.
  // Success criteria: the pixels of the original: a sunk box, filled halfway
  //   between the color of the window and that of progress bars, up to a black
  //   line, with marks as on a ruler; the application's color takes the place
  //   of the palette's.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position, std::uint32_t bar) {
    return drawn(140, 16,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(bar),
                                        position);
                 });
  };
  const test::Image image = progress(56, 0x515551);
  EXPECT_EQ(picture(image, {0, 0, 5, 5}),
            "ddddd\n"
            "d####\n"
            "d#ggg\n"
            "d#ggg\n"
            "d#ggg\n");
  EXPECT_EQ(picture(image, {52, 0, 62, 10}),
            "dddddddddd\n"
            "##########\n"
            "gggg#ppppp\n"
            "gggg#ppppp\n"
            "gggg#ppppp\n"
            "gggg#ppppp\n"
            "gggg#ppppp\n"
            "gggg#ppppp\n"
            "gggg#ppppp\n"
            "gggg#ppppp\n");
  EXPECT_EQ(picture(image, {57, 9, 140, 16}),
            "pppppppppppppdpppppppppppppdppppppppppppdpppppppppppppdppppppppppp"
            "ppdppppppppppppdW\n"
            "pppppppppppppdpppppppppppppdppppppppppppdpppppppppppppdppppppppppp"
            "ppdppppppppppppdW\n"
            "ppppppdppppppdppppppdppppppdppppppdpppppdppppppdppppppdppppppdpppp"
            "ppdppppppdpppppdW\n"
            "ppppppdppppppdppppppdppppppdppppppdpppppdppppppdppppppdppppppdpppp"
            "ppdppppppdpppppdW\n"
            "ppppppdppppppdppppppdppppppdppppppdpppppdppppppdppppppdppppppdpppp"
            "ppdppppppdpppppdW\n"
            "pppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppp"
            "ppppppppppppppppW\n"
            "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW"
            "WWWWWWWWWWWWWWWWW\n");
  EXPECT_TRUE(is_near(progress(56, 0x4E9A06).at(20, 3), rgb(0x7EA25A)));
  EXPECT_EQ(count(pattern(progress(0, 0x515551), {2, 2, 138, 8}, paper)),
            136 * 6);
}

TEST(WindowMakerLookTest, DrawsSliders) {
  // What is tested: a slider's bar that NewGUI makes 7 thick in a view of
  //   100 x 30, with one color and with two at 40 percent, in both directions;
  //   the size of the thumb, and the thumb at rest, under the mouse, held and
  //   disabled, in both directions.
  // Success criteria: the pixels of the original: a groove 16 thick whatever
  //   NewGUI gives, of one color unless the application gives two, filled from
  //   below when upright; a thumb of 19 x 14 at a font of 12, along the groove,
  //   with a line across, the same under the mouse, held and disabled; with the
  //   focus it has dots.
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
  EXPECT_EQ(picture(one, {0, 7, 5, 23}),
            "#####\n"
            "#gggg\n"
            "#gggg\n"
            "#gggg\n"
            "#gggg\n"
            "#gggg\n"
            "#gggg\n"
            "#gggg\n"
            "#gggg\n"
            "#gggg\n"
            "#gggg\n"
            "#gggg\n"
            "#gggg\n"
            "#gggg\n"
            "#gggg\n"
            "WWWWW\n");
  EXPECT_EQ(picture(one, {95, 7, 100, 23}),
            "####W\n"
            "ggggW\n"
            "ggggW\n"
            "ggggW\n"
            "ggggW\n"
            "ggggW\n"
            "ggggW\n"
            "ggggW\n"
            "ggggW\n"
            "ggggW\n"
            "ggggW\n"
            "ggggW\n"
            "ggggW\n"
            "ggggW\n"
            "ggggW\n"
            "WWWWW\n");
  const Rgba8 green = rgb(0x00FF00);
  EXPECT_TRUE(is_near(slider(across, true).at(20, 12), green));
  EXPECT_TRUE(is_near(slider(across, true).at(60, 12), groove));
  EXPECT_TRUE(is_near(slider(upright, true).at(12, 62), green));
  EXPECT_TRUE(is_near(slider(upright, true).at(12, 40), groove));

  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto look = windowmakerlook::create_windowmaker_look();
  const gfx::Size size{std::round(19 * factor), std::round(14 * factor)};
  EXPECT_EQ(look->slider_thumb_size(system, across), size);
  EXPECT_EQ(look->slider_thumb_size(system, upright),
            (gfx::Size{size.h, size.w}));
  const auto thumb = [&](ControlStateFlags flags,
                         layout::Orientation orientation) {
    const bool level = orientation == layout::Orientation::horizontal;
    return drawn(level ? 19 : 14, level ? 14 : 19,
                 [=](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                   given.draw_slider_thumb(context, rect, {}, flags,
                                           orientation);
                 });
  };
  // the original leaves a pixel out where the line across meets the edge
  const gfx::Rect whole{0, 0, 19, 12};
  const test::Image rest = thumb({}, across);
  EXPECT_EQ(picture(rest, whole),
            "WWWWWWWWWWWWWWWWWd#\n"
            "WWppppppdWpppppppd#\n"
            "WWppppppdWpppppppd#\n"
            "WWppppppdWpppppppd#\n"
            "WWppppppdWpppppppd#\n"
            "WWppppppdWpppppppd#\n"
            "WWppppppdWpppppppd#\n"
            "WWppppppdWpppppppd#\n"
            "WWppppppdWpppppppd#\n"
            "WWppppppdWpppppppd#\n"
            "WWppppppdWpppppppd#\n"
            "WWppppppdWpppppppd#\n");
  EXPECT_EQ(picture(thumb({}, upright), {0, 0, 14, 9}),
            "WWWWWWWWWWWWW#\n"
            "WWppppppppppd#\n"
            "WWppppppppppd#\n"
            "WWppppppppppd#\n"
            "WWppppppppppd#\n"
            "WWppppppppppd#\n"
            "WWppppppppppd#\n"
            "WWppppppppppd#\n"
            "Wdddddddddddd#\n");
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked, ControlState::disabled}) {
    EXPECT_EQ(picture(thumb(state, across), whole), picture(rest, whole));
  }
  EXPECT_EQ(picture(thumb(ControlState::focused, across), {0, 3, 8, 4}),
            "WWp#p#p#\n");
}

TEST(WindowMakerLookTest, TabsOpenToTheirPage) {
  // What is tested: the selected and another tab of 60 x 17 above their page,
  //   and those of 40 x 40 at the other sides, in the bar the look draws.
  // Success criteria: above the page the pixels of the original: sides that
  //   lean outwards, the selected one in the color of the page and open to it,
  //   the other darker on the page's line; at the other sides boxes, of which
  //   the selected one is open to the page too.
  // Why it matters: tabs can be at any side of their page; a line in between
  //   would cut the selected tab from what it belongs to.
  const auto tab = [](look::Border side, bool selected,
                      ControlStateFlags flags = {}) {
    const bool above = side == look::Border::top;
    return drawn(above ? 60 : 40, above ? 17 : 40,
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
  const test::Image chosen = tab(look::Border::top, true);
  EXPECT_EQ(picture(chosen, {0, 0, 12, 17}),
            "ppppppppWWWW\n"
            "pppppppWpppp\n"
            "ppppppWppppp\n"
            "pppppWpppppp\n"
            "pppppWpppppp\n"
            "ppppWppppppp\n"
            "ppppWppppppp\n"
            "ppppWppppppp\n"
            "pppWpppppppp\n"
            "pppWpppppppp\n"
            "ppWppppppppp\n"
            "ppWppppppppp\n"
            "ppWppppppppp\n"
            "pWpppppppppp\n"
            "pWpppppppppp\n"
            "Wppppppppppp\n"
            "pppppppppppp\n");
  const test::Image other = tab(look::Border::top, false);
  EXPECT_EQ(picture(other, {48, 0, 60, 17}),
            "llldpppppppp\n"
            "ttttdppppppp\n"
            "tttttdpppppp\n"
            "tttttt#ppppp\n"
            "tttttt#ppppp\n"
            "ttttttt#pppp\n"
            "ttttttt#pppp\n"
            "ttttttt#pppp\n"
            "tttttttt#ppp\n"
            "tttttttt#ppp\n"
            "ttttttttt#pp\n"
            "ttttttttt#pp\n"
            "ttttttttt#pp\n"
            "tttttttttt#p\n"
            "tttttttttt#p\n"
            "ttttttttttt#\n"
            "WWWWWWWWWWWW\n");
  EXPECT_EQ(picture(other, {0, 0, 12, 17}),
            "ppppppppllll\n"
            "pppppppltttt\n"
            "pppppplttttt\n"
            "pppppltttttt\n"
            "pppppltttttt\n"
            "pppplttttttt\n"
            "pppplttttttt\n"
            "pppplttttttt\n"
            "pppltttttttt\n"
            "pppltttttttt\n"
            "pplttttttttt\n"
            "pplttttttttt\n"
            "pplttttttttt\n"
            "pltttttttttt\n"
            "pltttttttttt\n"
            "lttttttttttt\n"
            "WWWWWWWWWWWW\n");
  EXPECT_EQ(count(pattern(tab(look::Border::top, true, ControlState::focused),
                          {13, 3, 47, 4}, black)),
            17);
  for (const look::Border side :
       {look::Border::bottom, look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    // the pixel \a depth from the bar's outer edge, in the middle of the tab
    const auto at_depth = [side](const test::Image& image, std::int32_t depth) {
      switch (side) {
        case look::Border::left:
          return image.at(depth, 20);
        case look::Border::right:
          return image.at(39 - depth, 20);
        default:
          return image.at(20, 39 - depth);
      }
    };
    const bool lit = side == look::Border::left;
    const test::Image selected = tab(side, true);
    EXPECT_TRUE(is_near(at_depth(selected, 0), lit ? white : black));
    EXPECT_TRUE(is_near(at_depth(selected, 20), paper));
    EXPECT_TRUE(is_near(at_depth(selected, 39), paper));
    const test::Image beside = tab(side, false);
    EXPECT_TRUE(is_near(at_depth(beside, 0), lit ? white : black));
    EXPECT_TRUE(is_near(at_depth(beside, 20), rgb(0x848484)));
    EXPECT_TRUE(is_near(at_depth(beside, 39), lit ? white : black));
  }
}

TEST(WindowMakerLookTest, RaisesThePageOfTabs) {
  // What is tested: the page of a tab view, 250 x 40, whose upper side is the
  //   bar's.
  // Success criteria: the edges of a button, as measured, but none above.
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
  EXPECT_EQ(picture(page, {246, 36, 250, 40}),
            "ppd#\n"
            "ppd#\n"
            "ddd#\n"
            "####\n");
  EXPECT_EQ(picture(page, {0, 36, 4, 40}),
            "Wppp\n"
            "Wppp\n"
            "Wddd\n"
            "####\n");
  EXPECT_EQ(inside, (gfx::Rect{2, 0, 248, 38}));
}

TEST(WindowMakerLookTest, DrawsTheScrollBar) {
  // What is tested: a scroll bar of 155 x 20 and one of 20 x 110 with the thumb
  //   at the original's place, at rest, under the mouse, held and with nothing
  //   to scroll, with its buttons at rest, under the mouse, pressed and
  //   disabled.
  // Success criteria: the pixels of the original, whose buttons lie together at
  //   one end: a black line, a groove, a raised thumb with a dimple and raised
  //   buttons; the mouse changes nothing; a pressed button is white; with
  //   nothing to scroll there are neither buttons nor a thumb.
  // Why it matters: the thumb shows which part of the document one sees.
  const auto bar = [](layout::Orientation orientation, ControlStateFlags flags,
                      ControlStateFlags button_flags = {},
                      bool pressed_button = false) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 20 : 155, upright ? 110 : 20,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          // NewGUI keeps a pixel for the bar's line on every side
          look.draw_scroll_bar_button(
              context, {1, 1, 19, 19}, {}, {}, button_flags,
              upright ? look::ArrowDirection::up : look::ArrowDirection::left,
              orientation, pressed_button);
          look.draw_scroll_bar_button(
              context,
              upright ? gfx::Rect{1, 91, 19, 109} : gfx::Rect{136, 1, 154, 19},
              {}, {}, button_flags,
              upright ? look::ArrowDirection::down
                      : look::ArrowDirection::right,
              orientation, pressed_button);
          if (flags.has(ControlState::disabled)) {
            return;
          }
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 30, 19, 79} : gfx::Rect{52, 1, 86, 19};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const auto upright = layout::Orientation::vertical;
  const auto across = layout::Orientation::horizontal;
  const test::Image level = bar(across, {});
  // both buttons of the original are at the right
  EXPECT_EQ(picture(level, {1, 0, 18, 20}),
            "#################\n"
            "ppppppppppppppppp\n"
            "pWWWWWWWWWWWWWWW#\n"
            "pWpppppppppppppd#\n"
            "pWpppppppppppppd#\n"
            "pWppppppppppdppd#\n"
            "pWppppppppd##ppd#\n"
            "pWppppppd####ppd#\n"
            "pWppppd######ppd#\n"
            "pWppd########ppd#\n"
            "pWppppd######ppd#\n"
            "pWppppppd####ppd#\n"
            "pWppppppppd##ppd#\n"
            "pWppppppppppdppd#\n"
            "pWpppppppppppppd#\n"
            "pWpppppppppppppd#\n"
            "pWdddddddddddddd#\n"
            "p################\n"
            "ppppppppppppppppp\n"
            "#################\n");
  EXPECT_EQ(picture(level, {136, 0, 155, 20}),
            "###################\n"
            "pppppppppppppppppp#\n"
            "pWWWWWWWWWWWWWWW#p#\n"
            "pWpppppppppppppd#p#\n"
            "pWpppppppppppppd#p#\n"
            "pWppdppppppppppd#p#\n"
            "pWpp##dppppppppd#p#\n"
            "pWpp####dppppppd#p#\n"
            "pWpp######dppppd#p#\n"
            "pWpp########dppd#p#\n"
            "pWpp######dppppd#p#\n"
            "pWpp####dppppppd#p#\n"
            "pWpp##dppppppppd#p#\n"
            "pWppdppppppppppd#p#\n"
            "pWpppppppppppppd#p#\n"
            "pWpppppppppppppd#p#\n"
            "pWdddddddddddddd#p#\n"
            "p################p#\n"
            "pppppppppppppppppp#\n"
            "###################\n");
  EXPECT_EQ(picture(level, {52, 0, 72, 5}),
            "####################\n"
            "pppppppppppppppppppp\n"
            "WWWWWWWWWWWWWWWWWWWW\n"
            "Wppppppppppppppppppp\n"
            "Wppppppppppppppppppp\n");
  EXPECT_EQ(picture(level, {65, 6, 72, 13}),
            "pd###pp\n"
            "d#ddddp\n"
            "#ddpppp\n"
            "#dppWWp\n"
            "#dpWWWp\n"
            "pdpWWpp\n"
            "ppppppp\n");
  EXPECT_EQ(picture(level, {82, 13, 90, 20}),
            "ppd#gggg\n"
            "ppd#gggg\n"
            "ppd#gggg\n"
            "ddd#gggg\n"
            "####gggg\n"
            "pppppppp\n"
            "########\n");
  const test::Image rest = bar(upright, {});
  EXPECT_EQ(picture(rest, {0, 91, 20, 109}),
            "#pppppppppppppppppp#\n"
            "#pWWWWWWWWWWWWWWW#p#\n"
            "#pWpppppppppppppd#p#\n"
            "#pWpppppppppppppd#p#\n"
            "#pWppd#######dppd#p#\n"
            "#pWppp#######pppd#p#\n"
            "#pWpppd#####dpppd#p#\n"
            "#pWpppp#####ppppd#p#\n"
            "#pWppppd###dppppd#p#\n"
            "#pWppppp###pppppd#p#\n"
            "#pWpppppd#dpppppd#p#\n"
            "#pWpppppp#ppppppd#p#\n"
            "#pWppppppdppppppd#p#\n"
            "#pWpppppppppppppd#p#\n"
            "#pWpppppppppppppd#p#\n"
            "#pWdddddddddddddd#p#\n"
            "#p################p#\n"
            "#pppppppppppppppppp#\n");
  const gfx::Rect whole{0, 0, 20, 110};
  EXPECT_EQ(picture(bar(upright, ControlState::hover), whole),
            picture(rest, whole));
  EXPECT_EQ(picture(bar(upright, ControlState::activated), whole),
            picture(rest, whole));
  EXPECT_EQ(picture(bar(upright, {}, ControlState::hover), whole),
            picture(rest, whole));
  const test::Image held = bar(across, {}, {}, true);
  EXPECT_EQ(picture(held, {136, 1, 155, 19}),
            "pppppppppppppppppp#\n"
            "pWWWWWWWWWWWWWWW#p#\n"
            "pWWWWWWWWWWWWWWd#p#\n"
            "pWWWWWWWWWWWWWWd#p#\n"
            "pWWWdWWWWWWWWWWd#p#\n"
            "pWWWdddWWWWWWWWd#p#\n"
            "pWWWdddddWWWWWWd#p#\n"
            "pWWWdddddddWWWWd#p#\n"
            "pWWWdddddddddWWd#p#\n"
            "pWWWdddddddWWWWd#p#\n"
            "pWWWdddddWWWWWWd#p#\n"
            "pWWWdddWWWWWWWWd#p#\n"
            "pWWWdWWWWWWWWWWd#p#\n"
            "pWWWWWWWWWWWWWWd#p#\n"
            "pWWWWWWWWWWWWWWd#p#\n"
            "pWdddddddddddddd#p#\n"
            "p################p#\n"
            "pppppppppppppppppp#\n");
  const test::Image idle =
      bar(across, ControlState::disabled, ControlState::disabled);
  EXPECT_EQ(picture(idle, {0, 0, 155, 20}),
            "##################################################################"
            "##################################################################"
            "#######################\n"
            "#ppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppp"
            "pppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppp"
            "pppppppppppppppppppppp#\n"
            "#pgggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggp#\n"
            "#pgggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggp#\n"
            "#pgggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggp#\n"
            "#pgggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggp#\n"
            "#pgggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggp#\n"
            "#pgggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggp#\n"
            "#pgggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggp#\n"
            "#pgggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggp#\n"
            "#pgggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggp#\n"
            "#pgggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggp#\n"
            "#pgggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggp#\n"
            "#pgggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggp#\n"
            "#pgggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggp#\n"
            "#pgggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggp#\n"
            "#pgggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggp#\n"
            "#pgggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "gggggggggggggggggggggp#\n"
            "#ppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppp"
            "pppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppppp"
            "pppppppppppppppppppppp#\n"
            "##################################################################"
            "##################################################################"
            "#######################\n");
  EXPECT_TRUE(
      windowmakerlook::create_windowmaker_look()->has_scroll_bar_arrows());
}

TEST(WindowMakerLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 25 with an open title; a menu of
  //   106 x 60 with one item that is selected, a marked one, a marked one that
  //   is disabled and the sign of a submenu; the room for a shadow; the color
  //   of an open title's text.
  // Success criteria: the menu gets from sand to white from its left to its
  //   right side, with a light and a dark edge, as measured; the item and the
  //   open title are white; the mark is that of a check box; no shadow.
  // Why it matters: the selected item is what a click chooses.
  const test::Image bar =
      drawn(60, 25,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_menu_bar_background(context, rect, {}, {});
              gfx::Rect title{3, 2, 37, 23};
              look.draw_menu_bar_item_background(context, title, {},
                                                 ControlState::activated);
            });
  EXPECT_EQ(picture(bar, {0, 0, 5, 4}), "WWWWW\nWpppp\nWppWW\nWppWW\n");
  EXPECT_EQ(picture(bar, {35, 21, 39, 25}), "WWpp\nWWpp\ndddd\n####\n");

  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const test::Image menu = drawn(
      106, 60,
      [=](const look::ControlLook& look, look::DrawContext& context,
          gfx::Rect& rect) {
        const gfx::Color text = context.palette.get(ColorRole::menu_item_text);
        look.draw_menu_background(context, rect, {}, {});
        EXPECT_EQ(rect, (gfx::Rect{1, 1, 105, 59}));
        gfx::Rect item{1, 1, 105, 20};
        look.draw_menu_item_background(context, item, {},
                                       ControlState::activated);
        look.draw_menu_item_mark(context, {1, 1, 20, 20}, text, {});
        look.draw_menu_item_mark(context, {1, 21, 20, 40}, text,
                                 ControlState::disabled);
        gfx::Rect arrow{90, 1, 100, 20};
        look.draw_arrow_shape(context, arrow, text, look::ArrowDirection::right,
                              {}, menu_tint);
      });
  struct Place {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::uint32_t expected = 0;
  };
  // the original's item has these edges itself
  for (const Place& place : {Place{.x = 0, .y = 0, .expected = 0xFFFFFE},
                             Place{.x = 0, .y = 50, .expected = 0xFFFFFE},
                             Place{.x = 1, .y = 50, .expected = 0xC6B9AE},
                             Place{.x = 52, .y = 50, .expected = 0xE1DBD5},
                             Place{.x = 104, .y = 50, .expected = 0xFDFDFD},
                             Place{.x = 105, .y = 50, .expected = 0xD6D6D6},
                             Place{.x = 1, .y = 59, .expected = 0x9E9186},
                             Place{.x = 52, .y = 59, .expected = 0xB9B3AD}}) {
    EXPECT_TRUE(is_near(menu.at(place.x, place.y), rgb(place.expected), 3))
        << place.x << ", " << place.y;
  }
  EXPECT_EQ(picture(menu, {25, 1, 27, 3}), "WW\nWW\n");
  EXPECT_EQ(count(pattern(menu, {1, 1, 20, 20}, black)), 11);
  EXPECT_EQ(count(pattern(menu, {1, 21, 20, 40}, black)), 0);
  EXPECT_EQ(count(pattern(menu, {90, 1, 100, 20}, black)), 8);
  const auto look = windowmakerlook::create_windowmaker_look();
  EXPECT_EQ(look->menu_bar_item_text_color(
                windowmakerlook::windowmaker_palette(false)),
            color(0x000000));
  EXPECT_EQ(look->menu_bar_item_text_color(
                windowmakerlook::windowmaker_palette(true)),
            color(0xFFFFFF));
  EXPECT_EQ(look->menu_shadow_insets(), look::Insets{});
}

TEST(WindowMakerLookTest, DropDownsHaveASign) {
  // What is tested: a drop-down of widgets::MenuField of 110 x 20 at rest,
  //   under the mouse, pressed, with the focus and disabled; a button of the
  //   same size with a menu.
  // Success criteria: the pixels of the original: a button with a small raised
  //   bar and its shadow at the right, the same under the mouse and disabled,
  //   white while pressed; that with a menu has an outlined triangle; the dots
  //   of the focus where NewGUI leaves them visible.
  // Why it matters: the sign tells it from a button, and what is chosen from a
  //   menu of commands.
  const auto field = [](ControlStateFlags flags) {
    return drawn(110, 20,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   look.draw_menu_field_frame(context, rect, base, base, flags);
                   // NewGUI puts its bar 2 inside, whatever the frame leaves;
                   // the bar knows nothing of the focus
                   rect = {2, 2, 108, 18};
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
  const gfx::Rect right{80, 0, 110, 20};
  EXPECT_EQ(picture(rest, right),
            "WWWWWWWWWWWWWWWWWWWWWWWWWWWWW#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "pppppppppppppppWWWWWWWW#ppppd#\n"
            "pppppppppppppppWppppppd#ppppd#\n"
            "pppppppppppppppWppppppd#ddppd#\n"
            "pppppppppppppppWppppppd#ddppd#\n"
            "pppppppppppppppWddddddd#ddppd#\n"
            "ppppppppppppppp#########ddppd#\n"
            "pppppppppppppppppdddddddddppd#\n"
            "pppppppppppppppppdddddddddppd#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "ddddddddddddddddddddddddddddd#\n"
            "##############################\n");
  EXPECT_EQ(picture(rest, {0, 0, 4, 20}),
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
            "Wddd\n"
            "####\n");
  const gfx::Rect whole{0, 0, 110, 20};
  EXPECT_EQ(picture(field(ControlState::hover), whole), picture(rest, whole));
  EXPECT_EQ(picture(field(ControlState::disabled), right),
            picture(rest, right));
  EXPECT_TRUE(is_near(field(ControlState::clicked).at(40, 10), white));
  EXPECT_GT(count(pattern(field(ControlState::focused), {0, 0, 80, 4}, black)),
            30);

  const test::Image commands =
      drawn(110, 20,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              const gfx::Color base{};
              look.draw_button_frame(context, rect, base, base, {});
              look.draw_button_with_pop_up_background(context, rect, base, {});
            });
  EXPECT_EQ(picture(commands, right),
            "WWWWWWWWWWWWWWWWWWWWWWWWWWWWW#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "pppppppppppppppppp#######pppd#\n"
            "ppppppppppppppppppdpppppWpppd#\n"
            "pppppppppppppppppppdpppWppppd#\n"
            "pppppppppppppppppppdpppWppppd#\n"
            "ppppppppppppppppppppdpWpppppd#\n"
            "ppppppppppppppppppppdpWpppppd#\n"
            "pppppppppppppppppppppdppppppd#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "ppppppppppppppppppppppppppppd#\n"
            "ddddddddddddddddddddddddddddd#\n"
            "##############################\n");
}

TEST(WindowMakerLookTest, SpinnersHaveAButtonAboveTheOther) {
  // What is tested: whether the look has a stepper; both buttons at rest, under
  //   the mouse, held as NewGUI's spinner says it (activated) and disabled.
  // Success criteria: it has; a button each, white while held; the arrow is
  //   gray when disabled.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  EXPECT_TRUE(windowmakerlook::create_windowmaker_look()->has_stepper());
  const auto button_of = [](ControlStateFlags flags,
                            look::ArrowDirection direction) {
    return drawn(12, 11,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_stepper_button(context, rect, {}, flags,
                                            direction);
                 });
  };
  const auto up = look::ArrowDirection::up;
  const auto down = look::ArrowDirection::down;
  const gfx::Rect whole{0, 0, 12, 11};
  EXPECT_EQ(picture(button_of({}, up), whole),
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
  EXPECT_EQ(picture(button_of(ControlState::activated, down), whole),
            "###########W\n"
            "#WWWWWWWWWWW\n"
            "#WWWWWWWWWWW\n"
            "#WWWWWWWWWWW\n"
            "#WW#####WWWW\n"
            "#WWW###WWWWW\n"
            "#WWWW#WWWWWW\n"
            "#WWWWWWWWWWW\n"
            "#WWWWWWWWWWW\n"
            "#WWWWWWWWWWW\n"
            "WWWWWWWWWWWW\n");
  EXPECT_EQ(picture(button_of(ControlState::hover, up), whole),
            picture(button_of({}, up), whole));
  const test::Image disabled = button_of(ControlState::disabled, down);
  EXPECT_EQ(count(pattern(disabled, {1, 1, 10, 9}, dark_edge)), 9);
}

TEST(WindowMakerLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 80 x 23 in its states and
  //   both variants, and the backgrounds the look names for its text and for
  //   selected text.
  // Success criteria: a white box with two dark lines above and at the left, as
  // measured, which neither the
  //   mouse, the focus nor the state changes; red when invalid; the background
  //   named is the one drawn; text can be read on the selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text.
  const auto look = windowmakerlook::create_windowmaker_look();
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    Rgba8 inside{};
  };
  const look::Palette light = windowmakerlook::windowmaker_palette(false);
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
    EXPECT_EQ(picture(image, {0, 0, 4, 4}),
              "dddd\n"
              "dddd\n"
              "ddWW\n"
              "ddWW\n");
    EXPECT_EQ(picture(image, {76, 19, 80, 23}),
              "WWpW\n"
              "WWpW\n"
              "pppW\n"
              "WWWW\n");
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
    const look::Palette palette = windowmakerlook::windowmaker_palette(dark);
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_GT(std::fabs(seen(*selection) -
                        seen(palette.get(ColorRole::document_text))),
              0.4F);
  }
}

TEST(WindowMakerLookTest, FramesGroupsAndLists) {
  // What is tested: the frame of a group of 60 x 40 and its inside; that of a
  //   scroll view at rest and with the focus.
  // Success criteria: the pixels of the original: an engraved line around a
  //   group, with room within; a dark and a black line above and at the left of
  //   a list, with dots in the black one when it has the focus.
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
  EXPECT_EQ(picture(group, {56, 36, 60, 40}),
            "ppdW\n"
            "ppdW\n"
            "dddW\n"
            "WWWW\n");
  EXPECT_EQ(picture(group, {0, 0, 4, 4}),
            "dddd\n"
            "dWWW\n"
            "dWpp\n"
            "dWpp\n");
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
  EXPECT_EQ(picture(list({}), {0, 0, 3, 3}),
            "ddd\n"
            "d##\n"
            "d#p\n");
  EXPECT_EQ(picture(list({}), {56, 36, 60, 40}),
            "pppW\n"
            "pppW\n"
            "pppW\n"
            "WWWW\n");
  const test::Image focused = list(ControlState::focused);
  EXPECT_EQ(count(pattern(focused, {1, 1, 59, 2}, white)), 29);
}

TEST(WindowMakerLookTest, SplittersHaveADimple) {
  // What is tested: the splitter of a split view beside each other, 7 x 60,
  //   and of one above each other, 60 x 7; one of a single pixel.
  // Success criteria: the dimple of the original in the middle and nothing
  //   else; none where there is not enough room.
  // Why it matters: the dimple is all that shows that one can take it.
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
  const std::string dimple =
      "pd###pp\n"
      "d#ddddp\n"
      "#ddpppp\n"
      "#dppWWp\n"
      "#dpWWWp\n"
      "pdpWWpp\n"
      "ppppppp\n";
  EXPECT_EQ(picture(splitter(7, 60), {0, 26, 7, 33}), dimple);
  EXPECT_EQ(picture(splitter(60, 7), {26, 0, 33, 7}), dimple);
  EXPECT_EQ(count(pattern(splitter(7, 60), {0, 0, 7, 60}, paper)),
            (7 * 60) - 25);
  EXPECT_EQ(count(pattern(splitter(1, 60), {0, 0, 1, 60}, paper)), 60);
}

TEST(WindowMakerLookTest, OnlyColumnTitlesAreBold) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: the titles of columns are bold and white, no other label
  //   is; the look wants the desktop's font.
  // Why it matters: the titles stand on the dark gray, where black cannot be
  //   read.
  const auto look = windowmakerlook::create_windowmaker_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::bold);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  for (const bool dark : {false, true}) {
    EXPECT_EQ(look->column_title_text_color(
                  windowmakerlook::windowmaker_palette(dark)),
              color(0xFFFFFF));
  }
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(WindowMakerLookTest, FillsTheChosenRow) {
  // What is tested: a row of 100 x 21 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest, under the mouse and pressed; the
  //   arrow of a closed and an open row.
  // Success criteria: white from edge to edge with text that can be read;
  //   the mouse marks nothing; column titles are dark sunk boxes as measured,
  //   darker while held; the arrows are outlined.
  // Why it matters: the selection is what the next command acts on.
  const auto look = windowmakerlook::create_windowmaker_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const bool dark : {false, true}) {
    const look::Palette palette = windowmakerlook::windowmaker_palette(dark);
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
      EXPECT_TRUE(is_near(row(selected).at(0, 0), dark ? dark_light : white));
      EXPECT_TRUE(is_near(row(selected).at(99, 20), dark ? dark_light : white));
      EXPECT_EQ(row(ControlState::hover).at(50, 10), row({}).at(50, 10));
      EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
                color(dark ? 0xFFFFFF : 0x000000));
      EXPECT_EQ(look->list_item_text_color(palette, {}, kind),
                color(dark ? 0xE8E8E8 : 0x000000));
      EXPECT_EQ(look->list_background(palette, kind),
                color(dark ? 0x3A383A : 0xAEAAAE));
    }
  }
  const auto title = [](ControlStateFlags flags) {
    return drawn(80, 20,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_column_title_background(context, rect, {}, flags);
                   given.draw_column_title_separator(
                       context, rect, {}, {}, layout::Orientation::vertical);
                 });
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover)}) {
    EXPECT_EQ(picture(title(flags), {0, 0, 4, 4}),
              "dddd\n"
              "d###\n"
              "d#dd\n"
              "d#dd\n");
    EXPECT_EQ(picture(title(flags), {76, 16, 80, 20}),
              "ddpW\n"
              "ddpW\n"
              "pppW\n"
              "WWWW\n");
  }
  EXPECT_LT(title(ControlState::clicked).at(40, 10).g, 0x40);
  const auto latch = [](bool open) {
    return drawn(9, 9,
                 [open](const look::ControlLook& given,
                        look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_list_latch(context, rect, {}, open, {},
                                         look::ListKind::outline);
                 });
  };
  EXPECT_EQ(picture(latch(true), {1, 1, 8, 8}),
            "#######\n"
            "dpppppW\n"
            "pdpppWp\n"
            "pdpppWp\n"
            "ppdpWpp\n"
            "ppdpWpp\n"
            "pppdppp\n");
  EXPECT_EQ(picture(latch(false), {1, 0, 8, 8}),
            "#dppppp\n"
            "#pddppp\n"
            "#pppddp\n"
            "#pppppW\n"
            "#ppppWp\n"
            "#ppWWpp\n"
            "#pWpppp\n"
            "#Wppppp\n");
}

TEST(WindowMakerLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: a line of the font and 8 pixels for buttons and
  //   drop-downs and at least 8 for text fields; the marks and the switch are
  //   20 and 40 x 16 times the font's size over 12, rounded.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = windowmakerlook::create_windowmaker_look();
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
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(20 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(40 * factor), std::round(16 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 1);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(WindowMakerLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = windowmakerlook::create_windowmaker_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = windowmakerlook::windowmaker_palette(false);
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

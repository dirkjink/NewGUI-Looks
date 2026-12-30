// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenment16look/enlightenment16_look.hpp>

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
#include <tuple>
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
  const look::Palette palette =
      enlightenment16look::enlightenment16_palette(dark);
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
  draw(*enlightenment16look::create_enlightenment16_look(), context, rect);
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

// The colors measured with Enlightenment in Debian 3.1
// (docs/enlightenment16-look.md, "Colors").
constexpr Rgba8 paper = rgb(0xF4F3F2);
constexpr Rgba8 ink = rgb(0x464646);
constexpr Rgba8 gray = rgb(0x9C9B9A);
constexpr Rgba8 blue = rgb(0xB3BBC7);

// The names of the measured colors in the patterns of picture(): lines ('#'),
// black ('K') and white, text ('i') and the mark of a check box ('x'), the line
// of the focus ('f'), disabled ('d'), the two lines of a group ('r', 'R') and
// the lower end of a chosen menu item ('g').
constexpr std::array<std::pair<char, Rgba8>, 10> names{{{'#', rgb(0x525252)},
                                                        {'K', rgb(0x000000)},
                                                        {'W', white},
                                                        {'i', ink},
                                                        {'x', rgb(0x6C6C6C)},
                                                        {'f', rgb(0x6B7077)},
                                                        {'d', gray},
                                                        {'r', rgb(0xB9B8B7)},
                                                        {'R', rgb(0xD6D5D3)},
                                                        {'g', rgb(0xC1C1C1)}}};

// Whether \a there lies between the two ends of a surface.
bool is_between(const Rgba8& there, const Rgba8& top, const Rgba8& bottom) {
  const float part = static_cast<float>(top.r - there.r) /
                     static_cast<float>(top.r - bottom.r);
  const auto at = [part](std::uint8_t from, std::uint8_t to) {
    return static_cast<std::uint8_t>(
        std::lround(std::lerp(static_cast<float>(from), static_cast<float>(to),
                              std::clamp(part, 0.0F, 1.0F))));
  };
  return static_cast<bool>(is_near(there, {.r = at(top.r, bottom.r),
                                           .g = at(top.g, bottom.g),
                                           .b = at(top.b, bottom.b),
                                           .a = 255}));
}

// The name of a color: 'o' for a gray surface or the window, 'b' for a blue
// surface, whatever row of them it is; '?' for any other color.
char name_of(const Rgba8& there) {
  const auto* const name =
      std::ranges::find_if(names, [&there](const auto& each) {
        return static_cast<bool>(is_near(there, each.second));
      });
  if (name != names.end()) {
    return name->first;
  }
  if (is_between(there, rgb(0xF4F4F4), rgb(0xD7D6D6))) {
    return 'o';
  }
  return is_between(there, rgb(0xDBE5F4), blue) ? 'b' : '?';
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

TEST(Enlightenment16LookTest, RegistersOnceUnderItsId) {
  // What is tested: register_enlightenment16_look() twice in one registry, and
  // find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "enlightenment16", the name
  //   "Enlightenment 0.16" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(
      enlightenment16look::register_enlightenment16_look(registry).has_value());
  const auto again =
      enlightenment16look::register_enlightenment16_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found = registry.find(enlightenment16look::enlightenment16_look_id,
                                   gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "enlightenment16");
  EXPECT_EQ(info.display_name, "Enlightenment 0.16");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(Enlightenment16LookTest, HasItsMeasuredColors) {
  // What is tested: enlightenment16_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors in the light variant; in both, text
  //   can be read on what it stands on; the look supplies the same.
  // Why it matters: the colors are most of what one knows a look by; NewGUI
  //   writes menu bars and drop-downs in the color of the menus' items, which
  //   on a dark window must not be black.
  using enum ColorRole;
  const look::Palette light =
      enlightenment16look::enlightenment16_palette(false);
  struct Role {
    ColorRole role = ColorRole::panel_background;
    Rgba8 expected{};
  };
  for (const Role& check :
       {Role{.role = panel_background, .expected = paper},
        Role{.role = menu_background, .expected = paper},
        Role{.role = panel_text, .expected = ink},
        Role{.role = list_background, .expected = white},
        Role{.role = document_background, .expected = white},
        Role{.role = list_selected_background, .expected = rgb(0xBFC8D5)},
        Role{.role = list_selected_item_text, .expected = ink},
        Role{.role = menu_selected_background, .expected = rgb(0xC1C1C1)},
        Role{.role = menu_selected_border, .expected = rgb(0x000000)},
        Role{.role = menu_selected_item_text, .expected = ink},
        Role{.role = window_tab, .expected = blue},
        Role{.role = window_text, .expected = ink},
        Role{.role = window_inactive_tab, .expected = rgb(0xC7C7C7)},
        Role{.role = window_inactive_text, .expected = rgb(0x808080)},
        Role{.role = window_border, .expected = rgb(0x525252)},
        Role{.role = status_bar, .expected = blue},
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
    const look::Palette palette =
        enlightenment16look::enlightenment16_palette(dark);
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
                0.35F)
          << static_cast<int>(pair.text) << " on "
          << static_cast<int>(pair.below);
    }
    const auto supplied =
        enlightenment16look::create_enlightenment16_look()->colors(
            dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(Enlightenment16LookTest, FollowsTheAccent) {
  // What is tested: enlightenment16_palette() with a green, a yellow and an
  //   invalid accent.
  // Success criteria: title bars end in the accent and progress bars have it,
  //   chosen rows a little lighter one; windows keep their color; text is white
  //   on green and dark on yellow; the invalid color (a NaN) gives the look's
  //   own.
  // Why it matters: dark text on a dark accent cannot be read, and a NaN would
  //   draw nothing.
  const gfx::Color accent = color(0x4E9A06);
  const look::Palette palette =
      enlightenment16look::enlightenment16_palette(false, accent);
  EXPECT_EQ(palette.get(ColorRole::window_tab), accent);
  EXPECT_EQ(palette.get(ColorRole::status_bar), accent);
  EXPECT_TRUE(is_near(pixel(palette.get(ColorRole::list_selected_background)),
                      rgb(0x53A506)));
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xF4F3F2));
  EXPECT_EQ(palette.get(ColorRole::window_text), color(0xFFFFFF));
  EXPECT_EQ(enlightenment16look::enlightenment16_palette(false, color(0xFFE000))
                .get(ColorRole::window_text),
            color(0x464646));
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  const look::Palette own =
      enlightenment16look::enlightenment16_palette(false, broken);
  EXPECT_EQ(own.get(ColorRole::window_tab), color(0xB3BBC7));
}

TEST(Enlightenment16LookTest, DrawsButtonsAsMeasured) {
  // What is tested: the upper left and the lower right corner of a button of
  //   80 x 24 in every state, and the ends of its surface.
  // Success criteria: as measured: a line that leaves out the corners around a
  //   surface that gets darker downwards, gray at rest and disabled, blue under
  //   the mouse; pressed the blue one the other way round, and so when it is
  //   on; a second line in the default button.
  // Why it matters: the surface is all that tells what is pressed or on.
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    std::string upper;
    std::string lower;
    std::uint32_t top = 0;
    std::uint32_t bottom = 0;
  };
  const std::string upper = "o###\n#ooo\n#ooo\n#ooo\n";
  const std::string lower = "ooo#\nooo#\nooo#\n###o\n";
  const std::string blue_upper = "o###\n#bbb\n#bbb\n#bbb\n";
  const std::string blue_lower = "bbb#\nbbb#\nbbb#\n###o\n";
  for (const Case& check :
       {Case{.name = "rest",
             .flags = {},
             .upper = upper,
             .lower = lower,
             .top = 0xF4F4F4,
             .bottom = 0xD7D6D6},
        Case{.name = "disabled",
             .flags = ControlState::disabled,
             .upper = upper,
             .lower = lower,
             .top = 0xF4F4F4,
             .bottom = 0xD7D6D6},
        Case{.name = "hover",
             .flags = ControlState::hover,
             .upper = blue_upper,
             .lower = blue_lower,
             .top = 0xDBE5F4,
             .bottom = 0xC1C9D6},
        Case{.name = "pressed",
             .flags = ControlState::clicked,
             .upper = blue_upper,
             .lower = blue_lower,
             .top = 0xC1C9D6,
             .bottom = 0xDBE5F4},
        Case{.name = "on",
             .flags = ControlState::activated,
             .upper = blue_upper,
             .lower = blue_lower,
             .top = 0xC1C9D6,
             .bottom = 0xDBE5F4},
        Case{.name = "on, disabled",
             .flags = ControlStateFlags(ControlState::activated) |
                      ControlState::disabled,
             .upper = upper,
             .lower = lower,
             .top = 0xD7D6D6,
             .bottom = 0xF4F4F4}}) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    EXPECT_EQ(picture(image, {0, 0, 4, 4}), check.upper);
    EXPECT_EQ(picture(image, {76, 20, 80, 24}), check.lower);
    EXPECT_TRUE(is_near(image.at(40, 1), rgb(check.top)));
    EXPECT_TRUE(is_near(image.at(40, 22), rgb(check.bottom)));
  }
  const test::Image usual = button(ControlState::default_button);
  EXPECT_EQ(picture(usual, {0, 0, 4, 4}), "o###\n####\n##oo\n##oo\n");
  EXPECT_EQ(picture(usual, {76, 20, 80, 24}), "oo##\noo##\n####\n###o\n");
}

TEST(Enlightenment16LookTest, LinesTheFocus) {
  // What is tested: the upper left corner of a button with the focus, at rest,
  //   on and pressed, of one in dark windows and of a disabled one.
  // Success criteria: a line inside the other one in a deep shade of the blue,
  //   in dark windows in a bright one; none when disabled.
  // Why it matters: whoever works with the keyboard sees only by it which
  //   button the space bar presses.
  const ControlStateFlags focused = ControlState::focused;
  EXPECT_EQ(picture(button(focused), {0, 0, 4, 4}), "o###\n#fff\n#foo\n#foo\n");
  for (const ControlState state :
       {ControlState::activated, ControlState::clicked}) {
    EXPECT_EQ(picture(button(focused | state), {0, 0, 4, 4}),
              "o###\n#fff\n#fbb\n#fbb\n");
  }
  EXPECT_TRUE(is_near(button(focused, true).at(40, 1), rgb(0x8DA1C0)));
  EXPECT_EQ(picture(button(focused | ControlState::disabled), {0, 0, 4, 4}),
            "o###\n#ooo\n#ooo\n#ooo\n");
}

TEST(Enlightenment16LookTest, FlatButtonsRiseUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, pressed
  //   and on.
  // Success criteria: nothing in the first two cases; else a button.
  // Why it matters: tool bars are made of them; the mouse is what shows that
  //   they are buttons.
  const ControlStateFlags flat = ControlState::flat;
  EXPECT_TRUE(is_near(button(flat).at(40, 0), paper));
  EXPECT_TRUE(is_near(button(flat | ControlState::disabled).at(40, 0), paper));
  EXPECT_EQ(picture(button(flat | ControlState::hover), {0, 0, 3, 3}),
            "o##\n#bb\n#bb\n");
  EXPECT_EQ(picture(button(flat | ControlState::clicked), {0, 0, 3, 3}),
            "o##\n#bb\n#bb\n");
  EXPECT_EQ(picture(button(flat | ControlState::activated), {0, 0, 3, 3}),
            "o##\n#bb\n#bb\n");
}

TEST(Enlightenment16LookTest, WritesLabelsInTheColorOfTheState) {
  // What is tested: the color a label is written in with a green accent, the
  //   application's color being the text's: at rest, under the mouse, on,
  //   pressed and disabled; and one without a color of the application, as that
  //   of a check box, in the same states.
  // Success criteria: once, in the text's color; white on a button that is
  //   green, disabled gray; that of a check box is only gray when disabled;
  //   none moves.
  // Why it matters: the dark text could hardly be read on a dark accent, and
  //   white beside a check box not at all.
  const OneGlyphText text;
  struct Written {
    Rgba8 color{};
    gfx::Point origin{};
  };
  const auto label = [&text](ControlStateFlags flags, bool is_button = true) {
    const look::Palette palette =
        enlightenment16look::enlightenment16_palette(false, color(0x4E9A06));
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color given = palette.get(ColorRole::control_text);
    enlightenment16look::create_enlightenment16_look()->draw_label(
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
  struct Case {
    ControlStateFlags flags;
    Rgba8 on_button{};
    Rgba8 beside{};
  };
  for (const Case& check :
       {Case{.flags = {}, .on_button = ink, .beside = ink},
        Case{.flags = ControlState::hover, .on_button = white, .beside = ink},
        Case{.flags = ControlState::activated,
             .on_button = white,
             .beside = ink},
        Case{.flags = ControlState::clicked, .on_button = white, .beside = ink},
        Case{.flags = ControlState::disabled,
             .on_button = gray,
             .beside = gray}}) {
    for (const bool is_button : {false, true}) {
      const std::vector<Written> rest = label({}, is_button);
      const std::vector<Written> once = label(check.flags, is_button);
      ASSERT_EQ(rest.size(), 1U);
      ASSERT_EQ(once.size(), 1U);
      EXPECT_TRUE(is_near(once.front().color,
                          is_button ? check.on_button : check.beside));
      EXPECT_EQ(once.front().origin, rest.front().origin);
    }
  }
}

test::Image mark(bool radio, ControlStateFlags flags, bool dark = false) {
  return drawn(
      10, 10,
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

TEST(Enlightenment16LookTest, MarksWhatIsChecked) {
  // What is tested: a check box and a radio button of 10 x 10 off, on, under
  //   the mouse, pressed and disabled, a check box in between, and both in dark
  //   windows.
  // Success criteria: the measured pixels: a box without its corners and a
  //   circle, a small cross and a disk in them, blue under the mouse and lit
  //   from below when pressed; the look's own bar in between; disabled the mark
  //   is gray; it is light in dark windows.
  // Why it matters: the mark is all that is on.
  const ControlStateFlags on = ControlState::activated;
  const ControlStateFlags disabled = ControlState::disabled;
  const gfx::Rect whole{0, 0, 10, 10};
  EXPECT_EQ(picture(mark(false, {}), whole),
            "o########o\n"
            "#oooooooo#\n"
            "#oooooooo#\n"
            "#oooooooo#\n"
            "#oooooooo#\n"
            "#oooooooo#\n"
            "#oooooooo#\n"
            "#oooooooo#\n"
            "#oooooooo#\n"
            "o########o\n");
  EXPECT_EQ(picture(mark(false, on), whole),
            "o########o\n"
            "#oooooooo#\n"
            "#oooooooo#\n"
            "#ooxooxoo#\n"
            "#oooxxooo#\n"
            "#oooxxooo#\n"
            "#ooxooxoo#\n"
            "#oooooooo#\n"
            "#oooooooo#\n"
            "o########o\n");
  EXPECT_EQ(picture(mark(false, ControlState::partially_activated), whole),
            "o########o\n"
            "#oooooooo#\n"
            "#oooooooo#\n"
            "#oooooooo#\n"
            "#ooxxxxoo#\n"
            "#ooxxxxoo#\n"
            "#oooooooo#\n"
            "#oooooooo#\n"
            "#oooooooo#\n"
            "o########o\n");
  EXPECT_EQ(picture(mark(true, {}), whole),
            "ooo####ooo\n"
            "oo#oooo#oo\n"
            "o#oooooo#o\n"
            "#oooooooo#\n"
            "#oooooooo#\n"
            "#oooooooo#\n"
            "#oooooooo#\n"
            "o#oooooo#o\n"
            "oo#oooo#oo\n"
            "ooo####ooo\n");
  EXPECT_EQ(picture(mark(true, on), whole),
            "ooo####ooo\n"
            "oo#oooo#oo\n"
            "o#oooooo#o\n"
            "#oooiiooo#\n"
            "#ooiiiioo#\n"
            "#ooiiiioo#\n"
            "#oooiiooo#\n"
            "o#oooooo#o\n"
            "oo#oooo#oo\n"
            "ooo####ooo\n");
  for (const bool radio : {false, true}) {
    SCOPED_TRACE(radio);
    struct Ends {
      ControlStateFlags flags;
      std::uint32_t top = 0;
      std::uint32_t bottom = 0;
    };
    for (const Ends& check :
         {Ends{.flags = {}, .top = 0xF4F4F4, .bottom = 0xD7D6D6},
          Ends{.flags = ControlState::hover,
               .top = 0xDBE5F4,
               .bottom = 0xC1C9D6},
          Ends{.flags = ControlState::clicked,
               .top = 0xC1C9D6,
               .bottom = 0xDBE5F4},
          Ends{.flags = disabled, .top = 0xF4F3F2, .bottom = 0xF4F3F2}}) {
      const test::Image image = mark(radio, check.flags);
      EXPECT_TRUE(is_near(image.at(5, 1), rgb(check.top)));
      EXPECT_TRUE(is_near(image.at(5, 8), rgb(check.bottom)));
    }
    EXPECT_TRUE(is_near(mark(radio, on | disabled).at(5, 5), gray));
    EXPECT_GT(mark(radio, on, true).at(5, 5).g, 0xC0);
  }
}

TEST(Enlightenment16LookTest, MarksTheFocusOfCheckBoxes) {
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
        for (std::int32_t i = 0; i < 10 * 10; i++) {
          const int step = std::abs(with.at(i % 10, i / 10).g -
                                    without.at(i % 10, i / 10).g);
          differing += step > 40 ? 1 : 0;
        }
        EXPECT_GT(differing, 5) << dark << radio;
      }
    }
  }
}

TEST(Enlightenment16LookTest, DrawsTheIconOfAToolButton) {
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

TEST(Enlightenment16LookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 36 x 16, off, on, and on but disabled.
  // Success criteria: off, a gray handle is in the left half and the rest looks
  //   like the groove of a slider; on, it is in the right half and the rest is
  //   blue; gray again when disabled.
  // Why it matters: NewGUI has this control and Enlightenment has not; it must
  // be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(36, 16,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const ControlStateFlags on = ControlState::activated;
  EXPECT_EQ(picture(toggle({}), {0, 8, 36, 9}),
            "#oooooooooooooooo#ooooooooooooooooo#\n");
  EXPECT_EQ(picture(toggle(on), {0, 8, 36, 9}),
            "#bbbbbbbbbbbbbbbbb#oooooooooooooooo#\n");
  EXPECT_TRUE(
      is_near(toggle(on | ControlState::disabled).at(8, 1), rgb(0xD7D6D6)));
}

TEST(Enlightenment16LookTest, FillsProgressBarsInTheAccent) {
  // What is tested: a progress bar of 140 x 12 filled up to 56 in the palette's
  //   color and in a color of the application, one that has not begun and one
  //   that is done.
  // Success criteria: the groove of a slider, filled with the surface of an
  //   active title bar up to a line; the application's color takes the place of
  //   the blue and gets darker downwards too.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position, std::uint32_t bar) {
    return drawn(140, 12,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(bar),
                                        position);
                 });
  };
  const test::Image image = progress(56, 0xB3BBC7);
  EXPECT_EQ(picture(image, {0, 0, 4, 3}), "oo##\no#bb\n#bbb\n");
  EXPECT_EQ(picture(image, {52, 9, 62, 12}),
            "bbbb#ooooo\nbbbb#ooooo\n##########\n");
  EXPECT_TRUE(is_near(image.at(20, 1), rgb(0xD4DEEC)));
  EXPECT_TRUE(is_near(image.at(20, 10), blue));
  EXPECT_TRUE(is_near(progress(56, 0x4E9A06).at(20, 10), rgb(0x4E9A06)));
  EXPECT_GT(progress(56, 0x4E9A06).at(20, 1).g, 0xB0);
  EXPECT_EQ(picture(progress(0, 0xB3BBC7), {0, 0, 140, 12}).find('b'),
            std::string::npos);
  EXPECT_EQ(picture(progress(139, 0xB3BBC7), {136, 6, 140, 7}), "bbb#\n");
}

TEST(Enlightenment16LookTest, DrawsSliders) {
  // What is tested: a slider's bar that NewGUI makes 7 thick in a view of
  //   100 x 30, with one color and with two at 40 percent, in both directions;
  //   the size of the thumb, and the thumb at rest, under the mouse, held, with
  //   the focus and disabled, in both directions.
  // Success criteria: the measured pixels: a groove of 6 whatever NewGUI gives,
  //   darker above, filled up to the thumb if the application gives a second
  //   color, from below when upright; a gray thumb of 9 x 12 at a font of 12,
  //   which the mouse leaves as it is and which is blue while held.
  // Why it matters: the thumb is what one takes; a blue one that was not held
  //   would look pressed.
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
  EXPECT_EQ(picture(one, {0, 12, 4, 18}),
            "oo##\no#oo\n#ooo\n#ooo\no#oo\noo##\n");
  // the four rows of the original's groove
  std::int32_t row = 13;
  for (const std::uint32_t expected :
       {0xD7D6D6U, 0xE1E0E0U, 0xEBEAEAU, 0xF4F4F4U}) {
    EXPECT_TRUE(is_near(one.at(50, row), rgb(expected))) << row;
    row++;
  }
  const auto is_green = [](const Rgba8& there) {
    return there.g > 0x90 && there.r < 8 && there.b < 8;
  };
  EXPECT_TRUE(is_green(slider(across, true).at(20, 14)));
  EXPECT_FALSE(is_green(slider(across, true).at(60, 14)));
  EXPECT_TRUE(is_green(slider(upright, true).at(14, 62)));
  EXPECT_FALSE(is_green(slider(upright, true).at(14, 40)));

  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto look = enlightenment16look::create_enlightenment16_look();
  const gfx::Size size{std::round(9 * factor), std::round(12 * factor)};
  EXPECT_EQ(look->slider_thumb_size(system, across), size);
  EXPECT_EQ(look->slider_thumb_size(system, upright),
            (gfx::Size{size.h, size.w}));
  const auto thumb = [&](ControlStateFlags flags,
                         layout::Orientation orientation) {
    const bool level = orientation == layout::Orientation::horizontal;
    return drawn(level ? 9 : 12, level ? 12 : 9,
                 [=](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                   given.draw_slider_thumb(context, rect, {}, flags,
                                           orientation);
                 });
  };
  const gfx::Rect whole{0, 0, 9, 12};
  const test::Image rest = thumb({}, across);
  EXPECT_EQ(picture(rest, whole),
            "oo#####oo\n"
            "o#ooooo#o\n"
            "#ooooooo#\n"
            "#ooooooo#\n"
            "#ooooooo#\n"
            "#ooooooo#\n"
            "#ooooooo#\n"
            "#ooooooo#\n"
            "#ooooooo#\n"
            "#ooooooo#\n"
            "o#ooooo#o\n"
            "oo#####oo\n");
  EXPECT_TRUE(is_near(rest.at(1, 6), rgb(0xF4F4F4)));
  EXPECT_TRUE(is_near(rest.at(7, 6), rgb(0xD7D6D6)));
  const test::Image tall = thumb({}, upright);
  EXPECT_EQ(picture(tall, {0, 0, 12, 9}),
            "oo########oo\n"
            "o#oooooooo#o\n"
            "#oooooooooo#\n"
            "#oooooooooo#\n"
            "#oooooooooo#\n"
            "#oooooooooo#\n"
            "#oooooooooo#\n"
            "o#oooooooo#o\n"
            "oo########oo\n");
  EXPECT_TRUE(is_near(tall.at(6, 1), rgb(0xF4F4F4)));
  EXPECT_TRUE(is_near(tall.at(6, 7), rgb(0xD7D6D6)));
  for (const ControlState state :
       {ControlState::hover, ControlState::disabled}) {
    EXPECT_EQ(picture(thumb(state, across), whole), picture(rest, whole));
  }
  const test::Image held = thumb(ControlState::clicked, across);
  EXPECT_TRUE(is_near(held.at(1, 6), rgb(0xC1C9D6)));
  EXPECT_TRUE(is_near(held.at(7, 6), rgb(0xDBE5F4)));
  EXPECT_EQ(picture(thumb(ControlState::focused, across), {0, 5, 9, 6}),
            "#fooooof#\n");
}

TEST(Enlightenment16LookTest, TabsStandInARow) {
  // What is tested: the first and the second tab of 60 x 22 above their page
  //   and of 40 x 40 at the other sides, chosen, with the focus, under the
  //   mouse and not chosen, in the bar the look draws.
  // Success criteria: surfaces in lines, blue when chosen or under the mouse
  // and
  //   gray otherwise; the outer corners of the row are those of a window, the
  //   others square, and each tab has a line where the next one lies over its
  //   last pixel; the line of the page goes on below them; the focus is a line
  //   inside.
  // Why it matters: NewGUI's tabs overlap by a pixel; without its line at the
  //   near end a tab would cover the one between the two.
  const auto tab = [](look::Border side, bool selected, std::int32_t index,
                      ControlStateFlags flags = {}) {
    const bool level =
        side == look::Border::top || side == look::Border::bottom;
    return drawn(
        level ? 60 : 40, level ? 22 : 40,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          gfx::Rect bar = rect;
          look.draw_tab_frame(context, bar, {}, {}, look::all_borders,
                              BorderStyle::fancy, side);
          if (selected) {
            look.draw_active_tab(context, rect, {}, flags, look::all_borders,
                                 side, index, index, 0, 1);
          } else {
            look.draw_inactive_tab(context, rect, {}, flags, look::all_borders,
                                   side, index, 0, 0, 1);
          }
        });
  };
  const gfx::Rect round{0, 0, 8, 6};
  const gfx::Rect upper{0, 0, 3, 3};
  const gfx::Rect lower{57, 19, 60, 22};
  const auto above = look::Border::top;
  EXPECT_EQ(picture(tab(above, true, 0), round),
            "ooooo###\n"
            "ooo##bbb\n"
            "oo#bbbbb\n"
            "o#bbbbbb\n"
            "o#bbbbbb\n"
            "#bbbbbbb\n");
  EXPECT_EQ(picture(tab(above, true, 0), lower), "bb#\nbb#\n###\n");
  EXPECT_EQ(picture(tab(above, false, 0), {57, 0, 60, 3}), "###\noo#\noo#\n");
  EXPECT_EQ(picture(tab(above, false, 1), upper), "###\n#oo\n#oo\n");
  EXPECT_EQ(picture(tab(above, false, 1), {52, 0, 60, 6}),
            "###ooooo\n"
            "ooo##ooo\n"
            "ooooo#oo\n"
            "oooooo#o\n"
            "oooooo#o\n"
            "ooooooo#\n");
  EXPECT_EQ(picture(tab(above, false, 1, ControlState::hover), upper),
            "###\n#bb\n#bb\n");
  EXPECT_EQ(picture(tab(above, true, 0, ControlState::focused), {3, 3, 6, 6}),
            "fff\nfbb\nfbb\n");
  for (const look::Border side : {look::Border::left, look::Border::right}) {
    for (const std::int32_t index : {0, 1}) {
      EXPECT_EQ(picture(tab(side, false, index), {18, 0, 21, 2}), "###\nooo\n");
    }
    EXPECT_EQ(picture(tab(side, true, 1), {0, 18, 2, 19}), "#b\n");
    EXPECT_EQ(picture(tab(side, true, 1), {38, 18, 40, 19}), "b#\n");
  }
}

TEST(Enlightenment16LookTest, FramesThePageOfTabs) {
  // What is tested: the page of a tab view, 250 x 40, whose upper side is the
  //   bar's.
  // Success criteria: a line, but none above.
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
  EXPECT_EQ(picture(page, {247, 37, 250, 40}), "oo#\noo#\n###\n");
  EXPECT_EQ(picture(page, {0, 0, 3, 2}), "#oo\n#oo\n");
  EXPECT_EQ(inside, (gfx::Rect{2, 0, 248, 38}));
}

TEST(Enlightenment16LookTest, DrawsTheScrollBar) {
  // What is tested: a scroll bar of 100 x 15 and one of 15 x 100 at rest, under
  //   the mouse, held and with nothing to scroll, with its buttons at rest,
  //   pressed and disabled.
  // Success criteria: a blue lane as measured in a line, a handle in the color
  // of
  //   windows between two lines and gray buttons with arrows; the mouse changes
  //   nothing at the handle; a button is blue under the mouse and lit from
  //   below when pressed; with nothing to scroll there are neither buttons nor
  //   a handle, and the lane is empty.
  // Why it matters: the handle shows which part of the document one sees.
  const auto bar = [](layout::Orientation orientation, ControlStateFlags flags,
                      ControlStateFlags button_flags = {},
                      bool pressed_button = false) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 15 : 100, upright ? 100 : 15,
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
              upright ? gfx::Rect{1, 86, 14, 99} : gfx::Rect{86, 1, 99, 14}, {},
              {}, button_flags,
              upright ? look::ArrowDirection::down
                      : look::ArrowDirection::right,
              orientation, pressed_button);
          if (flags.has(ControlState::disabled)) {
            return;
          }
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 30, 14, 60} : gfx::Rect{30, 1, 60, 14};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const auto upright = layout::Orientation::vertical;
  const auto across = layout::Orientation::horizontal;
  const test::Image level = bar(across, {});
  EXPECT_EQ(picture(level, {0, 7, 100, 8}),
            "#ooiiiiiiiioo#" + std::string(16, 'b') + "#" +
                std::string(28, 'o') + "#" + std::string(26, 'b') +
                "#ooiiiiiiiioo#\n");
  // from above to below across, from the left to the right when upright
  const test::Image tall = bar(upright, {});
  for (const auto& [image, first, last] :
       {std::tuple{&level, gfx::Point{20, 1}, gfx::Point{20, 13}},
        std::tuple{&tall, gfx::Point{1, 20}, gfx::Point{13, 20}}}) {
    const auto at = [image](const gfx::Point& where) {
      return image->at(static_cast<std::int32_t>(where.x),
                       static_cast<std::int32_t>(where.y));
    };
    EXPECT_TRUE(is_near(at(first), rgb(0xD4DEEC)));
    EXPECT_TRUE(is_near(at(last), blue));
  }
  EXPECT_EQ(pattern(tall, {3, 2, 11, 12}, ink),
            "........\n"
            "...##...\n"
            "...##...\n"
            "..####..\n"
            "..####..\n"
            ".######.\n"
            ".######.\n"
            "########\n"
            "########\n"
            "........\n");
  EXPECT_EQ(picture(tall, {0, 29, 2, 32}), "#b\n##\n#o\n");
  EXPECT_EQ(picture(tall, {0, 58, 2, 61}), "#o\n##\n#b\n");
  for (const auto orientation : {across, upright}) {
    const gfx::Rect whole = orientation == across ? gfx::Rect{0, 0, 100, 15}
                                                  : gfx::Rect{0, 0, 15, 100};
    const std::string rest = picture(bar(orientation, {}), whole);
    EXPECT_EQ(picture(bar(orientation, ControlState::hover), whole), rest);
    EXPECT_EQ(picture(bar(orientation, ControlState::clicked), whole), rest);
    // nothing but its line
    const std::string empty = picture(
        bar(orientation, ControlState::disabled, ControlState::disabled),
        whole);
    EXPECT_EQ(std::ranges::count(empty, 'o'), 98 * 13);
  }
  const test::Image hovered = bar(across, {}, ControlState::hover);
  EXPECT_TRUE(is_near(hovered.at(2, 1), rgb(0xDBE5F4)));
  const test::Image pressed = bar(across, {}, {}, true);
  EXPECT_TRUE(is_near(pressed.at(2, 1), rgb(0xC1C9D6)));
  EXPECT_TRUE(is_near(pressed.at(2, 13), rgb(0xDBE5F4)));
  EXPECT_EQ(count(pattern(pressed, {1, 1, 14, 14}, ink)), 40);
  EXPECT_TRUE(enlightenment16look::create_enlightenment16_look()
                  ->has_scroll_bar_arrows());
}

TEST(Enlightenment16LookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 25 with an open title; a menu of
  //   106 x 96 with a chosen item of 16, a marked one, a marked one that is
  //   chosen and one that is disabled, and the sign of a submenu; the room for
  //   a shadow; the color of an open title's text.
  // Success criteria: a menu has the color of windows in a line with the round
  //   corners of a window; the chosen item and the open title are surfaces
  //   between two black lines as measured, with the text unchanged; the mark is
  //   the cross of a check box, disabled gray; the sign has the measured three
  //   bars; no shadow.
  // Why it matters: the selected item is what a click chooses.
  const test::Image bar =
      drawn(60, 25,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_menu_bar_background(context, rect, {}, {});
              gfx::Rect title{3, 0, 37, 24};
              look.draw_menu_bar_item_background(context, title, {},
                                                 ControlState::activated);
            });
  EXPECT_EQ(picture(bar, {1, 0, 5, 2}), "ooKK\noooo\n");
  EXPECT_EQ(picture(bar, {35, 22, 39, 25}), "ggoo\nKKoo\n####\n");

  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const test::Image menu = drawn(
      106, 96,
      [=](const look::ControlLook& look, look::DrawContext& context,
          gfx::Rect& rect) {
        const gfx::Color text = context.palette.get(ColorRole::menu_item_text);
        look.draw_menu_background(context, rect, {}, {});
        EXPECT_EQ(rect, (gfx::Rect{1, 1, 105, 95}));
        gfx::Rect item{1, 32, 105, 48};
        look.draw_menu_item_background(context, item, {},
                                       ControlState::activated);
        look.draw_menu_item_mark(context, {0, 0, 18, 16}, text, {});
        look.draw_menu_item_mark(
            context, {0, 32, 18, 48},
            context.palette.get(ColorRole::menu_selected_item_text),
            ControlState::activated);
        look.draw_menu_item_mark(context, {0, 48, 18, 64}, text,
                                 ControlState::disabled);
        gfx::Rect arrow{90, 0, 100, 16};
        look.draw_arrow_shape(context, arrow, text, look::ArrowDirection::right,
                              {}, menu_tint);
      });
  EXPECT_EQ(picture(menu, {0, 0, 5, 6}),
            "ooooo\n"
            "ooo##\n"
            "oo#oo\n"
            "o#ooo\n"
            "o#ooo\n"
            "#oooo\n");
  EXPECT_EQ(picture(menu, {103, 30, 106, 34}), "oo#\noo#\nKK#\noo#\n");
  EXPECT_EQ(picture(menu, {103, 46, 106, 49}), "gg#\nKK#\noo#\n");
  EXPECT_TRUE(is_near(menu.at(60, 33), rgb(0xF5F5F5)));
  EXPECT_TRUE(is_near(menu.at(60, 70), paper));
  EXPECT_EQ(pattern(menu, {5, 4, 13, 12}, ink),
            "##....##\n"
            "###..###\n"
            ".######.\n"
            "..####..\n"
            "..####..\n"
            ".######.\n"
            "###..###\n"
            "##....##\n");
  EXPECT_EQ(count(pattern(menu, {1, 33, 18, 47}, ink)), 40);
  EXPECT_EQ(count(pattern(menu, {1, 48, 18, 64}, gray)), 40);
  EXPECT_EQ(pattern(menu, {92, 5, 97, 11}, ink),
            "#....\n"
            "#.#..\n"
            "#.#.#\n"
            "#.#.#\n"
            "#.#..\n"
            "#....\n");
  const auto look = enlightenment16look::create_enlightenment16_look();
  for (const bool dark : {false, true}) {
    EXPECT_EQ(look->menu_bar_item_text_color(
                  enlightenment16look::enlightenment16_palette(dark)),
              color(dark ? 0xE2E3E5 : 0x464646));
  }
  EXPECT_EQ(look->menu_shadow_insets(), look::Insets{});
}

TEST(Enlightenment16LookTest, DropDownsHaveAnArrow) {
  // What is tested: a drop-down of widgets::MenuField of 110 x 24 at rest,
  //   under the mouse, pressed, with the focus and disabled; a button of the
  //   same size with a menu, at rest and on.
  // Success criteria: a button with an arrow behind a line, gray when disabled;
  //   under the mouse and pressed only the part with the arrow is blue, since
  //   NewGUI writes the label in the color of the menu's items; the line of the
  //   focus where NewGUI leaves it visible.
  // Why it matters: the arrow tells it from a button.
  const auto field = [](ControlStateFlags flags) {
    return drawn(110, 24,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   look.draw_menu_field_frame(context, rect, base, base, flags);
                   // NewGUI puts its bar 2 inside, whatever the frame leaves;
                   // the bar knows nothing of the focus
                   rect = {2, 2, 108, 22};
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
  EXPECT_EQ(picture(rest, {90, 0, 110, 17}),
            "###################o\n"
            "ooooooooooooooooooo#\n"
            "ooooooooooooooooooo#\n"
            "ooroooooooooooooooo#\n"
            "ooroooooooooooooooo#\n"
            "ooroooooooooooooooo#\n"
            "ooroooooooooooooooo#\n"
            "ooroooooooooooooooo#\n"
            "oorooooiiiiiiiioooo#\n"
            "oorooooiiiiiiiioooo#\n"
            "ooroooooiiiiiiooooo#\n"
            "ooroooooiiiiiiooooo#\n"
            "oorooooooiiiioooooo#\n"
            "oorooooooiiiioooooo#\n"
            "ooroooooooiiooooooo#\n"
            "ooroooooooiiooooooo#\n"
            "ooroooooooooooooooo#\n");
  EXPECT_EQ(picture(rest, {0, 21, 4, 24}), "#ooo\n#ooo\no###\n");
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked}) {
    const test::Image blue_part = field(state);
    EXPECT_EQ(picture(blue_part, {88, 4, 98, 5}), "oooorbbbbb\n");
    EXPECT_EQ(picture(blue_part, {0, 0, 80, 24}),
              picture(rest, {0, 0, 80, 24}));
  }
  EXPECT_GT(field(ControlState::hover).at(95, 2).g,
            field(ControlState::clicked).at(95, 2).g + 20);
  EXPECT_EQ(picture(field(ControlState::focused), {0, 0, 4, 4}),
            "o###\n#fff\n#foo\n#foo\n");
  const test::Image disabled = field(ControlState::disabled);
  EXPECT_EQ(count(pattern(disabled, {80, 2, 108, 22}, ink)), 0);
  EXPECT_EQ(count(pattern(disabled, {80, 2, 108, 22}, gray)), 40);

  const auto with_menu = [](ControlStateFlags flags) {
    return drawn(110, 24,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   look.draw_button_frame(context, rect, base, base, flags);
                   look.draw_button_with_pop_up_background(context, rect, base,
                                                           flags);
                 });
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::activated)}) {
    EXPECT_EQ(count(pattern(with_menu(flags), {94, 4, 106, 20}, ink)), 40);
  }
}

TEST(Enlightenment16LookTest, SpinnersHaveAButtonAboveTheOther) {
  // What is tested: whether the look has a stepper; both buttons at rest, under
  //   the mouse, held as NewGUI's spinner says it (activated) and disabled.
  // Success criteria: it has; a button each, blue under the mouse and lit from
  //   below while held; the arrow is gray when disabled.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  EXPECT_TRUE(
      enlightenment16look::create_enlightenment16_look()->has_stepper());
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
            "o##########o\n"
            "#ooooiioooo#\n"
            "#ooooiioooo#\n"
            "#oooiiiiooo#\n"
            "#oooiiiiooo#\n"
            "#ooiiiiiioo#\n"
            "#ooiiiiiioo#\n"
            "#oiiiiiiiio#\n"
            "#oiiiiiiiio#\n"
            "#oooooooooo#\n"
            "o##########o\n");
  const test::Image held = button_of(ControlState::activated, down);
  EXPECT_EQ(picture(held, whole),
            "o##########o\n"
            "#biiiiiiiib#\n"
            "#biiiiiiiib#\n"
            "#bbiiiiiibb#\n"
            "#bbiiiiiibb#\n"
            "#bbbiiiibbb#\n"
            "#bbbiiiibbb#\n"
            "#bbbbiibbbb#\n"
            "#bbbbiibbbb#\n"
            "#bbbbbbbbbb#\n"
            "o##########o\n");
  EXPECT_TRUE(is_near(held.at(1, 1), rgb(0xC1C9D6)));
  EXPECT_TRUE(
      is_near(button_of(ControlState::hover, up).at(1, 1), rgb(0xDBE5F4)));
  const test::Image disabled = button_of(ControlState::disabled, down);
  EXPECT_EQ(count(pattern(disabled, {1, 1, 11, 10}, gray)), 40);
}

TEST(Enlightenment16LookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 80 x 23 in its states and
  //   both variants, and the backgrounds the look names for its text and for
  //   selected text.
  // Success criteria: a white box in a line; with the focus a line in a deep
  //   blue inside that, a red one when invalid; the background named is the one
  //   drawn; text can be read on the selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text.
  const auto look = enlightenment16look::create_enlightenment16_look();
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    std::string corner;
  };
  const std::string rest = "####\n#WWW\n#WWW\n#WWW\n";
  const look::Palette light =
      enlightenment16look::enlightenment16_palette(false);
  for (const Case& check :
       {Case{.name = "rest", .flags = {}, .corner = rest},
        Case{.name = "hover", .flags = ControlState::hover, .corner = rest},
        Case{.name = "focus",
             .flags = ControlState::focused,
             .corner = "####\n#fff\n#fWW\n#fWW\n"},
        Case{.name = "disabled",
             .flags = ControlState::disabled,
             .corner = rest}}) {
    SCOPED_TRACE(check.name);
    const test::Image image =
        drawn(80, 23,
              [&](const look::ControlLook& given, look::DrawContext& context,
                  gfx::Rect& rect) {
                given.draw_text_control_border(context, rect, {}, check.flags);
              });
    EXPECT_EQ(picture(image, {0, 0, 4, 4}), check.corner);
    const auto background =
        look->text_control_background(light, {}, check.flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), white));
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
    EXPECT_GT(invalid.at(50, 1).r, invalid.at(50, 1).b + 80);
    const look::Palette palette =
        enlightenment16look::enlightenment16_palette(dark);
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_GT(std::fabs(seen(*selection) -
                        seen(palette.get(ColorRole::document_text))),
              0.4F);
  }
}

TEST(Enlightenment16LookTest, FramesGroupsAndLists) {
  // What is tested: the frame of a group of 60 x 40 and its inside; that of a
  //   scroll view at rest and with the focus.
  // Success criteria: the measured lines of a sunk area around a group, with
  //   room within; a darker one around a list, which is blue when it has the
  //   focus.
  // Why it matters: NewGUI marks the chosen row alike with and without the
  //   focus; without the blue one could not see where the arrow keys go.
  gfx::Rect inside{};
  const test::Image group =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  EXPECT_EQ(picture(group, {0, 0, 3, 3}), "rrr\nroo\nroo\n");
  EXPECT_EQ(picture(group, {57, 37, 60, 40}), "ooR\nooR\nRRR\n");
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
  EXPECT_EQ(picture(list({}), {0, 0, 3, 3}), "###\n#oo\n#oo\n");
  EXPECT_EQ(picture(list(ControlState::focused), {57, 37, 60, 40}),
            "oof\noof\nfff\n");
}

TEST(Enlightenment16LookTest, SplittersLookLikeTheBarBelowAWindow) {
  // What is tested: the splitter of a split view beside each other, 6 x 60,
  //   and of one above each other, 60 x 6.
  // Success criteria: the measured gray of the bar below a window between two
  //   lines; beside each other the lines are at the left and the right.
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
  const test::Image level = splitter(60, 6);
  std::int32_t row = 0;
  for (const std::uint32_t expected :
       {0x525252U, 0xEFEFEFU, 0xEFEFEFU, 0xEFEFEFU, 0xEFEFEFU, 0x525252U}) {
    EXPECT_TRUE(is_near(level.at(0, row), rgb(expected))) << row;
    EXPECT_TRUE(is_near(level.at(59, row), rgb(expected))) << row;
    row++;
  }
  EXPECT_EQ(picture(splitter(6, 60), {0, 0, 6, 1}), "#oooo#\n");
  EXPECT_EQ(picture(splitter(6, 60), {0, 59, 6, 60}), "#oooo#\n");
}

TEST(Enlightenment16LookTest, WritesAllLabelsPlain) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: all are plain; the titles have the color of the text; the
  //   look wants the desktop's font.
  // Why it matters: the original writes them so, and a title in the wrong color
  // could not be read in dark windows.
  const auto look = enlightenment16look::create_enlightenment16_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  for (const bool dark : {false, true}) {
    const look::Palette palette =
        enlightenment16look::enlightenment16_palette(dark);
    EXPECT_EQ(look->column_title_text_color(palette),
              palette.get(ColorRole::panel_text));
  }
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(Enlightenment16LookTest, FillsTheChosenRow) {
  // What is tested: a row of 100 x 21 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest, under the mouse and pressed; the
  //   arrow of a closed and an open row.
  // Success criteria: the blue of a window's button under the mouse from edge
  // to
  //   edge with text that can be read; the mouse marks nothing; column titles
  //   are gray surfaces with a line at the right and below, lit from below
  //   while held; the arrows are the look's.
  // Why it matters: the selection is what the next command acts on.
  const auto look = enlightenment16look::create_enlightenment16_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const bool dark : {false, true}) {
    const look::Palette palette =
        enlightenment16look::enlightenment16_palette(dark);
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
      const Rgba8 chosen = rgb(dark ? 0x657289 : 0xBFC8D5);
      EXPECT_TRUE(is_near(row(selected).at(0, 0), chosen));
      EXPECT_TRUE(is_near(row(selected).at(99, 20), chosen));
      EXPECT_EQ(row(ControlState::hover).at(50, 10), row({}).at(50, 10));
      EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
                color(dark ? 0xFFFFFF : 0x464646));
      EXPECT_EQ(look->list_item_text_color(palette, {}, kind),
                color(dark ? 0xE2E3E5 : 0x464646));
      EXPECT_EQ(look->list_background(palette, kind),
                color(dark ? 0x2B2C2F : 0xFFFFFF));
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
    EXPECT_EQ(picture(title(flags), {0, 0, 3, 2}), "ooo\nooo\n");
    EXPECT_EQ(picture(title(flags), {77, 17, 80, 20}), "oo#\noo#\n###\n");
    EXPECT_GT(title(flags).at(40, 1).g, title(flags).at(40, 17).g + 20);
  }
  const test::Image held = title(ControlState::clicked);
  EXPECT_LT(held.at(40, 1).g, held.at(40, 17).g - 20);
  const auto latch = [](bool open) {
    return drawn(9, 9,
                 [open](const look::ControlLook& given,
                        look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_list_latch(context, rect, {}, open, {},
                                         look::ListKind::outline);
                 });
  };
  EXPECT_EQ(pattern(latch(true), {0, 0, 8, 8}, ink),
            "########\n"
            "########\n"
            ".######.\n"
            ".######.\n"
            "..####..\n"
            "..####..\n"
            "...##...\n"
            "...##...\n");
  EXPECT_EQ(pattern(latch(false), {0, 0, 8, 8}, ink),
            "##......\n"
            "####....\n"
            "######..\n"
            "########\n"
            "########\n"
            "######..\n"
            "####....\n"
            "##......\n");
}

TEST(Enlightenment16LookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: a line of the font and 8 pixels for buttons and
  //   drop-downs and at least 8 for text fields; the marks and the switch are
  //   10 and 36 x 16 times the font's size over 12, rounded.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = enlightenment16look::create_enlightenment16_look();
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
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(10 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(36 * factor), std::round(16 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 1);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(Enlightenment16LookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = enlightenment16look::create_enlightenment16_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette =
      enlightenment16look::enlightenment16_palette(false);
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

// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libriscoslook/risc_os_look.hpp>

#include <gtest/gtest.h>
#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/display_list.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/glyph_run.hpp>
#include <libngui/gfx/image_registry.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/skia_backend.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/test/image.hpp>
#include <libngui/test/look_calls.hpp>
#include <libngui/test/render.hpp>
#include <libngui/text/text_system.hpp>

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
test::Image drawn(float width, float height, const Drawing& draw) {
  const look::Palette palette = riscoslook::risc_os_palette(false);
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
  draw(*riscoslook::create_risc_os_look(), context, rect);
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

test::Image button(ControlStateFlags flags) {
  return drawn(80, 26,
               [flags](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                 const gfx::Color base{};
                 look.draw_button_frame(context, rect, base, base, flags);
                 look.draw_button_background(context, rect, base, flags);
               });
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

TEST(RiscOsLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_risc_os_look() twice in one registry, and
  // find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "risc-os",
  //   the name "RISC OS" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(riscoslook::register_risc_os_look(registry).has_value());
  const auto again = riscoslook::register_risc_os_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(riscoslook::risc_os_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "risc-os");
  EXPECT_EQ(info.display_name, "RISC OS");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(RiscOsLookTest, SuppliesTheColorsOfRiscOs) {
  // What is tested: risc_os_palette() without an accent and
  //   ControlLook::colors().
  // Success criteria: the measured colors: light gray windows, white fields,
  //   lists and menus, black for texts, lines and what is chosen, whose text is
  //   white, a cream title bar with the focus and a gray one without; the look
  //   supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors.
  const look::Palette palette = riscoslook::risc_os_palette(false);
  struct Expected {
    ColorRole role;
    std::uint32_t color;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background, .color = 0xDDDDDD},
        Expected{.role = ColorRole::panel_text, .color = 0x000000},
        Expected{.role = ColorRole::document_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::list_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::list_selected_background,
                 .color = 0x000000},
        Expected{.role = ColorRole::list_selected_item_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::menu_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::menu_selected_background,
                 .color = 0x000000},
        Expected{.role = ColorRole::menu_selected_item_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::status_bar, .color = 0x777777},
        Expected{.role = ColorRole::window_border, .color = 0x000000},
        Expected{.role = ColorRole::window_tab, .color = 0xEEEEBB},
        Expected{.role = ColorRole::window_inactive_tab, .color = 0xBBBBBB},
        Expected{.role = ColorRole::window_text, .color = 0x000000}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(palette.get(check.role)), rgb(check.color)));
  }
  const auto supplied =
      riscoslook::create_risc_os_look()->colors(false, std::nullopt);
  if (!supplied.has_value()) {
    FAIL() << "the look supplies no palette";
  }
  for (int i = 0; i <= static_cast<int>(ColorRole::failure); i++) {
    const auto role = static_cast<ColorRole>(i);
    EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
  }
}

TEST(RiscOsLookTest, HasReadableDarkColors) {
  // What is tested: every text of the dark palette on what it stands on.
  // Success criteria: a contrast of 4.5 : 1, which the accessibility guidelines
  //   (WCAG 2) ask of text; windows are darker than their text, and what is
  //   chosen is lighter, as it exchanges the two.
  // Why it matters: these colors are the look's own; no original vouches for
  //   them.
  const look::Palette palette = riscoslook::risc_os_palette(true);
  const auto luminance = [&palette](ColorRole role) {
    const auto linear = [](float value) {
      return value <= 0.04045F ? value / 12.92F
                               : std::pow((value + 0.055F) / 1.055F, 2.4F);
    };
    const gfx::Color given = palette.get(role);
    return (0.2126F * linear(given.r)) + (0.7152F * linear(given.g)) +
           (0.0722F * linear(given.b));
  };
  for (const auto& [text, below] :
       {std::pair{ColorRole::panel_text, ColorRole::panel_background},
        std::pair{ColorRole::document_text, ColorRole::document_background},
        std::pair{ColorRole::list_item_text, ColorRole::list_background},
        std::pair{ColorRole::menu_item_text, ColorRole::menu_background},
        std::pair{ColorRole::link_text, ColorRole::document_background},
        std::pair{ColorRole::failure, ColorRole::document_background},
        std::pair{ColorRole::window_text, ColorRole::window_tab},
        std::pair{ColorRole::window_inactive_text,
                  ColorRole::window_inactive_tab},
        std::pair{ColorRole::menu_selected_item_text,
                  ColorRole::menu_selected_background},
        std::pair{ColorRole::list_selected_item_text,
                  ColorRole::list_selected_background}}) {
    SCOPED_TRACE(static_cast<int>(text));
    const bool chosen = text == ColorRole::menu_selected_item_text ||
                        text == ColorRole::list_selected_item_text;
    const float light = luminance(chosen ? below : text);
    const float dark = luminance(chosen ? text : below);
    EXPECT_GT(light, dark);
    EXPECT_GE((light + 0.05F) / (dark + 0.05F), 4.5F);
  }
}

TEST(RiscOsLookTest, FollowsAnotherAccent) {
  // What is tested: risc_os_palette() with a green accent and with an invalid
  //   one.
  // Success criteria: progress bars are the green, the bars of a list let its
  //   text through; windows, title bars and what is chosen stay; the invalid
  //   color (a NaN) gives the look's gray.
  // Why it matters: text over a full color could not be read, a NaN would draw
  //   nothing.
  const gfx::Color accent = color(0x3A9104);
  const look::Palette own = riscoslook::risc_os_palette(false);
  const look::Palette palette = riscoslook::risc_os_palette(false, accent);
  EXPECT_EQ(palette.get(ColorRole::status_bar), accent);
  EXPECT_LT(palette.get(ColorRole::control_highlight).a, 0.5F);
  EXPECT_EQ(palette.get(ColorRole::control_highlight).g, accent.g);
  for (const ColorRole role :
       {ColorRole::panel_background, ColorRole::menu_selected_background,
        ColorRole::list_selected_background, ColorRole::window_tab}) {
    EXPECT_EQ(palette.get(role), own.get(role)) << static_cast<int>(role);
  }

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(
      riscoslook::risc_os_palette(false, broken).get(ColorRole::status_bar),
      color(0x777777));
}

TEST(RiscOsLookTest, DrawsButtonsAsRiscOs) {
  // What is tested: a button of 80 x 26 in every state: its edge and its
  //   surface.
  // Success criteria: the measured colors: an edge of two pixels, white above
  //   and at the left and dark below and at the right, the other way round and
  //   filled when pressed or on; a cream frame with a line around it in the
  //   default button; lighter when disabled; the mouse changes nothing.
  // Why it matters: the edge is all that tells a button from the window, and
  //   whether it is down.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    bool sunken = false;
  };
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}},
      {.name = "hover", .flags = ControlState::hover},
      {.name = "pressed", .flags = ControlState::clicked, .sunken = true},
      {.name = "on", .flags = ControlState::activated, .sunken = true}};
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    const Rgba8 upper = rgb(check.sunken ? 0x777777 : 0xFFFFFF);
    const Rgba8 lower = rgb(check.sunken ? 0xFFFFFF : 0x777777);
    const Rgba8 inside = rgb(check.sunken ? 0x999999 : 0xDDDDDD);
    for (const std::int32_t line : {0, 1}) {
      EXPECT_TRUE(is_near(image.at(40, line), upper));
      EXPECT_TRUE(is_near(image.at(line, 13), upper));
      EXPECT_TRUE(is_near(image.at(79 - line, 13), lower));
      EXPECT_TRUE(is_near(image.at(40, 25 - line), lower));
    }
    for (const std::int32_t y : {2, 13, 23}) {
      EXPECT_TRUE(is_near(image.at(40, y), inside)) << y;
    }
  }

  const test::Image standard = button(ControlState::default_button);
  EXPECT_TRUE(is_near(standard.at(40, 0), rgb(0x777777)));
  EXPECT_TRUE(is_near(standard.at(40, 1), rgb(0xEEEEBB)));
  EXPECT_TRUE(is_near(standard.at(40, 2), rgb(0xEEEEBB)));
  EXPECT_TRUE(is_near(standard.at(40, 3), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(standard.at(40, 13), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(standard.at(40, 22), rgb(0x777777)));
  EXPECT_TRUE(is_near(standard.at(40, 24), rgb(0xEEEEBB)));
  EXPECT_TRUE(is_near(standard.at(40, 25), rgb(0xFFFFFF)));
  const test::Image disabled = button(ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(40, 0), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(disabled.at(40, 13), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(disabled.at(40, 25), rgb(0xBBBBBB)));
}

TEST(RiscOsLookTest, FramesTheFocus) {
  // What is tested: a button with the focus, and one that is disabled too.
  // Success criteria: a black line right inside the edge, and nothing else;
  //   none on the disabled one.
  // Why it matters: who works with the keyboard sees by it alone where a key
  //   goes.
  const test::Image focused = button(ControlState::focused);
  const Rgba8 black = rgb(0x000000);
  EXPECT_TRUE(is_near(focused.at(40, 1), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(focused.at(40, 2), black));
  EXPECT_TRUE(is_near(focused.at(40, 3), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(focused.at(2, 13), black));
  EXPECT_TRUE(is_near(focused.at(77, 13), black));
  EXPECT_TRUE(is_near(focused.at(40, 23), black));
  EXPECT_TRUE(
      is_near(button(ControlState::focused | ControlState::disabled).at(40, 2),
              rgb(0xEEEEEE)));
}

TEST(RiscOsLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled under the mouse, under the
  //   mouse and pressed.
  // Success criteria: nothing in the first two cases, a raised edge under the
  //   mouse, a sunken one when pressed.
  // Why it matters: tool bars are made of them; one that shows no answer to
  //   the mouse looks like a picture.
  const ControlStateFlags flat = ControlState::flat;
  const Rgba8 window = rgb(0xDDDDDD);
  EXPECT_TRUE(is_near(button(flat).at(40, 0), window));
  EXPECT_TRUE(is_near(
      button(flat | ControlState::hover | ControlState::disabled).at(40, 0),
      window));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::hover).at(40, 0), rgb(0xFFFFFF)));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::clicked).at(40, 0), rgb(0x777777)));
}

TEST(RiscOsLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: both controls in a square of 22, off, on, between on and
  //   off, pressed, disabled and with the focus.
  // Success criteria: a raised box, sunken when on or pressed; a black tick in
  //   it, a gray one when disabled, a bar between on and off; a round knob that
  //   sinks with a green ball in it; a black line inside the edge with the
  //   focus.
  // Why it matters: the sign is the control's value.
  const auto mark = [](bool radio, ControlStateFlags flags) {
    return drawn(22, 22,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   if (radio) {
                     look.draw_radio_button(context, rect, {}, flags);
                   } else {
                     look.draw_check_box(context, rect, {}, flags);
                   }
                 });
  };
  const ControlStateFlags on = ControlState::activated;
  const Rgba8 black = rgb(0x000000);
  // the tick crosses (8, 15)
  const test::Image off_box = mark(false, {});
  EXPECT_TRUE(is_near(off_box.at(11, 0), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(off_box.at(8, 15), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(off_box.at(11, 21), rgb(0x777777)));
  const test::Image on_box = mark(false, on);
  EXPECT_TRUE(is_near(on_box.at(11, 0), rgb(0x777777)));
  EXPECT_TRUE(is_near(on_box.at(8, 15), black, 20));
  EXPECT_TRUE(is_near(on_box.at(5, 5), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(on_box.at(11, 21), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(mark(false, on | ControlState::disabled).at(8, 15),
                      rgb(0x808080), 20));
  EXPECT_TRUE(is_near(mark(false, ControlState::partially_activated).at(11, 11),
                      black));
  const test::Image held = mark(false, ControlState::clicked);
  EXPECT_TRUE(is_near(held.at(11, 0), rgb(0x777777)));
  EXPECT_TRUE(is_near(held.at(8, 15), rgb(0xCCCCCC)));

  EXPECT_TRUE(is_near(mark(true, {}).at(11, 11), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(mark(true, on).at(11, 11), rgb(0x77DD77)));
  EXPECT_TRUE(is_near(mark(true, on).at(5, 11), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(mark(true, {}).at(0, 0), rgb(0xDDDDDD)));
  const Rgba8 pale = mark(true, on | ControlState::disabled).at(11, 11);
  EXPECT_GT(pale.r, 0x90);
  EXPECT_GT(pale.g, pale.r);
  EXPECT_TRUE(is_near(mark(false, ControlState::focused).at(11, 2), black));
  EXPECT_TRUE(is_near(mark(true, ControlState::focused).at(11, 0), black));
}

TEST(RiscOsLookTest, ColorsLabels) {
  // What is tested: a label drawn by each of the four ways a look has: with the
  //   panel's color, with another one, disabled, and a control's label without
  //   a color.
  // Success criteria: drawn once each; both colors as given, the measured gray
  //   when disabled, black for the control.
  // Why it matters: the gray is how one sees that a control cannot be used.
  const OneGlyphText text;
  const look::Palette palette = riscoslook::risc_os_palette(false);
  const gfx::Color black = palette.get(ColorRole::panel_text);
  const gfx::Color white = color(0xFFFFFF);
  const gfx::Color base = palette.get(ColorRole::panel_background);
  const layout::Alignment middle{
      .horizontal = layout::HorizontalAlignment::center,
      .vertical = layout::VerticalAlignment::middle};
  const auto look = riscoslook::create_risc_os_look();
  const auto written = [&](int way, ControlStateFlags flags,
                           const gfx::Color* ink) {
    const gfx::Rect area{0, 0, 80, 30};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    switch (way) {
      case 0:
        look->draw_label(context, "Look", area, base, flags, ink);
        break;
      case 1:
        look->draw_label(context, "Look", area, base, flags, middle, ink);
        break;
      case 2:
        look->draw_label(context, "Look", base, flags, gfx::Point{5, 20}, ink);
        break;
      default:
        look->draw_label(context, "Look", gfx::ImageHandle{}, area, base, flags,
                         middle, ink);
        break;
    }
    std::vector<Rgba8> runs;
    const gfx::DisplayListRef list = canvas.finish();
    for (const gfx::Op operation : list->ops()) {
      if (operation.code() == gfx::OpCode::draw_glyph_run) {
        runs.push_back(pixel(operation.as<gfx::GlyphRunRecord>().color));
      }
    }
    return runs;
  };
  struct Case {
    const char* name;
    ControlStateFlags flags;
    const gfx::Color* ink;
    std::uint32_t expected;
  };
  const std::vector<Case> cases{
      {.name = "panel", .flags = {}, .ink = &black, .expected = 0x000000},
      {.name = "own color", .flags = {}, .ink = &white, .expected = 0xFFFFFF},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .ink = &black,
       .expected = 0x808080},
      {.name = "control",
       .flags = ControlState::is_control,
       .ink = nullptr,
       .expected = 0x000000}};
  for (int way = 0; way < 4; way++) {
    for (const Case& check : cases) {
      SCOPED_TRACE(testing::Message() << way << ' ' << check.name);
      const std::vector<Rgba8> runs = written(way, check.flags, check.ink);
      ASSERT_EQ(runs.size(), 1U);
      EXPECT_TRUE(is_near(runs[0], rgb(check.expected)));
    }
  }
}

TEST(RiscOsLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xDDDDDD)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(RiscOsLookTest, SwitchesMoveTheirKnob) {
  // What is tested: a switch of 40 x 20, off and on.
  // Success criteria: off, the raised knob is at the left and the frame beside
  //   it white; on, the knob is at the right and the frame filled.
  // Why it matters: NewGUI has this control and RISC OS had not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(40, 20,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const test::Image off = toggle({});
  EXPECT_TRUE(is_near(off.at(10, 10), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(off.at(30, 10), rgb(0xFFFFFF)));
  const test::Image on = toggle(ControlState::activated);
  EXPECT_TRUE(is_near(on.at(10, 10), rgb(0x777777)));
  EXPECT_TRUE(is_near(on.at(30, 10), rgb(0xDDDDDD)));
}

TEST(RiscOsLookTest, FillsProgressBars) {
  // What is tested: a progress bar of 100 x 24 filled to 40, and one whose
  //   position lies beyond its end.
  // Success criteria: a sunken frame 16 high in the middle, in it 3 of the
  //   window's color around a white bar of 6, which has the color up to the
  //   position; the color never leaves the bar.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position) {
    return drawn(100, 24,
                 [position](const look::ControlLook& look,
                            look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(0x0000AA),
                                        position);
                 });
  };
  const test::Image part = progress(40);
  EXPECT_TRUE(is_near(part.at(20, 3), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(part.at(20, 4), rgb(0x777777)));
  EXPECT_TRUE(is_near(part.at(20, 8), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(part.at(20, 9), rgb(0x0000AA)));
  EXPECT_TRUE(is_near(part.at(20, 14), rgb(0x0000AA)));
  EXPECT_TRUE(is_near(part.at(20, 15), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(part.at(20, 19), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(part.at(5, 12), rgb(0x0000AA)));
  EXPECT_TRUE(is_near(part.at(39, 12), rgb(0x0000AA)));
  EXPECT_TRUE(is_near(part.at(40, 12), rgb(0xFFFFFF)));
  const test::Image full = progress(1e6F);
  EXPECT_TRUE(is_near(full.at(94, 12), rgb(0x0000AA)));
  EXPECT_TRUE(is_near(full.at(95, 12), rgb(0xDDDDDD)));
}

TEST(RiscOsLookTest, FillsSlidersUpToTheirValue) {
  // What is tested: a slider's bar of 100 x 7 in a view of 120 x 27, with the
  //   look's color and with another one before the value at 40 percent,
  //   horizontal and vertical, with the focus, and what is drawn as its thumb.
  // Success criteria: a sunken frame around the bar, which is white after the
  //   value and before it, from below when vertical, dark gray or of the color
  //   asked for; a black line around the bar with the focus; no thumb, though
  //   the look asks for the room of the frame.
  // Why it matters: where the color ends is the slider's value, as RISC OS has
  //   no thumb; the line says which slider the keys move.
  const auto slider = [](bool horizontal, bool filled,
                         ControlStateFlags flags) {
    return drawn(
        horizontal ? 120 : 27, horizontal ? 27 : 120,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          const auto orientation = horizontal ? layout::Orientation::horizontal
                                              : layout::Orientation::vertical;
          const gfx::Color bar = look.slider_bar_color(context.palette, {});
          look.draw_slider_bar(context, rect.inset_by_copy(10, 10), {},
                               filled ? color(0x00FF00) : bar, bar, 0.4F, flags,
                               orientation);
          look.draw_slider_thumb(context, rect, {}, flags, orientation);
        });
  };
  const test::Image plain = slider(true, false, {});
  // the bar is 6 high, from 10 to 16
  EXPECT_TRUE(is_near(plain.at(60, 4), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(plain.at(60, 5), rgb(0x777777)));
  EXPECT_TRUE(is_near(plain.at(60, 7), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(plain.at(30, 10), rgb(0x777777)));
  EXPECT_TRUE(is_near(plain.at(49, 15), rgb(0x777777)));
  EXPECT_TRUE(is_near(plain.at(50, 10), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(plain.at(109, 12), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(plain.at(110, 12), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(plain.at(60, 19), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(plain.at(5, 12), rgb(0x777777)));
  const test::Image across = slider(true, true, {});
  EXPECT_TRUE(is_near(across.at(30, 12), rgb(0x00FF00)));
  EXPECT_TRUE(is_near(across.at(70, 12), rgb(0xFFFFFF)));
  const test::Image upright = slider(false, true, {});
  EXPECT_TRUE(is_near(upright.at(12, 100), rgb(0x00FF00)));
  EXPECT_TRUE(is_near(upright.at(12, 40), rgb(0xFFFFFF)));
  const test::Image focused = slider(true, false, ControlState::focused);
  EXPECT_TRUE(is_near(focused.at(60, 9), rgb(0x000000)));
  EXPECT_TRUE(is_near(focused.at(9, 12), rgb(0x000000)));

  const auto look = riscoslook::create_risc_os_look();
  const auto size = look->slider_thumb_size(text::TextSystem::get_default(),
                                            layout::Orientation::horizontal);
  if (!size.has_value()) {
    FAIL() << "the look names no size";
  }
  EXPECT_EQ(size->h, 16);
}

TEST(RiscOsLookTest, PutsTheMarksOfASliderOnItsFrame) {
  // What is tested: the marks of a slider's bar of 101 x 7, eleven above and
  //   below, and a million of them.
  // Success criteria: 4 long, right outside the frame around the bar, a light
  //   line and a dark one beside it, the first at the left end and the last at
  //   the right one; the drawing ends however many an application asks for.
  // Why it matters: the marks are the scale; one for each of a million would
  //   hang the application.
  const auto marks = [](std::int32_t count) {
    return drawn(101, 30,
                 [count](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   // the bar with the 6 pixels NewGUI adds
                   gfx::Rect around{0, 5, 101, 24};
                   look.draw_slider_hash_marks(context, around, {}, count,
                                               HashMarkLocation::both, {},
                                               layout::Orientation::horizontal);
                   rect = around;
                 });
  };
  const test::Image few = marks(11);
  // the bar lies from 11 to 18, its frame from 6 to 23
  for (const std::int32_t y : {2, 5, 23, 26}) {
    EXPECT_TRUE(is_near(few.at(0, y), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(few.at(1, y), rgb(0x777777)));
    EXPECT_TRUE(is_near(few.at(99, y), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(few.at(100, y), rgb(0x777777)));
  }
  EXPECT_TRUE(is_near(few.at(0, 6), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(few.at(0, 22), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(few.at(5, 24), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(marks(1000000).at(0, 24), rgb(0xFFFFFF)));
}

TEST(RiscOsLookTest, KeepsTheFocusInsideATab) {
  // What is tested: the selected tab of 60 x 24 with and without the focus, at
  //   each side of a tab view.
  // Success criteria: the two differ by a black line inside the tab's edge, and
  //   not in the 4 pixels between the tab and its page.
  // Why it matters: a line there would look like a part of the page's edge.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const bool level =
        side == look::Border::top || side == look::Border::bottom;
    const std::int32_t width = level ? 60 : 24;
    const std::int32_t height = level ? 24 : 60;
    const auto tab = [=](ControlStateFlags flags) {
      return drawn(static_cast<float>(width), static_cast<float>(height),
                   [=](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                     look.draw_active_tab(context, rect, {}, flags,
                                          look::all_borders, side, 0, 0, 0, 1);
                   });
    };
    // the distance from the page's side
    const auto from_page = [=](std::int32_t x, std::int32_t y) {
      switch (side) {
        case look::Border::top:
          return height - 1 - y;
        case look::Border::bottom:
          return y;
        case look::Border::left:
          return width - 1 - x;
        case look::Border::right:
          return x;
      }
      return 0;
    };
    const test::Image rest = tab({});
    const test::Image focused = tab(ControlState::focused);
    int black = 0;
    for (std::int32_t y = 0; y < height; ++y) {
      for (std::int32_t x = 0; x < width; ++x) {
        if (is_near(focused.at(x, y), rest.at(x, y))) {
          continue;
        }
        EXPECT_GE(from_page(x, y), 4) << x << ' ' << y;
        EXPECT_TRUE(is_near(focused.at(x, y), rgb(0x000000)));
        ++black;
      }
    }
    // around what the edges leave of the tab of 60 x 20
    EXPECT_EQ(black, (2 * (56 + 16)) - 4);
  }
}

TEST(RiscOsLookTest, SinksTheSelectedTab) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, in the bar the look draws.
  // Success criteria: the selected one is sunken and filled, the other one
  //   raised, whatever the side; a gap of the window's color between them and
  //   the carved line that is the page's edge.
  // Why it matters: tabs can be at any side of their page, but the light always
  //   comes from the upper left; nothing but the edge says which is selected.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const auto tab = [side](bool selected) {
      return drawn(
          40, 40,
          [=](const look::ControlLook& look, look::DrawContext& context,
              gfx::Rect& rect) {
            gfx::Rect bar = rect;
            look.draw_tab_frame(context, bar, {}, {}, look::all_borders,
                                BorderStyle::fancy, side);
            if (selected) {
              look.draw_active_tab(context, rect, {}, {}, look::all_borders,
                                   side, 1, 1, 0, 2);
            } else {
              look.draw_inactive_tab(context, rect, {}, {}, look::all_borders,
                                     side, 0, 1, 0, 2);
            }
          });
    };
    // the pixel \a depth from the bar's outer edge, in its middle
    const auto at_depth = [side](const test::Image& image, std::int32_t depth) {
      constexpr std::int32_t middle = 20;
      switch (side) {
        case look::Border::top:
          return image.at(middle, depth);
        case look::Border::bottom:
          return image.at(middle, 39 - depth);
        case look::Border::left:
          return image.at(depth, middle);
        case look::Border::right:
          return image.at(39 - depth, middle);
      }
      return Rgba8{};
    };
    const Rgba8 light = rgb(0xFFFFFF);
    const Rgba8 dark = rgb(0x777777);
    const Rgba8 line = rgb(0xBBBBBB);
    // whether the bar's outer edge is above or at the left
    const bool lit = side == look::Border::top || side == look::Border::left;
    for (const bool selected : {true, false}) {
      SCOPED_TRACE(selected);
      const test::Image image = tab(selected);
      EXPECT_TRUE(is_near(at_depth(image, 0), lit == selected ? dark : light));
      EXPECT_TRUE(
          is_near(at_depth(image, 17), rgb(selected ? 0x999999 : 0xDDDDDD)));
      EXPECT_TRUE(is_near(at_depth(image, 35), lit == selected ? light : dark));
      EXPECT_TRUE(is_near(at_depth(image, 36), rgb(0xDDDDDD)));
      EXPECT_TRUE(is_near(at_depth(image, 38), lit ? line : light));
      EXPECT_TRUE(is_near(at_depth(image, 39), lit ? light : line));
    }
  }
}

TEST(RiscOsLookTest, LaysTheThumbIntoTwoGrooves) {
  // What is tested: a scroll bar of 21 x 120 and one of 120 x 21 with a thumb
  //   from 30 to 70, at rest and with nothing to scroll, and the button at its
  //   end in every direction, at rest, pressed and disabled.
  // Success criteria: black lines around and beside the buttons, between them a
  //   dark groove and a lighter one, in them a raised slab that leaves 3 free
  //   on either side and is as long as the bar with nothing to scroll; buttons
  //   raised as the frame of a window, sunken when pressed, with a triangle
  //   whose left edge is dark.
  // Why it matters: the length of the thumb says how much there is to see.
  const auto bar = [](bool upright, ControlStateFlags flags) {
    return drawn(
        upright ? 21 : 120, upright ? 120 : 21,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          const auto orientation = upright ? layout::Orientation::vertical
                                           : layout::Orientation::horizontal;
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 30, 20, 70} : gfx::Rect{30, 1, 70, 20};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const test::Image upright = bar(true, {});
  const test::Image across = bar(false, {});
  // \a depth across the bar, \a along it
  const auto expect_at = [&](std::int32_t depth, std::int32_t along,
                             std::uint32_t expected) {
    SCOPED_TRACE(testing::Message() << depth << ", " << along);
    EXPECT_TRUE(is_near(upright.at(depth, along), rgb(expected)));
    EXPECT_TRUE(is_near(across.at(along, depth), rgb(expected)));
  };
  expect_at(0, 60, 0x000000);
  expect_at(20, 60, 0x000000);
  expect_at(10, 20, 0x000000);
  expect_at(10, 99, 0x000000);
  // the slab, its light and its shade
  expect_at(3, 50, 0x666666);
  expect_at(4, 50, 0xFFFFFF);
  expect_at(10, 50, 0xDEDEDE);
  expect_at(16, 50, 0x898989);
  expect_at(17, 50, 0x666666);
  expect_at(10, 30, 0xFFFFFF);
  expect_at(10, 69, 0x898989);
  // the grooves
  EXPECT_LT(upright.at(10, 85).g, 0x40);
  EXPECT_GT(upright.at(11, 85).g, 0xC0);
  EXPECT_LT(upright.at(15, 85).g, 0xA0);
  const test::Image full = bar(true, ControlState::disabled);
  EXPECT_TRUE(is_near(full.at(10, 21), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(full.at(10, 60), rgb(0xDEDEDE)));
  EXPECT_TRUE(is_near(full.at(10, 98), rgb(0x898989)));

  using Direction = look::ArrowDirection;
  const auto end = [](Direction direction, ControlStateFlags flags, bool down) {
    return drawn(19, 19,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_scroll_bar_button(
                       context, rect, {}, {}, flags, direction,
                       layout::Orientation::vertical, down);
                 });
  };
  struct Tip {
    Direction direction;
    std::int32_t x;
    std::int32_t y;
  };
  for (const Tip& tip : {Tip{.direction = Direction::up, .x = 9, .y = 4},
                         Tip{.direction = Direction::down, .x = 9, .y = 14},
                         Tip{.direction = Direction::left, .x = 4, .y = 9},
                         Tip{.direction = Direction::right, .x = 14, .y = 9}}) {
    SCOPED_TRACE(static_cast<int>(tip.direction));
    const test::Image rest = end(tip.direction, {}, false);
    EXPECT_LT(rest.at(tip.x, tip.y).g, 0x70);
    // away from the tip there is nothing of it
    EXPECT_TRUE(is_near(rest.at(4, 16), rgb(0xC6C6C6)));
    EXPECT_TRUE(is_near(rest.at(9, 0), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(rest.at(9, 1), rgb(0xDDDDDD)));
    EXPECT_TRUE(is_near(rest.at(9, 17), rgb(0x999999)));
    EXPECT_TRUE(is_near(rest.at(9, 18), rgb(0x777777)));
    const test::Image pressed = end(tip.direction, {}, true);
    EXPECT_LT(pressed.at(tip.x, tip.y).g, 0x70);
    EXPECT_TRUE(is_near(pressed.at(9, 0), rgb(0x777777)));
    EXPECT_TRUE(is_near(pressed.at(4, 16), rgb(0xA8A8A8)));
    EXPECT_TRUE(is_near(pressed.at(9, 18), rgb(0xFFFFFF)));
    EXPECT_TRUE(
        is_near(end(tip.direction, ControlState::disabled, true).at(9, 0),
                rgb(0xFFFFFF)));
  }
  EXPECT_TRUE(riscoslook::create_risc_os_look()->has_scroll_bar_arrows());
}

// Where the pixels of an image are that differ from the window.
struct Balance {
  int count = 0;
  int right = 0;  // how many more right of the middle than left of it
  int below = 0;  // how many more below the middle than above it
};

Balance balance_of(const test::Image& image, std::int32_t width,
                   std::int32_t height) {
  const auto side = [](std::int32_t at, std::int32_t size) {
    const std::int32_t middle = size / 2;
    return static_cast<int>(at > middle) - static_cast<int>(at < middle);
  };
  Balance balance;
  for (std::int32_t y = 0; y < height; y++) {
    for (std::int32_t x = 0; x < width; x++) {
      if (!is_near(image.at(x, y), rgb(0xDDDDDD))) {
        balance.count++;
        balance.right += side(x, width);
        balance.below += side(y, height);
      }
    }
  }
  return balance;
}

TEST(RiscOsLookTest, PointsTrianglesWhereAsked) {
  // What is tested: draw_arrow_shape() in all eight directions in an area of
  //   21 x 21, and downwards in one 3 wide.
  // Success criteria: a gray triangle whose base, which has more pixels, lies
  //   on the side the arrow does not point to; an arrow into a corner has more
  //   of them there; in the narrow area it is as large.
  // Why it matters: a menu whose triangle points elsewhere misleads, and the
  //   button beside a color is that narrow, where only a dot would be left.
  using Direction = look::ArrowDirection;
  const auto image_of = [](std::int32_t width, Direction direction) {
    return drawn(static_cast<float>(width), 21,
                 [direction](const look::ControlLook& look,
                             look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_arrow_shape(context, rect, {}, direction, {}, 1);
                 });
  };
  const auto arrow = [&](std::int32_t width, Direction direction) {
    return balance_of(image_of(width, direction), width, 21);
  };
  EXPECT_TRUE(is_near(image_of(21, Direction::down).at(10, 10), rgb(0x777777)));
  EXPECT_LT(arrow(21, Direction::down).below, 0);
  EXPECT_GT(arrow(21, Direction::up).below, 0);
  EXPECT_LT(arrow(21, Direction::right).right, 0);
  EXPECT_GT(arrow(21, Direction::left).right, 0);
  EXPECT_LT(arrow(21, Direction::left_up).below, 0);
  EXPECT_LT(arrow(21, Direction::left_up).right, 0);
  EXPECT_LT(arrow(21, Direction::right_up).below, 0);
  EXPECT_GT(arrow(21, Direction::right_up).right, 0);
  EXPECT_GT(arrow(21, Direction::right_down).below, 0);
  EXPECT_GT(arrow(21, Direction::right_down).right, 0);
  EXPECT_GT(arrow(21, Direction::left_down).below, 0);
  EXPECT_LT(arrow(21, Direction::left_down).right, 0);
  // the middle three pixels of its rows of 9, 7, 5, 3 and 1
  EXPECT_EQ(arrow(3, Direction::down).count, 13);
}

TEST(RiscOsLookTest, KeepsTheSignsOfADarkWindowVisible) {
  // What is tested: the triangle in the dark palette.
  // Success criteria: it is much lighter than the window.
  // Why it matters: a dark triangle on a dark window cannot be seen;
  //   then nothing would say that a button has a menu.
  const look::Palette palette = riscoslook::risc_os_palette(true);
  const gfx::Rect area{0, 0, 21, 21};
  gfx::Canvas canvas(area);
  canvas.fill_rect(area, {.color = palette.get(ColorRole::panel_background)});
  const gfx::extension::Caps caps;
  look::DrawContext context{.canvas = canvas,
                            .caps = caps,
                            .palette = palette,
                            .text = text::TextSystem::get_default(),
                            .scale = 1};
  gfx::Rect rect = area;
  riscoslook::create_risc_os_look()->draw_arrow_shape(
      context, rect, {}, look::ArrowDirection::down, {}, 1);
  gfx::SkiaBackend backend;
  const auto image = test::render_to_image(backend, *canvas.finish());
  if (!image.has_value()) {
    FAIL() << image.error().message;
  }
  EXPECT_GT(image->at(10, 10).g, image->at(1, 1).g + 80);
}

TEST(RiscOsLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: a menu bar as widgets::MenuBar draws it, 60 x 20 with a
  //   line below, and an open title in it.
  // Success criteria: the window's color with a dark and a light line below it;
  //   the open title is black, the look names white for its text.
  // Why it matters: it is the only sign of which title the open menu belongs
  //   to.
  const auto bar = [](bool open) {
    return drawn(60, 20,
                 [open](const look::ControlLook& look,
                        look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_border(context, rect, {}, BorderStyle::plain, {},
                                    look::Border::bottom);
                   look.draw_menu_bar_background(context, rect, {}, {});
                   gfx::Rect title{4, 1, 40, 17};
                   if (open) {
                     look.draw_menu_bar_item_background(
                         context, title, {}, ControlState::activated);
                   }
                 });
  };
  const test::Image closed = bar(false);
  EXPECT_TRUE(is_near(closed.at(22, 3), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(closed.at(22, 10), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(closed.at(22, 18), rgb(0x777777)));
  EXPECT_TRUE(is_near(closed.at(22, 19), rgb(0xFFFFFF)));
  const test::Image open = bar(true);
  EXPECT_TRUE(is_near(open.at(22, 1), rgb(0x000000)));
  EXPECT_TRUE(is_near(open.at(22, 10), rgb(0x000000)));
  EXPECT_TRUE(is_near(open.at(22, 17), rgb(0xDDDDDD)));
  EXPECT_EQ(riscoslook::create_risc_os_look()->menu_bar_item_text_color(
                riscoslook::risc_os_palette(false)),
            color(0xFFFFFF));
}

TEST(RiscOsLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 60 with a selected item of 17, the mark of
  //   an item, and the triangle of a selected one with a submenu; the room for
  //   a shadow.
  // Success criteria: a white menu with a black line around it; the item is a
  //   black bar 10 inside the menu, beside which stand a black tick and a gray
  //   triangle; there is no shadow.
  // Why it matters: the selected item is what a click chooses; on the bar the
  //   tick could not be seen.
  const gfx::Color text = color(0xFFFFFF);
  const test::Image image =
      drawn(66, 60,
            [&text](const look::ControlLook& look, look::DrawContext& context,
                    gfx::Rect& rect) {
              look.draw_menu_background(context, rect, {}, {});
              gfx::Rect item{0, 20, 66, 38};
              look.draw_menu_item_background(context, item, {},
                                             ControlState::activated);
              look.draw_menu_item_mark(context, {0, 20, 14, 38}, text, {});
              gfx::Rect arrow{53, 23, 65, 35};
              look.draw_arrow_shape(context, arrow, text,
                                    look::ArrowDirection::right, {}, 1);
            });
  EXPECT_TRUE(is_near(image.at(33, 0), rgb(0x000000)));
  EXPECT_TRUE(is_near(image.at(33, 10), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(image.at(33, 59), rgb(0x000000)));
  EXPECT_TRUE(is_near(image.at(33, 19), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(image.at(33, 20), rgb(0x000000)));
  EXPECT_TRUE(is_near(image.at(33, 37), rgb(0x000000)));
  EXPECT_TRUE(is_near(image.at(33, 38), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(image.at(0, 28), rgb(0x000000)));
  EXPECT_TRUE(is_near(image.at(1, 22), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(image.at(9, 36), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(image.at(10, 36), rgb(0x000000)));
  EXPECT_TRUE(is_near(image.at(55, 22), rgb(0x000000)));
  EXPECT_TRUE(is_near(image.at(56, 22), rgb(0xFFFFFF)));
  int mark = 0;
  int arrow = 0;
  for (std::int32_t y = 20; y < 38; y++) {
    for (std::int32_t x = 1; x < 65; x++) {
      mark += x < 10 && is_near(image.at(x, y), rgb(0x000000), 60) ? 1 : 0;
      arrow += x >= 56 && is_near(image.at(x, y), rgb(0x777777)) ? 1 : 0;
    }
  }
  EXPECT_GT(mark, 6);
  EXPECT_LT(mark, 60);
  EXPECT_GT(arrow, 6);
  EXPECT_EQ(riscoslook::create_risc_os_look()->menu_shadow_insets(),
            look::Insets{});
}

TEST(RiscOsLookTest, DropDownsHaveAButtonBesideTheirValue) {
  // What is tested: a drop-down of widgets::MenuField of 100 x 26 at rest,
  //   pressed, disabled and with the focus.
  // Success criteria: the value in a sunken box, and beside it, with the
  //   window's color between them, a raised button of 18 with the sign for a
  //   menu, which sinks when pressed; both lighter when disabled; a black line
  //   in the box with the focus.
  // Why it matters: the sign is what tells it from a field one can write in.
  const auto field = [](ControlStateFlags flags) {
    return drawn(100, 26,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   gfx::Rect bar = rect.inset_by_copy(2, 2);
                   look.draw_menu_field_frame(context, rect, base, base, flags);
                   look.draw_menu_field_background(context, bar, base, true,
                                                   flags);
                 });
  };
  const test::Image rest = field({});
  EXPECT_TRUE(is_near(rest.at(30, 0), rgb(0x777777)));
  EXPECT_TRUE(is_near(rest.at(30, 13), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(rest.at(30, 25), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(rest.at(80, 0), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(rest.at(82, 13), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(rest.at(90, 4), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(rest.at(90, 21), rgb(0x777777)));
  // the menu in the sign
  int white = 0;
  for (std::int32_t y = 6; y < 20; y++) {
    white += is_near(rest.at(92, y), rgb(0xFFFFFF)) ? 1 : 0;
  }
  EXPECT_GT(white, 3);
  const test::Image pressed = field(ControlState::clicked);
  EXPECT_TRUE(is_near(pressed.at(30, 13), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(pressed.at(90, 4), rgb(0x777777)));
  EXPECT_TRUE(is_near(field(ControlState::disabled).at(30, 13), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(field(ControlState::focused).at(30, 2), rgb(0x000000)));
}

TEST(RiscOsLookTest, SpinnerButtonsAreRaised) {
  // What is tested: a spinner's button of 20 x 22 at rest, pressed as NewGUI's
  //   spinner says it (activated) and as other controls do (clicked), and
  //   disabled; the area it leaves for its sign.
  // Success criteria: raised at rest and disabled, sunken in both ways of
  //   pressing; the sign's area is what is inside the edge.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  gfx::Rect sign{};
  const auto spinner = [&sign](ControlStateFlags flags) {
    return drawn(20, 22,
                 [flags, &sign](const look::ControlLook& look,
                                look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_spinner_button(context, rect, {}, flags,
                                            look::all_borders);
                   sign = rect;
                 });
  };
  EXPECT_TRUE(is_near(spinner({}).at(10, 0), rgb(0xFFFFFF)));
  EXPECT_EQ(sign, (gfx::Rect{1, 1, 19, 21}));
  EXPECT_TRUE(
      is_near(spinner(ControlState::disabled).at(10, 0), rgb(0xFFFFFF)));
  EXPECT_TRUE(
      is_near(spinner(ControlState::activated).at(10, 0), rgb(0x777777)));
  EXPECT_TRUE(is_near(spinner(ControlState::clicked).at(10, 0), rgb(0x777777)));
}

TEST(RiscOsLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 100 x 21 at rest, with the
  //   focus, disabled and invalid, and the background the look names for its
  //   text.
  // Success criteria: white with a black line around it, gray when disabled; a
  //   second line inside with the focus, and two red ones when invalid; the
  //   text's background is white too.
  // Why it matters: the text view paints its own background over the frame's;
  //   in another color it would be a box within the field.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t outer = 0x000000;
    std::uint32_t inner = 0xFFFFFF;
  };
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}},
      {.name = "focus", .flags = ControlState::focused, .inner = 0x000000},
      {.name = "disabled", .flags = ControlState::disabled, .outer = 0x808080},
      {.name = "invalid",
       .flags = ControlState::invalid,
       .outer = 0xC00000,
       .inner = 0xC00000}};
  const auto look = riscoslook::create_risc_os_look();
  const look::Palette palette = riscoslook::risc_os_palette(false);
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = drawn(
        100, 21,
        [&](const look::ControlLook& given, look::DrawContext& context,
            gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, panel, check.flags);
        });
    EXPECT_TRUE(is_near(image.at(50, 0), rgb(check.outer)));
    EXPECT_TRUE(is_near(image.at(0, 10), rgb(check.outer)));
    EXPECT_TRUE(is_near(image.at(50, 1), rgb(check.inner)));
    EXPECT_TRUE(is_near(image.at(50, 10), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(image.at(50, 19), rgb(check.inner)));
    EXPECT_TRUE(is_near(image.at(50, 20), rgb(check.outer)));
    const auto background =
        look->text_control_background(palette, panel, check.flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), rgb(0xFFFFFF)));
  }
}

TEST(RiscOsLookTest, EtchesGroups) {
  // What is tested: the frame of a group of 60 x 40 and its insets.
  // Success criteria: a gray line and a white one at every side, two pixels
  //   each, the gray one above and at the left of the other, as light from
  //   there falls into a groove; the content begins inside both.
  // Why it matters: the frame is what holds the controls of a group together.
  gfx::Rect inside{};
  const test::Image group =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  EXPECT_TRUE(is_near(group.at(30, 1), rgb(0xBBBBBB)));
  EXPECT_TRUE(is_near(group.at(30, 2), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(group.at(30, 4), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(group.at(57, 20), rgb(0xBBBBBB)));
  EXPECT_TRUE(is_near(group.at(58, 20), rgb(0xFFFFFF)));
  EXPECT_GE(inside.x0, 4);
  EXPECT_LE(inside.y1, 36);
}

TEST(RiscOsLookTest, LabelsArePlain) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: all are plain, whether a list is sorted by the title or
  //   not, and the titles black; the look wants the desktop's font.
  // Why it matters: a title that only becomes bold when chosen would move the
  //   others; without the font of its settings a program stands out on the
  //   desktop.
  const auto look = riscoslook::create_risc_os_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(riscoslook::risc_os_palette(false)),
            color(0x000000));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(RiscOsLookTest, InvertsSelectedRows) {
  // What is tested: a row of 100 x 22 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list.
  // Success criteria: a selected row is black from edge to edge with white
  //   text; the mouse marks nothing; every list is white, the sidebars too.
  // Why it matters: the selection is what the next command acts on.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(100, 22,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const auto look = riscoslook::create_risc_os_look();
  const look::Palette palette = riscoslook::risc_os_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    const test::Image image = row(kind, selected);
    EXPECT_TRUE(is_near(image.at(50, 0), rgb(0x000000)));
    EXPECT_TRUE(is_near(image.at(0, 10), rgb(0x000000)));
    EXPECT_TRUE(is_near(image.at(99, 21), rgb(0x000000)));
    EXPECT_TRUE(
        is_near(row(kind, ControlState::hover).at(50, 0), rgb(0xDDDDDD)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0xFFFFFF));
    EXPECT_EQ(look->list_item_text_color(palette, {}, kind), color(0x000000));
    EXPECT_EQ(look->list_background(palette, kind), color(0xFFFFFF));
  }
}

TEST(RiscOsLookTest, TurnsTheTriangleOfATree) {
  // What is tested: the sign of an open and of a closed row in 16 x 16.
  // Success criteria: a gray triangle whose base is above when open and at the
  //   left when closed.
  // Why it matters: where the triangle points is what says whether a row has
  //   more to show.
  const auto latch = [](bool expanded) {
    return drawn(16, 16,
                 [expanded](const look::ControlLook& look,
                            look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_latch(context, rect, {}, expanded, {},
                                        look::ListKind::outline);
                 });
  };
  const test::Image open = latch(true);
  const test::Image closed = latch(false);
  // a point at the side of the middle, above and below it
  EXPECT_TRUE(is_near(open.at(10, 6), rgb(0x777777)));
  EXPECT_TRUE(is_near(open.at(6, 10), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(closed.at(6, 10), rgb(0x777777)));
  EXPECT_TRUE(is_near(closed.at(10, 5), rgb(0xDDDDDD)));
}

TEST(RiscOsLookTest, ColumnTitlesLookLikeAFrame) {
  // What is tested: the title of a column of 80 x 17 at rest and pressed, and
  //   the lines between two titles and below them.
  // Success criteria: raised like the title bar of a window without the focus,
  //   sunken when pressed; black lines between two and below.
  // Why it matters: a click on it sorts the list, and nothing but the line and
  //   the answer to the click says so.
  const auto title = [](ControlStateFlags flags) {
    return drawn(80, 17,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_column_title_background(context, rect, {}, flags);
                 });
  };
  EXPECT_TRUE(is_near(title({}).at(40, 0), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(title({}).at(40, 8), rgb(0xC6C6C6)));
  EXPECT_TRUE(is_near(title({}).at(40, 16), rgb(0x777777)));
  EXPECT_TRUE(is_near(title(ControlState::clicked).at(40, 0), rgb(0x777777)));
  EXPECT_TRUE(is_near(title(ControlState::clicked).at(40, 8), rgb(0xA8A8A8)));
  const auto line = [](layout::Orientation orientation) {
    return drawn(3, 3,
                 [orientation](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_column_title_separator(context, rect, {}, {},
                                                    orientation);
                 });
  };
  const test::Image beside = line(layout::Orientation::vertical);
  EXPECT_TRUE(is_near(beside.at(1, 1), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(beside.at(2, 1), rgb(0x000000)));
  EXPECT_TRUE(is_near(beside.at(2, 0), rgb(0x000000)));
  const test::Image below = line(layout::Orientation::horizontal);
  EXPECT_TRUE(is_near(below.at(1, 1), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(below.at(1, 2), rgb(0x000000)));
}

TEST(RiscOsLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: 26, 32 and 22 pixels and 40 x 20 times the font's size
  //   over 12 pt at the 90 dpi of RISC OS, rounded; text fields and drop-downs
  //   are equally high and have room for their line inside the edge.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = riscoslook::create_risc_os_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor =
      system.font_size(text::FontRole::plain) / (12.0F * 90 / 72);
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(26 * factor));
  EXPECT_GE(height(look::ControlKind::menu_field), std::round(26 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field),
            height(look::ControlKind::text_control));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(32 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(22 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(40 * factor), std::round(20 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 2);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(RiscOsLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = riscoslook::create_risc_os_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = riscoslook::risc_os_palette(false);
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

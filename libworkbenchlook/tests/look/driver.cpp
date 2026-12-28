// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libworkbenchlook/workbench_look.hpp>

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
test::Image drawn(float width, float height, const Drawing& draw) {
  const look::Palette palette = workbenchlook::workbench_palette(false);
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
  draw(*workbenchlook::create_workbench_look(), context, rect);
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

TEST(WorkbenchLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_workbench_look() twice in one registry, and
  //   find() for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "workbench",
  //   the name "Workbench" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(workbenchlook::register_workbench_look(registry).has_value());
  const auto again = workbenchlook::register_workbench_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(workbenchlook::workbench_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "workbench");
  EXPECT_EQ(info.display_name, "Workbench");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(WorkbenchLookTest, SuppliesTheColorsOfWorkbench) {
  // What is tested: workbench_palette() without an accent and
  //   ControlLook::colors().
  // Success criteria: the four colors of Workbench: gray windows, lists and
  //   fields, white menus, black texts and lines, blue for the title bar with
  //   the focus and for what is chosen; the chosen item of a menu exchanges the
  //   colors; the look supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors.
  const look::Palette palette = workbenchlook::workbench_palette(false);
  struct Expected {
    ColorRole role;
    std::uint32_t color;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background, .color = 0xAAAAAA},
        Expected{.role = ColorRole::panel_text, .color = 0x000000},
        Expected{.role = ColorRole::document_background, .color = 0xAAAAAA},
        Expected{.role = ColorRole::list_background, .color = 0xAAAAAA},
        Expected{.role = ColorRole::list_selected_background,
                 .color = 0x6688BB},
        Expected{.role = ColorRole::list_selected_item_text, .color = 0x000000},
        Expected{.role = ColorRole::menu_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::menu_item_text, .color = 0x000000},
        Expected{.role = ColorRole::menu_selected_background,
                 .color = 0x000000},
        Expected{.role = ColorRole::menu_selected_item_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::status_bar, .color = 0x6688BB},
        Expected{.role = ColorRole::window_border, .color = 0x000000},
        Expected{.role = ColorRole::window_tab, .color = 0x6688BB},
        Expected{.role = ColorRole::window_inactive_tab, .color = 0xAAAAAA},
        Expected{.role = ColorRole::window_text, .color = 0x000000}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(palette.get(check.role)), rgb(check.color)));
  }
  const auto supplied =
      workbenchlook::create_workbench_look()->colors(false, std::nullopt);
  if (!supplied.has_value()) {
    FAIL() << "the look supplies no palette";
  }
  for (int i = 0; i <= static_cast<int>(ColorRole::failure); i++) {
    const auto role = static_cast<ColorRole>(i);
    EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
  }
}

TEST(WorkbenchLookTest, HasReadableDarkColors) {
  // What is tested: every text of the dark palette on what it stands on.
  // Success criteria: a contrast of 4.5 : 1, which the accessibility guidelines
  //   (WCAG 2) ask of text; what it stands on is darker, but in the chosen item
  //   of a menu, which exchanges the two.
  // Why it matters: these colors are the look's own; no original vouches for
  //   them.
  const look::Palette palette = workbenchlook::workbench_palette(true);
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
    const bool chosen = text == ColorRole::menu_selected_item_text;
    const float light = luminance(chosen ? below : text);
    const float dark = luminance(chosen ? text : below);
    EXPECT_GT(light, dark);
    EXPECT_GE((light + 0.05F) / (dark + 0.05F), 4.5F);
  }
}

TEST(WorkbenchLookTest, FollowsAnotherAccent) {
  // What is tested: workbench_palette() with a dark green accent, a light
  //   yellow one and an invalid one.
  // Success criteria: title bars, progress bars and what is chosen are the
  //   accent, with white text on the green and black on the yellow; the bars of
  //   a list let their text through; windows and menus stay; the invalid color
  //   (a NaN) gives the blue of Workbench.
  // Why it matters: text in the color of what it stands on could not be read, a
  //   NaN would draw nothing.
  const gfx::Color accent = color(0x2A6A04);
  const look::Palette own = workbenchlook::workbench_palette(false);
  const look::Palette palette = workbenchlook::workbench_palette(false, accent);
  const look::Palette yellow =
      workbenchlook::workbench_palette(false, color(0xF9E440));
  for (const ColorRole role :
       {ColorRole::status_bar, ColorRole::list_selected_background,
        ColorRole::window_tab}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  for (const ColorRole role :
       {ColorRole::list_selected_item_text, ColorRole::window_text}) {
    EXPECT_EQ(palette.get(role), color(0xFFFFFF)) << static_cast<int>(role);
    EXPECT_EQ(yellow.get(role), color(0x000000)) << static_cast<int>(role);
  }
  EXPECT_LT(palette.get(ColorRole::control_highlight).a, 0.6F);
  EXPECT_EQ(palette.get(ColorRole::control_highlight).g, accent.g);
  for (const ColorRole role :
       {ColorRole::panel_background, ColorRole::menu_background,
        ColorRole::menu_selected_background, ColorRole::window_inactive_tab}) {
    EXPECT_EQ(palette.get(role), own.get(role)) << static_cast<int>(role);
  }

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(workbenchlook::workbench_palette(false, broken)
                .get(ColorRole::status_bar),
            color(0x6688BB));
}

TEST(WorkbenchLookTest, DrawsButtonsAsWorkbench) {
  // What is tested: a button of 80 x 26 in every state: its edge and its
  //   surface.
  // Success criteria: the measured colors: an edge of one pixel, white above
  //   and at the left and black below and at the right, the other way round and
  //   blue inside when pressed or on; a second edge in the default button, the
  //   other way round; darker when disabled; the mouse changes nothing.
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
    const Rgba8 upper = rgb(check.sunken ? 0x000000 : 0xFFFFFF);
    const Rgba8 lower = rgb(check.sunken ? 0xFFFFFF : 0x000000);
    const Rgba8 inside = rgb(check.sunken ? 0x6688BB : 0xAAAAAA);
    EXPECT_TRUE(is_near(image.at(40, 0), upper));
    EXPECT_TRUE(is_near(image.at(0, 13), upper));
    EXPECT_TRUE(is_near(image.at(79, 13), lower));
    EXPECT_TRUE(is_near(image.at(40, 25), lower));
    for (const std::int32_t y : {1, 13, 24}) {
      EXPECT_TRUE(is_near(image.at(40, y), inside)) << y;
    }
  }

  const test::Image standard = button(ControlState::default_button);
  EXPECT_TRUE(is_near(standard.at(40, 0), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(standard.at(40, 1), rgb(0x000000)));
  EXPECT_TRUE(is_near(standard.at(40, 2), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(standard.at(40, 23), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(standard.at(40, 24), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(standard.at(40, 25), rgb(0x000000)));
  // every fourth pixel black, as one color
  const test::Image disabled = button(ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(40, 0), rgb(0xBFBFBF)));
  EXPECT_TRUE(is_near(disabled.at(40, 13), rgb(0x808080)));
  EXPECT_TRUE(is_near(disabled.at(40, 25), rgb(0x000000)));
}

TEST(WorkbenchLookTest, FramesTheFocus) {
  // What is tested: a button with the focus, and one that is disabled too.
  // Success criteria: a black line a pixel inside the edge, and nothing else;
  //   none on the disabled one.
  // Why it matters: who works with the keyboard sees by it alone where a key
  //   goes.
  const test::Image focused = button(ControlState::focused);
  const Rgba8 black = rgb(0x000000);
  EXPECT_TRUE(is_near(focused.at(40, 1), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(focused.at(40, 2), black));
  EXPECT_TRUE(is_near(focused.at(40, 3), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(focused.at(2, 13), black));
  EXPECT_TRUE(is_near(focused.at(77, 13), black));
  EXPECT_TRUE(is_near(focused.at(40, 23), black));
  EXPECT_TRUE(
      is_near(button(ControlState::focused | ControlState::disabled).at(40, 2),
              rgb(0x808080)));
}

TEST(WorkbenchLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled under the mouse, under the
  //   mouse and pressed.
  // Success criteria: nothing in the first two cases, a raised edge under the
  //   mouse, a sunken one when pressed.
  // Why it matters: tool bars are made of them; one that shows no answer to
  //   the mouse looks like a picture.
  const ControlStateFlags flat = ControlState::flat;
  const Rgba8 window = rgb(0xAAAAAA);
  EXPECT_TRUE(is_near(button(flat).at(40, 0), window));
  EXPECT_TRUE(is_near(
      button(flat | ControlState::hover | ControlState::disabled).at(40, 0),
      window));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::hover).at(40, 0), rgb(0xFFFFFF)));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::clicked).at(40, 0), rgb(0x000000)));
}

TEST(WorkbenchLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: both controls in a square of 22, off, on, between on and
  //   off, pressed, disabled and with the focus.
  // Success criteria: a raised box, which stays so when on and sinks and turns
  //   blue while pressed; a black tick in it, a gray one when disabled, a bar
  //   between on and off; a round knob that sinks with a blue spot in it; a
  //   black line inside the edge with the focus.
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
  const Rgba8 white = rgb(0xFFFFFF);
  const Rgba8 gray = rgb(0xAAAAAA);
  const Rgba8 blue = rgb(0x6688BB);
  // the tick crosses (6, 13)
  for (const bool ticked : {false, true}) {
    SCOPED_TRACE(ticked);
    const test::Image box = mark(false, ticked ? on : ControlStateFlags{});
    EXPECT_TRUE(is_near(box.at(11, 0), white));
    EXPECT_TRUE(is_near(box.at(11, 21), black));
    EXPECT_TRUE(is_near(box.at(3, 4), gray));
    EXPECT_TRUE(is_near(box.at(6, 13), ticked ? black : gray));
  }
  EXPECT_TRUE(is_near(mark(false, on | ControlState::disabled).at(6, 13),
                      rgb(0x444444)));
  EXPECT_TRUE(is_near(mark(false, ControlState::partially_activated).at(11, 11),
                      black));
  const test::Image held = mark(false, ControlState::clicked);
  EXPECT_TRUE(is_near(held.at(11, 0), black));
  EXPECT_TRUE(is_near(held.at(6, 13), blue));
  EXPECT_TRUE(is_near(held.at(11, 21), white));

  const test::Image off_knob = mark(true, {});
  EXPECT_TRUE(is_near(off_knob.at(0, 0), gray));
  EXPECT_TRUE(is_near(off_knob.at(9, 0), white));
  EXPECT_TRUE(is_near(off_knob.at(11, 11), gray));
  EXPECT_TRUE(is_near(off_knob.at(12, 21), black));
  const test::Image on_knob = mark(true, on);
  EXPECT_TRUE(is_near(on_knob.at(9, 0), black));
  EXPECT_TRUE(is_near(on_knob.at(2, 11), gray));
  EXPECT_TRUE(is_near(on_knob.at(11, 11), blue));
  EXPECT_TRUE(is_near(on_knob.at(12, 21), white));
  EXPECT_TRUE(is_near(mark(true, on | ControlState::disabled).at(11, 11),
                      rgb(0x4C668C)));
  EXPECT_TRUE(is_near(mark(false, ControlState::focused).at(11, 2), black));
  EXPECT_TRUE(is_near(mark(true, ControlState::focused).at(11, 1), black));
}

TEST(WorkbenchLookTest, ColorsLabels) {
  // What is tested: a label drawn by each of the four ways a look has: with the
  //   panel's color, with another one, disabled, and a control's label without
  //   a color.
  // Success criteria: drawn once each; both colors as given, the measured gray
  //   when disabled, black for the control.
  // Why it matters: the gray is how one sees that a control cannot be used.
  const OneGlyphText text;
  const look::Palette palette = workbenchlook::workbench_palette(false);
  const gfx::Color black = palette.get(ColorRole::panel_text);
  const gfx::Color white = color(0xFFFFFF);
  const gfx::Color base = palette.get(ColorRole::panel_background);
  const layout::Alignment middle{
      .horizontal = layout::HorizontalAlignment::center,
      .vertical = layout::VerticalAlignment::middle};
  const auto look = workbenchlook::create_workbench_look();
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
       .expected = 0x444444},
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

TEST(WorkbenchLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xAAAAAA)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(WorkbenchLookTest, SwitchesMoveTheirKnob) {
  // What is tested: a switch of 40 x 20, off and on.
  // Success criteria: off, the white knob is at the left and the trough beside
  //   it dark gray; on, the knob is at the right and the trough blue.
  // Why it matters: NewGUI has this control and Workbench had not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(40, 20,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const test::Image off = toggle({});
  EXPECT_TRUE(is_near(off.at(10, 10), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(off.at(30, 10), rgb(0x555555)));
  const test::Image on = toggle(ControlState::activated);
  EXPECT_TRUE(is_near(on.at(10, 10), rgb(0x6688BB)));
  EXPECT_TRUE(is_near(on.at(30, 10), rgb(0xFFFFFF)));
}

TEST(WorkbenchLookTest, FillsProgressBars) {
  // What is tested: a progress bar of 100 x 24 filled to 40, and one whose
  //   position lies beyond its end.
  // Success criteria: a sunken box 17 high in the middle, which has the color
  //   up to the position; the color never leaves the box.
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
  EXPECT_TRUE(is_near(part.at(20, 2), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(part.at(20, 3), rgb(0x000000)));
  EXPECT_TRUE(is_near(part.at(20, 4), rgb(0x0000AA)));
  EXPECT_TRUE(is_near(part.at(20, 18), rgb(0x0000AA)));
  EXPECT_TRUE(is_near(part.at(20, 19), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(part.at(0, 12), rgb(0x000000)));
  EXPECT_TRUE(is_near(part.at(39, 12), rgb(0x0000AA)));
  EXPECT_TRUE(is_near(part.at(40, 12), rgb(0xAAAAAA)));
  const test::Image full = progress(1e6F);
  EXPECT_TRUE(is_near(full.at(98, 12), rgb(0x0000AA)));
  EXPECT_TRUE(is_near(full.at(99, 12), rgb(0xFFFFFF)));
}

TEST(WorkbenchLookTest, SlidersMoveAThumbInATrough) {
  // What is tested: a slider's bar of 100 x 7 in a view of 120 x 27, with the
  //   look's color and with another one before the value at 40 percent,
  //   horizontal and vertical, with the focus, and its thumb of 16 x 17.
  // Success criteria: a raised edge around the bar, a pixel of the window, and
  //   a dark gray trough, filled up to the value, from below when vertical,
  //   only if another color is asked for; the thumb white with a black line
  //   below, a pixel inside the trough's frame, with the focus a black line
  //   around it.
  // Why it matters: the thumb is the slider's value; the line says which slider
  //   the keys move.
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
          gfx::Rect thumb =
              horizontal ? gfx::Rect{42, 5, 58, 22} : gfx::Rect{5, 62, 22, 78};
          look.draw_slider_thumb(context, thumb, {}, flags, orientation);
        });
  };
  const test::Image plain = slider(true, false, {});
  // the frame lies from (4, 5) to (117, 22)
  EXPECT_TRUE(is_near(plain.at(80, 4), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(plain.at(80, 5), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(plain.at(80, 6), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(plain.at(80, 7), rgb(0x555555)));
  EXPECT_TRUE(is_near(plain.at(80, 19), rgb(0x555555)));
  EXPECT_TRUE(is_near(plain.at(80, 20), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(plain.at(80, 21), rgb(0x000000)));
  EXPECT_TRUE(is_near(plain.at(4, 12), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(plain.at(20, 12), rgb(0x555555)));
  EXPECT_TRUE(is_near(plain.at(116, 12), rgb(0x000000)));
  EXPECT_TRUE(is_near(plain.at(43, 12), rgb(0x555555)));
  EXPECT_TRUE(is_near(plain.at(44, 12), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(plain.at(55, 7), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(plain.at(55, 19), rgb(0x000000)));
  EXPECT_TRUE(is_near(plain.at(56, 12), rgb(0x555555)));
  const test::Image across = slider(true, true, {});
  EXPECT_TRUE(is_near(across.at(30, 12), rgb(0x00FF00)));
  EXPECT_TRUE(is_near(across.at(70, 12), rgb(0x555555)));
  const test::Image upright = slider(false, true, {});
  EXPECT_TRUE(is_near(upright.at(12, 100), rgb(0x00FF00)));
  EXPECT_TRUE(is_near(upright.at(12, 70), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(upright.at(12, 40), rgb(0x555555)));
  const test::Image focused = slider(true, false, ControlState::focused);
  EXPECT_TRUE(is_near(focused.at(44, 12), rgb(0x000000)));
  EXPECT_TRUE(is_near(focused.at(50, 7), rgb(0x000000)));
  EXPECT_TRUE(is_near(focused.at(50, 12), rgb(0xFFFFFF)));

  const auto look = workbenchlook::create_workbench_look();
  const auto size = look->slider_thumb_size(text::TextSystem::get_default(),
                                            layout::Orientation::horizontal);
  if (!size.has_value()) {
    FAIL() << "the look names no size";
  }
  EXPECT_EQ(*size, (gfx::Size{16, 17}));
}

TEST(WorkbenchLookTest, PutsTheMarksOfASliderOnItsFrame) {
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
  // the frame around the bar lies from 6 to 23
  for (const std::int32_t y : {2, 5, 23, 26}) {
    EXPECT_TRUE(is_near(few.at(0, y), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(few.at(1, y), rgb(0x000000)));
    EXPECT_TRUE(is_near(few.at(99, y), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(few.at(100, y), rgb(0x000000)));
  }
  EXPECT_TRUE(is_near(few.at(0, 6), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(few.at(0, 22), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(few.at(5, 24), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(marks(1000000).at(0, 24), rgb(0xFFFFFF)));
}

TEST(WorkbenchLookTest, KeepsTheFocusInsideATab) {
  // What is tested: the selected tab of 60 x 24 with and without the focus, at
  //   each side of a tab view.
  // Success criteria: the two differ by a black line inside the tab's edge, and
  //   not in the 4 pixels next to its page.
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
    // a pixel inside the edge of the tab of 60 x 21
    EXPECT_EQ(black, (2 * (56 + 17)) - 4);
  }
}

TEST(WorkbenchLookTest, SinksTheSelectedTab) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, in the bar the look draws.
  // Success criteria: the selected one is sunken and blue, the other one
  // raised,
  //   whatever the side; a gap of the window's color between them and the two
  //   lines of the page's edge.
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
    const Rgba8 dark = rgb(0x000000);
    // whether the bar's outer edge is above or at the left
    const bool lit = side == look::Border::top || side == look::Border::left;
    for (const bool selected : {true, false}) {
      SCOPED_TRACE(selected);
      const test::Image image = tab(selected);
      EXPECT_TRUE(is_near(at_depth(image, 0), lit == selected ? dark : light));
      EXPECT_TRUE(
          is_near(at_depth(image, 17), rgb(selected ? 0x6688BB : 0xAAAAAA)));
      EXPECT_TRUE(is_near(at_depth(image, 36), lit == selected ? light : dark));
      EXPECT_TRUE(is_near(at_depth(image, 37), rgb(0xAAAAAA)));
      EXPECT_TRUE(is_near(at_depth(image, 38), lit ? light : dark));
      EXPECT_TRUE(is_near(at_depth(image, 39), lit ? dark : light));
    }
  }
}

TEST(WorkbenchLookTest, LaysTheThumbIntoATrough) {
  // What is tested: a scroll bar of 21 x 120 and one of 120 x 21 with a thumb
  //   from 30 to 70, at rest and with nothing to scroll.
  // Success criteria: between the buttons a raised edge, a pixel of the window
  //   and a dark gray trough; in it a white thumb with a black line below, as
  //   long as the trough with nothing to scroll.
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
  // the frame of the trough
  expect_at(0, 60, 0xFFFFFF);
  expect_at(1, 60, 0xAAAAAA);
  expect_at(19, 60, 0xAAAAAA);
  expect_at(20, 60, 0x000000);
  expect_at(10, 20, 0xFFFFFF);
  expect_at(10, 21, 0xAAAAAA);
  expect_at(10, 98, 0xAAAAAA);
  expect_at(10, 99, 0x000000);
  // the thumb in it
  expect_at(10, 31, 0x555555);
  expect_at(10, 32, 0xFFFFFF);
  expect_at(2, 50, 0xFFFFFF);
  expect_at(10, 50, 0xFFFFFF);
  expect_at(10, 68, 0x555555);
  EXPECT_TRUE(is_near(upright.at(10, 67), rgb(0x000000)));
  EXPECT_TRUE(is_near(across.at(50, 18), rgb(0x000000)));
  const test::Image full = bar(true, ControlState::disabled);
  EXPECT_TRUE(is_near(full.at(10, 22), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(full.at(10, 60), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(full.at(10, 97), rgb(0x000000)));
  EXPECT_TRUE(workbenchlook::create_workbench_look()->has_scroll_bar_arrows());
}

TEST(WorkbenchLookTest, PointsTheButtonsOfAScrollBar) {
  // What is tested: the button at the end of a scroll bar, 19 x 19 inside the
  //   bar's outer line, in every direction, at rest, pressed and disabled.
  // Success criteria: a raised button over that line but not towards the bar's
  //   middle, with two black strokes that meet where it points to; sunken and
  //   blue when pressed; gray strokes and never pressed when disabled.
  // Why it matters: it says where a click scrolls, and that it does.
  using Direction = look::ArrowDirection;
  const auto end = [](Direction direction, ControlStateFlags flags, bool down) {
    return drawn(21, 21,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_scroll_bar_button(
                       context, rect.inset_by_copy(1, 1), {}, {}, flags,
                       direction, layout::Orientation::vertical, down);
                 });
  };
  struct Tip {
    Direction direction;
    gfx::Rect button;  // what the button covers
    std::int32_t x;    // where the strokes meet
    std::int32_t y;
    std::int32_t open_x;  // between their other ends
    std::int32_t open_y;
  };
  const std::vector<Tip> tips{{.direction = Direction::up,
                               .button = {0, 0, 21, 20},
                               .x = 10,
                               .y = 7,
                               .open_x = 10,
                               .open_y = 12},
                              {.direction = Direction::down,
                               .button = {0, 1, 21, 21},
                               .x = 10,
                               .y = 13,
                               .open_x = 10,
                               .open_y = 8},
                              {.direction = Direction::left,
                               .button = {0, 0, 20, 21},
                               .x = 7,
                               .y = 10,
                               .open_x = 12,
                               .open_y = 10},
                              {.direction = Direction::right,
                               .button = {1, 0, 21, 21},
                               .x = 13,
                               .y = 10,
                               .open_x = 8,
                               .open_y = 10}};
  for (const Tip& tip : tips) {
    SCOPED_TRACE(static_cast<int>(tip.direction));
    const auto top = static_cast<std::int32_t>(tip.button.y0);
    const auto bottom = static_cast<std::int32_t>(tip.button.y1) - 1;
    const test::Image rest = end(tip.direction, {}, false);
    EXPECT_TRUE(is_near(rest.at(10, top), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(rest.at(10, bottom), rgb(0x000000)));
    EXPECT_TRUE(is_near(rest.at(tip.x, tip.y), rgb(0x000000)));
    EXPECT_TRUE(is_near(rest.at(tip.open_x, tip.open_y), rgb(0xAAAAAA)));
    const test::Image pressed = end(tip.direction, {}, true);
    EXPECT_TRUE(is_near(pressed.at(10, top), rgb(0x000000)));
    EXPECT_TRUE(is_near(pressed.at(10, bottom), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(pressed.at(tip.x, tip.y), rgb(0x000000)));
    EXPECT_TRUE(is_near(pressed.at(tip.open_x, tip.open_y), rgb(0x6688BB)));
    const test::Image disabled =
        end(tip.direction, ControlState::disabled, true);
    EXPECT_TRUE(is_near(disabled.at(10, top), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(disabled.at(tip.x, tip.y), rgb(0x444444)));
  }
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
      if (!is_near(image.at(x, y), rgb(0xAAAAAA))) {
        balance.count++;
        balance.right += side(x, width);
        balance.below += side(y, height);
      }
    }
  }
  return balance;
}

TEST(WorkbenchLookTest, PointsTrianglesWhereAsked) {
  // What is tested: draw_arrow_shape() in all eight directions in an area of
  //   21 x 21, and downwards in one 3 wide.
  // Success criteria: a black triangle whose base, which has more pixels, lies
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
  EXPECT_TRUE(is_near(image_of(21, Direction::down).at(10, 10), rgb(0x000000)));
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

TEST(WorkbenchLookTest, KeepsTheSignsOfADarkWindowVisible) {
  // What is tested: the triangle in the dark palette.
  // Success criteria: it is much lighter than the window.
  // Why it matters: a dark triangle on a dark window cannot be seen;
  //   then nothing would say that a button has a menu.
  const look::Palette palette = workbenchlook::workbench_palette(true);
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
  workbenchlook::create_workbench_look()->draw_arrow_shape(
      context, rect, {}, look::ArrowDirection::down, {}, 1);
  gfx::SkiaBackend backend;
  const auto image = test::render_to_image(backend, *canvas.finish());
  if (!image.has_value()) {
    FAIL() << image.error().message;
  }
  EXPECT_GT(image->at(10, 10).g, image->at(1, 1).g + 80);
}

TEST(WorkbenchLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: a menu bar as widgets::MenuBar draws it, 60 x 20 with a
  //   line below, and an open title in it.
  // Success criteria: white with a black line below it;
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
  EXPECT_TRUE(is_near(closed.at(22, 3), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(closed.at(22, 10), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(closed.at(22, 18), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(closed.at(22, 19), rgb(0x000000)));
  const test::Image open = bar(true);
  EXPECT_TRUE(is_near(open.at(22, 1), rgb(0x000000)));
  EXPECT_TRUE(is_near(open.at(22, 10), rgb(0x000000)));
  EXPECT_TRUE(is_near(open.at(22, 17), rgb(0xFFFFFF)));
  EXPECT_EQ(workbenchlook::create_workbench_look()->menu_bar_item_text_color(
                workbenchlook::workbench_palette(false)),
            color(0xFFFFFF));
}

TEST(WorkbenchLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 60 with a selected item of 17, the mark of
  //   an item, and the triangle of a selected one with a submenu; the room for
  //   a shadow.
  // Success criteria: a white menu with a black line around it, two pixels wide
  //   at the sides; the item is a black bar that leaves a white pixel free
  //   beside it; the tick and the triangle on it are white; there is no shadow.
  // Why it matters: the selected item is what a click chooses; black signs on
  //   the black bar could not be seen.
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
  for (const auto& [x, y, expected] :
       std::vector<std::tuple<std::int32_t, std::int32_t, std::uint32_t>>{
           {33, 0, 0x000000},
           {33, 1, 0xFFFFFF},
           {33, 59, 0x000000},
           {33, 19, 0xFFFFFF},
           {33, 20, 0x000000},
           {33, 37, 0x000000},
           {33, 38, 0xFFFFFF},
           {0, 10, 0x000000},
           {1, 10, 0x000000},
           {2, 10, 0xFFFFFF},
           {63, 10, 0xFFFFFF},
           {64, 10, 0x000000},
           {65, 10, 0x000000},
           {2, 21, 0xFFFFFF},
           {3, 21, 0x000000},
           {62, 21, 0x000000},
           {63, 21, 0xFFFFFF}}) {
    EXPECT_TRUE(is_near(image.at(x, y), rgb(expected))) << x << ' ' << y;
  }
  int mark = 0;
  int arrow = 0;
  for (std::int32_t y = 20; y < 38; y++) {
    for (std::int32_t x = 3; x < 63; x++) {
      const bool light = is_near(image.at(x, y), rgb(0xFFFFFF), 60);
      mark += light && x < 20 ? 1 : 0;
      arrow += light && x >= 50 ? 1 : 0;
    }
  }
  EXPECT_GT(mark, 6);
  EXPECT_LT(mark, 60);
  EXPECT_GT(arrow, 6);
  EXPECT_EQ(workbenchlook::create_workbench_look()->menu_shadow_insets(),
            look::Insets{});
}

TEST(WorkbenchLookTest, DropDownsHaveTheirSignBehindALine) {
  // What is tested: a drop-down of widgets::MenuField of 100 x 26 at rest,
  //   pressed, disabled and with the focus.
  // Success criteria: a raised button, sunken and blue when pressed, darker
  // when
  //   disabled; 23 from its right end a carved line, and behind it a triangle
  //   that points up above one that points down, with nothing between them; a
  //   black line inside the edge with the focus.
  // Why it matters: the sign is what tells it from a button.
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
  EXPECT_TRUE(is_near(rest.at(30, 0), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(rest.at(30, 13), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(rest.at(30, 25), rgb(0x000000)));
  EXPECT_TRUE(is_near(rest.at(75, 13), rgb(0x000000)));
  EXPECT_TRUE(is_near(rest.at(76, 13), rgb(0xFFFFFF)));
  // the triangles, from tip to tip
  EXPECT_TRUE(is_near(rest.at(87, 6), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(rest.at(87, 7), rgb(0x000000)));
  EXPECT_TRUE(is_near(rest.at(83, 7), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(rest.at(83, 11), rgb(0x000000)));
  EXPECT_TRUE(is_near(rest.at(87, 12), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(rest.at(83, 14), rgb(0x000000)));
  EXPECT_TRUE(is_near(rest.at(87, 18), rgb(0x000000)));
  EXPECT_TRUE(is_near(rest.at(87, 19), rgb(0xAAAAAA)));
  const test::Image pressed = field(ControlState::clicked);
  EXPECT_TRUE(is_near(pressed.at(30, 0), rgb(0x000000)));
  EXPECT_TRUE(is_near(pressed.at(30, 13), rgb(0x6688BB)));
  EXPECT_TRUE(is_near(field(ControlState::disabled).at(30, 13), rgb(0x808080)));
  EXPECT_TRUE(is_near(field(ControlState::focused).at(30, 2), rgb(0x000000)));
}

TEST(WorkbenchLookTest, SpinnerButtonsAreRaised) {
  // What is tested: a spinner's button of 20 x 22 at rest, pressed as NewGUI's
  //   spinner says it (activated) and as other controls do (clicked), and
  //   disabled; the area it leaves for its sign.
  // Success criteria: raised at rest and, darker, disabled, sunken in both ways
  // of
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
      is_near(spinner(ControlState::disabled).at(10, 0), rgb(0xBFBFBF)));
  EXPECT_TRUE(
      is_near(spinner(ControlState::activated).at(10, 0), rgb(0x000000)));
  EXPECT_TRUE(is_near(spinner(ControlState::clicked).at(10, 0), rgb(0x000000)));
}

TEST(WorkbenchLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 100 x 21 at rest, with the
  //   focus, disabled and invalid, and the background the look names for its
  //   text.
  // Success criteria: the window's gray inside a raised edge and a sunken one,
  //   darker when disabled; the inner one a black line with the focus and a red
  //   one when invalid; the text's background is the same gray.
  // Why it matters: the text view paints its own background over the frame's;
  //   in another color it would be a box within the field.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    // the outer edge, above and below, and the inner one
    std::uint32_t upper = 0xFFFFFF;
    std::uint32_t inner_upper = 0x000000;
    std::uint32_t inner_lower = 0xFFFFFF;
  };
  const std::vector<Case> cases{{.name = "rest", .flags = {}},
                                {.name = "focus",
                                 .flags = ControlState::focused,
                                 .inner_lower = 0x000000},
                                {.name = "disabled",
                                 .flags = ControlState::disabled,
                                 .upper = 0xBFBFBF,
                                 .inner_lower = 0xBFBFBF},
                                {.name = "invalid",
                                 .flags = ControlState::invalid,
                                 .inner_upper = 0x900000,
                                 .inner_lower = 0x900000}};
  const auto look = workbenchlook::create_workbench_look();
  const look::Palette palette = workbenchlook::workbench_palette(false);
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = drawn(
        100, 21,
        [&](const look::ControlLook& given, look::DrawContext& context,
            gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, panel, check.flags);
        });
    EXPECT_TRUE(is_near(image.at(50, 0), rgb(check.upper)));
    EXPECT_TRUE(is_near(image.at(0, 10), rgb(check.upper)));
    EXPECT_TRUE(is_near(image.at(50, 1), rgb(check.inner_upper)));
    EXPECT_TRUE(is_near(image.at(50, 10), rgb(0xAAAAAA)));
    EXPECT_TRUE(is_near(image.at(50, 19), rgb(check.inner_lower)));
    EXPECT_TRUE(is_near(image.at(50, 20), rgb(0x000000)));
    const auto background =
        look->text_control_background(palette, panel, check.flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), rgb(0xAAAAAA)));
  }
}

TEST(WorkbenchLookTest, FramesGroupsWithTwoEdges) {
  // What is tested: the frame of a group of 60 x 40 and its insets.
  // Success criteria: a raised edge and a sunken one inside it; the content
  //   begins inside both.
  // Why it matters: the frame is what holds the controls of a group together.
  gfx::Rect inside{};
  const test::Image group =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  EXPECT_TRUE(is_near(group.at(30, 0), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(group.at(30, 1), rgb(0x000000)));
  EXPECT_TRUE(is_near(group.at(30, 2), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(group.at(58, 20), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(group.at(59, 20), rgb(0x000000)));
  EXPECT_GE(inside.x0, 2);
  EXPECT_LE(inside.y1, 38);
}

TEST(WorkbenchLookTest, LabelsArePlain) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: all are plain, whether a list is sorted by the title or
  //   not, and the titles black; the look wants the desktop's font.
  // Why it matters: a title that only becomes bold when chosen would move the
  //   others; without the font of its settings a program stands out on the
  //   desktop.
  const auto look = workbenchlook::create_workbench_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(
      look->column_title_text_color(workbenchlook::workbench_palette(false)),
      color(0x000000));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(WorkbenchLookTest, FillsSelectedRows) {
  // What is tested: a row of 100 x 22 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list.
  // Success criteria: a selected row is blue from edge to edge with black
  //   text; the mouse marks nothing; every list is gray, the sidebars too.
  // Why it matters: the selection is what the next command acts on.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(100, 22,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const auto look = workbenchlook::create_workbench_look();
  const look::Palette palette = workbenchlook::workbench_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    const test::Image image = row(kind, selected);
    EXPECT_TRUE(is_near(image.at(50, 0), rgb(0x6688BB)));
    EXPECT_TRUE(is_near(image.at(0, 10), rgb(0x6688BB)));
    EXPECT_TRUE(is_near(image.at(99, 21), rgb(0x6688BB)));
    EXPECT_TRUE(
        is_near(row(kind, ControlState::hover).at(50, 0), rgb(0xAAAAAA)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0x000000));
    EXPECT_EQ(look->list_item_text_color(palette, {}, kind), color(0x000000));
    EXPECT_EQ(look->list_background(palette, kind), color(0xAAAAAA));
  }
}

TEST(WorkbenchLookTest, TurnsTheTriangleOfATree) {
  // What is tested: the sign of an open and of a closed row in 16 x 16.
  // Success criteria: a black triangle whose base is above when open and at the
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
  EXPECT_TRUE(is_near(open.at(10, 6), rgb(0x000000)));
  EXPECT_TRUE(is_near(open.at(6, 10), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(closed.at(6, 10), rgb(0x000000)));
  EXPECT_TRUE(is_near(closed.at(10, 5), rgb(0xAAAAAA)));
}

TEST(WorkbenchLookTest, ColumnTitlesAreButtons) {
  // What is tested: the title of a column of 80 x 17 at rest and pressed, and
  //   the lines between two titles and below them.
  // Success criteria: a raised button, sunken and blue when pressed; black
  //   lines between two and below.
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
  EXPECT_TRUE(is_near(title({}).at(40, 8), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(title({}).at(40, 16), rgb(0x000000)));
  EXPECT_TRUE(is_near(title(ControlState::clicked).at(40, 0), rgb(0x000000)));
  EXPECT_TRUE(is_near(title(ControlState::clicked).at(40, 8), rgb(0x6688BB)));
  const auto line = [](layout::Orientation orientation) {
    return drawn(3, 3,
                 [orientation](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_column_title_separator(context, rect, {}, {},
                                                    orientation);
                 });
  };
  const test::Image beside = line(layout::Orientation::vertical);
  EXPECT_TRUE(is_near(beside.at(1, 1), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(beside.at(2, 1), rgb(0x000000)));
  EXPECT_TRUE(is_near(beside.at(2, 0), rgb(0x000000)));
  const test::Image below = line(layout::Orientation::horizontal);
  EXPECT_TRUE(is_near(below.at(1, 1), rgb(0xAAAAAA)));
  EXPECT_TRUE(is_near(below.at(1, 2), rgb(0x000000)));
}

TEST(WorkbenchLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: 20, 23 and 17 pixels and 30 x 14 times the font's size
  //   over 10, whose capitals are as high as those of topaz, rounded; text
  //   fields and drop-downs are equally high and have room for their line
  //   inside the edge.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = workbenchlook::create_workbench_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 10;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(20 * factor));
  EXPECT_GE(height(look::ControlKind::menu_field), std::round(20 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field),
            height(look::ControlKind::text_control));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(23 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(17 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(30 * factor), std::round(14 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 2);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(WorkbenchLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = workbenchlook::create_workbench_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = workbenchlook::workbench_palette(false);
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

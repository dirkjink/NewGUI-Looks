// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmotiflook/motif_look.hpp>

#include <gtest/gtest.h>
#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/image_registry.hpp>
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
  const look::Palette palette = motiflook::motif_palette(false);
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
  draw(*motiflook::create_motif_look(), context, rect);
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
  return drawn(80, 28,
               [flags](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                 const gfx::Color base{};
                 look.draw_button_frame(context, rect, base, base, flags);
                 look.draw_button_background(context, rect, base, flags);
               });
}

std::vector<test::LookCall> every_call(const look::ControlLook& look) {
  std::vector<test::LookCall> calls = test::every_look_call(look);
  for (test::LookCall& call : test::every_added_look_call(look)) {
    calls.push_back(std::move(call));
  }
  return calls;
}

TEST(MotifLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_motif_look() twice in one registry, and find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "motif", the name
  //   "Motif" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(motiflook::register_motif_look(registry).has_value());
  const auto again = motiflook::register_motif_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(motiflook::motif_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "motif");
  EXPECT_EQ(info.display_name, "Motif");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(MotifLookTest, SuppliesTheColorsOfCde) {
  // What is tested: motif_palette() without an accent and with CDE's orange,
  //   also asked for as a dark one, and ControlLook::colors().
  // Success criteria: the measured colors of windows, fields, menus, lists,
  //   selections, title bars and tool tips; it is the same palette in every
  //   case.
  // Why it matters: what applications draw themselves takes these colors;
  //   CDE's default palette has no dark variant, and a mixture could not be
  //   read.
  const look::Palette palette = motiflook::motif_palette(false);
  struct Expected {
    ColorRole role;
    std::uint32_t color;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background, .color = 0xC6B2A8},
        Expected{.role = ColorRole::panel_text, .color = 0x000000},
        Expected{.role = ColorRole::document_background, .color = 0x686F82},
        Expected{.role = ColorRole::document_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::list_background, .color = 0x686F82},
        Expected{.role = ColorRole::list_selected_background,
                 .color = 0xFFFFFF},
        Expected{.role = ColorRole::list_selected_item_text, .color = 0x686F82},
        Expected{.role = ColorRole::menu_background, .color = 0x4992A7},
        Expected{.role = ColorRole::menu_item_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::menu_selected_background,
                 .color = 0x3E7C8E},
        Expected{.role = ColorRole::window_tab, .color = 0xEDA870},
        Expected{.role = ColorRole::window_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::window_inactive_tab, .color = 0x999999},
        Expected{.role = ColorRole::tool_tip_background, .color = 0xC6B2A8}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(palette.get(check.role)), rgb(check.color)));
  }

  const look::Palette own = motiflook::motif_palette(false, color(0xEDA870));
  const auto supplied =
      motiflook::create_motif_look()->colors(true, std::nullopt);
  if (!supplied.has_value()) {
    FAIL() << "the look supplies no palette";
  }
  for (int i = 0; i <= static_cast<int>(ColorRole::failure); i++) {
    const auto role = static_cast<ColorRole>(i);
    EXPECT_EQ(own.get(role), palette.get(role)) << i;
    EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
  }
}

TEST(MotifLookTest, FollowsAnotherAccent) {
  // What is tested: motif_palette() with a green accent, with a yellow one and
  //   with an invalid one.
  // Success criteria: the title bar and the focus are the green, windows,
  //   menus and selections stay; the title on the yellow is black; the invalid
  //   color (a NaN) gives CDE's own palette.
  // Why it matters: white text on yellow could not be read, a NaN would draw
  //   nothing.
  const gfx::Color accent = color(0x3A9104);
  const look::Palette own = motiflook::motif_palette(false);
  const look::Palette palette = motiflook::motif_palette(false, accent);
  EXPECT_EQ(palette.get(ColorRole::window_tab), accent);
  EXPECT_EQ(palette.get(ColorRole::keyboard_navigation), accent);
  EXPECT_EQ(palette.get(ColorRole::window_text), color(0xFFFFFF));
  for (const ColorRole role :
       {ColorRole::panel_background, ColorRole::menu_background,
        ColorRole::menu_selected_background,
        ColorRole::list_selected_background}) {
    EXPECT_EQ(palette.get(role), own.get(role)) << static_cast<int>(role);
  }
  EXPECT_EQ(motiflook::motif_palette(false, color(0xF9E440))
                .get(ColorRole::window_text),
            color(0x000000));

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(motiflook::motif_palette(false, broken).get(ColorRole::window_tab),
            color(0xEDA870));
}

TEST(MotifLookTest, DrawsButtonsAsMotif) {
  // What is tested: a button of 80 x 28 in every state: the row for the focus,
  //   the edges above, at the left, at the right and below, and the surface.
  // Success criteria: the measured colors: light above and at the left, dark
  //   at the right and below; the other way round and darker inside when
  //   pressed or on; an orange line around it with the focus; the mouse
  //   changes nothing.
  // Why it matters: the edges are all that tells a button from the window, and
  //   whether it is down.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t around = 0xC6B2A8;
    std::uint32_t upper = 0xE7DEDA;
    std::uint32_t lower = 0x6B605B;
    std::uint32_t inside = 0xC6B2A8;
  };
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}},
      {.name = "hover", .flags = ControlState::hover},
      {.name = "disabled", .flags = ControlState::disabled},
      {.name = "focus", .flags = ControlState::focused, .around = 0xEDA870},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .upper = 0x6B605B,
       .lower = 0xE7DEDA,
       .inside = 0xA8978F},
      {.name = "on",
       .flags = ControlState::activated,
       .upper = 0x6B605B,
       .lower = 0xE7DEDA,
       .inside = 0xA8978F}};
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    EXPECT_TRUE(is_near(image.at(40, 0), rgb(check.around)));
    EXPECT_TRUE(is_near(image.at(0, 27), rgb(check.around)));
    EXPECT_TRUE(is_near(image.at(40, 1), rgb(check.upper)));
    EXPECT_TRUE(is_near(image.at(1, 14), rgb(check.upper)));
    EXPECT_TRUE(is_near(image.at(78, 14), rgb(check.lower)));
    EXPECT_TRUE(is_near(image.at(40, 26), rgb(check.lower)));
    EXPECT_TRUE(is_near(image.at(40, 14), rgb(check.inside)));
    // the corners two edges share belong to the ones above and at the left
    EXPECT_TRUE(is_near(image.at(78, 1), rgb(check.upper)));
    EXPECT_TRUE(is_near(image.at(1, 26), rgb(check.upper)));
  }

  const test::Image standard = button(ControlState::default_button);
  EXPECT_TRUE(is_near(standard.at(40, 1), rgb(0x6B605B)));
  EXPECT_TRUE(is_near(standard.at(40, 2), rgb(0xC6B2A8)));
  EXPECT_TRUE(is_near(standard.at(40, 3), rgb(0xE7DEDA)));
  EXPECT_TRUE(is_near(standard.at(40, 24), rgb(0x6B605B)));
  EXPECT_TRUE(is_near(standard.at(40, 26), rgb(0xE7DEDA)));
}

TEST(MotifLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled under the mouse, under the
  //   mouse and pressed.
  // Success criteria: nothing in the first two cases, the usual edges in the
  //   others.
  // Why it matters: tool bars are made of them; one that shows no answer to
  //   the mouse looks like a picture.
  const ControlStateFlags flat = ControlState::flat;
  const Rgba8 window = rgb(0xC6B2A8);
  EXPECT_TRUE(is_near(button(flat).at(40, 1), window));
  EXPECT_TRUE(is_near(
      button(flat | ControlState::hover | ControlState::disabled).at(40, 1),
      window));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::hover).at(40, 1), rgb(0xE7DEDA)));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::clicked).at(40, 1), rgb(0x6B605B)));
}

TEST(MotifLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: both controls in a square of 22, off, on, pressed and
  //   between on and off: their edges and their middle.
  // Success criteria: off they are raised; on the box is sunken and has a black
  //   check mark, the disk is orange; pressed they show what the click will
  //   make of them; between on and off the edge is a mixture.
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
  // the box lies 3 inside the square, the disk 1
  const test::Image off_box = mark(false, {});
  EXPECT_TRUE(is_near(off_box.at(10, 3), rgb(0xE7DEDA)));
  EXPECT_TRUE(is_near(off_box.at(10, 18), rgb(0x6B605B)));
  EXPECT_TRUE(is_near(off_box.at(10, 14), rgb(0xC6B2A8)));
  const test::Image on_box = mark(false, on);
  EXPECT_TRUE(is_near(on_box.at(10, 3), rgb(0x6B605B)));
  EXPECT_TRUE(is_near(on_box.at(5, 5), rgb(0xA8978F)));
  EXPECT_TRUE(is_near(on_box.at(10, 14), rgb(0x000000)));
  EXPECT_TRUE(is_near(mark(false, ControlState::clicked).at(10, 14),
                      on_box.at(10, 14), 0));
  EXPECT_TRUE(is_near(mark(false, on | ControlState::clicked).at(10, 14),
                      off_box.at(10, 14), 0));
  const test::Image between = mark(false, ControlState::partially_activated);
  EXPECT_TRUE(is_near(between.at(10, 3), between.at(10, 18), 0));
  EXPECT_FALSE(is_near(between.at(10, 14), rgb(0x000000), 40));
  EXPECT_FALSE(is_near(between.at(10, 14), between.at(5, 5), 40));

  EXPECT_TRUE(is_near(mark(true, {}).at(11, 11), rgb(0xC6B2A8)));
  EXPECT_TRUE(is_near(mark(true, {}).at(4, 4), rgb(0xE7DEDA), 12));
  EXPECT_TRUE(is_near(mark(true, on).at(11, 11), rgb(0xEDA870)));
  EXPECT_TRUE(
      is_near(mark(true, ControlState::focused).at(0, 0), rgb(0xEDA870)));
}

TEST(MotifLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xC6B2A8)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(MotifLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 42 x 17, off and on.
  // Success criteria: off, the raised thumb is the left half and the groove
  //   beside it dark; on, the thumb is the right half and the groove orange.
  // Why it matters: NewGUI has this control and Motif has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(42, 17,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const test::Image off = toggle({});
  EXPECT_TRUE(is_near(off.at(10, 8), rgb(0xC6B2A8)));
  EXPECT_TRUE(is_near(off.at(30, 8), rgb(0xA8978F)));
  const test::Image on = toggle(ControlState::activated);
  EXPECT_TRUE(is_near(on.at(10, 8), rgb(0xEDA870)));
  EXPECT_TRUE(is_near(on.at(30, 8), rgb(0xC6B2A8)));
}

TEST(MotifLookTest, FillsBarsUpToTheirPosition) {
  // What is tested: a progress bar of 100 x 17 filled to 40; a slider's bar of
  //   100 x 15 with one color, and with two at 40 percent, horizontal and
  //   vertical.
  // Success criteria: a sunken edge; the progress bar has the given color
  //   before the position and the window's after it; the slider's groove has
  //   one color unless the application gives two, and fills from below when
  //   vertical.
  // Why it matters: a bar's only message is where the color ends.
  const test::Image progress =
      drawn(100, 17,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_status_bar(context, rect, {}, color(0xA8978F), 40);
            });
  EXPECT_TRUE(is_near(progress.at(20, 1), rgb(0x6B605B)));
  EXPECT_TRUE(is_near(progress.at(39, 8), rgb(0xA8978F)));
  EXPECT_TRUE(is_near(progress.at(40, 8), rgb(0xC6B2A8)));
  EXPECT_TRUE(is_near(progress.at(60, 15), rgb(0xE7DEDA)));

  const auto slider = [](layout::Orientation orientation, bool filled) {
    const bool horizontal = orientation == layout::Orientation::horizontal;
    return drawn(horizontal ? 100 : 15, horizontal ? 15 : 100,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   const gfx::Color bar =
                       look.slider_bar_color(context.palette, {});
                   look.draw_slider_bar(context, rect, {},
                                        filled ? color(0x00FF00) : bar, bar,
                                        0.4F, {}, orientation);
                 });
  };
  const Rgba8 groove = rgb(0xA8978F);
  const Rgba8 fill = rgb(0x00FF00);
  const auto across = layout::Orientation::horizontal;
  const auto upright = layout::Orientation::vertical;
  EXPECT_TRUE(is_near(slider(across, false).at(20, 0), rgb(0x6B605B)));
  EXPECT_TRUE(is_near(slider(across, false).at(20, 7), groove));
  EXPECT_TRUE(is_near(slider(across, false).at(60, 7), groove));
  EXPECT_TRUE(is_near(slider(across, true).at(20, 7), fill));
  EXPECT_TRUE(is_near(slider(across, true).at(60, 7), groove));
  EXPECT_TRUE(is_near(slider(upright, true).at(7, 80), fill));
  EXPECT_TRUE(is_near(slider(upright, true).at(7, 40), groove));
}

TEST(MotifLookTest, DividesTheThumbOfASlider) {
  // What is tested: a slider's thumb in the size the look gives, horizontal and
  //   vertical.
  // Success criteria: a raised box, longer along the bar, with a dark line and
  //   a light one across its middle.
  // Why it matters: the line is what one sets the value with; along the bar it
  //   would point nowhere.
  const text::TextSystem& system = text::TextSystem::get_default();
  const auto look = motiflook::create_motif_look();
  for (const auto orientation :
       {layout::Orientation::horizontal, layout::Orientation::vertical}) {
    SCOPED_TRACE(static_cast<int>(orientation));
    const bool horizontal = orientation == layout::Orientation::horizontal;
    const auto size = look->slider_thumb_size(system, orientation);
    if (!size.has_value()) {
      FAIL() << "the look names no size";
    }
    EXPECT_EQ(size->w > size->h, horizontal);
    const test::Image thumb =
        drawn(horizontal ? 30 : 15, horizontal ? 15 : 30,
              [=](const look::ControlLook& given, look::DrawContext& context,
                  gfx::Rect& rect) {
                given.draw_slider_thumb(context, rect, {}, {}, orientation);
              });
    // \a along the bar, \a depth across it
    const auto at = [&](std::int32_t along, std::int32_t depth) {
      return horizontal ? thumb.at(along, depth) : thumb.at(depth, along);
    };
    EXPECT_TRUE(is_near(at(5, 1), rgb(0xE7DEDA)));
    EXPECT_TRUE(is_near(at(1, 7), rgb(0xE7DEDA)));
    EXPECT_TRUE(is_near(at(28, 7), rgb(0x6B605B)));
    EXPECT_TRUE(is_near(at(14, 7), rgb(0x6B605B)));
    EXPECT_TRUE(is_near(at(15, 7), rgb(0xE7DEDA)));
    EXPECT_TRUE(is_near(at(8, 7), rgb(0xC6B2A8)));
  }
}

TEST(MotifLookTest, OpensTheSelectedTabToItsPage) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, in the bar the look draws.
  // Success criteria: lines of 2 pixels, light above and at the left, dark
  //   below and at the right, with the outer corners cut off; the page's edge
  //   goes on below the other tab and not below the selected one.
  // Why it matters: tabs can be at any side of their page; a line at the wrong
  //   side would close the selected tab.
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
    // the pixel \a depth from the bar's outer edge and \a along it
    const auto at_depth = [side](const test::Image& image, std::int32_t depth,
                                 std::int32_t along) {
      switch (side) {
        case look::Border::top:
          return image.at(along, depth);
        case look::Border::bottom:
          return image.at(along, 39 - depth);
        case look::Border::left:
          return image.at(depth, along);
        case look::Border::right:
          return image.at(39 - depth, along);
      }
      return Rgba8{};
    };
    const Rgba8 window = rgb(0xC6B2A8);
    const Rgba8 light = rgb(0xE7DEDA);
    const Rgba8 dark = rgb(0x6B605B);
    const Rgba8 outer =
        side == look::Border::top || side == look::Border::left ? light : dark;
    for (const bool selected : {true, false}) {
      SCOPED_TRACE(selected);
      const test::Image image = tab(selected);
      EXPECT_TRUE(is_near(at_depth(image, 0, 20), outer));
      EXPECT_TRUE(is_near(at_depth(image, 1, 20), outer));
      EXPECT_TRUE(is_near(at_depth(image, 2, 20), window));
      EXPECT_TRUE(is_near(at_depth(image, 20, 0), light));
      EXPECT_TRUE(is_near(at_depth(image, 20, 39), dark));
      EXPECT_TRUE(is_near(at_depth(image, 0, 0), window));
      EXPECT_TRUE(is_near(at_depth(image, 39, 20), selected ? window : outer));
      EXPECT_TRUE(is_near(at_depth(image, 38, 20), selected ? window : outer));
    }
  }
}

TEST(MotifLookTest, DrawsTheScrollBarWithItsButtons) {
  // What is tested: a scroll bar of 13 x 100 and one of 100 x 13 with a thumb
  //   from 20 to 60, at rest and with nothing to scroll, and a button at its
  //   end at rest and pressed.
  // Success criteria: a sunken groove with a raised thumb inside its edge; with
  //   nothing to scroll the window's color without a thumb. The button is an
  //   arrow alone, with the window's color inside and light at its left, dark
  //   when pressed.
  // Why it matters: a thumb over a bar that does nothing would mislead.
  const auto bar = [](layout::Orientation orientation,
                      ControlStateFlags flags) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 13 : 100, upright ? 100 : 13,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          gfx::Rect thumb =
              upright ? gfx::Rect{0, 20, 13, 60} : gfx::Rect{20, 0, 60, 13};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const test::Image upright = bar(layout::Orientation::vertical, {});
  const test::Image across = bar(layout::Orientation::horizontal, {});
  // \a depth across the bar, \a along it
  const auto expect_at = [&](std::int32_t depth, std::int32_t along,
                             std::uint32_t expected) {
    SCOPED_TRACE(testing::Message() << depth << ", " << along);
    EXPECT_TRUE(is_near(upright.at(depth, along), rgb(expected)));
    EXPECT_TRUE(is_near(across.at(along, depth), rgb(expected)));
  };
  expect_at(0, 10, 0x6B605B);
  expect_at(6, 10, 0xA8978F);
  expect_at(12, 10, 0xE7DEDA);
  expect_at(0, 40, 0x6B605B);
  expect_at(1, 40, 0xE7DEDA);
  expect_at(6, 20, 0xE7DEDA);
  expect_at(6, 40, 0xC6B2A8);
  expect_at(6, 59, 0x6B605B);
  expect_at(11, 40, 0x6B605B);
  const test::Image idle =
      bar(layout::Orientation::vertical, ControlState::disabled);
  EXPECT_TRUE(is_near(idle.at(6, 40), rgb(0xC6B2A8)));
  EXPECT_TRUE(is_near(idle.at(6, 20), rgb(0xC6B2A8)));

  const auto end = [](bool down) {
    return drawn(13, 13,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_scroll_bar_border(context, rect, {}, {},
                                               layout::Orientation::vertical);
                   look.draw_scroll_bar_button(
                       context, rect, {}, {}, {}, look::ArrowDirection::up,
                       layout::Orientation::vertical, down);
                 });
  };
  EXPECT_TRUE(is_near(end(false).at(6, 8), rgb(0xC6B2A8)));
  EXPECT_TRUE(is_near(end(false).at(2, 2), rgb(0xA8978F)));
  EXPECT_TRUE(is_near(end(false).at(6, 11), rgb(0x6B605B), 4));
  EXPECT_TRUE(is_near(end(true).at(6, 11), rgb(0xE7DEDA), 4));
  EXPECT_TRUE(motiflook::create_motif_look()->has_scroll_bar_arrows());
}

TEST(MotifLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: a menu bar of 60 x 28 and an open title in it, and the
  //   color of its text.
  // Success criteria: the measured colors: a raised bar; the title is sunken
  //   into it and darker, with white text.
  // Why it matters: it is the only sign of which title the open menu belongs
  //   to.
  const auto bar = [](bool open) {
    return drawn(60, 28,
                 [open](const look::ControlLook& look,
                        look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_menu_bar_background(context, rect, {}, {});
                   gfx::Rect title{4, 2, 40, 26};
                   if (open) {
                     look.draw_menu_bar_item_background(
                         context, title, {}, ControlState::activated);
                   }
                 });
  };
  EXPECT_TRUE(is_near(bar(false).at(30, 0), rgb(0xADCED8)));
  EXPECT_TRUE(is_near(bar(false).at(30, 14), rgb(0x4992A7)));
  EXPECT_TRUE(is_near(bar(false).at(30, 27), rgb(0x244953)));
  EXPECT_TRUE(is_near(bar(true).at(30, 2), rgb(0x244953)));
  EXPECT_TRUE(is_near(bar(true).at(30, 14), rgb(0x3E7C8E)));
  EXPECT_TRUE(is_near(bar(true).at(30, 25), rgb(0xADCED8)));
  EXPECT_EQ(motiflook::create_motif_look()->menu_bar_item_text_color(
                motiflook::motif_palette(false)),
            color(0xFFFFFF));
}

TEST(MotifLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 70 with a selected item of 26, the mark of
  //   an item, and the arrow of one with a submenu; the room for a shadow.
  // Success criteria: the measured colors: a raised menu, the item sunken into
  //   it from edge to edge; a white check mark in a sunken box; the arrow is an
  //   edge alone, light at its left; there is no shadow.
  // Why it matters: the selected item is what a click chooses.
  const gfx::Color text = color(0xFFFFFF);
  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const test::Image image =
      drawn(66, 70,
            [&text](const look::ControlLook& look, look::DrawContext& context,
                    gfx::Rect& rect) {
              look.draw_menu_background(context, rect, {}, {});
              gfx::Rect item{1, 1, 65, 27};
              look.draw_menu_item_background(context, item, {},
                                             ControlState::activated);
              look.draw_menu_item_mark(context, {1, 40, 21, 66}, text, {});
              gfx::Rect arrow{44, 40, 60, 66};
              look.draw_arrow_shape(context, arrow, text,
                                    look::ArrowDirection::right, {}, menu_tint);
            });
  EXPECT_TRUE(is_near(image.at(0, 35), rgb(0xADCED8)));
  EXPECT_TRUE(is_near(image.at(65, 35), rgb(0x244953)));
  EXPECT_TRUE(is_near(image.at(33, 35), rgb(0x4992A7)));
  EXPECT_TRUE(is_near(image.at(33, 1), rgb(0x244953)));
  EXPECT_TRUE(is_near(image.at(33, 14), rgb(0x3E7C8E)));
  EXPECT_TRUE(is_near(image.at(33, 26), rgb(0xADCED8)));
  int white = 0;
  int light = 0;
  for (std::int32_t y = 40; y < 66; y++) {
    for (std::int32_t x = 2; x < 20; x++) {
      white += is_near(image.at(x, y), rgb(0xFFFFFF), 30) ? 1 : 0;
    }
    for (std::int32_t x = 44; x < 50; x++) {
      light += is_near(image.at(x, y), rgb(0xADCED8), 4) ? 1 : 0;
    }
  }
  EXPECT_GT(white, 6);
  EXPECT_LT(white, 60);
  EXPECT_GT(light, 8);
  EXPECT_TRUE(is_near(image.at(50, 53), rgb(0x4992A7)));
  EXPECT_EQ(motiflook::create_motif_look()->menu_shadow_insets(),
            look::Insets{});
}

TEST(MotifLookTest, DropDownsHaveTheColorsOfMenus) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 30 at rest,
  //   pressed and with the focus: edge, surface and the bar at its right.
  // Success criteria: a button's edges in the menus' colors, a raised bar of
  //   its own, the orange line with the focus.
  // Why it matters: NewGUI writes its text in the menus' color, which could not
  //   be read on the window's.
  const auto field = [](ControlStateFlags flags) {
    return drawn(80, 30,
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
  EXPECT_TRUE(is_near(rest.at(40, 0), rgb(0xC6B2A8)));
  EXPECT_TRUE(is_near(rest.at(40, 1), rgb(0xADCED8)));
  EXPECT_TRUE(is_near(rest.at(40, 28), rgb(0x244953)));
  EXPECT_TRUE(is_near(rest.at(20, 15), rgb(0x4992A7)));
  int light = 0;
  int dark = 0;
  for (std::int32_t y = 5; y < 25; y++) {
    light += is_near(rest.at(62, y), rgb(0xADCED8)) ? 1 : 0;
    dark += is_near(rest.at(62, y), rgb(0x244953)) ? 1 : 0;
  }
  EXPECT_EQ(light, 1);
  EXPECT_EQ(dark, 1);
  EXPECT_TRUE(is_near(field(ControlState::clicked).at(20, 15), rgb(0x3E7C8E)));
  EXPECT_TRUE(is_near(field(ControlState::focused).at(40, 0), rgb(0xEDA870)));
}

TEST(MotifLookTest, SpinnerButtonsLieBesideTheField) {
  // What is tested: a spinner's button of 20 x 28 at rest, pressed as NewGUI's
  //   spinner says it (activated) and as other controls do (clicked), and
  //   disabled.
  // Success criteria: the window's color behind a line of the field's light;
  //   both ways of pressing give the same darker color; the sign's area is
  //   what is right of the line.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  gfx::Rect sign{};
  const auto spinner = [&sign](ControlStateFlags flags) {
    return drawn(20, 28,
                 [flags, &sign](const look::ControlLook& look,
                                look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_spinner_button(context, rect, {}, flags,
                                            look::Border::top |
                                                look::Border::bottom |
                                                look::Border::right);
                   sign = rect;
                 });
  };
  const test::Image rest = spinner({});
  EXPECT_TRUE(is_near(rest.at(0, 14), rgb(0xBABDC6)));
  EXPECT_TRUE(is_near(rest.at(10, 14), rgb(0xC6B2A8)));
  EXPECT_EQ(sign, (gfx::Rect{1, 0, 20, 28}));
  EXPECT_TRUE(
      is_near(spinner(ControlState::activated).at(10, 14), rgb(0xA8978F)));
  EXPECT_TRUE(
      is_near(spinner(ControlState::clicked).at(10, 14), rgb(0xA8978F)));
  EXPECT_TRUE(
      is_near(spinner(ControlState::disabled).at(10, 14), rgb(0xC6B2A8)));
}

TEST(MotifLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 100 x 34 at rest, with the
  //   focus, disabled and invalid, and the background the look names for its
  //   text.
  // Success criteria: the measured sunken edge and slate surface, which is also
  //   the text's background; the line around it is orange with the focus and
  //   red when invalid.
  // Why it matters: the text view paints its own background over the frame's;
  //   in another color it would be a box within the field.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t around = 0xC6B2A8;
  };
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}},
      {.name = "focus", .flags = ControlState::focused, .around = 0xEDA870},
      {.name = "disabled", .flags = ControlState::disabled},
      {.name = "invalid", .flags = ControlState::invalid, .around = 0xA00000}};
  const auto look = motiflook::create_motif_look();
  const look::Palette palette = motiflook::motif_palette(false);
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = drawn(
        100, 34,
        [&](const look::ControlLook& given, look::DrawContext& context,
            gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, panel, check.flags);
        });
    EXPECT_TRUE(is_near(image.at(50, 0), rgb(check.around)));
    EXPECT_TRUE(is_near(image.at(50, 1), rgb(0x32353E)));
    EXPECT_TRUE(is_near(image.at(1, 17), rgb(0x32353E)));
    EXPECT_TRUE(is_near(image.at(50, 32), rgb(0xBABDC6)));
    EXPECT_TRUE(is_near(image.at(50, 17), rgb(0x686F82)));
    const auto background =
        look->text_control_background(palette, panel, check.flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), rgb(0x686F82)));
  }
}

TEST(MotifLookTest, EtchesGroups) {
  // What is tested: the frame of a group of 60 x 40 and its insets.
  // Success criteria: a dark line and a light one at every side, light first
  //   seen from inside at the right and below; the content begins inside both.
  // Why it matters: the frame is what holds the controls of a group together.
  gfx::Rect inside{};
  const test::Image group =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  EXPECT_TRUE(is_near(group.at(30, 0), rgb(0x6B605B)));
  EXPECT_TRUE(is_near(group.at(30, 1), rgb(0xE7DEDA)));
  EXPECT_TRUE(is_near(group.at(58, 20), rgb(0x6B605B)));
  EXPECT_TRUE(is_near(group.at(59, 20), rgb(0xE7DEDA)));
  EXPECT_GE(inside.x0, 2);
  EXPECT_LE(inside.y1, 38);
}

TEST(MotifLookTest, LabelsHaveOneWeightAndTheSystemsFont) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: no label is bold, the titles are black; the look wants
  //   the desktop's font.
  // Why it matters: without the font of its settings a program stands out on
  //   the desktop.
  const auto look = motiflook::create_motif_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(motiflook::motif_palette(false)),
            color(0x000000));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(MotifLookTest, InvertsSelectedRows) {
  // What is tested: a row of 100 x 22 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list.
  // Success criteria: a selected row is white from edge to edge with text in
  //   the list's slate; the mouse marks nothing; every list is slate, the
  //   sidebars too.
  // Why it matters: the selection is what the next command acts on; white text
  //   on the white row could not be read.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(100, 22,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const auto look = motiflook::create_motif_look();
  const look::Palette palette = motiflook::motif_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    EXPECT_TRUE(is_near(row(kind, selected).at(0, 0), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(row(kind, selected).at(99, 21), rgb(0xFFFFFF)));
    EXPECT_TRUE(
        is_near(row(kind, ControlState::hover).at(50, 10), rgb(0xC6B2A8)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0x686F82));
    EXPECT_EQ(look->list_item_text_color(palette, {}, kind), color(0xFFFFFF));
    EXPECT_EQ(look->list_background(palette, kind), color(0x686F82));
  }
}

TEST(MotifLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: 28, 30, 44 and 22 pixels and 42 x 17 times the font's
  //   size over 10 pt, rounded; a text field has room for its line inside the
  //   edge.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = motiflook::create_motif_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor =
      system.font_size(text::FontRole::plain) / (10.0F * 96 / 72);
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(28 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field), std::round(30 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(44 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(22 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(42 * factor), std::round(17 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 2);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(MotifLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = motiflook::create_motif_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = motiflook::motif_palette(false);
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

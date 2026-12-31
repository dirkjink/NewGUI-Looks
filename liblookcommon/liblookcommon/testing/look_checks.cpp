// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/testing/look_checks.hpp>

#include <liblookcommon/testing/controls.hpp>
#include <liblookcommon/testing/pixels.hpp>

#include <gtest/gtest.h>
#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/image_registry.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/test/image.hpp>
#include <libngui/test/look_calls.hpp>
#include <libngui/text/text_system.hpp>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <limits>
#include <string>
#include <string_view>
#include <vector>

namespace lookcommon::testing {

using namespace ngui;
using look::ControlKind;
using look::ControlState;
using look::ControlStateFlags;
using test::Rgba8;

namespace {

float height_of(const look::ControlLook& look, ControlKind kind) {
  return look.control_height(kind, text::TextSystem::get_default())
      .value_or(-1);
}

// The text of a field fits between its insets, which are at least \a inset.
void check_text_field(const look::ControlLook& look, float inset) {
  const text::TextSystem& system = text::TextSystem::get_default();
  const text::FontHeight font = system.height(text::FontRole::plain);
  const look::Insets insets = look.text_control_insets(system);
  EXPECT_GE(insets.top, inset);
  EXPECT_GE(
      height_of(look, ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

}  // namespace

void check_registration(RegisterLook* register_look, std::string_view look_id,
                        std::string_view id, std::string_view name) {
  look::LookRegistry registry;
  ASSERT_TRUE(register_look(registry).has_value());
  const auto again = register_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found = registry.find(look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, id);
  EXPECT_EQ(info.display_name, name);
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

void check_plugin(const std::filesystem::path& plugin, std::string_view look_id,
                  const look::ControlLook& linked) {
  look::LookRegistry registry;
  const auto id = registry.load_plugin(plugin);
  ASSERT_TRUE(id.has_value()) << id.error().message;
  EXPECT_EQ(*id, look_id);

  const auto found = registry.find(look_id, gfx::extension::Caps{});
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ((*found)->info().display_name, linked.info().display_name);
  EXPECT_EQ((*found)->info().version, linked.info().version);
}

void check_odd_rectangles(const look::ControlLook& look,
                          const std::vector<look::Palette>& palettes) {
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  for (const look::Palette& palette : palettes) {
    for (const test::LookCall& call : every_call(look)) {
      for (const ControlState state :
           {ControlState::focused, ControlState::clicked,
            ControlState::activated, ControlState::hover,
            ControlState::disabled, ControlState::default_button}) {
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
}

void check_tool_button_icon(const look::ControlLook& look,
                            const look::Palette& palette, const Rgba8& window,
                            float side) {
  std::vector<std::uint8_t> red;
  for (int i = 0; i < 20 * 20; i++) {
    red.insert(red.end(), {255, 0, 0, 255});
  }
  gfx::ImageRegistry& images = gfx::ImageRegistry::get_default();
  const auto icon =
      images.add({.width = 20, .height = 20, .stride = 80, .bytes = red});
  if (!icon.has_value()) {
    FAIL() << icon.error().message;
  }
  const test::Image tool = draw_control(
      look, palette, side, side,
      [&icon](const look::ControlLook& drawing, look::DrawContext& context,
              gfx::Rect& rect) {
        const gfx::Color base{};
        const ControlStateFlags flat = ControlState::flat;
        drawing.draw_button_frame(context, rect, base, base, flat);
        drawing.draw_button_background(context, rect, base, flat);
        drawing.draw_label(
            context, "", *icon, rect, base, flat,
            layout::Alignment{.horizontal = layout::HorizontalAlignment::center,
                              .vertical = layout::VerticalAlignment::middle});
      });
  const auto middle = static_cast<std::int32_t>(side / 2);
  EXPECT_TRUE(is_near(tool.at(middle, middle), rgb(0xFF0000)));
  EXPECT_TRUE(is_near(tool.at(1, 1), window));
  EXPECT_TRUE(images.release(*icon).has_value());
}

void check_focus_of_marks(const DrawMark& mark, std::int32_t side,
                          int unmarked) {
  for (const bool dark : {false, true}) {
    for (const bool radio : {false, true}) {
      for (const ControlStateFlags state :
           {ControlStateFlags{}, ControlStateFlags(ControlState::activated)}) {
        const test::Image without = mark(radio, state, dark);
        const test::Image with =
            mark(radio, state | ControlState::focused, dark);
        int differing = 0;
        for (std::int32_t i = 0; i < side * side; i++) {
          const int step = std::abs(with.at(i % side, i / side).g -
                                    without.at(i % side, i / side).g);
          differing += step > 40 ? 1 : 0;
        }
        EXPECT_GT(differing, unmarked) << dark << radio;
      }
    }
  }
}

void check_pressed_spinner_button(const look::ControlLook& look,
                                  const look::Palette& palette,
                                  const gfx::Size& size, const Rgba8& pressed,
                                  int tolerance) {
  const auto middle = [&](ControlStateFlags flags) {
    return draw_control(look, palette, size.w, size.h,
                        [flags](const look::ControlLook& drawing,
                                look::DrawContext& context, gfx::Rect& rect) {
                          drawing.draw_spinner_button(context, rect, {}, flags,
                                                      look::Border::top |
                                                          look::Border::bottom |
                                                          look::Border::right);
                        })
        .at(static_cast<std::int32_t>(size.w / 2),
            static_cast<std::int32_t>(size.h / 2));
  };
  const Rgba8 activated = middle(ControlState::activated);
  EXPECT_TRUE(is_near(activated, pressed, tolerance));
  EXPECT_TRUE(is_near(activated, middle(ControlState::clicked), 0));
  EXPECT_FALSE(is_near(activated, middle({})));
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(
      is_near(middle(disabled | ControlState::activated), middle(disabled), 0));
}

void check_line_sizes(const look::ControlLook& look, const LineSizes& sizes) {
  const text::TextSystem& system = text::TextSystem::get_default();
  const text::FontHeight font = system.height(text::FontRole::plain);
  const float line = std::ceil(font.ascent + font.descent + font.leading);
  const float factor = system.font_size(text::FontRole::plain) / 12;
  EXPECT_EQ(height_of(look, ControlKind::button), line + sizes.button);
  EXPECT_EQ(height_of(look, ControlKind::menu_field), line + sizes.menu_field);
  EXPECT_GE(height_of(look, ControlKind::text_control),
            line + sizes.text_control);
  EXPECT_EQ(height_of(look, ControlKind::check_box),
            std::round(sizes.mark * factor));
  EXPECT_EQ(look.switch_size(system),
            (gfx::Size{std::round(sizes.switch_size.w * factor),
                       std::round(sizes.switch_size.h * factor)}));
  check_text_field(look, sizes.inset);
}

void check_font_sizes(const look::ControlLook& look, const FontSizes& sizes) {
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / sizes.font;
  EXPECT_EQ(height_of(look, ControlKind::button),
            std::round(sizes.button * factor));
  EXPECT_EQ(height_of(look, ControlKind::menu_field),
            std::round(sizes.menu_field * factor));
  EXPECT_EQ(height_of(look, ControlKind::tab_bar),
            std::round(sizes.tab_bar * factor));
  EXPECT_EQ(height_of(look, ControlKind::check_box),
            std::round(sizes.mark * factor));
  EXPECT_EQ(
      look.switch_size(system),
      (gfx::Size{std::round(sizes.switch_size.w * factor) + sizes.switch_rim,
                 std::round(sizes.switch_size.h * factor) + sizes.switch_rim}));
  check_text_field(look, sizes.inset);
}

}  // namespace lookcommon::testing

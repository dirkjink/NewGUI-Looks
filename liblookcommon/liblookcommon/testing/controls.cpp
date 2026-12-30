// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/testing/controls.hpp>

#include <liblookcommon/testing/private/render.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/test/image.hpp>
#include <libngui/test/look_calls.hpp>
#include <libngui/text/text_system.hpp>

#include <utility>
#include <vector>

namespace lookcommon::testing {

using namespace ngui;

test::Image draw_control(const look::ControlLook& look,
                         const look::Palette& palette, float width,
                         float height, const Drawing& draw) {
  const gfx::Rect area{0, 0, width, height};
  gfx::Canvas canvas(area);
  canvas.fill_rect(area,
                   {.color = palette.get(look::ColorRole::panel_background)});
  const gfx::extension::Caps caps;
  look::DrawContext context{.canvas = canvas,
                            .caps = caps,
                            .palette = palette,
                            .text = text::TextSystem::get_default(),
                            .scale = 1};
  gfx::Rect rect = area;
  draw(look, context, rect);
  return render(canvas);
}

Drawing button_drawing(look::ControlStateFlags flags) {
  return [flags](const look::ControlLook& look, look::DrawContext& context,
                 gfx::Rect& rect) {
    const gfx::Color base{};
    look.draw_button_frame(context, rect, base, base, flags);
    look.draw_button_background(context, rect, base, flags);
  };
}

Drawing mark_drawing(bool radio, look::ControlStateFlags flags) {
  return [radio, flags](const look::ControlLook& look,
                        look::DrawContext& context, gfx::Rect& rect) {
    if (radio) {
      look.draw_radio_button(context, rect, {}, flags);
    } else {
      look.draw_check_box(context, rect, {}, flags);
    }
  };
}

std::vector<test::LookCall> every_call(const look::ControlLook& look) {
  std::vector<test::LookCall> calls = test::every_look_call(look);
  for (test::LookCall& call : test::every_added_look_call(look)) {
    calls.push_back(std::move(call));
  }
  return calls;
}

}  // namespace lookcommon::testing

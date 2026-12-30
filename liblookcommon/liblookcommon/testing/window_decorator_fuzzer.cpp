// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/testing/window_decorator_fuzzer.hpp>

#include <liblookcommon/testing/private/check.hpp>
#include <liblookcommon/testing/private/fuzz_input.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>
#include <libngui/window_defs.hpp>

#include <cstdint>
#include <memory>
#include <span>

namespace lookcommon::testing {

using namespace ngui;
using details::check;
using details::FuzzInput;
using Region = look::WindowDecorator::Region;

namespace {

Region any_region(FuzzInput& input) {
  return static_cast<Region>(input.byte() % 13);
}

bool inside(const gfx::Rect& inner, const gfx::Rect& outer) {
  return inner.x0 >= outer.x0 && inner.y0 >= outer.y0 && inner.x1 <= outer.x1 &&
         inner.y1 <= outer.y1;
}

bool is_empty(const gfx::Rect& rect) {
  return rect.x0 >= rect.x1 || rect.y0 >= rect.y1;
}

}  // namespace

void fuzz_window_decorator(const look::ControlLook& look,
                           std::span<const std::uint8_t> data) {
  FuzzInput input(data);
  std::unique_ptr<look::WindowDecorator> frame =
      look.create_window_decorator(text::TextSystem::get_default());
  check(frame != nullptr);

  frame->set_window_look(static_cast<WindowLook>(input.byte() % 6));
  frame->set_flags(WindowFlags::from_raw(input.byte() & 0x3f));
  frame->set_content_size({input.length(), input.length()});
  frame->set_focus(input.byte() % 2 == 0);
  frame->set_title(input.text(64));
  frame->set_pressed(any_region(input), input.byte() % 2 == 0);
  frame->set_hover(any_region(input));

  const gfx::Rect bounds = frame->bounds();
  const gfx::Size size = frame->content_size();
  check(inside({0, 0, size.w, size.h}, bounds));
  for (const Region button :
       {Region::close_button, Region::minimize_button, Region::zoom_button}) {
    const gfx::Rect rect = frame->button_rect(button);
    check(is_empty(rect) || inside(rect, bounds));
  }
  const gfx::RRect shape = frame->content_shape();
  check(is_empty(shape.rect) || inside(shape.rect, bounds));
  check(shape.radii.bl >= 0 && shape.radii.br >= 0);
  const gfx::Rect bar = frame->title_bar_rect();
  check(is_empty(bar) || inside(bar, bounds));
  for (const look::WindowDecorator::ResizeArea& area : frame->resize_areas()) {
    check(is_empty(area.rect) || inside(area.rect, bounds));
  }
  if (size.w > 8 && size.h > 8) {
    check(frame->region_at({size.w / 2, size.h / 2}) == Region::none);
  }

  gfx::Canvas canvas(bounds);
  const gfx::extension::Caps caps;
  look::DrawContext context{.canvas = canvas,
                            .caps = caps,
                            .palette = look::Palette::light(),
                            .text = text::TextSystem::get_default(),
                            .scale = 1};
  frame->draw(context);
  check(canvas.finish() != nullptr);

  while (!input.at_end()) {
    const gfx::Point where{input.length(), input.length()};
    const Region region = frame->region_at(where);
    if (region == Region::close_button || region == Region::minimize_button ||
        region == Region::zoom_button) {
      check(frame->button_rect(region).contains(where));
    }
  }
}

}  // namespace lookcommon::testing

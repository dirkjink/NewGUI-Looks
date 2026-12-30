// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/testing/frames.hpp>

#include <liblookcommon/testing/pixels.hpp>
#include <liblookcommon/testing/private/render.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/display_list.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/test/image.hpp>
#include <libngui/text/text_system.hpp>
#include <libngui/window_defs.hpp>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace lookcommon::testing {

using namespace ngui;

namespace {

void draw_on(gfx::Canvas& canvas, look::WindowDecorator& frame,
             const look::Palette& palette, const text::TextSystem& text) {
  const gfx::extension::Caps caps;
  look::DrawContext context{.canvas = canvas,
                            .caps = caps,
                            .palette = palette,
                            .text = text,
                            .scale = 1};
  frame.draw(context);
}

}  // namespace

std::unique_ptr<look::WindowDecorator> make_frame(const look::ControlLook& look,
                                                  std::string_view title,
                                                  WindowLook window_look,
                                                  WindowFlags flags,
                                                  gfx::Size size) {
  auto frame = look.create_window_decorator(text::TextSystem::get_default());
  frame->set_window_look(window_look);
  frame->set_flags(flags);
  frame->set_content_size(size);
  frame->set_focus(true);
  frame->set_title(title);
  return frame;
}

test::Image draw_frame(look::WindowDecorator& frame,
                       const look::Palette& palette,
                       const std::optional<gfx::Color>& background,
                       const text::TextSystem& text) {
  gfx::Canvas canvas(frame.bounds());
  if (background.has_value()) {
    canvas.fill_rect(frame.bounds(), {.color = *background});
  }
  draw_on(canvas, frame, palette, text);
  return render(canvas);
}

std::vector<gfx::GlyphRunRecord> runs_of(look::WindowDecorator& frame,
                                         const look::Palette& palette,
                                         const text::TextSystem& text) {
  gfx::Canvas canvas(frame.bounds());
  draw_on(canvas, frame, palette, text);
  std::vector<gfx::GlyphRunRecord> runs;
  const gfx::DisplayListRef list = canvas.finish();
  for (const gfx::Op operation : list->ops()) {
    if (operation.code() == gfx::OpCode::draw_glyph_run) {
      runs.push_back(operation.as<gfx::GlyphRunRecord>());
    }
  }
  return runs;
}

test::Rgba8 pixel_at(const test::Image& image,
                     const look::WindowDecorator& frame, std::int32_t x,
                     std::int32_t y) {
  const gfx::Rect bounds = frame.bounds();
  return image.at(x - static_cast<std::int32_t>(bounds.x0),
                  y - static_cast<std::int32_t>(bounds.y0));
}

test::Rgba8 pixel_at(const test::Image& image,
                     const look::WindowDecorator& frame, float x, float y) {
  const gfx::Rect bounds = frame.bounds();
  return image.at(static_cast<std::int32_t>(x - bounds.x0),
                  static_cast<std::int32_t>(y - bounds.y0));
}

test::Rgba8 pixel_at(const test::Image& image,
                     const look::WindowDecorator& frame, float x,
                     std::int32_t y) {
  return pixel_at(image, frame, x, static_cast<float>(y));
}

int count_in(const test::Image& image, const look::WindowDecorator& frame,
             const gfx::Rect& area, std::uint32_t color, int tolerance) {
  const gfx::Rect bounds = frame.bounds();
  const auto x0 = static_cast<std::int32_t>(area.x0 - bounds.x0);
  const auto y0 = static_cast<std::int32_t>(area.y0 - bounds.y0);
  const auto width = static_cast<std::int32_t>(area.width());
  const auto height = static_cast<std::int32_t>(area.height());
  int count = 0;
  for (std::int32_t y = 0; y < height; y++) {
    for (std::int32_t x = 0; x < width; x++) {
      count += is_near(image.at(x0 + x, y0 + y), color, tolerance) ? 1 : 0;
    }
  }
  return count;
}

std::string pattern(const test::Image& image,
                    const look::WindowDecorator& frame, const gfx::Rect& area,
                    std::span<const std::pair<char, std::uint32_t>> names,
                    std::uint32_t outside) {
  const gfx::Size size = frame.content_size();
  std::string rows;
  const auto right = static_cast<std::int32_t>(area.x1);
  const auto bottom = static_cast<std::int32_t>(area.y1);
  for (auto y = static_cast<std::int32_t>(area.y0); y < bottom; y++) {
    for (auto x = static_cast<std::int32_t>(area.x0); x < right; x++) {
      const test::Rgba8 there = pixel_at(image, frame, x, y);
      const auto name = std::ranges::find_if(names, [&there](const auto& each) {
        return is_near(there, each.second);
      });
      const bool in_content = x >= 0 && y >= 0 &&
                              static_cast<float>(x) < size.w &&
                              static_cast<float>(y) < size.h;
      if (name == names.end()) {
        rows += '?';
      } else {
        rows += in_content && name->second == outside ? '_' : name->first;
      }
    }
    rows += '\n';
  }
  return rows;
}

}  // namespace lookcommon::testing

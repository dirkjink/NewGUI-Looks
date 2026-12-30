// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/testing/pixels.hpp>

#include <gtest/gtest.h>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/test/image.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <ostream>
#include <span>
#include <string>
#include <utility>

namespace ngui::test {
// NOLINTNEXTLINE(readability-identifier-naming)
void PrintTo(const Rgba8& color, std::ostream* out) {
  *out << '(' << int{color.r} << ", " << int{color.g} << ", " << int{color.b}
       << ", " << int{color.a} << ')';
}
}  // namespace ngui::test

namespace lookcommon::testing {

using ngui::test::Image;
using ngui::test::Rgba8;

namespace {

Balance balance_where(const Image& image, std::int32_t width,
                      std::int32_t height,
                      const std::function<bool(const Rgba8&)>& counts) {
  const auto side = [](std::int32_t at, std::int32_t size) {
    const std::int32_t middle = size / 2;
    return static_cast<int>(at > middle) - static_cast<int>(at < middle);
  };
  Balance balance;
  for (std::int32_t y = 0; y < height; y++) {
    for (std::int32_t x = 0; x < width; x++) {
      if (counts(image.at(x, y))) {
        balance.count++;
        balance.right += side(x, width);
        balance.below += side(y, height);
      }
    }
  }
  return balance;
}

}  // namespace

Rgba8 pixel(const ngui::gfx::Color& given) {
  const auto channel = [](float value) {
    return static_cast<std::uint8_t>(std::lround(value * 255));
  };
  return {.r = channel(given.r),
          .g = channel(given.g),
          .b = channel(given.b),
          .a = 255};
}

::testing::AssertionResult is_near(const Rgba8& actual, const Rgba8& expected,
                                   int tolerance) {
  if (std::abs(actual.r - expected.r) <= tolerance &&
      std::abs(actual.g - expected.g) <= tolerance &&
      std::abs(actual.b - expected.b) <= tolerance) {
    return ::testing::AssertionSuccess();
  }
  return ::testing::AssertionFailure()
         << ::testing::PrintToString(actual) << " instead of "
         << ::testing::PrintToString(expected);
}

bool is_near(const Rgba8& pixel, std::uint32_t color, int tolerance) {
  return static_cast<bool>(is_near(pixel, rgb(color), tolerance));
}

std::string pattern(const Image& image, const ngui::gfx::Rect& area,
                    const Rgba8& wanted, int tolerance) {
  return picture(image, area, [&wanted, tolerance](const Rgba8& there) {
    return is_near(there, wanted, tolerance) ? '#' : '.';
  });
}

std::string picture(const Image& image, const ngui::gfx::Rect& area,
                    const std::function<char(const Rgba8&)>& name_of) {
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

std::string picture(const Image& image, const ngui::gfx::Rect& area,
                    std::span<const std::pair<char, Rgba8>> names) {
  return picture(image, area, [names](const Rgba8& there) {
    const auto name = std::ranges::find_if(names, [&there](const auto& each) {
      return static_cast<bool>(is_near(there, each.second));
    });
    return name == names.end() ? '?' : name->first;
  });
}

Balance balance_of(const Image& image, std::int32_t width, std::int32_t height,
                   const Rgba8& color) {
  return balance_where(image, width, height, [&color](const Rgba8& there) {
    return static_cast<bool>(is_near(there, color));
  });
}

Balance balance_on(const Image& image, std::int32_t width, std::int32_t height,
                   const Rgba8& background) {
  return balance_where(image, width, height, [&background](const Rgba8& there) {
    return !static_cast<bool>(is_near(there, background));
  });
}

}  // namespace lookcommon::testing

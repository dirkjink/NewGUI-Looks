// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief Colors and pixels in the looks' tests: comparing them, and writing
/// parts of an image as text.

#include <gtest/gtest.h>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/test/image.hpp>

#include <cstdint>
#include <functional>
#include <iosfwd>
#include <span>
#include <string>
#include <utility>

// The name GoogleTest looks up beside the type.
namespace ngui::test {
/// Writes \a color as (r, g, b, a) in GoogleTest's messages.
/// \param color The pixel to write.
/// \param out The stream to write to.
// NOLINTNEXTLINE(readability-identifier-naming)
void PrintTo(const Rgba8& color, std::ostream* out);
}  // namespace ngui::test

namespace lookcommon::testing {

/// The opaque pixel of a color written as 0xRRGGBB.
/// \param value The color.
/// \return The pixel.
constexpr ngui::test::Rgba8 rgb(std::uint32_t value) {
  return {.r = static_cast<std::uint8_t>(value >> 16U),
          .g = static_cast<std::uint8_t>(value >> 8U),
          .b = static_cast<std::uint8_t>(value),
          .a = 255};
}

/// The opaque color written as 0xRRGGBB.
/// \param value The color.
/// \return The color.
constexpr ngui::gfx::Color color(std::uint32_t value) {
  const ngui::test::Rgba8 pixel = rgb(value);
  return ngui::gfx::Color::from_rgba8(pixel.r, pixel.g, pixel.b, 255);
}

/// The opaque pixel nearest to a color.
/// \param given The color; its alpha is ignored.
/// \return The pixel.
ngui::test::Rgba8 pixel(const ngui::gfx::Color& given);

/// Whether two pixels are the same but for rounding. Alpha is not compared.
/// \param actual The pixel drawn.
/// \param expected The pixel wanted.
/// \param tolerance How far each component may be off.
/// \return Success, or a failure that names both pixels.
::testing::AssertionResult is_near(const ngui::test::Rgba8& actual,
                                   const ngui::test::Rgba8& expected,
                                   int tolerance = 2);

/// Whether a pixel has a color, but for rounding. Alpha is not compared.
/// \param pixel The pixel drawn.
/// \param color The color wanted, as 0xRRGGBB.
/// \param tolerance How far each component may be off.
/// \return Whether it has.
bool is_near(const ngui::test::Rgba8& pixel, std::uint32_t color,
             int tolerance = 2);

/// The pixels of an area that have a color, as '#', the others as '.'; a row a
/// line.
/// \param image The image.
/// \param area The area, in pixels of \a image.
/// \param wanted The color.
/// \param tolerance How far each component may be off.
/// \return The rows, each with a line feed.
std::string pattern(const ngui::test::Image& image, const ngui::gfx::Rect& area,
                    const ngui::test::Rgba8& wanted, int tolerance = 2);

/// The pixels of an area by the names of their colors, a row a line.
/// \param image The image.
/// \param area The area, in pixels of \a image.
/// \param name_of Gives the name of a pixel's color.
/// \return The rows, each with a line feed.
std::string picture(
    const ngui::test::Image& image, const ngui::gfx::Rect& area,
    const std::function<char(const ngui::test::Rgba8&)>& name_of);

/// The pixels of an area by the names of their colors, a row a line; '?' for
/// any other color.
/// \param image The image.
/// \param area The area, in pixels of \a image.
/// \param names The names; the first color that is_near() gives the name.
/// \return The rows, each with a line feed.
std::string picture(const ngui::test::Image& image, const ngui::gfx::Rect& area,
                    std::span<const std::pair<char, ngui::test::Rgba8>> names);

/// Where some pixels of an image are.
struct Balance {
  int count = 0;  ///< How many there are.
  int right = 0;  ///< How many more right of the middle than left of it.
  int below = 0;  ///< How many more below the middle than above it.
};

/// Where the pixels of a color are.
/// \param image The image.
/// \param width The width to look at, from the left edge on.
/// \param height The height to look at, from the upper edge on.
/// \param color The color.
/// \return Their balance.
Balance balance_of(const ngui::test::Image& image, std::int32_t width,
                   std::int32_t height, const ngui::test::Rgba8& color);

/// Where the pixels are that differ from the background.
/// \param image The image.
/// \param width The width to look at, from the left edge on.
/// \param height The height to look at, from the upper edge on.
/// \param background The color of the background.
/// \return Their balance.
Balance balance_on(const ngui::test::Image& image, std::int32_t width,
                   std::int32_t height, const ngui::test::Rgba8& background);

}  // namespace lookcommon::testing

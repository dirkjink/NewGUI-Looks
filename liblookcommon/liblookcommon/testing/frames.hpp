// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief Making, drawing and examining the window frames of a look, for its
/// tests.

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/display_list.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/test/image.hpp>
#include <libngui/text/text_system.hpp>
#include <libngui/window_defs.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace lookcommon::testing {

/// The frame of a window that has the focus, with the default text system.
/// \param look The look that makes it.
/// \param title The window's title.
/// \param window_look The kind of window.
/// \param flags The window's flags.
/// \param size The size of the content.
/// \return The frame.
std::unique_ptr<ngui::look::WindowDecorator> make_frame(
    const ngui::look::ControlLook& look, std::string_view title,
    ngui::WindowLook window_look, ngui::WindowFlags flags = {},
    ngui::gfx::Size size = {300, 200});

/// What a frame draws, rendered by Skia at scale 1. A failure to render fails
/// the test.
/// \param frame The frame.
/// \param palette The colors.
/// \param background What is there before the frame is drawn, also in the place
/// of the content; white if not given.
/// \param text The text system for the title.
/// \return The image, as large as the frame's bounds; empty if it could not be
/// rendered.
ngui::test::Image draw_frame(
    ngui::look::WindowDecorator& frame, const ngui::look::Palette& palette,
    const std::optional<ngui::gfx::Color>& background = std::nullopt,
    const ngui::text::TextSystem& text = ngui::text::TextSystem::get_default());

/// The texts that a frame draws.
/// \param frame The frame.
/// \param palette The colors.
/// \param text The text system for the title.
/// \return The texts in the order they are drawn.
std::vector<ngui::gfx::GlyphRunRecord> runs_of(
    ngui::look::WindowDecorator& frame, const ngui::look::Palette& palette,
    const ngui::text::TextSystem& text);

/// A pixel of a frame, counted from the content.
/// \param image The image, which shows \a frame.
/// \param frame The frame.
/// \param x The column; negative left of the content.
/// \param y The row; negative above the content.
/// \return The pixel.
ngui::test::Rgba8 pixel_at(const ngui::test::Image& image,
                           const ngui::look::WindowDecorator& frame,
                           std::int32_t x, std::int32_t y);

/// The pixel that holds a point of a frame, counted from the content.
/// \param image The image, which shows \a frame.
/// \param frame The frame.
/// \param x The point's x; negative left of the content.
/// \param y The point's y; negative above the content.
/// \return The pixel.
ngui::test::Rgba8 pixel_at(const ngui::test::Image& image,
                           const ngui::look::WindowDecorator& frame, float x,
                           float y);

/// The pixel that holds a point of a frame, for a point in a whole row.
/// \param image The image, which shows \a frame.
/// \param frame The frame.
/// \param x The point's x; negative left of the content.
/// \param y The row; negative above the content.
/// \return The pixel.
ngui::test::Rgba8 pixel_at(const ngui::test::Image& image,
                           const ngui::look::WindowDecorator& frame, float x,
                           std::int32_t y);

/// How many pixels of an area of a frame have a color.
/// \param image The image, which shows \a frame.
/// \param frame The frame.
/// \param area The area, counted from the content.
/// \param color The color, as 0xRRGGBB.
/// \param tolerance How far each component may be off.
/// \return The number of pixels.
int count_in(const ngui::test::Image& image,
             const ngui::look::WindowDecorator& frame,
             const ngui::gfx::Rect& area, std::uint32_t color,
             int tolerance = 2);

/// The pixels of an area of a frame by the names of their colors, a row a line;
/// '?' for any other color.
/// \param image The image, which shows \a frame.
/// \param frame The frame.
/// \param area The area, counted from the content.
/// \param names The names, colors as 0xRRGGBB; the first that is_near() gives
/// the name.
/// \param outside The color that is there before the frame is drawn: '_' in the
/// content, which the frame must leave as it was, and by its name elsewhere.
/// \return The rows, each with a line feed.
std::string pattern(const ngui::test::Image& image,
                    const ngui::look::WindowDecorator& frame,
                    const ngui::gfx::Rect& area,
                    std::span<const std::pair<char, std::uint32_t>> names,
                    std::uint32_t outside);

}  // namespace lookcommon::testing

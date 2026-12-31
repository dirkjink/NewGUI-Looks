// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The arrows of the looks: triangles, angles, steps of whole pixels and
/// patterns.
///
/// Every arrow lies in the middle of a rectangle and is not larger than it.

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>

#include <array>
#include <span>
#include <string_view>

namespace lookcommon {

/// The three points of an arrow around the middle of a box, its tip in between.
/// \param box The box.
/// \param direction Where the arrow points; a diagonal one points into the
/// corner, and its legs are twice \a high long.
/// \param wide Half the length of its base.
/// \param high Half its height from base to tip.
/// \return The points.
[[nodiscard]] std::array<ngui::gfx::Point, 3> arrow_angle(
    const ngui::gfx::Rect& box, ngui::look::ArrowDirection direction,
    float wide, float high);

/// A triangle that fills a box, as triangle_in() but with its points in the
/// order in which the looks with smooth arrows draw them.
/// \param box The box.
/// \param direction Where it points; a diagonal one points into the corner.
/// \return The points.
[[nodiscard]] std::array<ngui::gfx::Point, 3> arrow_points(
    const ngui::gfx::Rect& box, ngui::look::ArrowDirection direction);

/// Draws a triangle that fills a box on whole pixels.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param direction Where the arrow points; a diagonal one points into the
/// corner.
/// \param color Its color.
/// \param size The size of the box.
void draw_triangle_arrow(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& rect,
                         ngui::look::ArrowDirection direction,
                         const ngui::gfx::Color& color, ngui::gfx::Size size);

/// Draws a triangle that is twice as wide as deep and need not begin on whole
/// pixels; none less than a pixel deep.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param direction Where the arrow points; a diagonal one points into the
/// corner.
/// \param color Its color.
/// \param depth Its height from base to tip.
void draw_smooth_arrow(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& rect,
                       ngui::look::ArrowDirection direction,
                       const ngui::gfx::Color& color, float depth);

/// The measures of an arrow with round corners.
struct RoundedArrow {
  float half = 0;      ///< Half the length of its base.
  float height = 0;    ///< Its height for its base, without the corners.
  float rounding = 0;  ///< The diameter of its corners.
};

/// Draws a triangle with round corners.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param direction Where the arrow points; a diagonal one points into the
/// corner.
/// \param color Its opaque color.
/// \param arrow Its measures.
void draw_rounded_arrow(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& rect,
                        ngui::look::ArrowDirection direction,
                        const ngui::gfx::Color& color,
                        const RoundedArrow& arrow);

/// Draws an arrow in steps of whole pixels, one pixel wide at its tip.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param direction Where the arrow points; a diagonal one is a plain triangle
/// that points into the corner.
/// \param color Its color.
/// \param side The length of its base, made odd.
void draw_stepped_arrow(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& rect,
                        ngui::look::ArrowDirection direction,
                        const ngui::gfx::Color& color, float side);

/// Draws an arrow in steps of whole pixels, also a diagonal one, with a tip of
/// a wanted width.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param direction Where the arrow points; a diagonal one points into the
/// corner.
/// \param color Its color.
/// \param depth Its height from base to tip.
/// \param tip How wide its tip is; the base is wider by twice the depth less
/// one.
void draw_tipped_arrow(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& rect,
                       ngui::look::ArrowDirection direction,
                       const ngui::gfx::Color& color, float depth,
                       float tip = 1);

/// Draws an arrow of a number of rows, each one wider by two than the one
/// before, scaled to whole pixels.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param direction Where the arrow points; a diagonal one is a plain triangle
/// that points into the corner.
/// \param color Its color.
/// \param scale How large a pixel of it is.
/// \param rows The number of its rows from tip to base.
void draw_scaled_arrow(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& rect,
                       ngui::look::ArrowDirection direction,
                       const ngui::gfx::Color& color, float scale,
                       int rows = 4);

/// The patterns of an arrow, as draw_pattern() draws them. They refer to rows
/// that have to outlive them.
struct ArrowRows {
  std::span<const std::string_view> left{};   ///< The one to the left.
  std::span<const std::string_view> right{};  ///< The one to the right.
  std::span<const std::string_view> up{};     ///< The one that points up.
  std::span<const std::string_view> down{};   ///< The one that points down.

  /// The pattern of one of them.
  /// \param direction Where the arrow points.
  /// \return Its pattern; the one that points down for a diagonal one.
  [[nodiscard]] std::span<const std::string_view> toward(
      ngui::look::ArrowDirection direction) const;
};

/// Draws an arrow from a pattern, scaled to whole pixels.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param direction Where the arrow points; a diagonal one is a plain triangle
/// that points into the corner.
/// \param color Its color, for the pixels marked # in the pattern.
/// \param scale How large a pixel of the pattern is.
/// \param rows The patterns.
/// \param corner The side of a diagonal arrow, in pixels of the pattern.
void draw_pattern_arrow(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& rect,
                        ngui::look::ArrowDirection direction,
                        const ngui::gfx::Color& color, float scale,
                        const ArrowRows& rows, float corner = 6);

}  // namespace lookcommon

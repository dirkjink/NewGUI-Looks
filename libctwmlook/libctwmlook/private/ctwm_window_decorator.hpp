// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libctwmlook/private/ctwm_colors.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace ctwmlook::details {

/// The window frame of the look ctwm, as NetBSD configures it: a thin raised
/// edge in red or the accent for the active window and in blue for the others,
/// and in it a lavender title bar with the title at the left. The button of the
/// window's menu, at the left, minimizes the window; those that maximize and
/// close are at the right.
///
/// A button the window's flags take away is left out and the others move up.
/// Windows without a title bar (bordered, modal) get the edge alone, windows
/// without border nothing. The edge resizes the window; that of a window that
/// cannot be resized is of one piece.
class CtwmWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit CtwmWindowDecorator(const ngui::text::TextSystem& text);

  [[nodiscard]] ngui::gfx::Rect bounds() const override;
  [[nodiscard]] std::vector<ngui::gfx::Rect> footprint() const override;
  [[nodiscard]] Region region_at(ngui::gfx::Point where) const override;
  [[nodiscard]] ngui::gfx::Rect button_rect(Region button) const override;
  [[nodiscard]] ngui::gfx::Rect title_bar_rect() const override;
  [[nodiscard]] ngui::gfx::Rect resize_rect() const override;
  [[nodiscard]] std::vector<ResizeArea> resize_areas() const override;

  void draw(ngui::look::DrawContext& context) override;

 protected:
  void state_changed(Change change) override;

 private:
  /// \return The window with its title bar.
  [[nodiscard]] ngui::gfx::Rect frame_rect() const;
  [[nodiscard]] bool has_title_bar() const;
  [[nodiscard]] bool has_border() const;
  /// \return How many buttons the title bar has.
  [[nodiscard]] int button_count() const;
  /// \return The title bar's width: the content's, but at
  /// least room for the buttons.
  [[nodiscard]] float bar_width() const;
  [[nodiscard]] bool is_enabled(Region button) const;
  /// \param palette The palette drawn with.
  /// \return The lines of the edge.
  [[nodiscard]] Shades edge_shades(const ngui::look::Palette& palette) const;
  /// Draws the corners and the edges between them, \a corner long.
  void draw_parts(ngui::gfx::Canvas& canvas, const Shades& shades,
                  float corner) const;
  /// Draws the edge of a window that cannot be resized.
  void draw_ring(ngui::gfx::Canvas& canvas, const Shades& shades) const;
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  void draw_title(ngui::look::DrawContext& context) const;
};

}  // namespace ctwmlook::details

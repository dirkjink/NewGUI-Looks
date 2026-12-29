// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libkde2look/private/kde2_colors.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace kde2look::details {

/// The window frame of the look KDE 2 (docs/kde2-look.md, "Window frame"),
/// after the one KWin 2 draws by default: a border in the color of windows
/// inside a black line, with a thick lower edge by whose ends one resizes the
/// window, and a title bar with a gradient in the accent, a pattern of dots
/// after the title and square buttons at its right end.
///
/// A button the window's flags take away is left out and the others move up.
/// Windows without a title bar (bordered, modal) get the border alone, windows
/// without border nothing. The border resizes the window at every edge and
/// corner.
class Kde2WindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit Kde2WindowDecorator(const ngui::text::TextSystem& text);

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
  /// \return Where the color of the title ends: before the first button.
  [[nodiscard]] float title_end() const;
  /// Draws the lower edge with its two ends.
  /// \param canvas The canvas to draw on.
  /// \param inside The window inside the black line.
  /// \param theme The colors.
  void draw_lower_edge(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& inside,
                       const Theme& theme) const;
  /// Draws the color of the title bar, the title and the dots after it.
  /// \param context What to draw with.
  void draw_title_area(ngui::look::DrawContext& context) const;
  /// Draws the dots of an active window.
  /// \param canvas The canvas to draw on.
  /// \param area What the title leaves free.
  /// \param color The accent.
  static void draw_dots(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& area,
                        const ngui::gfx::Color& color);
  /// Draws a button.
  /// \param context What to draw with.
  /// \param button Which one.
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  /// Draws the title at the left end of its bar.
  /// \param context What to draw with.
  /// \param box The bar.
  /// \return Where the title ends.
  float draw_title(ngui::look::DrawContext& context,
                   const ngui::gfx::Rect& box) const;
};

}  // namespace kde2look::details

// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libgliderlook/private/glider_colors.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <string>
#include <vector>

namespace gliderlook::details {

/// The window frame of the look Glider (docs/glider-look.md, "Window frame"): a
/// steel blue border and title bar that gets darker downwards, and at the right
/// three small buttons that minimize, maximize and close. Without the focus all
/// of it has the color of windows.
///
/// A button the window's flags take away is left out, and the others
/// move up. Windows without a title bar (bordered, modal) get the frame alone,
/// windows without border nothing.
class GliderWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit GliderWindowDecorator(const ngui::text::TextSystem& text);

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
  /// \return How much of the title bar the buttons take.
  [[nodiscard]] float buttons_width() const;
  /// \return The title bar's width: the content's, but at least room for the
  /// buttons and a bit of the title.
  [[nodiscard]] float bar_width() const;
  [[nodiscard]] bool is_enabled(Region button) const;
  /// Draws the border and the title bar of a window with the focus.
  /// \param context What to draw with.
  void draw_focused_edge(ngui::look::DrawContext& context) const;
  /// Draws the same without the focus.
  /// \param context What to draw with.
  void draw_plain_edge(ngui::look::DrawContext& context) const;
  /// Draws the buttons and the title.
  /// \param context What to draw with.
  void draw_title_bar(ngui::look::DrawContext& context) const;
  /// Draws a button.
  /// \param context What to draw with.
  /// \param button Which one.
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  /// \param theme The colors of windows.
  /// \param button A button.
  /// \return The color of its sign.
  [[nodiscard]] ngui::gfx::Color sign_color(const Theme& theme,
                                            Region button) const;
  /// Draws the title.
  /// \param context What to draw with.
  /// \param area The room for it.
  void draw_title(ngui::look::DrawContext& context,
                  const ngui::gfx::Rect& area) const;
};

}  // namespace gliderlook::details

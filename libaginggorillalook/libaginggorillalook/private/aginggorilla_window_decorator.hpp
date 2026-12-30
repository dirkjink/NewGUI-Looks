// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libaginggorillalook/private/aginggorilla_colors.hpp>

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

namespace aginggorillalook::details {

/// The window frame of the look AgingGorilla (docs/aginggorilla-look.md,
/// "Window frame"): a border in black and gray, a black bar with striped slate
/// behind the title, and at the right the round golden buttons that minimize,
/// maximize and close, which hang down from it.
///
/// A button the window's flags take away is left out, and the others
/// move up. Windows without a title bar (bordered, modal) get the frame alone,
/// windows without border nothing.
class AgingGorillaWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit AgingGorillaWindowDecorator(const ngui::text::TextSystem& text);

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
  /// Draws the border.
  /// \param context What to draw with.
  void draw_edge(ngui::look::DrawContext& context) const;
  /// Draws the bar with the buttons and the title.
  /// \param context What to draw with.
  void draw_title_bar(ngui::look::DrawContext& context) const;
  /// Draws a button.
  /// \param context What to draw with.
  /// \param button Which one.
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  /// Draws the title.
  /// \param context What to draw with.
  /// \param area The room for it.
  void draw_title(ngui::look::DrawContext& context,
                  const ngui::gfx::Rect& area) const;
};

}  // namespace aginggorillalook::details

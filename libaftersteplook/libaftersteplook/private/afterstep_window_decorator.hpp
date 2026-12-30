// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libaftersteplook/private/afterstep_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace aftersteplook::details {

/// The window frame of the look AfterStep (docs/afterstep-look.md, "Window
/// frame"): a black line around the window, a title bar with the title and the
/// buttons that maximize, minimize and close at its right end, and a narrow bar
/// below the content, which resizes the window.
///
/// A button the window's flags take away is left out, and the others move up. A
/// window that cannot be resized has the bar below too. Windows without a title
/// bar (bordered, modal) get the line and that bar alone, windows without
/// border nothing.
class AfterstepWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit AfterstepWindowDecorator(const ngui::text::TextSystem& text);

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
  /// \return How high the bar below the content is; 0 without one.
  [[nodiscard]] float resize_bar_height() const;
  /// Draws the title bar with its buttons and the title.
  /// \param context What to draw with.
  void draw_title_bar(ngui::look::DrawContext& context) const;
  /// Draws a button.
  /// \param context What to draw with.
  /// \param button Which one.
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  /// \param palette The palette drawn with.
  /// \return The color of the title bar and the bar below: that of what is
  /// active with the focus.
  [[nodiscard]] ngui::gfx::Color color_of(
      const ngui::look::Palette& palette) const;
  /// Draws the bar that resizes the window.
  /// \param context What to draw with.
  void draw_resize_bar(ngui::look::DrawContext& context) const;
  /// Draws the title at the right end of its room.
  /// \param context What to draw with.
  /// \param box The title bar without its buttons.
  void draw_title(ngui::look::DrawContext& context,
                  const ngui::gfx::Rect& box) const;
};

}  // namespace aftersteplook::details

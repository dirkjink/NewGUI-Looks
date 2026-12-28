// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace athenalook::details {

/// The window frame of the look Athena, as the window manager twm draws it: a
/// thin gray frame, and above the content the title in the accent, between
/// buttons that are boxes with a sign. The one that minimizes is at the left,
/// the one that resizes the window at the right end; beside it are those that
/// close and maximize, which twm has only in a configuration of one's own.
///
/// A button the window's flags take away is left out and the others move up.
/// Windows without a title bar (bordered, modal) get the frame alone, windows
/// without border nothing. The frame resizes the window at every edge and
/// corner. The active window has a pattern beside its title.
class AthenaWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit AthenaWindowDecorator(const ngui::text::TextSystem& text);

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
  /// \param place How many buttons there are before it.
  /// \param from_right Whether counted from the title bar's right end.
  /// \return Where that button is.
  [[nodiscard]] ngui::gfx::Rect button_at(int place, bool from_right) const;
  /// \return Where the button that resizes the window is; empty without one.
  [[nodiscard]] ngui::gfx::Rect resize_button_rect() const;
  /// \param palette The palette drawn with.
  /// \return The color of the title bar.
  [[nodiscard]] ngui::gfx::Color title_color(
      const ngui::look::Palette& palette) const;
  /// \param palette The palette drawn with.
  /// \return The color of the title and of the buttons.
  [[nodiscard]] ngui::gfx::Color text_color(
      const ngui::look::Palette& palette) const;
  /// Draws \a button, right_top_corner for the one that resizes, in \a area.
  void draw_button(ngui::look::DrawContext& context, ngui::gfx::Rect area,
                   Region button, bool pressed) const;
  void draw_title(ngui::look::DrawContext& context) const;
};

}  // namespace athenalook::details

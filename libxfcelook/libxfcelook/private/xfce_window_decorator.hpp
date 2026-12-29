// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libxfcelook/private/xfce_colors.hpp>

#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace xfcelook::details {

/// The window frame of the look Xfce (docs/xfce-look.md, "Window frame"): a
/// border in the color of windows inside a black line, pieces in the accent at
/// its two lower corners, a title bar with the bold title on a tab in the
/// accent that hangs from its upper edge, and at the right end the signs of the
/// buttons.
///
/// A button the window's flags take away is left out and the others move up.
/// Windows without a title bar (bordered, modal) get the border alone, windows
/// without border nothing. The border resizes the window at every edge and
/// corner.
class XfceWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit XfceWindowDecorator(const ngui::text::TextSystem& text);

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
  /// \return Where the tab with the title ends: before the first button.
  [[nodiscard]] float tab_end() const;
  /// Draws the tab and the title.
  /// \param context What to draw with.
  /// \param accent The colors.
  void draw_tab(ngui::look::DrawContext& context, const Surface& accent) const;
  /// Draws a button.
  /// \param context What to draw with.
  /// \param button Which one.
  /// \param paper The colors of the border.
  void draw_button(ngui::look::DrawContext& context, Region button,
                   const Surface& paper) const;
  /// Draws the title in the middle of the tab.
  /// \param context What to draw with.
  /// \param tab The place of the tab.
  void draw_title(ngui::look::DrawContext& context,
                  const ngui::gfx::Rect& tab) const;
};

}  // namespace xfcelook::details

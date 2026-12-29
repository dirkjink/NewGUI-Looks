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

namespace cruxlook::details {

/// The window frame of the look Crux (docs/crux-look.md, "Window frame"): a
/// black line, a title bar whose left part has the accent, breaks into little
/// squares behind the title and goes on in metal, and at its right end the
/// buttons, light boxes with a sign.
///
/// A button the window's flags take away is left out and the others move up.
/// Windows without a title bar (bordered, modal) get the border alone, windows
/// without border nothing. The border resizes the window at every edge and
/// corner.
class CruxWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit CruxWindowDecorator(const ngui::text::TextSystem& text);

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
  /// \return Where the first button begins, or the end of the title bar.
  [[nodiscard]] float buttons_left() const;
  /// Draws the left, right and lower sides of the frame.
  /// \param context What to draw with.
  /// \param frame Its place.
  void draw_sides(ngui::look::DrawContext& context,
                  const ngui::gfx::Rect& frame) const;
  /// Draws the title bar and the title.
  /// \param context What to draw with.
  /// \param bar Its place inside its lines.
  void draw_bar(ngui::look::DrawContext& context,
                const ngui::gfx::Rect& bar) const;
  /// Draws a button.
  /// \param context What to draw with.
  /// \param button Which one.
  void draw_button(ngui::look::DrawContext& context, Region button) const;
};

}  // namespace cruxlook::details

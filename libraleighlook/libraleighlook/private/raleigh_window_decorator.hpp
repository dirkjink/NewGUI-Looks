// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace raleighlook::details {

/// The window frame of the look Raleigh (docs/raleigh-look.md, "Window frame"):
/// the default theme of the window manager Metacity: a border in the color of
/// windows inside a black line, and a title bar with the title in the middle of
/// a striped box in the accent and, at its right end, the signs of the buttons.
///
/// A button the window's flags take away is left out and the others move up.
/// Windows without a title bar (bordered, modal) get the border alone, windows
/// without border nothing. The border resizes the window at every edge and
/// corner.
class RaleighWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit RaleighWindowDecorator(const ngui::text::TextSystem& text);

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
  /// \return Where the box of the title ends: before the first button.
  [[nodiscard]] float title_end() const;
  /// Draws the box of the title, and the title.
  /// \param context What to draw with.
  void draw_title_box(ngui::look::DrawContext& context) const;
  /// Draws a button.
  /// \param context What to draw with.
  /// \param button Which one.
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  /// Draws the title in the middle of its box.
  /// \param context What to draw with.
  /// \param box The place of the box, inside its line.
  void draw_title(ngui::look::DrawContext& context,
                  const ngui::gfx::Rect& box) const;
};

}  // namespace raleighlook::details

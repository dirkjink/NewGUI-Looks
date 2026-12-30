// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libopenboxlook/private/openbox_drawing.hpp>

#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace openboxlook::details {

/// The window frame of the look Openbox (docs/openbox-look.md, "Window frame"):
/// a line around the window, a title bar with the title in its middle and the
/// buttons that minimize, maximize and close at its right end, and a narrow
/// handle below the content, whose ends resize the window and whose middle
/// moves it.
///
/// A button the window's flags take away is left out, and the others move up. A
/// window that cannot be resized has a handle without ends. Windows without a
/// title bar (bordered, modal) get the line and the handle alone, windows
/// without border nothing.
class OpenboxWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit OpenboxWindowDecorator(const ngui::text::TextSystem& text);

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
  /// \return How high the handle and the line above it are; 0 without.
  [[nodiscard]] float handle_room() const;
  /// Draws the title bar with its buttons and the title.
  /// \param context What to draw with.
  void draw_title_bar(ngui::look::DrawContext& context) const;
  /// Draws a button.
  /// \param context What to draw with.
  /// \param button Which one.
  /// \param accent The colors of what is active.
  void draw_button(ngui::look::DrawContext& context, Region button,
                   const Accent& accent) const;
  /// Draws the handle below the content.
  /// \param context What to draw with.
  void draw_handle(ngui::look::DrawContext& context) const;
  /// Draws the title in the middle of its room.
  /// \param context What to draw with.
  /// \param box The title bar without its buttons.
  void draw_title(ngui::look::DrawContext& context,
                  const ngui::gfx::Rect& box) const;
};

}  // namespace openboxlook::details

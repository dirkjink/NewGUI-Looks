// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libsyllablelook/private/syllable_colors.hpp>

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

namespace syllablelook::details {

/// The window frame of the look Syllable (docs/syllable-look.md, "Window
/// frame"): the original's frame "Blue", a border and a title bar that gets
/// lighter downwards, with the title at the left and three wide buttons that
/// minimize, maximize and close at the right. Without the focus it is gray.
///
/// A button the window's flags take away leaves its place empty. Windows
/// without a title bar (bordered, modal) get the border alone, windows without
/// border nothing.
class SyllableWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit SyllableWindowDecorator(const ngui::text::TextSystem& text);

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
  /// \return Where the room for the title ends.
  [[nodiscard]] float title_end() const;
  /// \return The title bar's width: the content's, but at least room for the
  /// buttons and a bit of the title.
  [[nodiscard]] float bar_width() const;
  [[nodiscard]] bool is_enabled(Region button) const;
  /// Draws the border and the surface of the title bar.
  /// \param canvas The canvas to draw on.
  /// \param colors The colors of the frame.
  void draw_edge(ngui::gfx::Canvas& canvas, const FrameColors& colors) const;
  /// Draws a button, if the window has it.
  /// \param canvas The canvas to draw on.
  /// \param button Which one.
  /// \param frame The colors of the frame.
  void draw_button(ngui::gfx::Canvas& canvas, Region button,
                   const FrameColors& frame) const;
  /// Draws the title.
  /// \param context What to draw with.
  /// \param area The room for it.
  void draw_title(ngui::look::DrawContext& context,
                  const ngui::gfx::Rect& area) const;
};

}  // namespace syllablelook::details

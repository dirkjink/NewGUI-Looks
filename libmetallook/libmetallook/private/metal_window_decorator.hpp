// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libmetallook/private/metal_colors.hpp>

#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace metallook::details {

/// The window frame of the look Metal: lines in two colors around the window
/// and a title bar, whose rows of small bumps go from the title to the buttons.
///
/// At the right end stand the buttons that minimize, maximize and close. Each
/// is there only if it does something, in floating windows only the last.
/// Dialogs without a title bar (modal) get the frame alone, other windows
/// without one (bordered) a line, windows without border nothing. The frame
/// resizes the window.
class MetalWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit MetalWindowDecorator(const ngui::text::TextSystem& text);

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
  /// \return The window with its frame.
  [[nodiscard]] ngui::gfx::Rect box_rect() const;
  /// \return The width of the frame around the content.
  [[nodiscard]] float edge() const;
  [[nodiscard]] bool has_title_bar() const;
  [[nodiscard]] bool has_border() const;
  /// \return The title bar's width: the content's, but at
  /// least room for the buttons.
  [[nodiscard]] float bar_width() const;
  /// \return Whether the title bar shows \a button.
  [[nodiscard]] bool is_shown(Region button) const;
  /// \return The title bar without the buttons.
  [[nodiscard]] ngui::gfx::Rect caption_rect() const;
  /// \return The colors of the frame, with or without the focus.
  [[nodiscard]] Theme frame_theme(const ngui::look::Palette& palette) const;
  /// Draws the two lines in the middle of the frame around \a frame.
  static void draw_grooves(ngui::gfx::Canvas& canvas,
                           const ngui::gfx::Rect& frame, const Theme& theme);
  void draw_button(ngui::look::DrawContext& context, const Theme& theme,
                   Region button) const;
  void draw_caption(ngui::look::DrawContext& context, const Theme& theme) const;
};

}  // namespace metallook::details

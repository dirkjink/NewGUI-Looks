// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libgemlook/private/gem_colors.hpp>

#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace gemlook::details {

/// The window frame of the look GEM: a black line around the window with a
/// shadow, and a title bar, whose pattern of dots tells the active window.
///
/// At the left of the title stands the button that closes, at the right end
/// those that minimize and maximize. Each is there only if it does something,
/// in floating windows only the first. Dialogs (modal) get a thin line and a
/// thick one, other windows without a title bar (bordered) the line alone,
/// windows without border nothing. A strip outside the line resizes the window,
/// and in windows for documents a box in the lower right corner of the content.
class GemWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit GemWindowDecorator(const ngui::text::TextSystem& text);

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
  /// \return The window with its title bar, without the shadow.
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
  [[nodiscard]] Inks frame_inks(const ngui::look::Palette& palette) const;
  void draw_button(ngui::look::DrawContext& context, const Inks& inks,
                   const ngui::gfx::Color& sign, Region button) const;
  void draw_caption(ngui::look::DrawContext& context, const Inks& inks) const;
};

}  // namespace gemlook::details

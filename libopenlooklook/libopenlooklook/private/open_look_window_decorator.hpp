// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/insets.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace openlooklook::details {

/// The window frame of the look OPEN LOOK: a black line around the window,
/// wider with the focus, corners that stand out where the window can be
/// resized, and a title in bold letters in the middle, between carved lines
/// with the focus.
///
/// At the left of the title stand the button with the triangle, which minimizes
/// the window as a click does in OPEN LOOK, and the pushpin of its pop-up
/// windows, which closes it when it is pulled out; at the right one to
/// maximize. Each is there only if it does something, in floating windows only
/// the pin. Windows without a title bar (bordered, modal) get the frame alone,
/// windows without border nothing. The frame resizes the window at every edge
/// and corner.
class OpenLookWindowDecorator final : public lookcommon::WindowFrame {
 public:
  explicit OpenLookWindowDecorator(const ngui::text::TextSystem& text);

  [[nodiscard]] std::vector<ngui::gfx::Rect> footprint() const override;
  [[nodiscard]] ngui::gfx::Rect button_rect(Region button) const override;
  [[nodiscard]] ngui::gfx::Rect title_bar_rect() const override;
  [[nodiscard]] std::vector<ResizeArea> resize_areas() const override;

  void draw(ngui::look::DrawContext& context) override;

 protected:
  [[nodiscard]] ngui::gfx::Insets edges() const override;

 private:
  /// \return The title bar's width: the content's, but at
  /// least room for the buttons.
  [[nodiscard]] float bar_width() const override;
  /// \return The title bar without the buttons.
  [[nodiscard]] ngui::gfx::Rect caption_rect() const;
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  void draw_caption(ngui::look::DrawContext& context) const;
};

}  // namespace openlooklook::details

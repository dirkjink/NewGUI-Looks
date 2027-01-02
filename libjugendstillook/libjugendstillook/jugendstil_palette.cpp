// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/jugendstil_look.hpp>
#include <libjugendstillook/private/jugendstil_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace jugendstillook {
namespace {
using namespace details;

// Preserve the chosen accent where possible. On a field of the same
// brightness an accent needs some ink (or some ivory in the night scheme).
gfx::Color against(gfx::Color accent, gfx::Color paper, gfx::Color text,
                   float minimum) {
  for (int step = 0; step < 10; ++step) {
    const auto candidate = mix(accent, text, static_cast<float>(step) / 10);
    if (lookcommon::contrast(candidate, paper) >= minimum) {
      return candidate;
    }
  }
  return text;
}

gfx::Color lettering(gfx::Color ground) {
  if (lookcommon::contrast(ground, ivory) >= label_contrast) {
    return ivory;
  }
  if (lookcommon::contrast(ground, night) >= label_contrast) {
    return night;
  }
  return lookcommon::luminance(ground) > 0.179F ? hex(0x000000) : hex(0xFFFFFF);
}
}  // namespace

ngui::look::Palette jugendstil_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent) {
  using namespace details;
  Palette palette = dark ? Palette::dark() : Palette::light();
  const auto paper = dark ? hex(0x193631) : hex(0xF9F1DC);
  const auto page = dark ? night : hex(0xFFFBEE);
  const auto text = dark ? ivory : ink;
  const auto enamel = dark ? hex(0x90D5B3) : pine;
  const auto dye =
      accent && accent->is_valid() ? lookcommon::over(*accent, enamel) : enamel;
  const auto selection = against(dye, paper, text, 3.5F);
  const auto selected_text = lettering(selection);

  palette.set(ColorRole::panel_background, paper);
  palette.set(ColorRole::desktop, dark ? hex(0x091C19) : hex(0xB1BA9C));
  palette.set(ColorRole::document_background, page);
  palette.set(ColorRole::menu_background, page);
  palette.set(ColorRole::list_background, page);
  palette.set(ColorRole::control_background, dark ? hex(0x264B43) : ivory);
  palette.set(ColorRole::control_border, dark ? hex(0xCBA969) : hex(0x285A48));
  palette.set(ColorRole::tool_tip_background,
              dark ? hex(0x34483B) : hex(0xFFF0BE));
  for (const auto role :
       {ColorRole::panel_text, ColorRole::document_text,
        ColorRole::control_text, ColorRole::list_item_text,
        ColorRole::menu_item_text, ColorRole::tool_tip_text}) {
    palette.set(role, text);
  }

  palette.set(ColorRole::window_tab, dark ? hex(0x0B2825) : pine);
  palette.set(ColorRole::window_text, ivory);
  palette.set(ColorRole::window_border, hex(0x0A342C));
  palette.set(ColorRole::window_inactive_tab,
              dark ? hex(0x2F4541) : hex(0x50665C));
  palette.set(ColorRole::window_inactive_text, hex(0xF2EBD7));
  palette.set(ColorRole::window_inactive_border, hex(0x344A42));

  palette.set(ColorRole::status_bar, selection);
  palette.set(ColorRole::scroll_bar_thumb, selection);
  palette.set(ColorRole::list_selected_background, selection);
  palette.set(ColorRole::menu_selected_background, selection);
  palette.set(ColorRole::menu_selected_border, dark ? brass : gold);
  palette.set(ColorRole::list_selected_item_text, selected_text);
  palette.set(ColorRole::menu_selected_item_text, selected_text);
  palette.set(ColorRole::control_mark, selection);
  palette.set(ColorRole::control_highlight, selection.with_alpha(0.26F));
  palette.set(ColorRole::keyboard_navigation,
              dark ? hex(0xFFCA65) : hex(0x00766B));
  palette.set(ColorRole::navigation_pulse,
              dark ? hex(0xFF9C65) : hex(0xC25422));
  palette.set(ColorRole::success, dark ? hex(0xA4D987) : hex(0x386222));
  palette.set(ColorRole::failure, dark ? hex(0xFF9078) : hex(0xB02616));
  palette.set(ColorRole::link_text, against(dye, paper, text, label_contrast));
  palette.set(ColorRole::link_hover, dark ? gold : hex(0x94451B));
  palette.set(ColorRole::link_active, dark ? hex(0xFFAD91) : hex(0xA22D19));
  palette.set(ColorRole::link_visited, dark ? hex(0xD5B5DB) : hex(0x694C72));
  return palette;
}

}  // namespace jugendstillook

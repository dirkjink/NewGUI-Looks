/*
 * SPDX-FileCopyrightText: 2026 The NewGUI Authors
 *
 * SPDX-License-Identifier: MIT
 */

// Shows SerenityOS's controls, each at a fixed place and in the states that
// need no mouse.
#include <LibGUI/Action.h>
#include <LibGUI/ActionGroup.h>
#include <LibGUI/Application.h>
#include <LibGUI/Button.h>
#include <LibGUI/CheckBox.h>
#include <LibGUI/ComboBox.h>
#include <LibGUI/GroupBox.h>
#include <LibGUI/ItemListModel.h>
#include <LibGUI/Label.h>
#include <LibGUI/LinkLabel.h>
#include <LibGUI/Menu.h>
#include <LibGUI/Menubar.h>
#include <LibGUI/Model.h>
#include <LibGUI/Progressbar.h>
#include <LibGUI/RadioButton.h>
#include <LibGUI/Scrollbar.h>
#include <LibGUI/Slider.h>
#include <LibGUI/SpinBox.h>
#include <LibGUI/Splitter.h>
#include <LibGUI/Statusbar.h>
#include <LibGUI/TabWidget.h>
#include <LibGUI/TableView.h>
#include <LibGUI/TextBox.h>
#include <LibGUI/TreeView.h>
#include <LibGUI/Window.h>
#include <LibMain/Main.h>

// Two groups with three items each; with three columns as a table
class Rows final : public GUI::Model {
 public:
  explicit Rows(bool tree) : m_tree(tree) {}
  virtual int row_count(GUI::ModelIndex const& parent) const override {
    if (!m_tree) {
      return parent.is_valid() ? 0 : 12;
    }
    if (!parent.is_valid()) {
      return 2;
    }
    return !parent.internal_data() ? 3 : 0;
  }
  virtual int column_count(GUI::ModelIndex const&) const override {
    return m_tree ? 1 : 3;
  }
  virtual ErrorOr<String> column_name(int column) const override {
    return String::formatted("Title {}", column + 1);
  }
  virtual GUI::ModelIndex index(int row, int column,
                                GUI::ModelIndex const& parent) const override {
    return create_index(row, column,
                        reinterpret_cast<void*>(static_cast<FlatPtr>(
                            parent.is_valid() ? parent.row() + 1 : 0)));
  }
  virtual GUI::ModelIndex parent_index(
      GUI::ModelIndex const& index) const override {
    if (!index.is_valid() || !index.internal_data()) {
      return {};
    }
    return create_index(
        static_cast<int>(reinterpret_cast<FlatPtr>(index.internal_data())) - 1,
        0, nullptr);
  }
  virtual GUI::Variant data(GUI::ModelIndex const& index,
                            GUI::ModelRole role) const override {
    if (role == GUI::ModelRole::Display) {
      return ByteString::formatted("Item {}", index.row() + 1);
    }
    return {};
  }

 private:
  bool m_tree{false};
};

template <typename T, typename... Args>
static T& put(GUI::Widget& parent, Gfx::IntRect rect, Args&&... args) {
  auto& widget = parent.add<T>(forward<Args>(args)...);
  widget.set_relative_rect(rect);
  return widget;
}

ErrorOr<int> serenity_main(Main::Arguments arguments) {
  auto app = TRY(GUI::Application::create(arguments));
  auto window = GUI::Window::construct();
  window->set_title("Controls");
  window->set_rect(20, 60, 960, 600);
  auto root = window->set_main_widget<GUI::Widget>();
  root->set_fill_with_background_color(true);

  // Buttons
  int y = 10;
  auto button = [&](String text) -> GUI::Button& {
    auto& made = put<GUI::Button>(*root, {10, y, 100, 22}, move(text));
    y += 30;
    return made;
  };
  button("Rest"_string);
  button("Disabled"_string).set_enabled(false);
  auto& on = button("On"_string);
  on.set_checkable(true);
  on.set_checked(true);
  button("Default"_string).set_default(true);
  auto& first = button("Focus"_string);
  button("Flat"_string).set_button_style(Gfx::ButtonStyle::Coolbar);
  auto& flat_on = button("Flat on"_string);
  flat_on.set_button_style(Gfx::ButtonStyle::Coolbar);
  flat_on.set_checkable(true);
  flat_on.set_checked(true);
  auto& on_disabled = button("On, dis."_string);
  on_disabled.set_checkable(true);
  on_disabled.set_checked(true);
  on_disabled.set_enabled(false);

  // Check boxes and radio buttons: off, on, disabled, on and disabled
  for (int i = 0; i < 4; ++i) {
    auto& check =
        put<GUI::CheckBox>(*root, {130, 10 + i * 26, 90, 22}, "Check"_string);
    check.set_checked(i % 2 == 1);
    check.set_enabled(i < 2);
    auto& holder = put<GUI::Widget>(*root, {230, 10 + i * 26, 90, 22});
    auto& radio = put<GUI::RadioButton>(holder, {0, 0, 90, 22}, "Radio"_string);
    radio.set_checked(i % 2 == 1);
    radio.set_enabled(i < 2);
  }

  // Fields
  put<GUI::TextBox>(*root, {130, 120, 90, 22}).set_text("Text"sv);
  auto& disabled_field = put<GUI::TextBox>(*root, {230, 120, 90, 22});
  disabled_field.set_text("Text"sv);
  disabled_field.set_enabled(false);
  put<GUI::SpinBox>(*root, {130, 150, 90, 22}).set_value(42);
  put<GUI::SpinBox>(*root, {230, 150, 90, 22}).set_enabled(false);
  static Vector<ByteString> const words{"One", "Two", "Three"};
  for (int i = 0; i < 3; ++i) {
    auto& combo = put<GUI::ComboBox>(
        *root, {130 + (i % 2) * 100, 180 + (i / 2) * 30, 90, 22});
    combo.set_model(GUI::ItemListModel<ByteString>::create(words));
    combo.set_only_allow_values_from_model(i != 2);
    combo.set_selected_index(1);
    combo.set_enabled(i != 1);
  }

  // Progress bars and sliders
  for (int i = 0; i < 3; ++i) {
    auto& bar = put<GUI::Progressbar>(*root, {340, 10 + i * 30, 180, 22},
                                      Orientation::Horizontal);
    bar.set_value(i == 0 ? 0 : (i == 1 ? 45 : 100));
    if (i == 1) {
      bar.set_format(GUI::Progressbar::Format::NoText);
    }
    auto& slider = put<GUI::Slider>(*root, {340, 100 + i * 28, 180, 22},
                                    Orientation::Horizontal);
    slider.set_range(0, 100);
    slider.set_value(i * 40);
    slider.set_knob_size_mode(GUI::Slider::KnobSizeMode::Fixed);
    slider.set_enabled(i != 2);
  }
  auto& upright =
      put<GUI::Slider>(*root, {540, 10, 22, 160}, Orientation::Vertical);
  upright.set_range(0, 100);
  upright.set_value(40);

  // Scroll bars: with something to scroll, without, disabled
  for (int i = 0; i < 3; ++i) {
    auto& bar = put<GUI::Scrollbar>(*root, {340, 190 + i * 24, 180, 16},
                                    Orientation::Horizontal);
    bar.set_range(0, i == 1 ? 0 : 100);
    bar.set_page_step(40);
    bar.set_value(30);
    bar.set_enabled(i != 2);
  }
  auto& vertical =
      put<GUI::Scrollbar>(*root, {580, 10, 16, 160}, Orientation::Vertical);
  vertical.set_range(0, 100);
  vertical.set_value(30);

  // Pages, a group, links
  auto& tabs = put<GUI::TabWidget>(*root, {610, 10, 330, 90});
  for (auto name : {"First"sv, "Second"sv, "Third"sv}) {
    tabs.add_tab<GUI::Widget>(TRY(String::from_utf8(name)));
  }
  tabs.set_tab_index(1);
  auto& below = put<GUI::TabWidget>(*root, {610, 110, 330, 70});
  below.set_tab_position(Gfx::TabPosition::Bottom);
  for (auto name : {"First"sv, "Second"sv}) {
    below.add_tab<GUI::Widget>(TRY(String::from_utf8(name)));
  }
  put<GUI::GroupBox>(*root, {610, 190, 160, 60}, "Group"sv);
  auto link = TRY(GUI::LinkLabel::try_create("A link"_string));
  root->add_child(link);
  link->set_relative_rect(790, 190, 60, 18);
  auto& gray = put<GUI::Label>(*root, {790, 215, 90, 18}, "Disabled"_string);
  gray.set_enabled(false);

  // A tree and a table, side by side in a splitter
  auto& splitter = put<GUI::HorizontalSplitter>(*root, {10, 270, 700, 260});
  auto& tree = splitter.add<GUI::TreeView>();
  tree.set_fixed_width(200);
  auto rows = make_ref_counted<Rows>(true);
  tree.set_model(rows);
  tree.toggle_index(rows->index(0, 0, {}));
  tree.set_cursor(rows->index(1, 0, rows->index(0, 0, {})),
                  GUI::AbstractView::SelectionUpdate::Set);
  auto& table = splitter.add<GUI::TableView>();
  auto cells = make_ref_counted<Rows>(false);
  table.set_model(cells);
  table.set_cursor(cells->index(2, 0, {}),
                   GUI::AbstractView::SelectionUpdate::Set);

  auto& status = put<GUI::Statusbar>(*root, {0, 540, 960, 20}, 2);
  status.set_text(0, "Status"_string);
  status.set_text(1, "Second"_string);

  auto menu = window->add_menu("&Menu"_string);
  auto nothing = [] { return [](GUI::Action&) {}; };
  menu->add_action(GUI::Action::create("Plain", {Mod_Ctrl, Key_P}, nothing()));
  auto dead = GUI::Action::create("Disabled", nothing());
  dead->set_enabled(false);
  menu->add_action(dead);
  menu->add_separator();
  for (auto checked : {false, true}) {
    auto check = GUI::Action::create_checkable(
        checked ? "Checked" : "Unchecked", nothing());
    check->set_checked(checked);
    menu->add_action(check);
  }
  GUI::ActionGroup group;
  group.set_exclusive(true);
  for (auto checked : {false, true}) {
    auto radio = GUI::Action::create_checkable(
        checked ? "Radio on" : "Radio off", nothing());
    group.add_action(radio);
    radio->set_checked(checked);
    menu->add_action(radio);
  }
  menu->add_submenu("Submenu"_string)
      ->add_action(GUI::Action::create("Inside", nothing()));
  (void)window->add_menu("&Other"_string);

  first.set_tooltip("A tool tip"_string);
  window->show();
  first.set_focus(true, GUI::FocusSource::Keyboard);
  return app->exec();
}

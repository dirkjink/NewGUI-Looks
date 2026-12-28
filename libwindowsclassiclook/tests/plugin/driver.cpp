// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowsclassiclook/windows_classic_look.hpp>

#include <gtest/gtest.h>
#include <libngui/error.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>

namespace {

TEST(WindowsClassicPluginTest, LoadsIntoARegistry) {
  // What is tested: LookRegistry::load_plugin() with the plugin this package
  //   builds.
  // Success criteria: it loads with the id "windows-classic", and the look
  // found
  //   under it has the name and version of create_windows_classic_look()'s.
  // Why it matters: the loader refuses a plugin with another build key or
  //   interface version or without its exported functions; that must show here
  //   and not in the application that is to use the look.
  ngui::look::LookRegistry registry;
  const auto id = registry.load_plugin(LIBWINDOWSCLASSICLOOK_TEST_PLUGIN);
  ASSERT_TRUE(id.has_value()) << id.error().message;
  EXPECT_EQ(*id, windowsclassiclook::windows_classic_look_id);

  const auto found = registry.find(windowsclassiclook::windows_classic_look_id,
                                   ngui::gfx::extension::Caps{});
  ASSERT_TRUE(found.has_value());
  const auto linked = windowsclassiclook::create_windows_classic_look();
  EXPECT_EQ((*found)->info().display_name, linked->info().display_name);
  EXPECT_EQ((*found)->info().version, linked->info().version);
}

}  // namespace

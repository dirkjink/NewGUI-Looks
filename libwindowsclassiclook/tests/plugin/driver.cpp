// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowsclassiclook/windows_classic_look.hpp>

#include <gtest/gtest.h>
#include <liblookcommon/testing/look_checks.hpp>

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
  lookcommon::testing::check_plugin(
      LIBWINDOWSCLASSICLOOK_TEST_PLUGIN,
      windowsclassiclook::windows_classic_look_id,
      *windowsclassiclook::create_windows_classic_look());
}

}  // namespace

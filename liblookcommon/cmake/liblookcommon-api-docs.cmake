# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

# API reference of liblookcommon with Doxygen: the target liblookcommon_api_docs writes
# HTML to <build>/api/html. Input are the public headers, the generated ones
# in the build directory included (version.hpp), and the main page in
# docs/liblookcommon.dox. Every Doxygen warning fails the target, an undocumented
# element of the public API included, so the reference stays complete
# (rule CODE-36). Included by the package's CMakeLists.txt with
# LIBLOOKCOMMON_BUILD_API_DOCS; copy the pattern for every library package.

find_package(Doxygen 1.9.8 REQUIRED)

set(DOXYGEN_PROJECT_NAME "liblookcommon")
set(DOXYGEN_PROJECT_NUMBER "${PROJECT_VERSION}")
set(DOXYGEN_PROJECT_BRIEF "${PROJECT_DESCRIPTION}")
set(DOXYGEN_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/api")
set(DOXYGEN_GENERATE_LATEX NO)
# Include paths as a consumer writes them: <liblookcommon/testing/control_look_fuzzer.hpp>.
set(DOXYGEN_FULL_PATH_NAMES YES)
set(DOXYGEN_STRIP_FROM_PATH "${PROJECT_SOURCE_DIR}" "${PROJECT_BINARY_DIR}")
set(DOXYGEN_STRIP_FROM_INC_PATH ${DOXYGEN_STRIP_FROM_PATH})
set(DOXYGEN_RECURSIVE YES)
set(DOXYGEN_FILE_PATTERNS "*.hpp" "*.dox")
# Not part of the supported API: the internal headers (never installed) and
# the public-facing implementation details (installed, but not supported).
set(DOXYGEN_EXCLUDE "${PROJECT_SOURCE_DIR}/liblookcommon/testing/private")
set(DOXYGEN_EXCLUDE_SYMBOLS "lookcommon::testing::details" "details")
set(DOXYGEN_EXTRACT_ALL NO)
set(DOXYGEN_WARN_IF_UNDOCUMENTED YES)
# A documented function without \param for each parameter, or without
# \return for its value, is incomplete as well (rule CODE-36).
set(DOXYGEN_WARN_NO_PARAMDOC YES)
set(DOXYGEN_WARN_AS_ERROR FAIL_ON_WARNINGS)
set(DOXYGEN_QUIET YES)
# Reproducible output: no generation date in the page footers, and no
# graphs, which would depend on whether Graphviz happens to be installed.
set(DOXYGEN_TIMESTAMP NO)
set(DOXYGEN_HAVE_DOT NO)

# The source directory is searched for *.hpp only: the sources and unit
# tests sit next to the headers (P1204R0). version.hpp is generated.
doxygen_add_docs(liblookcommon_api_docs
    "${PROJECT_SOURCE_DIR}/docs/liblookcommon.dox"
    "${PROJECT_SOURCE_DIR}/liblookcommon"
    "${PROJECT_BINARY_DIR}/liblookcommon/version.hpp"
    COMMENT "Generating the liblookcommon API reference with Doxygen")

#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Print the site path of every page in the nav of mkdocs.yml.

The Docs workflow asserts that each of them is in the built site.

Usage: python3 .github/scripts/nav-pages.py              print the paths
       python3 .github/scripts/nav-pages.py --self-test  run the built-in case
"""

from __future__ import annotations

import re
import sys
from pathlib import Path


def nav_pages(mkdocs_yml: str) -> list[str]:
    """Site paths of the pages in the nav: "VCPKG.md" -> "VCPKG/index.html".

    Reads the nav block line by line (no YAML parser on the runner); a page
    is a value ending in .md, an external link is no page.
    """
    pages, in_nav = [], False
    for line in mkdocs_yml.splitlines():
        if re.match(r"^\S", line):
            in_nav = line.startswith("nav:")
            continue
        match = re.match(r'^\s*-\s+(?:(?:"[^"]*"|[^:"]+):\s+)?([^\s"#]+\.md)\s*(?:#.*)?$', line)
        if in_nav and match:
            page = match.group(1)[:-3]
            pages.append("index.html" if page == "index" else
                         page[:-5] + "index.html" if page.endswith("/index") else
                         page + "/index.html")
    return pages


def self_test() -> int:
    expected = ["index.html", "spec/index.html", "VCPKG/index.html", "a/b/index.html"]
    pages = nav_pages('site_name: x\nnav:\n  - Start: index.md\n  - Spec:\n'
                      '      - Overview: spec/index.md\n      - "v: x": VCPKG.md  # c\n'
                      '      - a/b.md\n  - Ext: https://example.org/\nother:\n  - c.md\n')
    print("nav pages: self-test ok" if pages == expected else f"nav pages: self-test failed: {pages}")
    return 0 if pages == expected else 1


def main(argv: list[str]) -> int:
    if argv == ["--self-test"]:
        return self_test()
    if argv:
        print(__doc__.split("\n\n")[-1], file=sys.stderr)
        return 2
    print("\n".join(nav_pages(Path("mkdocs.yml").read_text(encoding="utf-8"))))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

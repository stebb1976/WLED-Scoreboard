"""Tests for the PlatformIO pre-build script that embeds the web assets."""

import os
import shutil
import subprocess
import sys
import tempfile
import unittest

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EMBED_SCRIPT = os.path.join(REPO_ROOT, "src", "embed_scripts.py")

# (javascript source, generated header, exported symbol)
EMBEDDED_SCRIPTS = [
    ("homepage.js", "homepage_js.h", "homepage_js"),
    ("game_and_shot_clk.js", "game_and_shot_clk_js.h", "game_and_shot_clk_js"),
    ("shot_clk.js", "shot_clk_js.h", "shot_clk_js"),
    ("game_clk.js", "game_clk_js.h", "game_clk_js"),
    ("utils.js", "utils_js.h", "utils_js"),
    ("game_clk_only.js", "game_clk_only_js.h", "game_clk_only_js"),
    ("shot_clk_only.js", "shot_clk_only_js.h", "shot_clk_only_js"),
]


class EmbedScriptsTest(unittest.TestCase):
    def setUp(self):
        self.workdir = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.workdir)
        shutil.copytree(
            os.path.join(REPO_ROOT, "src"), os.path.join(self.workdir, "src")
        )
        os.mkdir(os.path.join(self.workdir, "include"))

    def run_embed(self):
        subprocess.run(
            [sys.executable, EMBED_SCRIPT], cwd=self.workdir, check=True
        )

    def read_header(self, header):
        with open(os.path.join(self.workdir, "include", header)) as f:
            return f.read()

    def read_script(self, script):
        with open(os.path.join(self.workdir, "src", script)) as f:
            return f.read()

    def test_generates_a_header_per_script(self):
        self.run_embed()

        generated = sorted(os.listdir(os.path.join(self.workdir, "include")))
        self.assertEqual(sorted(h for _, h, _ in EMBEDDED_SCRIPTS), generated)

    def test_header_embeds_the_script_verbatim(self):
        self.run_embed()

        for script, header, symbol in EMBEDDED_SCRIPTS:
            with self.subTest(script=script):
                content = self.read_header(header)
                self.assertIn("#pragma once", content)
                self.assertIn(f'const char* {symbol} = R"=====(', content)
                self.assertTrue(content.rstrip().endswith(')=====";'))
                self.assertIn(self.read_script(script), content)

    def test_scripts_do_not_break_the_raw_string_literal(self):
        """`)=====` inside a script would terminate the C++ raw string early."""
        for script, _, _ in EMBEDDED_SCRIPTS:
            with self.subTest(script=script):
                self.assertNotIn(')====="', self.read_script(script))

    def test_regenerating_is_idempotent(self):
        self.run_embed()
        first = {header: self.read_header(header) for _, header, _ in EMBEDDED_SCRIPTS}

        self.run_embed()

        for _, header, _ in EMBEDDED_SCRIPTS:
            with self.subTest(header=header):
                self.assertEqual(first[header], self.read_header(header))

    def test_picks_up_script_changes(self):
        self.run_embed()
        path = os.path.join(self.workdir, "src", "utils.js")
        with open(path, "a") as f:
            f.write("\nfunction added() { return 1; }\n")

        self.run_embed()

        self.assertIn("function added() { return 1; }", self.read_header("utils_js.h"))


if __name__ == "__main__":
    unittest.main()

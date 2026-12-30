# SPDX-FileCopyrightText: Copyright 2026 KARVEX contributors
# SPDX-License-Identifier: GPL-3.0-or-later

import os
import tempfile
import unittest

import frametimes


class FrametimeTests(unittest.TestCase):
    def write(self, text):
        handle = tempfile.NamedTemporaryFile("w", suffix=".csv", delete=False)
        handle.write(text)
        handle.close()
        self.addCleanup(os.remove, handle.name)
        return handle.name

    def test_summary(self):
        result = frametimes.summarize([10.0] * 99 + [50.0], 60)
        self.assertEqual(result["median_ms"], 10.0)
        self.assertEqual(result["over_budget"], 1)
        self.assertAlmostEqual(result["low1_fps"], 20.0)

    def test_formats(self):
        self.assertEqual(frametimes.load(self.write("16.5\n17\n")), [16.5, 17.0])
        presentmon = "Application,MsBetweenPresents\neden.exe,16.6\neden.exe,NA\n"
        self.assertEqual(frametimes.load(self.write(presentmon)), [16.6])

    def test_invalid(self):
        with self.assertRaises(ValueError):
            frametimes.load(self.write("abc\n-1\n"))

    def test_aggregate(self):
        runs = [frametimes.summarize([v], 30) for v in (30.0, 40.0, 50.0)]
        self.assertEqual(frametimes.aggregate(runs)["median_ms"], (40.0, 30.0, 50.0))


if __name__ == "__main__":
    unittest.main()

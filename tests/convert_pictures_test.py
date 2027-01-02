#!/usr/bin/env python3
"""A picture of Skyrim that cannot be read (a damaged archive, a mod's file) is left out and said, and does not stop the conversion."""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "scripts"))
import convert_all as c  # noqa: E402


class Fake(c.Converter):
    """a converter whose osk-tex cannot read the first `bad` of 60 pictures"""

    def __init__(self, out, bad, rc=None, writes=True):
        super().__init__({"data": "", "out": out, "bin": "", "lists": "", "view": "", "ffmpeg": "", "lang": "English", "extra_voices": True,
                          "threads": 0, "gate": c.Gate(4, 4000)})
        self.bad, self.rc, self.writes, self.ran = bad, rc, writes, []

    def call(self, args, stdout=None):
        self.ran.append(args)
        if self.writes:
            with open(args[args.index("--out") + 1], "w") as f:
                f.write("pak")
            self.write_lines(args[args.index("--report") + 1] + ".txt", ["missing (1):", "  textures/gone.dds", f"failed ({self.bad}):"] +
                             [f"  textures/t{i}.dds: /x/Skyrim - Textures0.bsa:textures/t{i}.dds: lz4: not a frame" for i in range(self.bad)])
        return (1 if self.bad else 0) if self.rc is None else self.rc


class Pictures(unittest.TestCase):
    def setUp(self):
        t = tempfile.TemporaryDirectory()
        self.addCleanup(t.cleanup)
        self.out = t.name
        os.makedirs(self.out + "/logs")

    def convert(self, *report, **how):
        conv = Fake(self.out, **how)
        with open(self.out + "/logs/actors.log", "w", encoding="utf-8") as conv.log:
            conv.pictures("--outdir", self.out, "--list", "l.txt", "--out", self.out + "/a.osk.tmp", *report)
        return conv

    def log(self):
        with open(self.out + "/logs/actors.log", encoding="utf-8") as f:
            return f.read()

    def test_all_read(self):
        self.convert(bad=0)
        self.assertEqual(c.left_out(self.out), [])

    def test_some_not(self):
        for bad in (1, c.LEFT_OUT_MOST):
            self.convert(bad=bad)
            self.assertEqual(len(c.left_out(self.out)), bad)
        self.assertIn("textures/t0.dds: /x/Skyrim - Textures0.bsa:textures/t0.dds: lz4: not a frame", c.left_out(self.out))
        self.assertNotIn("gone", self.log())  # (what Skyrim does not have is nothing new)
        self.convert(bad=0)  # put right, and converted again
        self.assertEqual(c.left_out(self.out), [])

    def test_too_many(self):
        with self.assertRaises(c.StageFail):
            self.convert(bad=c.LEFT_OUT_MOST + 1)
        self.assertIn("let Steam verify", self.log())

    def test_the_program_fails(self):
        for how in ({"rc": 1, "writes": False}, {"rc": 1}, {"rc": 127}, {"rc": -11}):
            with self.assertRaises(c.StageFail):
                self.convert(bad=0, **how)
        # ... also when an earlier run left its files there
        self.convert(bad=1)
        with self.assertRaises(c.StageFail):
            self.convert(bad=1, rc=1, writes=False)

    def test_report(self):
        """each run has a report of its own: several work in one folder at the same time"""
        args = self.convert(bad=0).ran[0]
        self.assertEqual(args[args.index("--report") + 1], self.out + "/a.osk.tmp_report")
        args = self.convert("--report", self.out + "/mine", bad=1).ran[0]
        self.assertEqual(args[args.index("--report") + 1], self.out + "/mine")
        self.assertEqual(args.count("--report"), 1)


if __name__ == "__main__":
    unittest.main()

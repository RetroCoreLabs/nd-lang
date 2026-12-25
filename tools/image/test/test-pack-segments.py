"""Tests for tools/image/pack-segments.py (run: python3 tools/image/test/test-pack-segments.py): which pack segments are written to the root."""
import importlib.util, os, unittest

spec = importlib.util.spec_from_file_location("ps", os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "pack-segments.py"))
ps = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ps)

class Chosen(unittest.TestCase):
    rows = [(0o3, "S3CP"), (0o130, "-"), (0o131, "-"), (0o20, "S3SDT5")]

    def test_named_always_written(self):
        self.assertEqual([n for n, _ in ps.chosen(self.rows, set())], [0o3, 0o20])

    def test_unnamed_written_when_a_reentrant_entry_uses_it(self):
        # BACKUP-SYSTEM-I on segment 130B of the FORTRAN500 pack has no name in the segment table
        got = ps.chosen(self.rows, {0o130})
        self.assertEqual(got, [(0o3, "S3CP"), (0o130, ""), (0o20, "S3SDT5")])

    def test_unnamed_not_used_left_out(self):
        self.assertNotIn(0o131, [n for n, _ in ps.chosen(self.rows, {0o130})])

class ExportName(unittest.TestCase):
    # ndtool --export-segment 3B wrote S3CP.seg, --export-segment 130B wrote SEG130.seg (FORTRAN500 pack, 2026-12-25)
    def test_named(self):
        self.assertEqual(ps.export_file_name(0o3, "S3CP"), "S3CP.seg")

    def test_unnamed(self):
        self.assertEqual(ps.export_file_name(0o130, ""), "SEG130.seg")

if __name__ == "__main__":
    unittest.main()

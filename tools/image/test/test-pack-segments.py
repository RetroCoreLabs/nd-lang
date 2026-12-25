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

class ReentrantTwice(unittest.TestCase):
    # main() reads the reentrant table twice (once for the segments it needs, once for SEGMENTS.JSON); the
    # standard-domain names must not be listed twice (ND-500 lane, 2026-12-25: 8 entries for 4 domains)
    def test_domains_once(self):
        import struct, tempfile
        d = tempfile.mkdtemp()
        try:
            words = [0] * (ps.TABLE + 8)
            words[ps.TABLE:ps.TABLE + 5] = [ps.S3CP_BASE + 0o100, 0o177777, 0, 0, 0o177777]
            words[0o100] = (ord("A") << 8) | ord("B")
            words[0o101] = ord("'") << 8
            open(os.path.join(d, "3.SEG"), "wb").write(struct.pack(">%dH" % len(words), *words))
            ps.reentrant(d)
            ps.reentrant(d)
            self.assertEqual(ps.DOMAINS, ["AB"])
        finally:
            import shutil
            shutil.rmtree(d)

if __name__ == "__main__":
    unittest.main()

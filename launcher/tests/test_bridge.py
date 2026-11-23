"""Asset safety tests. No copyrighted game files are needed."""
import sys
import tempfile
from pathlib import Path
import unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import oracle_bridge as b
import update_service as updates

class LauncherContracts(unittest.TestCase):
    def test_png_only(self):
        self.assertTrue(b.safe_png("fldchr30_0.png"))
        for name in ("boot_data.dat","../evil.png","other/evil.png","evil\\file.png"):
            self.assertFalse(b.safe_png(name))

    def test_incremental_archive_and_discovery(self):
        with tempfile.TemporaryDirectory() as temp:
            root=Path(temp)
            p=root/"Chapter3.sp"
            p.write_bytes(b"one")
            dest=b.archive(p,root)
            self.assertEqual(b.label(dest),"Chapter 3")
            self.assertFalse(p.exists())
            p.write_bytes(b"two")
            second=b.archive(p,root)
            self.assertNotEqual(dest,second)
            self.assertEqual(second.read_bytes(),b"two")
            _,scratchpads=b.find_inputs(root)
            self.assertEqual(len(scratchpads),2)

    def test_release_tag_filter(self):
        self.assertEqual(updates.version("v0.1.257"),(0,1,257))
        self.assertEqual(updates.version("v0.1.257-rc1"),())

if __name__=="__main__":
    unittest.main()

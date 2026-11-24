"""Asset safety tests. No copyrighted game files are needed."""
import sys
import tempfile
from pathlib import Path
import unittest
import zipfile
from dataclasses import dataclass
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
            self.assertEqual(b.label(dest),"Chapter3")
            self.assertFalse(p.exists())
            p.write_bytes(b"two")
            second=b.archive(p,root)
            self.assertNotEqual(dest,second)
            self.assertEqual(second.read_bytes(),b"two")
            _,scratchpads=b.find_inputs(root)
            self.assertEqual(len(scratchpads),2)

    def test_catalog_slot_aliases(self):
        slots={"Chapter1","Chapter3","Chapter4","Chapter5","ChapterGladiatorHall"}
        for name in ("Chapter 3.sp","chapter_3.SP","Chapter3-123456abcdef.sp"):
            self.assertEqual(b.label(name,slots),"Chapter3")
        self.assertEqual(b.label("Chapter Gladiator Hall.sp",slots),"ChapterGladiatorHall")
        with tempfile.TemporaryDirectory() as temp:
            root=Path(temp)
            (root/"raw_data").mkdir()
            old=root/"raw_data"/"Chapter3.sp"
            fresh=root/"Chapter 3.sp"
            old.write_bytes(b"old")
            fresh.write_bytes(b"new")
            self.assertEqual(b.resolve_slots(root,[old,fresh],slots),{"Chapter3":fresh})

    def test_jar_discovery_validation_and_archival(self):
        with tempfile.TemporaryDirectory() as temp:
            root=Path(temp)
            bad=root/"unrelated.jar"
            good=root/"Final_Fantasy_Legends.jar"
            with zipfile.ZipFile(bad,"w") as z: z.writestr("other.txt","bad")
            with zipfile.ZipFile(good,"w") as z:
                z.writestr("icon_all.bmp",b"one")
                z.writestr("btl_system.bmp",b"two")
            def reader(path):
                with zipfile.ZipFile(path) as z: return {name:z.read(name) for name in z.namelist()}
            selected,files,rejected=b.select_jar(root,reader)
            self.assertEqual(selected,good)
            self.assertEqual(set(files),{"icon_all.bmp","btl_system.bmp"})
            self.assertEqual(len(rejected),1)
            archived=b.archive(good,root)
            self.assertIn(archived,b.find_jars(root))
            self.assertTrue(bad.exists())

    def test_optional_and_missing_sources(self):
        @dataclass
        class Recipe:
            id:str
            kind:str
            source:dict
            target:dict
            enabled:bool=True
            def label(self): return self.kind
        items=[Recipe("mon","monster",{"slot":"Chapter3"},{},False),
               Recipe("chr","character",{"slot":"Chapter4"},{}),
               Recipe("ui","battle_ui",{"slot":"Chapter3"},{}),
               Recipe("add","monster",{"slot":"Chapter3"},{"mode":"add"})]
        chosen,skipped=b.choose_recipes(items,{"mon"},{"Chapter3":{}}, "Android leftovers",{})
        self.assertEqual([i.id for i in chosen],["mon"])
        self.assertTrue(chosen[0].enabled)
        self.assertFalse(items[0].enabled)
        self.assertEqual(len(skipped),3)

    def test_release_tag_filter(self):
        self.assertEqual(updates.version("v0.1.257"),(0,1,257))
        self.assertEqual(updates.version("v0.1.257-rc1"),())

if __name__=="__main__":
    unittest.main()

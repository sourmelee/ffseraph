from io import BytesIO
import json
import struct
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import asset_import as assets
from asset_converter import archive_imported_sources, discover
from ffseraph_launcher import (DEVICE_PACKAGE, check_save_data, export_device_package, game_root, import_files,
                               launch_profile, launcher_options, review_drafts, save_launcher_options,
                               select_game_data, start_game)
from profile_store import artwork_path, changed_artwork


def png(color, size=(3, 3)):
    with BytesIO() as out:
        Image.new("RGBA", size, color).save(out, format="PNG")
        return out.getvalue()


class ImportTests(unittest.TestCase):
    def test_obb_music_metadata_is_written_beside_the_game_data(self):
        ogg = bytearray(b"OggS" + bytes(23))
        struct.pack_into("<I", ogg, 14, 123)
        struct.pack_into("<I", ogg, 22, 456)
        wrapped = b"mtxs" + struct.pack("<III", 0, 32, 120) + ogg
        row = assets.music_loop_row("sndc0_1.ogg", wrapped)
        self.assertEqual(row, ("sndc0_1.ogg", 27, 123, 456, 32, 120))
        self.assertIsNone(assets.music_loop_row("snd2_1.ogg", wrapped))
        root = self.root / "obb_data"
        root.mkdir()
        track = root / "sndc0_1.ogg"
        track.write_bytes(ogg)
        assets.write_music_loops(root, [row])
        self.assertEqual(track.read_bytes(), ogg)
        self.assertEqual((root.parent / assets.MUSIC_LOOPS).read_text().splitlines(),
                         ["FFSERAPH_MUSIC_LOOPS 1", "sndc0_1.ogg 27 123 456 32 120"])

    def test_review_choices_are_optional_and_preserve_catalog_promotions(self):
        def recipe(key, kind="picture", enabled=False):
            return {"id": key, "kind": kind, "enabled": enabled, "source": {"slot": "Chapter3"},
                    "target": {"stem": "efcimg2_0_1", "mode": "replace"}}

        catalog = self.oracle / "data" / "approved_ports.json"
        catalog.write_text(json.dumps({"items": [recipe("promoted", enabled=True)]}), encoding="utf-8")
        drafts = [recipe("proposal"), recipe("promoted"), recipe("record", kind="effect"),
                  recipe("accidentally-enabled", enabled=True)]
        assets.review_catalog(catalog).write_text(json.dumps({"format": "fforacle-ports", "version": 1,
                                                              "items": drafts}), encoding="utf-8")
        self.assertEqual(assets.catalog_choices(self.oracle),
                         (["Chapter3"], [("proposal", "review draft, picture")]))
        from dataclasses import make_dataclass
        item_type = make_dataclass("Item", ["id", "kind", "enabled", "source", "target", "options"])
        promoted = item_type("promoted", "picture", True, {"slot": "Chapter3"}, {}, {})
        selected, skipped = assets.select_recipes([promoted], ["promoted"], {"Chapter3": {}}, "leftovers",
                                                  catalog.parent, {})
        self.assertEqual(selected, [promoted])
        self.assertEqual(skipped, {})

    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="launcher-contract-")
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.oracle = self.root / "oracle"
        (self.oracle / "data").mkdir(parents=True)
        (self.oracle / "data" / "approved_ports.json").write_text('{"items":[]}', encoding="utf-8")
        (self.oracle / "ffd").mkdir()
        (self.oracle / "ffd" / "__init__.py").touch()
        self.obb = self.root / "my Android.obb"
        self.obb.write_bytes(b"original fixture")
        self.chapter = self.root / "chapter selection.sp"
        self.chapter.write_bytes(b"first")
        self.store = self.root / "workspace"

    @staticmethod
    def extract(_obb, root):
        root.mkdir()
        for name in assets.REQUIRED:
            (root / name).write_bytes(b"game data")
        (root / "mon1_0.png").write_bytes(png("red"))
        return len(assets.REQUIRED) + 1

    @staticmethod
    def convert(_oracle, inputs, root, overlay, _log):
        converted = SimpleNamespace(stem="mon1_0", item_id="fixture")
        data = png("blue" if Path(inputs["chapters"]["Chapter3"]["path"]).read_bytes() == b"first" else "green")
        result = SimpleNamespace(converted=[converted], ui=None, weapons=None,
                                 proper={"mon1_0.png": data, "boot_data.dat": b"changed game data"})
        good, excluded, errors = assets.stage_overlay(result, root, overlay)
        return {"assets": good, "excluded": excluded, "errors": errors, "warnings": [],
                "selected": ["fixture"], "skipped": {}}

    @patch.object(assets, "extract_obb", extract)
    @patch.object(assets, "convert", convert)
    def test_clean_repeat_and_changed_chapter(self):
        def run():
            return assets.import_profile(self.store, self.oracle, self.obb, {"Chapter3": self.chapter},
                                         None, log=lambda _: None)

        initial = run()
        android = game_root(self.store, "android")
        hybrid = artwork_path(self.store, initial)
        self.assertEqual(game_root(self.store, "hybrid"), android)
        self.assertEqual(assets.sha256(self.obb), initial["inputs"]["obb"]["sha256"])
        self.assertEqual(assets.android_signature(android), initial["android_sha256"])
        self.assertEqual((android / "mon1_0.png").read_bytes(), png("red"))
        self.assertEqual((hybrid / "mon1_0.png").read_bytes(), png("blue"))
        self.assertFalse((hybrid / "boot_data.dat").exists())
        self.assertIn("boot_data.dat", initial["excluded"])
        self.assertEqual(initial, run())
        self.chapter.write_bytes(b"revised")
        revised = run()
        self.assertEqual(initial["android"], revised["android"])
        self.assertNotEqual(initial["overlay"], revised["overlay"])
        revised_art = artwork_path(self.store, revised)
        self.assertEqual((revised_art / "mon1_0.png").read_bytes(), png("green"))
        self.assertEqual((hybrid / "mon1_0.png").read_bytes(), png("blue"))
        (revised_art / "mon1_0.png").write_bytes(b"broken")
        self.assertEqual(changed_artwork(revised_art, revised["assets"]), "mon1_0.png")
        repaired = run()
        self.assertNotEqual(repaired["overlay"], revised["overlay"])
        self.assertEqual((artwork_path(self.store, repaired) / "mon1_0.png").read_bytes(), png("green"))
        existing = self.root / "existing"
        self.extract(self.obb,existing)
        select_game_data(self.store,str(existing))
        self.assertEqual(game_root(self.store,"android"),existing)
        self.assertEqual(game_root(self.store,"hybrid"),existing)
        select_game_data(self.store,"imported")
        self.assertEqual(game_root(self.store,"android"),android)

    @patch.object(assets, "extract_obb", extract)
    @patch.object(assets, "convert", convert)
    def test_launch_binds_old_overlay_to_the_verified_base(self):
        profile = assets.import_profile(self.store, self.oracle, self.obb, {"Chapter3": self.chapter},
                                        None, log=lambda _: None)
        overlay = artwork_path(self.store, profile)
        profile["hybrid"] = str((overlay.parent / "hybrid").relative_to(self.store))
        del profile["overlay"]
        assets.write_profile(self.store / "active.json", profile)
        existing = self.root / "existing"
        self.extract(self.obb, existing)
        select_game_data(self.store, str(existing))
        self.assertEqual(launch_profile(self.store, "hybrid", self.root)[1], overlay)

        (existing / "mon1_0.png").write_bytes(png("purple"))
        executable = self.root / "FFSeraphGame.exe"
        executable.touch()
        with patch("ffseraph_launcher.subprocess.Popen") as launch:
            with self.assertRaisesRegex(ValueError, "different game data"):
                start_game(self.store, "hybrid", executable, self.root)
            launch.assert_not_called()
            start_game(self.store, "android", executable, self.root)
            argv = launch.call_args.args[0]
            self.assertTrue(Path(argv[1]).samefile(existing))
            self.assertNotIn("--artwork-overlay", argv)
            select_game_data(self.store, "imported")
            start_game(self.store, "hybrid", executable, self.root)
            self.assertIn("--artwork-overlay", launch.call_args.args[0])

    @patch.object(assets, "extract_obb", extract)
    @patch.object(assets, "convert", convert)
    def test_launch_reuses_verification_until_files_change(self):
        profile = assets.import_profile(self.store, self.oracle, self.obb, {"Chapter3": self.chapter},
                                        None, log=lambda _: None)
        overlay = artwork_path(self.store, profile)
        self.assertEqual(launch_profile(self.store, "hybrid", self.root)[1], overlay)
        with patch("profile_store.android_signature", side_effect=AssertionError("Asset files were hashed again")):
            self.assertEqual(launch_profile(self.store, "hybrid", self.root)[1], overlay)
            with self.assertRaisesRegex(AssertionError, "hashed again"):
                launch_profile(self.store, "hybrid", self.root, force=True)
        (overlay / "mon1_0.png").write_bytes(png("blue", (4, 3)))
        self.assertIn("Artwork changed", launch_profile(self.store, "hybrid", self.root)[2])

    @patch.object(assets, "extract_obb", extract)
    @patch.object(assets, "convert", convert)
    def test_archive_moves_only_verified_launch_folder_sources(self):
        install = self.root / "portable"
        install.mkdir()
        local = install / "main.obb"
        local.write_bytes(self.obb.read_bytes())
        profile = assets.import_profile(self.store, self.oracle, local, {"Chapter3": self.chapter},
                                        None, log=lambda _: None)
        self.assertEqual(archive_imported_sources(install, self.store, profile), (["main.obb"], []))
        moved = install / "assets" / "main.obb"
        self.assertEqual(moved.read_bytes(), self.obb.read_bytes())
        self.assertFalse(local.exists())
        self.assertTrue(self.chapter.is_file())
        self.assertTrue(Path(discover([install, install / "assets"], ["Chapter3"], profile)["obb"]).samefile(moved))

    @patch.object(assets, "extract_obb", extract)
    @patch.object(assets, "convert", convert)
    def test_portable_defaults_to_local_data_with_existing_saves(self):
        profile = assets.import_profile(self.store, self.oracle, self.obb, {}, None, log=lambda _: None)
        checkout = self.root / "FFSeraph"
        install = checkout / "build" / "portable-launcher"
        saves = install / "saves"
        saves.mkdir(parents=True)
        (checkout / "build-launcher.ps1").touch()
        legacy = self.root / "Android" / "proper_obb"
        legacy.parent.mkdir()
        self.extract(self.obb, legacy)
        (legacy / "system_message.msd").write_bytes(b"legacy text")
        primary = self.store / profile["android"]
        executable = install / "FFSeraphGame.exe"
        executable.touch()
        (saves / "save-22.ffsave").touch()
        with patch("ffseraph_launcher.subprocess.run") as probe:
            checked = launch_profile(self.store, "android", install)
            self.assertEqual(checked[0], primary)
            select_game_data(self.store, str(legacy))
            self.assertEqual(game_root(self.store, "android", install), legacy)
            with patch("ffseraph_launcher.subprocess.Popen") as launch:
                start_game(self.store, "android", executable, install, prepared=checked)
                self.assertEqual(Path(launch.call_args.args[0][1]), primary)
            select_game_data(self.store, "auto")
            self.assertEqual(game_root(self.store, "android", install), primary)
            probe.assert_not_called()

    def test_launcher_options_and_review_drafts(self):
        self.assertEqual(launcher_options(self.store), {"start_mobile": False, "review_drafts": False, "export_mobile": True, "phone_style": True})
        chosen = {"start_mobile": True, "review_drafts": True, "export_mobile": False, "phone_style": False}
        save_launcher_options(self.store, chosen)
        self.assertEqual(launcher_options(self.store), chosen)
        offered = [["dec02-mon13", "review draft, monster"], ["hud", "battle_ui"], ["fx7", "review draft, picture"]]
        self.assertEqual(review_drafts(offered), ["dec02-mon13", "fx7"])
        with patch("ffseraph_launcher.convert_command") as convert:
            convert.side_effect = lambda install, workspace, action, folder=None, recipes=None, style=None: (
                {"optional": offered} if action == "scan" else {"recipes": recipes, "style": style})
            self.assertEqual(import_files(self.root, self.store, None, drafts=True), {"recipes": ["dec02-mon13", "fx7"], "style": True})
            self.assertEqual(import_files(self.root, self.store, None, drafts=False, style=False), {"recipes": [], "style": False})

    def test_missing_textures_in_the_phones_style(self):
        import sys
        from types import ModuleType
        from PIL import Image

        base, overlay = self.root / "style-base", self.root / "style-overlay"
        base.mkdir()
        overlay.mkdir()
        for name in ("mon1_0", "mon1_1", "mon2_0", "bottom"):
            Image.new("RGBA", (4, 4), (1, 2, 3, 255)).save(base / f"{name}.png")
        (base / "mon2_0.dat").write_bytes(b"x")
        Image.new("RGBA", (4, 4), (9, 9, 9, 255)).save(overlay / "mon1_0.png")
        seen = {}

        def fill(names, android, phone, log):
            seen["names"], seen["phone"] = sorted(names), {key: value().getpixel((0, 0)) for key, value in phone.items()}
            return {"mon1_1": (android("mon1_1"), "reduced")}

        ports, style = ModuleType("ffd.ports"), ModuleType("ffd.ports.phone_style")
        style.fill, style.RECIPES, ports.phone_style = fill, {"reduced": "phone-style-reduced"}, style
        with patch.dict(sys.modules, {"ffd": ModuleType("ffd"), "ffd.ports": ports, "ffd.ports.phone_style": style}):
            rows = assets.style_rest([{"file": "mon1_0.png"}], base, overlay, lambda _: None)
        self.assertEqual(seen, {"names": ["mon1_0", "mon1_1"], "phone": {"mon1_0": (9, 9, 9, 255)}})
        self.assertEqual([(row["file"], row["recipe"], row["size"]) for row in rows], [("mon1_1.png", "phone-style-reduced", [4, 4])])
        self.assertEqual(assets.sha256(overlay / "mon1_1.png"), rows[0]["sha256"])

    @patch("ffseraph_launcher.subprocess.run")
    def test_save_check_uses_game_compatibility(self, run):
        game = self.root / "FFSeraphGame.exe"
        root = self.root / "obb_data"
        save = self.root / "save-22.ffsave"
        result = {"fingerprint": "14c8a8c6dd5661df", "expected": "6dc8a8b544445e17",
                  "matches": True, "exact": False, "suspended": True}
        run.return_value = SimpleNamespace(returncode=0, stdout=json.dumps(result))
        self.assertEqual(check_save_data(game, root, save), result)
        self.assertEqual(run.call_args.args[0], [str(game), "--check-native-save-data", str(root), str(save)])

    @patch("ffseraph_launcher.subprocess.run")
    def test_device_export_uses_game_package_and_adds_instructions(self, run):
        game = self.root / "FFSeraphGame.exe"
        root = self.root / "obb_data"
        destination = self.root / "usb"
        package = destination / DEVICE_PACKAGE

        def exported(command, **_):
            Path(command[3]).mkdir(parents=True)
            return SimpleNamespace(returncode=0, stdout=json.dumps({"files": 3, "bytes": 2048, "replay": "6dc8a8b544445e17",
                                                                    "content": "f554322a83a2c42e", "musicLoops": True}))
        run.side_effect = exported
        report = export_device_package(game, root, destination)
        self.assertEqual(run.call_args.args[0], [str(game), "--export-game-data", str(root), str(package)])
        self.assertEqual(report["package"], str(package))
        self.assertIn("ffseraph-data.txt", (package / "README-DEVICE.txt").read_text(encoding="utf-8"))
        with self.assertRaisesRegex(ValueError, "not empty"):
            export_device_package(game, root, destination)
        mobile = self.root / "overlay"
        export_device_package(game, root, self.root / "sd", mobile)
        self.assertEqual(run.call_args.args[0][-1], str(mobile))
        self.assertIn("Options > Graphics", (self.root / "sd" / DEVICE_PACKAGE / "README-DEVICE.txt").read_text(encoding="utf-8"))
        run.side_effect = None
        run.return_value = SimpleNamespace(returncode=1, stdout="", stderr="Game data folder not found")
        with self.assertRaisesRegex(ValueError, "not found"):
            export_device_package(game, root, self.root / "other")

    @patch.object(assets, "extract_obb", extract)
    def test_obb_only_import_uses_enabled_exact_embedded_recipes(self):
        catalog = self.oracle / "data" / "approved_ports.json"
        catalog.write_text(json.dumps({"items": [{"id": "texture", "enabled": True,
                           "source": {"slot": "Android leftovers"}, "options": {"verify_pixels": True}}]}),
                           encoding="utf-8")
        report = {"assets": [], "errors": [], "warnings": [], "selected": ["texture"], "excluded": {}, "skipped": {}}
        with patch.object(assets, "convert", return_value=report) as converter:
            profile = assets.import_profile(self.store, self.oracle, self.obb, {}, None, log=lambda _: None)
        converter.assert_called_once()
        self.assertEqual(profile["selected"], ["texture"])

    @patch.object(assets, "extract_obb", extract)
    def test_failed_reimport_leaves_current_profile(self):
        initial = assets.import_profile(self.store, self.oracle, self.obb, {}, None, log=lambda _: None)
        failure = {"assets": [], "errors": ["fixture error"], "warnings": [], "selected": [],
                   "excluded": {}, "skipped": {}}
        with patch.object(assets, "convert", return_value=failure):
            with self.assertRaisesRegex(ValueError, "conversion errors"):
                assets.import_profile(self.store, self.oracle, self.obb, {"Chapter3": self.chapter}, None,
                                      log=lambda _: None)
        self.assertEqual(initial, assets.read_profile(self.store))
        details = json.loads((self.store / "last-import.json").read_text(encoding="utf-8"))
        self.assertEqual(details["errors"], ["fixture error"])
        self.assertEqual(self.chapter.read_bytes(), b"first")

    def test_overlay_checks_decoding_and_canvas(self):
        root = self.root / "android"
        self.extract(self.obb, root)
        converted = SimpleNamespace(stem="mon1_0", item_id="validation")
        result = SimpleNamespace(converted=[converted], weapons=None, ui=None,
                                 proper={"mon1_0.png": png("blue", (4, 3))})
        accepted, excluded, errors = assets.stage_overlay(result, root, self.root / "wrong-size")
        self.assertEqual(accepted, [])
        self.assertIn("canvas", excluded["mon1_0.png"])
        self.assertEqual(errors, [])
        result.proper["mon1_0.png"] = assets.PNG + b"invalid pixels"
        accepted, excluded, errors = assets.stage_overlay(result, root, self.root / "invalid-png")
        self.assertEqual(accepted, [])
        self.assertEqual(excluded, {})
        self.assertEqual(len(errors), 1)

    def test_discover_normalized_sources_and_ignored_files(self):
        (self.root / "Chapter 3.SP").write_bytes(b"three")
        (self.root / "Final_Fantasy_Legends.jar").write_bytes(b"irrelevant")
        result = discover([self.root], ["Chapter3"])
        self.assertEqual(Path(result["obb"]), self.obb)
        self.assertEqual(list(result["chapters"]), ["Chapter3"])
        self.assertEqual(result["ignored_scratchpads"], [self.chapter.name])

    def test_discovery_prefers_chosen_folder_and_reports_distinct_duplicates(self):
        secondary = self.root / "chosen"
        secondary.mkdir()
        target = secondary / "Chapter_3.sp"
        target.write_bytes(b"selected")
        (self.root / "Chapter 3.sp").write_bytes(b"one")
        (self.root / "Chapter3.sp").write_bytes(b"two")
        with self.assertRaisesRegex(ValueError, "different files for Chapter3"):
            discover([self.root], ["Chapter3"])
        result = discover([secondary, self.root], ["Chapter3"])
        self.assertEqual(Path(result["chapters"]["Chapter3"]), target)
        with self.assertRaises(ValueError):
            assets.profile_path(self.store, "../other")

    @patch.object(assets, "extract_obb", extract)
    def test_source_changes_during_conversion(self):
        def modified(*args):
            report = self.convert(*args)
            self.chapter.write_bytes(b"another source")
            return report

        with patch.object(assets, "convert", side_effect=modified):
            with self.assertRaisesRegex(ValueError, "Source changed during import"):
                assets.import_profile(self.store, self.oracle, self.obb, {"Chapter3": self.chapter},
                                      None, log=lambda _: None)
        self.assertIsNone(assets.read_profile(self.store))

    def test_tileset_dependencies_include_nested_layouts_and_recipes(self):
        data = self.oracle / "data"
        (data / "layout.json").write_text(json.dumps({"sources": {
            "primary": {"slot": "Chapter3"},
            "nested": {"tileset_layout": "donor.json", "seed_recipe": "material"}
        }}), encoding="utf-8")
        (data / "donor.json").write_text(json.dumps({"sources": {
            "secondary": {"slot": "Chapter4"},
            "piece": {"tileset_recipe": "detail"}
        }}), encoding="utf-8")
        recipes = {"material": {"sources": [["Chapter1", 21, 0]]},
                   "detail": {"sources": [["Chapter5", 4, 0]]}}
        self.assertEqual(assets.tile_chapters({"tileset_layout": "layout.json"}, data, recipes),
                         {"Chapter1", "Chapter3", "Chapter4", "Chapter5"})


if __name__ == "__main__":
    unittest.main()

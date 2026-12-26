"""The library of games: made from synthetic files, nothing here comes from a game."""
from datetime import datetime, timedelta, timezone
import hashlib
import json
import os
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import ffseraph_launcher as launcher
from game_library import CARD, GameFile, Library, data_stamp
from png_pixels import png_file, png_pixels
from profile_store import MUSIC_LOOPS, REQUIRED, write_json

MAPS, TEXT = bytes(range(200)), b"The original text of the game."
PICTURE = b"\x89PNG\r\n\x1a\n and so on"


def facts(data):
    return {"size": len(data), "sha256": hashlib.sha256(data).hexdigest()}


def copy(source, offset, length):
    return struct.pack("<BHII", 1, source, offset, length)


def new(data):
    return struct.pack("<BI", 2, len(data)) + data


class LibraryTests(unittest.TestCase):
    def test_refused_update_cannot_be_promoted_by_a_repair(self):
        game = self.library.add(self.file(version="1"), [self.base])
        game.saves.mkdir()
        save = game.saves / "slot"
        save.write_bytes(b"save")
        installed = game.folder / "game.ffgame"
        archive, card = installed.read_bytes(), (game.folder / CARD).read_bytes()
        update = self.file("update.ffgame", version="2", raw=new(b"updated"), changed=b"updated")
        with patch("game_library.clear_data", return_value=False):
            with self.assertRaisesRegex(ValueError, "running"):
                self.library.add(update, [self.base])
        self.assertFalse((game.folder / "game.new").exists())
        # Also cover a stale file left by the old launcher.
        (game.folder / "game.new").write_bytes(update.read_bytes())
        for _ in range(2):
            (game.data / "maps.dat").unlink()
            game = self.library.prepare(game, [self.base])
            self.assertEqual(installed.read_bytes(), archive)
            self.assertEqual((game.folder / CARD).read_bytes(), card)
            self.assertEqual(game.version, "1")
            self.assertEqual((game.data / "maps.dat").read_bytes(), b"NEW" + MAPS[50:150] + b"original")
            self.assertEqual(save.read_bytes(), b"save")

    def test_partial_archive_copy_is_discarded(self):
        game = self.library.add(self.file(version="1"), [self.base])
        def partial(source, dest):
            Path(dest).write_bytes(b"partial")
            raise OSError("out of space")
        with patch("game_library.shutil.copyfile", side_effect=partial):
            with self.assertRaises(OSError):
                self.library.add(self.file("other.ffgame", version="2"), [self.base])
        self.assertEqual(GameFile(game.folder / "game.ffgame").version, "1")
        self.assertFalse((game.folder / "game.new").exists())
        self.assertFalse(list(game.folder.glob(".update-*")))

    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.base = self.root / "import" / "obb_data"
        self.base.mkdir(parents=True)
        for name in REQUIRED:
            (self.base / name).write_bytes(TEXT)
        (self.base / "maps.dat").write_bytes(MAPS)
        (self.base / "picture.png").write_bytes(b"pixels")
        (self.base.parent / MUSIC_LOOPS).write_text("loops", encoding="ascii")
        self.library = Library(self.root / "library")

    def file(self, name="game.ffgame", *, raw=None, more=(), changed=b"NEW" + MAPS[50:150] + TEXT[4:12], **info):
        """A game that changes maps.dat with pieces of maps.dat and of system_message.msd."""
        stored = raw if raw is not None else new(b"NEW") + copy(0, 50, 100) + copy(1, 4, 8)
        info = {"format": "ffgame/1", "id": "my-game-0001", "title": "My Game", "author": "Someone", "version": "1.0",
                "description": "About it.", "saves": 1, "content": "ffd-files", "ruleset": "ffd", "needs": [],
                "base": {"game": "ffd", "edition": "1.2.0",
                         "files": {"maps.dat": facts(MAPS), "system_message.msd": facts(TEXT)}},
                "changes": {"maps.dat": {**facts(changed), "from": ["maps.dat", "system_message.msd"]}}, **info}
        with zipfile.ZipFile(self.root / name, "w") as archive:
            archive.writestr("game.json", json.dumps(info))
            archive.writestr("changes/maps.dat", stored)
            for entry, data in more:
                archive.writestr(entry, data)
        return self.root / name

    def test_a_game_is_made_from_the_players_files(self):
        path = self.file(title_picture="own/title.png", more=[("own/title.png", PICTURE)])
        game = self.library.add(path, [self.base])
        self.assertEqual((game.data / "maps.dat").read_bytes(), b"NEW" + MAPS[50:150] + b"original")
        self.assertEqual({item.name for item in game.data.iterdir()}, {item.name for item in self.base.iterdir()})
        self.assertEqual((game.data / "picture.png").stat().st_ino, (self.base / "picture.png").stat().st_ino)
        self.assertEqual((self.base / "maps.dat").read_bytes(), MAPS)
        self.assertEqual((game.folder / CARD).read_text(encoding="utf-8").splitlines(), [
            "FFSeraph game card 1", "id=my-game-0001", "saves=1", "title=My Game", "author=Someone", "version=1.0",
            "base=ffd", "ruleset=ffd", "title-picture=title.png"])
        self.assertEqual((game.folder / "title.png").read_bytes(), PICTURE)
        self.assertEqual((game.folder / MUSIC_LOOPS).read_text(encoding="ascii"), "loops")
        self.assertEqual([(item.id, item.label()) for item in self.library.games()],
                         [("my-game-0001", "My Game · Someone · 1.0")])

    def test_pictures_and_sounds_of_the_maker(self):
        original = bytes(range(64)) * 4                     # 8 x 8 pixels
        changed = original[:100] + b"\1\2\3\4" + original[104:]
        (self.base / "mc0_0.png").write_bytes(png_file(8, 8, original))
        for name in ("snd0_1.ogg", "sndc0_1.ogg", "sndc0_2.ogg", "snd2_1.ogg", "mc1_0.dat"):
            (self.base / name).write_bytes(b"the original's")
        base = {"game": "ffd", "edition": "", "files": {"maps.dat": facts(MAPS), "system_message.msd": facts(TEXT)},
                "pictures": {"mc0_0.png": {"size": [8, 8], "sha256": hashlib.sha256(original).hexdigest()}}}
        parts = {"base": base, "own": {"snd0_1.ogg": facts(b"my song"), "snd2_1.ogg": facts(b"my sound"),
                                       "MC1_0.png": facts(b"mine")},
                 "pictures": {"mc0_0.png": {"size": [8, 8], "sha256": hashlib.sha256(changed).hexdigest(), "from": "mc0_0.png"}}}
        entries = [("files/snd0_1.ogg", b"my song"), ("files/snd2_1.ogg", b"my sound"), ("files/MC1_0.png", b"mine"),
                   ("pictures/mc0_0.png", copy(0, 0, 100) + new(b"\1\2\3\4") + copy(0, 104, 152))]
        game = self.library.add(self.file(more=entries, **parts), [self.base])
        self.assertEqual(png_pixels((game.data / "mc0_0.png").read_bytes()), (8, 8, changed))
        self.assertEqual([(game.data / name).read_bytes() for name in ("snd0_1.ogg", "snd2_1.ogg", "MC1_0.png", "sndc0_2.ogg")],
                         [b"my song", b"my sound", b"mine", b"the original's"])
        self.assertFalse((game.data / "sndc0_1.ogg").exists() or (game.data / "mc1_0.dat").exists())
        self.assertEqual([line for line in (game.folder / CARD).read_text(encoding="utf-8").splitlines() if "own" in line],
                         ["own-picture=MC1_0.png", "own-picture=mc0_0.png"])
        self.assertEqual((self.base / "snd0_1.ogg").read_bytes(), b"the original's")
        self.assertEqual(png_pixels((self.base / "mc0_0.png").read_bytes())[2], original)
        (self.base / "mc0_0.png").write_bytes(png_file(8, 8, changed))
        with self.assertRaisesRegex(ValueError, r"mc0_0\.png\.$"):
            self.library.add(self.file(more=entries, **parts), [self.base])
        for name, wrong in (("a program", {"own": {"run.exe": facts(b"")}}), ("a path", {"own": {"../x.png": facts(b"")}}),
                            ("twice", {"own": {"mc0_0.png": facts(b"")}}), ("no source", {"base": {**base, "pictures": {}}}),
                            ("size", {"pictures": {"mc0_0.png": {"size": [8, 0], "sha256": "0" * 64, "from": "mc0_0.png"}}})):
            with self.subTest(name), self.assertRaisesRegex(ValueError, "damaged or not a game file"):
                GameFile(self.file(more=entries + [("files/mc0_0.png", b""), ("files/run.exe", b"")], **{**parts, **wrong}))

    def test_the_players_own_files_are_never_written_over(self):
        (self.base / "PICTURE.png").touch()
        path = self.file(more=[("files/Picture.png", b"mine")], own={"Picture.png": facts(b"mine")})
        game = self.library.add(path, [self.base])
        self.assertEqual({(game.data / "Picture.png").read_bytes(), (self.base / "picture.png").read_bytes()}, {b"mine", b"pixels"})
        with self.assertRaises(FileExistsError):
            GameFile._write_new(self.base / "picture.png", b"mine")

    def test_a_drive_without_links_gets_copies(self):
        with patch("game_library.os.link", side_effect=OSError):
            game = self.library.add(self.file(), [self.base])
        self.assertEqual((game.data / "picture.png").read_bytes(), b"pixels")
        self.assertNotEqual((game.data / "picture.png").stat().st_ino, (self.base / "picture.png").stat().st_ino)

    def test_the_first_folder_that_fits_is_used_and_a_wrong_one_is_named(self):
        other = self.root / "other"
        other.mkdir()
        (other / "maps.dat").write_bytes(MAPS)
        (other / "system_message.msd").write_bytes(b"another edition")
        self.assertEqual(self.library.add(self.file(), [other, self.base]).entry["base"], str(self.base))
        with self.assertRaisesRegex(ValueError, r"made from other files .*\(Android 1\.2\.0\)[^$]*system_message\.msd\.$"):
            self.library.add(self.file(), [other])
        with self.assertRaisesRegex(ValueError, "Import your Final Fantasy Dimensions files first"):
            self.library.add(self.file(), [])
        self.assertEqual(len(self.library.games()), 1)      # the one that was there stays as it was

    def test_an_update_keeps_the_saves_and_so_does_removing(self):
        game = self.library.add(self.file(), [self.base])
        game.saves.mkdir()
        (game.saves / "save-1.ffsave").write_bytes(b"save")
        self.library.played(game)
        later = self.library.add(self.file(raw=new(b"other"), changed=b"other", version="2.0"), [self.base])
        self.assertEqual((later.version, (later.data / "maps.dat").read_bytes()), ("2.0", b"other"))
        self.assertEqual((later.entry["added"], bool(later.entry["played"])), (game.entry["added"], True))
        self.library.remove(later)
        self.assertEqual(self.library.games(), [])
        self.assertEqual([item.name for item in later.folder.iterdir()], ["saves"])
        again = self.library.add(self.file(), [self.base])
        self.assertEqual((again.saves / "save-1.ffsave").read_bytes(), b"save")

    def test_played_once_is_not_kept_but_its_saves_are(self):
        game = self.library.add(self.file(), [self.base], keep=False)
        self.assertEqual((game.kept, self.library.games(), self.library.current(game.id)), (False, [], None))
        game.saves.mkdir()
        self.library.tidy()                                 # just added: it may be running
        self.assertTrue(game.data.is_dir())
        game.entry["played"] = (datetime.now(timezone.utc) - timedelta(days=2)).isoformat()
        (game.folder / "entry.json").write_text(json.dumps(game.entry), encoding="utf-8")
        self.library.tidy()
        self.assertEqual([item.name for item in game.folder.iterdir()], ["saves"])
        self.library.add(self.file(), [self.base])
        self.assertTrue(self.library.add(self.file(), [self.base], keep=False).kept)    # a kept game stays kept

    def test_a_game_whose_files_changed_is_made_again(self):
        game = self.library.add(self.file(), [self.base])
        self.assertIs(self.library.prepare(game, [self.base]), game)
        (game.data / "maps.dat").write_bytes(b"broken")
        (game.data / "picture.png").unlink()
        made = self.library.prepare(game, [self.base])
        self.assertEqual((made.data / "maps.dat").read_bytes(), b"NEW" + MAPS[50:150] + TEXT[4:12])
        self.assertTrue((made.data / "picture.png").is_file())
        with patch.object(Path, "rename", side_effect=PermissionError), self.assertRaisesRegex(ValueError, "is running"):
            self.library.add(self.file(), [self.base])

    def test_what_an_older_launcher_left_out_comes_in(self):
        game = self.library.add(self.file(needs=["own pictures and sounds"]), [self.base])
        self.assertNotIn("needs", (game.folder / CARD).read_text(encoding="utf-8"))     # done by the launcher
        (game.data / "maps.dat").unlink()
        (game.data / "maps.dat").write_bytes(MAPS)              # as that launcher made it, and wrote it down
        del game.entry["features"]
        game.entry["stamp"] = data_stamp(game.data)
        write_json(game.folder / "entry.json", game.entry)
        game = self.library.prepare(self.library.current(game.id), [self.base])
        self.assertNotEqual((game.data / "maps.dat").read_bytes(), MAPS)

    def test_damaged_files_are_refused(self):
        self.root.joinpath("text.ffgame").write_text("not a zip", encoding="ascii")
        damaged = [self.root / "text.ffgame",
                   self.file("a", id="../../elsewhere"), self.file("b", id="SHORT"), self.file("c", saves=0),
                   self.file("d", title="two\nlines"), self.file("e", title=" "), self.file("f", changes=[]),
                   self.file("g", changes={"../maps.dat": {**facts(b""), "from": []}}),
                   self.file("h", base={"game": "ffd", "files": {"..\\x": facts(b"")}}),
                   self.file("i", title_picture="game.json"),
                   self.file("j", title_picture="own/title.png", more=[("own/title.png", b"GIF89a")])]
        for path in damaged:
            with self.subTest(path.name), self.assertRaisesRegex(ValueError, "damaged or not a game file"):
                GameFile(path)
        for name, raw in (("unknown", b"\x07"), ("outside", copy(0, 150, 100)), ("source", copy(2, 0, 1)),
                          ("short", new(b"NEW")[:-1]), ("long", copy(0, 0, 200))):
            with self.subTest(name), self.assertRaisesRegex(ValueError, "damaged or not a game file"):
                self.library.add(self.file(raw=raw), [self.base])
        with self.assertRaisesRegex(ValueError, "maps.dat did not come out"):
            self.library.add(self.file(raw=new(bytes(111))), [self.base])
        self.assertEqual((self.library.games(), list(self.root.glob("library/*/data*"))), ([], []))

    def test_what_a_later_ffseraph_must_do_is_said(self):
        for name, info in (("ruleset: my-rules", {"ruleset": "my-rules"}), ("content: own", {"content": "own"}),
                           ("base: ff5", {"base": {"game": "ff5", "files": {}}}), ("weather", {"needs": ["weather"]})):
            with self.subTest(name), self.assertRaisesRegex(ValueError, rf"needs a newer FFSeraph \({name}\)"):
                GameFile(self.file(**info))
        with self.assertRaisesRegex(ValueError, r"needs a newer FFSeraph\.$"):
            GameFile(self.file(format="ffgame/2"))

    def test_the_game_starts_with_its_own_saves_and_the_common_settings(self):
        game = self.library.add(self.file(), [self.base])
        executable = self.root / "game"
        executable.touch()
        overlay = self.root / "overlay"
        with patch.object(launcher.subprocess, "Popen") as process, patch.object(launcher, "user_data", return_value=self.root):
            launcher.start_game(self.root, "android", executable, self.root, prepared=(self.base, overlay, ""), game=game)
            launcher.start_game(self.root, "android", executable, self.root, prepared=(self.base, None, ""))
        own, original = (call.args[0] for call in process.call_args_list)
        self.assertEqual(own, [str(executable), str(game.data), "--save-dir", str(game.saves), "--settings-dir", str(self.root),
                               "--artwork-overlay", str(overlay), "--mobile-art", "0"])
        self.assertEqual(original, [str(executable), str(self.base)])

    def test_commands(self):
        store, result = self.root / "launcher-data", self.root / "result.json"
        launcher.select_game_data(store, self.base)

        def run(*args):
            result.unlink(missing_ok=True)
            with patch.object(launcher, "user_data", return_value=self.root), patch.object(launcher, "REPO", self.root / "none" / "x"):
                code = launcher.main(["--workspace", str(store), "--result", str(result), *map(str, args)])
            return code, json.loads(result.read_text(encoding="utf-8")) if result.is_file() else None

        code, added = run("add", self.file())
        self.assertEqual((code, added["id"], added["folder"]), (0, "my-game-0001", str(self.root / "library" / "my-game-0001")))
        self.assertEqual(run("games"), (0, [added]))
        self.assertEqual(run("add", self.file(saves=0))[0], 1)
        self.assertIn("damaged", json.loads(result.read_text(encoding="utf-8"))["error"])
        self.assertEqual(run("remove-game", "my game"), (0, None))
        self.assertEqual(run("remove-game", "My Game"), (1, {"error": "The library has no game “My Game”."}))
        with patch.object(launcher, "gui") as window:
            run(self.root / "My Game.ffgame")
        self.assertEqual(window.call_args.args[-1], str(self.root / "My Game.ffgame"))


if __name__ == "__main__":
    unittest.main()

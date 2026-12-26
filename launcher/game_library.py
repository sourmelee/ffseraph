"""The launcher's library of games: .ffgame files, made playable from the player's own Final Fantasy Dimensions files.

A game file holds what its maker changed and made (docs/GAME_LIBRARY.md has the format). Each game has one folder:

    library/<id>/game.ffgame              the file it was added from
    library/<id>/entry.json               kept or play once, when added and last played, what data/ was made from
    library/<id>/data/                    the playable folder: links to the player's files, and the changed files
    library/<id>/ffseraph-game.txt        the card the game reads
    library/<id>/ffseraph-music-loops.txt the loop points of the player's music
    library/<id>/saves/                   this game's saves; nothing here ever deletes them
"""
from datetime import datetime, timedelta, timezone
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import tempfile
import zipfile
import zlib

from png_pixels import png_file, png_pixels
from profile_store import MUSIC_LOOPS, sha256, write_json


SUFFIX = ".ffgame"
FORMAT = "ffgame/1"
CARD = "ffseraph-game.txt"
# What a game may ask for under "needs". The launcher does these by itself; what the game must do goes on the card.
FEATURES = frozenset({"own pictures and sounds"})
KINDS = {"base": {"ffd"}, "content": {"ffd-files"}, "ruleset": {"ffd"}}
FILE_LIMIT, PICTURE_LIMIT, CARD_LIMIT, ENTRY_LIMIT = 64 << 20, 4 << 20, 4 << 20, 20000
ID = re.compile(r"[a-z0-9][a-z0-9-]{7,63}")
NAME = re.compile(r"[A-Za-z0-9_][A-Za-z0-9_.-]{0,99}")
SHA = re.compile(r"[0-9a-f]{64}")
OWN = (".png", ".ogg")      # what a maker can add as whole files
SONG = re.compile(r"snd([01]_\d+\.ogg)")
DAMAGED = "This game file is damaged or not a game file. Get it again from its maker."


def now():
    return datetime.now(timezone.utc).isoformat(timespec="seconds")


def require(condition, message=DAMAGED):
    if not condition:
        raise ValueError(message)


def line(value, limit=200):
    """One line of text for a card."""
    require(isinstance(value, str) and len(value.encode("utf-8")) <= limit and value.isprintable())
    return value


def file_facts(facts):
    require(isinstance(facts, dict) and type(facts.get("size")) is int and 0 <= facts["size"] <= FILE_LIMIT
            and isinstance(facts.get("sha256"), str) and SHA.fullmatch(facts["sha256"]))
    return facts


def picture_facts(facts):
    size = facts.get("size") if isinstance(facts, dict) else None
    require(isinstance(size, list) and len(size) == 2 and all(type(side) is int and 0 < side <= 4096 for side in size)
            and isinstance(facts.get("sha256"), str) and SHA.fullmatch(facts["sha256"]))
    return facts


def pixels(path):
    """[width, height] and the RGBA bytes of a picture; (None, b"") when it is none."""
    try:
        width, height, data = png_pixels(path.read_bytes())
    except (OSError, ValueError, KeyError, struct.error, zlib.error, IndexError):
        return None, b""
    return [width, height], data


def rebuild(changes, sources, size):
    """The changed file: pieces of the player's files (1, source, offset, length) and new bytes (2, length, bytes)."""
    out, at = bytearray(), 0
    try:
        while at < len(changes):
            kind = changes[at]
            if kind == 1:
                source, offset, length = struct.unpack_from("<HII", changes, at + 1)
                at += 11
                piece = sources[source][offset:offset + length]
            else:
                require(kind == 2)
                length, = struct.unpack_from("<I", changes, at + 1)
                at += 5
                piece = changes[at:at + length]
                at += length
            require(len(piece) == length and len(out) + length <= size)
            out += piece
    except (struct.error, IndexError):
        raise ValueError(DAMAGED) from None
    return bytes(out)


class GameFile:
    """What an .ffgame file says, checked. Raises a ValueError with a sentence for the player."""

    def __init__(self, path):
        self.path = Path(path)
        try:
            with zipfile.ZipFile(self.path) as archive:
                names = archive.namelist()
                require(len(names) == len(set(names)) <= ENTRY_LIMIT and "game.json" in names)
                self.info = info = json.loads(self._read(archive, "game.json", CARD_LIMIT).decode("utf-8"))
                self._check(info, names)
                self.changes = {name: self._read(archive, f"changes/{name}", FILE_LIMIT) for name in info["changes"]}
                self.own, self.pictures = info.get("own", {}), info.get("pictures", {})
                picture = info.get("title_picture")
                self.picture = self._read(archive, picture, PICTURE_LIMIT) if picture else None
        except (zipfile.BadZipFile, UnicodeDecodeError, json.JSONDecodeError, NotImplementedError, RuntimeError,
                KeyError, TypeError, AttributeError, RecursionError, zlib.error, EOFError):
            raise ValueError(DAMAGED) from None
        require(self.picture is None or self.picture.startswith(b"\x89PNG\r\n\x1a\n"))
        self.id, self.title, self.version, self.saves = info["id"], info["title"], info["version"], info["saves"]
        self.author, self.description = info["author"], info["description"]

    @staticmethod
    def _read(archive, name, limit):
        with archive.open(name) as stream:
            data = stream.read(limit + 1)
        require(len(data) <= limit)
        return data

    @staticmethod
    def _check(info, names):
        require(isinstance(info, dict) and isinstance(info.get("format"), str) and info["format"].startswith("ffgame/"))
        title = line(info.get("title"))
        require(title.strip())
        newer = f"“{title}” needs a newer FFSeraph"
        require(info["format"] == FORMAT, newer + ".")
        for key, known in KINDS.items():
            value = info[key]["game"] if key == "base" else info[key]
            require(line(value) in known, f"{newer} ({key}: {value}).")
        require(isinstance(info["needs"], list))
        missing = [line(name) for name in info["needs"] if name not in FEATURES]
        require(not missing, f"{newer} ({', '.join(missing)}).")
        require(isinstance(info["id"], str) and ID.fullmatch(info["id"]))
        require(type(info["saves"]) is int and 1 <= info["saves"] <= 999_999_999)
        line(info["version"])
        line(info["author"])
        require(isinstance(info["description"], str) and len(info["description"]) <= 4000)
        line(info["base"].get("edition") or "")
        files = info["base"]["files"]
        require(isinstance(files, dict) and isinstance(info["changes"], dict))
        for name, facts in files.items():
            require(NAME.fullmatch(name))
            file_facts(facts)
        for name, facts in info["changes"].items():
            require(NAME.fullmatch(name) and f"changes/{name}" in names)
            require(isinstance(file_facts(facts).get("from"), list) and all(source in files for source in facts["from"]))
        own, pictures, known = info.get("own", {}), info.get("pictures", {}), info["base"].get("pictures", {})
        require(all(isinstance(part, dict) for part in (own, pictures, known)) and not own.keys() & pictures.keys())
        for name, facts in own.items():
            require(NAME.fullmatch(name) and name.endswith(OWN) and f"files/{name}" in names)
            file_facts(facts)
        for name, facts in known.items():
            require(NAME.fullmatch(name) and name.endswith(".png"))
            picture_facts(facts)
        for name, facts in pictures.items():
            require(NAME.fullmatch(name) and name.endswith(".png") and f"pictures/{name}" in names)
            require(picture_facts(facts).get("from") in known)
        picture = info.get("title_picture")
        require(picture is None or picture == "own/title.png" and picture in names)

    def differing(self, root):
        """The player's files under ``root`` that are not the ones this game stands on."""
        return [name for name, facts in self.info["base"]["files"].items()
                if not (root / name).is_file() or (root / name).stat().st_size != facts["size"]
                or sha256(root / name) != facts["sha256"]] + [
                    name for name, facts in self.info["base"].get("pictures", {}).items()
                    if not self._same_picture(root / name, facts)]

    @staticmethod
    def _same_picture(path, facts):
        """By its pixels: the same picture is packed in another way by every tool that takes it out of the game."""
        size, data = pixels(path)
        return size == facts["size"] and hashlib.sha256(data).hexdigest() == facts["sha256"]

    def base_folder(self, folders):
        """The first of the player's folders that this game can be made from."""
        folders, found = list(dict.fromkeys(folders)), []
        require(folders, "Import your Final Fantasy Dimensions files first. A game file holds only what its maker changed.")
        for root in folders:
            differing = self.differing(root)
            if not differing:
                return root
            found.append((root, differing))
        root, differing = min(found, key=lambda pair: len(pair[1]))
        edition = self.info["base"].get("edition")
        raise ValueError(f"“{self.title}” was made from other files of Final Fantasy Dimensions"
                         + (f" (Android {edition})" if edition else "") + f".\nDifferent in {root}: "
                         + ", ".join(differing[:5]) + (f" and {len(differing) - 5} more" if len(differing) > 5 else "") + ".")

    def card(self):
        lines = ["FFSeraph game card 1", f"id={self.id}", f"saves={self.saves}", f"title={self.title}",
                 f"author={self.author}", f"version={self.version}", f"base={self.info['base']['game']}",
                 f"ruleset={self.info['ruleset']}", *(f"needs={name}" for name in self.info["needs"] if name not in FEATURES)]
        if self.picture:
            lines.append("title-picture=title.png")
        # The player's Mobile textures must not cover these.
        lines += [f"own-picture={name}" for name in sorted({*self.own, *self.pictures}) if name.endswith(".png")]
        return "\n".join(lines) + "\n"

    def write_data(self, root, folder):
        """The playable folder: links to the player's files (copies where the drive has no links), then the changes.
        A file is only ever made, never written over: behind a link is the player's own."""
        folder.mkdir(parents=True)
        links = True
        made = {*self.info["changes"], *self.own, *self.pictures}
        # A picture can also lie there in the original's own form; a song of the maker has no chiptune of the original.
        hidden = {name.casefold() for name in made} | {
            f"{Path(name).stem}.dat".casefold() for name in made if name.endswith(OWN)} | {
            f"sndc{match[1]}" for name in self.own if (match := SONG.fullmatch(name))}
        for source in sorted(root.iterdir()):
            if not source.is_file() or source.name.casefold() in hidden:
                continue
            if links:
                try:
                    os.link(source, folder / source.name)
                    continue
                except OSError:
                    links = False
            shutil.copy2(source, folder / source.name)
        for name, facts in self.info["changes"].items():
            data = rebuild(self.changes[name], [(root / source).read_bytes() for source in facts["from"]], facts["size"])
            require(len(data) == facts["size"] and hashlib.sha256(data).hexdigest() == facts["sha256"],
                    f"{name} did not come out as its maker made it. Get the game file again.")
            self._write_new(folder / name, data)
        if not self.own and not self.pictures:
            return
        with zipfile.ZipFile(self.path) as archive:
            for name, facts in self.own.items():
                data = self._read(archive, f"files/{name}", FILE_LIMIT)
                require(len(data) == facts["size"] and hashlib.sha256(data).hexdigest() == facts["sha256"])
                self._write_new(folder / name, data)
            for name, facts in self.pictures.items():
                width, height = facts["size"]
                data = rebuild(self._read(archive, f"pictures/{name}", FILE_LIMIT), [pixels(root / facts["from"])[1]],
                               4 * width * height)
                require(len(data) == 4 * width * height and hashlib.sha256(data).hexdigest() == facts["sha256"],
                        f"{name} did not come out as its maker made it. Get the game file again.")
                self._write_new(folder / name, png_file(width, height, data))

    @staticmethod
    def _write_new(path, data):
        with path.open("xb") as out:
            out.write(data)


def data_stamp(folder):
    """Size and time of every file. Not the change time: a link to the same file elsewhere changes that."""
    with os.scandir(folder) as entries:
        files = {entry.name: entry.stat() for entry in entries}
    return hashlib.sha256(json.dumps(sorted((name, info.st_size, info.st_mtime_ns) for name, info in files.items()))
                          .encode("utf-8")).hexdigest()


def clear_data(folder):
    """Delete a game's data/. False when the game is running (Windows keeps a folder with open files in its place)."""
    old = folder / "data.old"
    shutil.rmtree(old, ignore_errors=True)
    try:
        (folder / "data").rename(old)
    except FileNotFoundError:
        return True
    except OSError:
        return False
    shutil.rmtree(old, ignore_errors=True)
    return True


class LibraryGame:
    """One game of the library."""

    def __init__(self, folder):
        self.folder = folder
        self.entry = json.loads((folder / "entry.json").read_text(encoding="utf-8"))
        require(isinstance(self.entry, dict) and self.entry.get("format") == 1 and self.entry.get("id") == folder.name)
        for key in ("title", "author", "version", "description"):
            require(isinstance(self.entry.get(key), str))
            setattr(self, key, self.entry[key])
        self.id, self.saves_number, self.kept = folder.name, self.entry["saves"], bool(self.entry["kept"])
        self.data, self.saves = folder / "data", folder / "saves"

    def label(self):
        return " · ".join(part for part in (self.title, self.author, self.version) if part)


class Library:
    """The games under ``folder`` (library/ beside the launcher)."""

    def __init__(self, folder):
        self.folder = Path(folder)

    def _entries(self):
        for path in sorted(self.folder.glob("*/entry.json")):
            try:
                yield LibraryGame(path.parent)
            except (OSError, ValueError, KeyError):
                continue        # adding the game again repairs it

    def games(self):
        """The kept games, by title."""
        return sorted((game for game in self._entries() if game.kept), key=lambda game: (game.title.casefold(), game.id))

    def find(self, wanted):
        """The game with this id or title."""
        found = [game for game in self._entries() if game.kept and (game.id == wanted or
                                                                   game.title.casefold() == wanted.casefold())]
        require(found, f"The library has no game “{wanted}”.")
        require(len(found) == 1, f"Several games are called “{wanted}”: " + ", ".join(game.id for game in found) + ".")
        return found[0]

    def current(self, ident):
        """The kept game with this id, or None."""
        return next((game for game in self._entries() if game.id == ident and game.kept), None)

    def add(self, path, folders, keep=True):
        """Make the game in ``path`` playable from the first fitting folder of the player's files."""
        game = GameFile(path)
        target = self.folder / game.id
        kept = self.current(game.id)
        self._make(game, target, game.base_folder(folders), {
            "kept": keep or kept is not None, "added": kept.entry["added"] if kept else now(),
            "played": kept.entry.get("played") if kept else None})
        return LibraryGame(target)

    def _make(self, game, target, root, entry):
        target.mkdir(parents=True, exist_ok=True)
        fresh = target / "data.new"
        shutil.rmtree(fresh, ignore_errors=True)
        staged = None
        try:
            try:
                game.write_data(root, fresh)
            except (zipfile.BadZipFile, zlib.error, EOFError, KeyError):
                raise ValueError(DAMAGED) from None
            if game.path.resolve() != (target / "game.ffgame").resolve():
                # Never adopt a stale game.new during repair.
                with tempfile.NamedTemporaryFile(dir=target, prefix=".update-", delete=False) as stream:
                    staged = Path(stream.name)
                shutil.copyfile(game.path, staged)
            require(clear_data(target), f"“{game.title}” is running. Close it first.")
            (target / "entry.json").unlink(missing_ok=True)     # until everything below is in place
            fresh.rename(target / "data")
            if staged is not None:
                staged.replace(target / "game.ffgame")
        finally:
            shutil.rmtree(fresh, ignore_errors=True)
            if staged is not None:
                staged.unlink(missing_ok=True)
        for name, data in (("title.png", game.picture), (CARD, game.card().encode("utf-8")),
                           (MUSIC_LOOPS, (root.parent / MUSIC_LOOPS).read_bytes()
                            if (root.parent / MUSIC_LOOPS).is_file() else None)):
            if data is None:
                (target / name).unlink(missing_ok=True)
            else:
                (target / name).write_bytes(data)
        write_json(target / "entry.json", {
            "format": 1, "id": game.id, "title": game.title, "author": game.author, "version": game.version,
            "description": game.description, "saves": game.saves, **entry, "base": str(root),
            "features": sorted(FEATURES), "stamp": data_stamp(target / "data")})

    def prepare(self, game, folders):
        """The game ready to start: made anew when its files changed or are gone."""
        try:
            # A launcher that could do less may have left something out.
            sound = (data_stamp(game.data) == game.entry["stamp"] and (game.folder / CARD).is_file()
                     and game.entry.get("features") == sorted(FEATURES))
        except OSError:
            sound = False
        if not sound:
            file = GameFile(game.folder / "game.ffgame")
            self._make(file, game.folder, file.base_folder(folders),
                       {key: game.entry[key] for key in ("kept", "added", "played")})
            game = LibraryGame(game.folder)
        return game

    def played(self, game):
        game.entry["played"] = now()
        write_json(game.folder / "entry.json", game.entry)

    def remove(self, game):
        """Take a game out of the library. Its saves stay, and work again when the game is added again."""
        require(clear_data(game.folder), f"“{game.title}” is running. Close it first.")
        for name in ("entry.json", "game.ffgame", "game.new", "title.png", CARD, MUSIC_LOOPS):
            (game.folder / name).unlink(missing_ok=True)
        if not any(game.folder.iterdir()):
            game.folder.rmdir()

    def tidy(self, days=1):
        """Take away the games played once, except their saves. One started lately may still be running."""
        for game in list(self._entries()):
            started = datetime.fromisoformat(game.entry.get("played") or game.entry["added"])
            if not game.kept and datetime.now(timezone.utc) - started >= timedelta(days=days):
                try:
                    self.remove(game)
                except (OSError, ValueError):
                    pass            # next time

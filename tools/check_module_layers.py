#!/usr/bin/env python3
"""The layers of game modules (docs/MODULES.md, rules 1 and 5), read from the includes.

  python tools/check_module_layers.py [SOURCE_FOLDER]

Fails when
  - a file of the neutral core (src/neutral/) includes a header of Final Fantasy Dimensions' core;
  - a file outside the neutral core includes one of its headers, except the game shell;
  - a provider (src/neutral/providers/NAME/) includes anything of another provider, or anything of
    the neutral core but its core/ headers;
  - a file of the neutral core builds a file name in Dimensions' way (rule 2).

Only the includes a file writes itself are read, not what those headers include in turn. Standard
library only; reads, never writes.
"""
import argparse
import re
import sys
from pathlib import Path

#: headers of Final Fantasy Dimensions' core: battle, numbers, the party side of the field, story saves,
#: and its own pages, which come with them (what every page shares is in page_view.h, page_style.h, page_frame.h, page_canvas.h)
FFD_CORE = re.compile(r"^(battle_.*|player_stats|passives|equipment|ability_slots|magic_knowledge|story_save|field_story.*|"
                      r"field_(menu|job|items|equipment|formation|ability|magic|party_ops|shop).*|(party|menu|scene)_pages)\.h$")
#: the one place outside the neutral core that turns to it
SHELL = {"linux_desktop.cpp"}
INCLUDE = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.M)
#: file names in the form of Dimensions' own, as text in code
FFD_FILE = re.compile(r'"(fldchr|mc|mon|btlbg|feimg|sysimg|sys_etc_img|efcimg|mpkh?|sndc?)[0-9"+_]')
#: the one file of the neutral core that may open Dimensions' interface pictures (rule 3)
LOOK = "look_ffseraph.cpp"


def check(root: Path) -> list[str]:
    src, wrong = root / "src", []
    neutral = src / "neutral"
    for path in sorted(src.rglob("*")):
        if path.suffix not in (".h", ".cpp", ".def") or not path.is_file():
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        inside = neutral in path.parents
        where = path.relative_to(root).as_posix()
        for name in INCLUDE.findall(text):
            target = (path.parent / name).resolve()
            leaf = Path(name).name
            if inside:
                if FFD_CORE.match(leaf) and neutral.resolve() not in target.parents:
                    wrong.append(f"{where} includes {name}: a header of Final Fantasy Dimensions' core")
                parts = path.relative_to(neutral).parts
                if parts[0] == "providers" and len(parts) > 2:
                    own, core = (neutral / "providers" / parts[1]).resolve(), (neutral / "core").resolve()
                    if neutral.resolve() in target.parents and own not in target.parents and core not in target.parents:
                        wrong.append(f"{where} includes {name}: a provider includes its own files and the core's, nothing else of the neutral core")
            elif (name.startswith("neutral/") or neutral.resolve() in target.parents) and path.name not in SHELL:
                wrong.append(f"{where} includes {name}: only the game shell turns to the neutral core")
        if inside and path.name != LOOK and FFD_FILE.search(text):
            wrong.append(f"{where} builds a file name in Dimensions' way; a module names its files itself")
    return wrong


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("root", nargs="?", default=str(Path(__file__).resolve().parent.parent))
    parser.add_argument("--self-test", action="store_true", help="made-up trees that must fail, and one that must pass")
    args = parser.parse_args()
    if args.self_test:
        return self_test()
    wrong = check(Path(args.root))
    for line in wrong:
        print("WRONG:", line)
    print("The layers hold." if not wrong else f"{len(wrong)} places break the layers.")
    return 1 if wrong else 0


def self_test() -> int:
    import tempfile
    cases = {
        "good": ({"src/neutral/core/a.h": "", "src/neutral/a.cpp": '#include "core/a.h"\n#include "../game_card.h"\n',
                  "src/neutral/providers/x/x.cpp": '#include "../../core/a.h"\n#include "x.h"\n', "src/neutral/providers/x/x.h": "",
                  "src/linux_desktop.cpp": '#include "neutral/a.h"\n', "src/game_card.h": "", "src/battle_main.cpp": '#include "battle_main.h"\n'}, 0),
        "core": ({"src/neutral/a.cpp": '#include "../battle_main.h"\n'}, 1),
        "party side": ({"src/neutral/core/a.cpp": '#include "../../field_menu.h"\n'}, 1),
        "its pages": ({"src/neutral/a.cpp": '#include "../party_pages.h"\n#include "../page_frame.h"\n'}, 1),
        "outside": ({"src/neutral/a.h": "", "src/field_view.cpp": '#include "neutral/a.h"\n'}, 1),
        "other provider": ({"src/neutral/providers/x/x.cpp": '#include "../y/y.h"\n', "src/neutral/providers/y/y.h": ""}, 1),
        "provider past the core": ({"src/neutral/providers/x/x.cpp": '#include "../../module.h"\n', "src/neutral/module.h": ""}, 1),
        "name": ({"src/neutral/a.cpp": 'auto p=root/("fldchr"+std::to_string(n)+"_0.png");\n'}, 1),
        "the look": ({"src/neutral/look_ffseraph.cpp": 'auto p=root/("sysimg"+std::to_string(n)+"_0.png");\n'}, 0),
    }
    for name, (files, expected) in cases.items():
        with tempfile.TemporaryDirectory() as folder:
            for file, text in files.items():
                path = Path(folder) / file
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(text, encoding="utf-8")
            got = len(check(Path(folder)))
            if got != expected:
                print(f"self-test {name}: {got} places, expected {expected}")
                return 1
    print(f"self-test: {len(cases)} made-up trees judged as expected")
    return 0


if __name__ == "__main__":
    sys.exit(main())

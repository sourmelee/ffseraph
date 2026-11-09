"""Join the Debug slot audit's isolated and live evidence by retail ID."""

import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import shlex


def read_rows(path):
    return [json.loads(line) for line in path.read_text(encoding="utf-8").splitlines()]


def menu_rows(directory):
    for line in (directory / "live-cases.txt").read_text().splitlines():
        command, spell, enabled = map(int, line.split())
        yield "debug-battle-prefix", 0, command, spell, bool(enabled)
    for path in sorted(directory.glob("loadout-cases-*.txt")):
        for line in path.read_text().splitlines():
            stem, actor, command, spell, enabled = line.split()
            yield stem, int(actor), int(command), int(spell), enabled == "1"


def select_expanded(directory, menus, learned, extra=False):
    seen_commands = set()
    seen_spells = set()
    for stem, _, command, spell, enabled in menus:
        if stem == "debug-battle-prefix" and enabled:
            seen_commands.add(command)
            if spell:
                seen_spells.add(spell)
    if extra:
        for line in (directory / "expanded-live-cases.txt").read_text().splitlines():
            _, _, command, spell = line.split()
            seen_commands.add(int(command))
            if int(spell):
                seen_spells.add(int(spell))
    candidates = sorted(menus, key=lambda row: (row[2], row[3], row[0], row[1]))
    selected = []
    for stem, actor, command, spell, enabled in candidates:
        if not enabled or stem == "debug-battle-prefix" or stem.startswith("ability-") != extra:
            continue
        if spell and spell not in learned:
            continue
        if command in seen_commands and (not spell or spell in seen_spells):
            continue
        selected.append((stem, actor, command, spell))
        seen_commands.add(command)
        if spell:
            seen_spells.add(spell)
    name = "extra-live-cases.txt" if extra else "expanded-live-cases.txt"
    with (directory / name).open("w", encoding="ascii") as output:
        for row in selected:
            output.write(" ".join(map(str, row)) + "\n")
    print(f"Selected {len(selected)} additional live trials")


def select_abilities(directory, menus, groups):
    seen = {command for stem, _, command, _, enabled in menus if enabled and not stem.startswith("ability-")}
    linked = {row["id"] for row in groups["job-ability-link"]}
    selected = {}
    for row in groups["ability"]:
        ability, command = row["id"], row["command"]
        if ability in linked and command and command not in seen and row["member"] == 0:
            if row["field_equip"] == "native-equip-returned":
                selected.setdefault(command, ability)
    with (directory / "ability-loadouts.txt").open("w", encoding="ascii") as output:
        for command, ability in sorted(selected.items()):
            output.write(f"{command} {ability}\n")
        output.write("5 94 88\n9 46 94\n")  # Freelancer payment contexts for high-cost Fusion and Summon rows.
    print(f"Selected {len(selected)} learned-command and 2 payment loadouts")


def live_trial(stem, actor, row):
    record = {key: row[key] for key in (
        "command", "spell", "classification", "reason", "frame", "elapsed_frames",
        "submitted", "returned", "target_slot", "boundary_actor", "mp_before",
        "mp_after", "native_cost", "mp_decrements", "observed_actions",
    )}
    record["setup"] = stem
    record["battle_actor"] = actor
    if row["spell"] and row["classification"] == "turn-returned" and row["observed_actions"] == [16]:
        record["classification"] = "returned-without-cast"
        record["reason"] = "Only ChrActionMoveBasePos ran on the caster. No spell action or MP charge was observed."
    record["actor_changes"] = [
        change for change in row["actors"]
        if change["hp_before"] != change["hp_after"] or change["status_before"] != change["status_after"]
    ]
    return record


def produce(args, groups, menus):
    root = args.results
    trials = [live_trial("debug-battle-prefix", 0, row)
              for path in root.glob("live-*.jsonl") for row in read_rows(path)]
    for batch in ("expanded-live", "extra-live"):
        trials.extend(live_trial(row["setup"], row["battle_actor"], row["trial"])
                      for path in root.glob(f"{batch}-*.jsonl") for row in read_rows(path))
    key = lambda row: (row["setup"], row["battle_actor"], row["command"], row["spell"])
    expected = {(stem, actor, command, spell) for stem, actor, command, spell, enabled in menus
                if stem == "debug-battle-prefix" and enabled}
    for batch in ("expanded-live", "extra-live"):
        expected.update((stem, int(actor), int(command), int(spell)) for stem, actor, command, spell in
                        (line.split() for line in (root / f"{batch}-cases.txt").read_text().splitlines()))
    if len(trials) != len(expected) or {key(row) for row in trials} != expected:
        raise ValueError("Live trial output is incomplete or does not match the selected cases")

    source, = groups.pop("source")
    source["checkpoint"] = "Debug slot 4"
    source["sha256"] = hashlib.sha256(args.source.read_bytes()).hexdigest()
    setups = [row for path in root.glob("loadout-jobs-*.jsonl") for row in read_rows(path)]
    if len({row["job"] for row in setups}) != 18:
        raise ValueError("Expected a live setup attempt for each of the 18 playable jobs")
    routes = {}
    for stem, actor, command, spell, enabled in sorted(menus):
        menu = routes.setdefault(stem, {"battle_actor": actor, "rows": []})
        menu["rows"].append([command, spell, enabled])

    with (root / "debug-battle-prefix.ffs").open(encoding="utf-8") as checkpoint:
        header = shlex.split(checkpoint.readline())
    if len(header) != 3 or header[:2] != ["FFSERAPH_CHECKPOINT", "1"]:
        raise ValueError("Unrecognized live battle prefix header")
    report = {
        "schema": "ffseraph.debug-job-validation/1",
        "runtime": header[2],
        "seraph_commit": args.commit,
        "source": source,
        "isolated": groups,
        "live_job_setups": sorted(setups, key=lambda row: (row["job"], row["equipment"])),
        "live_ability_setups": sorted((row for path in root.glob("ability-jobs-*.jsonl") for row in read_rows(path)),
                                      key=lambda row: row["command"]),
        "live_battle_menus": routes,
        "menu_row_schema": ["command", "spell_or_zero_for_direct_command", "enabled"],
        "live_battle_trials": sorted(trials, key=key),
    }
    args.output.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print("Live trial outcomes", dict(Counter(row["classification"] for row in trials)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("results", type=Path)
    parser.add_argument("--source", type=Path)
    parser.add_argument("--commit")
    parser.add_argument("--output", type=Path)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--prepare-abilities", action="store_true")
    mode.add_argument("--prepare-extra", action="store_true")
    args = parser.parse_args()
    groups = {}
    for row in read_rows(args.results / "job-validation.jsonl"):
        groups.setdefault(row.pop("surface"), []).append(row)
    menus = list(menu_rows(args.results))
    if args.output:
        if not args.source or not args.commit:
            parser.error("--source and --commit are required with --output")
        produce(args, groups, menus)
    elif args.prepare_abilities:
        select_abilities(args.results, menus, groups)
    else:
        select_expanded(args.results, menus, {row["id"] for row in groups["spell"]}, args.prepare_extra)


if __name__ == "__main__":
    main()

"""Materialize the frozen FFOracle 0.13.0 field-runtime snapshot from git history.

Reads reports/field-runtime-0.13.0-manifest.json and writes each listed file,
taken from the pinned commit with `git show`, under DEST. Every file must match
the manifest's size and SHA-256. Never reads the FFOracle working tree.

    python fetch_field_runtime_snapshot.py ORACLE_REPO DEST
"""
from pathlib import Path
import hashlib
import json
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def main(oracle, dest):
    manifest = json.loads((ROOT / 'reports/field-runtime-0.13.0-manifest.json').read_bytes())
    commit = manifest['commit']
    for row in manifest['files']:
        target = dest / row['source']
        if target.is_file() and hashlib.sha256(target.read_bytes()).hexdigest() == row['sha256']:
            continue
        raw = subprocess.check_output(['git', '-C', str(oracle), 'show', commit + ':' + row['source']])
        if len(raw) != row['bytes'] or hashlib.sha256(raw).hexdigest() != row['sha256']:
            raise SystemExit('Pinned FFOracle file does not match the manifest: ' + row['source'])
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(raw)
    print('field-runtime 0.13.0 snapshot ready: %d files from %s' % (len(manifest['files']), commit[:12]))


if __name__ == '__main__':
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    main(Path(sys.argv[1]), Path(sys.argv[2]))

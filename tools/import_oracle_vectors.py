"""Losslessly transport FFOracle JSON fixtures to native tests; no model execution.

FOV1 uses typed JSON nodes: n/f/t, i(s64LE), d(f64LE), s(u32LE+UTF8),
a(u32LE count+nodes), o(u32LE count+string/node pairs). Gameplay never reads it.
"""
import argparse
import collections
import hashlib
import json
import math
from pathlib import Path
import struct

FILES = ('bsc_vm_vectors.json', 'job_oracle_vectors.json',
         'battle_oracle_vectors.json', 'command_oracle_vectors.json',
         'shop_oracle_vectors.json', 'action_oracle_vectors.json')


def encode(value):
    if value is None:
        return b'n'
    if isinstance(value, bool):
        return b't' if value else b'f'
    if isinstance(value, int):
        return b'i' + struct.pack('<q', value)
    if isinstance(value, float):
        if not math.isfinite(value):
            raise ValueError('Non-finite fixture number')
        return b'd' + struct.pack('<d', value)
    if isinstance(value, str):
        raw = value.encode('utf-8')
        return b's' + struct.pack('<I', len(raw)) + raw
    if isinstance(value, list):
        return b'a' + struct.pack('<I', len(value)) + b''.join(map(encode, value))
    if isinstance(value, dict):
        return b'o' + struct.pack('<I', len(value)) + b''.join(
            encode(k) + encode(v) for k, v in value.items())
    raise TypeError(type(value))


def unique_object(pairs):
    result = {}
    for k, v in pairs:
        if k in result:
            raise ValueError('Duplicate JSON key: ' + k)
        result[k] = v
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path)
    parser.add_argument('--files', nargs='+', default=FILES)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    manifest = {'format': 'FOV1', 'fixtures': []}
    for name in args.files:
        raw = (args.source / name).read_bytes()
        doc = json.loads(raw, object_pairs_hook=unique_object)
        digest = hashlib.sha256(raw).hexdigest()
        counts = {}
        for section in ('vectors', 'cases', 'equip', 'loaders'):
            rows = doc.get(section, [])
            if rows:
                counts[section] = dict(collections.Counter(
                    r.get('family', r.get('case', r.get('fn', section))) for r in rows))
        package = {'source': name, 'sha256': digest, 'document': doc}
        (args.output / (Path(name).stem + '.fov')).write_bytes(b'FOV1' + encode(package))
        manifest['fixtures'].append({'source': name, 'sha256': digest, 'counts': counts})
    (args.output / 'manifest.json').write_text(
        json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
    print(f'Imported {len(args.files)} unchanged FFOracle fixtures; manifest records SHA-256 and coverage inventory.')


if __name__ == '__main__':
    main()

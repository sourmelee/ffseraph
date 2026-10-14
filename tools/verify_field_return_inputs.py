"""Verify existing immutable inputs; record this milestone without new intake."""
from pathlib import Path
import hashlib
import json

ROOT = Path(__file__).resolve().parents[1]


def main():
    rows = {}

    def check(path, expected):
        digest = hashlib.sha256((ROOT / path).read_bytes()).hexdigest()
        if digest != expected:
            raise ValueError('Frozen input changed: ' + path)
        rows[path] = digest

    prior = json.loads((ROOT / 'reports/battle-end-fixtures.json').read_bytes())
    for row in prior['frozen_fixtures'] + prior['models'] + [prior['contract']]:
        check(row['path'], row['sha256'])
    check('../' + prior['original_source']['path'], prior['original_source']['sha256'])
    for folder, digest in prior['import_manifests'].items():
        check('build/' + folder + '/manifest.json', digest)
    field = json.loads((ROOT / 'reports/field-runtime-0.13.0-manifest.json').read_bytes())
    for row in field['files']:
        check(field['source_snapshot'] + '/' + row['source'], row['sha256'])
    presentation = json.loads((ROOT / 'reports/battle-presentation-intake.json').read_bytes())
    for row in presentation['inputs']:
        check('build/battle-presentation-0.19.0/' + row['path'], row['sha256'])
    check('build/battle-presentation-oracle/battle_presentation_vectors.fov', presentation['transport_sha256'])
    report = dict(version='0.1.84', starting_head='9070e0664d400d7a1aea34662c85d3dc1e01c8a5',
                  gameplay_checkpoint=field['commit'], presentation_checkpoint=presentation['oracle_checkpoint'],
                  expected_outputs_changed=False, new_vector_imports=[], new_promoted_vector_families=[],
                  inputs=[dict(path=p, sha256=h) for p, h in sorted(rows.items())])
    content = json.dumps(report, indent=2) + '\n'
    path = ROOT / 'reports/field-return-fixtures.json'
    if path.exists() and path.read_text(encoding='utf8') != content:
        raise ValueError('Field-return manifest differs from the frozen authority')
    path.write_text(content, encoding='utf8')
    print(f'{len(rows)} distinct frozen input files verified; no new vectors or changed expectations.')


if __name__ == '__main__':
    main()

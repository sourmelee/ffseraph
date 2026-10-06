"""Freeze source-derived player appearance cases and original presentation pins.

This is a transparent branch projection of ReadBtlPlayerModel, NOT ARM results.
Existing FFOracle vectors and expectations are never read or rewritten here.
"""
from pathlib import Path
import hashlib
import itertools
import json

ROOT = Path(__file__).resolve().parents[1]
SOURCE = 'Decomp/Functions/libjniproxy_c.c'
PIN = '9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'


def main():
    raw = (ROOT.parent/SOURCE).read_bytes()
    if hashlib.sha256(raw).hexdigest() != PIN:
        raise ValueError('Pinned original source changed')
    lines = raw.splitlines(keepends=True)
    names = ['BattleClass::SetBtlPlayerModel(BTLACT&)',
        'BattleClass::ReadBtlPlayerModel(MEMBER_STATUS, MtxAnmCtrl&, int, int, bool, bool, int)',
        'BattleClass::SetStatusPal(BTLACT&)', 'GameClass::LoadCharaImage(int, int, int, bool)',
        'GameClass::LoadJobData(char*)', 'MtxAnmCtrl::SetAnimeData(char*, int)',
        'MtxAnmCtrl::SetImageList(int, MtxTexture*)',
        'PaletteCtrlClass::ResetPaletteEvent(int)', 'PaletteCtrlClass::SetOriginalPalette(int)',
        'PaletteCtrlClass::FlushPalette(int)']
    functions = []
    for name in names:
        first = next(i for i, line in enumerate(lines) if line.strip() == ('// '+name).encode())
        last = next(i for i in range(first+1, len(lines)) if lines[i].rstrip(b'\r\n') == b'}')
        functions.append(dict(name=name, first_line=first+1, last_line=last+1,
            sha256=hashlib.sha256(b''.join(lines[first:last+1])).hexdigest()))
    rows = ['SERAPH_BATTLE_PLAYER_APPEARANCE_SOURCE_V1']
    for status, override, sex, job_image, use_job, force_stone in itertools.product(
            (0,16,32,128,144,160,48,176), (0,1), (0,1), (0,7), (0,1), (0,1)):
        # Independent literal projection of source branches. Body defaults and
        # non-equal image/palette/sub values expose selection/order mistakes.
        job_images = [job_image, job_image+1 if job_image else 0]
        job_subs = [2,1]
        normal, changed, base_palette = (11,4,1), (13,5,2), 6
        if status & 32:
            expected = (2,base_palette,3)
        elif status & 16:
            expected = (4,base_palette,0)
        elif override:
            expected = changed
        elif use_job and job_images[sex] and (not status & 128 or not force_stone):
            expected = (job_images[sex],base_palette,job_subs[sex])
        else:
            expected = normal
        packed = expected[0] | expected[1]<<16 | expected[2]<<24
        row = [status,override,sex,*job_images,*job_subs,*normal,*changed,base_palette,use_job,force_stone,packed]
        rows.append(' '.join(map(str,row)))
    path = ROOT/'tests/fixtures/battle_player_appearance_source.txt'
    path.write_bytes(('\n'.join(rows)+'\n').encode())
    resources = []
    for name in ('btlanm_sp.dat','fldchr1_0.png','fldchr2_0.png','fldchr4_0.png','fldchr13_0.png'):
        asset = ROOT.parent/'Android/proper_obb'/name
        resources.append(dict(source='Android/proper_obb/'+name, bytes=asset.stat().st_size,
            sha256=hashlib.sha256(asset.read_bytes()).hexdigest()))
    manifest = dict(source=SOURCE, sha256=PIN, functions=functions,
        projection=dict(source=path.relative_to(ROOT).as_posix(), cases=len(rows)-1,
            sha256=hashlib.sha256(path.read_bytes()).hexdigest(), evidence='Original-source branch projection; not ARM execution'),
        new_retail_resources=resources, frozen_oracle_checkpoint='35d1207868f7ef3b072d0d529b5b08a56b4bdb96')
    (ROOT/'reports/battle-player-source-manifest.json').write_bytes((json.dumps(manifest,indent=2)+'\n').encode())
    print(f'Exported {len(rows)-1} source appearance cases, {len(functions)} function hashes and {len(resources)} retail asset pins.')


if __name__ == '__main__':
    main()

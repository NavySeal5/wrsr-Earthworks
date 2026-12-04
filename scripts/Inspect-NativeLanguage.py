#!/usr/bin/env python3
"""One-time developer inspection; no game launch, writes, hooks, or runtime dependency."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import struct
import subprocess


def btf_entries(data):
    if len(data) < 12:
        raise ValueError('incomplete BTF header')
    count, size, units = struct.unpack_from('>III', data)
    start = 12 + count * 10
    if size != len(data) or start + units * 2 != size:
        raise ValueError('unexpected BTF file layout')
    result = {}
    for i in range(count):
        key, offset, length = struct.unpack_from('>IIH', data, 12 + i * 10)
        if key in result or offset + length >= units:
            raise ValueError(f'duplicate ID or invalid span: {key}')
        pos = start + offset * 2
        end = pos + length * 2
        if data[end:end + 2] != b'\0\0':
            raise ValueError(f'missing string terminator: {key}')
        value = data[pos:end].decode('utf-16-be')
        if '\0' in value:
            raise ValueError(f'embedded terminator: {key}')
        result[key] = value
    return result


def summarize(data):
    entries = btf_entries(data)
    return {'sha256': hashlib.sha256(data).hexdigest(), 'count': len(entries),
            'min_id': min(entries, default=None), 'max_id': max(entries, default=None)}


def inspect(root, dumpbin=None):
    # Only these five explicitly named files are accessed. No directory walk.
    output = {'status': 'read-only evidence; not native implementation', 'files': {}}
    for name in ('SOVIET64.exe', 'C3DDLL64.dll'):
        path = root / name
        if not path.is_file():
            output['files'][name] = {'status': 'missing'}
            continue
        data = path.read_bytes()
        entry = {'sha256': hashlib.sha256(data).hexdigest(), 'size': len(data)}
        # Symbol evidence only; an import/export does not establish call-site behavior.
        if dumpbin:
            option = '/imports' if name.endswith('.exe') else '/exports'
            run = subprocess.run([dumpbin, '/nologo', option, str(path)],
                                 capture_output=True, text=True, errors='replace', check=False)
            entry['symbol_inspection_exit_code'] = run.returncode
            entry['language_symbols'] = [line.strip() for line in run.stdout.splitlines()
                                         if 'C3D_LANGUAGE' in line]
        else:
            entry['symbol_inspection'] = 'dumpbin unavailable; not checked'
        output['files'][name] = entry
    for lang in ('English', 'German', 'Russian'):
        name = f'soviet{lang}.btf'
        path = root / 'media_soviet' / name
        if not path.is_file():
            output['files'][name] = {'status': 'missing'}
            continue
        data = path.read_bytes()
        try:
            output['files'][name] = summarize(data)
        except (ValueError, UnicodeError) as exc:
            output['files'][name] = {'sha256': hashlib.sha256(data).hexdigest(),
                                     'status': 'layout not confirmed', 'reason': str(exc)}
    return output


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game_root', type=Path)
    parser.add_argument('--dumpbin', default=shutil.which('dumpbin'), help='optional MSVC dumpbin path')
    args = parser.parse_args()
    print(json.dumps(inspect(args.game_root, args.dumpbin), ensure_ascii=True, indent=2))

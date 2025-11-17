#!/usr/bin/env python3
"""
Sanitize compile_commands.json by removing unsupported clangd flags.

Usage:
  python3 tools/clean_compile_commands.py [path/to/compile_commands.json]

If no path is provided the script will try `build/compile_commands.json` then
`compile_commands.json` in the project root. The original file is backed up
with a `.bak` suffix.
"""
import json
import shlex
import shutil
import sys
from pathlib import Path

def find_file(cli_path=None):
    candidates = [Path(cli_path)] if cli_path else [Path('build/compile_commands.json'), Path('compile_commands.json')]
    for p in candidates:
        if p and p.exists():
            return p
    return None

def sanitize_args(args):
    remove_exact = {'-fmodules-ts', '-fdeps-format=p1689r5'}
    remove_prefixes = ('-fmodule-mapper',)
    out = []
    for a in args:
        if a in remove_exact:
            continue
        if any(a.startswith(pref) for pref in remove_prefixes):
            continue
        out.append(a)
    return out

def main():
    cli_path = sys.argv[1] if len(sys.argv) > 1 else None
    p = find_file(cli_path)
    if p is None:
        print('No compile_commands.json found (looked in build/ and project root).', file=sys.stderr)
        sys.exit(1)

    data = json.loads(p.read_text())

    for entry in data:
        if 'arguments' in entry and isinstance(entry['arguments'], list):
            entry['arguments'] = sanitize_args(entry['arguments'])
        elif 'command' in entry:
            parts = shlex.split(entry['command'])
            parts = sanitize_args(parts)
            entry['command'] = ' '.join(parts)

    bak = p.with_suffix(p.suffix + '.bak') if p.suffix else Path(str(p) + '.bak')
    shutil.copy2(p, bak)
    p.write_text(json.dumps(data, indent=2))
    print(f'Sanitized {p} (backup at {bak})')

if __name__ == '__main__':
    main()

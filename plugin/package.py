"""Packs SvelteLexer.dll for a release and writes the Plugins Admin entries.

  python package.py zip --arch x64 --dll <SvelteLexer.dll> --out <dir>
      writes <dir>/SvelteLexer_x64.zip with the DLL, the license and the
      third-party notices. The zip is reproducible: same files, same bytes.

  python package.py entries --version 0.4.0 --dist <dir> [--base-url <url>]
      prints the entries for src/pl.x86.json, pl.x64.json and pl.arm64.json
      of notepad-plus-plus/nppPluginList, with the sha256 of each zip as "id".
      The base URL defaults to the GitHub release of that version.

Plugins Admin unpacks the zip into plugins\\SvelteLexer\\ and checks that it
holds SvelteLexer.dll with the file version of the entry.
"""
import argparse
import hashlib
import json
import os
import sys
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
ARCHS = ('x86', 'x64', 'arm64')
FOLDER = 'SvelteLexer'
TIMESTAMP = (2026, 1, 1, 0, 0, 0)

ENTRY = {
    'folder-name': FOLDER,
    'display-name': 'Svelte',
    'author': 'Razluhk',
    'homepage': 'https://github.com/Razluhk/svelteplugin',
    'description': (
        'Syntax highlighting and folding for Svelte components (.svelte). Markup, Svelte blocks and '
        'expressions, the JavaScript/TypeScript of <script> and the CSS of <style> are each colored by '
        'their own rules. Light and dark colors.'
    ),
    # External lexers through Lexilla's ILexer5 need Notepad++ 8.4 or newer.
    'npp-compatible-versions': '[8.4,]',
}


def third_party_notice():
    parts = ['SvelteLexer.dll is built with the interface headers of Scintilla and Lexilla.\n']
    for name in ('scintilla', 'lexilla'):
        with open(os.path.join(HERE, 'third_party', name, 'License.txt'), encoding='utf-8') as f:
            parts.append(f'\n===== {name.capitalize()} =====\n\n' + f.read())
    return ''.join(parts)


def add(archive, name, data):
    info = zipfile.ZipInfo(name, TIMESTAMP)
    info.compress_type = zipfile.ZIP_DEFLATED
    info.external_attr = 0o644 << 16
    archive.writestr(info, data)


def make_zip(arch, dll, out):
    os.makedirs(out, exist_ok=True)
    path = os.path.join(out, f'{FOLDER}_{arch}.zip')
    with open(dll, 'rb') as f:
        dll_bytes = f.read()
    with open(os.path.join(REPO, 'LICENSE'), 'rb') as f:
        license_bytes = f.read()
    with zipfile.ZipFile(path, 'w') as archive:
        add(archive, f'{FOLDER}.dll', dll_bytes)
        add(archive, 'LICENSE.txt', license_bytes)
        add(archive, 'THIRD-PARTY-NOTICES.txt', third_party_notice().encode('utf-8'))
    print(f'{path}  sha256 {sha256(path)}')


def sha256(path):
    with open(path, 'rb') as f:
        return hashlib.sha256(f.read()).hexdigest()


def entries(version, dist, base_url):
    base_url = base_url or f'https://github.com/Razluhk/svelteplugin/releases/download/v{version}'
    result = {}
    for arch in ARCHS:
        name = f'{FOLDER}_{arch}.zip'
        path = os.path.join(dist, name)
        if not os.path.exists(path):
            sys.exit(f'missing: {path}')
        entry = {
            'folder-name': ENTRY['folder-name'],
            'display-name': ENTRY['display-name'],
            'version': version,
            'npp-compatible-versions': ENTRY['npp-compatible-versions'],
            'id': sha256(path),
            'repository': f'{base_url}/{name}',
            'description': ENTRY['description'],
            'author': ENTRY['author'],
            'homepage': ENTRY['homepage'],
        }
        result[f'pl.{arch}.json'] = entry
    print(json.dumps(result, indent='\t', ensure_ascii=False))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest='command', required=True)
    z = sub.add_parser('zip')
    z.add_argument('--arch', required=True, choices=ARCHS)
    z.add_argument('--dll', required=True)
    z.add_argument('--out', required=True)
    e = sub.add_parser('entries')
    e.add_argument('--version', required=True)
    e.add_argument('--dist', required=True)
    e.add_argument('--base-url')
    args = parser.parse_args()
    if args.command == 'zip':
        make_zip(args.arch, args.dll, args.out)
    else:
        entries(args.version, args.dist, args.base_url)


if __name__ == '__main__':
    main()

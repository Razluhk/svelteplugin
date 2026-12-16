"""Adds or updates the Svelte entries in a clone of notepad-plus-plus/nppPluginList.

Usage: python add_to_plugin_list.py <nppPluginList-entries.json> <nppPluginList clone>

The entries file is the one the release workflow attaches to a release
(package.py entries). Each of src/pl.x86.json, pl.x64.json and pl.arm64.json
gets its entry at the place sort_plugin_lists.ps1 would put it (by
display-name, case-insensitive), or the existing entry with folder-name
SvelteLexer is replaced. The rest of each file is kept as it is: tabs, line
ends and the order of the other entries.
"""
import json
import os
import sys

FOLDER = 'SvelteLexer'
FIELD_ORDER = ('folder-name', 'display-name', 'version', 'npp-compatible-versions', 'id', 'repository',
               'description', 'author', 'homepage')


def render(entry, newline):
    lines = ['\t\t{']
    fields = [k for k in FIELD_ORDER if k in entry]
    for i, key in enumerate(fields):
        comma = ',' if i < len(fields) - 1 else ''
        lines.append(f'\t\t\t{json.dumps(key)}: {json.dumps(entry[key], ensure_ascii=False)}{comma}')
    lines.append('\t\t}')
    return newline.join(lines)


def object_spans(text, start):
    """Yields (begin, end) of each top-level object in the array at text[start] == '['."""
    depth, in_string, escape, begin = 0, False, False, None
    for i in range(start + 1, len(text)):
        c = text[i]
        if in_string:
            if escape:
                escape = False
            elif c == '\\':
                escape = True
            elif c == '"':
                in_string = False
            continue
        if c == '"':
            in_string = True
        elif c == '{':
            if depth == 0:
                begin = i
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0:
                yield begin, i + 1
        elif c == ']' and depth == 0:
            return


def update(path, entry):
    with open(path, encoding='utf-8', newline='') as f:
        text = f.read()
    newline = '\r\n' if '\r\n' in text else '\n'
    array = text.index('[', text.index('"npp-plugins"'))
    spans = list(object_spans(text, array))
    block = render(entry, newline)
    for begin, end in spans:
        if json.loads(text[begin:end])['folder-name'] == FOLDER:
            line_begin = text.rfind('\n', 0, begin) + 1
            text = text[:line_begin] + block + text[end:]
            break
    else:
        # The lists are not always fully sorted (entries get appended or
        # misplaced between two sort runs), so a name can fit between several
        # neighbours. Of those places take the one whose neighbours share the
        # longest beginning with the new name (Svelte between SurroundSelection
        # and TagLEET, not between NppVoicePlugin and a misplaced XML Tree).
        key = entry['display-name'].lower()
        names = [json.loads(text[b:e])['display-name'].lower() for b, e in spans]

        def shared(a, b):
            n = 0
            while n < min(len(a), len(b)) and a[n] == b[n]:
                n += 1
            return n

        places = [i for i in range(len(spans)) if names[i] > key and (i == 0 or names[i - 1] < key)]
        best = max(places, key=lambda i: (shared(key, names[i]) + (shared(key, names[i - 1]) if i else 0), -i),
                   default=None)
        target = spans[best] if best is not None else None
        if target:
            line_begin = text.rfind('\n', 0, target[0]) + 1
            text = text[:line_begin] + block + ',' + newline + text[line_begin:]
        else:
            last_end = spans[-1][1]
            text = text[:last_end] + ',' + newline + block + text[last_end:]
    json.loads(text)  # still valid JSON
    with open(path, 'w', encoding='utf-8', newline='') as f:
        f.write(text)
    print(f'updated: {path}')


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    with open(sys.argv[1], encoding='utf-8') as f:
        entries = json.load(f)
    for name, entry in entries.items():
        update(os.path.join(sys.argv[2], 'src', name), entry)


if __name__ == '__main__':
    main()

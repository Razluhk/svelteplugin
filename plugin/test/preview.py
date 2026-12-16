"""Renders lexdump output as an HTML page, colored like Notepad++ would.

Usage: python preview.py <config/SvelteLexer.xml> <out.html> <dump.txt>...

Each dump is an expected file from test/expected (or lexdump's output).
The colors come from the WordsStyle entries of the config file, the fold
level of each line is shown in the margin. Meant for reviewing a change of
the lexer by eye, next to the diff of the expected files.
"""
import html
import re
import sys
import xml.etree.ElementTree as ET

RUN = re.compile(r' ([a-z][a-z -]*?)"((?:\\.|[^"\\])*)"')
HEAD = re.compile(r'^(\d+) ([0-9A-F]{3})(H?)(W?) \|')


def unquote(text):
    return re.sub(r'\\(.)', lambda m: '\t' if m.group(1) == 't' else m.group(1), text)


def main(config, out, dumps):
    colors = {}
    for style in ET.parse(config).getroot().iter('WordsStyle'):
        colors[style.get('name')] = (style.get('fgColor'), style.get('fontStyle', '0'))

    parts = ['<!DOCTYPE html><meta charset="utf-8"><title>Svelte lexer preview</title>',
             '<style>body{font:13px Consolas,monospace;background:#fff;margin:16px}'
             'h2{font:600 14px sans-serif;margin:24px 0 8px}'
             'pre{margin:0;tab-size:4}.l{color:#999;display:inline-block;width:72px;user-select:none}'
             '.h{color:#c00}</style>']
    for dump in dumps:
        parts.append(f'<h2>{html.escape(dump)}</h2><pre>')
        with open(dump, encoding='utf-8') as f:
            for line in f:
                head = HEAD.match(line)
                if not head:
                    continue
                level = int(head.group(2), 16) - 0x400
                mark = '<span class="h">+</span>' if head.group(3) else ' '
                parts.append(f'<span class="l">{head.group(1):>3} {mark}{"." * level}</span>')
                for name, text in RUN.findall(line[head.end():]):
                    color, font = colors.get(name, ('FF00FF', '0'))
                    weight = 'font-weight:bold;' if int(font) & 1 else ''
                    italic = 'font-style:italic;' if int(font) & 2 else ''
                    parts.append(f'<span style="color:#{color};{weight}{italic}" title="{html.escape(name)}">'
                                 f'{html.escape(unquote(text))}</span>')
                parts.append('\n')
        parts.append('</pre>')
    with open(out, 'w', encoding='utf-8') as f:
        f.write(''.join(parts))


if __name__ == '__main__':
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2], sys.argv[3:])
